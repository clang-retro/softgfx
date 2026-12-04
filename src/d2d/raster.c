/* raster.c - the scan converter of softgfx Direct2D.
 *
 * The converter samples each row of pixels on 16 lines (with
 * anti-aliasing) or on 1 line at the pixel centers (without it). On
 * each line, it finds where the edges cross the line, and makes the
 * spans that are inside by the fill rule. The coverage of a pixel is
 * the part of its area that the spans cover: the horizontal part is
 * exact, the vertical part has 16 steps.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

#define SUBLINES 16

/* Sets a list of edges to empty. */
void d2d_edges_init(d2d_edges *E) {
  memset(E, 0, sizeof(*E));
  E->minx = E->miny = INFINITY;
  E->maxx = E->maxy = -INFINITY;
}

/* Frees the memory of a list of edges. */
void d2d_edges_free(d2d_edges *E) {
  free(E->e);
  d2d_edges_init(E);
}

/* Adds the edge from a to b. */
void d2d_edges_add(d2d_edges *E, d2d_pt a, d2d_pt b) {
  d2d_edge *e;
  if (a.y == b.y || !isfinite(a.x) || !isfinite(a.y) || !isfinite(b.x) || !isfinite(b.y))
    return;
  if (E->n == E->cap) {
    long cap = E->cap ? E->cap * 2 : 64;
    d2d_edge *n = (d2d_edge *)realloc(E->e, (size_t)cap * sizeof(*n));
    if (!n) {
      E->error = 1;
      return;
    }
    E->e = n;
    E->cap = cap;
  }
  e = &E->e[E->n++];
  if (a.y < b.y) {
    e->x0 = a.x;
    e->y0 = a.y;
    e->x1 = b.x;
    e->y1 = b.y;
    e->dir = 1;
  } else {
    e->x0 = b.x;
    e->y0 = b.y;
    e->x1 = a.x;
    e->y1 = a.y;
    e->dir = -1;
  }
  if (e->y0 < E->miny)
    E->miny = e->y0;
  if (e->y1 > E->maxy)
    E->maxy = e->y1;
  if (a.x < E->minx)
    E->minx = a.x;
  if (b.x < E->minx)
    E->minx = b.x;
  if (a.x > E->maxx)
    E->maxx = a.x;
  if (b.x > E->maxx)
    E->maxx = b.x;
}

/* Adds a closed polygon. */
void d2d_edges_polygon(d2d_edges *E, const d2d_pt *pts, long n) {
  long i;
  for (i = 0; i < n; i++)
    d2d_edges_add(E, pts[i], pts[(i + 1) % n]);
}

/* Adds the filled figures of a path. A figure is always closed for the
 * fill. */
void d2d_edges_fill_path(d2d_edges *E, const d2d_path *p, const D2D1_MATRIX_3X2_F *m, float tol) {
  d2d_poly pl;
  long f;
  memset(&pl, 0, sizeof(pl));
  for (f = 0; f < p->nfig; f++) {
    if (p->figs[f].hollow)
      continue;
    if (!d2d_flatten_fig(p, f, m, tol, &pl)) {
      E->error = 1;
      break;
    }
    if (pl.n > 2)
      d2d_edges_polygon(E, pl.pts, pl.n);
  }
  d2d_poly_free(&pl);
}

/* A crossing of an edge and a sample line. */
typedef struct crossing {
  float x;
  int dir;
} crossing;

/* Compares two edges by their top. */
static int cmp_top(const void *a, const void *b) {
  float ya = (*(const d2d_edge *const *)a)->y0, yb = (*(const d2d_edge *const *)b)->y0;
  return ya < yb ? -1 : ya > yb;
}

/* Sorts the crossings by x (insertion sort: the lists are short and
 * almost in order from one line to the next). */
static void sort_crossings(crossing *c, int n) {
  int i, j;
  for (i = 1; i < n; i++) {
    crossing t = c[i];
    for (j = i - 1; j >= 0 && c[j].x > t.x; j--)
      c[j + 1] = c[j];
    c[j + 1] = t;
  }
}

/* The work memory of a scan conversion. */
typedef struct raster {
  int x0, w;          /* the clip columns */
  int32_t *acc;       /* coverage of each column: w + 2 */
  int32_t *diff;      /* runs of full coverage: w + 2 */
  uint8_t *cov;       /* the output row: w */
  int minx, maxx;     /* the columns that changed (relative to x0) */
} raster;

/* Adds the coverage of the span from xa to xb (columns, relative to
 * the clip) on one sample line. */
static void add_span(raster *r, float xa, float xb, int aa) {
  int ia, ib;
  if (xa < 0.0f)
    xa = 0.0f;
  if (xb > (float)r->w)
    xb = (float)r->w;
  if (!(xb > xa))
    return;
  if (!aa) {
    ia = (int)ceilf(xa - 0.5f);
    ib = (int)ceilf(xb - 0.5f);
    if (ia < 0)
      ia = 0;
    if (ib > r->w)
      ib = r->w;
    if (ib <= ia)
      return;
    r->diff[ia] += 256 * SUBLINES;
    r->diff[ib] -= 256 * SUBLINES;
    if (ia < r->minx)
      r->minx = ia;
    if (ib - 1 > r->maxx)
      r->maxx = ib - 1;
    return;
  }
  ia = (int)xa;
  ib = (int)xb;
  if (ib >= r->w)
    ib = r->w - 1;
  if (ia == ib) {
    r->acc[ia] += (int32_t)((xb - xa) * 256.0f + 0.5f);
  } else {
    r->acc[ia] += (int32_t)(((float)(ia + 1) - xa) * 256.0f + 0.5f);
    if (ib > ia + 1) {
      r->diff[ia + 1] += 256;
      r->diff[ib] -= 256;
    }
    r->acc[ib] += (int32_t)((xb - (float)ib) * 256.0f + 0.5f);
  }
  if (ia < r->minx)
    r->minx = ia;
  if (ib > r->maxx)
    r->maxx = ib;
}

/* Scan converts the edges in the clip rectangle. */
int d2d_raster(const d2d_edges *E, int winding, int aa, const sgfx_irect *clip, d2d_span_fn fn, void *ctx) {
  const d2d_edge **sorted = NULL, **active = NULL;
  crossing *cr = NULL;
  raster r;
  long next = 0, nactive = 0, i;
  int y0, y1, y, ok = 0;
  if (!E->n || clip->w <= 0 || clip->h <= 0)
    return 1;
  y0 = (int)floorf(E->miny);
  y1 = (int)ceilf(E->maxy);
  if (y0 < clip->y)
    y0 = clip->y;
  if (y1 > clip->y + clip->h)
    y1 = clip->y + clip->h;
  if (y0 >= y1 || E->maxx < (float)clip->x || E->minx > (float)(clip->x + clip->w))
    return 1;
  memset(&r, 0, sizeof(r));
  r.x0 = clip->x;
  r.w = clip->w;
  sorted = (const d2d_edge **)malloc((size_t)E->n * sizeof(*sorted));
  active = (const d2d_edge **)malloc((size_t)E->n * sizeof(*active));
  cr = (crossing *)malloc((size_t)E->n * sizeof(*cr));
  r.acc = (int32_t *)calloc((size_t)r.w + 2, sizeof(int32_t));
  r.diff = (int32_t *)calloc((size_t)r.w + 2, sizeof(int32_t));
  r.cov = (uint8_t *)malloc((size_t)r.w + 1);
  if (!sorted || !active || !cr || !r.acc || !r.diff || !r.cov)
    goto done;
  for (i = 0; i < E->n; i++)
    sorted[i] = &E->e[i];
  qsort(sorted, (size_t)E->n, sizeof(*sorted), cmp_top);
  for (y = y0; y < y1; y++) {
    int s, nsub = aa ? SUBLINES : 1;
    r.minx = r.w;
    r.maxx = -1;
    for (s = 0; s < nsub; s++) {
      float sy = aa ? (float)y + ((float)s + 0.5f) / (float)SUBLINES : (float)y + 0.5f;
      int nc = 0, wind = 0, k;
      long j;
      float start = 0.0f;
      while (next < E->n && sorted[next]->y0 <= sy)
        active[nactive++] = sorted[next++];
      for (j = 0; j < nactive;) {
        const d2d_edge *e = active[j];
        if (e->y1 <= sy) {
          active[j] = active[--nactive];
          continue;
        }
        if (e->y0 <= sy) {
          cr[nc].x = e->x0 + (sy - e->y0) * (e->x1 - e->x0) / (e->y1 - e->y0) - (float)r.x0;
          cr[nc].dir = e->dir;
          nc++;
        }
        j++;
      }
      if (nc < 2)
        continue;
      sort_crossings(cr, nc);
      for (k = 0; k < nc; k++) {
        int was = winding ? wind != 0 : (wind & 1);
        int is;
        wind += cr[k].dir;
        is = winding ? wind != 0 : (wind & 1);
        if (!was && is)
          start = cr[k].x;
        else if (was && !is)
          add_span(&r, start, cr[k].x, aa);
      }
    }
    if (r.maxx >= r.minx) {
      int32_t run = 0;
      int x;
      for (x = 0; x <= r.maxx; x++) {
        int32_t v;
        run += r.diff[x];
        if (x < r.minx)
          continue;
        v = (r.acc[x] + run) >> 4;
        r.cov[x] = (uint8_t)(v > 255 ? 255 : v);
      }
      for (x = r.minx; x <= r.maxx + 1 && x <= r.w; x++) {
        r.acc[x] = 0;
        r.diff[x] = 0;
      }
      r.diff[r.w] = 0;
      r.diff[r.w + 1] = 0;
      fn(ctx, y, r.x0 + r.minx, r.maxx - r.minx + 1, r.cov + r.minx);
    }
  }
  ok = 1;
done:
  free(sorted);
  free(active);
  free(cr);
  free(r.acc);
  free(r.diff);
  free(r.cov);
  return ok;
}

/* Gives 1 when (x, y) is inside the edges by the rule. */
int d2d_edges_contain(const d2d_edges *E, int winding, float x, float y) {
  long i;
  int wind = 0;
  for (i = 0; i < E->n; i++) {
    const d2d_edge *e = &E->e[i];
    if (e->y0 <= y && y < e->y1) {
      float cx = e->x0 + (y - e->y0) * (e->x1 - e->x0) / (e->y1 - e->y0);
      if (cx < x)
        wind += e->dir;
    }
  }
  return winding ? wind != 0 : (wind & 1);
}
