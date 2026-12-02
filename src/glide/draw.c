/* draw.c - the drawing functions of the Glide device: points, lines,
 * triangles and polygons.
 *
 * A Glide vertex is in screen coordinates. Each vertex goes to softgl
 * as (x * w, y * w, depth * w, w) with w = 1 / oow, thus softgl
 * interpolates the texture coordinates with the correct perspective.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "glide_int.h"

/* Closes an open glBegin. */
void gr_end_prim(void) {
  if (gr.prim >= 0) {
    glEnd();
    gr.prim = -1;
  }
}

/* Gives the fog value (0 to 1) of the table for w. Between two entries,
 * the value changes linearly. */
static float fog_table(float w) {
  int lo = 0, hi = GR_FOG_TABLE_SIZE - 1;
  float wl, wh;
  if (!(w > guFogTableIndexToW(0)))
    return (float)gr.st.fog[0] / 255.0f;
  if (w >= guFogTableIndexToW(hi))
    return (float)gr.st.fog[hi] / 255.0f;
  while (hi - lo > 1) {
    int mid = (lo + hi) / 2;
    if (guFogTableIndexToW(mid) <= w)
      lo = mid;
    else
      hi = mid;
  }
  wl = guFogTableIndexToW(lo);
  wh = guFogTableIndexToW(hi);
  return ((float)gr.st.fog[lo] +
          ((float)gr.st.fog[hi] - (float)gr.st.fog[lo]) * (w - wl) / (wh - wl)) /
         255.0f;
}

/* Gives the depth (0 to 1) of a vertex for the depth buffer mode. */
static float depth_of(const GrVertex *v) {
  float d;
  if (gr.st.depth_mode == GR_DEPTHBUFFER_WBUFFER ||
      gr.st.depth_mode == GR_DEPTHBUFFER_WBUFFER_COMPARE_TO_BIAS) {
    /* oow changes linearly on the screen; a far vertex has a small
     * oow. */
    d = 1.0f - v->oow;
  } else {
    d = v->ooz / 65535.0f;
  }
  d += (float)gr.st.depth_bias / 65535.0f;
  if (d < 0.0f)
    d = 0.0f;
  if (d > 1.0f)
    d = 1.0f;
  return d;
}

/* Gives a color component 0 to 1 for a value 0 to 255. */
static float unit_of(float v) {
  v *= 1.0f / 255.0f;
  return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

/* Sends a vertex to softgl. */
static void vertex(const GrVertex *v) {
  float w = v->oow > 0.0f ? 1.0f / v->oow : 1.0f;
  float a = gr.st.ac[2] == GR_COMBINE_LOCAL_DEPTH ? v->ooz / 256.0f : v->a;
  float toow = (gr.st.stw_hint & GR_STWHINT_W_DIFF_TMU0) ? v->tmuvtx[0].oow : v->oow;
  float s = v->tmuvtx[0].sow * w, t = v->tmuvtx[0].tow * w, q = toow * w;
  int fm = gr.st.fog_mode & 0xFF;
  glColor4f(unit_of(v->r), unit_of(v->g), unit_of(v->b), unit_of(a));
  if (fm == GR_FOG_WITH_TABLE)
    glFogCoordf(fog_table(w));
  else if (fm == GR_FOG_WITH_ITERATED_ALPHA)
    glFogCoordf(unit_of(v->a));
  else if (fm == GR_FOG_WITH_ITERATED_Z)
    glFogCoordf(v->ooz / 65535.0f);
  glMultiTexCoord4fARB(GL_TEXTURE0_ARB, s, t, 0.0f, q);
  glMultiTexCoord4fARB(GL_TEXTURE1_ARB, s, t, 0.0f, q);
  glVertex4f(v->x * w, v->y * w, depth_of(v) * w, w);
}

/* Makes the state current and opens glBegin(mode). Gives 0 when no
 * window is open. */
static int begin(GLenum mode) {
  if (!gr.open)
    return 0;
  if (sgl_get_current() != gr.gl) {
    sgl_make_current(gr.gl);
    gr_end_prim();
  }
  if (gr.dirty) {
    gr_end_prim();
    gr_validate();
  }
  if (gr.prim != (int)mode) {
    gr_end_prim();
    glBegin(mode);
    gr.prim = (int)mode;
  }
  return 1;
}

/* Draws a point. */
FX_ENTRY void FX_CALL grDrawPoint(const GrVertex *pt) {
  if (!begin(GL_POINTS))
    return;
  vertex(pt);
}

/* Draws a line. */
FX_ENTRY void FX_CALL grDrawLine(const GrVertex *v1, const GrVertex *v2) {
  if (!begin(GL_LINES))
    return;
  vertex(v1);
  vertex(v2);
}

/* Draws a triangle. The cull mode uses the sign of the area: with the
 * y axis down, a triangle in the clockwise direction has a positive
 * area. */
FX_ENTRY void FX_CALL grDrawTriangle(const GrVertex *a, const GrVertex *b, const GrVertex *c) {
  gr.tris_in++;
  if (gr.st.cull != GR_CULL_DISABLE) {
    float area = (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y);
    if ((gr.st.cull == GR_CULL_NEGATIVE && area < 0.0f) ||
        (gr.st.cull == GR_CULL_POSITIVE && area > 0.0f))
      return;
  }
  if (!begin(GL_TRIANGLES))
    return;
  gr.tris_out++;
  vertex(a);
  vertex(b);
  vertex(c);
}

/* Draws a convex polygon as a fan of triangles. */
FX_ENTRY void FX_CALL grDrawPolygon(int nverts, const int ilist[], const GrVertex vlist[]) {
  int i;
  for (i = 2; i < nverts; i++)
    grDrawTriangle(&vlist[ilist[0]], &vlist[ilist[i - 1]], &vlist[ilist[i]]);
}

/* Draws a convex polygon from a list of vertices. */
FX_ENTRY void FX_CALL grDrawPolygonVertexList(int nverts, const GrVertex vlist[]) {
  int i;
  for (i = 2; i < nverts; i++)
    grDrawTriangle(&vlist[0], &vlist[i - 1], &vlist[i]);
}

/* Draws a planar polygon (as grDrawPolygon). */
FX_ENTRY void FX_CALL grDrawPlanarPolygon(int nverts, const int ilist[], const GrVertex vlist[]) {
  grDrawPolygon(nverts, ilist, vlist);
}

/* Draws a planar polygon from a list of vertices. */
FX_ENTRY void FX_CALL grDrawPlanarPolygonVertexList(int nverts, const GrVertex vlist[]) {
  grDrawPolygonVertexList(nverts, vlist);
}

/* Draws a point. softgfx does not antialias. */
FX_ENTRY void FX_CALL grAADrawPoint(const GrVertex *pt) {
  grDrawPoint(pt);
}

/* Draws a line. softgfx does not antialias. */
FX_ENTRY void FX_CALL grAADrawLine(const GrVertex *v1, const GrVertex *v2) {
  grDrawLine(v1, v2);
}

/* Draws a triangle. softgfx does not antialias the edges. */
FX_ENTRY void FX_CALL grAADrawTriangle(const GrVertex *a, const GrVertex *b, const GrVertex *c,
                                       FxBool ab_antialias, FxBool bc_antialias,
                                       FxBool ca_antialias) {
  (void)ab_antialias;
  (void)bc_antialias;
  (void)ca_antialias;
  grDrawTriangle(a, b, c);
}

/* Draws a polygon. softgfx does not antialias the edges. */
FX_ENTRY void FX_CALL grAADrawPolygon(int nverts, const int ilist[], const GrVertex vlist[]) {
  grDrawPolygon(nverts, ilist, vlist);
}

/* Draws a polygon from a list of vertices. softgfx does not antialias
 * the edges. */
FX_ENTRY void FX_CALL grAADrawPolygonVertexList(int nverts, const GrVertex vlist[]) {
  grDrawPolygonVertexList(nverts, vlist);
}
