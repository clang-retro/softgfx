/* render.c - draws a frame hierarchy with Direct3D.
 *
 * The renderer goes through the frames of the scene. For each visual
 * (a mesh, a mesh builder, a frame or a decal), it calculates the light
 * at each vertex in world space, and gives lit vertices (D3DLVERTEX)
 * and the world transform of the frame to IDirect3DDevice2.
 *
 * The light at a vertex is:
 *   emissive + ambient light * ambient color
 *   + the sum of (light color * diffuse factor) * face color
 * and the specular color goes into the specular color of the vertex.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* The largest depth of frames in frames. */
#define MAX_DEPTH 64
/* The largest count of planes of clipped visuals in a visual. */
#define RM_MAX_CLIP 32

/* A light of the scene, in world space. */
typedef struct rlight {
  rm_light *l;
  D3DVECTOR pos, dir;
  D3DVALUE cu, cp; /* the cosines of the umbra and of the penumbra */
} rlight;

/* The material of the frames: from a frame with the material mode
 * D3DRMMATERIAL_FROMFRAME. */
typedef struct override {
  D3DCOLOR color;
  rm_mat *mat;
  rm_tex *tex;
} override;

/* The state of one render. */
typedef struct ctx {
  rm_vp *vp;
  rm_dev *dev;
  LPDIRECT3DDEVICE2 d;
  rlight *lights;
  int nlights, caplights;
  D3DVALUE amb[3];
  D3DVECTOR eye;
  int cull_cw;
  D3DLVERTEX *vb;
  unsigned vcap;
  WORD *ib;
  unsigned icap;
  rm_frame *cur; /* the frame of the visual that is drawn */
  rm_frame *root; /* the root frame of the scene */
  D3DVALUE clip[RM_MAX_CLIP][4]; /* the planes of the clipped visuals, in
                                    world space */
  int nclip;
} ctx;

/* Gives the parts of a quality that the device and an object allow. */
static D3DRMRENDERQUALITY quality(D3DRMRENDERQUALITY dev, D3DRMRENDERQUALITY obj) {
  DWORD shade = (dev & D3DRMSHADE_MASK) < (obj & D3DRMSHADE_MASK) ? (dev & D3DRMSHADE_MASK)
                                                                  : (obj & D3DRMSHADE_MASK);
  DWORD fill = (dev & D3DRMFILL_MASK) < (obj & D3DRMFILL_MASK) ? (dev & D3DRMFILL_MASK)
                                                               : (obj & D3DRMFILL_MASK);
  DWORD light = ((dev & D3DRMLIGHT_MASK) == D3DRMLIGHT_ON &&
                 (obj & D3DRMLIGHT_MASK) == D3DRMLIGHT_ON)
                    ? D3DRMLIGHT_ON
                    : D3DRMLIGHT_OFF;
  return shade | fill | light;
}

/* Adds the lights of a frame hierarchy to the list. */
static void collect(ctx *c, rm_frame *f, D3DRMMATRIX4D parent, int depth) {
  D3DRMMATRIX4D m;
  int i;
  if (depth > MAX_DEPTH)
    return;
  rm_mul(m, f->m, parent);
  for (i = 0; i < f->lights.n; i++) {
    rm_light *l = (rm_light *)f->lights.v[i];
    rlight *r;
    if (l->type == D3DRMLIGHT_AMBIENT) {
      c->amb[0] += l->r;
      c->amb[1] += l->g;
      c->amb[2] += l->b;
      continue;
    }
    if (c->nlights == c->caplights) {
      int cap = c->caplights ? c->caplights * 2 : 8;
      rlight *n = (rlight *)realloc(c->lights, (size_t)cap * sizeof(*n));
      if (!n)
        return;
      c->lights = n;
      c->caplights = cap;
    }
    r = &c->lights[c->nlights++];
    r->l = l;
    r->pos = rm_vec(m[3][0], m[3][1], m[3][2]);
    r->dir = rm_norm(rm_vec(m[2][0], m[2][1], m[2][2]));
    r->cu = (D3DVALUE)cos(l->umbra);
    r->cp = (D3DVALUE)cos(l->penumbra);
  }
  for (i = 0; i < f->children.n; i++)
    collect(c, (rm_frame *)f->children.v[i], m, depth + 1);
}

/* Gives 1 when a light lights the visuals of the current frame. */
static int lights_frame(const ctx *c, const rm_light *l) {
  rm_frame *f;
  if (!l->enable_frame)
    return 1;
  for (f = c->cur; f; f = f->parent)
    if (f == l->enable_frame)
      return 1;
  return 0;
}

/* Gives the clamped 8-bit value of a color part. */
static D3DCOLOR part(D3DVALUE v, int shift) {
  return (D3DCOLOR)rm_byte(v) << shift;
}

/* Calculates the color and the specular color of a vertex. p and n are
 * in world space; base is the color of the face or of the vertex. */
static void light_vertex(const ctx *c, D3DVECTOR p, D3DVECTOR n, D3DCOLOR base,
                         const rm_mat *mat, D3DCOLOR *color, D3DCOLOR *spec) {
  D3DVALUE cr = D3DRMColorGetRed(base), cg = D3DRMColorGetGreen(base);
  D3DVALUE cb = D3DRMColorGetBlue(base);
  D3DVALUE dr = 0, dg = 0, db = 0, sr = 0, sg = 0, sb = 0;
  D3DVALUE r, g, b;
  D3DVECTOR v = rm_norm(rm_vec(c->eye.x - p.x, c->eye.y - p.y, c->eye.z - p.z));
  int i;
  for (i = 0; i < c->nlights; i++) {
    const rlight *L = &c->lights[i];
    const rm_light *l = L->l;
    D3DVECTOR ld;
    D3DVALUE k = 1.0f, ndl;
    if (!lights_frame(c, l))
      continue;
    if (l->type == D3DRMLIGHT_DIRECTIONAL) {
      ld = rm_vec(-L->dir.x, -L->dir.y, -L->dir.z);
    } else {
      D3DVECTOR d = rm_vec(L->pos.x - p.x, L->pos.y - p.y, L->pos.z - p.z);
      D3DVALUE dist = (D3DVALUE)sqrt(rm_dot(&d, &d)), at;
      if (dist > l->range)
        continue;
      ld = dist > 0.0f ? rm_vec(d.x / dist, d.y / dist, d.z / dist) : n;
      at = l->att0 + l->att1 * dist + l->att2 * dist * dist;
      k = at > 0.0f ? 1.0f / at : 1.0f;
      if (l->type == D3DRMLIGHT_SPOT) {
        D3DVALUE cs = -rm_dot(&ld, &L->dir);
        if (cs < L->cp)
          continue;
        if (cs < L->cu && L->cu > L->cp)
          k *= (cs - L->cp) / (L->cu - L->cp);
      }
    }
    ndl = rm_dot(&n, &ld);
    if (ndl <= 0.0f)
      continue;
    dr += l->r * ndl * k;
    dg += l->g * ndl * k;
    db += l->b * ndl * k;
    if (mat && (mat->spec[0] > 0.0f || mat->spec[1] > 0.0f || mat->spec[2] > 0.0f)) {
      D3DVECTOR h = rm_norm(rm_vec(ld.x + v.x, ld.y + v.y, ld.z + v.z));
      D3DVALUE nh = rm_dot(&n, &h), s;
      if (nh > 0.0f) {
        s = (D3DVALUE)pow(nh, mat->power > 0.0f ? mat->power : 1.0f) * k;
        sr += l->r * s;
        sg += l->g * s;
        sb += l->b * s;
      }
    }
  }
  if (mat && mat->has_amb) {
    r = c->amb[0] * mat->amb[0];
    g = c->amb[1] * mat->amb[1];
    b = c->amb[2] * mat->amb[2];
  } else {
    r = c->amb[0] * cr;
    g = c->amb[1] * cg;
    b = c->amb[2] * cb;
  }
  r += dr * cr;
  g += dg * cg;
  b += db * cb;
  if (mat) {
    r += mat->emis[0];
    g += mat->emis[1];
    b += mat->emis[2];
    sr *= mat->spec[0];
    sg *= mat->spec[1];
    sb *= mat->spec[2];
  }
  *color = (base & 0xFF000000UL) | part(r, 16) | part(g, 8) | part(b, 0);
  *spec = 0xFF000000UL | part(sr, 16) | part(sg, 8) | part(sb, 0);
}

/* Makes room for vertices and indices. Gives 0, or -1 when no
 * memory. */
static int room(ctx *c, unsigned nv, unsigned ni) {
  if (nv > c->vcap) {
    D3DLVERTEX *v = (D3DLVERTEX *)realloc(c->vb, nv * sizeof(*v));
    if (!v)
      return -1;
    c->vb = v;
    c->vcap = nv;
  }
  if (ni > c->icap) {
    WORD *i = (WORD *)realloc(c->ib, ni * sizeof(*i));
    if (!i)
      return -1;
    c->ib = i;
    c->icap = ni;
  }
  return 0;
}

/* Gives the Direct3D filter of a texture quality. */
static DWORD filter(D3DRMTEXTUREQUALITY q, int mag) {
  switch (q) {
  case D3DRMTEXTURE_LINEAR:
    return D3DFILTER_LINEAR;
  case D3DRMTEXTURE_MIPNEAREST:
    return mag ? D3DFILTER_NEAREST : D3DFILTER_MIPNEAREST;
  case D3DRMTEXTURE_MIPLINEAR:
    return mag ? D3DFILTER_NEAREST : D3DFILTER_MIPLINEAR;
  case D3DRMTEXTURE_LINEARMIPNEAREST:
    return mag ? D3DFILTER_LINEAR : D3DFILTER_LINEARMIPNEAREST;
  case D3DRMTEXTURE_LINEARMIPLINEAR:
    return mag ? D3DFILTER_LINEAR : D3DFILTER_LINEARMIPLINEAR;
  default:
    return D3DFILTER_NEAREST;
  }
}

/* Sets the texture states of Direct3D for a texture (or none). Gives 1
 * when the texture has transparent pixels. */
static int set_texture(ctx *c, rm_tex *t, D3DRMMAPPING map) {
  LPDIRECT3DDEVICE2 d = c->d;
  D3DTEXTUREHANDLE h = t ? rm_tex_handle(t, c->dev) : 0;
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREHANDLE, h);
  if (!h)
    return 0;
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREMAG, filter(c->dev->tex_quality, 1));
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREMIN, filter(c->dev->tex_quality, 0));
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_WRAPU, (map & D3DRMMAP_WRAPU) != 0);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_WRAPV, (map & D3DRMMAP_WRAPV) != 0);
  return t->alpha || t->decal_transparency;
}

/* Gives the interpolation of two vertices: a + (b - a) * t. */
static D3DRMVERTEX lerp_vertex(const D3DRMVERTEX *a, const D3DRMVERTEX *b, D3DVALUE t) {
  D3DRMVERTEX r;
  int sh;
  r.position.x = a->position.x + (b->position.x - a->position.x) * t;
  r.position.y = a->position.y + (b->position.y - a->position.y) * t;
  r.position.z = a->position.z + (b->position.z - a->position.z) * t;
  r.normal.x = a->normal.x + (b->normal.x - a->normal.x) * t;
  r.normal.y = a->normal.y + (b->normal.y - a->normal.y) * t;
  r.normal.z = a->normal.z + (b->normal.z - a->normal.z) * t;
  r.tu = a->tu + (b->tu - a->tu) * t;
  r.tv = a->tv + (b->tv - a->tv) * t;
  r.color = 0;
  for (sh = 0; sh < 32; sh += 8) {
    D3DVALUE x = (D3DVALUE)((a->color >> sh) & 0xFF), y = (D3DVALUE)((b->color >> sh) & 0xFF);
    r.color |= (D3DCOLOR)(unsigned)(x + (y - x) * t + 0.5f) << sh;
  }
  return r;
}

/* Cuts the faces of a group with the clip planes of the context. The
 * planes go into the space of the vertices with the transform world.
 * Gives the new vertices and face data (malloc), or -1 when no
 * memory. */
static int clip_faces(const ctx *c, const D3DRMVERTEX *verts, const unsigned *idx, unsigned nidx,
                      D3DRMMATRIX4D world, D3DRMVERTEX **ov, unsigned *onv, unsigned **oi,
                      unsigned *oni) {
  D3DVALUE pl[RM_MAX_CLIP][4];
  D3DRMVERTEX *vo = NULL, *poly = NULL, *tmp = NULL;
  unsigned *io = NULL, nv = 0, ni = 0, capv = 0, capi = 0, i = 0, maxn = 0;
  int k, j;
  for (k = 0; k < c->nclip; k++)
    for (j = 0; j < 4; j++)
      pl[k][j] = world[j][0] * c->clip[k][0] + world[j][1] * c->clip[k][1] +
                 world[j][2] * c->clip[k][2] + world[j][3] * c->clip[k][3];
  for (i = 0; i < nidx; i += 1 + idx[i])
    maxn = idx[i] > maxn ? idx[i] : maxn;
  /* A convex polygon gets at most one more vertex for each plane. */
  maxn += (unsigned)c->nclip;
  poly = (D3DRMVERTEX *)malloc((maxn + 1) * sizeof(*poly));
  tmp = (D3DRMVERTEX *)malloc((maxn + 1) * sizeof(*tmp));
  if (!poly || !tmp)
    goto fail;
  for (i = 0; i < nidx; i += 1 + idx[i]) {
    unsigned n = idx[i], m, q;
    for (q = 0; q < n; q++)
      poly[q] = verts[idx[i + 1 + q]];
    for (k = 0; k < c->nclip && n >= 3; k++) {
      m = 0;
      for (q = 0; q < n; q++) {
        const D3DRMVERTEX *a = &poly[q], *b = &poly[(q + 1) % n];
        D3DVALUE da = a->position.x * pl[k][0] + a->position.y * pl[k][1] +
                      a->position.z * pl[k][2] + pl[k][3];
        D3DVALUE db = b->position.x * pl[k][0] + b->position.y * pl[k][1] +
                      b->position.z * pl[k][2] + pl[k][3];
        if (da >= 0.0f)
          tmp[m++] = *a;
        if ((da >= 0.0f) != (db >= 0.0f))
          tmp[m++] = lerp_vertex(a, b, da / (da - db));
      }
      memcpy(poly, tmp, m * sizeof(*poly));
      n = m;
    }
    if (n < 3)
      continue;
    if (nv + n > capv) {
      unsigned cap = (nv + n) * 2;
      D3DRMVERTEX *t = (D3DRMVERTEX *)realloc(vo, cap * sizeof(*t));
      if (!t)
        goto fail;
      vo = t;
      capv = cap;
    }
    if (ni + 1 + n > capi) {
      unsigned cap = (ni + 1 + n) * 2;
      unsigned *t = (unsigned *)realloc(io, cap * sizeof(*t));
      if (!t)
        goto fail;
      io = t;
      capi = cap;
    }
    io[ni++] = n;
    for (q = 0; q < n; q++) {
      vo[nv] = poly[q];
      io[ni++] = nv++;
    }
  }
  free(poly);
  free(tmp);
  *ov = vo;
  *onv = nv;
  *oi = io;
  *oni = ni;
  return 0;
fail:
  free(poly);
  free(tmp);
  free(vo);
  free(io);
  return -1;
}

/* Draws vertices of a group in a frame (world: the transform of the
 * frame). The face data is a count and then the indices for each
 * face. */
static void draw(ctx *c, const D3DRMVERTEX *verts, unsigned nv, const unsigned *idx,
                 unsigned nidx, D3DCOLOR color, int use_color, rm_mat *mat, rm_tex *tex,
                 D3DRMMAPPING map, D3DRMRENDERQUALITY q, D3DRMMATRIX4D world) {
  LPDIRECT3DDEVICE2 d = c->d;
  DWORD fill = q & D3DRMFILL_MASK;
  int lit = (q & D3DRMLIGHT_MASK) == D3DRMLIGHT_ON, blend;
  unsigned i, k, ni = 0, tris = 0;
  D3DMATRIX w;
  if (nv == 0 || nv > 65535 || nidx == 0)
    return;
  if (c->nclip > 0) {
    /* Cut the faces, and draw the parts without the clip planes. */
    D3DRMVERTEX *cv;
    unsigned cnv, *ci, cni;
    int saved = c->nclip;
    if (clip_faces(c, verts, idx, nidx, world, &cv, &cnv, &ci, &cni))
      return;
    c->nclip = 0;
    draw(c, cv, cnv, ci, cni, color, use_color, mat, tex, map, q, world);
    c->nclip = saved;
    free(cv);
    free(ci);
    return;
  }
  /* The index count: triangles, lines or points. */
  for (i = 0; i < nidx;) {
    unsigned n = idx[i];
    ni += fill == D3DRMFILL_SOLID ? (n >= 3 ? 3 * (n - 2) : 0) : 2 * n;
    i += 1 + n;
  }
  if (room(c, nv, ni ? ni : 1))
    return;
  blend = set_texture(c, tex, map);
  for (i = 0; i < nv; i++) {
    D3DLVERTEX *o = &c->vb[i];
    D3DCOLOR base = use_color ? color : verts[i].color;
    if (tex)
      base = (base & 0xFF000000UL) | 0xFFFFFFUL;
    if ((base >> 24) != 0xFF)
      blend = 1;
    o->x = verts[i].position.x;
    o->y = verts[i].position.y;
    o->z = verts[i].position.z;
    o->dwReserved = 0;
    o->tu = verts[i].tu;
    o->tv = verts[i].tv;
    if (lit) {
      D3DVECTOR p = rm_xform(world, &verts[i].position);
      D3DVECTOR n = rm_norm(rm_xdir(world, &verts[i].normal));
      light_vertex(c, p, n, base, mat, &o->color, &o->specular);
    } else {
      o->color = base;
      o->specular = 0xFF000000UL;
    }
  }
  for (i = 0, ni = 0; i < nidx;) {
    unsigned n = idx[i++];
    const unsigned *f = &idx[i];
    i += n;
    if (fill == D3DRMFILL_SOLID) {
      for (k = 2; k < n; k++) {
        c->ib[ni++] = (WORD)f[0];
        c->ib[ni++] = (WORD)f[k - 1];
        c->ib[ni++] = (WORD)f[k];
        tris++;
      }
    } else {
      for (k = 0; k < n; k++) {
        c->ib[ni++] = (WORD)f[k];
        c->ib[ni++] = (WORD)f[(k + 1) % n];
      }
    }
  }
  memcpy(&w, world, sizeof(w));
  d->lpVtbl->SetTransform(d, D3DTRANSFORMSTATE_WORLD, &w);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_SHADEMODE,
                            (q & D3DRMSHADE_MASK) == D3DRMSHADE_FLAT ? D3DSHADE_FLAT
                                                                     : D3DSHADE_GOURAUD);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ALPHABLENDENABLE, blend);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ALPHATESTENABLE, blend);
  if (fill == D3DRMFILL_POINTS)
    d->lpVtbl->DrawPrimitive(d, D3DPT_POINTLIST, D3DVT_LVERTEX, c->vb, nv, D3DDP_WAIT);
  else
    d->lpVtbl->DrawIndexedPrimitive(d, fill == D3DRMFILL_SOLID ? D3DPT_TRIANGLELIST
                                                               : D3DPT_LINELIST,
                                    D3DVT_LVERTEX, c->vb, nv, c->ib, ni, D3DDP_WAIT);
  c->dev->triangles += tris;
}

/* Draws the groups of a mesh. */
static void draw_mesh(ctx *c, rm_mesh *m, const override *ov, D3DRMMATRIX4D world) {
  unsigned g;
  for (g = 0; g < m->ngroups; g++) {
    rm_group *gr = &m->groups[g];
    draw(c, gr->verts, gr->nverts, gr->idx, gr->nidx, ov ? ov->color : 0, ov != NULL,
         ov ? ov->mat : gr->material, ov ? ov->tex : gr->texture, gr->mapping,
         quality(c->dev->quality, gr->quality), world);
  }
}

/* Draws a progressive mesh at its level of detail. */
static void draw_pmesh(ctx *c, rm_pmesh *pm, const override *ov, D3DRMMATRIX4D world) {
  D3DRMRENDERQUALITY q = quality(c->dev->quality, pm->quality);
  rm_group *gs = NULL;
  unsigned n = 0, g;
  if (rm_pmesh_groups(pm, &gs, &n))
    return;
  for (g = 0; g < n; g++)
    draw(c, gs[g].verts, gs[g].nverts, gs[g].idx, gs[g].nidx, ov ? ov->color : 0, ov != NULL,
         ov ? ov->mat : gs[g].material, ov ? ov->tex : gs[g].texture, gs[g].mapping, q, world);
  rm_groups_free(gs, n);
}

/* Draws the faces of a mesh builder. */
static void draw_mb(ctx *c, rm_mb *mb, const override *ov, D3DRMMATRIX4D world) {
  D3DRMRENDERQUALITY q = quality(c->dev->quality, mb->quality);
  rm_group *gs = NULL;
  unsigned n = 0, g;
  if (!(mb->enable & D3DRMMESHBUILDER_RENDERENABLE))
    return;
  if (rm_mb_groups(mb, (q & D3DRMSHADE_MASK) == D3DRMSHADE_FLAT, &gs, &n))
    return;
  for (g = 0; g < n; g++)
    draw(c, gs[g].verts, gs[g].nverts, gs[g].idx, gs[g].nidx, ov ? ov->color : 0, ov != NULL,
         ov ? ov->mat : gs[g].material, ov ? ov->tex : gs[g].texture, gs[g].mapping, q, world);
  rm_groups_free(gs, n);
}

/* Draws a texture as a decal: a rectangle that faces the camera at the
 * origin of the frame. */
static void draw_decal(ctx *c, rm_tex *t, D3DRMMATRIX4D world) {
  D3DRMMATRIX4D cam, id;
  D3DRMVERTEX v[4];
  static const unsigned idx[5] = {4, 0, 1, 3, 2};
  D3DVECTOR o = rm_vec(world[3][0], world[3][1], world[3][2]), rx, uy;
  D3DVALUE w = t->decal_w, h = t->decal_h, x0, y0;
  int i;
  if (!t->argb)
    return;
  rm_frame_world(c->vp->camera, cam);
  rx = rm_norm(rm_vec(cam[0][0], cam[0][1], cam[0][2]));
  uy = rm_norm(rm_vec(cam[1][0], cam[1][1], cam[1][2]));
  x0 = -(D3DVALUE)t->decal_x / (D3DVALUE)t->w * w;
  y0 = (D3DVALUE)t->decal_y / (D3DVALUE)t->h * h;
  memset(v, 0, sizeof(v));
  for (i = 0; i < 4; i++) {
    D3DVALUE dx = x0 + ((i & 1) ? w : 0.0f), dy = y0 - ((i & 2) ? h : 0.0f);
    v[i].position = rm_vec(o.x + dx * rx.x + dy * uy.x, o.y + dx * rx.y + dy * uy.y,
                           o.z + dx * rx.z + dy * uy.z);
    v[i].normal = rm_vec(-cam[2][0], -cam[2][1], -cam[2][2]);
    v[i].tu = (i & 1) ? 1.0f : 0.0f;
    v[i].tv = (i & 2) ? 1.0f : 0.0f;
    v[i].color = 0xFFFFFFFFUL;
  }
  rm_identity(id);
  c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
  draw(c, v, 4, idx, 5, 0, 0, NULL, t, 0, D3DRMRENDER_UNLITFLAT, id);
  c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_CULLMODE,
                               c->cull_cw ? D3DCULL_CW : D3DCULL_CCW);
}

/* Draws the shadow of a visual: the groups go through the projection
 * r after the transform of their frame. */
static void shadow_visual(ctx *c, rm_obj *v, D3DRMMATRIX4D world, D3DRMMATRIX4D r, D3DCOLOR col,
                          int depth) {
  D3DRMMATRIX4D m;
  rm_group *gs = NULL;
  unsigned n = 0, g;
  int i;
  if (depth > MAX_DEPTH)
    return;
  rm_mul(m, world, r);
  if (v->kind == RM_KIND_MESH) {
    rm_mesh *me = (rm_mesh *)v;
    for (g = 0; g < me->ngroups; g++)
      draw(c, me->groups[g].verts, me->groups[g].nverts, me->groups[g].idx, me->groups[g].nidx,
           col, 1, NULL, NULL, 0, D3DRMRENDER_UNLITFLAT, m);
  } else if (v->kind == RM_KIND_MB || v->kind == RM_KIND_PMESH) {
    if (v->kind == RM_KIND_MB ? rm_mb_groups((rm_mb *)v, 1, &gs, &n)
                              : rm_pmesh_groups((rm_pmesh *)v, &gs, &n))
      return;
    for (g = 0; g < n; g++)
      draw(c, gs[g].verts, gs[g].nverts, gs[g].idx, gs[g].nidx, col, 1, NULL, NULL, 0,
           D3DRMRENDER_UNLITFLAT, m);
    rm_groups_free(gs, n);
  } else if (v->kind == RM_KIND_FRAME) {
    rm_frame *f = (rm_frame *)v;
    D3DRMMATRIX4D fw;
    rm_mul(fw, f->m, world);
    for (i = 0; i < f->visuals.n; i++)
      shadow_visual(c, f->visuals.v[i], fw, r, col, depth + 1);
    for (i = 0; i < f->children.n; i++)
      shadow_visual(c, f->children.v[i], fw, r, col, depth + 1);
  }
}

/* Draws a shadow: the visual of the shadow, flat on the plane of the
 * shadow, away from the light. The light must be in the scene. */
static void draw_shadow(ctx *c, rm_shadow *s, D3DRMMATRIX4D world) {
  D3DRMMATRIX4D r;
  D3DVECTOR p, n;
  D3DVALUE pl[4], l[4], dot;
  const rlight *L = NULL;
  int i, j;
  if (!s->visual || !s->light)
    return;
  for (i = 0; i < c->nlights; i++)
    if (c->lights[i].l == s->light)
      L = &c->lights[i];
  if (!L)
    return;
  /* The plane is in world space. The shadow is a little in front of the
   * plane. */
  n = s->n;
  p = s->p;
  pl[0] = n.x;
  pl[1] = n.y;
  pl[2] = n.z;
  pl[3] = -rm_dot(&n, &p) - 0.002f;
  if (L->l->type == D3DRMLIGHT_DIRECTIONAL) {
    l[0] = -L->dir.x;
    l[1] = -L->dir.y;
    l[2] = -L->dir.z;
    l[3] = 0.0f;
  } else {
    l[0] = L->pos.x;
    l[1] = L->pos.y;
    l[2] = L->pos.z;
    l[3] = 1.0f;
  }
  dot = pl[0] * l[0] + pl[1] * l[1] + pl[2] * l[2] + pl[3] * l[3];
  /* The projection from the light onto the plane, for row vectors. */
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++)
      r[i][j] = (i == j ? dot : 0.0f) - l[j] * pl[i];
  c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
  shadow_visual(c, s->visual, world, r,
                (s->options & D3DRMSHADOW_TRUEALPHA) ? 0x80000000UL : 0xFF000000UL, 0);
  c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_CULLMODE,
                               c->cull_cw ? D3DCULL_CW : D3DCULL_CCW);
}

/* Sets the fog of a scene (below). */
static void set_fog(ctx *c, rm_frame *scene);

/* Sets the viewport, the view and projection transforms and the render
 * states of the scene. */
static void scene_states(ctx *c) {
  LPDIRECT3DDEVICE2 d = c->d;
  D3DMATRIX m;
  d->lpVtbl->SetCurrentViewport(d, c->vp->ivp);
  memcpy(&m, &c->vp->view, sizeof(m));
  d->lpVtbl->SetTransform(d, D3DTRANSFORMSTATE_VIEW, &m);
  memcpy(&m, &c->vp->proj, sizeof(m));
  d->lpVtbl->SetTransform(d, D3DTRANSFORMSTATE_PROJECTION, &m);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ZWRITEENABLE, TRUE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_CULLMODE, c->cull_cw ? D3DCULL_CW : D3DCULL_CCW);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_DITHERENABLE, c->vp->dev->dither);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREPERSPECTIVE, TRUE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_SPECULARENABLE, TRUE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATEALPHA);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ALPHAREF, 0);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_ALPHAFUNC, D3DCMP_GREATER);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID);
  set_fog(c, c->root);
}

/* Draws a user visual: sets the world transform of its frame and calls
 * its callback. */
static void draw_user(ctx *c, rm_uvis *u, D3DRMMATRIX4D world) {
  LPDIRECT3DRMUSERVISUAL self = (LPDIRECT3DRMUSERVISUAL)(void *)&u->if1;
  LPDIRECT3DRMDEVICE dev = (LPDIRECT3DRMDEVICE)c->dev->hdr.iface;
  LPDIRECT3DRMVIEWPORT view = (LPDIRECT3DRMVIEWPORT)c->vp->hdr.iface;
  D3DMATRIX w;
  if (!u->cb)
    return;
  memcpy(&w, world, sizeof(w));
  c->d->lpVtbl->SetTransform(c->d, D3DTRANSFORMSTATE_WORLD, &w);
  if (u->cb(self, u->arg, D3DRMUSERVISUAL_CANSEE, dev, view)) {
    u->cb(self, u->arg, D3DRMUSERVISUAL_RENDER, dev, view);
    scene_states(c);
  }
}

/* Draws a frame, its visuals and its children (below). */
static void draw_frame(ctx *c, rm_frame *f, D3DRMMATRIX4D parent, const override *in, int zon,
                       int depth);

/* Draws a clipped visual: adds its planes in world space, draws its
 * visual and removes the planes. */
static void draw_clipped(ctx *c, rm_clip *cv, D3DRMMATRIX4D world, const override *use, int zon,
                         int depth);

/* Draws one visual of a frame (world: the transform of the frame). */
static void draw_visual(ctx *c, rm_obj *v, D3DRMMATRIX4D world, const override *use, int zon,
                        int depth) {
  switch (v->kind) {
  case RM_KIND_MESH:
    draw_mesh(c, (rm_mesh *)v, use, world);
    break;
  case RM_KIND_PMESH:
    draw_pmesh(c, (rm_pmesh *)v, use, world);
    break;
  case RM_KIND_MB:
    draw_mb(c, (rm_mb *)v, use, world);
    break;
  case RM_KIND_TEX:
    draw_decal(c, (rm_tex *)v, world);
    break;
  case RM_KIND_SHADOW:
    draw_shadow(c, (rm_shadow *)v, world);
    break;
  case RM_KIND_CLIP:
    draw_clipped(c, (rm_clip *)v, world, use, zon, depth);
    break;
  case RM_KIND_UVIS:
    draw_user(c, (rm_uvis *)v, world);
    c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_ZENABLE, zon);
    break;
  case RM_KIND_FRAME:
    draw_frame(c, (rm_frame *)v, world, use, zon, depth + 1);
    c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_ZENABLE, zon);
    break;
  default:
    break;
  }
}

/* Draws a clipped visual (declared above). */
static void draw_clipped(ctx *c, rm_clip *cv, D3DRMMATRIX4D world, const override *use, int zon,
                         int depth) {
  int i, base = c->nclip;
  if (!cv->visual || depth > MAX_DEPTH)
    return;
  for (i = 0; i < cv->nplanes && c->nclip < RM_MAX_CLIP; i++) {
    D3DRMMATRIX4D m;
    D3DVECTOR p, n;
    rm_frame_world(cv->planes[i].ref, m);
    p = rm_xform(m, &cv->planes[i].p);
    n = rm_norm(rm_xdir(m, &cv->planes[i].n));
    c->clip[c->nclip][0] = n.x;
    c->clip[c->nclip][1] = n.y;
    c->clip[c->nclip][2] = n.z;
    c->clip[c->nclip][3] = -rm_dot(&n, &p);
    c->nclip++;
  }
  draw_visual(c, cv->visual, world, use, zon, depth + 1);
  c->nclip = base;
}

/* Draws a frame, its visuals and its children. */
static void draw_frame(ctx *c, rm_frame *f, D3DRMMATRIX4D parent, const override *in, int zon,
                       int depth) {
  D3DRMMATRIX4D world;
  override ov;
  const override *use = in;
  int i;
  if (depth > MAX_DEPTH || !(f->traversal & D3DRMFRAME_RENDERENABLE))
    return;
  rm_mul(world, f->m, parent);
  if (f->mat_mode == D3DRMMATERIAL_FROMFRAME) {
    ov.color = f->color;
    ov.mat = f->material;
    ov.tex = f->texture;
    use = &ov;
  } else if (f->mat_mode == D3DRMMATERIAL_FROMMESH) {
    use = NULL;
  }
  if (f->zmode == D3DRMZBUFFER_ENABLE)
    zon = 1;
  else if (f->zmode == D3DRMZBUFFER_DISABLE)
    zon = 0;
  c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_ZENABLE, zon);
  for (i = 0; i < f->visuals.n; i++) {
    c->cur = f;
    draw_visual(c, f->visuals.v[i], world, use, zon, depth);
  }
  for (i = 0; i < f->children.n; i++) {
    draw_frame(c, (rm_frame *)f->children.v[i], world, use, zon, depth + 1);
    c->d->lpVtbl->SetRenderState(c->d, D3DRENDERSTATE_ZENABLE, zon);
  }
}

/* Gives a float as a DWORD (for the render states). */
static DWORD fdw(D3DVALUE v) {
  DWORD d;
  memcpy(&d, &v, sizeof(d));
  return d;
}

/* Sets the fog of a scene. */
static void set_fog(ctx *c, rm_frame *scene) {
  LPDIRECT3DDEVICE2 d = c->d;
  DWORD mode;
  if (!scene || !scene->fog_enable) {
    d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGENABLE, FALSE);
    return;
  }
  mode = scene->fog_mode == D3DRMFOG_EXPONENTIAL         ? D3DFOG_EXP
         : scene->fog_mode == D3DRMFOG_EXPONENTIALSQUARED ? D3DFOG_EXP2
                                                          : D3DFOG_LINEAR;
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGENABLE, TRUE);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGCOLOR, scene->fog_color);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGTABLEMODE, mode);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGTABLESTART, fdw(scene->fog_start));
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGTABLEEND, fdw(scene->fog_end));
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_FOGTABLEDENSITY, fdw(scene->fog_density));
}

/* Draws a frame hierarchy in a viewport. */
HRESULT rm_render(rm_vp *vp, rm_frame *scene) {
  ctx c;
  D3DRMMATRIX4D view, proj, cam, parent;
  LPDIRECT3DDEVICE2 d;
  rm_frame *root = rm_frame_root(scene);
  HRESULT hr = D3DRM_OK;
  if (!vp->dev->d3ddev)
    return D3DRMERR_BADDEVICE;
  memset(&c, 0, sizeof(c));
  c.vp = vp;
  c.dev = vp->dev;
  c.d = d = vp->dev->d3ddev;
  rm_vp_matrices(vp, view, proj);
  rm_frame_world(vp->camera, cam);
  c.eye = rm_vec(cam[3][0], cam[3][1], cam[3][2]);
  c.cull_cw = vp->projection == D3DRMPROJECT_RIGHTHANDPERSPECTIVE ||
              vp->projection == D3DRMPROJECT_RIGHTHANDORTHOGRAPHIC;
  memcpy(&vp->view, view, sizeof(vp->view));
  memcpy(&vp->proj, proj, sizeof(vp->proj));
  rm_identity(parent);
  collect(&c, root, parent, 0);
  if (d->lpVtbl->BeginScene(d) != D3D_OK) {
    free(c.lights);
    return D3DRMERR_BADDEVICE;
  }
  vp->dev->in_scene = 1;
  c.root = root;
  scene_states(&c);
  rm_frame_world(scene->parent, parent);
  draw_frame(&c, scene, parent, NULL, 1, 0);
  d->lpVtbl->SetRenderState(d, D3DRENDERSTATE_TEXTUREHANDLE, 0);
  if (d->lpVtbl->EndScene(d) != D3D_OK)
    hr = D3DRMERR_BADDEVICE;
  vp->dev->in_scene = 0;
  free(c.lights);
  free(c.vb);
  free(c.ib);
  return hr;
}
