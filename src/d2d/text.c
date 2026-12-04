/* text.c - the text functions of the softgfx Direct2D render targets.
 *
 * DirectWrite is not in this version of softgfx: DrawText,
 * DrawTextLayout and DrawGlyphRun draw nothing, and
 * SgfxDWriteCreateFactory gives E_NOTIMPL.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d2d_int.h"

/* Draws text: nothing for now. */
void d2d_draw_text(d2d_rt *rt, const WCHAR *s, UINT32 len, IDWriteTextFormat *fmt, const D2D1_RECT_F *r,
                   ID2D1Brush *brush, D2D1_DRAW_TEXT_OPTIONS opt, DWRITE_MEASURING_MODE mm) {
  (void)rt;
  (void)s;
  (void)len;
  (void)fmt;
  (void)r;
  (void)brush;
  (void)opt;
  (void)mm;
}

/* Draws a text layout: nothing for now. */
void d2d_draw_text_layout(d2d_rt *rt, D2D1_POINT_2F origin, IDWriteTextLayout *layout, ID2D1Brush *brush,
                          D2D1_DRAW_TEXT_OPTIONS opt) {
  (void)rt;
  (void)origin;
  (void)layout;
  (void)brush;
  (void)opt;
}

/* Draws glyphs: nothing for now. */
void d2d_draw_glyph_run(d2d_rt *rt, D2D1_POINT_2F origin, const DWRITE_GLYPH_RUN *run, ID2D1Brush *brush,
                        DWRITE_MEASURING_MODE mm) {
  (void)rt;
  (void)origin;
  (void)run;
  (void)brush;
  (void)mm;
}

/* Makes a DirectWrite factory. This version has no DirectWrite: it sets
 * *factory to NULL and gives E_NOTIMPL. */
HRESULT WINAPI SgfxDWriteCreateFactory(int factoryType, REFIID iid, IUnknown **factory) {
  (void)factoryType;
  (void)iid;
  if (factory)
    *factory = NULL;
  return E_NOTIMPL;
}
