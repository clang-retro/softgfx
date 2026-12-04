/* d2ddemo.c - a Direct2D example for all the platforms of softgfx.
 *
 * It makes a factory with SgfxD2D1CreateFactory and a window render
 * target. Each frame, it fills the window with a linear gradient, turns
 * a star path with a radial gradient fill and a dashed outline, and
 * draws a row of anti-aliased circles in a layer with half opacity.
 * A title at the top uses DrawText with the DirectWrite of softgfx
 * (the font is "Arial" or a similar font of the system; when the
 * system has no fonts, the title is not drawn).
 * Push Esc to stop.
 *
 *   d2ddemo [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "d2ddemo: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COBJMACROS
#include <softgfx.h>
#include <dwrite.h>
#include <sgfx_d2d.h>

#define W 320
#define H 240

/* Gives a color. */
static D2D1_COLOR_F rgba(float r, float g, float b, float a) {
  D2D1_COLOR_F c;
  c.r = r;
  c.g = g;
  c.b = b;
  c.a = a;
  return c;
}

/* Gives a point. */
static D2D1_POINT_2F pt(float x, float y) {
  D2D1_POINT_2F p;
  p.x = x;
  p.y = y;
  return p;
}

/* Makes a star path with five points and its center at (0, 0).
 * Gives NULL on failure. */
static ID2D1PathGeometry *make_star(ID2D1Factory *f) {
  ID2D1PathGeometry *g = NULL;
  ID2D1GeometrySink *s = NULL;
  int i;
  if (ID2D1Factory_CreatePathGeometry(f, &g) != S_OK)
    return NULL;
  if (ID2D1PathGeometry_Open(g, &s) != S_OK) {
    ID2D1PathGeometry_Release(g);
    return NULL;
  }
  for (i = 0; i < 10; i++) {
    float a = (float)i * 3.14159265f / 5.0f - 3.14159265f / 2.0f;
    float r = (i & 1) ? 32.0f : 80.0f;
    D2D1_POINT_2F p = pt(r * cosf(a), r * sinf(a));
    if (i == 0)
      ID2D1GeometrySink_BeginFigure(s, p, D2D1_FIGURE_BEGIN_FILLED);
    else
      ID2D1GeometrySink_AddLine(s, p);
  }
  ID2D1GeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED);
  ID2D1GeometrySink_Close(s);
  ID2D1GeometrySink_Release(s);
  return g;
}

/* Makes a gradient stop collection with two colors. Gives NULL on failure. */
static ID2D1GradientStopCollection *stops(ID2D1RenderTarget *rt, D2D1_COLOR_F a, D2D1_COLOR_F b) {
  ID2D1GradientStopCollection *gs = NULL;
  D2D1_GRADIENT_STOP s[2];
  s[0].position = 0.0f;
  s[0].color = a;
  s[1].position = 1.0f;
  s[1].color = b;
  if (ID2D1RenderTarget_CreateGradientStopCollection(rt, s, 2, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &gs) !=
      S_OK)
    return NULL;
  return gs;
}

/* Runs the example. */
int main(int argc, char **argv) {
  HWND hwnd;
  ID2D1Factory *f = NULL;
  ID2D1HwndRenderTarget *ht = NULL;
  ID2D1RenderTarget *rt;
  ID2D1PathGeometry *star;
  ID2D1GradientStopCollection *bg_stops, *star_stops;
  ID2D1LinearGradientBrush *bg = NULL;
  ID2D1RadialGradientBrush *fill = NULL;
  ID2D1SolidColorBrush *ink = NULL;
  ID2D1StrokeStyle *dash = NULL;
  ID2D1Layer *layer = NULL;
  IDWriteFactory *dw = NULL;
  IDWriteTextFormat *title = NULL;
  static const WCHAR title_text[] = {'s', 'o', 'f', 't', 'g', 'f', 'x', ' ', 'D', 'i', 'r', 'e', 'c', 't',
                                     '2', 'D', ' ', '+', ' ', 'D', 'i', 'r', 'e', 'c', 't', 'W', 'r', 'i',
                                     't', 'e', 0};
  static const WCHAR arial[] = {'A', 'r', 'i', 'a', 'l', 0};
  static const WCHAR en_us[] = {'e', 'n', '-', 'u', 's', 0};
  D2D1_RECT_F title_box;
  D2D1_RENDER_TARGET_PROPERTIES p;
  D2D1_HWND_RENDER_TARGET_PROPERTIES hp;
  D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES lp;
  D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES rp;
  D2D1_STROKE_STYLE_PROPERTIES sp;
  D2D1_LAYER_PARAMETERS lay;
  D2D1_MATRIX_3X2_F m;
  D2D1_RECT_F all;
  D2D1_COLOR_F c;
  unsigned long last;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i;
  HRESULT hr;

  hwnd = SgfxCreateWindow("softgfx Direct2D demo", W, H);
  if (!hwnd) {
    printf("d2ddemo: no window\n");
    return 1;
  }
  if (SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &IID_ID2D1Factory, NULL, (void **)&f) != S_OK) {
    printf("d2ddemo: no factory\n");
    return 1;
  }
  memset(&p, 0, sizeof(p));
  memset(&hp, 0, sizeof(hp));
  hp.hwnd = hwnd;
  hp.pixelSize.width = W;
  hp.pixelSize.height = H;
  if (ID2D1Factory_CreateHwndRenderTarget(f, &p, &hp, &ht) != S_OK) {
    printf("d2ddemo: CreateHwndRenderTarget failed\n");
    return 1;
  }
  rt = (ID2D1RenderTarget *)ht;

  star = make_star(f);
  bg_stops = stops(rt, rgba(0.05f, 0.10f, 0.30f, 1), rgba(0.55f, 0.20f, 0.45f, 1));
  star_stops = stops(rt, rgba(1, 0.95f, 0.5f, 1), rgba(0.95f, 0.45f, 0.05f, 1));
  lp.startPoint = pt(0, 0);
  lp.endPoint = pt(0, H);
  rp.center = pt(0, 0);
  rp.gradientOriginOffset = pt(-10, -10);
  rp.radiusX = 80;
  rp.radiusY = 80;
  c = rgba(1, 1, 1, 1);
  memset(&sp, 0, sizeof(sp));
  sp.lineJoin = D2D1_LINE_JOIN_ROUND;
  sp.dashCap = D2D1_CAP_STYLE_ROUND;
  sp.dashStyle = D2D1_DASH_STYLE_DASH;
  sp.miterLimit = 10;
  if (!star || !bg_stops || !star_stops ||
      ID2D1RenderTarget_CreateLinearGradientBrush(rt, &lp, NULL, bg_stops, &bg) != S_OK ||
      ID2D1RenderTarget_CreateRadialGradientBrush(rt, &rp, NULL, star_stops, &fill) != S_OK ||
      ID2D1RenderTarget_CreateSolidColorBrush(rt, &c, NULL, &ink) != S_OK ||
      ID2D1Factory_CreateStrokeStyle(f, &sp, NULL, 0, &dash) != S_OK ||
      ID2D1RenderTarget_CreateLayer(rt, NULL, &layer) != S_OK) {
    printf("d2ddemo: resources failed\n");
    return 1;
  }
  if (SgfxDWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, &IID_IDWriteFactory, (IUnknown **)&dw) != S_OK ||
      IDWriteFactory_CreateTextFormat(dw, arial, NULL, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL,
                                      DWRITE_FONT_STRETCH_NORMAL, 20.0f, en_us, &title) != S_OK ||
      IDWriteTextFormat_SetTextAlignment(title, DWRITE_TEXT_ALIGNMENT_CENTER) != S_OK) {
    printf("d2ddemo: DirectWrite failed\n");
    return 1;
  }
  title_box.left = 0;
  title_box.top = 6;
  title_box.right = W;
  title_box.bottom = 40;
  all.left = 0;
  all.top = 0;
  all.right = W;
  all.bottom = H;
  memset(&lay, 0, sizeof(lay));
  lay.contentBounds = all;
  lay.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
  SgfxD2D1MakeRotateMatrix(0, pt(0, 0), &lay.maskTransform);
  lay.opacity = 0.5f;

  last = SgfxTicks();
  for (t = 0; !frames || t < frames; t++) {
    if (!SgfxPumpEvents(hwnd) || SgfxReadKey(hwnd) == SGFX_KEY_ESCAPE)
      break;
    /* At most about 60 frames for each second. */
    while (SgfxTicks() - last < 16)
      ;
    last = SgfxTicks();

    ID2D1RenderTarget_BeginDraw(rt);
    SgfxD2D1MakeRotateMatrix(0, pt(0, 0), &m);
    ID2D1RenderTarget_SetTransform(rt, &m);
    ID2D1RenderTarget_FillRectangle(rt, &all, (ID2D1Brush *)bg);
    ID2D1RenderTarget_DrawText(rt, title_text, (UINT32)(sizeof(title_text) / sizeof(WCHAR) - 1), title,
                               &title_box, (ID2D1Brush *)ink, D2D1_DRAW_TEXT_OPTIONS_NONE,
                               DWRITE_MEASURING_MODE_NATURAL);

    /* The circles go up and down in a layer with half opacity. */
    ID2D1RenderTarget_PushLayer(rt, &lay, layer);
    for (i = 0; i < 8; i++) {
      D2D1_ELLIPSE e;
      e.point = pt(20.0f + (float)i * 40.0f, 200.0f + 16.0f * sinf((float)(t + i * 8) * 0.1f));
      e.radiusX = 14;
      e.radiusY = 14;
      ID2D1RenderTarget_FillEllipse(rt, &e, (ID2D1Brush *)ink);
    }
    ID2D1RenderTarget_PopLayer(rt);

    /* The star turns at the center of the window. */
    SgfxD2D1MakeRotateMatrix((float)(t * 2 % 360), pt(0, 0), &m);
    m._31 += W / 2; /* then a move to the center */
    m._32 += H / 2 - 12;
    ID2D1RenderTarget_SetTransform(rt, &m);
    ID2D1RenderTarget_FillGeometry(rt, (ID2D1Geometry *)star, (ID2D1Brush *)fill, NULL);
    ID2D1RenderTarget_DrawGeometry(rt, (ID2D1Geometry *)star, (ID2D1Brush *)ink, 3.0f, dash);

    hr = ID2D1RenderTarget_EndDraw(rt, NULL, NULL);
    if (hr != S_OK) {
      printf("d2ddemo: EndDraw failed (%08lx)\n", (unsigned long)hr);
      return 1;
    }
  }

  IDWriteTextFormat_Release(title);
  IDWriteFactory_Release(dw);
  ID2D1Layer_Release(layer);
  ID2D1StrokeStyle_Release(dash);
  ID2D1SolidColorBrush_Release(ink);
  ID2D1RadialGradientBrush_Release(fill);
  ID2D1LinearGradientBrush_Release(bg);
  ID2D1GradientStopCollection_Release(star_stops);
  ID2D1GradientStopCollection_Release(bg_stops);
  ID2D1PathGeometry_Release(star);
  ID2D1HwndRenderTarget_Release(ht);
  ID2D1Factory_Release(f);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("d2ddemo: %d frames\n", t);
  return 0;
}
