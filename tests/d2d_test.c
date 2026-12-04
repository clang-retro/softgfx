/* d2d_test.c - tests of softgfx Direct2D with the memory back end.
 *
 * Most tests draw into a memory render target and read its pixels.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <string.h>

#define COBJMACROS
#include <sgfx_d2d.h>
#include <softgfx.h>

#include "harness.h"

#define W 64
#define H 64

static ID2D1Factory *factory;
static uint8_t mem[W * H * 4];

/* Gives a color. */
static D2D1_COLOR_F color(float r, float g, float b, float a) {
  D2D1_COLOR_F c;
  c.r = r;
  c.g = g;
  c.b = b;
  c.a = a;
  return c;
}

/* Gives a rectangle. */
static D2D1_RECT_F rect(float l, float t, float r, float b) {
  D2D1_RECT_F x;
  x.left = l;
  x.top = t;
  x.right = r;
  x.bottom = b;
  return x;
}

/* Gives a point. */
static D2D1_POINT_2F point(float x, float y) {
  D2D1_POINT_2F p;
  p.x = x;
  p.y = y;
  return p;
}

/* Gives the pixel (x, y) of the memory as 0xAARRGGBB. */
static uint32_t px(int x, int y) {
  const uint8_t *p = mem + ((size_t)y * W + (size_t)x) * 4;
  return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
}

/* Gives the properties of a target with an alpha mode. */
static D2D1_RENDER_TARGET_PROPERTIES props(D2D1_ALPHA_MODE alpha) {
  D2D1_RENDER_TARGET_PROPERTIES p;
  memset(&p, 0, sizeof(p));
  p.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
  p.pixelFormat.alphaMode = alpha;
  return p;
}

/* Makes a memory target of W x H pixels. */
static ID2D1RenderTarget *target(void) {
  D2D1_RENDER_TARGET_PROPERTIES p = props(D2D1_ALPHA_MODE_PREMULTIPLIED);
  ID2D1RenderTarget *rt = NULL;
  CHECK(SgfxD2D1CreateMemoryRenderTarget(factory, &p, W, H, mem, W * 4, &rt) == S_OK);
  return rt;
}

/* Makes a solid color brush. */
static ID2D1Brush *solid(ID2D1RenderTarget *rt, float r, float g, float b, float a) {
  ID2D1SolidColorBrush *br = NULL;
  D2D1_COLOR_F c = color(r, g, b, a);
  CHECK(ID2D1RenderTarget_CreateSolidColorBrush(rt, &c, NULL, &br) == S_OK);
  return (ID2D1Brush *)br;
}

/* Counts the pixels with alpha more than 127. */
static int count_covered(void) {
  int x, y, n = 0;
  for (y = 0; y < H; y++)
    for (x = 0; x < W; x++)
      if ((px(x, y) >> 24) > 127)
        n++;
  return n;
}

/* Starts a frame cleared to transparent black. */
static void begin(ID2D1RenderTarget *rt) {
  ID2D1RenderTarget_BeginDraw(rt);
  ID2D1RenderTarget_Clear(rt, NULL);
}

/* Tests the factory and QueryInterface. */
static void test_factory(void) {
  IUnknown *u = NULL;
  ID2D1Factory *f2 = NULL;
  FLOAT dx = 0, dy = 0;
  CHECK(SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &IID_ID2D1Factory, NULL, (void **)&factory) == S_OK);
  CHECK(factory != NULL);
  CHECK(ID2D1Factory_QueryInterface(factory, &IID_ID2D1Factory, (void **)&f2) == S_OK && f2 == factory);
  ID2D1Factory_Release(f2);
  CHECK(ID2D1Factory_QueryInterface(factory, &IID_ID2D1Bitmap, (void **)&u) == E_NOINTERFACE && !u);
  ID2D1Factory_GetDesktopDpi(factory, &dx, &dy);
  CHECK(dx == 96.0f && dy == 96.0f);
  /* The DirectWrite factory gives only IDWriteFactory. */
  u = (IUnknown *)factory;
  CHECK(SgfxDWriteCreateFactory(0, &IID_ID2D1Factory, &u) == E_NOINTERFACE && !u);
  CHECK(SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &IID_ID2D1Bitmap, NULL, (void **)&u) ==
        E_NOINTERFACE);
}

/* Tests aliased and anti-aliased fills of rectangles. */
static void test_fill(void) {
  ID2D1RenderTarget *rt = target();
  ID2D1Brush *red = solid(rt, 1, 0, 0, 1);
  D2D1_RECT_F r = rect(10, 10, 20, 20);
  D2D1_SIZE_F sz;
  begin(rt);
  ID2D1RenderTarget_SetAntialiasMode(rt, D2D1_ANTIALIAS_MODE_ALIASED);
  ID2D1RenderTarget_FillRectangle(rt, &r, red);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(10, 10) == 0xFFFF0000);
  CHECK(px(19, 19) == 0xFFFF0000);
  CHECK(px(9, 10) == 0 && px(20, 10) == 0 && px(10, 20) == 0);
  CHECK(count_covered() == 100);
  /* Half a pixel at each side: the edge pixels have half coverage. */
  begin(rt);
  ID2D1RenderTarget_SetAntialiasMode(rt, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
  r = rect(10.5f, 10, 20.5f, 20);
  ID2D1RenderTarget_FillRectangle(rt, &r, red);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(15, 15) == 0xFFFF0000);
  CHECK((px(10, 15) >> 24) >= 120 && (px(10, 15) >> 24) <= 136);
  CHECK((px(20, 15) >> 24) >= 120 && (px(20, 15) >> 24) <= 136);
  /* A transparent brush over red: premultiplied blend. */
  begin(rt);
  r = rect(0, 0, W, H);
  ID2D1RenderTarget_FillRectangle(rt, &r, red);
  ID2D1Brush_Release(red);
  red = solid(rt, 0, 0, 1, 0.5f);
  ID2D1RenderTarget_FillRectangle(rt, &r, red);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(5, 5) == 0xFF7F0080 || px(5, 5) == 0xFF800080 || px(5, 5) == 0xFF7F007F || px(5, 5) == 0xFF80007F);
  sz = ID2D1RenderTarget_GetSize(rt);
  CHECK(sz.width == W && sz.height == H);
  /* Drawing outside BeginDraw is an error at EndDraw. */
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == D2DERR_WRONG_STATE);
  ID2D1Brush_Release(red);
  ID2D1RenderTarget_Release(rt);
}

/* Tests ellipses, lines and dashes. */
static void test_shapes(void) {
  ID2D1RenderTarget *rt = target();
  ID2D1Brush *b = solid(rt, 0, 1, 0, 1);
  ID2D1StrokeStyle *dash = NULL;
  D2D1_STROKE_STYLE_PROPERTIES sp;
  D2D1_ELLIPSE e;
  int n;
  e.point = point(32, 32);
  e.radiusX = 20;
  e.radiusY = 20;
  begin(rt);
  ID2D1RenderTarget_FillEllipse(rt, &e, b);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  n = count_covered();
  CHECK(n > 1220 && n < 1290); /* pi * 400 = 1257 */
  CHECK(px(32, 32) == 0xFF00FF00);
  CHECK(px(2, 2) == 0);
  /* The outline of the ellipse: the center stays empty. */
  begin(rt);
  ID2D1RenderTarget_DrawEllipse(rt, &e, b, 2.0f, NULL);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(32, 32) == 0);
  CHECK(px(52, 32) >> 24 > 200);
  n = count_covered();
  CHECK(n > 220 && n < 280); /* 2 * pi * 20 * 2 = 251 */
  /* A horizontal line of width 2 on y = 10 covers the rows 9 and 10. */
  begin(rt);
  ID2D1RenderTarget_DrawLine(rt, point(4, 10), point(60, 10), b, 2.0f, NULL);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(30, 9) == 0xFF00FF00 && px(30, 10) == 0xFF00FF00);
  CHECK(px(30, 8) == 0 && px(30, 11) == 0);
  CHECK(px(3, 10) == 0 && px(60, 10) == 0);
  /* Square caps add half the width at each end. */
  memset(&sp, 0, sizeof(sp));
  sp.startCap = sp.endCap = D2D1_CAP_STYLE_SQUARE;
  sp.dashStyle = D2D1_DASH_STYLE_SOLID;
  sp.miterLimit = 10.0f;
  CHECK(ID2D1Factory_CreateStrokeStyle(factory, &sp, NULL, 0, &dash) == S_OK);
  begin(rt);
  ID2D1RenderTarget_DrawLine(rt, point(4, 10), point(60, 10), b, 2.0f, dash);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(3, 10) == 0xFF00FF00 && px(60, 10) == 0xFF00FF00 && px(61, 10) == 0);
  ID2D1StrokeStyle_Release(dash);
  /* A dashed line (dashes of 4, gaps of 4 for a width of 2). */
  sp.startCap = sp.endCap = sp.dashCap = D2D1_CAP_STYLE_FLAT;
  sp.dashStyle = D2D1_DASH_STYLE_DASH;
  CHECK(ID2D1Factory_CreateStrokeStyle(factory, &sp, NULL, 0, &dash) == S_OK);
  CHECK(ID2D1StrokeStyle_GetDashStyle(dash) == D2D1_DASH_STYLE_DASH);
  begin(rt);
  ID2D1RenderTarget_DrawLine(rt, point(0, 10), point(64, 10), b, 2.0f, dash);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(1, 10) == 0xFF00FF00 && px(5, 10) == 0 && px(9, 10) == 0xFF00FF00 && px(13, 10) == 0);
  ID2D1StrokeStyle_Release(dash);
  /* Custom dashes need the CUSTOM style. */
  {
    FLOAT d[2] = {1, 1};
    sp.dashStyle = D2D1_DASH_STYLE_SOLID;
    CHECK(ID2D1Factory_CreateStrokeStyle(factory, &sp, d, 2, &dash) == E_INVALIDARG);
    sp.dashStyle = D2D1_DASH_STYLE_CUSTOM;
    CHECK(ID2D1Factory_CreateStrokeStyle(factory, &sp, d, 2, &dash) == S_OK);
    CHECK(ID2D1StrokeStyle_GetDashesCount(dash) == 2);
    ID2D1StrokeStyle_Release(dash);
  }
  ID2D1Brush_Release(b);
  ID2D1RenderTarget_Release(rt);
}

/* Builds a path: a triangle and an arc. */
static ID2D1PathGeometry *make_path(void) {
  ID2D1PathGeometry *pg = NULL;
  ID2D1GeometrySink *s = NULL;
  D2D1_ARC_SEGMENT arc;
  UINT32 n = 0;
  CHECK(ID2D1Factory_CreatePathGeometry(factory, &pg) == S_OK);
  CHECK(ID2D1PathGeometry_Open(pg, &s) == S_OK);
  {
    ID2D1GeometrySink *s2 = NULL;
    CHECK(ID2D1PathGeometry_Open(pg, &s2) == D2DERR_WRONG_STATE && !s2);
  }
  ID2D1GeometrySink_SetFillMode(s, D2D1_FILL_MODE_WINDING);
  ID2D1GeometrySink_BeginFigure(s, point(10, 10), D2D1_FIGURE_BEGIN_FILLED);
  ID2D1GeometrySink_AddLine(s, point(30, 10));
  ID2D1GeometrySink_AddLine(s, point(10, 30));
  ID2D1GeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED);
  /* A half circle of radius 10 from (40, 40) to (60, 40), clockwise:
   * through (50, 30). */
  ID2D1GeometrySink_BeginFigure(s, point(40, 40), D2D1_FIGURE_BEGIN_FILLED);
  arc.point = point(60, 40);
  arc.size.width = 10;
  arc.size.height = 10;
  arc.rotationAngle = 0;
  arc.sweepDirection = D2D1_SWEEP_DIRECTION_CLOCKWISE;
  arc.arcSize = D2D1_ARC_SIZE_SMALL;
  ID2D1GeometrySink_AddArc(s, &arc);
  ID2D1GeometrySink_EndFigure(s, D2D1_FIGURE_END_CLOSED);
  CHECK(ID2D1GeometrySink_Close(s) == S_OK);
  ID2D1GeometrySink_Release(s);
  CHECK(ID2D1PathGeometry_GetFigureCount(pg, &n) == S_OK && n == 2);
  return pg;
}

/* Tests the operations of geometries. */
static void test_geometry(void) {
  ID2D1PathGeometry *pg = make_path();
  ID2D1Geometry *g = (ID2D1Geometry *)pg;
  ID2D1RectangleGeometry *r1 = NULL, *r2 = NULL;
  ID2D1EllipseGeometry *el = NULL;
  ID2D1TransformedGeometry *tg = NULL;
  ID2D1PathGeometry *out = NULL;
  ID2D1GeometrySink *s = NULL;
  D2D1_RECT_F b, ra = rect(0, 0, 10, 10), rb = rect(5, 5, 15, 15);
  D2D1_ELLIPSE e;
  D2D1_MATRIX_3X2_F m;
  D2D1_GEOMETRY_RELATION rel;
  BOOL in = FALSE;
  FLOAT area = 0, len = 0;
  D2D1_POINT_2F p, t;
  CHECK(ID2D1Geometry_GetBounds(g, NULL, &b) == S_OK);
  CHECK(fabsf(b.left - 10) < 0.01f && fabsf(b.top - 10) < 0.01f);
  CHECK(fabsf(b.right - 60) < 0.01f && fabsf(b.bottom - 40) < 0.01f);
  CHECK(fabsf(b.top - 10) < 0.01f);
  CHECK(ID2D1Geometry_FillContainsPoint(g, point(12, 12), NULL, 0, &in) == S_OK && in);
  CHECK(ID2D1Geometry_FillContainsPoint(g, point(28, 28), NULL, 0, &in) == S_OK && !in);
  CHECK(ID2D1Geometry_FillContainsPoint(g, point(50, 35), NULL, 0, &in) == S_OK && in);
  CHECK(ID2D1Geometry_FillContainsPoint(g, point(50, 45), NULL, 0, &in) == S_OK && !in);
  CHECK(ID2D1Geometry_StrokeContainsPoint(g, point(20, 10.5f), 2.0f, NULL, NULL, 0, &in) == S_OK && in);
  CHECK(ID2D1Geometry_StrokeContainsPoint(g, point(20, 13), 2.0f, NULL, NULL, 0, &in) == S_OK && !in);
  /* Area: 200 for the triangle, 157 for the half circle. */
  CHECK(ID2D1Geometry_ComputeArea(g, NULL, 0, &area) == S_OK);
  CHECK(fabsf(area - 357.1f) < 2.0f);
  /* Rectangles: area, length, point at a length, relations. */
  CHECK(ID2D1Factory_CreateRectangleGeometry(factory, &ra, &r1) == S_OK);
  CHECK(ID2D1Factory_CreateRectangleGeometry(factory, &rb, &r2) == S_OK);
  CHECK(ID2D1RectangleGeometry_ComputeArea(r1, NULL, 0, &area) == S_OK && fabsf(area - 100) < 0.01f);
  CHECK(ID2D1RectangleGeometry_ComputeLength(r1, NULL, 0, &len) == S_OK && fabsf(len - 40) < 0.01f);
  CHECK(ID2D1RectangleGeometry_ComputePointAtLength(r1, 15, NULL, 0, &p, &t) == S_OK);
  CHECK(fabsf(p.x - 10) < 0.01f && fabsf(p.y - 5) < 0.01f && fabsf(t.y - 1) < 0.01f);
  CHECK(ID2D1RectangleGeometry_CompareWithGeometry(r1, (ID2D1Geometry *)r2, NULL, 0, &rel) == S_OK);
  CHECK(rel == D2D1_GEOMETRY_RELATION_OVERLAP);
  memset(&m, 0, sizeof(m));
  m._11 = 0.1f;
  m._22 = 0.1f;
  m._31 = 2;
  m._32 = 2;
  CHECK(ID2D1RectangleGeometry_CompareWithGeometry(r1, (ID2D1Geometry *)r2, &m, 0, &rel) == S_OK);
  CHECK(rel == D2D1_GEOMETRY_RELATION_CONTAINS);
  m._31 = 50;
  CHECK(ID2D1RectangleGeometry_CompareWithGeometry(r1, (ID2D1Geometry *)r2, &m, 0, &rel) == S_OK);
  CHECK(rel == D2D1_GEOMETRY_RELATION_DISJOINT);
  /* Combine: the intersection has an area of 25, the union 175. */
  CHECK(ID2D1Factory_CreatePathGeometry(factory, &out) == S_OK);
  CHECK(ID2D1PathGeometry_Open(out, &s) == S_OK);
  CHECK(ID2D1RectangleGeometry_CombineWithGeometry(r1, (ID2D1Geometry *)r2, D2D1_COMBINE_MODE_INTERSECT, NULL, 0,
                                                   (ID2D1SimplifiedGeometrySink *)s) == S_OK);
  CHECK(ID2D1GeometrySink_Close(s) == S_OK);
  ID2D1GeometrySink_Release(s);
  CHECK(ID2D1PathGeometry_ComputeArea(out, NULL, 0, &area) == S_OK && fabsf(area - 25) < 0.01f);
  ID2D1PathGeometry_Release(out);
  CHECK(ID2D1Factory_CreatePathGeometry(factory, &out) == S_OK);
  CHECK(ID2D1PathGeometry_Open(out, &s) == S_OK);
  CHECK(ID2D1RectangleGeometry_CombineWithGeometry(r1, (ID2D1Geometry *)r2, D2D1_COMBINE_MODE_UNION, NULL, 0,
                                                   (ID2D1SimplifiedGeometrySink *)s) == S_OK);
  CHECK(ID2D1GeometrySink_Close(s) == S_OK);
  ID2D1GeometrySink_Release(s);
  CHECK(ID2D1PathGeometry_ComputeArea(out, NULL, 0, &area) == S_OK && fabsf(area - 175) < 0.01f);
  ID2D1PathGeometry_Release(out);
  /* Widen: the stroke of width 2 of the 10 x 10 square: 12^2 - 8^2. */
  CHECK(ID2D1Factory_CreatePathGeometry(factory, &out) == S_OK);
  CHECK(ID2D1PathGeometry_Open(out, &s) == S_OK);
  CHECK(ID2D1RectangleGeometry_Widen(r1, 2.0f, NULL, NULL, 0, (ID2D1SimplifiedGeometrySink *)s) == S_OK);
  CHECK(ID2D1GeometrySink_Close(s) == S_OK);
  ID2D1GeometrySink_Release(s);
  CHECK(ID2D1PathGeometry_ComputeArea(out, NULL, 0, &area) == S_OK && fabsf(area - 80) < 0.1f);
  ID2D1PathGeometry_Release(out);
  CHECK(ID2D1RectangleGeometry_GetWidenedBounds(r1, 2.0f, NULL, NULL, 0, &b) == S_OK);
  CHECK(fabsf(b.left + 1) < 0.01f && fabsf(b.right - 11) < 0.01f);
  /* Ellipse and transformed geometry. */
  e.point = point(0, 0);
  e.radiusX = 10;
  e.radiusY = 5;
  CHECK(ID2D1Factory_CreateEllipseGeometry(factory, &e, &el) == S_OK);
  CHECK(ID2D1EllipseGeometry_ComputeArea(el, NULL, 0, &area) == S_OK && fabsf(area - 157.08f) < 1.0f);
  SgfxD2D1MakeRotateMatrix(90.0f, point(0, 0), &m);
  CHECK(ID2D1Factory_CreateTransformedGeometry(factory, (ID2D1Geometry *)el, &m, &tg) == S_OK);
  CHECK(ID2D1TransformedGeometry_GetBounds(tg, NULL, &b) == S_OK);
  CHECK(fabsf(b.left + 5) < 0.05f && fabsf(b.right - 5) < 0.05f && fabsf(b.top + 10) < 0.05f);
  ID2D1TransformedGeometry_Release(tg);
  ID2D1EllipseGeometry_Release(el);
  ID2D1RectangleGeometry_Release(r1);
  ID2D1RectangleGeometry_Release(r2);
  ID2D1PathGeometry_Release(pg);
}

/* Tests gradients and bitmaps. */
static void test_brushes(void) {
  ID2D1RenderTarget *rt = target();
  D2D1_GRADIENT_STOP st[2];
  ID2D1GradientStopCollection *gs = NULL;
  ID2D1LinearGradientBrush *lb = NULL;
  ID2D1RadialGradientBrush *rb = NULL;
  D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES lp;
  D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES rp;
  D2D1_RECT_F all = rect(0, 0, W, H);
  ID2D1Bitmap *bmp = NULL;
  D2D1_BITMAP_PROPERTIES bp;
  uint32_t data[4] = {0xFFFF0000u, 0xFF00FF00u, 0xFF0000FFu, 0xFFFFFFFFu};
  D2D1_SIZE_U sz = {2, 2};
  D2D1_RECT_F dr = rect(0, 0, 32, 32);
  st[0].position = 0;
  st[0].color = color(0, 0, 0, 1);
  st[1].position = 1;
  st[1].color = color(1, 1, 1, 1);
  CHECK(ID2D1RenderTarget_CreateGradientStopCollection(rt, st, 2, D2D1_GAMMA_2_2, D2D1_EXTEND_MODE_CLAMP, &gs) ==
        S_OK);
  lp.startPoint = point(0, 0);
  lp.endPoint = point(W, 0);
  CHECK(ID2D1RenderTarget_CreateLinearGradientBrush(rt, &lp, NULL, gs, &lb) == S_OK);
  begin(rt);
  ID2D1RenderTarget_FillRectangle(rt, &all, (ID2D1Brush *)lb);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK((px(0, 5) & 0xFF) < 8 && (px(63, 5) & 0xFF) > 247);
  CHECK((px(32, 5) & 0xFF) > 120 && (px(32, 5) & 0xFF) < 136);
  CHECK(px(32, 5) >> 24 == 0xFF);
  rp.center = point(32, 32);
  rp.gradientOriginOffset = point(0, 0);
  rp.radiusX = 16;
  rp.radiusY = 16;
  CHECK(ID2D1RenderTarget_CreateRadialGradientBrush(rt, &rp, NULL, gs, &rb) == S_OK);
  begin(rt);
  ID2D1RenderTarget_FillRectangle(rt, &all, (ID2D1Brush *)rb);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK((px(32, 32) & 0xFF) < 16 && (px(32, 8) & 0xFF) == 0xFF && (px(40, 32) & 0xFF) > 112 &&
        (px(40, 32) & 0xFF) < 144);
  /* A 2 x 2 bitmap drawn 16 times larger without interpolation. */
  memset(&bp, 0, sizeof(bp));
  bp.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
  bp.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
  CHECK(ID2D1RenderTarget_CreateBitmap(rt, sz, data, 8, &bp, &bmp) == S_OK);
  begin(rt);
  ID2D1RenderTarget_DrawBitmap(rt, bmp, &dr, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, NULL);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(4, 4) == 0xFFFF0000 && px(20, 4) == 0xFF00FF00 && px(4, 20) == 0xFF0000FF && px(20, 20) == 0xFFFFFFFF);
  CHECK(px(40, 40) == 0);
  {
    D2D1_SIZE_F s = ID2D1Bitmap_GetSize(bmp);
    D2D1_PIXEL_FORMAT f = ID2D1Bitmap_GetPixelFormat(bmp);
    CHECK(s.width == 2 && s.height == 2 && f.format == DXGI_FORMAT_B8G8R8A8_UNORM);
  }
  /* A bitmap brush that wraps. */
  {
    ID2D1BitmapBrush *bb = NULL;
    D2D1_BITMAP_BRUSH_PROPERTIES bbp;
    bbp.extendModeX = bbp.extendModeY = D2D1_EXTEND_MODE_WRAP;
    bbp.interpolationMode = D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR;
    CHECK(ID2D1RenderTarget_CreateBitmapBrush(rt, bmp, &bbp, NULL, &bb) == S_OK);
    begin(rt);
    ID2D1RenderTarget_FillRectangle(rt, &all, (ID2D1Brush *)bb);
    CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
    CHECK(px(10, 10) == 0xFFFF0000 && px(11, 10) == 0xFF00FF00 && px(10, 11) == 0xFF0000FF);
    ID2D1BitmapBrush_Release(bb);
  }
  ID2D1Bitmap_Release(bmp);
  ID2D1RadialGradientBrush_Release(rb);
  ID2D1LinearGradientBrush_Release(lb);
  ID2D1GradientStopCollection_Release(gs);
  ID2D1RenderTarget_Release(rt);
}

/* Tests transforms, clips, layers, compatible targets and meshes. */
static void test_state(void) {
  ID2D1RenderTarget *rt = target();
  ID2D1Brush *b = solid(rt, 1, 1, 0, 1);
  D2D1_RECT_F all = rect(0, 0, W, H), r = rect(0, 0, 10, 20);
  D2D1_MATRIX_3X2_F m;
  D2D1_LAYER_PARAMETERS lp;
  ID2D1EllipseGeometry *el = NULL;
  ID2D1Layer *layer = NULL;
  D2D1_ELLIPSE e;
  ID2D1BitmapRenderTarget *crt = NULL;
  ID2D1Bitmap *cb = NULL;
  D2D1_SIZE_U csz = {8, 8};
  ID2D1Mesh *mesh = NULL;
  ID2D1TessellationSink *ts = NULL;
  ID2D1DrawingStateBlock *sb = NULL;
  D2D1_TAG t1 = 0, t2 = 0;
  int n;
  /* Rotate 90 degrees around (32, 32): the rectangle (32..42, 32..52)
   * goes to (12..32, 32..42). */
  SgfxD2D1MakeRotateMatrix(90.0f, point(32, 32), &m);
  begin(rt);
  ID2D1RenderTarget_SetAntialiasMode(rt, D2D1_ANTIALIAS_MODE_ALIASED);
  ID2D1RenderTarget_SetTransform(rt, &m);
  r = rect(32, 32, 42, 52);
  ID2D1RenderTarget_FillRectangle(rt, &r, b);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(13, 33) == 0xFFFFFF00 && px(31, 41) == 0xFFFFFF00 && px(33, 33) == 0 && px(20, 43) == 0);
  CHECK(count_covered() == 200);
  /* A state block keeps the transform. */
  CHECK(ID2D1Factory_CreateDrawingStateBlock(factory, NULL, NULL, &sb) == S_OK);
  ID2D1RenderTarget_SaveDrawingState(rt, sb);
  memset(&m, 0, sizeof(m));
  m._11 = m._22 = 1;
  ID2D1RenderTarget_SetTransform(rt, &m);
  ID2D1RenderTarget_RestoreDrawingState(rt, sb);
  ID2D1RenderTarget_GetTransform(rt, &m);
  CHECK(fabsf(m._12 - 1) < 0.001f);
  memset(&m, 0, sizeof(m));
  m._11 = m._22 = 1;
  ID2D1RenderTarget_SetTransform(rt, &m);
  ID2D1DrawingStateBlock_Release(sb);
  /* An axis-aligned clip. */
  begin(rt);
  r = rect(8, 8, 16, 16);
  ID2D1RenderTarget_PushAxisAlignedClip(rt, &r, D2D1_ANTIALIAS_MODE_ALIASED);
  ID2D1RenderTarget_FillRectangle(rt, &all, b);
  ID2D1RenderTarget_PopAxisAlignedClip(rt);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(count_covered() == 64 && px(8, 8) == 0xFFFFFF00 && px(16, 16) == 0);
  /* A layer with an ellipse mask and an opacity of one half. */
  e.point = point(32, 32);
  e.radiusX = 10;
  e.radiusY = 10;
  CHECK(ID2D1Factory_CreateEllipseGeometry(factory, &e, &el) == S_OK);
  CHECK(ID2D1RenderTarget_CreateLayer(rt, NULL, &layer) == S_OK);
  memset(&lp, 0, sizeof(lp));
  lp.contentBounds = rect(-1e30f, -1e30f, 1e30f, 1e30f);
  lp.geometricMask = (ID2D1Geometry *)el;
  lp.maskTransform._11 = lp.maskTransform._22 = 1;
  lp.opacity = 0.5f;
  begin(rt);
  ID2D1RenderTarget_PushLayer(rt, &lp, layer);
  ID2D1RenderTarget_FillRectangle(rt, &all, b);
  ID2D1RenderTarget_PopLayer(rt);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(0, 0) == 0 && (px(32, 32) >> 24) >= 126 && (px(32, 32) >> 24) <= 129);
  /* A pop with no push is an error. */
  begin(rt);
  ID2D1RenderTarget_SetTags(rt, 7, 8);
  ID2D1RenderTarget_PopLayer(rt);
  CHECK(ID2D1RenderTarget_EndDraw(rt, &t1, &t2) == D2DERR_POP_CALL_DID_NOT_MATCH_PUSH);
  CHECK(t1 == 7 && t2 == 8);
  ID2D1RenderTarget_SetTags(rt, 0, 0);
  ID2D1Layer_Release(layer);
  /* A compatible render target and its bitmap. */
  CHECK(ID2D1RenderTarget_CreateCompatibleRenderTarget(rt, NULL, &csz, NULL, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE,
                                                       &crt) == S_OK);
  ID2D1BitmapRenderTarget_BeginDraw(crt);
  {
    D2D1_COLOR_F c = color(0, 0, 1, 1);
    ID2D1BitmapRenderTarget_Clear(crt, &c);
  }
  CHECK(ID2D1BitmapRenderTarget_EndDraw(crt, NULL, NULL) == S_OK);
  CHECK(ID2D1BitmapRenderTarget_GetBitmap(crt, &cb) == S_OK);
  begin(rt);
  r = rect(0, 0, 8, 8);
  ID2D1RenderTarget_DrawBitmap(rt, cb, &r, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, NULL);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  CHECK(px(0, 0) == 0xFF0000FF && px(7, 7) == 0xFF0000FF && px(8, 8) == 0);
  ID2D1Bitmap_Release(cb);
  ID2D1BitmapRenderTarget_Release(crt);
  /* A mesh from the tessellation of the ellipse fills as the ellipse. */
  CHECK(ID2D1RenderTarget_CreateMesh(rt, &mesh) == S_OK);
  CHECK(ID2D1Mesh_Open(mesh, &ts) == S_OK);
  CHECK(ID2D1EllipseGeometry_Tessellate(el, NULL, 0, ts) == S_OK);
  CHECK(ID2D1TessellationSink_Close(ts) == S_OK);
  ID2D1TessellationSink_Release(ts);
  begin(rt);
  ID2D1RenderTarget_FillMesh(rt, mesh, b);
  CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
  n = count_covered();
  CHECK(n > 295 && n < 335); /* pi * 100 = 314 */
  ID2D1Mesh_Release(mesh);
  ID2D1EllipseGeometry_Release(el);
  ID2D1Brush_Release(b);
  ID2D1RenderTarget_Release(rt);
}

#ifndef SGFX_WINDOWS
/* Tests the window target and the DC target with the memory back end.
 * On Windows, these targets use GDI; the d2ddemo example tests them. */
static void test_window(void) {
  HWND hwnd = SgfxCreateWindow("d2d", 32, 32);
  D2D1_RENDER_TARGET_PROPERTIES p = props(D2D1_ALPHA_MODE_UNKNOWN);
  D2D1_HWND_RENDER_TARGET_PROPERTIES hp;
  ID2D1HwndRenderTarget *ht = NULL;
  ID2D1DCRenderTarget *dt = NULL;
  ID2D1SolidColorBrush *br = NULL;
  D2D1_COLOR_F c = color(0, 0, 1, 1);
  D2D1_RECT_F r = rect(4, 4, 8, 8);
  const uint32_t *frame = NULL;
  int fw = 0, fh = 0;
  HDC hdc;
  RECT rc;
  CHECK(hwnd != NULL);
  memset(&hp, 0, sizeof(hp));
  hp.hwnd = hwnd;
  CHECK(ID2D1Factory_CreateHwndRenderTarget(factory, &p, &hp, &ht) == S_OK);
  {
    D2D1_SIZE_U s = ID2D1HwndRenderTarget_GetPixelSize(ht);
    CHECK(s.width == 32 && s.height == 32);
  }
  CHECK(ID2D1HwndRenderTarget_GetHwnd(ht) == hwnd);
  CHECK(ID2D1HwndRenderTarget_CreateSolidColorBrush(ht, &c, NULL, &br) == S_OK);
  ID2D1HwndRenderTarget_BeginDraw(ht);
  c = color(1, 1, 1, 1);
  ID2D1HwndRenderTarget_Clear(ht, &c);
  ID2D1HwndRenderTarget_FillRectangle(ht, &r, (ID2D1Brush *)br);
  CHECK(ID2D1HwndRenderTarget_EndDraw(ht, NULL, NULL) == S_OK);
  CHECK(SgfxGetFrame(hwnd, &frame, &fw, &fh) && fw == 32);
  CHECK(frame && frame[5 * 32 + 5] == 0x0000FF && frame[0] == 0xFFFFFF);
  ID2D1SolidColorBrush_Release(br);
  ID2D1HwndRenderTarget_Release(ht);
  /* The DC target draws into the window DC at (16, 16). */
  p = props(D2D1_ALPHA_MODE_IGNORE);
  CHECK(ID2D1Factory_CreateDCRenderTarget(factory, &p, &dt) == S_OK);
  hdc = GetDC(hwnd);
  rc.left = 16;
  rc.top = 16;
  rc.right = 32;
  rc.bottom = 32;
  CHECK(ID2D1DCRenderTarget_BindDC(dt, hdc, &rc) == S_OK);
  c = color(1, 0, 0, 1);
  CHECK(ID2D1DCRenderTarget_CreateSolidColorBrush(dt, &c, NULL, &br) == S_OK);
  ID2D1DCRenderTarget_BeginDraw(dt);
  r = rect(0, 0, 4, 4);
  ID2D1DCRenderTarget_FillRectangle(dt, &r, (ID2D1Brush *)br);
  CHECK(ID2D1DCRenderTarget_EndDraw(dt, NULL, NULL) == S_OK);
  CHECK(SgfxGetFrame(hwnd, &frame, &fw, &fh));
  CHECK(frame && frame[17 * 32 + 17] == 0xFF0000 && frame[5 * 32 + 5] == 0x0000FF);
  ID2D1SolidColorBrush_Release(br);
  ID2D1DCRenderTarget_Release(dt);
  ReleaseDC(hwnd, hdc);
  SgfxDestroyWindow(hwnd);
}
#endif

/* Tests the matrix functions. */
static void test_matrix(void) {
  D2D1_MATRIX_3X2_F m;
  SgfxD2D1MakeRotateMatrix(90.0f, point(0, 0), &m);
  CHECK(fabsf(m._11) < 1e-6f && fabsf(m._12 - 1) < 1e-6f && fabsf(m._21 + 1) < 1e-6f);
  CHECK(SgfxD2D1IsMatrixInvertible(&m));
  CHECK(SgfxD2D1InvertMatrix(&m) && fabsf(m._12 + 1) < 1e-6f);
  memset(&m, 0, sizeof(m));
  CHECK(!SgfxD2D1IsMatrixInvertible(&m));
  SgfxD2D1MakeSkewMatrix(45.0f, 0.0f, point(0, 0), &m);
  CHECK(fabsf(m._21 - 1) < 1e-5f && m._12 == 0.0f);
}

/* Runs the tests. */
int main(void) {
  test_factory();
  test_matrix();
  test_fill();
  test_shapes();
  test_geometry();
  test_brushes();
  test_state();
#ifndef SGFX_WINDOWS
  test_window();
#endif
  ID2D1Factory_Release(factory);
  return DONE("d2d");
}
