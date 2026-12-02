/* pick.c - picking of Direct3D retained mode.
 *
 * A pick sends a ray through a frame hierarchy. Each visual that the
 * ray hits gives one pick: the nearest hit on that visual. The picks are
 * sorted by distance, nearest first.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* The maximum depth of the frame hierarchy. */
#define MAX_DEPTH 64

/* The state of one pick operation. */
typedef struct pick_ctx {
  D3DVECTOR org, dir; /* the ray in world space */
  DWORD flags;
  rm_pick *picks;
  rm_obj **visuals; /* references */
  int n, cap;
  rm_frame *stack[MAX_DEPTH + 1]; /* the frames from the root */
  int depth;
  int nomem;
  D3DVECTOR clip_p[RM_MAX_CLIP], clip_n[RM_MAX_CLIP]; /* the planes of the
                                                       clipped visuals,
                                                       in world space */
  int nclip;
  int nest; /* the depth of visuals in visuals */
} pick_ctx;

/* The nearest hit on one visual. */
typedef struct hit {
  int found;
  D3DVALUE t;
  D3DRMPICKDESC2 desc; /* the normal is in local space */
} hit;

/* Gives a + b * s. */
static D3DVECTOR add_scaled(D3DVECTOR a, D3DVECTOR b, D3DVALUE s) {
  return rm_vec(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s);
}

/* Gives a - b. */
static D3DVECTOR sub(D3DVECTOR a, D3DVECTOR b) {
  return rm_vec(a.x - b.x, a.y - b.y, a.z - b.z);
}

/* Intersects a ray with a triangle (both sides). Gives 1 and the
 * distance t and the barycentric values u and v when the ray hits it. */
static int tri_hit(const D3DVECTOR *o, const D3DVECTOR *d, const D3DVECTOR *p0,
                   const D3DVECTOR *p1, const D3DVECTOR *p2, D3DVALUE *t, D3DVALUE *u,
                   D3DVALUE *v) {
  D3DVECTOR e1 = sub(*p1, *p0), e2 = sub(*p2, *p0), s, pv, qv;
  D3DVALUE det, inv;
  pv = rm_cross(d, &e2);
  det = rm_dot(&e1, &pv);
  if (fabsf(det) < 1e-12f)
    return 0;
  inv = 1.0f / det;
  s = sub(*o, *p0);
  *u = rm_dot(&s, &pv) * inv;
  if (*u < 0.0f || *u > 1.0f)
    return 0;
  qv = rm_cross(&s, &e1);
  *v = rm_dot(d, &qv) * inv;
  if (*v < 0.0f || *u + *v > 1.0f)
    return 0;
  *t = rm_dot(&e2, &qv) * inv;
  return *t >= 0.0f;
}

/* Gives the interpolation of three colors with the weights w. */
static D3DCOLOR mix_color(const D3DCOLOR c[3], const D3DVALUE w[3]) {
  D3DCOLOR r = 0;
  int sh, k;
  for (sh = 0; sh < 32; sh += 8) {
    D3DVALUE x = 0.0f;
    for (k = 0; k < 3; k++)
      x += (D3DVALUE)((c[k] >> sh) & 0xFF) * w[k];
    r |= (D3DCOLOR)(unsigned)(x + 0.5f > 255.0f ? 255.0f : x + 0.5f) << sh;
  }
  return r;
}

/* Tests one triangle of a visual with local vertices and keeps the hit
 * when it is the nearest on the visual. */
/* Gives 1 when a point in world space is on the kept side of all the
 * planes of the clipped visuals. */
static int clip_keeps(const pick_ctx *c, const D3DVECTOR *p) {
  int i;
  for (i = 0; i < c->nclip; i++) {
    D3DVECTOR d = sub(*p, c->clip_p[i]);
    if (d.x * c->clip_n[i].x + d.y * c->clip_n[i].y + d.z * c->clip_n[i].z < 0.0f)
      return 0;
  }
  return 1;
}

static void test_tri(const pick_ctx *c, const D3DVECTOR *o, const D3DVECTOR *d,
                     const D3DRMVERTEX *const vt[3], ULONG face, LONG group, hit *h) {
  D3DVALUE t, u, v, w[3];
  D3DCOLOR col[3];
  int k;
  if (!tri_hit(o, d, &vt[0]->position, &vt[1]->position, &vt[2]->position, &t, &u, &v))
    return;
  if (h->found && t >= h->t)
    return;
  if (c->nclip) {
    D3DVECTOR wp = add_scaled(c->org, c->dir, t);
    if (!clip_keeps(c, &wp))
      return;
  }
  w[0] = 1.0f - u - v;
  w[1] = u;
  w[2] = v;
  memset(&h->desc, 0, sizeof(h->desc));
  h->found = 1;
  h->t = t;
  h->desc.ulFaceIdx = face;
  h->desc.lGroupIdx = group;
  h->desc.dvPosition = add_scaled(c->org, c->dir, t);
  if (c->flags & D3DRMRAYPICK_INTERPOLATEUV) {
    for (k = 0; k < 3; k++) {
      h->desc.tu += vt[k]->tu * w[k];
      h->desc.tv += vt[k]->tv * w[k];
    }
  }
  if (c->flags & D3DRMRAYPICK_INTERPOLATENORMAL) {
    for (k = 0; k < 3; k++)
      h->desc.dvNormal = add_scaled(h->desc.dvNormal, vt[k]->normal, w[k]);
  }
  if (c->flags & D3DRMRAYPICK_INTERPOLATECOLOR) {
    for (k = 0; k < 3; k++)
      col[k] = vt[k]->color;
    h->desc.dcColor = mix_color(col, w);
  }
}

/* Tests the faces of a group of a mesh. The faces are fans of
 * triangles. */
static void test_group(const pick_ctx *c, const D3DVECTOR *o, const D3DVECTOR *d,
                       const rm_group *g, LONG group, hit *h) {
  unsigned at = 0, face = 0;
  while (at < g->nidx && face < g->nfaces) {
    unsigned n = g->idx[at], k;
    const unsigned *ix = &g->idx[at + 1];
    for (k = 1; k + 1 < n; k++) {
      const D3DRMVERTEX *vt[3];
      vt[0] = &g->verts[ix[0]];
      vt[1] = &g->verts[ix[k]];
      vt[2] = &g->verts[ix[k + 1]];
      test_tri(c, o, d, vt, face, group, h);
    }
    at += 1 + n;
    face++;
  }
}

/* Tests the faces of a mesh builder. The faces are fans of triangles. */
static void test_mb(const pick_ctx *c, const D3DVECTOR *o, const D3DVECTOR *d, rm_mb *mb,
                    hit *h) {
  int i, k, j;
  for (i = 0; i < mb->faces.n; i++) {
    rm_face *f = (rm_face *)mb->faces.v[i];
    D3DRMVERTEX vx[3];
    const D3DRMVERTEX *vt[3];
    for (k = 1; k + 1 < f->n; k++) {
      int at[3];
      at[0] = 0;
      at[1] = k;
      at[2] = k + 1;
      for (j = 0; j < 3; j++) {
        const rm_vertex *src = &mb->verts[f->vi[at[j]]];
        vx[j].position = src->p;
        vx[j].normal = rm_face_vnormal(f, at[j]);
        vx[j].tu = src->u;
        vx[j].tv = src->v;
        vx[j].color = mb->colsrc == D3DRMCOLOR_FROMVERTEX ? src->color : f->color;
        vt[j] = &vx[j];
      }
      test_tri(c, o, d, vt, (ULONG)i, -1, h);
    }
  }
}

/* Intersects a ray with a box (slab test). Gives 1 and the entry
 * distance t when the ray hits the box. */
static int box_hit(const D3DVECTOR *o, const D3DVECTOR *d, const D3DRMBOX *b, D3DVALUE *t) {
  const D3DVALUE oo[3] = {o->x, o->y, o->z}, dd[3] = {d->x, d->y, d->z};
  const D3DVALUE lo[3] = {b->min.x, b->min.y, b->min.z}, hi[3] = {b->max.x, b->max.y, b->max.z};
  D3DVALUE t0 = 0.0f, t1 = 3.0e38f;
  int k;
  for (k = 0; k < 3; k++) {
    if (fabsf(dd[k]) < 1e-12f) {
      if (oo[k] < lo[k] || oo[k] > hi[k])
        return 0;
    } else {
      D3DVALUE a = (lo[k] - oo[k]) / dd[k], z = (hi[k] - oo[k]) / dd[k];
      if (a > z) {
        D3DVALUE s = a;
        a = z;
        z = s;
      }
      t0 = a > t0 ? a : t0;
      t1 = z < t1 ? z : t1;
      if (t0 > t1)
        return 0;
    }
  }
  *t = t0;
  return 1;
}

/* Gives the box of a list of groups. Gives 0 when they have no
 * vertices. */
static int groups_box(const rm_group *gs, unsigned n, D3DRMBOX *b) {
  unsigned g, i;
  int any = 0;
  for (g = 0; g < n; g++) {
    for (i = 0; i < gs[g].nverts; i++) {
      D3DVECTOR p = gs[g].verts[i].position;
      if (!any) {
        b->min = b->max = p;
        any = 1;
      }
      b->min.x = p.x < b->min.x ? p.x : b->min.x;
      b->min.y = p.y < b->min.y ? p.y : b->min.y;
      b->min.z = p.z < b->min.z ? p.z : b->min.z;
      b->max.x = p.x > b->max.x ? p.x : b->max.x;
      b->max.y = p.y > b->max.y ? p.y : b->max.y;
      b->max.z = p.z > b->max.z ? p.z : b->max.z;
    }
  }
  return any;
}

/* Adds a pick of a visual to the result. */
static void add_pick(pick_ctx *c, rm_obj *vis, const hit *h, D3DRMMATRIX4D world) {
  rm_pick *p;
  int i;
  if (c->n == c->cap) {
    int cap = c->cap ? c->cap * 2 : 8;
    rm_pick *np = (rm_pick *)realloc(c->picks, (size_t)cap * sizeof(*np));
    rm_obj **nv;
    if (!np) {
      c->nomem = 1;
      return;
    }
    c->picks = np;
    nv = (rm_obj **)realloc(c->visuals, (size_t)cap * sizeof(*nv));
    if (!nv) {
      c->nomem = 1;
      return;
    }
    c->visuals = nv;
    c->cap = cap;
  }
  p = &c->picks[c->n];
  memset(p, 0, sizeof(*p));
  p->dist = h->t;
  p->desc = h->desc;
  if (c->flags & D3DRMRAYPICK_INTERPOLATENORMAL)
    p->desc.dvNormal = rm_norm(rm_xdir(world, &h->desc.dvNormal));
  for (i = 0; i <= c->depth; i++) {
    if (rm_list_add(&p->path, &c->stack[i]->hdr, 1)) {
      rm_list_clear(&p->path, 1);
      c->nomem = 1;
      return;
    }
  }
  vis->refs++;
  c->visuals[c->n++] = vis;
}

/* Tests one visual of a frame with the transform from the frame to the
 * world. The visual is a mesh, a mesh builder or a progressive mesh. */
static void test_visual(pick_ctx *c, rm_obj *vis, D3DRMMATRIX4D world, D3DRMMATRIX4D inv) {
  D3DVECTOR o = rm_xform(inv, &c->org), d = rm_xdir(inv, &c->dir);
  D3DRMBOX box;
  rm_group *gs = NULL;
  unsigned ng = 0, g;
  hit h;
  memset(&h, 0, sizeof(h));
  if (vis->kind == RM_KIND_MESH) {
    gs = ((rm_mesh *)vis)->groups;
    ng = ((rm_mesh *)vis)->ngroups;
  } else if (vis->kind == RM_KIND_PMESH && rm_pmesh_groups((rm_pmesh *)vis, &gs, &ng)) {
    c->nomem = 1;
    return;
  }
  if (c->flags & D3DRMRAYPICK_ONLYBOUNDINGBOXES) {
    int has = vis->kind == RM_KIND_MB ? rm_mb_box((rm_mb *)vis, &box) : groups_box(gs, ng, &box);
    if (has && box_hit(&o, &d, &box, &h.t)) {
      h.desc.dvPosition = add_scaled(c->org, c->dir, h.t);
      h.found = clip_keeps(c, &h.desc.dvPosition);
      h.desc.lGroupIdx = -1;
    }
  } else if (vis->kind == RM_KIND_MB) {
    test_mb(c, &o, &d, (rm_mb *)vis, &h);
  } else {
    for (g = 0; g < ng; g++)
      test_group(c, &o, &d, &gs[g], (LONG)g, &h);
  }
  if (vis->kind == RM_KIND_PMESH)
    rm_groups_free(gs, ng);
  if (h.found)
    add_pick(c, vis, &h, world);
}

static void pick_frame(pick_ctx *c, rm_frame *f, D3DRMMATRIX4D parent, int visual);

/* Tests one visual of a frame of any kind. A clipped visual adds its
 * planes in world space while its visual is tested. */
static void pick_visual(pick_ctx *c, rm_obj *v, D3DRMMATRIX4D world, D3DRMMATRIX4D inv,
                        int depth) {
  if (depth > MAX_DEPTH || c->nest > MAX_DEPTH)
    return;
  c->nest++;
  if (v->kind == RM_KIND_MB && (((rm_mb *)v)->enable & D3DRMMESHBUILDER_PICKENABLE)) {
    test_visual(c, v, world, inv);
  } else if (v->kind == RM_KIND_MESH || v->kind == RM_KIND_PMESH) {
    test_visual(c, v, world, inv);
  } else if (v->kind == RM_KIND_FRAME) {
    pick_frame(c, (rm_frame *)v, world, 1);
  } else if (v->kind == RM_KIND_CLIP && ((rm_clip *)v)->visual) {
    rm_clip *cv = (rm_clip *)v;
    int i, base = c->nclip;
    for (i = 0; i < cv->nplanes && c->nclip < RM_MAX_CLIP; i++) {
      D3DRMMATRIX4D m;
      rm_frame_world(cv->planes[i].ref, m);
      c->clip_p[c->nclip] = rm_xform(m, &cv->planes[i].p);
      c->clip_n[c->nclip] = rm_norm(rm_xdir(m, &cv->planes[i].n));
      c->nclip++;
    }
    pick_visual(c, cv->visual, world, inv, depth + 1);
    c->nclip = base;
  }
  c->nest--;
}

/* Tests the visuals of a frame and its children. A frame that is a
 * visual of a frame adds its contents in the coordinates of that
 * frame. */
static void pick_frame(pick_ctx *c, rm_frame *f, D3DRMMATRIX4D parent, int visual) {
  D3DRMMATRIX4D world, inv;
  int i;
  if (c->depth >= MAX_DEPTH || !(f->traversal & D3DRMFRAME_PICKENABLE))
    return;
  rm_mul(world, f->m, parent);
  rm_inverse(inv, world);
  if (!visual)
    c->stack[++c->depth] = f;
  for (i = 0; i < f->visuals.n && !c->nomem; i++)
    pick_visual(c, f->visuals.v[i], world, inv, c->depth);
  for (i = 0; i < f->children.n && !c->nomem; i++)
    pick_frame(c, (rm_frame *)f->children.v[i], world, 0);
  if (!visual)
    c->depth--;
}

/* Releases the picks of a pick operation. */
static void free_picks(pick_ctx *c) {
  int i;
  for (i = 0; i < c->n; i++) {
    rm_list_clear(&c->picks[i].path, 1);
    rm_unref(c->visuals[i]);
  }
  free(c->picks);
  free(c->visuals);
}

/* Sorts the picks by distance (insertion sort: the lists are short). */
static void sort_picks(pick_ctx *c) {
  int i, j;
  for (i = 1; i < c->n; i++) {
    rm_pick p = c->picks[i];
    rm_obj *v = c->visuals[i];
    for (j = i; j > 0 && c->picks[j - 1].dist > p.dist; j--) {
      c->picks[j] = c->picks[j - 1];
      c->visuals[j] = c->visuals[j - 1];
    }
    c->picks[j] = p;
    c->visuals[j] = v;
  }
}

HRESULT rm_pick_ray(rm_frame *root, D3DVECTOR org, D3DVECTOR dir, DWORD flags, int type,
                    rm_array **out) {
  pick_ctx c;
  D3DRMMATRIX4D parent;
  rm_array *a;
  int i;
  memset(&c, 0, sizeof(c));
  c.org = org;
  c.dir = dir;
  c.flags = flags;
  c.depth = -1;
  /* The ray is in world space: the parents of the root give its
   * transform. */
  rm_frame_world(root->parent, parent);
  if (root->traversal & D3DRMFRAME_PICKENABLE) {
    /* The parents of the root are the start of each path. */
    rm_frame *chain[MAX_DEPTH + 1];
    rm_frame *p;
    int n = 0;
    for (p = root->parent; p && n < MAX_DEPTH; p = p->parent)
      chain[n++] = p;
    while (n > 0)
      c.stack[++c.depth] = chain[--n];
    pick_frame(&c, root, parent, 0);
  }
  if (c.nomem) {
    free_picks(&c);
    return D3DRMERR_BADALLOC;
  }
  sort_picks(&c);
  if ((flags & D3DRMRAYPICK_IGNOREFURTHERPRIMITIVES) && c.n > 1) {
    for (i = 1; i < c.n; i++) {
      rm_list_clear(&c.picks[i].path, 1);
      rm_unref(c.visuals[i]);
    }
    c.n = 1;
  }
  a = rm_array_new(type, NULL);
  if (!a) {
    free_picks(&c);
    return D3DRMERR_BADALLOC;
  }
  /* The array takes the references of the visuals and the paths. */
  a->items.v = c.visuals;
  a->items.n = a->items.cap = c.n;
  a->picks = c.picks;
  *out = a;
  return D3DRM_OK;
}
