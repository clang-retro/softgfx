/* factory.c - the Direct2D factory of softgfx, the stroke styles and
 * the drawing state blocks.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

/* The IID of IUnknown. */
static const IID iid_unknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives 1 when two IIDs are the same. */
int d2d_iid_eq(REFIID a, const IID *b) {
#ifdef __cplusplus
  return memcmp(&a, b, sizeof(IID)) == 0;
#else
  return memcmp(a, b, sizeof(IID)) == 0;
#endif
}

/* Gives 1 when riid is IUnknown or one of the IIDs in the list. */
int d2d_iid_in(REFIID riid, const IID *const *list) {
  if (d2d_iid_eq(riid, &iid_unknown))
    return 1;
  for (; *list; list++)
    if (d2d_iid_eq(riid, *list))
      return 1;
  return 0;
}

/* The factory. */
typedef struct d2d_factory {
  const ID2D1FactoryVtbl *lpVtbl;
  LONG ref;
  D2D1_FACTORY_TYPE type;
} d2d_factory;

/* Gives the factory interface for a QueryInterface. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_QueryInterface(ID2D1Factory *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1Factory, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ID2D1Factory_AddRef(This);
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE f_AddRef(ID2D1Factory *This) {
  return (ULONG)++((d2d_factory *)This)->ref;
}

/* Removes a reference; frees the factory at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE f_Release(ID2D1Factory *This) {
  d2d_factory *f = (d2d_factory *)This;
  LONG r = --f->ref;
  if (!r)
    free(f);
  return (ULONG)r;
}

/* Does nothing: softgfx has no system metrics. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_ReloadSystemMetrics(ID2D1Factory *This) {
  (void)This;
  return S_OK;
}

/* Gives the DPI of a factory: 96 x 96. */
void d2d_factory_dpi(ID2D1Factory *f, float *dx, float *dy) {
  (void)f;
  *dx = 96.0f;
  *dy = 96.0f;
}

/* Gives the DPI of the desktop. */
static D2D_METHOD void STDMETHODCALLTYPE f_GetDesktopDpi(ID2D1Factory *This, FLOAT *dpiX, FLOAT *dpiY) {
  float x, y;
  d2d_factory_dpi(This, &x, &y);
  if (dpiX)
    *dpiX = x;
  if (dpiY)
    *dpiY = y;
}

/* The geometry constructors are in geometry.c. */
HRESULT d2d_create_rect_geometry(ID2D1Factory *f, const D2D1_RECT_F *r, ID2D1RectangleGeometry **out);
HRESULT d2d_create_rrect_geometry(ID2D1Factory *f, const D2D1_ROUNDED_RECT *r,
                                  ID2D1RoundedRectangleGeometry **out);
HRESULT d2d_create_ellipse_geometry(ID2D1Factory *f, const D2D1_ELLIPSE *e, ID2D1EllipseGeometry **out);
HRESULT d2d_create_group_geometry(ID2D1Factory *f, D2D1_FILL_MODE mode, ID2D1Geometry **g, UINT32 n,
                                  ID2D1GeometryGroup **out);
HRESULT d2d_create_transformed_geometry(ID2D1Factory *f, ID2D1Geometry *src, const D2D1_MATRIX_3X2_F *m,
                                        ID2D1TransformedGeometry **out);
HRESULT d2d_create_path_geometry(ID2D1Factory *f, ID2D1PathGeometry **out);

/* The render target constructors are in target.c. */
HRESULT d2d_create_hwnd_target(ID2D1Factory *f, const D2D1_RENDER_TARGET_PROPERTIES *p,
                               const D2D1_HWND_RENDER_TARGET_PROPERTIES *hp, ID2D1HwndRenderTarget **out);
HRESULT d2d_create_dc_target(ID2D1Factory *f, const D2D1_RENDER_TARGET_PROPERTIES *p, ID2D1DCRenderTarget **out);
HRESULT d2d_create_wic_target(ID2D1Factory *f, IWICBitmap *wic, const D2D1_RENDER_TARGET_PROPERTIES *p,
                              ID2D1RenderTarget **out);

/* Makes a rectangle geometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateRectangleGeometry(ID2D1Factory *This, const D2D1_RECT_F *r,
                                                           ID2D1RectangleGeometry **out) {
  return d2d_create_rect_geometry(This, r, out);
}

/* Makes a rounded rectangle geometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateRoundedRectangleGeometry(ID2D1Factory *This, const D2D1_ROUNDED_RECT *r,
                                                                  ID2D1RoundedRectangleGeometry **out) {
  return d2d_create_rrect_geometry(This, r, out);
}

/* Makes an ellipse geometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateEllipseGeometry(ID2D1Factory *This, const D2D1_ELLIPSE *e,
                                                         ID2D1EllipseGeometry **out) {
  return d2d_create_ellipse_geometry(This, e, out);
}

/* Makes a geometry group. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateGeometryGroup(ID2D1Factory *This, D2D1_FILL_MODE mode, ID2D1Geometry **g,
                                                       UINT32 n, ID2D1GeometryGroup **out) {
  return d2d_create_group_geometry(This, mode, g, n, out);
}

/* Makes a transformed geometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateTransformedGeometry(ID2D1Factory *This, ID2D1Geometry *src,
                                                             const D2D1_MATRIX_3X2_F *m,
                                                             ID2D1TransformedGeometry **out) {
  return d2d_create_transformed_geometry(This, src, m, out);
}

/* Makes an empty path geometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreatePathGeometry(ID2D1Factory *This, ID2D1PathGeometry **out) {
  return d2d_create_path_geometry(This, out);
}

/* A stroke style. */
typedef struct d2d_stroke_style {
  const ID2D1StrokeStyleVtbl *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  d2d_stroke_props p;
} d2d_stroke_style;

static const ID2D1StrokeStyleVtbl stroke_vtbl;

/* Gives the properties of a stroke style. */
const d2d_stroke_props *d2d_stroke_style_props(ID2D1StrokeStyle *s) {
  if (!s || s->lpVtbl != &stroke_vtbl)
    return NULL;
  return &((d2d_stroke_style *)s)->p;
}

/* Gives an interface of a stroke style. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ss_QueryInterface(ID2D1StrokeStyle *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1StrokeStyle, &IID_ID2D1Resource, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ID2D1StrokeStyle_AddRef(This);
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ss_AddRef(ID2D1StrokeStyle *This) {
  return (ULONG)++((d2d_stroke_style *)This)->ref;
}

/* Removes a reference; frees the style at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ss_Release(ID2D1StrokeStyle *This) {
  d2d_stroke_style *s = (d2d_stroke_style *)This;
  LONG r = --s->ref;
  if (!r) {
    ID2D1Factory_Release(s->factory);
    free(s->p.dashes);
    free(s);
  }
  return (ULONG)r;
}

/* Gives the factory of a stroke style. */
static D2D_METHOD void STDMETHODCALLTYPE ss_GetFactory(ID2D1StrokeStyle *This, ID2D1Factory **f) {
  *f = ((d2d_stroke_style *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Gives the start cap. */
static D2D_METHOD D2D1_CAP_STYLE STDMETHODCALLTYPE ss_GetStartCap(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.start_cap;
}

/* Gives the end cap. */
static D2D_METHOD D2D1_CAP_STYLE STDMETHODCALLTYPE ss_GetEndCap(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.end_cap;
}

/* Gives the dash cap. */
static D2D_METHOD D2D1_CAP_STYLE STDMETHODCALLTYPE ss_GetDashCap(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.dash_cap;
}

/* Gives the miter limit. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE ss_GetMiterLimit(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.miter_limit;
}

/* Gives the line join. */
static D2D_METHOD D2D1_LINE_JOIN STDMETHODCALLTYPE ss_GetLineJoin(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.join;
}

/* Gives the dash offset. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE ss_GetDashOffset(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.dash_offset;
}

/* Gives the dash style. */
static D2D_METHOD D2D1_DASH_STYLE STDMETHODCALLTYPE ss_GetDashStyle(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.dash_style;
}

/* Gives the number of custom dashes. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE ss_GetDashesCount(ID2D1StrokeStyle *This) {
  return ((d2d_stroke_style *)This)->p.ndash;
}

/* Gives the custom dashes. */
static D2D_METHOD void STDMETHODCALLTYPE ss_GetDashes(ID2D1StrokeStyle *This, FLOAT *dashes, UINT32 count) {
  d2d_stroke_style *s = (d2d_stroke_style *)This;
  UINT32 i;
  for (i = 0; i < count; i++)
    dashes[i] = i < s->p.ndash ? s->p.dashes[i] : 0.0f;
}

static const ID2D1StrokeStyleVtbl stroke_vtbl = {
    ss_QueryInterface, ss_AddRef,        ss_Release,       ss_GetFactory,    ss_GetStartCap,
    ss_GetEndCap,      ss_GetDashCap,    ss_GetMiterLimit, ss_GetLineJoin,   ss_GetDashOffset,
    ss_GetDashStyle,   ss_GetDashesCount, ss_GetDashes,
};

/* Makes a stroke style. Custom dashes need dashStyle CUSTOM. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateStrokeStyle(ID2D1Factory *This, const D2D1_STROKE_STYLE_PROPERTIES *p,
                                                     const FLOAT *dashes, UINT32 count, ID2D1StrokeStyle **out) {
  d2d_stroke_style *s;
  if (!out || !p)
    return E_INVALIDARG;
  *out = NULL;
  if ((p->dashStyle == D2D1_DASH_STYLE_CUSTOM) != (dashes != NULL && count > 0))
    return E_INVALIDARG;
  s = (d2d_stroke_style *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = &stroke_vtbl;
  s->ref = 1;
  s->factory = This;
  ID2D1Factory_AddRef(This);
  s->p.start_cap = p->startCap;
  s->p.end_cap = p->endCap;
  s->p.dash_cap = p->dashCap;
  s->p.join = p->lineJoin;
  s->p.miter_limit = p->miterLimit;
  s->p.dash_style = p->dashStyle;
  s->p.dash_offset = p->dashOffset;
  if (count) {
    s->p.dashes = (float *)malloc(count * sizeof(float));
    if (!s->p.dashes) {
      ss_Release((ID2D1StrokeStyle *)s);
      return E_OUTOFMEMORY;
    }
    memcpy(s->p.dashes, dashes, count * sizeof(float));
    s->p.ndash = count;
  }
  *out = (ID2D1StrokeStyle *)s;
  return S_OK;
}

/* A drawing state block. */
typedef struct d2d_state_block {
  const ID2D1DrawingStateBlockVtbl *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  D2D1_DRAWING_STATE_DESCRIPTION d;
  IDWriteRenderingParams *params;
} d2d_state_block;

/* Gives an interface of a state block. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE sb_QueryInterface(ID2D1DrawingStateBlock *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1DrawingStateBlock, &IID_ID2D1Resource, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ID2D1DrawingStateBlock_AddRef(This);
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE sb_AddRef(ID2D1DrawingStateBlock *This) {
  return (ULONG)++((d2d_state_block *)This)->ref;
}

/* Removes a reference; frees the block at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE sb_Release(ID2D1DrawingStateBlock *This) {
  d2d_state_block *s = (d2d_state_block *)This;
  LONG r = --s->ref;
  if (!r) {
    if (s->params)
      ((IUnknown *)s->params)->lpVtbl->Release((IUnknown *)s->params);
    ID2D1Factory_Release(s->factory);
    free(s);
  }
  return (ULONG)r;
}

/* Gives the factory of a state block. */
static D2D_METHOD void STDMETHODCALLTYPE sb_GetFactory(ID2D1DrawingStateBlock *This, ID2D1Factory **f) {
  *f = ((d2d_state_block *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Gives the description. */
static D2D_METHOD void STDMETHODCALLTYPE sb_GetDescription(ID2D1DrawingStateBlock *This, D2D1_DRAWING_STATE_DESCRIPTION *d) {
  *d = ((d2d_state_block *)This)->d;
}

/* Changes the description. */
static D2D_METHOD void STDMETHODCALLTYPE sb_SetDescription(ID2D1DrawingStateBlock *This,
                                                const D2D1_DRAWING_STATE_DESCRIPTION *d) {
  ((d2d_state_block *)This)->d = *d;
}

/* Changes the text rendering parameters. */
static D2D_METHOD void STDMETHODCALLTYPE sb_SetTextRenderingParams(ID2D1DrawingStateBlock *This, IDWriteRenderingParams *p) {
  d2d_state_block *s = (d2d_state_block *)This;
  if (p)
    ((IUnknown *)p)->lpVtbl->AddRef((IUnknown *)p);
  if (s->params)
    ((IUnknown *)s->params)->lpVtbl->Release((IUnknown *)s->params);
  s->params = p;
}

/* Gives the text rendering parameters (with a reference), or NULL. */
static D2D_METHOD void STDMETHODCALLTYPE sb_GetTextRenderingParams(ID2D1DrawingStateBlock *This, IDWriteRenderingParams **p) {
  d2d_state_block *s = (d2d_state_block *)This;
  *p = s->params;
  if (*p)
    ((IUnknown *)*p)->lpVtbl->AddRef((IUnknown *)*p);
}

static const ID2D1DrawingStateBlockVtbl state_vtbl = {
    sb_QueryInterface, sb_AddRef,         sb_Release,
    sb_GetFactory,     sb_GetDescription, sb_SetDescription,
    sb_SetTextRenderingParams, sb_GetTextRenderingParams,
};

/* Makes a drawing state block. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateDrawingStateBlock(ID2D1Factory *This,
                                                           const D2D1_DRAWING_STATE_DESCRIPTION *d,
                                                           IDWriteRenderingParams *params,
                                                           ID2D1DrawingStateBlock **out) {
  d2d_state_block *s;
  if (!out)
    return E_INVALIDARG;
  s = (d2d_state_block *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = &state_vtbl;
  s->ref = 1;
  s->factory = This;
  ID2D1Factory_AddRef(This);
  if (d) {
    s->d = *d;
  } else {
    d2d_mat_identity(&s->d.transform);
  }
  sb_SetTextRenderingParams((ID2D1DrawingStateBlock *)s, params);
  *out = (ID2D1DrawingStateBlock *)s;
  return S_OK;
}

/* Makes a render target that draws into a WIC bitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateWicBitmapRenderTarget(ID2D1Factory *This, IWICBitmap *target,
                                                               const D2D1_RENDER_TARGET_PROPERTIES *p,
                                                               ID2D1RenderTarget **out) {
  return d2d_create_wic_target(This, target, p, out);
}

/* Makes a render target for a window. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateHwndRenderTarget(ID2D1Factory *This, const D2D1_RENDER_TARGET_PROPERTIES *p,
                                                          const D2D1_HWND_RENDER_TARGET_PROPERTIES *hp,
                                                          ID2D1HwndRenderTarget **out) {
  return d2d_create_hwnd_target(This, p, hp, out);
}

/* softgfx has no DXGI. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateDxgiSurfaceRenderTarget(ID2D1Factory *This, IDXGISurface *s,
                                                                 const D2D1_RENDER_TARGET_PROPERTIES *p,
                                                                 ID2D1RenderTarget **out) {
  (void)This;
  (void)s;
  (void)p;
  if (out)
    *out = NULL;
  return D2DERR_UNSUPPORTED_OPERATION;
}

/* Makes a render target for a GDI DC. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE f_CreateDCRenderTarget(ID2D1Factory *This, const D2D1_RENDER_TARGET_PROPERTIES *p,
                                                        ID2D1DCRenderTarget **out) {
  return d2d_create_dc_target(This, p, out);
}

const ID2D1FactoryVtbl d2d_factory_vtbl = {
    f_QueryInterface,
    f_AddRef,
    f_Release,
    f_ReloadSystemMetrics,
    f_GetDesktopDpi,
    f_CreateRectangleGeometry,
    f_CreateRoundedRectangleGeometry,
    f_CreateEllipseGeometry,
    f_CreateGeometryGroup,
    f_CreateTransformedGeometry,
    f_CreatePathGeometry,
    f_CreateStrokeStyle,
    f_CreateDrawingStateBlock,
    f_CreateWicBitmapRenderTarget,
    f_CreateHwndRenderTarget,
    f_CreateDxgiSurfaceRenderTarget,
    f_CreateDCRenderTarget,
};

/* Makes a Direct2D factory of softgfx. */
HRESULT WINAPI SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE factoryType, REFIID riid,
                                     const D2D1_FACTORY_OPTIONS *pFactoryOptions, void **ppIFactory) {
  d2d_factory *f;
  HRESULT hr;
  (void)pFactoryOptions;
  if (!ppIFactory)
    return E_POINTER;
  *ppIFactory = NULL;
  if (factoryType != D2D1_FACTORY_TYPE_SINGLE_THREADED && factoryType != D2D1_FACTORY_TYPE_MULTI_THREADED)
    return E_INVALIDARG;
  f = (d2d_factory *)calloc(1, sizeof(*f));
  if (!f)
    return E_OUTOFMEMORY;
  f->lpVtbl = &d2d_factory_vtbl;
  f->ref = 1;
  f->type = factoryType;
  hr = f_QueryInterface((ID2D1Factory *)f, riid, ppIFactory);
  f_Release((ID2D1Factory *)f);
  return hr;
}

#ifndef SGFX_WINDOWS
/* Makes a Direct2D factory (as SgfxD2D1CreateFactory). */
HRESULT WINAPI D2D1CreateFactory(D2D1_FACTORY_TYPE factoryType, REFIID riid,
                                 const D2D1_FACTORY_OPTIONS *pFactoryOptions, void **ppIFactory) {
  return SgfxD2D1CreateFactory(factoryType, riid, pFactoryOptions, ppIFactory);
}
#endif
