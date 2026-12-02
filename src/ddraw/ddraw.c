/* ddraw.c - DirectDrawCreate and the IDirectDraw and IDirectDraw2
 * interfaces of softgfx.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "ddraw_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* The video memory that softgfx tells: 4 MiB. */
#define DD_VIDMEM (4UL * 1024UL * 1024UL)

/* Gives the object of an IDirectDraw or IDirectDraw2 pointer. */
#define DD1(p) ((dd_object *)(void *)(p))
#define DD2(p) ((dd_object *)(void *)((char *)(p) - offsetof(dd_object, iface2)))

/* Shows the primary surface of dd in its window. */
void dd_present(dd_object *dd) {
  dd_surface *p = dd->primary;
  sgfx_irect sr, dr;
  int w, h;
  if (!p || !dd->hwnd)
    return;
  DD_SYNC(p);
  sgfx_plat_client_size((sgfx_hwnd)dd->hwnd, &w, &h);
  sr.x = 0;
  sr.y = 0;
  sr.w = p->bits.width;
  sr.h = p->bits.height;
  dr.x = 0;
  dr.y = 0;
  dr.w = w;
  dr.h = h;
  if (dr.w > 0 && dr.h > 0)
    sgfx_plat_present((sgfx_hwnd)dd->hwnd, &p->bits, &sr, &dr);
}

/* The extension of DirectDraw (Direct3D), or NULL. */
const dd_extension *dd_ext;

/* Gives the object for IUnknown, IDirectDraw and IDirectDraw2. */
static HRESULT query(dd_object *dd, REFIID riid, LPVOID FAR *ppv) {
  const GUID *g = (const GUID *)riid;
  if (!ppv)
    return E_POINTER;
  if (dd_guid_equal(g, &iid_unknown) || dd_guid_equal(g, &IID_IDirectDraw)) {
    dd->ref++;
    *ppv = &dd->iface1;
    return DD_OK;
  }
  if (dd_guid_equal(g, &IID_IDirectDraw2)) {
    dd->ref++;
    *ppv = &dd->iface2;
    return DD_OK;
  }
  *ppv = NULL;
  if (dd_ext && dd_ext->dd_query)
    return dd_ext->dd_query(dd, g, ppv);
  return E_NOINTERFACE;
}

/* Removes a reference. After the last one, sets the display mode of the
 * start again and frees the object. */
static ULONG release(dd_object *dd) {
  ULONG r = --dd->ref;
  if (r)
    return r;
  if (dd->primary)
    dd->primary->dd = NULL;
  if (dd->mode_set && dd->hwnd)
    sgfx_plat_restore_mode((sgfx_hwnd)dd->hwnd);
  free(dd);
  return 0;
}

/* Data for the callback of EnumDisplayModes. */
typedef struct enum_ctx {
  const DDSURFACEDESC *filter;
  LPDDENUMMODESCALLBACK cb;
  LPVOID user;
} enum_ctx;

/* Gives one display mode to the callback of the program, when the mode
 * agrees with the filter. Gives 0 to stop. */
static int enum_one(void *ctx, int width, int height, int bpp) {
  enum_ctx *e = (enum_ctx *)ctx;
  DDSURFACEDESC d;
  sgfx_format f;
  if (e->filter) {
    if ((e->filter->dwFlags & DDSD_WIDTH) && e->filter->dwWidth != (DWORD)width)
      return 1;
    if ((e->filter->dwFlags & DDSD_HEIGHT) && e->filter->dwHeight != (DWORD)height)
      return 1;
    if ((e->filter->dwFlags & DDSD_PIXELFORMAT) &&
        e->filter->ddpfPixelFormat.dwRGBBitCount != (DWORD)bpp)
      return 1;
  }
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_REFRESHRATE;
  d.dwWidth = (DWORD)width;
  d.dwHeight = (DWORD)height;
  sgfx_format_default(&f, bpp);
  d.lPitch = (LONG)(((long)width * sgfx_bytes_pp(&f) + 3) & ~3L);
  d.dwRefreshRate = 60;
  dd_pf_from_format(&d.ddpfPixelFormat, &f);
  return e->cb(&d, e->user) != DDENUMRET_CANCEL;
}

/* Data for the search of a display mode. */
typedef struct find_ctx {
  int width, height, bpp, found;
} find_ctx;

/* Sets found when the mode is the mode of the search. Gives 0 to stop. */
static int find_one(void *ctx, int width, int height, int bpp) {
  find_ctx *f = (find_ctx *)ctx;
  if (width == f->width && height == f->height && bpp == f->bpp) {
    f->found = 1;
    return 0;
  }
  return 1;
}

/* Sets the display mode: the client area of the window, or a video mode
 * on DOS. */
static HRESULT set_mode(dd_object *dd, DWORD width, DWORD height, DWORD bpp) {
  find_ctx f;
  if (!dd->hwnd)
    return DDERR_NOHWND;
  f.width = (int)width;
  f.height = (int)height;
  f.bpp = (int)bpp;
  f.found = 0;
  sgfx_plat_enum_modes(find_one, &f);
  if (!f.found)
    return DDERR_INVALIDMODE;
  if (dd->primary && (dd->primary->bits.width != (int)width ||
                      dd->primary->bits.height != (int)height || dd->mode_bpp != (int)bpp))
    return DDERR_SURFACEBUSY;
  if (!sgfx_plat_set_mode((sgfx_hwnd)dd->hwnd, (int)width, (int)height, (int)bpp))
    return DDERR_UNSUPPORTEDMODE;
  dd->mode_set = 1;
  dd->mode_w = (int)width;
  dd->mode_h = (int)height;
  dd->mode_bpp = (int)bpp;
  return DD_OK;
}

/* Fills caps (dwSize bytes of it) with the capabilities of softgfx. */
static HRESULT get_caps(LPDDCAPS caps) {
  DDCAPS c;
  DWORD n;
  if (!caps)
    return DD_OK;
  if (caps->dwSize < DDCAPS_DX3_SIZE)
    return DDERR_INVALIDPARAMS;
  memset(&c, 0, sizeof(c));
  c.dwCaps = DDCAPS_BLT | DDCAPS_BLTCOLORFILL | DDCAPS_BLTSTRETCH | DDCAPS_COLORKEY |
             DDCAPS_PALETTE | DDCAPS_CANCLIP | DDCAPS_CANCLIPSTRETCHED | DDCAPS_CANBLTSYSMEM;
  c.dwCKeyCaps = DDCKEYCAPS_SRCBLT;
  c.dwFXCaps = DDFXCAPS_BLTMIRRORLEFTRIGHT | DDFXCAPS_BLTMIRRORUPDOWN;
  c.dwPalCaps = DDPCAPS_8BIT | DDPCAPS_PRIMARYSURFACE;
  c.dwVidMemTotal = DD_VIDMEM;
  c.dwVidMemFree = DD_VIDMEM;
  c.ddsCaps.dwCaps = DDSCAPS_BACKBUFFER | DDSCAPS_COMPLEX | DDSCAPS_FLIP | DDSCAPS_FRONTBUFFER |
                     DDSCAPS_OFFSCREENPLAIN | DDSCAPS_PALETTE | DDSCAPS_PRIMARYSURFACE |
                     DDSCAPS_SYSTEMMEMORY | DDSCAPS_VIDEOMEMORY | DDSCAPS_ZBUFFER;
  if (dd_ext) {
    /* Direct3D is linked. */
    c.dwCaps |= DDCAPS_3D;
    c.ddsCaps.dwCaps |= DDSCAPS_3DDEVICE | DDSCAPS_TEXTURE;
    c.dwZBufferBitDepths = DDBD_16 | DDBD_32;
  }
  c.dwSVBCaps = c.dwCaps;
  c.dwSVBCKeyCaps = c.dwCKeyCaps;
  c.dwSVBFXCaps = c.dwFXCaps;
  n = caps->dwSize < sizeof(c) ? caps->dwSize : (DWORD)sizeof(c);
  c.dwSize = n;
  memcpy(caps, &c, (size_t)n);
  return DD_OK;
}

/* The methods that IDirectDraw and IDirectDraw2 share. Each one takes
 * the object. */

/* Gives DD_OK: softgfx has no video memory to compact. */
static HRESULT do_compact(dd_object *dd) {
  (void)dd;
  return DD_OK;
}

/* Makes a clipper. */
static HRESULT do_create_clipper(dd_object *dd, DWORD flags, LPDIRECTDRAWCLIPPER FAR *out,
                                 IUnknown FAR *outer) {
  (void)dd;
  (void)flags;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return dd_clipper_create(out);
}

/* Makes a palette. */
static HRESULT do_create_palette(dd_object *dd, DWORD flags, LPPALETTEENTRY entries,
                                 LPDIRECTDRAWPALETTE FAR *out, IUnknown FAR *outer) {
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return dd_palette_create(dd, flags, entries, out);
}

/* Makes a surface. */
static HRESULT do_create_surface(dd_object *dd, LPDDSURFACEDESC desc, LPDIRECTDRAWSURFACE FAR *out,
                                 IUnknown FAR *outer) {
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return dd_surface_create(dd, desc, out);
}

/* softgfx does not duplicate surfaces. */
static HRESULT do_duplicate_surface(dd_object *dd, LPDIRECTDRAWSURFACE s,
                                    LPDIRECTDRAWSURFACE FAR *out) {
  (void)dd;
  (void)s;
  if (out)
    *out = NULL;
  return DDERR_CANTDUPLICATE;
}

/* Calls cb for each display mode. */
static HRESULT do_enum_display_modes(dd_object *dd, DWORD flags, LPDDSURFACEDESC filter,
                                     LPVOID ctx, LPDDENUMMODESCALLBACK cb) {
  enum_ctx e;
  (void)dd;
  (void)flags;
  if (!cb)
    return DDERR_INVALIDPARAMS;
  e.filter = filter;
  e.cb = cb;
  e.user = ctx;
  sgfx_plat_enum_modes(enum_one, &e);
  return DD_OK;
}

/* softgfx does not list its surfaces. */
static HRESULT do_enum_surfaces(dd_object *dd, DWORD flags, LPDDSURFACEDESC desc, LPVOID ctx,
                                LPDDENUMSURFACESCALLBACK cb) {
  (void)dd;
  (void)flags;
  (void)desc;
  (void)ctx;
  (void)cb;
  return DDERR_UNSUPPORTED;
}

/* Gives DD_OK: the primary surface is always the surface that GDI
 * sees. */
static HRESULT do_flip_to_gdi(dd_object *dd) {
  (void)dd;
  return DD_OK;
}

/* Gives the capabilities of the driver and of the emulation. They are
 * the same in softgfx. */
static HRESULT do_get_caps(dd_object *dd, LPDDCAPS drv, LPDDCAPS hel) {
  HRESULT hr;
  (void)dd;
  if (!drv && !hel)
    return DDERR_INVALIDPARAMS;
  hr = get_caps(drv);
  if (SUCCEEDED(hr))
    hr = get_caps(hel);
  return hr;
}

/* Gives the current display mode. */
static HRESULT do_get_display_mode(dd_object *dd, LPDDSURFACEDESC desc) {
  sgfx_format f;
  int w = dd->mode_w, h = dd->mode_h, bpp = dd->mode_bpp;
  if (!desc || desc->dwSize < sizeof(DDSURFACEDESC))
    return DDERR_INVALIDPARAMS;
  if (!dd->mode_set && !dd->primary) {
    int dbpp;
    sgfx_plat_display_mode(&w, &h, &dbpp);
  }
  memset(desc, 0, sizeof(*desc));
  desc->dwSize = sizeof(*desc);
  desc->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_REFRESHRATE;
  desc->dwWidth = (DWORD)w;
  desc->dwHeight = (DWORD)h;
  sgfx_format_default(&f, bpp);
  desc->lPitch = (LONG)(((long)w * sgfx_bytes_pp(&f) + 3) & ~3L);
  desc->dwRefreshRate = 60;
  dd_pf_from_format(&desc->ddpfPixelFormat, &f);
  return DD_OK;
}

/* softgfx has no FourCC formats. */
static HRESULT do_get_fourcc(dd_object *dd, LPDWORD num, LPDWORD codes) {
  (void)dd;
  (void)codes;
  if (!num)
    return DDERR_INVALIDPARAMS;
  *num = 0;
  return DD_OK;
}

/* Gives the primary surface. */
static HRESULT do_get_gdi_surface(dd_object *dd, LPDIRECTDRAWSURFACE FAR *out) {
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!dd->primary)
    return DDERR_NOTFOUND;
  dd->primary->iface1.lpVtbl->AddRef(&dd->primary->iface1);
  *out = &dd->primary->iface1;
  return DD_OK;
}

/* Gives 60 Hz. */
static HRESULT do_get_monitor_frequency(dd_object *dd, LPDWORD hz) {
  (void)dd;
  if (!hz)
    return DDERR_INVALIDPARAMS;
  *hz = 60;
  return DD_OK;
}

/* softgfx cannot read the scan line. */
static HRESULT do_get_scan_line(dd_object *dd, LPDWORD line) {
  (void)dd;
  if (line)
    *line = 0;
  return DDERR_UNSUPPORTED;
}

/* Gives FALSE: softgfx does not know the vertical blank status. */
static HRESULT do_get_vblank_status(dd_object *dd, LPBOOL in_vb) {
  (void)dd;
  if (!in_vb)
    return DDERR_INVALIDPARAMS;
  *in_vb = FALSE;
  return DD_OK;
}

/* The object is made by DirectDrawCreate: gives
 * DDERR_ALREADYINITIALIZED. */
static HRESULT do_initialize(dd_object *dd, GUID FAR *guid) {
  (void)dd;
  (void)guid;
  return DDERR_ALREADYINITIALIZED;
}

/* Sets the display mode of the start again. */
static HRESULT do_restore_display_mode(dd_object *dd) {
  if (dd->mode_set && dd->hwnd)
    sgfx_plat_restore_mode((sgfx_hwnd)dd->hwnd);
  dd->mode_set = 0;
  return DD_OK;
}

/* Sets the window and the cooperative level. */
static HRESULT do_set_cooperative_level(dd_object *dd, HWND hwnd, DWORD flags) {
  if ((flags & DDSCL_EXCLUSIVE) && !(flags & DDSCL_FULLSCREEN))
    return DDERR_INVALIDPARAMS;
  if ((flags & DDSCL_EXCLUSIVE) && !hwnd)
    return DDERR_INVALIDPARAMS;
  if (!(flags & (DDSCL_NORMAL | DDSCL_EXCLUSIVE | DDSCL_SETFOCUSWINDOW | DDSCL_SETDEVICEWINDOW)))
    return DDERR_INVALIDPARAMS;
  dd->hwnd = hwnd;
  dd->coop = flags;
  return DD_OK;
}

/* Waits for the vertical blank. */
static HRESULT do_wait_vblank(dd_object *dd, DWORD flags, HANDLE event) {
  (void)dd;
  (void)event;
  if (flags & DDWAITVB_BLOCKBEGINEVENT)
    return DDERR_UNSUPPORTED;
  sgfx_plat_wait_vblank();
  return DD_OK;
}

/* The IDirectDraw methods. Each one calls the shared method. */

/* IDirectDraw::QueryInterface. */
static HRESULT STDMETHODCALLTYPE dd1_QueryInterface(IDirectDraw FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  return query(DD1(This), riid, ppv);
}
/* IDirectDraw::AddRef. */
static ULONG STDMETHODCALLTYPE dd1_AddRef(IDirectDraw FAR *This) {
  return ++DD1(This)->ref;
}
/* IDirectDraw::Release. */
static ULONG STDMETHODCALLTYPE dd1_Release(IDirectDraw FAR *This) {
  return release(DD1(This));
}
/* IDirectDraw::Compact. */
static HRESULT STDMETHODCALLTYPE dd1_Compact(IDirectDraw FAR *This) {
  return do_compact(DD1(This));
}
/* IDirectDraw::CreateClipper. */
static HRESULT STDMETHODCALLTYPE dd1_CreateClipper(IDirectDraw FAR *This, DWORD f,
                                                   LPDIRECTDRAWCLIPPER FAR *o, IUnknown FAR *u) {
  return do_create_clipper(DD1(This), f, o, u);
}
/* IDirectDraw::CreatePalette. */
static HRESULT STDMETHODCALLTYPE dd1_CreatePalette(IDirectDraw FAR *This, DWORD f, LPPALETTEENTRY e,
                                                   LPDIRECTDRAWPALETTE FAR *o, IUnknown FAR *u) {
  return do_create_palette(DD1(This), f, e, o, u);
}
/* IDirectDraw::CreateSurface. */
static HRESULT STDMETHODCALLTYPE dd1_CreateSurface(IDirectDraw FAR *This, LPDDSURFACEDESC d,
                                                   LPDIRECTDRAWSURFACE FAR *o, IUnknown FAR *u) {
  return do_create_surface(DD1(This), d, o, u);
}
/* IDirectDraw::DuplicateSurface. */
static HRESULT STDMETHODCALLTYPE dd1_DuplicateSurface(IDirectDraw FAR *This, LPDIRECTDRAWSURFACE s,
                                                      LPDIRECTDRAWSURFACE FAR *o) {
  return do_duplicate_surface(DD1(This), s, o);
}
/* IDirectDraw::EnumDisplayModes. */
static HRESULT STDMETHODCALLTYPE dd1_EnumDisplayModes(IDirectDraw FAR *This, DWORD f,
                                                      LPDDSURFACEDESC d, LPVOID c,
                                                      LPDDENUMMODESCALLBACK cb) {
  return do_enum_display_modes(DD1(This), f, d, c, cb);
}
/* IDirectDraw::EnumSurfaces. */
static HRESULT STDMETHODCALLTYPE dd1_EnumSurfaces(IDirectDraw FAR *This, DWORD f, LPDDSURFACEDESC d,
                                                  LPVOID c, LPDDENUMSURFACESCALLBACK cb) {
  return do_enum_surfaces(DD1(This), f, d, c, cb);
}
/* IDirectDraw::FlipToGDISurface. */
static HRESULT STDMETHODCALLTYPE dd1_FlipToGDISurface(IDirectDraw FAR *This) {
  return do_flip_to_gdi(DD1(This));
}
/* IDirectDraw::GetCaps. */
static HRESULT STDMETHODCALLTYPE dd1_GetCaps(IDirectDraw FAR *This, LPDDCAPS a, LPDDCAPS b) {
  return do_get_caps(DD1(This), a, b);
}
/* IDirectDraw::GetDisplayMode. */
static HRESULT STDMETHODCALLTYPE dd1_GetDisplayMode(IDirectDraw FAR *This, LPDDSURFACEDESC d) {
  return do_get_display_mode(DD1(This), d);
}
/* IDirectDraw::GetFourCCCodes. */
static HRESULT STDMETHODCALLTYPE dd1_GetFourCCCodes(IDirectDraw FAR *This, LPDWORD n, LPDWORD c) {
  return do_get_fourcc(DD1(This), n, c);
}
/* IDirectDraw::GetGDISurface. */
static HRESULT STDMETHODCALLTYPE dd1_GetGDISurface(IDirectDraw FAR *This,
                                                   LPDIRECTDRAWSURFACE FAR *o) {
  return do_get_gdi_surface(DD1(This), o);
}
/* IDirectDraw::GetMonitorFrequency. */
static HRESULT STDMETHODCALLTYPE dd1_GetMonitorFrequency(IDirectDraw FAR *This, LPDWORD hz) {
  return do_get_monitor_frequency(DD1(This), hz);
}
/* IDirectDraw::GetScanLine. */
static HRESULT STDMETHODCALLTYPE dd1_GetScanLine(IDirectDraw FAR *This, LPDWORD l) {
  return do_get_scan_line(DD1(This), l);
}
/* IDirectDraw::GetVerticalBlankStatus. */
static HRESULT STDMETHODCALLTYPE dd1_GetVerticalBlankStatus(IDirectDraw FAR *This, LPBOOL b) {
  return do_get_vblank_status(DD1(This), b);
}
/* IDirectDraw::Initialize. */
static HRESULT STDMETHODCALLTYPE dd1_Initialize(IDirectDraw FAR *This, GUID FAR *g) {
  return do_initialize(DD1(This), g);
}
/* IDirectDraw::RestoreDisplayMode. */
static HRESULT STDMETHODCALLTYPE dd1_RestoreDisplayMode(IDirectDraw FAR *This) {
  return do_restore_display_mode(DD1(This));
}
/* IDirectDraw::SetCooperativeLevel. */
static HRESULT STDMETHODCALLTYPE dd1_SetCooperativeLevel(IDirectDraw FAR *This, HWND h, DWORD f) {
  return do_set_cooperative_level(DD1(This), h, f);
}
/* IDirectDraw::SetDisplayMode: width, height and bits. */
static HRESULT STDMETHODCALLTYPE dd1_SetDisplayMode(IDirectDraw FAR *This, DWORD w, DWORD h,
                                                    DWORD bpp) {
  return set_mode(DD1(This), w, h, bpp);
}
/* IDirectDraw::WaitForVerticalBlank. */
static HRESULT STDMETHODCALLTYPE dd1_WaitForVerticalBlank(IDirectDraw FAR *This, DWORD f, HANDLE e) {
  return do_wait_vblank(DD1(This), f, e);
}

static const IDirectDrawVtbl dd1_vtbl = {
    dd1_QueryInterface,      dd1_AddRef,          dd1_Release,
    dd1_Compact,             dd1_CreateClipper,   dd1_CreatePalette,
    dd1_CreateSurface,       dd1_DuplicateSurface, dd1_EnumDisplayModes,
    dd1_EnumSurfaces,        dd1_FlipToGDISurface, dd1_GetCaps,
    dd1_GetDisplayMode,      dd1_GetFourCCCodes,  dd1_GetGDISurface,
    dd1_GetMonitorFrequency, dd1_GetScanLine,     dd1_GetVerticalBlankStatus,
    dd1_Initialize,          dd1_RestoreDisplayMode, dd1_SetCooperativeLevel,
    dd1_SetDisplayMode,      dd1_WaitForVerticalBlank,
};

/* The IDirectDraw2 methods. */

/* IDirectDraw2::QueryInterface. */
static HRESULT STDMETHODCALLTYPE dd2_QueryInterface(IDirectDraw2 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  return query(DD2(This), riid, ppv);
}
/* IDirectDraw2::AddRef. */
static ULONG STDMETHODCALLTYPE dd2_AddRef(IDirectDraw2 FAR *This) {
  return ++DD2(This)->ref;
}
/* IDirectDraw2::Release. */
static ULONG STDMETHODCALLTYPE dd2_Release(IDirectDraw2 FAR *This) {
  return release(DD2(This));
}
/* IDirectDraw2::Compact. */
static HRESULT STDMETHODCALLTYPE dd2_Compact(IDirectDraw2 FAR *This) {
  return do_compact(DD2(This));
}
/* IDirectDraw2::CreateClipper. */
static HRESULT STDMETHODCALLTYPE dd2_CreateClipper(IDirectDraw2 FAR *This, DWORD f,
                                                   LPDIRECTDRAWCLIPPER FAR *o, IUnknown FAR *u) {
  return do_create_clipper(DD2(This), f, o, u);
}
/* IDirectDraw2::CreatePalette. */
static HRESULT STDMETHODCALLTYPE dd2_CreatePalette(IDirectDraw2 FAR *This, DWORD f,
                                                   LPPALETTEENTRY e, LPDIRECTDRAWPALETTE FAR *o,
                                                   IUnknown FAR *u) {
  return do_create_palette(DD2(This), f, e, o, u);
}
/* IDirectDraw2::CreateSurface. */
static HRESULT STDMETHODCALLTYPE dd2_CreateSurface(IDirectDraw2 FAR *This, LPDDSURFACEDESC d,
                                                   LPDIRECTDRAWSURFACE FAR *o, IUnknown FAR *u) {
  return do_create_surface(DD2(This), d, o, u);
}
/* IDirectDraw2::DuplicateSurface. */
static HRESULT STDMETHODCALLTYPE dd2_DuplicateSurface(IDirectDraw2 FAR *This,
                                                      LPDIRECTDRAWSURFACE s,
                                                      LPDIRECTDRAWSURFACE FAR *o) {
  return do_duplicate_surface(DD2(This), s, o);
}
/* IDirectDraw2::EnumDisplayModes. */
static HRESULT STDMETHODCALLTYPE dd2_EnumDisplayModes(IDirectDraw2 FAR *This, DWORD f,
                                                      LPDDSURFACEDESC d, LPVOID c,
                                                      LPDDENUMMODESCALLBACK cb) {
  return do_enum_display_modes(DD2(This), f, d, c, cb);
}
/* IDirectDraw2::EnumSurfaces. */
static HRESULT STDMETHODCALLTYPE dd2_EnumSurfaces(IDirectDraw2 FAR *This, DWORD f,
                                                  LPDDSURFACEDESC d, LPVOID c,
                                                  LPDDENUMSURFACESCALLBACK cb) {
  return do_enum_surfaces(DD2(This), f, d, c, cb);
}
/* IDirectDraw2::FlipToGDISurface. */
static HRESULT STDMETHODCALLTYPE dd2_FlipToGDISurface(IDirectDraw2 FAR *This) {
  return do_flip_to_gdi(DD2(This));
}
/* IDirectDraw2::GetCaps. */
static HRESULT STDMETHODCALLTYPE dd2_GetCaps(IDirectDraw2 FAR *This, LPDDCAPS a, LPDDCAPS b) {
  return do_get_caps(DD2(This), a, b);
}
/* IDirectDraw2::GetDisplayMode. */
static HRESULT STDMETHODCALLTYPE dd2_GetDisplayMode(IDirectDraw2 FAR *This, LPDDSURFACEDESC d) {
  return do_get_display_mode(DD2(This), d);
}
/* IDirectDraw2::GetFourCCCodes. */
static HRESULT STDMETHODCALLTYPE dd2_GetFourCCCodes(IDirectDraw2 FAR *This, LPDWORD n, LPDWORD c) {
  return do_get_fourcc(DD2(This), n, c);
}
/* IDirectDraw2::GetGDISurface. */
static HRESULT STDMETHODCALLTYPE dd2_GetGDISurface(IDirectDraw2 FAR *This,
                                                   LPDIRECTDRAWSURFACE FAR *o) {
  return do_get_gdi_surface(DD2(This), o);
}
/* IDirectDraw2::GetMonitorFrequency. */
static HRESULT STDMETHODCALLTYPE dd2_GetMonitorFrequency(IDirectDraw2 FAR *This, LPDWORD hz) {
  return do_get_monitor_frequency(DD2(This), hz);
}
/* IDirectDraw2::GetScanLine. */
static HRESULT STDMETHODCALLTYPE dd2_GetScanLine(IDirectDraw2 FAR *This, LPDWORD l) {
  return do_get_scan_line(DD2(This), l);
}
/* IDirectDraw2::GetVerticalBlankStatus. */
static HRESULT STDMETHODCALLTYPE dd2_GetVerticalBlankStatus(IDirectDraw2 FAR *This, LPBOOL b) {
  return do_get_vblank_status(DD2(This), b);
}
/* IDirectDraw2::Initialize. */
static HRESULT STDMETHODCALLTYPE dd2_Initialize(IDirectDraw2 FAR *This, GUID FAR *g) {
  return do_initialize(DD2(This), g);
}
/* IDirectDraw2::RestoreDisplayMode. */
static HRESULT STDMETHODCALLTYPE dd2_RestoreDisplayMode(IDirectDraw2 FAR *This) {
  return do_restore_display_mode(DD2(This));
}
/* IDirectDraw2::SetCooperativeLevel. */
static HRESULT STDMETHODCALLTYPE dd2_SetCooperativeLevel(IDirectDraw2 FAR *This, HWND h, DWORD f) {
  return do_set_cooperative_level(DD2(This), h, f);
}
/* IDirectDraw2::SetDisplayMode: width, height, bits, refresh rate and
 * flags. softgfx ignores the refresh rate. */
static HRESULT STDMETHODCALLTYPE dd2_SetDisplayMode(IDirectDraw2 FAR *This, DWORD w, DWORD h,
                                                    DWORD bpp, DWORD rate, DWORD flags) {
  (void)rate;
  (void)flags;
  return set_mode(DD2(This), w, h, bpp);
}
/* IDirectDraw2::WaitForVerticalBlank. */
static HRESULT STDMETHODCALLTYPE dd2_WaitForVerticalBlank(IDirectDraw2 FAR *This, DWORD f,
                                                          HANDLE e) {
  return do_wait_vblank(DD2(This), f, e);
}
/* IDirectDraw2::GetAvailableVidMem: gives the 4 MiB of softgfx. */
static HRESULT STDMETHODCALLTYPE dd2_GetAvailableVidMem(IDirectDraw2 FAR *This, LPDDSCAPS caps,
                                                        LPDWORD total, LPDWORD free_mem) {
  (void)This;
  (void)caps;
  if (total)
    *total = DD_VIDMEM;
  if (free_mem)
    *free_mem = DD_VIDMEM;
  return DD_OK;
}

static const IDirectDraw2Vtbl dd2_vtbl = {
    dd2_QueryInterface,      dd2_AddRef,            dd2_Release,
    dd2_Compact,             dd2_CreateClipper,     dd2_CreatePalette,
    dd2_CreateSurface,       dd2_DuplicateSurface,  dd2_EnumDisplayModes,
    dd2_EnumSurfaces,        dd2_FlipToGDISurface,  dd2_GetCaps,
    dd2_GetDisplayMode,      dd2_GetFourCCCodes,    dd2_GetGDISurface,
    dd2_GetMonitorFrequency, dd2_GetScanLine,       dd2_GetVerticalBlankStatus,
    dd2_Initialize,          dd2_RestoreDisplayMode, dd2_SetCooperativeLevel,
    dd2_SetDisplayMode,      dd2_WaitForVerticalBlank, dd2_GetAvailableVidMem,
};

/* Makes a DirectDraw object for the display. lpGUID can be NULL or one
 * of the values 1 and 2 (DDCREATE_HARDWAREONLY and
 * DDCREATE_EMULATIONONLY). */
HRESULT WINAPI DirectDrawCreate(GUID FAR *lpGUID, LPDIRECTDRAW FAR *lplpDD, IUnknown FAR *pUnkOuter) {
  dd_object *dd;
  int w, h, bpp;
  if (!lplpDD)
    return DDERR_INVALIDPARAMS;
  *lplpDD = NULL;
  if (pUnkOuter)
    return CLASS_E_NOAGGREGATION;
  if (lpGUID && (unsigned long)(uintptr_t)lpGUID > 2)
    return DDERR_INVALIDDIRECTDRAWGUID;
  dd = (dd_object *)calloc(1, sizeof(*dd));
  if (!dd)
    return DDERR_OUTOFMEMORY;
  dd->iface1.lpVtbl = (void *)&dd1_vtbl; /* const in some headers only */
  dd->iface2.lpVtbl = (void *)&dd2_vtbl; /* const in some headers only */
  dd->ref = 1;
  sgfx_halftone_palette(dd->default_pal);
  sgfx_plat_display_mode(&w, &h, &bpp);
  dd->mode_w = w;
  dd->mode_h = h;
  /* The surfaces of the desktop mode: 8 bits on Win16 (a surface is at
   * most 64 KiB there), else the bits of the display. */
#if SGFX_MAX_BITMAP == 65535L
  dd->mode_bpp = 8;
#else
  dd->mode_bpp = bpp == 8 || bpp == 16 || bpp == 24 || bpp == 32 ? bpp : 32;
#endif
  *lplpDD = &dd->iface1;
  return DD_OK;
}

/* Calls lpCallback for the one display of softgfx. */
HRESULT WINAPI DirectDrawEnumerateA(LPDDENUMCALLBACKA lpCallback, LPVOID lpContext) {
  static char desc[] = "softgfx display";
  static char name[] = "display";
  if (!lpCallback)
    return DDERR_INVALIDPARAMS;
  lpCallback(NULL, desc, name, lpContext);
  return DD_OK;
}
