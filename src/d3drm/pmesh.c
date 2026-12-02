/* pmesh.c - progressive meshes of Direct3D retained mode.
 *
 * Load reads a mesh from a DirectX file into a mesh builder. The
 * library then calculates an order of edge collapses with quadric error
 * metrics: each collapse moves one vertex onto a neighbor vertex, and
 * removes the triangles that become lines. A level of detail is a count
 * of collapses that apply.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <limits.h>
#include <math.h>

#include "d3drm_int.h"

/* A cost that stops a collapse. */
#define NO_COLLAPSE 1e30

/* Releases a reference to the data of progressive meshes. */
static void data_unref(rm_pmdata *d) {
  if (!d || --d->refs > 0)
    return;
  rm_unref(d->base);
  free(d->tv);
  free(d->tn);
  free(d->tf);
  free(d->parent);
  free(d->step);
  free(d->nfaces);
  free(d);
}

/* Releases the contents of a progressive mesh. */
static void pmesh_free(rm_obj *o) {
  data_unref(((rm_pmesh *)o)->data);
}

/* Makes a progressive mesh without data. */
rm_pmesh *rm_pmesh_new(rm_d3drm *rm) {
  rm_pmesh *pm = (rm_pmesh *)rm_obj_new(rm, RM_KIND_PMESH, sizeof(rm_pmesh),
                                        offsetof(rm_pmesh, if1), "ProgressiveMesh", pmesh_free);
  if (pm) {
    pm->quality = D3DRMRENDER_GOURAUD;
    pm->load_result = D3DRMERR_NOTDONEYET;
  }
  return pm;
}

/* Gives the vertex that a vertex is at a level of detail. */
static int vmap(const rm_pmdata *d, int v, int level) {
  while (d->step[v] < level)
    v = d->parent[v];
  return v;
}

/* ---- The calculation of the collapses ---- */

/* The state of the calculation. */
typedef struct build {
  rm_pmdata *d;
  int nv;
  int *rep;     /* the vertex that a vertex is now (union-find) */
  double *q;    /* 10 values of the quadric of each vertex */
  int **adj;    /* the triangles of each vertex */
  int *nadj, *capadj;
  int *best;    /* the best target of each vertex, or -1 */
  double *cost; /* the cost of the best collapse of each vertex */
} build;

/* Gives the vertex that a vertex is now. */
static int rep(build *b, int v) {
  int r = v;
  while (b->rep[r] != r)
    r = b->rep[r];
  while (b->rep[v] != r) {
    int n = b->rep[v];
    b->rep[v] = r;
    v = n;
  }
  return r;
}

/* Gives the position of a vertex of the mesh builder. */
static D3DVECTOR pos(const build *b, int v) {
  return b->d->base->verts[v].p;
}

/* Gives the normal (not normalized) of a triangle with three
 * vertices. */
static D3DVECTOR tri_normal(const build *b, int a, int c, int e) {
  D3DVECTOR p0 = pos(b, a), p1 = pos(b, c), p2 = pos(b, e);
  D3DVECTOR u = rm_vec(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
  D3DVECTOR w = rm_vec(p2.x - p0.x, p2.y - p0.y, p2.z - p0.z);
  return rm_cross(&u, &w);
}

/* Gives the value of the quadric q at a point. */
static double quadric_at(const double *q, D3DVECTOR p) {
  double x = p.x, y = p.y, z = p.z;
  return q[0] * x * x + 2 * q[1] * x * y + 2 * q[2] * x * z + 2 * q[3] * x + q[4] * y * y +
         2 * q[5] * y * z + 2 * q[6] * y + q[7] * z * z + 2 * q[8] * z + q[9];
}

/* Gives 1 when triangle t is not a line now, and its three vertices. */
static int live(build *b, int t, int v[3]) {
  int k;
  for (k = 0; k < 3; k++)
    v[k] = rep(b, b->d->tv[3 * t + k]);
  return v[0] != v[1] && v[1] != v[2] && v[0] != v[2];
}

/* Gives the cost to move vertex u onto vertex t. A move that turns a
 * triangle over gives NO_COLLAPSE. */
static double move_cost(build *b, int u, int t) {
  double q[10];
  int i, k, v[3];
  for (k = 0; k < 10; k++)
    q[k] = b->q[10 * u + k] + b->q[10 * t + k];
  for (i = 0; i < b->nadj[u]; i++) {
    D3DVECTOR before, after;
    int w[3];
    if (!live(b, b->adj[u][i], v) || v[0] == t || v[1] == t || v[2] == t)
      continue;
    before = tri_normal(b, v[0], v[1], v[2]);
    for (k = 0; k < 3; k++)
      w[k] = v[k] == u ? t : v[k];
    after = tri_normal(b, w[0], w[1], w[2]);
    if (rm_dot(&before, &after) <= 0.0f)
      return NO_COLLAPSE;
  }
  return quadric_at(q, pos(b, t));
}

/* Calculates the best collapse of vertex u. */
static void find_best(build *b, int u) {
  int i, k, v[3];
  b->best[u] = -1;
  b->cost[u] = NO_COLLAPSE;
  for (i = 0; i < b->nadj[u]; i++) {
    if (!live(b, b->adj[u][i], v))
      continue;
    for (k = 0; k < 3; k++) {
      double c;
      if (v[k] == u)
        continue;
      c = move_cost(b, u, v[k]);
      if (c < b->cost[u]) {
        b->cost[u] = c;
        b->best[u] = v[k];
      }
    }
  }
}

/* Adds triangle t to the list of vertex v. Gives -1 when no memory. */
static int add_adj(build *b, int v, int t) {
  if (b->nadj[v] == b->capadj[v]) {
    int cap = b->capadj[v] ? b->capadj[v] * 2 : 8;
    int *n = (int *)realloc(b->adj[v], (size_t)cap * sizeof(int));
    if (!n)
      return -1;
    b->adj[v] = n;
    b->capadj[v] = cap;
  }
  b->adj[v][b->nadj[v]++] = t;
  return 0;
}

/* Adds the plane of each triangle to the quadrics of its vertices. */
static void add_quadrics(build *b) {
  int t, k;
  for (t = 0; t < b->d->ntris; t++) {
    const int *v = &b->d->tv[3 * t];
    D3DVECTOR n = tri_normal(b, v[0], v[1], v[2]), p = pos(b, v[0]);
    double len = sqrt((double)rm_dot(&n, &n)), a, bb, c, dd;
    if (len == 0.0)
      continue;
    a = n.x / len;
    bb = n.y / len;
    c = n.z / len;
    dd = -(a * p.x + bb * p.y + c * p.z);
    for (k = 0; k < 3; k++) {
      double *q = &b->q[10 * v[k]];
      /* The weight is the area of the triangle. */
      double w = len / 2.0;
      q[0] += w * a * a;
      q[1] += w * a * bb;
      q[2] += w * a * c;
      q[3] += w * a * dd;
      q[4] += w * bb * bb;
      q[5] += w * bb * c;
      q[6] += w * bb * dd;
      q[7] += w * c * c;
      q[8] += w * c * dd;
      q[9] += w * dd * dd;
    }
  }
}

/* Calculates the order of the collapses. Gives 0, or -1 when no
 * memory. */
static int collapse_all(rm_pmdata *d) {
  build b;
  int nv = d->base->nverts, i, k, t, faces = d->ntris, ok = -1;
  memset(&b, 0, sizeof(b));
  b.d = d;
  b.nv = nv;
  b.rep = (int *)malloc((size_t)(nv ? nv : 1) * sizeof(int));
  b.q = (double *)calloc((size_t)(nv ? nv : 1) * 10, sizeof(double));
  b.adj = (int **)calloc((size_t)(nv ? nv : 1), sizeof(int *));
  b.nadj = (int *)calloc((size_t)(nv ? nv : 1), sizeof(int));
  b.capadj = (int *)calloc((size_t)(nv ? nv : 1), sizeof(int));
  b.best = (int *)malloc((size_t)(nv ? nv : 1) * sizeof(int));
  b.cost = (double *)malloc((size_t)(nv ? nv : 1) * sizeof(double));
  d->nfaces = (DWORD *)malloc((size_t)(nv + 1) * sizeof(DWORD));
  if (!b.rep || !b.q || !b.adj || !b.nadj || !b.capadj || !b.best || !b.cost || !d->nfaces)
    goto done;
  for (i = 0; i < nv; i++) {
    b.rep[i] = i;
    d->parent[i] = i;
    d->step[i] = INT_MAX;
  }
  for (t = 0; t < d->ntris; t++)
    for (k = 0; k < 3; k++)
      if (add_adj(&b, d->tv[3 * t + k], t))
        goto done;
  add_quadrics(&b);
  for (i = 0; i < nv; i++)
    if (b.nadj[i])
      d->nverts++;
  for (i = 0; i < nv; i++)
    find_best(&b, i);
  d->nfaces[0] = (DWORD)faces;
  /* Each step collapses the vertex with the smallest cost. A mesh keeps
   * at least one triangle. */
  for (;;) {
    int u = -1, v, n;
    for (i = 0; i < nv; i++)
      if (b.rep[i] == i && b.best[i] >= 0 && (u < 0 || b.cost[i] < b.cost[u]))
        u = i;
    if (u < 0)
      break;
    v = b.best[u];
    /* Count the triangles that become lines. */
    n = 0;
    for (i = 0; i < b.nadj[u]; i++) {
      int w[3];
      if (live(&b, b.adj[u][i], w) && (w[0] == v || w[1] == v || w[2] == v))
        n++;
    }
    if (faces - n < 1)
      break;
    faces -= n;
    b.rep[u] = v;
    d->parent[u] = v;
    d->step[u] = d->nsteps++;
    d->nfaces[d->nsteps] = (DWORD)faces;
    for (k = 0; k < 10; k++)
      b.q[10 * v + k] += b.q[10 * u + k];
    for (i = 0; i < b.nadj[u]; i++)
      if (add_adj(&b, v, b.adj[u][i]))
        goto done;
    b.best[u] = -1;
    /* The neighbors of v get new costs. */
    find_best(&b, v);
    for (i = 0; i < b.nadj[v]; i++) {
      int w[3];
      if (!live(&b, b.adj[v][i], w))
        continue;
      for (k = 0; k < 3; k++)
        if (w[k] != v)
          find_best(&b, w[k]);
    }
  }
  ok = 0;
done:
  for (i = 0; b.adj && i < nv; i++)
    free(b.adj[i]);
  free(b.adj);
  free(b.nadj);
  free(b.capadj);
  free(b.rep);
  free(b.q);
  free(b.best);
  free(b.cost);
  return ok;
}

/* Makes the triangles of a mesh builder (fans of its faces) and the
 * order of the collapses. Gives NULL when no memory. */
static rm_pmdata *make_data(rm_mb *mb) {
  rm_pmdata *d = (rm_pmdata *)calloc(1, sizeof(*d));
  int i, k, n = 0, nv = mb->nverts ? mb->nverts : 1;
  if (!d)
    return NULL;
  d->refs = 1;
  d->base = mb;
  rm_ref(mb);
  for (i = 0; i < mb->faces.n; i++) {
    rm_face *f = (rm_face *)mb->faces.v[i];
    if (f->n >= 3)
      n += f->n - 2;
  }
  d->tv = (int *)malloc((size_t)(n ? n : 1) * 3 * sizeof(int));
  d->tn = (int *)malloc((size_t)(n ? n : 1) * 3 * sizeof(int));
  d->tf = (int *)malloc((size_t)(n ? n : 1) * sizeof(int));
  d->parent = (int *)malloc((size_t)nv * sizeof(int));
  d->step = (int *)malloc((size_t)nv * sizeof(int));
  if (!d->tv || !d->tn || !d->tf || !d->parent || !d->step) {
    data_unref(d);
    return NULL;
  }
  for (i = 0; i < mb->faces.n; i++) {
    rm_face *f = (rm_face *)mb->faces.v[i];
    for (k = 1; k + 1 < f->n; k++) {
      int t = d->ntris++, at[3], j;
      at[0] = 0;
      at[1] = k;
      at[2] = k + 1;
      for (j = 0; j < 3; j++) {
        d->tv[3 * t + j] = f->vi[at[j]];
        d->tn[3 * t + j] = f->ni[at[j]] >= 0 && f->ni[at[j]] < mb->nnorms ? f->ni[at[j]] : -1;
      }
      d->tf[t] = i;
    }
  }
  if (collapse_all(d)) {
    data_unref(d);
    return NULL;
  }
  return d;
}

/* ---- The groups of a level of detail ---- */

int rm_pmesh_groups(rm_pmesh *pm, rm_group **out, unsigned *n) {
  const rm_pmdata *d = pm->data;
  rm_group *gs = NULL;
  unsigned ng = 0, g;
  int t, k;
  *out = NULL;
  *n = 0;
  if (!d)
    return -1;
  for (t = 0; t < d->ntris; t++) {
    rm_face *f = (rm_face *)d->base->faces.v[d->tf[t]];
    D3DRMMAPPING map = (f->wrap_u ? D3DRMMAP_WRAPU : 0) | (f->wrap_v ? D3DRMMAP_WRAPV : 0);
    int v[3];
    rm_group *gr = NULL;
    D3DVECTOR fn, e1, e2;
    for (k = 0; k < 3; k++)
      v[k] = vmap(d, d->tv[3 * t + k], pm->level);
    if (v[0] == v[1] || v[1] == v[2] || v[0] == v[2])
      continue;
    /* The group of the material, the texture and the wrap. */
    for (g = 0; g < ng; g++)
      if (gs[g].material == f->material && gs[g].texture == f->texture && gs[g].mapping == map)
        gr = &gs[g];
    if (!gr) {
      rm_group *ngs = (rm_group *)realloc(gs, (ng + 1) * sizeof(*gs));
      if (!ngs)
        goto fail;
      gs = ngs;
      gr = &gs[ng++];
      memset(gr, 0, sizeof(*gr));
      gr->material = f->material;
      gr->texture = f->texture;
      rm_ref(gr->material);
      rm_ref(gr->texture);
      gr->mapping = map;
      gr->color = f->color;
      gr->quality = pm->quality;
      gr->verts = (D3DRMVERTEX *)malloc((size_t)d->ntris * 3 * sizeof(D3DRMVERTEX));
      gr->idx = (unsigned *)malloc((size_t)d->ntris * 4 * sizeof(unsigned));
      if (!gr->verts || !gr->idx)
        goto fail;
    }
    e1 = rm_vec(d->base->verts[v[1]].p.x - d->base->verts[v[0]].p.x,
                d->base->verts[v[1]].p.y - d->base->verts[v[0]].p.y,
                d->base->verts[v[1]].p.z - d->base->verts[v[0]].p.z);
    e2 = rm_vec(d->base->verts[v[2]].p.x - d->base->verts[v[0]].p.x,
                d->base->verts[v[2]].p.y - d->base->verts[v[0]].p.y,
                d->base->verts[v[2]].p.z - d->base->verts[v[0]].p.z);
    fn = rm_norm(rm_cross(&e1, &e2));
    gr->idx[gr->nidx++] = 3;
    for (k = 0; k < 3; k++) {
      const rm_vertex *src = &d->base->verts[v[k]];
      D3DRMVERTEX *o = &gr->verts[gr->nverts];
      int ni = d->tn[3 * t + k];
      o->position = src->p;
      o->normal = ni >= 0 ? d->base->norms[ni] : fn;
      o->tu = src->u;
      o->tv = src->v;
      o->color = d->base->colsrc == D3DRMCOLOR_FROMVERTEX ? src->color : f->color;
      gr->idx[gr->nidx++] = gr->nverts++;
    }
    gr->nfaces++;
  }
  *out = gs;
  *n = ng;
  return 0;
fail:
  rm_groups_free(gs, ng);
  return -1;
}

/* ---- The methods ---- */

/* IDirect3DRMProgressiveMesh::Load: loads a mesh from a DirectX file
 * and calculates the levels of detail. The mesh is at full detail. */
HRESULT rm_pmesh_Load(rm_pmesh *pm, LPVOID src, LPVOID name, D3DRMLOADOPTIONS options,
                      D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) {
  rm_mb *mb = rm_mb_new(pm->hdr.rm);
  rm_pmdata *d;
  HRESULT r;
  if (!mb)
    return D3DRMERR_BADALLOC;
  r = rm_mb_Load(mb, src, name, options, cb, arg);
  if (r != D3DRM_OK) {
    rm_unref(mb);
    pm->load_result = r;
    return r;
  }
  d = make_data(mb);
  rm_unref(mb);
  if (!d) {
    pm->load_result = D3DRMERR_BADALLOC;
    return D3DRMERR_BADALLOC;
  }
  data_unref(pm->data);
  pm->data = d;
  pm->level = 0;
  pm->load_result = D3DRM_OK;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetLoadStatus. Load is complete when it
 * returns. */
HRESULT rm_pmesh_GetLoadStatus(rm_pmesh *pm, LPD3DRMPMESHLOADSTATUS st) {
  if (!st)
    return D3DRMERR_BADVALUE;
  memset(st, 0, sizeof(*st));
  st->dwSize = sizeof(*st);
  st->dwLoadResult = pm->load_result;
  if (pm->data) {
    st->dwVerticesLoaded = pm->data->nverts;
    st->dwFacesLoaded = pm->data->nfaces[0];
    st->dwFlags = D3DRMPMESHSTATUS_VALID | D3DRMPMESHSTATUS_BASEMESHCOMPLETE |
                  D3DRMPMESHSTATUS_COMPLETE | D3DRMPMESHSTATUS_RENDERABLE;
  }
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::SetMinRenderDetail: keeps the value. It
 * has no effect, because Load is complete when it returns. */
HRESULT rm_pmesh_SetMinRenderDetail(rm_pmesh *pm, D3DVALUE value) {
  if (value < 0.0f || value > 1.0f)
    return D3DRMERR_BADVALUE;
  pm->min_detail = value;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::Abort: there is no load to stop. */
HRESULT rm_pmesh_Abort(rm_pmesh *pm, DWORD flags) {
  (void)pm;
  (void)flags;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetFaceDetail: the triangle count at the
 * level of detail. */
HRESULT rm_pmesh_GetFaceDetail(rm_pmesh *pm, LPDWORD count) {
  if (!count)
    return D3DRMERR_BADVALUE;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  *count = pm->data->nfaces[pm->level];
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetVertexDetail: the vertex count at the
 * level of detail. */
HRESULT rm_pmesh_GetVertexDetail(rm_pmesh *pm, LPDWORD count) {
  if (!count)
    return D3DRMERR_BADVALUE;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  *count = pm->data->nverts - (DWORD)pm->level;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::SetFaceDetail: the most detail with at
 * most count triangles (and at least the minimum). */
HRESULT rm_pmesh_SetFaceDetail(rm_pmesh *pm, DWORD count) {
  int k;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  for (k = 0; k < pm->data->nsteps && pm->data->nfaces[k] > count; k++)
    ;
  pm->level = k;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::SetVertexDetail: the most detail with at
 * most count vertices (and at least the minimum). */
HRESULT rm_pmesh_SetVertexDetail(rm_pmesh *pm, DWORD count) {
  DWORD max;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  max = pm->data->nverts;
  pm->level = count >= max ? 0 : (int)(max - count);
  if (pm->level > pm->data->nsteps)
    pm->level = pm->data->nsteps;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetFaceDetailRange. */
HRESULT rm_pmesh_GetFaceDetailRange(rm_pmesh *pm, LPDWORD min_count, LPDWORD max_count) {
  if (!min_count || !max_count)
    return D3DRMERR_BADVALUE;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  *min_count = pm->data->nfaces[pm->data->nsteps];
  *max_count = pm->data->nfaces[0];
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetVertexDetailRange. */
HRESULT rm_pmesh_GetVertexDetailRange(rm_pmesh *pm, LPDWORD min_count, LPDWORD max_count) {
  if (!min_count || !max_count)
    return D3DRMERR_BADVALUE;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  *min_count = pm->data->nverts - (DWORD)pm->data->nsteps;
  *max_count = pm->data->nverts;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetDetail: 0 (the minimum vertices) to 1
 * (all vertices). */
HRESULT rm_pmesh_GetDetail(rm_pmesh *pm, D3DVALUE FAR *detail) {
  if (!detail)
    return D3DRMERR_BADVALUE;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  *detail = pm->data->nsteps ? 1.0f - (D3DVALUE)pm->level / (D3DVALUE)pm->data->nsteps : 1.0f;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::SetDetail: 0 (the minimum vertices) to 1
 * (all vertices). */
HRESULT rm_pmesh_SetDetail(rm_pmesh *pm, D3DVALUE detail) {
  if (detail < 0.0f || detail > 1.0f)
    return D3DRMERR_BADVALUE;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  pm->level = (int)((1.0f - detail) * (D3DVALUE)pm->data->nsteps + 0.5f);
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::RegisterEvents: Load is complete when it
 * returns, so the library does not use the event. */
HRESULT rm_pmesh_RegisterEvents(rm_pmesh *pm, HANDLE event, DWORD flags, DWORD reserved) {
  (void)pm;
  (void)event;
  (void)flags;
  (void)reserved;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::CreateMesh: a mesh of the triangles at
 * the level of detail. */
HRESULT rm_pmesh_CreateMesh(rm_pmesh *pm, rm_mesh **out) {
  rm_mesh *m;
  *out = NULL;
  if (!pm->data)
    return D3DRMERR_NOTDONEYET;
  m = rm_mesh_new(pm->hdr.rm);
  if (!m)
    return D3DRMERR_BADALLOC;
  if (rm_pmesh_groups(pm, &m->groups, &m->ngroups)) {
    rm_unref(m);
    return D3DRMERR_BADALLOC;
  }
  *out = m;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::Duplicate: a progressive mesh with the
 * same data and its own level of detail. */
HRESULT rm_pmesh_Duplicate(rm_pmesh *pm, rm_pmesh **out) {
  rm_pmesh *n = rm_pmesh_new(pm->hdr.rm);
  *out = NULL;
  if (!n)
    return D3DRMERR_BADALLOC;
  n->data = pm->data;
  if (n->data)
    n->data->refs++;
  n->level = pm->level;
  n->quality = pm->quality;
  n->min_detail = pm->min_detail;
  n->load_result = pm->load_result;
  *out = n;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetBox: the box at full detail. */
HRESULT rm_pmesh_GetBox(rm_pmesh *pm, LPD3DRMBOX box) {
  if (!box)
    return D3DRMERR_BADVALUE;
  if (!pm->data || !rm_mb_box(pm->data->base, box))
    return D3DRMERR_BOXNOTSET;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::SetQuality. */
HRESULT rm_pmesh_SetQuality(rm_pmesh *pm, D3DRMRENDERQUALITY quality) {
  pm->quality = quality;
  return D3DRM_OK;
}

/* IDirect3DRMProgressiveMesh::GetQuality. */
HRESULT rm_pmesh_GetQuality(rm_pmesh *pm, LPD3DRMRENDERQUALITY quality) {
  if (!quality)
    return D3DRMERR_BADVALUE;
  *quality = pm->quality;
  return D3DRM_OK;
}

/* IDirect3DRM2::CreateProgressiveMesh: makes an empty progressive
 * mesh. */
HRESULT rm_d3drm_CreateProgressiveMesh(rm_d3drm *rm, rm_pmesh **out) {
  *out = rm_pmesh_new(rm);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}
