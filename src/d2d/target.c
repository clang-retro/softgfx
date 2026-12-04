/* target.c - the render targets of softgfx Direct2D.
 *
 * All render targets draw into premultiplied 0xAARRGGBB pixels in
 * memory. The kinds differ only in where the pixels go at EndDraw: a
 * window (present.c), a GDI DC (present.c), a bitmap, memory of the
 * caller or a WIC bitmap.
 *
 * A layer has its own pixels: PushLayer gives the drawing a new
 * transparent buffer, and PopLayer blends it into the buffer below
 * through the mask of the layer.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

#define MAX_SIZE 16384u

static const ID2D1RenderTargetVtbl rtbase_vtbl;
static const ID2D1BitmapRenderTargetVtbl rtbitmap_vtbl;
static const ID2D1HwndRenderTargetVtbl rthwnd_vtbl;
static const ID2D1DCRenderTargetVtbl rtdc_vtbl;
static const ID2D1GdiInteropRenderTargetVtbl rtgdi_vtbl;

/* Gives the render target of softgfx of an interface, or NULL. */
d2d_rt *d2d_rt_impl(ID2D1RenderTarget *t) {
  const void *v = t ? *(const void *const *)t : NULL;
  if (v == &rtbase_vtbl || v == &rtbitmap_vtbl || v == &rthwnd_vtbl || v == &rtdc_vtbl)
    return (d2d_rt *)t;
  return NULL;
}

/* Gives the render target of an interface pointer of a method. */
static d2d_rt *RT(void *This) {
  return (d2d_rt *)This;
}

/* Gives the matrix from DIPs (after the world transform) to pixels. */
static void device_matrix(const d2d_rt *rt, const D2D1_MATRIX_3X2_F *world, D2D1_MATRIX_3X2_F *out) {
  D2D1_MATRIX_3X2_F sc;
  d2d_mat_identity(&sc);
  sc._11 = rt->dpi_x / 96.0f;
  sc._22 = rt->dpi_y / 96.0f;
  d2d_mat_mul(out, world, &sc);
}

/* Gives the matrix of the current world transform to pixels. */
static void world_device(const d2d_rt *rt, D2D1_MATRIX_3X2_F *out) {
  device_matrix(rt, &rt->state.transform, out);
}

/* Gives the matrix of the current world transform to pixels (for the
 * text functions). */
void d2d_rt_world_device(const d2d_rt *rt, D2D1_MATRIX_3X2_F *out) {
  world_device(rt, out);
}

/* Records the first error of a frame. */
static void set_error(d2d_rt *rt, HRESULT hr) {
  if (SUCCEEDED(rt->error))
    rt->error = hr;
}

/* Multiplies two values of 0 to 255 and divides by 255. */
static uint32_t mul255(uint32_t a, uint32_t b) {
  uint32_t t = a * b + 128u;
  return (t + (t >> 8)) >> 8;
}

/* Multiplies a premultiplied color by a coverage of 0 to 255. */
static uint32_t scale255(uint32_t c, uint32_t k) {
  if (k >= 255)
    return c;
  return (mul255(c >> 24, k) << 24) | (mul255((c >> 16) & 255u, k) << 16) | (mul255((c >> 8) & 255u, k) << 8) |
         mul255(c & 255u, k);
}

/* Blends the premultiplied color s over d. */
static uint32_t over(uint32_t s, uint32_t d) {
  uint32_t ia = 255u - (s >> 24);
  if (ia == 0)
    return s;
  if (ia == 255u)
    return d;
  return s + scale255(d, ia);
}

/* The context of a fill. */
typedef struct fill_ctx {
  d2d_rt *rt;
  const d2d_shader *sh;
  const d2d_shader *op; /* the opacity brush, or NULL */
  uint32_t *row, *row2;
} fill_ctx;

/* Blends the colors of the shader into a row, with the coverage. */
static void fill_span(void *ctx, int y, int x, int n, const uint8_t *cov) {
  fill_ctx *c = (fill_ctx *)ctx;
  uint32_t *dst = c->rt->px + (size_t)y * c->rt->width + (size_t)x;
  int i;
  d2d_shade(c->sh, x, y, n, c->row);
  if (c->op)
    d2d_shade(c->op, x, y, n, c->row2);
  for (i = 0; i < n; i++) {
    uint32_t k = cov[i], s;
    if (!k)
      continue;
    if (c->op)
      k = mul255(k, c->row2[i] >> 24);
    s = scale255(c->row[i], k);
    if (s)
      dst[i] = over(s, dst[i]);
  }
}

/* Fills the edges with a shader. */
static void fill_shader(d2d_rt *rt, const d2d_edges *E, int winding, const d2d_shader *sh, const d2d_shader *op) {
  fill_ctx c;
  if (E->error) {
    set_error(rt, E_OUTOFMEMORY);
    return;
  }
  c.rt = rt;
  c.sh = sh;
  c.op = op;
  c.row = (uint32_t *)malloc((size_t)rt->width * 4 + 4);
  c.row2 = (uint32_t *)malloc((size_t)rt->width * 4 + 4);
  if (!c.row || !c.row2 ||
      !d2d_raster(E, winding, rt->state.antialiasMode == D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, &rt->clip, fill_span, &c))
    set_error(rt, E_OUTOFMEMORY);
  free(c.row);
  free(c.row2);
}

/* Fills the edges with a brush (and an opacity brush, or NULL). */
void d2d_rt_fill_edges(d2d_rt *rt, const d2d_edges *E, int winding, ID2D1Brush *brush, ID2D1Brush *opacity) {
  d2d_shader sh, op;
  D2D1_MATRIX_3X2_F m;
  if (!rt->drawing) {
    set_error(rt, D2DERR_WRONG_STATE);
    return;
  }
  if (!brush || !d2d_is_brush(brush) || (opacity && !d2d_is_brush(opacity))) {
    set_error(rt, D2DERR_WRONG_FACTORY);
    return;
  }
  world_device(rt, &m);
  if (!d2d_shader_init(&sh, brush, &m))
    return;
  if (opacity && !d2d_shader_init(&op, opacity, &m))
    return;
  fill_shader(rt, E, winding, &sh, opacity ? &op : NULL);
}

/* Fills a path with a brush. */
static void fill_path(d2d_rt *rt, const d2d_path *p, ID2D1Brush *brush, ID2D1Brush *opacity) {
  d2d_edges E;
  D2D1_MATRIX_3X2_F m;
  world_device(rt, &m);
  d2d_edges_init(&E);
  d2d_edges_fill_path(&E, p, &m, D2D1_DEFAULT_FLATTENING_TOLERANCE);
  d2d_rt_fill_edges(rt, &E, p->fill_mode == D2D1_FILL_MODE_WINDING, brush, opacity);
  d2d_edges_free(&E);
}

/* Strokes a path with a brush. */
static void stroke_path(d2d_rt *rt, const d2d_path *p, ID2D1Brush *brush, float w, ID2D1StrokeStyle *style) {
  d2d_edges E;
  D2D1_MATRIX_3X2_F m;
  world_device(rt, &m);
  d2d_edges_init(&E);
  d2d_stroke_path(&E, p, w, d2d_stroke_style_props(style), &m, D2D1_DEFAULT_FLATTENING_TOLERANCE);
  d2d_rt_fill_edges(rt, &E, 1, brush, NULL);
  d2d_edges_free(&E);
}

/* IUnknown and ID2D1Resource. */

/* Gives an interface of a render target. */
static HRESULT rt_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  d2d_rt *rt = RT(This);
  const IID *ids[4];
  int n = 0;
  if (!ppv)
    return E_POINTER;
  ids[n++] = &IID_ID2D1RenderTarget;
  ids[n++] = &IID_ID2D1Resource;
  if (rt->kind == D2D_RT_BITMAP)
    ids[n++] = &IID_ID2D1BitmapRenderTarget;
  else if (rt->kind == D2D_RT_HWND)
    ids[n++] = &IID_ID2D1HwndRenderTarget;
  else if (rt->kind == D2D_RT_DC)
    ids[n++] = &IID_ID2D1DCRenderTarget;
  ids[n] = NULL;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    rt->ref++;
    return S_OK;
  }
  if (d2d_iid_eq(riid, &IID_ID2D1GdiInteropRenderTarget) &&
      (rt->props.usage & D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE)) {
    *ppv = &rt->gdi_vtbl;
    rt->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG rt_AddRef(IUnknown *This) {
  return (ULONG)++RT(This)->ref;
}

/* Removes a reference; frees the target at 0. */
static ULONG rt_Release(IUnknown *This) {
  d2d_rt *rt = RT(This);
  LONG r = --rt->ref;
  int i;
  if (r)
    return (ULONG)r;
  for (i = rt->depth - 1; i >= 0; i--) {
    if (rt->stack[i].is_layer) {
      if (rt->stack[i].px != rt->base)
        free(rt->stack[i].px);
      if (rt->stack[i].layer)
        ID2D1Layer_Release(rt->stack[i].layer);
      if (rt->stack[i].params.geometricMask)
        ID2D1Geometry_Release(rt->stack[i].params.geometricMask);
      if (rt->stack[i].params.opacityBrush)
        ID2D1Brush_Release(rt->stack[i].params.opacityBrush);
    }
  }
  if (rt->px != rt->base)
    free(rt->px);
  free(rt->stack);
  d2d_present_free(rt);
  if (rt->own_base)
    free(rt->base);
  if (rt->bitmap)
    ID2D1Bitmap_Release(rt->bitmap);
  if (rt->text_params)
    ((IUnknown *)rt->text_params)->lpVtbl->Release((IUnknown *)rt->text_params);
  if (rt->wic)
    ((IUnknown *)rt->wic)->lpVtbl->Release((IUnknown *)rt->wic);
  ID2D1Factory_Release(rt->factory);
  free(rt);
  return 0;
}

/* Gives the factory. */
static void rt_GetFactory(ID2D1Resource *This, ID2D1Factory **f) {
  *f = RT(This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Resource creation. */

/* Makes a bitmap. A format of UNKNOWN takes the format of the target. */
static HRESULT rt_CreateBitmap(ID2D1RenderTarget *This, D2D1_SIZE_U size, const void *data, UINT32 pitch,
                               const D2D1_BITMAP_PROPERTIES *props, ID2D1Bitmap **out) {
  d2d_rt *rt = RT(This);
  D2D1_PIXEL_FORMAT pf;
  if (!props)
    return E_INVALIDARG;
  pf = props->pixelFormat;
  if (pf.format == DXGI_FORMAT_UNKNOWN)
    pf.format = rt->props.pixelFormat.format;
  if (pf.alphaMode == D2D1_ALPHA_MODE_UNKNOWN)
    pf.alphaMode = rt->props.pixelFormat.alphaMode;
  return d2d_bitmap_create(rt->factory, size.width, size.height, data, pitch, &pf, props->dpiX, props->dpiY, out);
}

/* Makes a bitmap from a WIC bitmap. */
static HRESULT rt_CreateBitmapFromWicBitmap(ID2D1RenderTarget *This, IWICBitmapSource *src,
                                            const D2D1_BITMAP_PROPERTIES *props, ID2D1Bitmap **out) {
  return d2d_bitmap_from_wic(RT(This)->factory, src, props, out);
}

/* Gives a bitmap of softgfx again, with a new reference. */
static HRESULT rt_CreateSharedBitmap(ID2D1RenderTarget *This, REFIID riid, void *data,
                                     const D2D1_BITMAP_PROPERTIES *props, ID2D1Bitmap **out) {
  (void)This;
  (void)props;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (d2d_iid_eq(riid, &IID_ID2D1Bitmap) && d2d_bitmap_impl((ID2D1Bitmap *)data)) {
    *out = (ID2D1Bitmap *)data;
    ID2D1Bitmap_AddRef(*out);
    return S_OK;
  }
  return D2DERR_UNSUPPORTED_OPERATION;
}

/* Makes a bitmap brush. */
static HRESULT rt_CreateBitmapBrush(ID2D1RenderTarget *This, ID2D1Bitmap *bmp,
                                    const D2D1_BITMAP_BRUSH_PROPERTIES *bp, const D2D1_BRUSH_PROPERTIES *p,
                                    ID2D1BitmapBrush **out) {
  return d2d_create_bitmap_brush(RT(This)->factory, bmp, bp, p, out);
}

/* Makes a solid color brush. */
static HRESULT rt_CreateSolidColorBrush(ID2D1RenderTarget *This, const D2D1_COLOR_F *c,
                                        const D2D1_BRUSH_PROPERTIES *p, ID2D1SolidColorBrush **out) {
  return d2d_create_solid_brush(RT(This)->factory, c, p, out);
}

/* Makes a gradient stop collection. */
static HRESULT rt_CreateGradientStopCollection(ID2D1RenderTarget *This, const D2D1_GRADIENT_STOP *stops, UINT32 n,
                                               D2D1_GAMMA gamma, D2D1_EXTEND_MODE ext,
                                               ID2D1GradientStopCollection **out) {
  return d2d_create_stops(RT(This)->factory, stops, n, gamma, ext, out);
}

/* Makes a linear gradient brush. */
static HRESULT rt_CreateLinearGradientBrush(ID2D1RenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *lp,
                                            const D2D1_BRUSH_PROPERTIES *p, ID2D1GradientStopCollection *s,
                                            ID2D1LinearGradientBrush **out) {
  return d2d_create_linear_brush(RT(This)->factory, lp, p, s, out);
}

/* Makes a radial gradient brush. */
static HRESULT rt_CreateRadialGradientBrush(ID2D1RenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *rp,
                                            const D2D1_BRUSH_PROPERTIES *p, ID2D1GradientStopCollection *s,
                                            ID2D1RadialGradientBrush **out) {
  return d2d_create_radial_brush(RT(This)->factory, rp, p, s, out);
}

/* Makes a render target that draws into a new bitmap. */
static HRESULT rt_CreateCompatibleRenderTarget(ID2D1RenderTarget *This, const D2D1_SIZE_F *size,
                                               const D2D1_SIZE_U *psize, const D2D1_PIXEL_FORMAT *fmt,
                                               D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS opt,
                                               ID2D1BitmapRenderTarget **out) {
  d2d_rt *rt = RT(This), *n;
  D2D1_RENDER_TARGET_PROPERTIES p;
  UINT32 w, h;
  float dx = rt->dpi_x, dy = rt->dpi_y;
  ID2D1Bitmap *bmp;
  HRESULT hr;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (psize && size) {
    w = psize->width;
    h = psize->height;
    if (size->width > 0.0f && size->height > 0.0f) {
      dx = (float)w * 96.0f / size->width;
      dy = (float)h * 96.0f / size->height;
    }
  } else if (psize) {
    w = psize->width;
    h = psize->height;
  } else if (size) {
    w = (UINT32)ceilf(size->width * dx / 96.0f);
    h = (UINT32)ceilf(size->height * dy / 96.0f);
  } else {
    w = rt->width;
    h = rt->height;
  }
  memset(&p, 0, sizeof(p));
  p.pixelFormat.format = fmt && fmt->format != DXGI_FORMAT_UNKNOWN ? fmt->format : DXGI_FORMAT_B8G8R8A8_UNORM;
  p.pixelFormat.alphaMode =
      fmt && fmt->alphaMode != D2D1_ALPHA_MODE_UNKNOWN ? fmt->alphaMode : D2D1_ALPHA_MODE_PREMULTIPLIED;
  p.dpiX = dx;
  p.dpiY = dy;
  if (opt & D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_GDI_COMPATIBLE)
    p.usage = D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE;
  if (p.pixelFormat.format != DXGI_FORMAT_B8G8R8A8_UNORM)
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  hr = d2d_bitmap_create(rt->factory, w, h, NULL, 0, &p.pixelFormat, dx, dy, &bmp);
  if (FAILED(hr))
    return hr;
  hr = d2d_rt_create(rt->factory, D2D_RT_BITMAP, &p, 0, 0, &n);
  if (FAILED(hr)) {
    ID2D1Bitmap_Release(bmp);
    return hr;
  }
  n->bitmap = bmp;
  n->width = w;
  n->height = h;
  n->base = n->px = d2d_bitmap_impl(bmp)->px;
  n->own_base = 0;
  n->clip.w = (int)w;
  n->clip.h = (int)h;
  n->state.textAntialiasMode = rt->state.textAntialiasMode;
  *out = (ID2D1BitmapRenderTarget *)n;
  return S_OK;
}

/* A layer object: only its size. */
typedef struct d2d_layer {
  const ID2D1LayerVtbl *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  D2D1_SIZE_F size;
} d2d_layer;

/* Gives an interface of a layer. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ly_QueryInterface(ID2D1Layer *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1Layer, &IID_ID2D1Resource, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ((d2d_layer *)This)->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ly_AddRef(ID2D1Layer *This) {
  return (ULONG)++((d2d_layer *)This)->ref;
}

/* Removes a reference; frees the layer at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ly_Release(ID2D1Layer *This) {
  d2d_layer *l = (d2d_layer *)This;
  LONG r = --l->ref;
  if (!r) {
    ID2D1Factory_Release(l->factory);
    free(l);
  }
  return (ULONG)r;
}

/* Gives the factory. */
static D2D_METHOD void STDMETHODCALLTYPE ly_GetFactory(ID2D1Layer *This, ID2D1Factory **f) {
  *f = ((d2d_layer *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Gives the size. */
static D2D_METHOD D2D1_SIZE_F *STDMETHODCALLTYPE ly_GetSize(ID2D1Layer *This, D2D1_SIZE_F *ret) {
  *ret = ((d2d_layer *)This)->size;
  return ret;
}

static const ID2D1LayerVtbl layer_vtbl = {
    ly_QueryInterface, ly_AddRef, ly_Release, ly_GetFactory, ly_GetSize,
};

/* Makes a layer. */
static HRESULT rt_CreateLayer(ID2D1RenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **out) {
  d2d_layer *l;
  if (!out)
    return E_INVALIDARG;
  l = (d2d_layer *)calloc(1, sizeof(*l));
  if (!l)
    return E_OUTOFMEMORY;
  l->lpVtbl = &layer_vtbl;
  l->ref = 1;
  l->factory = RT(This)->factory;
  ID2D1Factory_AddRef(l->factory);
  if (size)
    l->size = *size;
  *out = (ID2D1Layer *)l;
  return S_OK;
}

/* Makes a mesh. */
static HRESULT rt_CreateMesh(ID2D1RenderTarget *This, ID2D1Mesh **out) {
  return d2d_mesh_create(RT(This)->factory, out);
}

/* Drawing. */

/* Draws a line. */
static void rt_DrawLine(ID2D1RenderTarget *This, D2D1_POINT_2F a, D2D1_POINT_2F b, ID2D1Brush *brush, FLOAT w,
                        ID2D1StrokeStyle *style) {
  d2d_path p;
  d2d_pt pa, pb;
  memset(&p, 0, sizeof(p));
  pa.x = a.x;
  pa.y = a.y;
  pb.x = b.x;
  pb.y = b.y;
  d2d_path_begin(&p, pa, 1);
  d2d_path_line(&p, pb, 0);
  d2d_path_end(&p, 0);
  stroke_path(RT(This), &p, brush, w, style);
  d2d_path_free(&p);
}

/* Draws the outline of a rectangle. */
static void rt_DrawRectangle(ID2D1RenderTarget *This, const D2D1_RECT_F *r, ID2D1Brush *brush, FLOAT w,
                             ID2D1StrokeStyle *style) {
  d2d_path p;
  if (!r)
    return;
  memset(&p, 0, sizeof(p));
  d2d_path_rect(&p, r);
  stroke_path(RT(This), &p, brush, w, style);
  d2d_path_free(&p);
}

/* Fills a rectangle. */
static void rt_FillRectangle(ID2D1RenderTarget *This, const D2D1_RECT_F *r, ID2D1Brush *brush) {
  d2d_path p;
  if (!r)
    return;
  memset(&p, 0, sizeof(p));
  d2d_path_rect(&p, r);
  fill_path(RT(This), &p, brush, NULL);
  d2d_path_free(&p);
}

/* Draws the outline of a rounded rectangle. */
static void rt_DrawRoundedRectangle(ID2D1RenderTarget *This, const D2D1_ROUNDED_RECT *r, ID2D1Brush *brush, FLOAT w,
                                    ID2D1StrokeStyle *style) {
  d2d_path p;
  if (!r)
    return;
  memset(&p, 0, sizeof(p));
  d2d_path_rounded_rect(&p, r);
  stroke_path(RT(This), &p, brush, w, style);
  d2d_path_free(&p);
}

/* Fills a rounded rectangle. */
static void rt_FillRoundedRectangle(ID2D1RenderTarget *This, const D2D1_ROUNDED_RECT *r, ID2D1Brush *brush) {
  d2d_path p;
  if (!r)
    return;
  memset(&p, 0, sizeof(p));
  d2d_path_rounded_rect(&p, r);
  fill_path(RT(This), &p, brush, NULL);
  d2d_path_free(&p);
}

/* Draws the outline of an ellipse. */
static void rt_DrawEllipse(ID2D1RenderTarget *This, const D2D1_ELLIPSE *e, ID2D1Brush *brush, FLOAT w,
                           ID2D1StrokeStyle *style) {
  d2d_path p;
  if (!e)
    return;
  memset(&p, 0, sizeof(p));
  d2d_path_ellipse(&p, e);
  stroke_path(RT(This), &p, brush, w, style);
  d2d_path_free(&p);
}

/* Fills an ellipse. */
static void rt_FillEllipse(ID2D1RenderTarget *This, const D2D1_ELLIPSE *e, ID2D1Brush *brush) {
  d2d_path p;
  if (!e)
    return;
  memset(&p, 0, sizeof(p));
  d2d_path_ellipse(&p, e);
  fill_path(RT(This), &p, brush, NULL);
  d2d_path_free(&p);
}

/* Draws the outline of a geometry. */
static void rt_DrawGeometry(ID2D1RenderTarget *This, ID2D1Geometry *g, ID2D1Brush *brush, FLOAT w,
                            ID2D1StrokeStyle *style) {
  d2d_path tmp;
  const d2d_path *p = d2d_geometry_any_path(g, &tmp);
  if (!p) {
    set_error(RT(This), E_INVALIDARG);
    return;
  }
  stroke_path(RT(This), p, brush, w, style);
  if (p == &tmp)
    d2d_path_free(&tmp);
}

/* Fills a geometry. */
static void rt_FillGeometry(ID2D1RenderTarget *This, ID2D1Geometry *g, ID2D1Brush *brush, ID2D1Brush *opacity) {
  d2d_path tmp;
  const d2d_path *p = d2d_geometry_any_path(g, &tmp);
  if (!p) {
    set_error(RT(This), E_INVALIDARG);
    return;
  }
  fill_path(RT(This), p, brush, opacity);
  if (p == &tmp)
    d2d_path_free(&tmp);
}

/* Fills the triangles of a mesh. */
static void rt_FillMesh(ID2D1RenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush) {
  d2d_rt *rt = RT(This);
  UINT32 n, i;
  const D2D1_TRIANGLE *t = d2d_mesh_triangles(mesh, &n);
  D2D1_MATRIX_3X2_F m;
  d2d_edges E;
  if (!t)
    return;
  world_device(rt, &m);
  d2d_edges_init(&E);
  for (i = 0; i < n; i++) {
    d2d_pt p[3];
    float area;
    p[0].x = t[i].point1.x;
    p[0].y = t[i].point1.y;
    p[1].x = t[i].point2.x;
    p[1].y = t[i].point2.y;
    p[2].x = t[i].point3.x;
    p[2].y = t[i].point3.y;
    p[0] = d2d_mat_apply(&m, p[0]);
    p[1] = d2d_mat_apply(&m, p[1]);
    p[2] = d2d_mat_apply(&m, p[2]);
    area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
    if (area < 0.0f) {
      d2d_pt x = p[1];
      p[1] = p[2];
      p[2] = x;
    }
    d2d_edges_polygon(&E, p, 3);
  }
  d2d_rt_fill_edges(rt, &E, 1, brush, NULL);
  d2d_edges_free(&E);
}

/* Gives the rectangle of a bitmap in its pixels for a source rectangle
 * in DIPs (or all the bitmap for NULL). */
static void source_pixels(const d2d_bitmap *b, const D2D1_RECT_F *src, D2D1_RECT_F *out) {
  if (src) {
    out->left = src->left * b->dpi_x / 96.0f;
    out->top = src->top * b->dpi_y / 96.0f;
    out->right = src->right * b->dpi_x / 96.0f;
    out->bottom = src->bottom * b->dpi_y / 96.0f;
  } else {
    out->left = 0.0f;
    out->top = 0.0f;
    out->right = (float)b->width;
    out->bottom = (float)b->height;
  }
}

/* Gives the edges of a rectangle changed by m. */
static void rect_edges(d2d_edges *E, const D2D1_RECT_F *r, const D2D1_MATRIX_3X2_F *m) {
  d2d_pt p[4];
  p[0].x = r->left;
  p[0].y = r->top;
  p[1].x = r->right;
  p[1].y = r->top;
  p[2].x = r->right;
  p[2].y = r->bottom;
  p[3].x = r->left;
  p[3].y = r->bottom;
  p[0] = d2d_mat_apply(m, p[0]);
  p[1] = d2d_mat_apply(m, p[1]);
  p[2] = d2d_mat_apply(m, p[2]);
  p[3] = d2d_mat_apply(m, p[3]);
  d2d_edges_polygon(E, p, 4);
}

/* Fills a rectangle with a brush through a mask bitmap. */
static void rt_FillOpacityMask(ID2D1RenderTarget *This, ID2D1Bitmap *mask, ID2D1Brush *brush,
                               D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *dst, const D2D1_RECT_F *src) {
  d2d_rt *rt = RT(This);
  d2d_bitmap *b = d2d_bitmap_impl(mask);
  D2D1_MATRIX_3X2_F m;
  D2D1_RECT_F sr, dr;
  d2d_shader sh, op;
  d2d_edges E;
  (void)content;
  if (!rt->drawing) {
    set_error(rt, D2DERR_WRONG_STATE);
    return;
  }
  if (!b || !d2d_is_brush(brush)) {
    set_error(rt, D2DERR_WRONG_FACTORY);
    return;
  }
  world_device(rt, &m);
  source_pixels(b, src, &sr);
  if (dst) {
    dr = *dst;
  } else {
    dr.left = 0.0f;
    dr.top = 0.0f;
    dr.right = (float)b->width * 96.0f / b->dpi_x;
    dr.bottom = (float)b->height * 96.0f / b->dpi_y;
  }
  if (!d2d_shader_init(&sh, brush, &m))
    return;
  d2d_shader_bitmap(&op, b, &sr, &dr, &m, 1.0f, 1);
  d2d_edges_init(&E);
  rect_edges(&E, &dr, &m);
  fill_shader(rt, &E, 1, &sh, &op);
  d2d_edges_free(&E);
}

/* Draws a bitmap. */
static void rt_DrawBitmap(ID2D1RenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *dst, FLOAT opacity,
                          D2D1_BITMAP_INTERPOLATION_MODE mode, const D2D1_RECT_F *src) {
  d2d_rt *rt = RT(This);
  d2d_bitmap *b = d2d_bitmap_impl(bitmap);
  D2D1_MATRIX_3X2_F m;
  D2D1_RECT_F sr, dr;
  d2d_shader sh;
  d2d_edges E;
  if (!rt->drawing) {
    set_error(rt, D2DERR_WRONG_STATE);
    return;
  }
  if (!b) {
    set_error(rt, D2DERR_WRONG_FACTORY);
    return;
  }
  world_device(rt, &m);
  source_pixels(b, src, &sr);
  if (dst) {
    dr = *dst;
  } else {
    dr.left = 0.0f;
    dr.top = 0.0f;
    dr.right = (sr.right - sr.left) * 96.0f / b->dpi_x;
    dr.bottom = (sr.bottom - sr.top) * 96.0f / b->dpi_y;
  }
  d2d_shader_bitmap(&sh, b, &sr, &dr, &m, opacity, mode == D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
  if (!sh.opacity)
    return;
  d2d_edges_init(&E);
  rect_edges(&E, &dr, &m);
  fill_shader(rt, &E, 1, &sh, NULL);
  d2d_edges_free(&E);
}

/* Draws text (text.c). */
static void rt_DrawText(ID2D1RenderTarget *This, const WCHAR *s, UINT32 len, IDWriteTextFormat *fmt,
                        const D2D1_RECT_F *r, ID2D1Brush *brush, D2D1_DRAW_TEXT_OPTIONS opt,
                        DWRITE_MEASURING_MODE mm) {
  d2d_draw_text(RT(This), s, len, fmt, r, brush, opt, mm);
}

/* Draws a text layout (text.c). */
static void rt_DrawTextLayout(ID2D1RenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *layout,
                              ID2D1Brush *brush, D2D1_DRAW_TEXT_OPTIONS opt) {
  d2d_draw_text_layout(RT(This), origin, layout, brush, opt);
}

/* Draws glyphs (text.c). */
static void rt_DrawGlyphRun(ID2D1RenderTarget *This, D2D1_POINT_2F origin, const DWRITE_GLYPH_RUN *run,
                            ID2D1Brush *brush, DWRITE_MEASURING_MODE mm) {
  d2d_draw_glyph_run(RT(This), origin, run, brush, mm);
}

/* State. */

/* Sets the world transform. */
static void rt_SetTransform(ID2D1RenderTarget *This, const D2D1_MATRIX_3X2_F *m) {
  if (m)
    RT(This)->state.transform = *m;
}

/* Gives the world transform. */
static void rt_GetTransform(ID2D1RenderTarget *This, D2D1_MATRIX_3X2_F *m) {
  *m = RT(This)->state.transform;
}

/* Sets the anti-alias mode. */
static void rt_SetAntialiasMode(ID2D1RenderTarget *This, D2D1_ANTIALIAS_MODE mode) {
  RT(This)->state.antialiasMode = mode;
}

/* Gives the anti-alias mode. */
static D2D1_ANTIALIAS_MODE rt_GetAntialiasMode(ID2D1RenderTarget *This) {
  return RT(This)->state.antialiasMode;
}

/* Sets the text anti-alias mode. */
static void rt_SetTextAntialiasMode(ID2D1RenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE mode) {
  RT(This)->state.textAntialiasMode = mode;
}

/* Gives the text anti-alias mode. */
static D2D1_TEXT_ANTIALIAS_MODE rt_GetTextAntialiasMode(ID2D1RenderTarget *This) {
  return RT(This)->state.textAntialiasMode;
}

/* Sets the text rendering parameters (NULL for the default). */
static void rt_SetTextRenderingParams(ID2D1RenderTarget *This, IDWriteRenderingParams *p) {
  d2d_rt *rt = RT(This);
  if (p)
    ((IUnknown *)p)->lpVtbl->AddRef((IUnknown *)p);
  if (rt->text_params)
    ((IUnknown *)rt->text_params)->lpVtbl->Release((IUnknown *)rt->text_params);
  rt->text_params = p;
}

/* Gives the text rendering parameters, with a reference. */
static void rt_GetTextRenderingParams(ID2D1RenderTarget *This, IDWriteRenderingParams **p) {
  d2d_rt *rt = RT(This);
  *p = rt->text_params;
  if (*p)
    ((IUnknown *)*p)->lpVtbl->AddRef((IUnknown *)*p);
}

/* Sets the tags. */
static void rt_SetTags(ID2D1RenderTarget *This, D2D1_TAG t1, D2D1_TAG t2) {
  RT(This)->state.tag1 = t1;
  RT(This)->state.tag2 = t2;
}

/* Gives the tags. */
static void rt_GetTags(ID2D1RenderTarget *This, D2D1_TAG *t1, D2D1_TAG *t2) {
  if (t1)
    *t1 = RT(This)->state.tag1;
  if (t2)
    *t2 = RT(This)->state.tag2;
}

/* Gives a stack entry. Gives NULL when no memory. */
static d2d_layer_state *push_entry(d2d_rt *rt) {
  d2d_layer_state *e;
  if (rt->depth == rt->cap) {
    int cap = rt->cap ? rt->cap * 2 : 8;
    d2d_layer_state *n = (d2d_layer_state *)realloc(rt->stack, (size_t)cap * sizeof(*n));
    if (!n)
      return NULL;
    rt->stack = n;
    rt->cap = cap;
  }
  e = &rt->stack[rt->depth++];
  memset(e, 0, sizeof(*e));
  e->clip = rt->clip;
  return e;
}

/* Gives the pixel rectangle of the bounds of r changed by m. */
static sgfx_irect device_rect(const D2D1_RECT_F *r, const D2D1_MATRIX_3X2_F *m) {
  float x0 = INFINITY, y0 = INFINITY, x1 = -INFINITY, y1 = -INFINITY;
  sgfx_irect o;
  int i;
  for (i = 0; i < 4; i++) {
    d2d_pt p;
    p.x = (i & 1) ? r->right : r->left;
    p.y = (i & 2) ? r->bottom : r->top;
    p = d2d_mat_apply(m, p);
    if (p.x < x0)
      x0 = p.x;
    if (p.y < y0)
      y0 = p.y;
    if (p.x > x1)
      x1 = p.x;
    if (p.y > y1)
      y1 = p.y;
  }
  if (x0 < -1e9f)
    x0 = -1e9f;
  if (y0 < -1e9f)
    y0 = -1e9f;
  if (x1 > 1e9f)
    x1 = 1e9f;
  if (y1 > 1e9f)
    y1 = 1e9f;
  o.x = (int)floorf(x0 + 0.5f);
  o.y = (int)floorf(y0 + 0.5f);
  o.w = (int)floorf(x1 + 0.5f) - o.x;
  o.h = (int)floorf(y1 + 0.5f) - o.y;
  return o;
}

/* Sets a to the part of a in b. */
static void intersect(sgfx_irect *a, const sgfx_irect *b) {
  int x0 = a->x > b->x ? a->x : b->x, y0 = a->y > b->y ? a->y : b->y;
  int x1 = a->x + a->w < b->x + b->w ? a->x + a->w : b->x + b->w;
  int y1 = a->y + a->h < b->y + b->h ? a->y + a->h : b->y + b->h;
  a->x = x0;
  a->y = y0;
  a->w = x1 > x0 ? x1 - x0 : 0;
  a->h = y1 > y0 ? y1 - y0 : 0;
}

/* Starts a layer. */
static void rt_PushLayer(ID2D1RenderTarget *This, const D2D1_LAYER_PARAMETERS *lp, ID2D1Layer *layer) {
  d2d_rt *rt = RT(This);
  d2d_layer_state *e;
  D2D1_MATRIX_3X2_F m;
  sgfx_irect cb;
  uint32_t *px;
  if (!lp) {
    set_error(rt, E_INVALIDARG);
    return;
  }
  px = (uint32_t *)calloc((size_t)rt->width * rt->height + 1, 4);
  e = px ? push_entry(rt) : NULL;
  if (!e) {
    free(px);
    set_error(rt, E_OUTOFMEMORY);
    return;
  }
  e->is_layer = 1;
  e->px = rt->px;
  e->params = *lp;
  e->world = rt->state.transform;
  e->layer = layer;
  if (layer)
    ID2D1Layer_AddRef(layer);
  if (lp->geometricMask)
    ID2D1Geometry_AddRef(lp->geometricMask);
  if (lp->opacityBrush)
    ID2D1Brush_AddRef(lp->opacityBrush);
  world_device(rt, &m);
  cb = device_rect(&lp->contentBounds, &m);
  intersect(&rt->clip, &cb);
  rt->px = px;
}

/* The context of the blend of a layer. */
typedef struct pop_ctx {
  d2d_rt *rt;
  const uint32_t *layer;
  uint32_t *dst;
  int opacity; /* 0 to 255 */
  const d2d_shader *op;
  uint32_t *row;
} pop_ctx;

/* Blends a span of a layer into the buffer below. */
static void pop_span(void *ctx, int y, int x, int n, const uint8_t *cov) {
  pop_ctx *c = (pop_ctx *)ctx;
  size_t o = (size_t)y * c->rt->width + (size_t)x;
  int i;
  if (c->op)
    d2d_shade(c->op, x, y, n, c->row);
  for (i = 0; i < n; i++) {
    uint32_t k = mul255(cov[i], (uint32_t)c->opacity), s;
    if (c->op)
      k = mul255(k, c->row[i] >> 24);
    if (!k)
      continue;
    s = scale255(c->layer[o + (size_t)i], k);
    if (s)
      c->dst[o + (size_t)i] = over(s, c->dst[o + (size_t)i]);
  }
}

/* Ends the top layer: blends it into the buffer below. */
static void pop_layer(d2d_rt *rt, d2d_layer_state *e) {
  pop_ctx c;
  d2d_edges E;
  D2D1_MATRIX_3X2_F m, mm;
  d2d_shader op;
  d2d_path tmp;
  int aa = 1, winding = 1;
  device_matrix(rt, &e->world, &m);
  memset(&c, 0, sizeof(c));
  c.rt = rt;
  c.layer = rt->px;
  c.dst = e->px;
  c.opacity = (int)((e->params.opacity < 0.0f ? 0.0f : e->params.opacity > 1.0f ? 1.0f : e->params.opacity) * 255.0f +
                    0.5f);
  c.row = (uint32_t *)malloc((size_t)rt->width * 4 + 4);
  if (e->params.opacityBrush && d2d_shader_init(&op, e->params.opacityBrush, &m))
    c.op = &op;
  else if (e->params.opacityBrush)
    c.opacity = 0;
  d2d_edges_init(&E);
  if (e->params.geometricMask) {
    const d2d_path *p = d2d_geometry_any_path(e->params.geometricMask, &tmp);
    d2d_mat_mul(&mm, &e->params.maskTransform, &m);
    if (p) {
      d2d_edges_fill_path(&E, p, &mm, D2D1_DEFAULT_FLATTENING_TOLERANCE);
      winding = p->fill_mode == D2D1_FILL_MODE_WINDING;
      if (p == &tmp)
        d2d_path_free(&tmp);
    }
    aa = e->params.maskAntialiasMode == D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
  } else {
    d2d_pt q[4];
    q[0].x = (float)rt->clip.x;
    q[0].y = (float)rt->clip.y;
    q[1].x = (float)(rt->clip.x + rt->clip.w);
    q[1].y = q[0].y;
    q[2].x = q[1].x;
    q[2].y = (float)(rt->clip.y + rt->clip.h);
    q[3].x = q[0].x;
    q[3].y = q[2].y;
    d2d_edges_polygon(&E, q, 4);
  }
  if (c.row && c.opacity)
    d2d_raster(&E, winding, aa, &rt->clip, pop_span, &c);
  d2d_edges_free(&E);
  free(c.row);
  free(rt->px);
  rt->px = e->px;
  rt->clip = e->clip;
  if (e->layer)
    ID2D1Layer_Release(e->layer);
  if (e->params.geometricMask)
    ID2D1Geometry_Release(e->params.geometricMask);
  if (e->params.opacityBrush)
    ID2D1Brush_Release(e->params.opacityBrush);
}

/* Ends a layer. */
static void rt_PopLayer(ID2D1RenderTarget *This) {
  d2d_rt *rt = RT(This);
  if (!rt->depth || !rt->stack[rt->depth - 1].is_layer) {
    set_error(rt, D2DERR_POP_CALL_DID_NOT_MATCH_PUSH);
    return;
  }
  rt->depth--;
  pop_layer(rt, &rt->stack[rt->depth]);
}

/* Gives the error of the frame so far. */
static HRESULT rt_Flush(ID2D1RenderTarget *This, D2D1_TAG *t1, D2D1_TAG *t2) {
  d2d_rt *rt = RT(This);
  HRESULT hr = rt->error;
  if (FAILED(hr)) {
    rt_GetTags(This, t1, t2);
  } else {
    if (t1)
      *t1 = 0;
    if (t2)
      *t2 = 0;
  }
  rt->error = S_OK;
  return hr;
}

/* Saves the drawing state to a state block. */
static void rt_SaveDrawingState(ID2D1RenderTarget *This, ID2D1DrawingStateBlock *b) {
  d2d_rt *rt = RT(This);
  if (!b)
    return;
  ID2D1DrawingStateBlock_SetDescription(b, &rt->state);
  ID2D1DrawingStateBlock_SetTextRenderingParams(b, rt->text_params);
}

/* Restores the drawing state from a state block. */
static void rt_RestoreDrawingState(ID2D1RenderTarget *This, ID2D1DrawingStateBlock *b) {
  d2d_rt *rt = RT(This);
  IDWriteRenderingParams *p = NULL;
  if (!b)
    return;
  ID2D1DrawingStateBlock_GetDescription(b, &rt->state);
  ID2D1DrawingStateBlock_GetTextRenderingParams(b, &p);
  rt_SetTextRenderingParams(This, p);
  if (p)
    ((IUnknown *)p)->lpVtbl->Release((IUnknown *)p);
}

/* Starts an axis-aligned clip. With a rotation, the clip is the bounds
 * of the rectangle after the transform. */
static void rt_PushAxisAlignedClip(ID2D1RenderTarget *This, const D2D1_RECT_F *r, D2D1_ANTIALIAS_MODE mode) {
  d2d_rt *rt = RT(This);
  d2d_layer_state *e;
  D2D1_MATRIX_3X2_F m;
  sgfx_irect c;
  (void)mode;
  if (!r)
    return;
  e = push_entry(rt);
  if (!e) {
    set_error(rt, E_OUTOFMEMORY);
    return;
  }
  world_device(rt, &m);
  c = device_rect(r, &m);
  intersect(&rt->clip, &c);
}

/* Ends an axis-aligned clip. */
static void rt_PopAxisAlignedClip(ID2D1RenderTarget *This) {
  d2d_rt *rt = RT(This);
  if (!rt->depth || rt->stack[rt->depth - 1].is_layer) {
    set_error(rt, D2DERR_POP_CALL_DID_NOT_MATCH_PUSH);
    return;
  }
  rt->depth--;
  rt->clip = rt->stack[rt->depth].clip;
}

/* Sets the pixels in the clip to a color (transparent black for
 * NULL). */
static void rt_Clear(ID2D1RenderTarget *This, const D2D1_COLOR_F *c) {
  d2d_rt *rt = RT(This);
  uint32_t v = 0;
  int x, y;
  if (!rt->drawing) {
    set_error(rt, D2DERR_WRONG_STATE);
    return;
  }
  if (c) {
    float a = c->a < 0.0f ? 0.0f : c->a > 1.0f ? 1.0f : c->a;
    float r = c->r < 0.0f ? 0.0f : c->r > 1.0f ? 1.0f : c->r;
    float g = c->g < 0.0f ? 0.0f : c->g > 1.0f ? 1.0f : c->g;
    float b = c->b < 0.0f ? 0.0f : c->b > 1.0f ? 1.0f : c->b;
    if (rt->props.pixelFormat.alphaMode == D2D1_ALPHA_MODE_IGNORE)
      a = 1.0f;
    v = ((uint32_t)(a * 255.0f + 0.5f) << 24) | ((uint32_t)(r * a * 255.0f + 0.5f) << 16) |
        ((uint32_t)(g * a * 255.0f + 0.5f) << 8) | (uint32_t)(b * a * 255.0f + 0.5f);
  }
  for (y = rt->clip.y; y < rt->clip.y + rt->clip.h; y++) {
    uint32_t *row = rt->px + (size_t)y * rt->width + (size_t)rt->clip.x;
    for (x = 0; x < rt->clip.w; x++)
      row[x] = v;
  }
}

/* Starts a frame. */
static void rt_BeginDraw(ID2D1RenderTarget *This) {
  d2d_rt *rt = RT(This);
  rt->drawing = 1;
  rt->error = S_OK;
  if (rt->kind == D2D_RT_MEMORY && rt->mem) {
    UINT32 x, y;
    for (y = 0; y < rt->height; y++) {
      const uint8_t *s = (const uint8_t *)rt->mem + (size_t)y * (size_t)rt->mem_pitch;
      for (x = 0; x < rt->width; x++, s += 4)
        rt->base[(size_t)y * rt->width + x] =
            ((uint32_t)s[3] << 24) | ((uint32_t)s[2] << 16) | ((uint32_t)s[1] << 8) | s[0];
    }
  }
}

/* Ends a frame: ends the open clips and layers, and shows the pixels. */
static HRESULT rt_EndDraw(ID2D1RenderTarget *This, D2D1_TAG *t1, D2D1_TAG *t2) {
  d2d_rt *rt = RT(This);
  HRESULT hr;
  if (!rt->drawing) {
    rt_GetTags(This, t1, t2);
    return D2DERR_WRONG_STATE;
  }
  if (rt->depth) {
    set_error(rt, D2DERR_PUSH_POP_UNBALANCED);
    while (rt->depth) {
      d2d_layer_state *e = &rt->stack[--rt->depth];
      if (e->is_layer)
        pop_layer(rt, e);
      else
        rt->clip = e->clip;
    }
  }
  rt->drawing = 0;
  if (rt->props.pixelFormat.alphaMode == D2D1_ALPHA_MODE_IGNORE) {
    size_t i, n = (size_t)rt->width * rt->height;
    for (i = 0; i < n; i++)
      rt->base[i] |= 0xFF000000u;
  }
  if (rt->flush) {
    hr = rt->flush(rt);
    if (FAILED(hr))
      set_error(rt, hr);
  }
  return rt_Flush(This, t1, t2);
}

/* Gives the pixel format. */
static D2D1_PIXEL_FORMAT *rt_GetPixelFormat(ID2D1RenderTarget *This, D2D1_PIXEL_FORMAT *ret) {
  *ret = RT(This)->props.pixelFormat;
  return ret;
}

/* Sets the DPI (0 and 0: the DPI of the factory). */
static void rt_SetDpi(ID2D1RenderTarget *This, FLOAT x, FLOAT y) {
  d2d_rt *rt = RT(This);
  if (x == 0.0f && y == 0.0f) {
    d2d_factory_dpi(rt->factory, &x, &y);
  } else if (!(x > 0.0f) || !(y > 0.0f)) {
    return;
  }
  rt->dpi_x = x;
  rt->dpi_y = y;
}

/* Gives the DPI. */
static void rt_GetDpi(ID2D1RenderTarget *This, FLOAT *x, FLOAT *y) {
  if (x)
    *x = RT(This)->dpi_x;
  if (y)
    *y = RT(This)->dpi_y;
}

/* Gives the size in DIPs. */
static D2D1_SIZE_F *rt_GetSize(ID2D1RenderTarget *This, D2D1_SIZE_F *ret) {
  d2d_rt *rt = RT(This);
  ret->width = (float)rt->width * 96.0f / rt->dpi_x;
  ret->height = (float)rt->height * 96.0f / rt->dpi_y;
  return ret;
}

/* Gives the size in pixels. */
static D2D1_SIZE_U *rt_GetPixelSize(ID2D1RenderTarget *This, D2D1_SIZE_U *ret) {
  ret->width = RT(This)->width;
  ret->height = RT(This)->height;
  return ret;
}

/* Gives the largest size of a bitmap. */
static UINT32 rt_GetMaximumBitmapSize(ID2D1RenderTarget *This) {
  (void)This;
  return MAX_SIZE;
}

/* Gives 1 when the properties are possible for this target. */
static BOOL rt_IsSupported(ID2D1RenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *p) {
  (void)This;
  if (!p)
    return FALSE;
  if (p->type == D2D1_RENDER_TARGET_TYPE_HARDWARE || p->minLevel == D2D1_FEATURE_LEVEL_10)
    return FALSE;
  if (p->pixelFormat.format != DXGI_FORMAT_UNKNOWN && p->pixelFormat.format != DXGI_FORMAT_B8G8R8A8_UNORM)
    return FALSE;
  return p->pixelFormat.alphaMode != D2D1_ALPHA_MODE_STRAIGHT;
}

/* ID2D1BitmapRenderTarget. */

/* Gives the bitmap of a compatible render target, with a reference. */
static HRESULT brt_GetBitmap(ID2D1BitmapRenderTarget *This, ID2D1Bitmap **out) {
  if (!out)
    return E_INVALIDARG;
  *out = RT(This)->bitmap;
  ID2D1Bitmap_AddRef(*out);
  return S_OK;
}

/* ID2D1HwndRenderTarget. */

/* Gives the state of the window. */
static D2D1_WINDOW_STATE hrt_CheckWindowState(ID2D1HwndRenderTarget *This) {
  (void)This;
  return D2D1_WINDOW_STATE_NONE;
}

/* Changes the size in pixels. */
static HRESULT hrt_Resize(ID2D1HwndRenderTarget *This, const D2D1_SIZE_U *size) {
  if (!size)
    return E_INVALIDARG;
  return d2d_rt_resize(RT(This), size->width, size->height);
}

/* Gives the window. */
static HWND hrt_GetHwnd(ID2D1HwndRenderTarget *This) {
  return RT(This)->hwnd;
}

/* ID2D1DCRenderTarget. */

/* Binds the target to a rectangle of a DC. */
static HRESULT dcrt_BindDC(ID2D1DCRenderTarget *This, const HDC hdc, const RECT *r) {
  d2d_rt *rt = RT(This);
  HRESULT hr;
  if (!hdc || !r || r->right < r->left || r->bottom < r->top)
    return E_INVALIDARG;
  hr = d2d_rt_resize(rt, (UINT32)(r->right - r->left), (UINT32)(r->bottom - r->top));
  if (FAILED(hr))
    return hr;
  return d2d_dc_bind(rt, hdc, r);
}

/* ID2D1GdiInteropRenderTarget (present.c has the system part). */

HRESULT d2d_gdi_get_dc(d2d_rt *rt, D2D1_DC_INITIALIZE_MODE mode, HDC *hdc);
HRESULT d2d_gdi_release_dc(d2d_rt *rt, const RECT *update);

/* Gives the target of the GDI interface pointer. */
static d2d_rt *GDI(void *This) {
  return (d2d_rt *)((char *)This - offsetof(d2d_rt, gdi_vtbl));
}

/* Gives an interface of the target. */
static HRESULT gdi_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  return rt_QueryInterface((IUnknown *)GDI(This), riid, ppv);
}

/* Adds a reference. */
static ULONG gdi_AddRef(IUnknown *This) {
  return rt_AddRef((IUnknown *)GDI(This));
}

/* Removes a reference. */
static ULONG gdi_Release(IUnknown *This) {
  return rt_Release((IUnknown *)GDI(This));
}

/* Gives a GDI DC with the pixels of the target. */
static HRESULT gdi_GetDC(ID2D1GdiInteropRenderTarget *This, D2D1_DC_INITIALIZE_MODE mode, HDC *hdc) {
  return d2d_gdi_get_dc(GDI(This), mode, hdc);
}

/* Takes the pixels back from the DC of GetDC. */
static HRESULT gdi_ReleaseDC(ID2D1GdiInteropRenderTarget *This, const RECT *update) {
  return d2d_gdi_release_dc(GDI(This), update);
}

#include "target_thunks.h"

/* Changes the size of a render target. */
HRESULT d2d_rt_resize(d2d_rt *rt, UINT32 w, UINT32 h) {
  uint32_t *px;
  if (rt->drawing || rt->depth)
    return D2DERR_WRONG_STATE;
  if (w > MAX_SIZE || h > MAX_SIZE)
    return D2DERR_MAX_TEXTURE_SIZE_EXCEEDED;
  if (w == rt->width && h == rt->height && rt->base)
    return S_OK;
  if (!rt->own_base)
    return D2DERR_UNSUPPORTED_OPERATION;
  px = (uint32_t *)calloc((size_t)w * h + 1, 4);
  if (!px)
    return E_OUTOFMEMORY;
  free(rt->base);
  rt->base = rt->px = px;
  rt->width = w;
  rt->height = h;
  rt->clip.x = 0;
  rt->clip.y = 0;
  rt->clip.w = (int)w;
  rt->clip.h = (int)h;
  return S_OK;
}

/* Makes a render target. */
HRESULT d2d_rt_create(ID2D1Factory *f, int kind, const D2D1_RENDER_TARGET_PROPERTIES *props, UINT32 w, UINT32 h,
                      d2d_rt **out) {
  d2d_rt *rt;
  D2D1_RENDER_TARGET_PROPERTIES p;
  HRESULT hr;
  *out = NULL;
  if (!props)
    return E_INVALIDARG;
  p = *props;
  if (p.type == D2D1_RENDER_TARGET_TYPE_HARDWARE)
    return D2DERR_NO_HARDWARE_DEVICE;
  if (p.pixelFormat.format == DXGI_FORMAT_UNKNOWN)
    p.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
  if (p.pixelFormat.format != DXGI_FORMAT_B8G8R8A8_UNORM)
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  if (p.pixelFormat.alphaMode == D2D1_ALPHA_MODE_UNKNOWN)
    p.pixelFormat.alphaMode =
        (kind == D2D_RT_HWND || kind == D2D_RT_DC) ? D2D1_ALPHA_MODE_IGNORE : D2D1_ALPHA_MODE_PREMULTIPLIED;
  if (p.pixelFormat.alphaMode == D2D1_ALPHA_MODE_STRAIGHT)
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  rt = (d2d_rt *)calloc(1, sizeof(*rt));
  if (!rt)
    return E_OUTOFMEMORY;
  switch (kind) {
  case D2D_RT_BITMAP:
    rt->lpVtbl = &rtbitmap_vtbl;
    break;
  case D2D_RT_HWND:
    rt->lpVtbl = &rthwnd_vtbl;
    break;
  case D2D_RT_DC:
    rt->lpVtbl = &rtdc_vtbl;
    break;
  default:
    rt->lpVtbl = &rtbase_vtbl;
    break;
  }
  rt->gdi_vtbl = &rtgdi_vtbl;
  rt->ref = 1;
  rt->kind = kind;
  rt->factory = f;
  ID2D1Factory_AddRef(f);
  rt->props = p;
  rt->own_base = kind != D2D_RT_BITMAP;
  d2d_factory_dpi(f, &rt->dpi_x, &rt->dpi_y);
  if (p.dpiX > 0.0f && p.dpiY > 0.0f) {
    rt->dpi_x = p.dpiX;
    rt->dpi_y = p.dpiY;
  }
  rt->props.dpiX = rt->dpi_x;
  rt->props.dpiY = rt->dpi_y;
  d2d_mat_identity(&rt->state.transform);
  if (rt->own_base) {
    hr = d2d_rt_resize(rt, w ? w : 1, h ? h : 1);
    if (FAILED(hr)) {
      rt_Release((IUnknown *)rt);
      return hr;
    }
    if (!w || !h) {
      rt->width = w;
      rt->height = h;
      rt->clip.w = (int)w;
      rt->clip.h = (int)h;
    }
  }
  *out = rt;
  return S_OK;
}

/* Makes a render target for a window. A pixel size of 0 x 0 takes the
 * size of the client area. */
HRESULT d2d_create_hwnd_target(ID2D1Factory *f, const D2D1_RENDER_TARGET_PROPERTIES *p,
                               const D2D1_HWND_RENDER_TARGET_PROPERTIES *hp, ID2D1HwndRenderTarget **out) {
  d2d_rt *rt;
  UINT32 w, h;
  HRESULT hr;
  if (!out || !hp || !hp->hwnd)
    return E_INVALIDARG;
  *out = NULL;
  w = hp->pixelSize.width;
  h = hp->pixelSize.height;
  if (!w || !h)
    d2d_window_size(hp->hwnd, &w, &h);
  hr = d2d_rt_create(f, D2D_RT_HWND, p, w, h, &rt);
  if (FAILED(hr))
    return hr;
  rt->hwnd = hp->hwnd;
  rt->present = hp->presentOptions;
  rt->flush = d2d_present_hwnd;
  *out = (ID2D1HwndRenderTarget *)rt;
  return S_OK;
}

/* Makes a render target for a DC. The pixel format must have a format
 * and an alpha mode. */
HRESULT d2d_create_dc_target(ID2D1Factory *f, const D2D1_RENDER_TARGET_PROPERTIES *p, ID2D1DCRenderTarget **out) {
  d2d_rt *rt;
  HRESULT hr;
  if (!out || !p)
    return E_INVALIDARG;
  *out = NULL;
  if (p->pixelFormat.format != DXGI_FORMAT_B8G8R8A8_UNORM ||
      (p->pixelFormat.alphaMode != D2D1_ALPHA_MODE_IGNORE &&
       p->pixelFormat.alphaMode != D2D1_ALPHA_MODE_PREMULTIPLIED))
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  hr = d2d_rt_create(f, D2D_RT_DC, p, 0, 0, &rt);
  if (FAILED(hr))
    return hr;
  rt->flush = d2d_present_dc;
  *out = (ID2D1DCRenderTarget *)rt;
  return S_OK;
}

/* Writes the pixels of a memory render target to the memory of the
 * caller, as B8G8R8A8. */
static HRESULT memory_flush(d2d_rt *rt) {
  UINT32 x, y;
  for (y = 0; y < rt->height; y++) {
    uint8_t *d = (uint8_t *)rt->mem + (size_t)y * (size_t)rt->mem_pitch;
    const uint32_t *s = rt->base + (size_t)y * rt->width;
    for (x = 0; x < rt->width; x++, d += 4) {
      d[0] = (uint8_t)s[x];
      d[1] = (uint8_t)(s[x] >> 8);
      d[2] = (uint8_t)(s[x] >> 16);
      d[3] = (uint8_t)(s[x] >> 24);
    }
  }
  return S_OK;
}

/* Makes a render target that draws into memory of the caller. */
HRESULT WINAPI SgfxD2D1CreateMemoryRenderTarget(ID2D1Factory *factory, const D2D1_RENDER_TARGET_PROPERTIES *props,
                                                UINT32 width, UINT32 height, void *bits, INT32 pitch,
                                                ID2D1RenderTarget **target) {
  d2d_rt *rt;
  HRESULT hr;
  if (!target || !factory || !bits || !width || !height || pitch < (INT32)(width * 4))
    return E_INVALIDARG;
  *target = NULL;
  if (factory->lpVtbl != &d2d_factory_vtbl)
    return D2DERR_WRONG_FACTORY;
  hr = d2d_rt_create(factory, D2D_RT_MEMORY, props, width, height, &rt);
  if (FAILED(hr))
    return hr;
  rt->mem = bits;
  rt->mem_pitch = pitch;
  rt->flush = memory_flush;
  *target = (ID2D1RenderTarget *)rt;
  return S_OK;
}

/* Makes a render target that draws into a WIC bitmap. */
HRESULT d2d_create_wic_target(ID2D1Factory *f, IWICBitmap *wic, const D2D1_RENDER_TARGET_PROPERTIES *p,
                              ID2D1RenderTarget **out) {
  d2d_rt *rt;
  HRESULT hr;
  UINT32 w = 0, h = 0;
  if (!out || !wic || !p)
    return E_INVALIDARG;
  *out = NULL;
  hr = d2d_wic_size(wic, &w, &h);
  if (FAILED(hr))
    return hr;
  hr = d2d_rt_create(f, D2D_RT_WIC, p, w, h, &rt);
  if (FAILED(hr))
    return hr;
  rt->wic = wic;
  ((IUnknown *)wic)->lpVtbl->AddRef((IUnknown *)wic);
  rt->flush = d2d_wic_write;
  *out = (ID2D1RenderTarget *)rt;
  return S_OK;
}
