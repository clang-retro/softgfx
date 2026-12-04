/* dwrite_test.c - tests of softgfx DirectWrite and of the Direct2D text
 * functions.
 *
 * The test makes a small TrueType font of its own (sgfxtest.ttf in the
 * current folder) and sets SGFX_FONTS to the current folder. Thus the
 * test needs no font of the system.
 *
 * The font "SgfxTest" has 1000 units for each em, an ascent of 800 and
 * a descent of 200. It has these glyphs:
 *   0  .notdef  a box, advance 500
 *   1  space    no outline, advance 250
 *   2  block    a box from (50, 0) to (450, 700), advance 500
 *   3  O        a ring: the box of glyph 2 with a hole from (150, 100)
 *               to (350, 600), advance 500
 * The space (U+0020) uses glyph 1, the letter O (U+004F) uses glyph 3,
 * and all the other characters from U+0021 to U+007E use glyph 2.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define COBJMACROS
#include <dwrite.h>
#include <sgfx_d2d.h>
#include <softgfx.h>

#include "harness.h"

#define W 64
#define H 64

static ID2D1Factory *d2d;
static IDWriteFactory *dw;
static uint8_t mem[W * H * 4];

/* The font builder. */

static uint8_t font[4096];
static size_t font_len;

/* Writes a 16-bit big-endian value at the end of the font. */
static void w16(unsigned v) {
  font[font_len++] = (uint8_t)(v >> 8);
  font[font_len++] = (uint8_t)v;
}

/* Writes a 32-bit big-endian value at the end of the font. */
static void w32(uint32_t v) {
  w16(v >> 16);
  w16(v & 0xFFFFu);
}

/* Writes n zero bytes at the end of the font. */
static void wzero(size_t n) {
  while (n--)
    font[font_len++] = 0;
}

/* Writes a 16-bit big-endian value at an offset in the font. */
static void put16(size_t at, unsigned v) {
  font[at] = (uint8_t)(v >> 8);
  font[at + 1] = (uint8_t)v;
}

/* Writes a 32-bit big-endian value at an offset in the font. */
static void put32(size_t at, uint32_t v) {
  put16(at, v >> 16);
  put16(at + 2, v & 0xFFFFu);
}

/* Writes a rectangle contour of a glyph: the points only. cw is 1 for
 * a clockwise contour (y up), which TrueType fills. */
static void rect_points(int x0, int y0, int x1, int y1, int cw, int *xs, int *ys) {
  if (cw) {
    xs[0] = x0, ys[0] = y0;
    xs[1] = x0, ys[1] = y1;
    xs[2] = x1, ys[2] = y1;
    xs[3] = x1, ys[3] = y0;
  } else {
    xs[0] = x0, ys[0] = y0;
    xs[1] = x1, ys[1] = y0;
    xs[2] = x1, ys[2] = y1;
    xs[3] = x0, ys[3] = y1;
  }
}

/* Writes a simple glyph with nc rectangle contours (4 points each). */
static void glyph(int nc, const int *xs, const int *ys) {
  int i, n = nc * 4, px = 0, py = 0;
  int xmin = xs[0], ymin = ys[0], xmax = xs[0], ymax = ys[0];
  for (i = 1; i < n; i++) {
    xmin = xs[i] < xmin ? xs[i] : xmin;
    xmax = xs[i] > xmax ? xs[i] : xmax;
    ymin = ys[i] < ymin ? ys[i] : ymin;
    ymax = ys[i] > ymax ? ys[i] : ymax;
  }
  w16((unsigned)nc);
  w16((unsigned)(xmin & 0xFFFF));
  w16((unsigned)(ymin & 0xFFFF));
  w16((unsigned)(xmax & 0xFFFF));
  w16((unsigned)(ymax & 0xFFFF));
  for (i = 0; i < nc; i++)
    w16((unsigned)(i * 4 + 3));
  w16(0); /* no instructions */
  for (i = 0; i < n; i++)
    font[font_len++] = 0x01; /* on the curve, 16-bit deltas */
  for (i = 0; i < n; i++) {
    w16((unsigned)((xs[i] - px) & 0xFFFF));
    px = xs[i];
  }
  for (i = 0; i < n; i++) {
    w16((unsigned)((ys[i] - py) & 0xFFFF));
    py = ys[i];
  }
  if (font_len & 3)
    wzero(4 - (font_len & 3));
}

/* Writes a name record string as UTF-16BE. */
static void wname16(const char *s) {
  while (*s)
    w16((unsigned char)*s++);
}

/* Makes the test font in the font buffer. */
static void make_font(void) {
  static const char tags[10][5] = {"OS/2", "cmap", "glyf", "head", "hhea",
                                   "hmtx", "loca", "maxp", "name", "post"};
  static const char *names[4] = {"SgfxTest", "Regular", "SgfxTest Regular", "SgfxTest-Regular"};
  static const unsigned name_ids[4] = {1, 2, 4, 6};
  size_t start[10], loca[5], glyf0;
  int xs[8], ys[8], t, i;
  font_len = 0;
  w32(0x00010000u);
  w16(10);
  w16(128);
  w16(3);
  w16(32);
  wzero(16 * 10);
  for (t = 0; t < 10; t++) {
    start[t] = font_len;
    switch (t) {
    case 0: /* OS/2, version 4 */
      w16(4);
      w16(450);
      w16(400);
      w16(5);
      w16(0);
      wzero(16);
      w16(50);  /* yStrikeoutSize */
      w16(300); /* yStrikeoutPosition */
      w16(0);
      wzero(10 + 16 + 4);
      w16(0x40); /* regular */
      w16(0x20);
      w16(0x7E);
      w16(800);
      w16((unsigned)(-200 & 0xFFFF));
      w16(0);
      w16(800);
      w16(200);
      w32(1);
      w32(0);
      w16(500);
      w16(700);
      w16(0);
      w16(0x20);
      w16(1);
      break;
    case 1: /* cmap: one format 6 map for Windows Unicode */
      w16(0);
      w16(1);
      w16(3);
      w16(1);
      w32(12);
      w16(6);
      w16(10 + 95 * 2);
      w16(0);
      w16(0x20);
      w16(95);
      for (i = 0x20; i <= 0x7E; i++)
        w16(i == 0x20 ? 1 : i == 'O' ? 3 : 2);
      break;
    case 2: /* glyf */
      glyf0 = font_len;
      loca[0] = 0;
      rect_points(50, 0, 450, 700, 1, xs, ys);
      glyph(1, xs, ys);
      loca[1] = font_len - glyf0;
      loca[2] = font_len - glyf0; /* the space has no outline */
      glyph(1, xs, ys);
      loca[3] = font_len - glyf0;
      rect_points(150, 100, 350, 600, 0, xs + 4, ys + 4);
      glyph(2, xs, ys);
      loca[4] = font_len - glyf0;
      break;
    case 3: /* head */
      w32(0x00010000u);
      w32(0x00010000u);
      w32(0);
      w32(0x5F0F3CF5u);
      w16(3);
      w16(1000);
      wzero(16);
      w16(0);
      w16(0);
      w16(450);
      w16(700);
      w16(0);
      w16(8);
      w16(2);
      w16(1); /* long loca */
      w16(0);
      break;
    case 4: /* hhea */
      w32(0x00010000u);
      w16(800);
      w16((unsigned)(-200 & 0xFFFF));
      w16(0);
      w16(500);
      w16(0);
      w16(50);
      w16(450);
      w16(1);
      w16(0);
      w16(0);
      wzero(8);
      w16(0);
      w16(4);
      break;
    case 5: /* hmtx */
      w16(500);
      w16(50);
      w16(250);
      w16(0);
      w16(500);
      w16(50);
      w16(500);
      w16(50);
      break;
    case 6: /* loca */
      for (i = 0; i < 5; i++)
        w32((uint32_t)loca[i]);
      break;
    case 7: /* maxp */
      w32(0x00010000u);
      w16(4);
      w16(8);
      w16(2);
      wzero(22);
      break;
    case 8: { /* name */
      size_t off = 0;
      w16(0);
      w16(4);
      w16(6 + 4 * 12);
      for (i = 0; i < 4; i++) {
        size_t len = strlen(names[i]) * 2;
        w16(3);
        w16(1);
        w16(0x409);
        w16(name_ids[i]);
        w16((unsigned)len);
        w16((unsigned)off);
        off += len;
      }
      for (i = 0; i < 4; i++)
        wname16(names[i]);
      break;
    }
    case 9: /* post, version 3 */
      w32(0x00030000u);
      w32(0);
      w16((unsigned)(-100 & 0xFFFF));
      w16(50);
      wzero(20);
      break;
    }
    while (font_len & 3)
      font[font_len++] = 0;
  }
  for (t = 0; t < 10; t++) {
    size_t r = 12 + (size_t)t * 16, end = t < 9 ? start[t + 1] : font_len;
    memcpy(font + r, tags[t], 4);
    put32(r + 4, 0);
    put32(r + 8, (uint32_t)start[t]);
    put32(r + 12, (uint32_t)(end - start[t]));
  }
}

/* Helpers. */

/* Gives a UTF-16 string of an ASCII string (in one of 4 buffers). */
static const WCHAR *ws(const char *s) {
  static WCHAR buf[4][128];
  static int next;
  WCHAR *w = buf[next++ & 3];
  size_t i;
  for (i = 0; s[i] && i < 127; i++)
    w[i] = (WCHAR)(unsigned char)s[i];
  w[i] = 0;
  return w;
}

/* Gives 1 when two floats differ by less than 0.01. */
static int feq(float a, float b) {
  return fabsf(a - b) < 0.01f;
}

/* Gives the alpha of the pixel (x, y) of the memory. */
static unsigned alpha(int x, int y) {
  return mem[((size_t)y * W + (size_t)x) * 4 + 3];
}

/* Makes a memory render target of W x H pixels. */
static ID2D1RenderTarget *target(void) {
  D2D1_RENDER_TARGET_PROPERTIES p;
  ID2D1RenderTarget *rt = NULL;
  memset(&p, 0, sizeof(p));
  p.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
  p.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
  CHECK(SgfxD2D1CreateMemoryRenderTarget(d2d, &p, W, H, mem, W * 4, &rt) == S_OK);
  return rt;
}

/* A geometry sink that counts figures and segments. */
typedef struct count_sink {
  const ID2D1SimplifiedGeometrySinkVtbl *lpVtbl;
  int figs, lines;
} count_sink;

/* Gives the sink itself. */
static HRESULT STDMETHODCALLTYPE cs_qi(ID2D1SimplifiedGeometrySink *This, REFIID riid, void **ppv) {
  (void)riid;
  *ppv = This;
  return S_OK;
}

/* Has no reference count. */
static ULONG STDMETHODCALLTYPE cs_ref(ID2D1SimplifiedGeometrySink *This) {
  (void)This;
  return 1;
}

/* Ignores the fill mode. */
static void STDMETHODCALLTYPE cs_fill(ID2D1SimplifiedGeometrySink *This, D2D1_FILL_MODE m) {
  (void)This;
  (void)m;
}

/* Ignores the segment flags. */
static void STDMETHODCALLTYPE cs_flags(ID2D1SimplifiedGeometrySink *This, D2D1_PATH_SEGMENT f) {
  (void)This;
  (void)f;
}

/* Counts a figure. */
static void STDMETHODCALLTYPE cs_begin(ID2D1SimplifiedGeometrySink *This, D2D1_POINT_2F p, D2D1_FIGURE_BEGIN b) {
  (void)p;
  (void)b;
  ((count_sink *)This)->figs++;
}

/* Counts lines. */
static void STDMETHODCALLTYPE cs_lines(ID2D1SimplifiedGeometrySink *This, const D2D1_POINT_2F *p, UINT32 n) {
  (void)p;
  ((count_sink *)This)->lines += (int)n;
}

/* Ignores curves (the test font has none). */
static void STDMETHODCALLTYPE cs_beziers(ID2D1SimplifiedGeometrySink *This, const D2D1_BEZIER_SEGMENT *b,
                                         UINT32 n) {
  (void)This;
  (void)b;
  (void)n;
}

/* Ignores the end of a figure. */
static void STDMETHODCALLTYPE cs_end(ID2D1SimplifiedGeometrySink *This, D2D1_FIGURE_END e) {
  (void)This;
  (void)e;
}

/* Closes the sink. */
static HRESULT STDMETHODCALLTYPE cs_close(ID2D1SimplifiedGeometrySink *This) {
  (void)This;
  return S_OK;
}

static const ID2D1SimplifiedGeometrySinkVtbl count_sink_vtbl = {
    cs_qi, cs_ref, cs_ref, cs_fill, cs_flags, cs_begin, cs_lines, cs_beziers, cs_end, cs_close,
};

/* The tests. */

/* Writes the font and makes the factories. */
static void test_factory(void) {
  static char env[] = "SGFX_FONTS=.";
  IUnknown *u = NULL;
  IDWriteFactory *iso = NULL;
  IDWriteGdiInterop *gdi = NULL;
  FILE *f;
  make_font();
  f = fopen("sgfxtest.ttf", "wb");
  CHECK(f != NULL);
  if (f) {
    CHECK(fwrite(font, 1, font_len, f) == font_len);
    fclose(f);
  }
  putenv(env);
  CHECK(SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &IID_ID2D1Factory, NULL, (void **)&d2d) == S_OK);
  CHECK(SgfxDWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, &IID_IDWriteFactory, (IUnknown **)&dw) == S_OK);
  CHECK(dw != NULL);
  CHECK(SgfxDWriteCreateFactory(DWRITE_FACTORY_TYPE_ISOLATED, &IID_IDWriteFactory, (IUnknown **)&iso) == S_OK);
  CHECK(iso != NULL && iso != dw);
  if (iso)
    IDWriteFactory_Release(iso);
  CHECK(SgfxDWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, &IID_ID2D1Factory, &u) == E_NOINTERFACE && !u);
  CHECK(IDWriteFactory_GetGdiInterop(dw, &gdi) == E_NOTIMPL && !gdi);
}

/* Tests a font file and a font face. */
static void test_face(void) {
  IDWriteFontFile *file = NULL;
  IDWriteFontFace *face = NULL;
  BOOL ok = FALSE;
  DWRITE_FONT_FILE_TYPE ft;
  DWRITE_FONT_FACE_TYPE fct;
  UINT32 nfaces = 0, cps[3] = {'O', ' ', 'A'};
  UINT16 gi[3] = {0, 0, 0};
  DWRITE_FONT_METRICS fm;
  DWRITE_GLYPH_METRICS gm;
  count_sink sink;
  CHECK(IDWriteFactory_CreateFontFileReference(dw, ws("sgfxtest.ttf"), NULL, &file) == S_OK);
  if (!file)
    return;
  CHECK(IDWriteFontFile_Analyze(file, &ok, &ft, &fct, &nfaces) == S_OK);
  CHECK(ok && ft == DWRITE_FONT_FILE_TYPE_TRUETYPE && fct == DWRITE_FONT_FACE_TYPE_TRUETYPE && nfaces == 1);
  CHECK(IDWriteFactory_CreateFontFace(dw, DWRITE_FONT_FACE_TYPE_TRUETYPE, 1, &file, 0,
                                      DWRITE_FONT_SIMULATIONS_NONE, &face) == S_OK);
  IDWriteFontFile_Release(file);
  if (!face)
    return;
  IDWriteFontFace_GetMetrics(face, &fm);
  CHECK(fm.designUnitsPerEm == 1000 && fm.ascent == 800 && fm.descent == 200 && fm.lineGap == 0);
  CHECK(fm.underlinePosition == -100 && fm.underlineThickness == 50);
  CHECK(fm.strikethroughPosition == 300 && fm.strikethroughThickness == 50);
  CHECK(fm.capHeight == 700 && fm.xHeight == 500);
  CHECK(IDWriteFontFace_GetGlyphCount(face) == 4);
  CHECK(IDWriteFontFace_GetGlyphIndices(face, cps, 3, gi) == S_OK);
  CHECK(gi[0] == 3 && gi[1] == 1 && gi[2] == 2);
  CHECK(IDWriteFontFace_GetDesignGlyphMetrics(face, gi, 1, &gm, FALSE) == S_OK);
  CHECK(gm.advanceWidth == 500 && gm.leftSideBearing == 50 && gm.rightSideBearing == 50);
  CHECK(IDWriteFontFace_GetDesignGlyphMetrics(face, gi + 1, 1, &gm, FALSE) == S_OK && gm.advanceWidth == 250);
  sink.lpVtbl = &count_sink_vtbl;
  sink.figs = 0;
  sink.lines = 0;
  CHECK(IDWriteFontFace_GetGlyphRunOutline(face, 20.0f, gi, NULL, NULL, 3, FALSE, FALSE,
                                           (IDWriteGeometrySink *)&sink) == S_OK);
  CHECK(sink.figs == 3 && sink.lines >= 9);
  IDWriteFontFace_Release(face);
}

/* Tests the system collection with the test font. */
static void test_collection(void) {
  IDWriteFontCollection *coll = NULL;
  IDWriteFontFamily *fam = NULL;
  IDWriteFont *font_obj = NULL;
  IDWriteLocalizedStrings *names = NULL;
  UINT32 index = 99, li = 99;
  BOOL exists = FALSE;
  WCHAR name[32];
  CHECK(IDWriteFactory_GetSystemFontCollection(dw, &coll, FALSE) == S_OK && coll);
  if (!coll)
    return;
  CHECK(IDWriteFontCollection_FindFamilyName(coll, ws("sgfxtest"), &index, &exists) == S_OK && exists);
  if (!exists) {
    IDWriteFontCollection_Release(coll);
    return;
  }
  CHECK(IDWriteFontCollection_GetFontFamily(coll, index, &fam) == S_OK && fam);
  CHECK(IDWriteFontFamily_GetFamilyNames(fam, &names) == S_OK && names);
  if (names) {
    CHECK(IDWriteLocalizedStrings_FindLocaleName(names, ws("en-us"), &li, &exists) == S_OK && exists);
    CHECK(IDWriteLocalizedStrings_GetString(names, li, name, 32) == S_OK);
    CHECK(memcmp(name, ws("SgfxTest"), 9 * sizeof(WCHAR)) == 0);
    IDWriteLocalizedStrings_Release(names);
  }
  CHECK(IDWriteFontFamily_GetFirstMatchingFont(fam, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STRETCH_NORMAL,
                                               DWRITE_FONT_STYLE_ITALIC, &font_obj) == S_OK && font_obj);
  if (font_obj) {
    CHECK(IDWriteFont_GetSimulations(font_obj) ==
          (DWRITE_FONT_SIMULATIONS_BOLD | DWRITE_FONT_SIMULATIONS_OBLIQUE));
    CHECK(IDWriteFont_GetWeight(font_obj) == DWRITE_FONT_WEIGHT_NORMAL);
    IDWriteFont_Release(font_obj);
  }
  IDWriteFontFamily_Release(fam);
  IDWriteFontCollection_Release(coll);
}

#ifdef SGFX_WINDOWS
/* Keeps the name of a TrueType family that EnumFontFamiliesExA gives:
 * Tahoma when GDI has it, else the first family. */
static int CALLBACK found_tt(const LOGFONTA *lf, const TEXTMETRICA *tm, DWORD type, LPARAM lp) {
  char *name = (char *)lp;
  (void)tm;
  if (!(type & TRUETYPE_FONTTYPE) || lf->lfFaceName[0] == '@' || !strcmp(lf->lfFaceName, "SgfxTest"))
    return 1;
  if (!name[0] || !strcmp(lf->lfFaceName, "Tahoma")) {
    memcpy(name, lf->lfFaceName, LF_FACESIZE);
    name[LF_FACESIZE - 1] = 0;
  }
  return 1;
}

/* Tests the fonts that the system collection gets from GDI. Wine keeps
 * its own fonts out of the Fonts folder, so GetFontData gives them.
 * When GDI has a TrueType family, DirectWrite must find it and measure
 * text with it. */
static void test_gdi_fonts(void) {
  IDWriteFontCollection *coll = NULL;
  IDWriteTextFormat *fmt = NULL;
  IDWriteTextLayout *tl = NULL;
  DWRITE_TEXT_METRICS tm;
  LOGFONTA lf;
  HDC dc = CreateCompatibleDC(NULL);
  UINT32 index = 0;
  BOOL exists = FALSE;
  char name[LF_FACESIZE];
  memset(&lf, 0, sizeof(lf));
  memset(name, 0, sizeof(name));
  lf.lfCharSet = DEFAULT_CHARSET;
  EnumFontFamiliesExA(dc, &lf, (FONTENUMPROCA)found_tt, (LPARAM)name, 0);
  DeleteDC(dc);
  printf("GDI TrueType family: %s\n", name[0] ? name : "(none)");
  if (!name[0])
    return;
  CHECK(IDWriteFactory_GetSystemFontCollection(dw, &coll, FALSE) == S_OK && coll);
  if (!coll)
    return;
  CHECK(IDWriteFontCollection_FindFamilyName(coll, ws(name), &index, &exists) == S_OK && exists);
  IDWriteFontCollection_Release(coll);
  CHECK(IDWriteFactory_CreateTextFormat(dw, ws(name), NULL, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
                                        DWRITE_FONT_STRETCH_NORMAL, 20.0f, ws(""), &fmt) == S_OK);
  if (!fmt)
    return;
  CHECK(IDWriteFactory_CreateTextLayout(dw, ws("Hello"), 5, fmt, 200.0f, 40.0f, &tl) == S_OK);
  if (tl) {
    CHECK(IDWriteTextLayout_GetMetrics(tl, &tm) == S_OK && tm.width > 20.0f && tm.width < 100.0f);
    IDWriteTextLayout_Release(tl);
  }
  IDWriteTextFormat_Release(fmt);
}
#endif

/* Makes the text format "SgfxTest" of 20 DIPs. */
static IDWriteTextFormat *format(void) {
  IDWriteTextFormat *fmt = NULL;
  CHECK(IDWriteFactory_CreateTextFormat(dw, ws("SgfxTest"), NULL, DWRITE_FONT_WEIGHT_NORMAL,
                                        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 20.0f, ws("en-us"),
                                        &fmt) == S_OK);
  return fmt;
}

/* Tests a text layout: line breaks, metrics and hit tests. Each O is
 * 10 DIPs wide and the space is 5 DIPs wide. */
static void test_layout(void) {
  IDWriteTextFormat *fmt = format();
  IDWriteTextLayout *tl = NULL;
  DWRITE_TEXT_METRICS tm;
  DWRITE_LINE_METRICS lm[4];
  DWRITE_HIT_TEST_METRICS ht;
  UINT32 nlines = 0;
  BOOL trailing = TRUE, inside = FALSE;
  FLOAT x = -1, y = -1, minw = 0;
  if (!fmt)
    return;
  CHECK(feq(IDWriteTextFormat_GetFontSize(fmt), 20.0f));
  CHECK(IDWriteFactory_CreateTextLayout(dw, ws("OOO OOO"), 7, fmt, 40.0f, 100.0f, &tl) == S_OK && tl);
  if (!tl) {
    IDWriteTextFormat_Release(fmt);
    return;
  }
  CHECK(IDWriteTextLayout_GetMetrics(tl, &tm) == S_OK);
  CHECK(tm.lineCount == 2 && feq(tm.width, 30.0f) && feq(tm.height, 40.0f));
  CHECK(IDWriteTextLayout_GetLineMetrics(tl, lm, 4, &nlines) == S_OK && nlines == 2);
  CHECK(lm[0].length == 4 && lm[0].trailingWhitespaceLength == 1 && lm[1].length == 3);
  CHECK(feq(lm[0].height, 20.0f) && feq(lm[0].baseline, 16.0f));
  CHECK(IDWriteTextLayout_HitTestPoint(tl, 13.0f, 25.0f, &trailing, &inside, &ht) == S_OK);
  CHECK(ht.textPosition == 5 && inside && !trailing && feq(ht.left, 10.0f) && feq(ht.top, 20.0f));
  CHECK(IDWriteTextLayout_HitTestTextPosition(tl, 5, FALSE, &x, &y, &ht) == S_OK);
  CHECK(feq(x, 10.0f) && feq(y, 20.0f) && feq(ht.width, 10.0f));
  CHECK(IDWriteTextLayout_DetermineMinWidth(tl, &minw) == S_OK && feq(minw, 30.0f));
  CHECK(IDWriteTextLayout_SetWordWrapping(tl, DWRITE_WORD_WRAPPING_NO_WRAP) == S_OK);
  CHECK(IDWriteTextLayout_GetMetrics(tl, &tm) == S_OK);
  CHECK(tm.lineCount == 1 && feq(tm.width, 65.0f));
  IDWriteTextLayout_Release(tl);
  IDWriteTextFormat_Release(fmt);
}

/* Tests DrawText, DrawTextLayout with an underline, and DrawGlyphRun. */
static void test_draw(void) {
  ID2D1RenderTarget *rt = target();
  ID2D1SolidColorBrush *br = NULL;
  IDWriteTextFormat *fmt = format();
  IDWriteTextLayout *tl = NULL;
  D2D1_COLOR_F black = {0, 0, 0, 1};
  D2D1_RECT_F r = {0, 0, 64, 64};
  D2D1_POINT_2F o;
  DWRITE_TEXT_RANGE all = {0, 1};
  if (!rt || !fmt)
    return;
  CHECK(ID2D1RenderTarget_CreateSolidColorBrush(rt, &black, NULL, &br) == S_OK);
  /* DrawText of "O": the ring is from x 1 to 9 and from y 2 to 16; the
   * hole is from x 3 to 7 and from y 4 to 14. */
  ID2D1RenderTarget_BeginDraw(rt);
  ID2D1RenderTarget_Clear(rt, NULL);
  ID2D1RenderTarget_DrawText(rt, ws("O"), 1, fmt, &r, (ID2D1Brush *)br, D2D1_DRAW_TEXT_OPTIONS_NONE,
                             DWRITE_MEASURING_MODE_NATURAL);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(alpha(2, 9) > 200 && alpha(8, 3) > 200);
  CHECK(alpha(5, 9) < 50 && alpha(0, 9) < 50 && alpha(12, 9) < 50 && alpha(5, 1) < 50 && alpha(5, 17) < 50);
  /* DrawTextLayout with an underline: the line is from y 18 to 19. */
  CHECK(IDWriteFactory_CreateTextLayout(dw, ws("O"), 1, fmt, 64.0f, 64.0f, &tl) == S_OK && tl);
  if (tl) {
    CHECK(IDWriteTextLayout_SetUnderline(tl, TRUE, all) == S_OK);
    ID2D1RenderTarget_BeginDraw(rt);
    ID2D1RenderTarget_Clear(rt, NULL);
    o.x = 0;
    o.y = 0;
    ID2D1RenderTarget_DrawTextLayout(rt, o, tl, (ID2D1Brush *)br, D2D1_DRAW_TEXT_OPTIONS_NONE);
    CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
    CHECK(alpha(2, 9) > 200 && alpha(5, 9) < 50);
    CHECK(alpha(5, 18) > 200 && alpha(5, 20) < 50);
    IDWriteTextLayout_Release(tl);
  }
  /* DrawGlyphRun of glyph 2 at (10, 40): a box from x 11 to 19 and
   * from y 26 to 40. */
  {
    IDWriteFontFile *file = NULL;
    IDWriteFontFace *face = NULL;
    UINT16 g = 2;
    DWRITE_GLYPH_RUN run;
    CHECK(IDWriteFactory_CreateFontFileReference(dw, ws("sgfxtest.ttf"), NULL, &file) == S_OK);
    if (file) {
      CHECK(IDWriteFactory_CreateFontFace(dw, DWRITE_FONT_FACE_TYPE_TRUETYPE, 1, &file, 0,
                                          DWRITE_FONT_SIMULATIONS_NONE, &face) == S_OK);
      IDWriteFontFile_Release(file);
    }
    if (face) {
      memset(&run, 0, sizeof(run));
      run.fontFace = face;
      run.fontEmSize = 20.0f;
      run.glyphCount = 1;
      run.glyphIndices = &g;
      ID2D1RenderTarget_BeginDraw(rt);
      ID2D1RenderTarget_Clear(rt, NULL);
      o.x = 10;
      o.y = 40;
      ID2D1RenderTarget_DrawGlyphRun(rt, o, &run, (ID2D1Brush *)br, DWRITE_MEASURING_MODE_NATURAL);
      CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
      CHECK(alpha(15, 33) > 200 && alpha(12, 27) > 200);
      CHECK(alpha(9, 33) < 50 && alpha(21, 33) < 50 && alpha(15, 24) < 50 && alpha(15, 41) < 50);
      IDWriteFontFace_Release(face);
    }
  }
  if (br)
    ID2D1SolidColorBrush_Release(br);
  IDWriteTextFormat_Release(fmt);
  ID2D1RenderTarget_Release(rt);
}

/* Runs the tests. */
int main(void) {
  test_factory();
  test_face();
  test_collection();
#ifdef SGFX_WINDOWS
  test_gdi_fonts();
#endif
  test_layout();
  test_draw();
  IDWriteFactory_Release(dw);
  ID2D1Factory_Release(d2d);
  remove("sgfxtest.ttf");
  return DONE("dwrite");
}
