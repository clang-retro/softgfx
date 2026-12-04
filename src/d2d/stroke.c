/* stroke.c - the strokes of softgfx Direct2D.
 *
 * A stroke is a set of polygons: a quadrilateral for each line, a
 * shape for each join, a shape for each cap. Each polygon turns in the
 * same direction, so that the nonzero rule fills their union. The
 * stroke is made in the space of the path (where the width applies)
 * and then changes to the space of the target.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

#define PI_F 3.14159265358979f

/* The state of one stroke. */
typedef struct stroker {
  d2d_edges *E;
  const D2D1_MATRIX_3X2_F *m;
  float hw;   /* half of the width */
  float tol;  /* flatness in the space of the path */
  D2D1_LINE_JOIN join;
  float miter;
  d2d_pt buf[256];
} stroker;

/* Gives a + b * k. */
static d2d_pt madd(d2d_pt a, d2d_pt b, float k) {
  d2d_pt r;
  r.x = a.x + b.x * k;
  r.y = a.y + b.y * k;
  return r;
}

/* Gives the unit direction from a to b, or (0, 0). */
static d2d_pt unit(d2d_pt a, d2d_pt b) {
  d2d_pt d;
  float l;
  d.x = b.x - a.x;
  d.y = b.y - a.y;
  l = sqrtf(d.x * d.x + d.y * d.y);
  if (l > 0.0f) {
    d.x /= l;
    d.y /= l;
  }
  return d;
}

/* Gives the normal (the direction turned by 90 degrees). */
static d2d_pt normal(d2d_pt d) {
  d2d_pt n;
  n.x = -d.y;
  n.y = d.x;
  return n;
}

/* Changes a polygon to the space of the target, makes its turn
 * positive and adds it. */
static void emit(stroker *s, d2d_pt *pts, int n) {
  float area = 0.0f;
  int i;
  if (n < 3)
    return;
  for (i = 0; i < n; i++)
    pts[i] = d2d_mat_apply(s->m, pts[i]);
  for (i = 0; i < n; i++) {
    d2d_pt a = pts[i], b = pts[(i + 1) % n];
    area += a.x * b.y - b.x * a.y;
  }
  if (area < 0.0f) {
    for (i = 0; i < n / 2; i++) {
      d2d_pt t = pts[i];
      pts[i] = pts[n - 1 - i];
      pts[n - 1 - i] = t;
    }
  }
  d2d_edges_polygon(s->E, pts, n);
}

/* Gives the number of steps for an arc of angle a (radians). */
static int arc_steps(const stroker *s, float a) {
  float r = s->hw, step;
  int n;
  if (r <= s->tol)
    return 2;
  step = 2.0f * acosf(1.0f - s->tol / r);
  if (!(step > 0.01f))
    step = 0.01f;
  n = (int)ceilf(fabsf(a) / step);
  if (n < 2)
    n = 2;
  if (n > 250)
    n = 250;
  return n;
}

/* Adds a sector of the circle of radius hw around c, from the angle a0
 * by the angle da. */
static void sector(stroker *s, d2d_pt c, float a0, float da) {
  int n = arc_steps(s, da), i, k = 0;
  s->buf[k++] = c;
  for (i = 0; i <= n; i++) {
    float a = a0 + da * (float)i / (float)n;
    s->buf[k].x = c.x + s->hw * cosf(a);
    s->buf[k].y = c.y + s->hw * sinf(a);
    k++;
  }
  emit(s, s->buf, k);
}

/* Adds a cap at p. d is the direction away from the line. */
static void cap(stroker *s, d2d_pt p, d2d_pt d, D2D1_CAP_STYLE style) {
  d2d_pt n = normal(d);
  float hw = s->hw;
  switch (style) {
  case D2D1_CAP_STYLE_SQUARE:
    s->buf[0] = madd(p, n, hw);
    s->buf[1] = madd(s->buf[0], d, hw);
    s->buf[3] = madd(p, n, -hw);
    s->buf[2] = madd(s->buf[3], d, hw);
    emit(s, s->buf, 4);
    break;
  case D2D1_CAP_STYLE_TRIANGLE:
    s->buf[0] = madd(p, n, hw);
    s->buf[1] = madd(p, d, hw);
    s->buf[2] = madd(p, n, -hw);
    emit(s, s->buf, 3);
    break;
  case D2D1_CAP_STYLE_ROUND: {
    float a = atan2f(n.y, n.x);
    sector(s, p, a, (d.x * n.y - d.y * n.x) > 0.0f ? -PI_F : PI_F);
    /* The sector goes from n through d to -n. */
    break;
  }
  default:
    break;
  }
}

/* Adds the join at p between the directions d0 (in) and d1 (out). */
static void join(stroker *s, d2d_pt p, d2d_pt d0, d2d_pt d1, int round) {
  float cross = d0.x * d1.y - d0.y * d1.x, dot = d0.x * d1.x + d0.y * d1.y;
  float sg = cross > 0.0f ? -1.0f : 1.0f, hw = s->hw;
  d2d_pt n0 = normal(d0), n1 = normal(d1), o0, o1, mv;
  D2D1_LINE_JOIN j = round ? D2D1_LINE_JOIN_ROUND : s->join;
  float ml;
  if (fabsf(cross) < 1e-6f && dot > 0.0f)
    return;
  n0.x *= sg;
  n0.y *= sg;
  n1.x *= sg;
  n1.y *= sg;
  o0 = madd(p, n0, hw);
  o1 = madd(p, n1, hw);
  if (j == D2D1_LINE_JOIN_ROUND) {
    float a0 = atan2f(n0.y, n0.x), a1 = atan2f(n1.y, n1.x), da = a1 - a0;
    while (da > PI_F)
      da -= 2.0f * PI_F;
    while (da < -PI_F)
      da += 2.0f * PI_F;
    sector(s, p, a0, da);
    return;
  }
  mv.x = n0.x + n1.x;
  mv.y = n0.y + n1.y;
  ml = sqrtf(mv.x * mv.x + mv.y * mv.y);
  if (j == D2D1_LINE_JOIN_BEVEL || ml < 1e-4f) {
    if (j == D2D1_LINE_JOIN_MITER && ml < 1e-4f) {
      /* A turn back: the miter is cut at the limit along d0. */
      s->buf[0] = p;
      s->buf[1] = o0;
      s->buf[2] = madd(o0, d0, hw * s->miter);
      s->buf[3] = madd(o1, d0, hw * s->miter);
      s->buf[4] = o1;
      emit(s, s->buf, 5);
      return;
    }
    s->buf[0] = p;
    s->buf[1] = o0;
    s->buf[2] = o1;
    emit(s, s->buf, 3);
    return;
  }
  mv.x /= ml;
  mv.y /= ml;
  {
    float cosh = n0.x * mv.x + n0.y * mv.y; /* the cosine of half the angle */
    float ratio = 1.0f / cosh;
    if (ratio <= s->miter) {
      s->buf[0] = p;
      s->buf[1] = o0;
      s->buf[2] = madd(p, mv, hw * ratio);
      s->buf[3] = o1;
      emit(s, s->buf, 4);
    } else if (j == D2D1_LINE_JOIN_MITER) {
      float L = s->miter * hw, dm0 = d0.x * mv.x + d0.y * mv.y, dm1 = -(d1.x * mv.x + d1.y * mv.y);
      float t0 = dm0 > 1e-6f ? (L - hw * cosh) / dm0 : 0.0f;
      float t1 = dm1 > 1e-6f ? (L - hw * cosh) / dm1 : 0.0f;
      s->buf[0] = p;
      s->buf[1] = o0;
      s->buf[2] = madd(o0, d0, t0);
      s->buf[3] = madd(o1, d1, -t1);
      s->buf[4] = o1;
      emit(s, s->buf, 5);
    } else {
      s->buf[0] = p;
      s->buf[1] = o0;
      s->buf[2] = o1;
      emit(s, s->buf, 3);
    }
  }
}

/* Adds the quadrilateral of the line from a to b. */
static void line(stroker *s, d2d_pt a, d2d_pt b) {
  d2d_pt d = unit(a, b), n = normal(d);
  s->buf[0] = madd(a, n, s->hw);
  s->buf[1] = madd(b, n, s->hw);
  s->buf[2] = madd(b, n, -s->hw);
  s->buf[3] = madd(a, n, -s->hw);
  emit(s, s->buf, 4);
}

/* Strokes an open polyline of n points (or closed when closed is 1).
 * round[i] is 1 when the join at point i is round. dir is the
 * direction for the caps of a piece of one point. */
static void piece(stroker *s, const d2d_pt *pts, const unsigned char *round, long n, int closed,
                  D2D1_CAP_STYLE c0, D2D1_CAP_STYLE c1, d2d_pt dir) {
  long i;
  if (n == 1) {
    d2d_pt back;
    if (dir.x == 0.0f && dir.y == 0.0f)
      dir.x = 1.0f;
    back.x = -dir.x;
    back.y = -dir.y;
    cap(s, pts[0], back, c0);
    cap(s, pts[0], dir, c1);
    return;
  }
  for (i = 0; i + 1 < n; i++)
    line(s, pts[i], pts[i + 1]);
  if (closed && n > 2)
    line(s, pts[n - 1], pts[0]);
  for (i = 1; i + 1 < n; i++)
    join(s, pts[i], unit(pts[i - 1], pts[i]), unit(pts[i], pts[i + 1]), round ? round[i] : 0);
  if (closed && n > 2) {
    join(s, pts[n - 1], unit(pts[n - 2], pts[n - 1]), unit(pts[n - 1], pts[0]), round ? round[n - 1] : 0);
    join(s, pts[0], unit(pts[n - 1], pts[0]), unit(pts[0], pts[1]), round ? round[0] : 0);
  } else {
    cap(s, pts[0], unit(pts[1], pts[0]), c0);
    cap(s, pts[n - 1], unit(pts[n - 2], pts[n - 1]), c1);
  }
}

/* A growing list of points for the pieces of dashes. */
typedef struct ptlist {
  d2d_pt *p;
  unsigned char *r;
  long n, cap;
} ptlist;

/* Adds a point to a list. Gives 0 when no memory. */
static int pl_add(ptlist *l, d2d_pt p, unsigned char r) {
  if (l->n && l->p[l->n - 1].x == p.x && l->p[l->n - 1].y == p.y)
    return 1;
  if (l->n == l->cap) {
    long cap = l->cap ? l->cap * 2 : 32;
    d2d_pt *np = (d2d_pt *)realloc(l->p, (size_t)cap * sizeof(*np));
    unsigned char *nr;
    if (!np)
      return 0;
    l->p = np;
    nr = (unsigned char *)realloc(l->r, (size_t)cap);
    if (!nr)
      return 0;
    l->r = nr;
    l->cap = cap;
  }
  l->p[l->n] = p;
  l->r[l->n] = r;
  l->n++;
  return 1;
}

/* Strokes a polyline with dashes. The dash lengths are in the space of
 * the path. */
static void dashed(stroker *s, const d2d_poly *pl, const float *dash, int ndash, float offset,
                   D2D1_CAP_STYLE c0, D2D1_CAP_STYLE c1, D2D1_CAP_STYLE dc) {
  long nseg = pl->closed ? pl->n : pl->n - 1, i;
  float total = 0.0f, pos;
  int di = 0, on = 1, at_start = 1;
  ptlist cur;
  d2d_pt lastdir = {1.0f, 0.0f};
  memset(&cur, 0, sizeof(cur));
  for (i = 0; i < ndash; i++)
    total += dash[i];
  if (!(total > 0.0f))
    return;
  /* Find the start of the pattern. */
  pos = fmodf(offset, total);
  if (pos < 0.0f)
    pos += total;
  while (pos >= dash[di]) {
    pos -= dash[di];
    di = (di + 1) % ndash;
    on = !on;
  }
  /* rem is the length that is left in the current dash or gap. */
  {
    float rem = dash[di] - pos;
    for (i = 0; i < nseg; i++) {
      d2d_pt a = pl->pts[i], b = pl->pts[(i + 1) % pl->n];
      d2d_pt d = unit(a, b);
      float len = sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)), t = 0.0f;
      if (len <= 0.0f)
        continue;
      lastdir = d;
      if (on)
        pl_add(&cur, a, pl->round[i]);
      while (len - t >= rem) {
        t += rem;
        if (on) {
          pl_add(&cur, madd(a, d, t), 0);
          if (cur.n)
            piece(s, cur.p, cur.r, cur.n, 0, at_start ? c0 : dc, dc, d);
          cur.n = 0;
          at_start = 0;
        } else {
          cur.n = 0;
          pl_add(&cur, madd(a, d, t), 0);
          at_start = 0;
        }
        on = !on;
        di = (di + 1) % ndash;
        rem = dash[di];
        if (on && rem <= 0.0f) {
          /* A dash of length 0: a dot of caps only. */
          d2d_pt q = madd(a, d, t);
          piece(s, &q, NULL, 1, 0, dc, dc, d);
          cur.n = 0;
          on = 0;
          di = (di + 1) % ndash;
          rem = dash[di];
          if (rem <= 0.0f)
            rem = 1e-6f;
        }
      }
      rem -= len - t;
    }
  }
  if (on) {
    pl_add(&cur, pl->closed ? pl->pts[0] : pl->pts[pl->n - 1], 0);
    if (cur.n)
      piece(s, cur.p, cur.r, cur.n, 0, at_start ? c0 : dc, pl->closed ? dc : c1, lastdir);
  }
  free(cur.p);
  free(cur.r);
}

/* The dash patterns of the styles, in units of the stroke width. */
static const float dash_dash[] = {2.0f, 2.0f};
static const float dash_dot[] = {0.0f, 2.0f};
static const float dash_dashdot[] = {2.0f, 2.0f, 0.0f, 2.0f};
static const float dash_dashdotdot[] = {2.0f, 2.0f, 0.0f, 2.0f, 0.0f, 2.0f};

/* Adds the polygons of the stroke of path p. */
void d2d_stroke_path(d2d_edges *E, const d2d_path *p, float width, const d2d_stroke_props *style,
                     const D2D1_MATRIX_3X2_F *m, float tol) {
  stroker s;
  d2d_poly pl;
  long f;
  float sc = d2d_mat_scale(m), dashes[64], *dl = NULL;
  int nd = 0, i;
  D2D1_CAP_STYLE c0 = D2D1_CAP_STYLE_FLAT, c1 = D2D1_CAP_STYLE_FLAT, dc = D2D1_CAP_STYLE_FLAT;
  memset(&pl, 0, sizeof(pl));
  s.E = E;
  s.m = m;
  s.hw = fabsf(width) / 2.0f;
  s.tol = (tol > 0.0f ? tol : D2D1_DEFAULT_FLATTENING_TOLERANCE) / (sc > 0.0f ? sc : 1.0f);
  s.join = D2D1_LINE_JOIN_MITER;
  s.miter = 10.0f;
  if (!(s.hw > 0.0f))
    return;
  if (style) {
    const float *src = NULL;
    c0 = style->start_cap;
    c1 = style->end_cap;
    dc = style->dash_cap;
    s.join = style->join;
    s.miter = style->miter_limit < 1.0f ? 1.0f : style->miter_limit;
    switch (style->dash_style) {
    case D2D1_DASH_STYLE_DASH:
      src = dash_dash;
      nd = 2;
      break;
    case D2D1_DASH_STYLE_DOT:
      src = dash_dot;
      nd = 2;
      break;
    case D2D1_DASH_STYLE_DASH_DOT:
      src = dash_dashdot;
      nd = 4;
      break;
    case D2D1_DASH_STYLE_DASH_DOT_DOT:
      src = dash_dashdotdot;
      nd = 6;
      break;
    case D2D1_DASH_STYLE_CUSTOM:
      src = style->dashes;
      nd = style->ndash > 64 ? 64 : (int)style->ndash;
      break;
    default:
      break;
    }
    for (i = 0; i < nd; i++)
      dashes[i] = src[i] * fabsf(width);
    if (nd)
      dl = dashes;
  }
  for (f = 0; f < p->nfig; f++) {
    long i0;
    if (!d2d_flatten_fig(p, f, NULL, s.tol, &pl)) {
      E->error = 1;
      break;
    }
    if (dl) {
      dashed(&s, &pl, dl, nd, style->dash_offset * fabsf(width), c0, c1, dc);
      continue;
    }
    /* Strokes the runs of lines that are stroked. */
    {
      int any_skip = 0;
      long nseg = pl.closed ? pl.n : pl.n - 1;
      for (i0 = 0; i0 < nseg; i0++)
        if (pl.skip[i0])
          any_skip = 1;
      if (!any_skip) {
        d2d_pt dir = {1.0f, 0.0f};
        piece(&s, pl.pts, pl.round, pl.n, pl.closed, c0, c1, dir);
        continue;
      }
      for (i0 = 0; i0 < nseg;) {
        long j = i0, k;
        ptlist run;
        d2d_pt dir = {1.0f, 0.0f};
        if (pl.skip[i0]) {
          i0++;
          continue;
        }
        memset(&run, 0, sizeof(run));
        while (j < nseg && !pl.skip[j])
          j++;
        for (k = i0; k <= j; k++)
          pl_add(&run, pl.pts[k % pl.n], pl.round[k % pl.n]);
        piece(&s, run.p, run.r, run.n, 0, c0, c1, dir);
        free(run.p);
        free(run.r);
        i0 = j;
      }
    }
  }
  d2d_poly_free(&pl);
}
