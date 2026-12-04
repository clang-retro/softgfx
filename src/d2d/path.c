/* path.c - the paths of softgfx Direct2D: figures of lines and cubic
 * Bezier curves, and their change to lines.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

#define KAPPA 0.55228474983f
#define PI_D 3.14159265358979323846

/* Frees the memory of a path and sets it to empty. */
void d2d_path_free(d2d_path *p) {
  free(p->figs);
  free(p->segs);
  memset(p, 0, sizeof(*p));
}

/* Removes the figures of a path. */
void d2d_path_clear(d2d_path *p) {
  p->nfig = 0;
  p->nseg = 0;
  p->open_fig = 0;
}

/* Makes space for one more segment. Gives 0 when no memory. */
static int seg_space(d2d_path *p) {
  if (p->nseg == p->capseg) {
    long cap = p->capseg ? p->capseg * 2 : 16;
    d2d_seg *s = (d2d_seg *)realloc(p->segs, (size_t)cap * sizeof(*s));
    if (!s) {
      p->error = 1;
      return 0;
    }
    p->segs = s;
    p->capseg = cap;
  }
  return 1;
}

/* Starts a figure at pt. An open figure ends first. */
void d2d_path_begin(d2d_path *p, d2d_pt pt, int hollow) {
  d2d_fig *f;
  if (p->open_fig)
    d2d_path_end(p, 0);
  if (p->nfig == p->capfig) {
    long cap = p->capfig ? p->capfig * 2 : 4;
    d2d_fig *n = (d2d_fig *)realloc(p->figs, (size_t)cap * sizeof(*n));
    if (!n) {
      p->error = 1;
      return;
    }
    p->figs = n;
    p->capfig = cap;
  }
  f = &p->figs[p->nfig++];
  f->start = pt;
  f->first = p->nseg;
  f->nseg = 0;
  f->hollow = (unsigned char)(hollow != 0);
  f->closed = 0;
  p->open_fig = 1;
}

/* Gives the current point of the open figure. */
d2d_pt d2d_path_current(const d2d_path *p) {
  const d2d_fig *f;
  d2d_pt z = {0.0f, 0.0f};
  if (!p->nfig)
    return z;
  f = &p->figs[p->nfig - 1];
  if (!f->nseg)
    return f->start;
  {
    const d2d_seg *s = &p->segs[f->first + f->nseg - 1];
    return s->type == D2D_SEG_LINE ? s->p[0] : s->p[2];
  }
}

/* Adds a line to pt. */
void d2d_path_line(d2d_path *p, d2d_pt pt, int flags) {
  d2d_seg *s;
  if (!p->open_fig || !seg_space(p))
    return;
  s = &p->segs[p->nseg++];
  s->type = D2D_SEG_LINE;
  s->flags = (unsigned char)flags;
  s->p[0] = pt;
  p->figs[p->nfig - 1].nseg++;
}

/* Adds a cubic curve. */
void d2d_path_cubic(d2d_path *p, d2d_pt c1, d2d_pt c2, d2d_pt end, int flags) {
  d2d_seg *s;
  if (!p->open_fig || !seg_space(p))
    return;
  s = &p->segs[p->nseg++];
  s->type = D2D_SEG_CUBIC;
  s->flags = (unsigned char)flags;
  s->p[0] = c1;
  s->p[1] = c2;
  s->p[2] = end;
  p->figs[p->nfig - 1].nseg++;
}

/* Adds a quadratic curve as the same cubic curve. */
void d2d_path_quad(d2d_path *p, d2d_pt c, d2d_pt end, int flags) {
  d2d_pt s = d2d_path_current(p), c1, c2;
  c1.x = s.x + (c.x - s.x) * (2.0f / 3.0f);
  c1.y = s.y + (c.y - s.y) * (2.0f / 3.0f);
  c2.x = end.x + (c.x - end.x) * (2.0f / 3.0f);
  c2.y = end.y + (c.y - end.y) * (2.0f / 3.0f);
  d2d_path_cubic(p, c1, c2, end, flags);
}

/* Gives the signed angle from the vector (ux, uy) to (vx, vy). */
static double vec_angle(double ux, double uy, double vx, double vy) {
  return atan2(ux * vy - uy * vx, ux * vx + uy * vy);
}

/* Adds an elliptic arc as cubic curves. The algorithm is the change
 * from end points to the center of the ellipse (SVG 1.1, F.6.5). */
void d2d_path_arc(d2d_path *p, const D2D1_ARC_SEGMENT *arc, int flags) {
  d2d_pt s = d2d_path_current(p);
  double rx = fabs(arc->size.width), ry = fabs(arc->size.height);
  double phi = arc->rotationAngle * PI_D / 180.0, cphi = cos(phi), sphi = sin(phi);
  double x1 = s.x, y1 = s.y, x2 = arc->point.x, y2 = arc->point.y;
  double dx = (x1 - x2) / 2.0, dy = (y1 - y2) / 2.0;
  double x1p = cphi * dx + sphi * dy, y1p = -sphi * dx + cphi * dy;
  double lam, num, den, coef, cxp, cyp, cx, cy, th1, dth;
  int fa = arc->arcSize == D2D1_ARC_SIZE_LARGE;
  int fs = arc->sweepDirection == D2D1_SWEEP_DIRECTION_CLOCKWISE;
  int nseg, i;
  if ((x1 == x2 && y1 == y2))
    return;
  if (rx == 0.0 || ry == 0.0) {
    d2d_pt e;
    e.x = arc->point.x;
    e.y = arc->point.y;
    d2d_path_line(p, e, flags);
    return;
  }
  lam = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry);
  if (lam > 1.0) {
    lam = sqrt(lam);
    rx *= lam;
    ry *= lam;
  }
  num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p;
  den = rx * rx * y1p * y1p + ry * ry * x1p * x1p;
  coef = (num <= 0.0 || den == 0.0) ? 0.0 : sqrt(num / den);
  if (fa == fs)
    coef = -coef;
  cxp = coef * rx * y1p / ry;
  cyp = -coef * ry * x1p / rx;
  cx = cphi * cxp - sphi * cyp + (x1 + x2) / 2.0;
  cy = sphi * cxp + cphi * cyp + (y1 + y2) / 2.0;
  th1 = vec_angle(1.0, 0.0, (x1p - cxp) / rx, (y1p - cyp) / ry);
  dth = vec_angle((x1p - cxp) / rx, (y1p - cyp) / ry, (-x1p - cxp) / rx, (-y1p - cyp) / ry);
  if (!fs && dth > 0.0)
    dth -= 2.0 * PI_D;
  else if (fs && dth < 0.0)
    dth += 2.0 * PI_D;
  nseg = (int)ceil(fabs(dth) / (PI_D / 2.0) - 1e-6);
  if (nseg < 1)
    nseg = 1;
  for (i = 0; i < nseg; i++) {
    double a0 = th1 + dth * i / nseg, a1 = th1 + dth * (i + 1) / nseg;
    double k = 4.0 / 3.0 * tan((a1 - a0) / 4.0);
    double c0 = cos(a0), s0 = sin(a0), c1 = cos(a1), s1 = sin(a1);
    /* The points on the unit circle, then scaled, turned and moved. */
    double px[3], py[3];
    d2d_pt q[3];
    int j;
    px[0] = c0 - k * s0;
    py[0] = s0 + k * c0;
    px[1] = c1 + k * s1;
    py[1] = s1 - k * c1;
    px[2] = c1;
    py[2] = s1;
    for (j = 0; j < 3; j++) {
      double ex = px[j] * rx, ey = py[j] * ry;
      q[j].x = (float)(cphi * ex - sphi * ey + cx);
      q[j].y = (float)(sphi * ex + cphi * ey + cy);
    }
    if (i == nseg - 1) {
      q[2].x = arc->point.x;
      q[2].y = arc->point.y;
    }
    d2d_path_cubic(p, q[0], q[1], q[2], flags);
  }
}

/* Ends the figure. */
void d2d_path_end(d2d_path *p, int closed) {
  if (!p->open_fig)
    return;
  p->figs[p->nfig - 1].closed = (unsigned char)(closed != 0);
  p->open_fig = 0;
}

/* Adds the figures of src, changed by m. */
void d2d_path_append(d2d_path *dst, const d2d_path *src, const D2D1_MATRIX_3X2_F *m) {
  long f, i;
  for (f = 0; f < src->nfig; f++) {
    const d2d_fig *fg = &src->figs[f];
    d2d_path_begin(dst, d2d_mat_apply(m, fg->start), fg->hollow);
    for (i = 0; i < fg->nseg; i++) {
      const d2d_seg *s = &src->segs[fg->first + i];
      if (s->type == D2D_SEG_LINE)
        d2d_path_line(dst, d2d_mat_apply(m, s->p[0]), s->flags);
      else
        d2d_path_cubic(dst, d2d_mat_apply(m, s->p[0]), d2d_mat_apply(m, s->p[1]), d2d_mat_apply(m, s->p[2]),
                       s->flags);
    }
    d2d_path_end(dst, fg->closed);
  }
}

/* Gives a point. */
static d2d_pt pt(float x, float y) {
  d2d_pt r;
  r.x = x;
  r.y = y;
  return r;
}

/* Adds a rectangle: top left, top right, bottom right, bottom left. */
void d2d_path_rect(d2d_path *p, const D2D1_RECT_F *r) {
  d2d_path_begin(p, pt(r->left, r->top), 0);
  d2d_path_line(p, pt(r->right, r->top), 0);
  d2d_path_line(p, pt(r->right, r->bottom), 0);
  d2d_path_line(p, pt(r->left, r->bottom), 0);
  d2d_path_end(p, 1);
}

/* Adds the quarter of an ellipse from a to b, with the corner c. */
static void quarter(d2d_path *p, d2d_pt a, d2d_pt c, d2d_pt b) {
  d2d_pt c1, c2;
  c1.x = a.x + (c.x - a.x) * KAPPA;
  c1.y = a.y + (c.y - a.y) * KAPPA;
  c2.x = b.x + (c.x - b.x) * KAPPA;
  c2.y = b.y + (c.y - b.y) * KAPPA;
  d2d_path_cubic(p, c1, c2, b, 0);
}

/* Adds a rounded rectangle. The radii are at most half of the size. */
void d2d_path_rounded_rect(d2d_path *p, const D2D1_ROUNDED_RECT *rr) {
  float l = rr->rect.left, t = rr->rect.top, r = rr->rect.right, b = rr->rect.bottom;
  float w = fabsf(r - l) / 2.0f, h = fabsf(b - t) / 2.0f;
  float rx = fabsf(rr->radiusX), ry = fabsf(rr->radiusY);
  if (l > r) {
    float x = l;
    l = r;
    r = x;
  }
  if (t > b) {
    float y = t;
    t = b;
    b = y;
  }
  if (rx > w)
    rx = w;
  if (ry > h)
    ry = h;
  if (rx == 0.0f || ry == 0.0f) {
    D2D1_RECT_F rc;
    rc.left = l;
    rc.top = t;
    rc.right = r;
    rc.bottom = b;
    d2d_path_rect(p, &rc);
    return;
  }
  d2d_path_begin(p, pt(l + rx, t), 0);
  d2d_path_line(p, pt(r - rx, t), 0);
  quarter(p, pt(r - rx, t), pt(r, t), pt(r, t + ry));
  d2d_path_line(p, pt(r, b - ry), 0);
  quarter(p, pt(r, b - ry), pt(r, b), pt(r - rx, b));
  d2d_path_line(p, pt(l + rx, b), 0);
  quarter(p, pt(l + rx, b), pt(l, b), pt(l, b - ry));
  d2d_path_line(p, pt(l, t + ry), 0);
  quarter(p, pt(l, t + ry), pt(l, t), pt(l + rx, t));
  d2d_path_end(p, 1);
}

/* Adds an ellipse, clockwise from the right point. */
void d2d_path_ellipse(d2d_path *p, const D2D1_ELLIPSE *e) {
  float cx = e->point.x, cy = e->point.y, rx = fabsf(e->radiusX), ry = fabsf(e->radiusY);
  d2d_path_begin(p, pt(cx + rx, cy), 0);
  quarter(p, pt(cx + rx, cy), pt(cx + rx, cy + ry), pt(cx, cy + ry));
  quarter(p, pt(cx, cy + ry), pt(cx - rx, cy + ry), pt(cx - rx, cy));
  quarter(p, pt(cx - rx, cy), pt(cx - rx, cy - ry), pt(cx, cy - ry));
  quarter(p, pt(cx, cy - ry), pt(cx + rx, cy - ry), pt(cx + rx, cy));
  d2d_path_end(p, 1);
}

/* Frees the memory of a polyline. */
void d2d_poly_free(d2d_poly *pl) {
  free(pl->pts);
  free(pl->round);
  free(pl->skip);
  memset(pl, 0, sizeof(*pl));
}

/* Adds a point to a polyline. A point that is the same as the last
 * point is not added; its flags go to the last point. */
static int poly_add(d2d_poly *pl, d2d_pt q, int round, int skip) {
  if (pl->n && pl->pts[pl->n - 1].x == q.x && pl->pts[pl->n - 1].y == q.y) {
    pl->round[pl->n - 1] |= (unsigned char)round;
    return 1;
  }
  if (!isfinite(q.x) || !isfinite(q.y))
    return 1;
  if (pl->n == pl->cap) {
    long cap = pl->cap ? pl->cap * 2 : 32;
    d2d_pt *np = (d2d_pt *)realloc(pl->pts, (size_t)cap * sizeof(*np));
    unsigned char *nr, *ns;
    if (!np)
      return 0;
    pl->pts = np;
    nr = (unsigned char *)realloc(pl->round, (size_t)cap);
    if (!nr)
      return 0;
    pl->round = nr;
    ns = (unsigned char *)realloc(pl->skip, (size_t)cap);
    if (!ns)
      return 0;
    pl->skip = ns;
    pl->cap = cap;
  }
  pl->pts[pl->n] = q;
  pl->round[pl->n] = (unsigned char)round;
  pl->skip[pl->n] = (unsigned char)skip;
  pl->n++;
  return 1;
}

/* Gives the number of lines for a cubic curve, so that the distance
 * from the curve to the lines is at most tol. */
static int cubic_steps(d2d_pt a, d2d_pt b, d2d_pt c, d2d_pt d, float tol) {
  float ddx = fabsf(a.x - 2.0f * b.x + c.x), ddy = fabsf(a.y - 2.0f * b.y + c.y);
  float edx = fabsf(b.x - 2.0f * c.x + d.x), edy = fabsf(b.y - 2.0f * c.y + d.y);
  float dd = sqrtf((ddx > edx ? ddx : edx) * (ddx > edx ? ddx : edx) + (ddy > edy ? ddy : edy) * (ddy > edy ? ddy : edy));
  float n = sqrtf(0.75f * dd / tol);
  if (!(n >= 1.0f))
    return 1;
  if (n > 1000.0f)
    return 1000;
  return (int)ceilf(n);
}

/* Changes figure f to lines. */
int d2d_flatten_fig(const d2d_path *p, long f, const D2D1_MATRIX_3X2_F *m, float tol, d2d_poly *out) {
  const d2d_fig *fg = &p->figs[f];
  d2d_pt cur;
  long i;
  int ok;
  if (!(tol > 0.0f))
    tol = D2D1_DEFAULT_FLATTENING_TOLERANCE;
  out->n = 0;
  out->closed = fg->closed;
  cur = d2d_mat_apply(m, fg->start);
  ok = poly_add(out, cur, 0, 0);
  for (i = 0; ok && i < fg->nseg; i++) {
    const d2d_seg *s = &p->segs[fg->first + i];
    int round = (s->flags & D2D1_PATH_SEGMENT_FORCE_ROUND_LINE_JOIN) != 0;
    int skip = (s->flags & D2D1_PATH_SEGMENT_FORCE_UNSTROKED) != 0;
    if (out->n)
      out->skip[out->n - 1] = (unsigned char)skip;
    if (s->type == D2D_SEG_LINE) {
      cur = d2d_mat_apply(m, s->p[0]);
      ok = poly_add(out, cur, round, skip);
    } else {
      d2d_pt b = d2d_mat_apply(m, s->p[0]), c = d2d_mat_apply(m, s->p[1]), d = d2d_mat_apply(m, s->p[2]);
      int n = cubic_steps(cur, b, c, d, tol), k;
      for (k = 1; ok && k <= n; k++) {
        float t = (float)k / (float)n, u = 1.0f - t;
        d2d_pt q;
        q.x = u * u * u * cur.x + 3.0f * u * u * t * b.x + 3.0f * u * t * t * c.x + t * t * t * d.x;
        q.y = u * u * u * cur.y + 3.0f * u * u * t * b.y + 3.0f * u * t * t * c.y + t * t * t * d.y;
        if (k == n)
          q = d;
        /* The points in a curve have round joins: they are smooth. */
        ok = poly_add(out, q, k < n ? 1 : round, skip);
      }
      cur = d;
    }
  }
  /* A closed figure does not repeat its start point. */
  if (ok && out->closed && out->n > 1 && out->pts[out->n - 1].x == out->pts[0].x &&
      out->pts[out->n - 1].y == out->pts[0].y) {
    out->n--;
  }
  return ok;
}

/* Gives the bounds of the path changed by m. The bounds of a curve use
 * its points after the change to lines. */
int d2d_path_bounds(const d2d_path *p, const D2D1_MATRIX_3X2_F *m, D2D1_RECT_F *out) {
  d2d_poly pl;
  long f, i;
  int any = 0;
  float tol = 0.05f;
  memset(&pl, 0, sizeof(pl));
  out->left = out->top = INFINITY;
  out->right = out->bottom = -INFINITY;
  for (f = 0; f < p->nfig; f++) {
    if (!d2d_flatten_fig(p, f, m, tol, &pl))
      break;
    for (i = 0; i < pl.n; i++) {
      if (pl.pts[i].x < out->left)
        out->left = pl.pts[i].x;
      if (pl.pts[i].y < out->top)
        out->top = pl.pts[i].y;
      if (pl.pts[i].x > out->right)
        out->right = pl.pts[i].x;
      if (pl.pts[i].y > out->bottom)
        out->bottom = pl.pts[i].y;
      any = 1;
    }
  }
  d2d_poly_free(&pl);
  if (!any) {
    out->left = out->top = INFINITY;
    out->right = out->bottom = -INFINITY;
  }
  return any;
}
