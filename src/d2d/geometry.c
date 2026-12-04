/* geometry.c - the geometries of softgfx Direct2D, the geometry sink
 * and the mesh.
 *
 * Each geometry keeps its figures as a path (d2d_path). The operations
 * that make new figures (CombineWithGeometry, Outline, Widen,
 * Tessellate, ComputeArea) cut the area into horizontal slabs: in each
 * slab no edges cross, so the area is a set of trapezoids.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

#define K_RECT 1
#define K_RRECT 2
#define K_ELLIPSE 3
#define K_GROUP 4
#define K_TRANSFORMED 5
#define K_PATH 6

/* A geometry of softgfx. */
typedef struct d2d_geom {
  const void *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  int kind;
  d2d_path path;
  D2D1_RECT_F rect;
  D2D1_ROUNDED_RECT rrect;
  D2D1_ELLIPSE ellipse;
  ID2D1Geometry **src; /* group */
  UINT32 nsrc;
  ID2D1Geometry *source; /* transformed */
  D2D1_MATRIX_3X2_F m;
  int state; /* path: 0 new, 1 open, 2 closed */
} d2d_geom;

/* The geometry sink of a path geometry (and the internal sink). */
typedef struct d2d_sink {
  const ID2D1GeometrySinkVtbl *lpVtbl;
  LONG ref;
  d2d_path *path;
  d2d_geom *owner; /* the path geometry, or NULL */
  int flags;       /* the segment flags */
  HRESULT error;
  int closed;
} d2d_sink;

static const ID2D1RectangleGeometryVtbl rect_vtbl;
static const ID2D1RoundedRectangleGeometryVtbl rrect_vtbl;
static const ID2D1EllipseGeometryVtbl ellipse_vtbl;
static const ID2D1GeometryGroupVtbl group_vtbl;
static const ID2D1TransformedGeometryVtbl transformed_vtbl;
static const ID2D1PathGeometryVtbl pathg_vtbl;
static const ID2D1GeometrySinkVtbl gsink_vtbl;

/* Gives the geometry of softgfx of an interface, or NULL. */
static d2d_geom *impl(ID2D1Geometry *g) {
  const void *v;
  if (!g)
    return NULL;
  v = *(const void *const *)g;
  if (v == &rect_vtbl || v == &rrect_vtbl || v == &ellipse_vtbl || v == &group_vtbl || v == &transformed_vtbl ||
      v == &pathg_vtbl)
    return (d2d_geom *)g;
  return NULL;
}

/* Gives the path of a geometry of softgfx, or NULL. */
const d2d_path *d2d_geometry_path(ID2D1Geometry *g) {
  d2d_geom *o = impl(g);
  return o ? &o->path : NULL;
}

/* Makes a sink that writes to path. */
static void sink_init(d2d_sink *s, d2d_path *path) {
  memset(s, 0, sizeof(*s));
  s->lpVtbl = &gsink_vtbl;
  s->ref = 1;
  s->path = path;
}

/* Gives the figures of any geometry in tmp: the figures of a geometry
 * of softgfx, or the result of Simplify of another geometry. Gives
 * NULL on failure. */
static const d2d_path *any_path(ID2D1Geometry *g, d2d_path *tmp) {
  d2d_sink s;
  const d2d_path *p = d2d_geometry_path(g);
  if (p)
    return p;
  if (!g)
    return NULL;
  memset(tmp, 0, sizeof(*tmp));
  sink_init(&s, tmp);
  if (FAILED(ID2D1Geometry_Simplify(g, D2D1_GEOMETRY_SIMPLIFICATION_OPTION_CUBICS_AND_LINES, NULL,
                                    D2D1_DEFAULT_FLATTENING_TOLERANCE, (ID2D1SimplifiedGeometrySink *)&s))) {
    d2d_path_free(tmp);
    return NULL;
  }
  return tmp;
}

/* Gives the figures of any geometry (see d2d_int.h). */
const d2d_path *d2d_geometry_any_path(ID2D1Geometry *g, d2d_path *tmp) {
  return any_path(g, tmp);
}

/* Gives a usable flatness. */
static float tolerance(float t) {
  return t > 0.0f ? t : D2D1_DEFAULT_FLATTENING_TOLERANCE;
}

/* Gives the flatness for a measure (area, length): finer than the
 * flatness of a drawing, so that the result is near the exact value. */
static float measure_tolerance(float t) {
  t = tolerance(t) / 32.0f;
  return t < 0.0005f ? 0.0005f : t;
}

/* IUnknown and ID2D1Resource of all geometries. */

/* Gives an interface of a geometry. */
static HRESULT geom_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  d2d_geom *g = (d2d_geom *)This;
  const IID *own = NULL;
  const IID *ids[5];
  if (!ppv)
    return E_POINTER;
  switch (g->kind) {
  case K_RECT:
    own = &IID_ID2D1RectangleGeometry;
    break;
  case K_RRECT:
    own = &IID_ID2D1RoundedRectangleGeometry;
    break;
  case K_ELLIPSE:
    own = &IID_ID2D1EllipseGeometry;
    break;
  case K_GROUP:
    own = &IID_ID2D1GeometryGroup;
    break;
  case K_TRANSFORMED:
    own = &IID_ID2D1TransformedGeometry;
    break;
  default:
    own = &IID_ID2D1PathGeometry;
    break;
  }
  ids[0] = own;
  ids[1] = &IID_ID2D1Geometry;
  ids[2] = &IID_ID2D1Resource;
  ids[3] = NULL;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    g->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG geom_AddRef(IUnknown *This) {
  return (ULONG)++((d2d_geom *)This)->ref;
}

/* Removes a reference; frees the geometry at 0. */
static ULONG geom_Release(IUnknown *This) {
  d2d_geom *g = (d2d_geom *)This;
  LONG r = --g->ref;
  UINT32 i;
  if (r)
    return (ULONG)r;
  for (i = 0; i < g->nsrc; i++)
    ID2D1Geometry_Release(g->src[i]);
  free(g->src);
  if (g->source)
    ID2D1Geometry_Release(g->source);
  d2d_path_free(&g->path);
  ID2D1Factory_Release(g->factory);
  free(g);
  return 0;
}

/* Gives the factory of a geometry. */
static void geom_GetFactory(ID2D1Resource *This, ID2D1Factory **f) {
  *f = ((d2d_geom *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Makes a geometry of a kind. */
static d2d_geom *geom_new(ID2D1Factory *f, int kind, const void *vtbl) {
  d2d_geom *g = (d2d_geom *)calloc(1, sizeof(*g));
  if (!g)
    return NULL;
  g->lpVtbl = vtbl;
  g->ref = 1;
  g->factory = f;
  g->kind = kind;
  g->path.fill_mode = D2D1_FILL_MODE_ALTERNATE;
  ID2D1Factory_AddRef(f);
  return g;
}

/* The slab decomposition. */

/* An edge in a slab: its x at the top, the middle and the bottom. */
typedef struct slab_edge {
  float xt, xm, xb;
  int dir, set;
} slab_edge;

/* A function that receives a trapezoid: from y0 to y1, the left side
 * from (l0, y0) to (l1, y1), the right side from (r0, y0) to (r1, y1). */
typedef void (*trap_fn)(void *ctx, float y0, float y1, float l0, float l1, float r0, float r1);

/* Compares two floats. */
static int cmp_float(const void *a, const void *b) {
  float x = *(const float *)a, y = *(const float *)b;
  return x < y ? -1 : x > y;
}

/* Compares two slab edges by their middle x. */
static int cmp_slab(const void *a, const void *b) {
  float x = ((const slab_edge *)a)->xm, y = ((const slab_edge *)b)->xm;
  return x < y ? -1 : x > y;
}

/* Gives the x of an edge at y. */
static float edge_x(const d2d_edge *e, float y) {
  return e->x0 + (y - e->y0) * (e->x1 - e->x0) / (e->y1 - e->y0);
}

/* The combine modes; COMBINE_SELF uses only set 0. */
#define COMBINE_SELF (-1)

/* Gives 1 when a point with the inside states a and b is in the
 * result of mode. */
static int combine(int mode, int a, int b) {
  switch (mode) {
  case D2D1_COMBINE_MODE_UNION:
    return a || b;
  case D2D1_COMBINE_MODE_INTERSECT:
    return a && b;
  case D2D1_COMBINE_MODE_XOR:
    return a != b;
  case D2D1_COMBINE_MODE_EXCLUDE:
    return a && !b;
  default:
    return a;
  }
}

/* Cuts the area of the edge sets A (with the rule wa) and B (rule wb)
 * combined by mode into trapezoids. Gives 0 when no memory. */
static int decompose(const d2d_edges *A, int wa, const d2d_edges *B, int wb, int mode, trap_fn fn, void *ctx) {
  long na = A ? A->n : 0, nb = B ? B->n : 0, n = na + nb, ny = 0, i, j, k;
  const d2d_edge **all;
  float *ys;
  slab_edge *act;
  long capy;
  int ok = 0;
  if (!n)
    return 1;
  all = (const d2d_edge **)malloc((size_t)n * sizeof(*all));
  act = (slab_edge *)malloc((size_t)n * sizeof(*act));
  capy = 2 * n + 16;
  ys = (float *)malloc((size_t)capy * sizeof(float));
  if (!all || !act || !ys)
    goto done;
  for (i = 0; i < na; i++)
    all[i] = &A->e[i];
  for (i = 0; i < nb; i++)
    all[na + i] = &B->e[i];
  for (i = 0; i < n; i++) {
    ys[ny++] = all[i]->y0;
    ys[ny++] = all[i]->y1;
  }
  /* The y of each crossing of two edges (when the count is small). */
  if (n <= 4000) {
    for (i = 0; i < n; i++) {
      for (j = i + 1; j < n; j++) {
        const d2d_edge *e = all[i], *f = all[j];
        float top = e->y0 > f->y0 ? e->y0 : f->y0, bot = e->y1 < f->y1 ? e->y1 : f->y1;
        float d0, d1;
        if (top >= bot)
          continue;
        d0 = edge_x(e, top) - edge_x(f, top);
        d1 = edge_x(e, bot) - edge_x(f, bot);
        if ((d0 < 0.0f && d1 > 0.0f) || (d0 > 0.0f && d1 < 0.0f)) {
          float y = top + (bot - top) * d0 / (d0 - d1);
          if (ny == capy) {
            float *nys = (float *)realloc(ys, (size_t)(capy * 2) * sizeof(float));
            if (!nys)
              goto done;
            ys = nys;
            capy *= 2;
          }
          ys[ny++] = y;
        }
      }
    }
  }
  qsort(ys, (size_t)ny, sizeof(float), cmp_float);
  for (k = 0; k + 1 < ny; k++) {
    float y0 = ys[k], y1 = ys[k + 1], ym;
    long na2 = 0;
    int w0 = 0, w1 = 0, inside = 0;
    float l0 = 0.0f, l1 = 0.0f;
    if (!(y1 - y0 > 1e-6f))
      continue;
    ym = (y0 + y1) * 0.5f;
    for (i = 0; i < n; i++) {
      const d2d_edge *e = all[i];
      if (e->y0 <= ym && ym < e->y1) {
        act[na2].xt = edge_x(e, y0);
        act[na2].xm = edge_x(e, ym);
        act[na2].xb = edge_x(e, y1);
        act[na2].dir = e->dir;
        act[na2].set = i >= na;
        na2++;
      }
    }
    qsort(act, (size_t)na2, sizeof(*act), cmp_slab);
    for (i = 0; i < na2; i++) {
      int now;
      if (act[i].set)
        w1 += act[i].dir;
      else
        w0 += act[i].dir;
      now = combine(mode, wa ? w0 != 0 : (w0 & 1), wb ? w1 != 0 : (w1 & 1));
      if (now && !inside) {
        l0 = act[i].xt;
        l1 = act[i].xb;
      } else if (!now && inside) {
        fn(ctx, y0, y1, l0, l1, act[i].xt, act[i].xb);
      }
      inside = now;
    }
  }
  ok = 1;
done:
  free(all);
  free(act);
  free(ys);
  return ok;
}

/* Sends a trapezoid to a simplified sink as a closed figure. */
static void trap_to_sink(void *ctx, float y0, float y1, float l0, float l1, float r0, float r1) {
  ID2D1SimplifiedGeometrySink *s = (ID2D1SimplifiedGeometrySink *)ctx;
  D2D1_POINT_2F p[3], st;
  st.x = l0;
  st.y = y0;
  p[0].x = r0;
  p[0].y = y0;
  p[1].x = r1;
  p[1].y = y1;
  p[2].x = l1;
  p[2].y = y1;
  ID2D1SimplifiedGeometrySink_BeginFigure(s, st, D2D1_FIGURE_BEGIN_FILLED);
  ID2D1SimplifiedGeometrySink_AddLines(s, p, 3);
  ID2D1SimplifiedGeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED);
}

/* Sends a trapezoid to a tessellation sink as two triangles. */
static void trap_to_triangles(void *ctx, float y0, float y1, float l0, float l1, float r0, float r1) {
  ID2D1TessellationSink *s = (ID2D1TessellationSink *)ctx;
  D2D1_TRIANGLE t[2];
  UINT32 n = 0;
  if (r0 > l0) {
    t[n].point1.x = l0;
    t[n].point1.y = y0;
    t[n].point2.x = r0;
    t[n].point2.y = y0;
    t[n].point3.x = r1;
    t[n].point3.y = y1;
    n++;
  }
  if (r1 > l1) {
    t[n].point1.x = l0;
    t[n].point1.y = y0;
    t[n].point2.x = r1;
    t[n].point2.y = y1;
    t[n].point3.x = l1;
    t[n].point3.y = y1;
    n++;
  }
  if (n)
    ID2D1TessellationSink_AddTriangles(s, t, n);
}

/* Adds the area of a trapezoid. */
static void trap_area(void *ctx, float y0, float y1, float l0, float l1, float r0, float r1) {
  *(double *)ctx += (double)(y1 - y0) * ((r0 - l0) + (r1 - l1)) / 2.0;
}

/* Makes the fill edges of a geometry with the transform m. */
static int fill_edges(ID2D1Geometry *g, const D2D1_MATRIX_3X2_F *m, float tol, d2d_edges *E, int *winding) {
  d2d_path tmp;
  const d2d_path *p = any_path(g, &tmp);
  d2d_edges_init(E);
  if (!p)
    return 0;
  d2d_edges_fill_path(E, p, m, tol);
  *winding = p->fill_mode == D2D1_FILL_MODE_WINDING;
  if (p == &tmp)
    d2d_path_free(&tmp);
  return !E->error;
}

/* Makes the stroke edges of a geometry. */
static int stroke_edges(ID2D1Geometry *g, float w, ID2D1StrokeStyle *style, const D2D1_MATRIX_3X2_F *m, float tol,
                        d2d_edges *E) {
  d2d_path tmp;
  const d2d_path *p = any_path(g, &tmp);
  d2d_edges_init(E);
  if (!p)
    return 0;
  d2d_stroke_path(E, p, w, d2d_stroke_style_props(style), m, tol);
  if (p == &tmp)
    d2d_path_free(&tmp);
  return !E->error;
}

/* ID2D1Geometry. */

/* Gives the bounds of the geometry changed by m. */
static HRESULT geom_GetBounds(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *m, D2D1_RECT_F *b) {
  if (!b)
    return E_INVALIDARG;
  d2d_path_bounds(&((d2d_geom *)This)->path, m, b);
  return S_OK;
}

/* Gives the bounds of the stroke of the geometry. */
static HRESULT geom_GetWidenedBounds(ID2D1Geometry *This, FLOAT w, ID2D1StrokeStyle *style,
                                     const D2D1_MATRIX_3X2_F *m, FLOAT tol, D2D1_RECT_F *b) {
  d2d_edges E;
  if (!b)
    return E_INVALIDARG;
  if (!stroke_edges(This, w, style, m, tolerance(tol), &E)) {
    d2d_edges_free(&E);
    return E_OUTOFMEMORY;
  }
  b->left = E.minx;
  b->top = E.miny;
  b->right = E.maxx;
  b->bottom = E.maxy;
  d2d_edges_free(&E);
  return S_OK;
}

/* Tells if the stroke contains a point. */
static HRESULT geom_StrokeContainsPoint(ID2D1Geometry *This, D2D1_POINT_2F pt, FLOAT w, ID2D1StrokeStyle *style,
                                        const D2D1_MATRIX_3X2_F *m, FLOAT tol, BOOL *contains) {
  d2d_edges E;
  if (!contains)
    return E_INVALIDARG;
  if (!stroke_edges(This, w, style, m, tolerance(tol), &E)) {
    d2d_edges_free(&E);
    return E_OUTOFMEMORY;
  }
  *contains = d2d_edges_contain(&E, 1, pt.x, pt.y) ? TRUE : FALSE;
  d2d_edges_free(&E);
  return S_OK;
}

/* Tells if the area contains a point. */
static HRESULT geom_FillContainsPoint(ID2D1Geometry *This, D2D1_POINT_2F pt, const D2D1_MATRIX_3X2_F *m, FLOAT tol,
                                      BOOL *contains) {
  d2d_edges E;
  int w = 0;
  if (!contains)
    return E_INVALIDARG;
  if (!fill_edges(This, m, tolerance(tol), &E, &w)) {
    d2d_edges_free(&E);
    return E_OUTOFMEMORY;
  }
  *contains = d2d_edges_contain(&E, w, pt.x, pt.y) ? TRUE : FALSE;
  d2d_edges_free(&E);
  return S_OK;
}

/* Counts the area of the two sets of a comparison. */
typedef struct cmp_ctx {
  double a_only, b_only, both;
} cmp_ctx;

/* Adds the area of an A-only trapezoid. */
static void trap_a(void *ctx, float y0, float y1, float l0, float l1, float r0, float r1) {
  trap_area(&((cmp_ctx *)ctx)->a_only, y0, y1, l0, l1, r0, r1);
}

/* Adds the area of a B-only trapezoid. */
static void trap_b(void *ctx, float y0, float y1, float l0, float l1, float r0, float r1) {
  trap_area(&((cmp_ctx *)ctx)->b_only, y0, y1, l0, l1, r0, r1);
}

/* Adds the area of a trapezoid of the two. */
static void trap_ab(void *ctx, float y0, float y1, float l0, float l1, float r0, float r1) {
  trap_area(&((cmp_ctx *)ctx)->both, y0, y1, l0, l1, r0, r1);
}

/* Compares the area of this geometry with the area of another. */
static HRESULT geom_CompareWithGeometry(ID2D1Geometry *This, ID2D1Geometry *input, const D2D1_MATRIX_3X2_F *m,
                                        FLOAT tol, D2D1_GEOMETRY_RELATION *rel) {
  d2d_edges A, B;
  int wa = 0, wb = 0;
  cmp_ctx c;
  double eps;
  if (!rel || !input)
    return E_INVALIDARG;
  *rel = D2D1_GEOMETRY_RELATION_UNKNOWN;
  tol = tolerance(tol);
  if (!fill_edges(This, NULL, tol, &A, &wa) || !fill_edges(input, m, tol, &B, &wb)) {
    d2d_edges_free(&A);
    d2d_edges_free(&B);
    return E_OUTOFMEMORY;
  }
  memset(&c, 0, sizeof(c));
  decompose(&A, wa, &B, wb, D2D1_COMBINE_MODE_EXCLUDE, trap_a, &c);
  decompose(&B, wb, &A, wa, D2D1_COMBINE_MODE_EXCLUDE, trap_b, &c);
  decompose(&A, wa, &B, wb, D2D1_COMBINE_MODE_INTERSECT, trap_ab, &c);
  eps = 1e-3 * (c.a_only + c.b_only + c.both) + 1e-6;
  if (c.both <= eps)
    *rel = D2D1_GEOMETRY_RELATION_DISJOINT;
  else if (c.a_only <= eps)
    *rel = D2D1_GEOMETRY_RELATION_IS_CONTAINED;
  else if (c.b_only <= eps)
    *rel = D2D1_GEOMETRY_RELATION_CONTAINS;
  else
    *rel = D2D1_GEOMETRY_RELATION_OVERLAP;
  d2d_edges_free(&A);
  d2d_edges_free(&B);
  return S_OK;
}

/* Sends the figures of a path to a sink, as lines or as lines and
 * curves. */
static HRESULT send_path(const d2d_path *p, int lines, const D2D1_MATRIX_3X2_F *m, float tol,
                         ID2D1SimplifiedGeometrySink *s) {
  long f, i;
  d2d_poly pl;
  memset(&pl, 0, sizeof(pl));
  ID2D1SimplifiedGeometrySink_SetFillMode(s, p->fill_mode);
  for (f = 0; f < p->nfig; f++) {
    const d2d_fig *fg = &p->figs[f];
    d2d_pt st = d2d_mat_apply(m, fg->start);
    D2D1_POINT_2F sp;
    sp.x = st.x;
    sp.y = st.y;
    if (lines) {
      if (!d2d_flatten_fig(p, f, m, tol, &pl))
        break;
      ID2D1SimplifiedGeometrySink_BeginFigure(s, sp, fg->hollow ? D2D1_FIGURE_BEGIN_HOLLOW : D2D1_FIGURE_BEGIN_FILLED);
      if (pl.n > 1)
        ID2D1SimplifiedGeometrySink_AddLines(s, (const D2D1_POINT_2F *)(pl.pts + 1), (UINT32)(pl.n - 1));
    } else {
      ID2D1SimplifiedGeometrySink_BeginFigure(s, sp, fg->hollow ? D2D1_FIGURE_BEGIN_HOLLOW : D2D1_FIGURE_BEGIN_FILLED);
      for (i = 0; i < fg->nseg; i++) {
        const d2d_seg *sg = &p->segs[fg->first + i];
        if (sg->type == D2D_SEG_LINE) {
          d2d_pt q = d2d_mat_apply(m, sg->p[0]);
          D2D1_POINT_2F dq;
          dq.x = q.x;
          dq.y = q.y;
          ID2D1SimplifiedGeometrySink_AddLines(s, &dq, 1);
        } else {
          D2D1_BEZIER_SEGMENT b;
          d2d_pt q0 = d2d_mat_apply(m, sg->p[0]), q1 = d2d_mat_apply(m, sg->p[1]), q2 = d2d_mat_apply(m, sg->p[2]);
          b.point1.x = q0.x;
          b.point1.y = q0.y;
          b.point2.x = q1.x;
          b.point2.y = q1.y;
          b.point3.x = q2.x;
          b.point3.y = q2.y;
          ID2D1SimplifiedGeometrySink_AddBeziers(s, &b, 1);
        }
      }
    }
    ID2D1SimplifiedGeometrySink_EndFigure(s, fg->closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
  }
  d2d_poly_free(&pl);
  return S_OK;
}

/* Gives the figures of the geometry, changed by m, to a sink. */
static HRESULT geom_Simplify(ID2D1Geometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION opt,
                             const D2D1_MATRIX_3X2_F *m, FLOAT tol, ID2D1SimplifiedGeometrySink *s) {
  if (!s)
    return E_INVALIDARG;
  return send_path(&((d2d_geom *)This)->path, opt == D2D1_GEOMETRY_SIMPLIFICATION_OPTION_LINES, m,
                   tolerance(tol), s);
}

/* Gives triangles that cover the area. */
static HRESULT geom_Tessellate(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *m, FLOAT tol,
                               ID2D1TessellationSink *s) {
  d2d_edges E;
  int w = 0;
  if (!s)
    return E_INVALIDARG;
  if (!fill_edges(This, m, tolerance(tol), &E, &w) || !decompose(&E, w, NULL, 0, COMBINE_SELF, trap_to_triangles, s)) {
    d2d_edges_free(&E);
    return E_OUTOFMEMORY;
  }
  d2d_edges_free(&E);
  return S_OK;
}

/* Combines the area with the area of another geometry. */
static HRESULT geom_CombineWithGeometry(ID2D1Geometry *This, ID2D1Geometry *input, D2D1_COMBINE_MODE mode,
                                        const D2D1_MATRIX_3X2_F *m, FLOAT tol, ID2D1SimplifiedGeometrySink *s) {
  d2d_edges A, B;
  int wa = 0, wb = 0;
  HRESULT hr = S_OK;
  if (!s || !input)
    return E_INVALIDARG;
  tol = tolerance(tol);
  if (!fill_edges(This, NULL, tol, &A, &wa) || !fill_edges(input, m, tol, &B, &wb)) {
    hr = E_OUTOFMEMORY;
  } else {
    ID2D1SimplifiedGeometrySink_SetFillMode(s, D2D1_FILL_MODE_WINDING);
    if (!decompose(&A, wa, &B, wb, mode, trap_to_sink, s))
      hr = E_OUTOFMEMORY;
  }
  d2d_edges_free(&A);
  d2d_edges_free(&B);
  return hr;
}

/* Gives the area without overlaps, as figures. */
static HRESULT geom_Outline(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *m, FLOAT tol,
                            ID2D1SimplifiedGeometrySink *s) {
  d2d_edges E;
  int w = 0;
  HRESULT hr = S_OK;
  if (!s)
    return E_INVALIDARG;
  if (!fill_edges(This, m, tolerance(tol), &E, &w)) {
    hr = E_OUTOFMEMORY;
  } else {
    ID2D1SimplifiedGeometrySink_SetFillMode(s, D2D1_FILL_MODE_WINDING);
    if (!decompose(&E, w, NULL, 0, COMBINE_SELF, trap_to_sink, s))
      hr = E_OUTOFMEMORY;
  }
  d2d_edges_free(&E);
  return hr;
}

/* Gives the area. */
static HRESULT geom_ComputeArea(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *m, FLOAT tol, FLOAT *area) {
  d2d_edges E;
  int w = 0;
  double a = 0.0;
  if (!area)
    return E_INVALIDARG;
  if (!fill_edges(This, m, measure_tolerance(tol), &E, &w) ||
      !decompose(&E, w, NULL, 0, COMBINE_SELF, trap_area, &a)) {
    d2d_edges_free(&E);
    return E_OUTOFMEMORY;
  }
  d2d_edges_free(&E);
  *area = (float)a;
  return S_OK;
}

/* Walks the lines of the figures. When at is 0 or more, stops at that
 * length and gives the point and the direction. Gives the length. */
static double walk(const d2d_path *p, const D2D1_MATRIX_3X2_F *m, float tol, double at, D2D1_POINT_2F *pt,
                   D2D1_POINT_2F *dir) {
  d2d_poly pl;
  double total = 0.0;
  long f, i;
  int have = 0;
  d2d_pt lp = {0.0f, 0.0f}, ld = {1.0f, 0.0f};
  memset(&pl, 0, sizeof(pl));
  for (f = 0; f < p->nfig; f++) {
    long nseg;
    if (!d2d_flatten_fig(p, f, m, tol, &pl))
      break;
    nseg = pl.closed ? pl.n : pl.n - 1;
    if (pl.n && !have) {
      lp = pl.pts[0];
      have = 1;
    }
    for (i = 0; i < nseg; i++) {
      d2d_pt a = pl.pts[i], b = pl.pts[(i + 1) % pl.n];
      double len = sqrt((double)(b.x - a.x) * (b.x - a.x) + (double)(b.y - a.y) * (b.y - a.y));
      if (len <= 0.0)
        continue;
      ld.x = (float)((b.x - a.x) / len);
      ld.y = (float)((b.y - a.y) / len);
      if (at >= 0.0 && total + len >= at) {
        double t = (at - total) / len;
        lp.x = (float)(a.x + (b.x - a.x) * t);
        lp.y = (float)(a.y + (b.y - a.y) * t);
        total = at;
        goto out;
      }
      total += len;
      lp = b;
    }
  }
out:
  if (pt) {
    pt->x = lp.x;
    pt->y = lp.y;
  }
  if (dir) {
    dir->x = ld.x;
    dir->y = ld.y;
  }
  d2d_poly_free(&pl);
  return total;
}

/* Gives the length of the figures. */
static HRESULT geom_ComputeLength(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *m, FLOAT tol, FLOAT *length) {
  if (!length)
    return E_INVALIDARG;
  *length = (float)walk(&((d2d_geom *)This)->path, m, measure_tolerance(tol), -1.0, NULL, NULL);
  return S_OK;
}

/* Gives the point and the direction at a length along the figures. */
static HRESULT geom_ComputePointAtLength(ID2D1Geometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *m, FLOAT tol,
                                         D2D1_POINT_2F *pt, D2D1_POINT_2F *dir) {
  walk(&((d2d_geom *)This)->path, m, measure_tolerance(tol), length < 0.0f ? 0.0 : length, pt, dir);
  return S_OK;
}

/* Gives the area of the stroke, as figures. */
static HRESULT geom_Widen(ID2D1Geometry *This, FLOAT w, ID2D1StrokeStyle *style, const D2D1_MATRIX_3X2_F *m,
                          FLOAT tol, ID2D1SimplifiedGeometrySink *s) {
  d2d_edges E;
  HRESULT hr = S_OK;
  if (!s)
    return E_INVALIDARG;
  if (!stroke_edges(This, w, style, m, tolerance(tol), &E)) {
    hr = E_OUTOFMEMORY;
  } else {
    ID2D1SimplifiedGeometrySink_SetFillMode(s, D2D1_FILL_MODE_WINDING);
    if (!decompose(&E, 1, NULL, 0, COMBINE_SELF, trap_to_sink, s))
      hr = E_OUTOFMEMORY;
  }
  d2d_edges_free(&E);
  return hr;
}

/* The kinds of geometries. */

/* Gives the rectangle. */
static void rg_GetRect(ID2D1RectangleGeometry *This, D2D1_RECT_F *r) {
  *r = ((d2d_geom *)This)->rect;
}

/* Gives the rounded rectangle. */
static void rrg_GetRoundedRect(ID2D1RoundedRectangleGeometry *This, D2D1_ROUNDED_RECT *r) {
  *r = ((d2d_geom *)This)->rrect;
}

/* Gives the ellipse. */
static void eg_GetEllipse(ID2D1EllipseGeometry *This, D2D1_ELLIPSE *e) {
  *e = ((d2d_geom *)This)->ellipse;
}

/* Gives the fill mode of a group. */
static D2D1_FILL_MODE gg_GetFillMode(ID2D1GeometryGroup *This) {
  return ((d2d_geom *)This)->path.fill_mode;
}

/* Gives the number of geometries of a group. */
static UINT32 gg_GetSourceGeometryCount(ID2D1GeometryGroup *This) {
  return ((d2d_geom *)This)->nsrc;
}

/* Gives the geometries of a group, with a reference for each. */
static void gg_GetSourceGeometries(ID2D1GeometryGroup *This, ID2D1Geometry **g, UINT32 n) {
  d2d_geom *o = (d2d_geom *)This;
  UINT32 i;
  for (i = 0; i < n; i++) {
    g[i] = i < o->nsrc ? o->src[i] : NULL;
    if (g[i])
      ID2D1Geometry_AddRef(g[i]);
  }
}

/* Gives the source of a transformed geometry, with a reference. */
static void tg_GetSourceGeometry(ID2D1TransformedGeometry *This, ID2D1Geometry **g) {
  *g = ((d2d_geom *)This)->source;
  ID2D1Geometry_AddRef(*g);
}

/* Gives the transform of a transformed geometry. */
static void tg_GetTransform(ID2D1TransformedGeometry *This, D2D1_MATRIX_3X2_F *m) {
  *m = ((d2d_geom *)This)->m;
}

/* Opens a path geometry for its figures. A path geometry opens only
 * one time. */
static HRESULT pg_Open(ID2D1PathGeometry *This, ID2D1GeometrySink **out) {
  d2d_geom *g = (d2d_geom *)This;
  d2d_sink *s;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (g->state != 0)
    return D2DERR_WRONG_STATE;
  s = (d2d_sink *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  sink_init(s, &g->path);
  s->owner = g;
  g->ref++;
  g->state = 1;
  *out = (ID2D1GeometrySink *)s;
  return S_OK;
}

/* Sends the figures to a geometry sink. */
static HRESULT pg_Stream(ID2D1PathGeometry *This, ID2D1GeometrySink *s) {
  d2d_geom *g = (d2d_geom *)This;
  if (g->state != 2)
    return D2DERR_WRONG_STATE;
  if (!s)
    return E_INVALIDARG;
  return send_path(&g->path, 0, NULL, D2D1_DEFAULT_FLATTENING_TOLERANCE, (ID2D1SimplifiedGeometrySink *)s);
}

/* Gives the number of segments. */
static HRESULT pg_GetSegmentCount(ID2D1PathGeometry *This, UINT32 *count) {
  d2d_geom *g = (d2d_geom *)This;
  if (g->state != 2)
    return D2DERR_WRONG_STATE;
  if (!count)
    return E_INVALIDARG;
  *count = (UINT32)g->path.nseg;
  return S_OK;
}

/* Gives the number of figures. */
static HRESULT pg_GetFigureCount(ID2D1PathGeometry *This, UINT32 *count) {
  d2d_geom *g = (d2d_geom *)This;
  if (g->state != 2)
    return D2DERR_WRONG_STATE;
  if (!count)
    return E_INVALIDARG;
  *count = (UINT32)g->path.nfig;
  return S_OK;
}

/* The geometry sink. */

/* Gives an interface of the sink. */
static HRESULT sink_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1GeometrySink, &IID_ID2D1SimplifiedGeometrySink, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ((d2d_sink *)This)->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG sink_AddRef(IUnknown *This) {
  return (ULONG)++((d2d_sink *)This)->ref;
}

/* Removes a reference. A sink of a path geometry is freed at 0; an
 * internal sink is not. */
static ULONG sink_Release(IUnknown *This) {
  d2d_sink *s = (d2d_sink *)This;
  LONG r = --s->ref;
  if (!r && s->owner) {
    if (!s->closed) {
      /* The figures are lost when the sink goes without Close. */
      s->owner->state = 2;
      d2d_path_clear(&s->owner->path);
    }
    geom_Release((IUnknown *)s->owner);
    free(s);
  }
  return (ULONG)(r < 0 ? 0 : r);
}

/* Sets the fill mode. */
static void sink_SetFillMode(ID2D1SimplifiedGeometrySink *This, D2D1_FILL_MODE mode) {
  d2d_sink *s = (d2d_sink *)This;
  if (!s->closed)
    s->path->fill_mode = mode;
}

/* Sets the flags of the next segments. */
static void sink_SetSegmentFlags(ID2D1SimplifiedGeometrySink *This, D2D1_PATH_SEGMENT flags) {
  ((d2d_sink *)This)->flags = (int)flags;
}

/* Gives a point. */
static d2d_pt to_pt(D2D1_POINT_2F p) {
  d2d_pt r;
  r.x = p.x;
  r.y = p.y;
  return r;
}

/* Starts a figure. */
static void sink_BeginFigure(ID2D1SimplifiedGeometrySink *This, D2D1_POINT_2F start, D2D1_FIGURE_BEGIN begin) {
  d2d_sink *s = (d2d_sink *)This;
  if (s->closed)
    return;
  if (s->path->open_fig) {
    s->error = D2DERR_WRONG_STATE;
    return;
  }
  d2d_path_begin(s->path, to_pt(start), begin == D2D1_FIGURE_BEGIN_HOLLOW);
}

/* Adds lines. */
static void sink_AddLines(ID2D1SimplifiedGeometrySink *This, const D2D1_POINT_2F *pts, UINT32 n) {
  d2d_sink *s = (d2d_sink *)This;
  UINT32 i;
  if (s->closed || !s->path->open_fig) {
    s->error = D2DERR_WRONG_STATE;
    return;
  }
  for (i = 0; i < n; i++)
    d2d_path_line(s->path, to_pt(pts[i]), s->flags);
}

/* Adds cubic curves. */
static void sink_AddBeziers(ID2D1SimplifiedGeometrySink *This, const D2D1_BEZIER_SEGMENT *b, UINT32 n) {
  d2d_sink *s = (d2d_sink *)This;
  UINT32 i;
  if (s->closed || !s->path->open_fig) {
    s->error = D2DERR_WRONG_STATE;
    return;
  }
  for (i = 0; i < n; i++)
    d2d_path_cubic(s->path, to_pt(b[i].point1), to_pt(b[i].point2), to_pt(b[i].point3), s->flags);
}

/* Ends the figure. */
static void sink_EndFigure(ID2D1SimplifiedGeometrySink *This, D2D1_FIGURE_END end) {
  d2d_sink *s = (d2d_sink *)This;
  if (s->closed || !s->path->open_fig) {
    s->error = D2DERR_WRONG_STATE;
    return;
  }
  d2d_path_end(s->path, end == D2D1_FIGURE_END_CLOSED);
}

/* Ends the sink. The path geometry is then ready. */
static HRESULT sink_Close(ID2D1SimplifiedGeometrySink *This) {
  d2d_sink *s = (d2d_sink *)This;
  if (s->closed)
    return D2DERR_WRONG_STATE;
  s->closed = 1;
  if (s->owner)
    s->owner->state = 2;
  if (s->path->open_fig) {
    d2d_path_end(s->path, 0);
    if (!s->error)
      s->error = D2DERR_WRONG_STATE;
  }
  if (s->path->error)
    return E_OUTOFMEMORY;
  return s->error;
}

/* Adds a line. */
static void sink_AddLine(ID2D1GeometrySink *This, D2D1_POINT_2F p) {
  sink_AddLines((ID2D1SimplifiedGeometrySink *)This, &p, 1);
}

/* Adds a cubic curve. */
static void sink_AddBezier(ID2D1GeometrySink *This, const D2D1_BEZIER_SEGMENT *b) {
  sink_AddBeziers((ID2D1SimplifiedGeometrySink *)This, b, 1);
}

/* Adds quadratic curves. */
static void sink_AddQuadraticBeziers(ID2D1GeometrySink *This, const D2D1_QUADRATIC_BEZIER_SEGMENT *b, UINT32 n) {
  d2d_sink *s = (d2d_sink *)This;
  UINT32 i;
  if (s->closed || !s->path->open_fig) {
    s->error = D2DERR_WRONG_STATE;
    return;
  }
  for (i = 0; i < n; i++)
    d2d_path_quad(s->path, to_pt(b[i].point1), to_pt(b[i].point2), s->flags);
}

/* Adds a quadratic curve. */
static void sink_AddQuadraticBezier(ID2D1GeometrySink *This, const D2D1_QUADRATIC_BEZIER_SEGMENT *b) {
  sink_AddQuadraticBeziers(This, b, 1);
}

/* Adds an elliptic arc. */
static void sink_AddArc(ID2D1GeometrySink *This, const D2D1_ARC_SEGMENT *arc) {
  d2d_sink *s = (d2d_sink *)This;
  if (s->closed || !s->path->open_fig) {
    s->error = D2DERR_WRONG_STATE;
    return;
  }
  d2d_path_arc(s->path, arc, s->flags);
}

#include "geometry_thunks.h"

/* Makes a rectangle geometry. */
HRESULT d2d_create_rect_geometry(ID2D1Factory *f, const D2D1_RECT_F *r, ID2D1RectangleGeometry **out) {
  d2d_geom *g;
  if (!out || !r)
    return E_INVALIDARG;
  *out = NULL;
  g = geom_new(f, K_RECT, &rect_vtbl);
  if (!g)
    return E_OUTOFMEMORY;
  g->rect = *r;
  d2d_path_rect(&g->path, r);
  *out = (ID2D1RectangleGeometry *)g;
  return S_OK;
}

/* Makes a rounded rectangle geometry. */
HRESULT d2d_create_rrect_geometry(ID2D1Factory *f, const D2D1_ROUNDED_RECT *r, ID2D1RoundedRectangleGeometry **out) {
  d2d_geom *g;
  if (!out || !r)
    return E_INVALIDARG;
  *out = NULL;
  g = geom_new(f, K_RRECT, &rrect_vtbl);
  if (!g)
    return E_OUTOFMEMORY;
  g->rrect = *r;
  d2d_path_rounded_rect(&g->path, r);
  *out = (ID2D1RoundedRectangleGeometry *)g;
  return S_OK;
}

/* Makes an ellipse geometry. */
HRESULT d2d_create_ellipse_geometry(ID2D1Factory *f, const D2D1_ELLIPSE *e, ID2D1EllipseGeometry **out) {
  d2d_geom *g;
  if (!out || !e)
    return E_INVALIDARG;
  *out = NULL;
  g = geom_new(f, K_ELLIPSE, &ellipse_vtbl);
  if (!g)
    return E_OUTOFMEMORY;
  g->ellipse = *e;
  d2d_path_ellipse(&g->path, e);
  *out = (ID2D1EllipseGeometry *)g;
  return S_OK;
}

/* Makes a geometry group: the figures of all the geometries with one
 * fill mode. */
HRESULT d2d_create_group_geometry(ID2D1Factory *f, D2D1_FILL_MODE mode, ID2D1Geometry **src, UINT32 n,
                                  ID2D1GeometryGroup **out) {
  d2d_geom *g;
  UINT32 i;
  if (!out || (n && !src))
    return E_INVALIDARG;
  *out = NULL;
  g = geom_new(f, K_GROUP, &group_vtbl);
  if (!g)
    return E_OUTOFMEMORY;
  g->src = (ID2D1Geometry **)calloc(n ? n : 1, sizeof(*g->src));
  if (!g->src) {
    geom_Release((IUnknown *)g);
    return E_OUTOFMEMORY;
  }
  for (i = 0; i < n; i++) {
    d2d_path tmp;
    const d2d_path *p = any_path(src[i], &tmp);
    g->src[g->nsrc++] = src[i];
    ID2D1Geometry_AddRef(src[i]);
    if (p) {
      d2d_path_append(&g->path, p, NULL);
      if (p == &tmp)
        d2d_path_free(&tmp);
    }
  }
  g->path.fill_mode = mode;
  *out = (ID2D1GeometryGroup *)g;
  return S_OK;
}

/* Makes a transformed geometry. */
HRESULT d2d_create_transformed_geometry(ID2D1Factory *f, ID2D1Geometry *src, const D2D1_MATRIX_3X2_F *m,
                                        ID2D1TransformedGeometry **out) {
  d2d_geom *g;
  d2d_path tmp;
  const d2d_path *p;
  if (!out || !src || !m)
    return E_INVALIDARG;
  *out = NULL;
  g = geom_new(f, K_TRANSFORMED, &transformed_vtbl);
  if (!g)
    return E_OUTOFMEMORY;
  g->source = src;
  ID2D1Geometry_AddRef(src);
  g->m = *m;
  p = any_path(src, &tmp);
  if (p) {
    d2d_path_append(&g->path, p, m);
    g->path.fill_mode = p->fill_mode;
    if (p == &tmp)
      d2d_path_free(&tmp);
  }
  *out = (ID2D1TransformedGeometry *)g;
  return S_OK;
}

/* Makes an empty path geometry. */
HRESULT d2d_create_path_geometry(ID2D1Factory *f, ID2D1PathGeometry **out) {
  d2d_geom *g;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  g = geom_new(f, K_PATH, &pathg_vtbl);
  if (!g)
    return E_OUTOFMEMORY;
  *out = (ID2D1PathGeometry *)g;
  return S_OK;
}

/* Makes a closed path geometry that takes the figures of p. */
HRESULT d2d_path_geometry_from(ID2D1Factory *f, d2d_path *p, ID2D1PathGeometry **out) {
  HRESULT hr = d2d_create_path_geometry(f, out);
  if (FAILED(hr))
    return hr;
  ((d2d_geom *)*out)->path = *p;
  ((d2d_geom *)*out)->state = 2;
  memset(p, 0, sizeof(*p));
  return S_OK;
}

/* The mesh. */

typedef struct d2d_mesh {
  const ID2D1MeshVtbl *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  D2D1_TRIANGLE *tri;
  UINT32 n, cap;
  int opened;
} d2d_mesh;

/* The tessellation sink of a mesh. */
typedef struct d2d_tsink {
  const ID2D1TessellationSinkVtbl *lpVtbl;
  LONG ref;
  d2d_mesh *mesh;
  int closed;
} d2d_tsink;

static const ID2D1MeshVtbl mesh_vtbl;

/* Gives the triangles of a mesh of softgfx. */
const D2D1_TRIANGLE *d2d_mesh_triangles(ID2D1Mesh *m, UINT32 *count) {
  d2d_mesh *o = (d2d_mesh *)m;
  if (!m || m->lpVtbl != &mesh_vtbl) {
    *count = 0;
    return NULL;
  }
  *count = o->n;
  return o->tri;
}

/* Gives an interface of a mesh. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE mesh_QueryInterface(ID2D1Mesh *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1Mesh, &IID_ID2D1Resource, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ((d2d_mesh *)This)->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE mesh_AddRef(ID2D1Mesh *This) {
  return (ULONG)++((d2d_mesh *)This)->ref;
}

/* Removes a reference; frees the mesh at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE mesh_Release(ID2D1Mesh *This) {
  d2d_mesh *m = (d2d_mesh *)This;
  LONG r = --m->ref;
  if (!r) {
    ID2D1Factory_Release(m->factory);
    free(m->tri);
    free(m);
  }
  return (ULONG)r;
}

/* Gives the factory of a mesh. */
static D2D_METHOD void STDMETHODCALLTYPE mesh_GetFactory(ID2D1Mesh *This, ID2D1Factory **f) {
  *f = ((d2d_mesh *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Gives an interface of a tessellation sink. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ts_QueryInterface(ID2D1TessellationSink *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1TessellationSink, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ((d2d_tsink *)This)->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ts_AddRef(ID2D1TessellationSink *This) {
  return (ULONG)++((d2d_tsink *)This)->ref;
}

/* Removes a reference; frees the sink at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ts_Release(ID2D1TessellationSink *This) {
  d2d_tsink *s = (d2d_tsink *)This;
  LONG r = --s->ref;
  if (!r) {
    mesh_Release((ID2D1Mesh *)s->mesh);
    free(s);
  }
  return (ULONG)r;
}

/* Adds triangles to the mesh. */
static D2D_METHOD void STDMETHODCALLTYPE ts_AddTriangles(ID2D1TessellationSink *This, const D2D1_TRIANGLE *t, UINT32 n) {
  d2d_tsink *s = (d2d_tsink *)This;
  d2d_mesh *m = s->mesh;
  if (s->closed || !t)
    return;
  if (m->n + n > m->cap) {
    UINT32 cap = (m->n + n) * 2;
    D2D1_TRIANGLE *nt = (D2D1_TRIANGLE *)realloc(m->tri, cap * sizeof(*nt));
    if (!nt)
      return;
    m->tri = nt;
    m->cap = cap;
  }
  memcpy(m->tri + m->n, t, n * sizeof(*t));
  m->n += n;
}

/* Ends the tessellation sink. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ts_Close(ID2D1TessellationSink *This) {
  d2d_tsink *s = (d2d_tsink *)This;
  if (s->closed)
    return D2DERR_WRONG_STATE;
  s->closed = 1;
  return S_OK;
}

static const ID2D1TessellationSinkVtbl tsink_vtbl = {
    ts_QueryInterface, ts_AddRef, ts_Release, ts_AddTriangles, ts_Close,
};

/* Opens a mesh for its triangles. A mesh opens only one time. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE mesh_Open(ID2D1Mesh *This, ID2D1TessellationSink **out) {
  d2d_mesh *m = (d2d_mesh *)This;
  d2d_tsink *s;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (m->opened)
    return D2DERR_WRONG_STATE;
  s = (d2d_tsink *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = &tsink_vtbl;
  s->ref = 1;
  s->mesh = m;
  m->ref++;
  m->opened = 1;
  *out = (ID2D1TessellationSink *)s;
  return S_OK;
}

static const ID2D1MeshVtbl mesh_vtbl = {
    mesh_QueryInterface, mesh_AddRef, mesh_Release, mesh_GetFactory, mesh_Open,
};

/* Makes a mesh. */
HRESULT d2d_mesh_create(ID2D1Factory *f, ID2D1Mesh **out) {
  d2d_mesh *m;
  if (!out)
    return E_INVALIDARG;
  m = (d2d_mesh *)calloc(1, sizeof(*m));
  if (!m)
    return E_OUTOFMEMORY;
  m->lpVtbl = &mesh_vtbl;
  m->ref = 1;
  m->factory = f;
  ID2D1Factory_AddRef(f);
  *out = (ID2D1Mesh *)m;
  return S_OK;
}
