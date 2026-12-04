/* dwfactory.c - the DirectWrite factory of softgfx.
 *
 * This file has the factory (IDWriteFactory), the rendering parameters
 * (IDWriteRenderingParams), the number substitutions
 * (IDWriteNumberSubstitution) and the entry points
 * SgfxDWriteCreateFactory and DWriteCreateFactory.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "dw_int.h"

#include <stdlib.h>
#include <string.h>

static const IDWriteRenderingParamsVtbl dwparams_vtbl;
static const IDWriteNumberSubstitutionVtbl dwnumsub_vtbl;
static const IDWriteFactoryVtbl dwfactory_vtbl;

/* Rendering parameters. */

/* The rendering parameters. */
typedef struct dw_params {
  const IDWriteRenderingParamsVtbl *lpVtbl;
  LONG ref;
  FLOAT gamma, contrast, cleartype;
  DWRITE_PIXEL_GEOMETRY geom;
  DWRITE_RENDERING_MODE mode;
} dw_params;

/* Gives the interfaces of the rendering parameters. */
static HRESULT rp_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteRenderingParams, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_params *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG rp_AddRef(IUnknown *This) {
  return (ULONG)++((dw_params *)This)->ref;
}

/* Removes a reference. Frees the object at 0. */
static ULONG rp_Release(IUnknown *This) {
  dw_params *p = (dw_params *)This;
  LONG r = --p->ref;
  if (!r)
    free(p);
  return (ULONG)r;
}

/* Gives the gamma. */
static FLOAT rp_GetGamma(IDWriteRenderingParams *This) {
  return ((dw_params *)This)->gamma;
}

/* Gives the enhanced contrast. */
static FLOAT rp_GetEnhancedContrast(IDWriteRenderingParams *This) {
  return ((dw_params *)This)->contrast;
}

/* Gives the ClearType level. */
static FLOAT rp_GetClearTypeLevel(IDWriteRenderingParams *This) {
  return ((dw_params *)This)->cleartype;
}

/* Gives the pixel geometry. */
static DWRITE_PIXEL_GEOMETRY rp_GetPixelGeometry(IDWriteRenderingParams *This) {
  return ((dw_params *)This)->geom;
}

/* Gives the rendering mode. */
static DWRITE_RENDERING_MODE rp_GetRenderingMode(IDWriteRenderingParams *This) {
  return ((dw_params *)This)->mode;
}

/* Makes rendering parameters. */
HRESULT dw_params_create(FLOAT gamma, FLOAT contrast, FLOAT cleartype, DWRITE_PIXEL_GEOMETRY geom,
                         DWRITE_RENDERING_MODE mode, IDWriteRenderingParams **out) {
  dw_params *p;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (gamma <= 0.0f || gamma > 256.0f || contrast < 0.0f || cleartype < 0.0f || cleartype > 1.0f ||
      (unsigned)geom > DWRITE_PIXEL_GEOMETRY_BGR || (unsigned)mode > DWRITE_RENDERING_MODE_OUTLINE)
    return E_INVALIDARG;
  p = (dw_params *)calloc(1, sizeof(*p));
  if (!p)
    return E_OUTOFMEMORY;
  p->lpVtbl = &dwparams_vtbl;
  p->ref = 1;
  p->gamma = gamma;
  p->contrast = contrast;
  p->cleartype = cleartype;
  p->geom = geom;
  p->mode = mode;
  *out = (IDWriteRenderingParams *)p;
  return S_OK;
}

/* Number substitutions. */

/* A number substitution. softgfx keeps the values only: the layout
 * does not change digits. */
typedef struct dw_numsub {
  const IDWriteNumberSubstitutionVtbl *lpVtbl;
  LONG ref;
  DWRITE_NUMBER_SUBSTITUTION_METHOD method;
  WCHAR *locale;
  BOOL ignore_user;
} dw_numsub;

/* Gives the interfaces of the number substitution. */
static HRESULT ns_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteNumberSubstitution, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_numsub *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG ns_AddRef(IUnknown *This) {
  return (ULONG)++((dw_numsub *)This)->ref;
}

/* Removes a reference. Frees the object at 0. */
static ULONG ns_Release(IUnknown *This) {
  dw_numsub *n = (dw_numsub *)This;
  LONG r = --n->ref;
  if (!r) {
    free(n->locale);
    free(n);
  }
  return (ULONG)r;
}

/* The factory. */

/* A registered loader. */
typedef struct dw_reg {
  IUnknown *loader;
  int is_coll;
} dw_reg;

/* The factory. */
typedef struct dw_factory {
  const IDWriteFactoryVtbl *lpVtbl;
  LONG ref;
  int is_static;
  dw_reg *regs;
  UINT32 nregs, capregs;
} dw_factory;

/* The shared factory. It is never freed. */
static dw_factory shared_factory = {&dwfactory_vtbl, 1, 1, NULL, 0, 0};

/* The factory of DrawText. It is never freed. */
static dw_factory internal_factory = {&dwfactory_vtbl, 1, 1, NULL, 0, 0};

/* Gives the index of a registered loader, or -1. */
static int reg_find(dw_factory *f, IUnknown *loader, int is_coll) {
  UINT32 i;
  for (i = 0; i < f->nregs; i++)
    if (f->regs[i].loader == loader && f->regs[i].is_coll == is_coll)
      return (int)i;
  return -1;
}

/* Registers a loader. Gives DWRITE_E_ALREADYREGISTERED when it is
 * already registered. */
static HRESULT reg_add(dw_factory *f, IUnknown *loader, int is_coll) {
  if (!loader)
    return E_INVALIDARG;
  if (reg_find(f, loader, is_coll) >= 0)
    return DWRITE_E_ALREADYREGISTERED;
  if (f->nregs == f->capregs) {
    UINT32 cap = f->capregs ? f->capregs * 2 : 4;
    dw_reg *n = (dw_reg *)realloc(f->regs, cap * sizeof(dw_reg));
    if (!n)
      return E_OUTOFMEMORY;
    f->regs = n;
    f->capregs = cap;
  }
  loader->lpVtbl->AddRef(loader);
  f->regs[f->nregs].loader = loader;
  f->regs[f->nregs].is_coll = is_coll;
  f->nregs++;
  return S_OK;
}

/* Removes a registered loader. Gives E_INVALIDARG when it is not
 * registered. */
static HRESULT reg_remove(dw_factory *f, IUnknown *loader, int is_coll) {
  int i;
  if (!loader)
    return E_INVALIDARG;
  i = reg_find(f, loader, is_coll);
  if (i < 0)
    return E_INVALIDARG;
  f->regs[i] = f->regs[--f->nregs];
  loader->lpVtbl->Release(loader);
  return S_OK;
}

/* Gives the interfaces of the factory. */
static HRESULT dwf_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFactory, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_factory *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG dwf_AddRef(IUnknown *This) {
  return (ULONG)++((dw_factory *)This)->ref;
}

/* Removes a reference. Frees the factory at 0 (a static factory is not
 * freed). */
static ULONG dwf_Release(IUnknown *This) {
  dw_factory *f = (dw_factory *)This;
  LONG r;
  UINT32 i;
  if (f->is_static)
    return (ULONG)(f->ref > 1 ? --f->ref : 1);
  r = --f->ref;
  if (!r) {
    for (i = 0; i < f->nregs; i++)
      f->regs[i].loader->lpVtbl->Release(f->regs[i].loader);
    free(f->regs);
    free(f);
  }
  return (ULONG)r;
}

/* Gives the system font collection. softgfx reads the font folders one
 * time, so checkForUpdates has no effect. */
static HRESULT dwf_GetSystemFontCollection(IDWriteFactory *This, IDWriteFontCollection **coll, BOOL check) {
  (void)This;
  (void)check;
  if (!coll)
    return E_INVALIDARG;
  return dw_system_collection(coll);
}

/* Makes a collection from the files that a registered collection loader
 * gives for a key. */
static HRESULT dwf_CreateCustomFontCollection(IDWriteFactory *This, IDWriteFontCollectionLoader *loader,
                                              const void *key, UINT32 size, IDWriteFontCollection **coll) {
  IDWriteFontFileEnumerator *e = NULL;
  HRESULT hr;
  if (!coll)
    return E_INVALIDARG;
  *coll = NULL;
  if (!loader || reg_find((dw_factory *)This, (IUnknown *)loader, 1) < 0)
    return E_INVALIDARG;
  hr = IDWriteFontCollectionLoader_CreateEnumeratorFromKey(loader, This, key, size, &e);
  if (FAILED(hr))
    return hr;
  if (!e)
    return E_FAIL;
  hr = dw_collection_from_enum(e, coll);
  IDWriteFontFileEnumerator_Release(e);
  return hr;
}

/* Registers a collection loader. */
static HRESULT dwf_RegisterFontCollectionLoader(IDWriteFactory *This, IDWriteFontCollectionLoader *loader) {
  return reg_add((dw_factory *)This, (IUnknown *)loader, 1);
}

/* Removes the registration of a collection loader. */
static HRESULT dwf_UnregisterFontCollectionLoader(IDWriteFactory *This, IDWriteFontCollectionLoader *loader) {
  return reg_remove((dw_factory *)This, (IUnknown *)loader, 1);
}

/* Makes a font file of a path. softgfx does not use the time. */
static HRESULT dwf_CreateFontFileReference(IDWriteFactory *This, const WCHAR *path, const FILETIME *time,
                                           IDWriteFontFile **file) {
  (void)This;
  (void)time;
  if (!file)
    return E_INVALIDARG;
  *file = NULL;
  if (!path)
    return E_INVALIDARG;
  return dw_file_from_path(path, file);
}

/* Makes a font file of a key and a registered file loader (or the
 * local loader of softgfx). */
static HRESULT dwf_CreateCustomFontFileReference(IDWriteFactory *This, const void *key, UINT32 size,
                                                 IDWriteFontFileLoader *loader, IDWriteFontFile **file) {
  if (!file)
    return E_INVALIDARG;
  *file = NULL;
  if (!loader)
    return E_INVALIDARG;
  if (loader != dw_local_loader() && reg_find((dw_factory *)This, (IUnknown *)loader, 0) < 0)
    return E_INVALIDARG;
  return dw_file_create(loader, key, size, file);
}

/* Makes a font face. */
static HRESULT dwf_CreateFontFace(IDWriteFactory *This, DWRITE_FONT_FACE_TYPE type, UINT32 nfiles,
                                  IDWriteFontFile *const *files, UINT32 index, DWRITE_FONT_SIMULATIONS sims,
                                  IDWriteFontFace **face) {
  (void)This;
  if (!face)
    return E_INVALIDARG;
  *face = NULL;
  if (!nfiles || !files)
    return E_INVALIDARG;
  return dw_face_create(type, nfiles, files, index, sims, face);
}

/* Makes the default rendering parameters. */
static HRESULT dwf_CreateRenderingParams(IDWriteFactory *This, IDWriteRenderingParams **params) {
  (void)This;
  return dw_params_create(2.2f, 1.0f, 1.0f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_DEFAULT, params);
}

/* Makes the rendering parameters of a monitor (the default ones). */
static HRESULT dwf_CreateMonitorRenderingParams(IDWriteFactory *This, HMONITOR monitor,
                                                IDWriteRenderingParams **params) {
  (void)monitor;
  return dwf_CreateRenderingParams(This, params);
}

/* Makes rendering parameters with the given values. */
static HRESULT dwf_CreateCustomRenderingParams(IDWriteFactory *This, FLOAT gamma, FLOAT contrast,
                                               FLOAT cleartype, DWRITE_PIXEL_GEOMETRY geom,
                                               DWRITE_RENDERING_MODE mode, IDWriteRenderingParams **params) {
  (void)This;
  return dw_params_create(gamma, contrast, cleartype, geom, mode, params);
}

/* Registers a file loader. */
static HRESULT dwf_RegisterFontFileLoader(IDWriteFactory *This, IDWriteFontFileLoader *loader) {
  return reg_add((dw_factory *)This, (IUnknown *)loader, 0);
}

/* Removes the registration of a file loader. */
static HRESULT dwf_UnregisterFontFileLoader(IDWriteFactory *This, IDWriteFontFileLoader *loader) {
  return reg_remove((dw_factory *)This, (IUnknown *)loader, 0);
}

/* Makes a text format. */
static HRESULT dwf_CreateTextFormat(IDWriteFactory *This, const WCHAR *family, IDWriteFontCollection *coll,
                                    DWRITE_FONT_WEIGHT w, DWRITE_FONT_STYLE sy, DWRITE_FONT_STRETCH st,
                                    FLOAT size, const WCHAR *locale, IDWriteTextFormat **fmt) {
  (void)This;
  if (!fmt)
    return E_INVALIDARG;
  *fmt = NULL;
  if (!family || !(size > 0.0f))
    return E_INVALIDARG;
  return dw_format_create(family, coll, w, sy, st, size, locale, fmt);
}

/* Makes a typography object. */
static HRESULT dwf_CreateTypography(IDWriteFactory *This, IDWriteTypography **typo) {
  (void)This;
  if (!typo)
    return E_INVALIDARG;
  return dw_typography_create(typo);
}

/* Gives the GDI interop object. softgfx does not have it. */
static HRESULT dwf_GetGdiInterop(IDWriteFactory *This, IDWriteGdiInterop **gdi) {
  (void)This;
  if (gdi)
    *gdi = NULL;
  return E_NOTIMPL;
}

/* Makes a text layout. */
static HRESULT dwf_CreateTextLayout(IDWriteFactory *This, const WCHAR *s, UINT32 len, IDWriteTextFormat *fmt,
                                    FLOAT w, FLOAT h, IDWriteTextLayout **layout) {
  (void)This;
  if (!layout)
    return E_INVALIDARG;
  *layout = NULL;
  if (!fmt || (len && !s))
    return E_INVALIDARG;
  return dw_layout_create(s, len, fmt, w, h, 0.0f, layout);
}

/* Makes a text layout with GDI-compatible metrics. The transform has
 * an effect on the pixel size only through its scale. */
static HRESULT dwf_CreateGdiCompatibleTextLayout(IDWriteFactory *This, const WCHAR *s, UINT32 len,
                                                 IDWriteTextFormat *fmt, FLOAT w, FLOAT h, FLOAT ppd,
                                                 const DWRITE_MATRIX *m, BOOL natural, IDWriteTextLayout **layout) {
  FLOAT scale = 1.0f;
  (void)This;
  (void)natural;
  if (!layout)
    return E_INVALIDARG;
  *layout = NULL;
  if (!fmt || (len && !s))
    return E_INVALIDARG;
  if (m) {
    /* The vertical scale of the transform. */
    FLOAT sy = m->m12 * m->m12 + m->m22 * m->m22;
    if (sy > 0.0f) {
      FLOAT r = sy, x = sy;
      int i;
      for (i = 0; i < 20; i++)
        x = 0.5f * (x + r / x);
      scale = x;
    }
  }
  if (!(ppd > 0.0f))
    ppd = 1.0f;
  return dw_layout_create(s, len, fmt, w, h, ppd * scale, layout);
}

/* Makes the ellipsis trimming sign of a format. */
static HRESULT dwf_CreateEllipsisTrimmingSign(IDWriteFactory *This, IDWriteTextFormat *fmt,
                                              IDWriteInlineObject **sign) {
  (void)This;
  if (!sign)
    return E_INVALIDARG;
  *sign = NULL;
  if (!fmt)
    return E_INVALIDARG;
  return dw_ellipsis_create(fmt, sign);
}

/* Makes a text analyzer. softgfx does not have it. */
static HRESULT dwf_CreateTextAnalyzer(IDWriteFactory *This, IDWriteTextAnalyzer **a) {
  (void)This;
  if (a)
    *a = NULL;
  return E_NOTIMPL;
}

/* Makes a number substitution. */
static HRESULT dwf_CreateNumberSubstitution(IDWriteFactory *This, DWRITE_NUMBER_SUBSTITUTION_METHOD method,
                                            const WCHAR *locale, BOOL ignore, IDWriteNumberSubstitution **out) {
  dw_numsub *n;
  (void)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!locale || (unsigned)method > DWRITE_NUMBER_SUBSTITUTION_METHOD_TRADITIONAL)
    return E_INVALIDARG;
  n = (dw_numsub *)calloc(1, sizeof(*n));
  if (!n)
    return E_OUTOFMEMORY;
  n->locale = dw_wdup(locale);
  if (!n->locale) {
    free(n);
    return E_OUTOFMEMORY;
  }
  n->lpVtbl = &dwnumsub_vtbl;
  n->ref = 1;
  n->method = method;
  n->ignore_user = ignore;
  *out = (IDWriteNumberSubstitution *)n;
  return S_OK;
}

/* Makes a glyph run analysis. softgfx does not have it. */
static HRESULT dwf_CreateGlyphRunAnalysis(IDWriteFactory *This, const DWRITE_GLYPH_RUN *run, FLOAT ppd,
                                          const DWRITE_MATRIX *m, DWRITE_RENDERING_MODE mode,
                                          DWRITE_MEASURING_MODE mm, FLOAT x, FLOAT y,
                                          IDWriteGlyphRunAnalysis **out) {
  (void)This;
  (void)run;
  (void)ppd;
  (void)m;
  (void)mode;
  (void)mm;
  (void)x;
  (void)y;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Gives the factory of DrawText (no reference for the caller). */
IDWriteFactory *dw_internal_factory(void) {
  return (IDWriteFactory *)&internal_factory;
}

/* Makes a DirectWrite factory of softgfx. A shared factory is one
 * static object; an isolated factory is a new object. */
HRESULT WINAPI SgfxDWriteCreateFactory(int factoryType, REFIID iid, IUnknown **factory) {
  dw_factory *f;
  HRESULT hr;
  if (!factory)
    return E_INVALIDARG;
  *factory = NULL;
  if (factoryType != DWRITE_FACTORY_TYPE_SHARED && factoryType != DWRITE_FACTORY_TYPE_ISOLATED)
    return E_INVALIDARG;
  if (factoryType == DWRITE_FACTORY_TYPE_SHARED)
    return dwf_QueryInterface((IUnknown *)&shared_factory, iid, (void **)factory);
  f = (dw_factory *)calloc(1, sizeof(*f));
  if (!f)
    return E_OUTOFMEMORY;
  f->lpVtbl = &dwfactory_vtbl;
  f->ref = 1;
  hr = dwf_QueryInterface((IUnknown *)f, iid, (void **)factory);
  dwf_Release((IUnknown *)f);
  return hr;
}

#ifndef SGFX_WINDOWS
/* Makes a DirectWrite factory (as SgfxDWriteCreateFactory). */
HRESULT WINAPI DWriteCreateFactory(DWRITE_FACTORY_TYPE factoryType, REFIID iid, IUnknown **factory) {
  return SgfxDWriteCreateFactory((int)factoryType, iid, factory);
}
#endif

#include "dwrite_thunks_factory.h"
