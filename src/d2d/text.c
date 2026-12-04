/* text.c - the text functions of the softgfx Direct2D render targets.
 *
 * DrawGlyphRun fills the outlines of the glyphs. For a font face of
 * softgfx it uses the glyph paths of the face. For a font face of
 * another DirectWrite (for example dwrite.dll), it gets the outlines
 * through the public method GetGlyphRunOutline.
 *
 * DrawTextLayout calls the Draw method of the layout with a text
 * renderer of this file. Thus a layout of another DirectWrite also
 * works. DrawText makes a layout of softgfx DirectWrite and draws it.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "dw_int.h"

#include <stdlib.h>
#include <string.h>

/* A geometry sink that writes into a path. */

/* A sink on the stack that adds the figures to a path. */
typedef struct path_sink {
  const ID2D1SimplifiedGeometrySinkVtbl *lpVtbl;
  d2d_path *p;
} path_sink;

/* Gives the interfaces of the sink. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ps_QueryInterface(ID2D1SimplifiedGeometrySink *This, REFIID riid,
                                                              void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1SimplifiedGeometrySink, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  return S_OK;
}

/* Adds a reference: the sink is on the stack, so it has no count. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ps_AddRef(ID2D1SimplifiedGeometrySink *This) {
  (void)This;
  return 1;
}

/* Removes a reference: the sink is on the stack, so it has no count. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ps_Release(ID2D1SimplifiedGeometrySink *This) {
  (void)This;
  return 1;
}

/* Sets the fill mode of the path. */
static D2D_METHOD void STDMETHODCALLTYPE ps_SetFillMode(ID2D1SimplifiedGeometrySink *This, D2D1_FILL_MODE mode) {
  ((path_sink *)This)->p->fill_mode = mode;
}

/* Ignores the segment flags: a fill does not use them. */
static D2D_METHOD void STDMETHODCALLTYPE ps_SetSegmentFlags(ID2D1SimplifiedGeometrySink *This,
                                                            D2D1_PATH_SEGMENT flags) {
  (void)This;
  (void)flags;
}

/* Starts a figure. */
static D2D_METHOD void STDMETHODCALLTYPE ps_BeginFigure(ID2D1SimplifiedGeometrySink *This, D2D1_POINT_2F pt,
                                                        D2D1_FIGURE_BEGIN begin) {
  d2d_pt q;
  q.x = pt.x;
  q.y = pt.y;
  d2d_path_begin(((path_sink *)This)->p, q, begin == D2D1_FIGURE_BEGIN_HOLLOW);
}

/* Adds lines. */
static D2D_METHOD void STDMETHODCALLTYPE ps_AddLines(ID2D1SimplifiedGeometrySink *This, const D2D1_POINT_2F *pts,
                                                     UINT32 n) {
  UINT32 i;
  for (i = 0; pts && i < n; i++) {
    d2d_pt q;
    q.x = pts[i].x;
    q.y = pts[i].y;
    d2d_path_line(((path_sink *)This)->p, q, 0);
  }
}

/* Adds cubic curves. */
static D2D_METHOD void STDMETHODCALLTYPE ps_AddBeziers(ID2D1SimplifiedGeometrySink *This,
                                                       const D2D1_BEZIER_SEGMENT *bz, UINT32 n) {
  UINT32 i;
  for (i = 0; bz && i < n; i++) {
    d2d_pt a, b, c;
    a.x = bz[i].point1.x;
    a.y = bz[i].point1.y;
    b.x = bz[i].point2.x;
    b.y = bz[i].point2.y;
    c.x = bz[i].point3.x;
    c.y = bz[i].point3.y;
    d2d_path_cubic(((path_sink *)This)->p, a, b, c, 0);
  }
}

/* Ends a figure. */
static D2D_METHOD void STDMETHODCALLTYPE ps_EndFigure(ID2D1SimplifiedGeometrySink *This, D2D1_FIGURE_END end) {
  d2d_path_end(((path_sink *)This)->p, end == D2D1_FIGURE_END_CLOSED);
}

/* Closes the sink. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ps_Close(ID2D1SimplifiedGeometrySink *This) {
  d2d_path *p = ((path_sink *)This)->p;
  if (p->open_fig)
    d2d_path_end(p, 1);
  return p->error ? E_OUTOFMEMORY : S_OK;
}

static const ID2D1SimplifiedGeometrySinkVtbl path_sink_vtbl = {
    ps_QueryInterface, ps_AddRef,  ps_Release,    ps_SetFillMode, ps_SetSegmentFlags,
    ps_BeginFigure,    ps_AddLines, ps_AddBeziers, ps_EndFigure,   ps_Close,
};

/* Glyph runs. */

/* Gives the advance of glyph i of a run in DIPs. */
static float run_advance(const DWRITE_GLYPH_RUN *run, UINT32 i) {
  DWRITE_FONT_METRICS fm;
  DWRITE_GLYPH_METRICS gm;
  if (run->glyphAdvances)
    return run->glyphAdvances[i];
  IDWriteFontFace_GetMetrics(run->fontFace, &fm);
  if (!fm.designUnitsPerEm ||
      FAILED(IDWriteFontFace_GetDesignGlyphMetrics(run->fontFace, &run->glyphIndices[i], 1, &gm, run->isSideways)))
    return 0.0f;
  return (float)gm.advanceWidth * run->fontEmSize / (float)fm.designUnitsPerEm;
}

/* Adds the outlines of the glyphs of a face of softgfx to E. */
static void edges_of_run(d2d_edges *E, dw_face *face, const DWRITE_GLYPH_RUN *run, D2D1_POINT_2F origin,
                         const D2D1_MATRIX_3X2_F *dev) {
  const ttf_face *tt = dw_face_ttf(face);
  float scale = run->fontEmSize / (float)tt->units_per_em;
  float bold = (dw_face_sims(face) & DWRITE_FONT_SIMULATIONS_BOLD) ? run->fontEmSize / 48.0f : 0.0f;
  int rtl = run->bidiLevel & 1;
  float x = 0.0f;
  UINT32 i;
  for (i = 0; i < run->glyphCount; i++) {
    const d2d_path *p = dw_face_glyph(face, run->glyphIndices[i]);
    float adv = run_advance(run, i), gx, gy = 0.0f;
    if (rtl)
      x -= adv;
    gx = x;
    if (run->glyphOffsets) {
      gx += rtl ? -run->glyphOffsets[i].advanceOffset : run->glyphOffsets[i].advanceOffset;
      gy -= run->glyphOffsets[i].ascenderOffset;
    }
    if (p) {
      D2D1_MATRIX_3X2_F g, m;
      g._11 = scale;
      g._12 = 0.0f;
      g._21 = 0.0f;
      g._22 = scale;
      g._31 = origin.x + gx;
      g._32 = origin.y + gy;
      d2d_mat_mul(&m, &g, dev);
      d2d_edges_fill_path(E, p, &m, D2D1_DEFAULT_FLATTENING_TOLERANCE);
      if (bold > 0.0f) {
        /* The bold simulation: a second copy a small distance to the
         * right. The fill uses the nonzero rule, so the copies join. */
        g._31 += bold;
        d2d_mat_mul(&m, &g, dev);
        d2d_edges_fill_path(E, p, &m, D2D1_DEFAULT_FLATTENING_TOLERANCE);
      }
    }
    if (!rtl)
      x += adv;
  }
}

/* Draws glyphs: fills their outlines with the brush. */
void d2d_draw_glyph_run(d2d_rt *rt, D2D1_POINT_2F origin, const DWRITE_GLYPH_RUN *run, ID2D1Brush *brush,
                        DWRITE_MEASURING_MODE mm) {
  D2D1_MATRIX_3X2_F dev;
  D2D1_ANTIALIAS_MODE keep;
  d2d_edges E;
  dw_face *face;
  (void)mm;
  if (!run || !run->fontFace || !run->glyphCount || !run->glyphIndices || !brush)
    return;
  d2d_rt_world_device(rt, &dev);
  d2d_edges_init(&E);
  face = dw_face_impl(run->fontFace);
  if (face) {
    edges_of_run(&E, face, run, origin, &dev);
  } else {
    /* A face of another DirectWrite: use its public outline method. */
    d2d_path p;
    path_sink sink;
    D2D1_MATRIX_3X2_F t, m;
    memset(&p, 0, sizeof(p));
    p.fill_mode = D2D1_FILL_MODE_WINDING;
    sink.lpVtbl = &path_sink_vtbl;
    sink.p = &p;
    if (SUCCEEDED(IDWriteFontFace_GetGlyphRunOutline(run->fontFace, run->fontEmSize, run->glyphIndices,
                                                     run->glyphAdvances, run->glyphOffsets, run->glyphCount,
                                                     run->isSideways, run->bidiLevel & 1,
                                                     (IDWriteGeometrySink *)&sink))) {
      ps_Close((ID2D1SimplifiedGeometrySink *)&sink);
      d2d_mat_identity(&t);
      t._31 = origin.x;
      t._32 = origin.y;
      d2d_mat_mul(&m, &t, &dev);
      d2d_edges_fill_path(&E, &p, &m, D2D1_DEFAULT_FLATTENING_TOLERANCE);
    }
    d2d_path_free(&p);
  }
  if (E.n || E.error) {
    keep = rt->state.antialiasMode;
    rt->state.antialiasMode = rt->state.textAntialiasMode == D2D1_TEXT_ANTIALIAS_MODE_ALIASED
                                  ? D2D1_ANTIALIAS_MODE_ALIASED
                                  : D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
    d2d_rt_fill_edges(rt, &E, 1, brush, NULL);
    rt->state.antialiasMode = keep;
  }
  d2d_edges_free(&E);
}

/* The text renderer of DrawTextLayout. */

/* A text renderer on the stack. */
typedef struct text_renderer {
  const IDWriteTextRendererVtbl *lpVtbl;
  d2d_rt *rt;
  ID2D1Brush *brush;
  D2D1_DRAW_TEXT_OPTIONS opt;
} text_renderer;

/* Gives the interfaces of the renderer. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_QueryInterface(IDWriteTextRenderer *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteTextRenderer, &IID_IDWritePixelSnapping, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  return S_OK;
}

/* Adds a reference: the renderer is on the stack, so it has no count. */
static D2D_METHOD ULONG STDMETHODCALLTYPE tr_AddRef(IDWriteTextRenderer *This) {
  (void)This;
  return 1;
}

/* Removes a reference: the renderer is on the stack, so it has no
 * count. */
static D2D_METHOD ULONG STDMETHODCALLTYPE tr_Release(IDWriteTextRenderer *This) {
  (void)This;
  return 1;
}

/* Tells the layout if it must not move glyphs to whole pixels. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_IsPixelSnappingDisabled(IDWriteTextRenderer *This, void *ctx,
                                                                       BOOL *disabled) {
  (void)ctx;
  if (!disabled)
    return E_INVALIDARG;
  *disabled = (((text_renderer *)This)->opt & D2D1_DRAW_TEXT_OPTIONS_NO_SNAP) ? TRUE : FALSE;
  return S_OK;
}

/* Gives the world transform of the render target. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_GetCurrentTransform(IDWriteTextRenderer *This, void *ctx,
                                                                   DWRITE_MATRIX *m) {
  const D2D1_MATRIX_3X2_F *t = &((text_renderer *)This)->rt->state.transform;
  (void)ctx;
  if (!m)
    return E_INVALIDARG;
  m->m11 = t->_11;
  m->m12 = t->_12;
  m->m21 = t->_21;
  m->m22 = t->_22;
  m->dx = t->_31;
  m->dy = t->_32;
  return S_OK;
}

/* Gives the number of pixels for each DIP. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_GetPixelsPerDip(IDWriteTextRenderer *This, void *ctx, FLOAT *ppd) {
  (void)ctx;
  if (!ppd)
    return E_INVALIDARG;
  *ppd = ((text_renderer *)This)->rt->dpi_x / 96.0f;
  return S_OK;
}

/* Gives the brush of a drawing effect when it is a brush of softgfx,
 * else the brush of the call. The result has no reference. */
static ID2D1Brush *effect_brush(text_renderer *r, IUnknown *effect) {
  ID2D1Brush *b = NULL;
  if (effect && SUCCEEDED(effect->lpVtbl->QueryInterface(effect, &IID_ID2D1Brush, (void **)&b)) && b) {
    int ours = d2d_is_brush(b);
    ID2D1Brush_Release(b);
    if (ours)
      return b; /* the effect keeps a reference */
  }
  return r->brush;
}

/* Draws a glyph run of the layout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_DrawGlyphRun(IDWriteTextRenderer *This, void *ctx, FLOAT x, FLOAT y,
                                                            DWRITE_MEASURING_MODE mm, const DWRITE_GLYPH_RUN *run,
                                                            const DWRITE_GLYPH_RUN_DESCRIPTION *desc,
                                                            IUnknown *effect) {
  text_renderer *r = (text_renderer *)This;
  D2D1_POINT_2F o;
  (void)ctx;
  (void)desc;
  o.x = x;
  o.y = y;
  d2d_draw_glyph_run(r->rt, o, run, effect_brush(r, effect), mm);
  return S_OK;
}

/* Fills a line of the text (an underline or a strikethrough). */
static void fill_line(text_renderer *r, FLOAT x, FLOAT y, FLOAT w, FLOAT offset, FLOAT thick, IUnknown *effect) {
  D2D1_RECT_F rc;
  if (thick <= 0.0f)
    thick = 1.0f;
  rc.left = x;
  rc.right = x + w;
  rc.top = y + offset;
  rc.bottom = y + offset + thick;
  ID2D1RenderTarget_FillRectangle((ID2D1RenderTarget *)r->rt, &rc, effect_brush(r, effect));
}

/* Draws an underline. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_DrawUnderline(IDWriteTextRenderer *This, void *ctx, FLOAT x, FLOAT y,
                                                             const DWRITE_UNDERLINE *u, IUnknown *effect) {
  (void)ctx;
  if (u)
    fill_line((text_renderer *)This, x, y, u->width, u->offset, u->thickness, effect);
  return S_OK;
}

/* Draws a strikethrough. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_DrawStrikethrough(IDWriteTextRenderer *This, void *ctx, FLOAT x,
                                                                 FLOAT y, const DWRITE_STRIKETHROUGH *s,
                                                                 IUnknown *effect) {
  (void)ctx;
  if (s)
    fill_line((text_renderer *)This, x, y, s->width, s->offset, s->thickness, effect);
  return S_OK;
}

/* Draws an inline object: it calls the Draw method of the object. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE tr_DrawInlineObject(IDWriteTextRenderer *This, void *ctx, FLOAT x,
                                                                FLOAT y, IDWriteInlineObject *obj, BOOL sideways,
                                                                BOOL rtl, IUnknown *effect) {
  if (!obj)
    return E_INVALIDARG;
  return IDWriteInlineObject_Draw(obj, ctx, This, x, y, sideways, rtl, effect);
}

static const IDWriteTextRendererVtbl text_renderer_vtbl = {
    tr_QueryInterface,   tr_AddRef,       tr_Release,       tr_IsPixelSnappingDisabled,
    tr_GetCurrentTransform, tr_GetPixelsPerDip, tr_DrawGlyphRun, tr_DrawUnderline,
    tr_DrawStrikethrough, tr_DrawInlineObject,
};

/* Draws a text layout of any DirectWrite through its Draw method. */
void d2d_draw_text_layout(d2d_rt *rt, D2D1_POINT_2F origin, IDWriteTextLayout *layout, ID2D1Brush *brush,
                          D2D1_DRAW_TEXT_OPTIONS opt) {
  text_renderer r;
  if (!layout || !brush)
    return;
  r.lpVtbl = &text_renderer_vtbl;
  r.rt = rt;
  r.brush = brush;
  r.opt = opt;
  if (opt & D2D1_DRAW_TEXT_OPTIONS_CLIP) {
    DWRITE_TEXT_METRICS tm;
    D2D1_RECT_F clip;
    memset(&tm, 0, sizeof(tm));
    tm.layoutWidth = IDWriteTextLayout_GetMaxWidth(layout);
    tm.layoutHeight = IDWriteTextLayout_GetMaxHeight(layout);
    clip.left = origin.x;
    clip.top = origin.y;
    clip.right = origin.x + tm.layoutWidth;
    clip.bottom = origin.y + tm.layoutHeight;
    ID2D1RenderTarget_PushAxisAlignedClip((ID2D1RenderTarget *)rt, &clip, D2D1_ANTIALIAS_MODE_ALIASED);
    IDWriteTextLayout_Draw(layout, NULL, (IDWriteTextRenderer *)&r, origin.x, origin.y);
    ID2D1RenderTarget_PopAxisAlignedClip((ID2D1RenderTarget *)rt);
  } else {
    IDWriteTextLayout_Draw(layout, NULL, (IDWriteTextRenderer *)&r, origin.x, origin.y);
  }
}

/* Draws text in a rectangle: it makes a layout of softgfx DirectWrite
 * with the format (of any DirectWrite) and draws it. */
void d2d_draw_text(d2d_rt *rt, const WCHAR *s, UINT32 len, IDWriteTextFormat *fmt, const D2D1_RECT_F *r,
                   ID2D1Brush *brush, D2D1_DRAW_TEXT_OPTIONS opt, DWRITE_MEASURING_MODE mm) {
  IDWriteTextLayout *layout = NULL;
  D2D1_POINT_2F o;
  FLOAT w, h, ppd = 0.0f;
  if (!s || !len || !fmt || !r || !brush)
    return;
  w = r->right - r->left;
  h = r->bottom - r->top;
  if (w < 0.0f)
    w = 0.0f;
  if (h < 0.0f)
    h = 0.0f;
  if (mm != DWRITE_MEASURING_MODE_NATURAL)
    ppd = rt->dpi_y / 96.0f;
  if (FAILED(dw_layout_create(s, len, fmt, w, h, ppd, &layout)) || !layout) {
    if (SUCCEEDED(rt->error))
      rt->error = E_OUTOFMEMORY;
    return;
  }
  o.x = r->left;
  o.y = r->top;
  d2d_draw_text_layout(rt, o, layout, brush, opt);
  IDWriteTextLayout_Release(layout);
}
