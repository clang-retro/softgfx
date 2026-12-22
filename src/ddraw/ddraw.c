/* ddraw.c - DirectDrawCreate, DirectDrawCreateEx and the IDirectDraw
 * interfaces (1, 2, 4 and 7) of softgfx.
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
#define DD4(p) ((dd_object *)(void *)((char *)(p) - offsetof(dd_object, iface4)))
#define DD7(p) ((dd_object *)(void *)((char *)(p) - offsetof(dd_object, iface7)))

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

/* Gives the object for IUnknown and IDirectDraw 1, 2, 4 and 7. */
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
  if (dd_guid_equal(g, &IID_IDirectDraw4)) {
    dd->ref++;
    *ppv = &dd->iface4;
    return DD_OK;
  }
  if (dd_guid_equal(g, &IID_IDirectDraw7)) {
    dd->ref++;
    *ppv = &dd->iface7;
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
  dd_surfaces_orphan(dd);
  if (dd->mode_set && dd->hwnd)
    sgfx_plat_restore_mode((sgfx_hwnd)dd->hwnd);
  free(dd);
  return 0;
}

/* Data for the callback of EnumDisplayModes. cb2 is the callback of
 * versions 4 and 7, or NULL. */
typedef struct enum_ctx {
  const DDSURFACEDESC *filter;
  LPDDENUMMODESCALLBACK cb;
  LPDDENUMMODESCALLBACK2 cb2;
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
  if (e->cb2) {
    DDSURFACEDESC2 d2;
    dd_desc2_from_desc1(&d2, &d, 0);
    return e->cb2(&d2, e->user) != DDENUMRET_CANCEL;
  }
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
  c.dwCKeyCaps = DDCKEYCAPS_SRCBLT | DDCKEYCAPS_SRCBLTCLRSPACE | DDCKEYCAPS_DESTBLT |
                 DDCKEYCAPS_DESTBLTCLRSPACE;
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

/* Makes a surface that uses the memory of an other surface. */
static HRESULT do_duplicate_surface(dd_object *dd, LPDIRECTDRAWSURFACE s,
                                    LPDIRECTDRAWSURFACE FAR *out) {
  dd_surface *src = DD_SURF(s), *n = NULL;
  HRESULT hr;
  (void)dd;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!src)
    return DDERR_INVALIDPARAMS;
  hr = dd_surface_duplicate(src, &n);
  if (n)
    *out = &n->iface1;
  return hr;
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
  e.cb2 = NULL;
  e.user = ctx;
  sgfx_plat_enum_modes(enum_one, &e);
  return DD_OK;
}

/* The callback of a version 1 or 2 EnumSurfaces. */
typedef struct enum_surf1 {
  LPDDENUMSURFACESCALLBACK cb;
  LPVOID user;
} enum_surf1;

/* Gives one surface to a version 1 or 2 callback. */
static HRESULT enum_surf_one1(void *ctx, dd_surface *s, DDSURFACEDESC2 *d2) {
  enum_surf1 *e = (enum_surf1 *)ctx;
  DDSURFACEDESC d1;
  dd_desc1_from_desc2(&d1, d2);
  return e->cb(&s->iface1, &d1, e->user);
}

/* Lists the surfaces of the object (version 1 and 2). */
static HRESULT do_enum_surfaces(dd_object *dd, DWORD flags, LPDDSURFACEDESC desc, LPVOID ctx,
                                LPDDENUMSURFACESCALLBACK cb) {
  enum_surf1 e;
  DDSURFACEDESC2 f;
  if (!cb || (desc && desc->dwSize < sizeof(DDSURFACEDESC)))
    return DDERR_INVALIDPARAMS;
  e.cb = cb;
  e.user = ctx;
  if (desc)
    dd_desc2_from_desc1(&f, desc, 0);
  return dd_enum_surfaces(dd, flags, desc ? &f : NULL, enum_surf_one1, &e);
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

/* softgfx has no beam to read. It makes a scan line from the time, as
 * for a display of 60 Hz with a vertical blank of 1/16 of a frame.
 * Gives the line in *line and 1 when the line is in the vertical
 * blank. */
static int scan_line_now(const dd_object *dd, DWORD *line) {
  int h = dd->mode_h > 0 ? dd->mode_h : 480;
  long total = (long)h + h / 15;
  unsigned long phase = (sgfx_plat_ticks() * 60UL) % 1000UL; /* 0 to 999 in a frame */
  long l = (long)(phase * (unsigned long)total / 1000UL);
  *line = (DWORD)l;
  return l >= h;
}

/* Gives the current scan line, or DDERR_VERTICALBLANKINPROGRESS. */
static HRESULT do_get_scan_line(dd_object *dd, LPDWORD line) {
  DWORD l;
  if (!line)
    return DDERR_INVALIDPARAMS;
  if (scan_line_now(dd, &l)) {
    *line = 0;
    return DDERR_VERTICALBLANKINPROGRESS;
  }
  *line = l;
  return DD_OK;
}

/* Gives TRUE when the scan line of GetScanLine is in the vertical
 * blank. */
static HRESULT do_get_vblank_status(dd_object *dd, LPBOOL in_vb) {
  DWORD l;
  if (!in_vb)
    return DDERR_INVALIDPARAMS;
  *in_vb = scan_line_now(dd, &l) ? TRUE : FALSE;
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
  sgfx_idle();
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

/* ---- IDirectDraw4 and IDirectDraw7 (DirectX 6 and 7) ---- */

/* Makes a surface from a DirectX 6 description. */
static HRESULT do_create_surface2(dd_object *dd, LPDDSURFACEDESC2 desc, dd_surface **out,
                                  IUnknown FAR *outer) {
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return dd_surface_create2(dd, desc, out);
}

/* Calls cb for each display mode, with DirectX 6 descriptions. */
static HRESULT do_enum_display_modes2(DWORD flags, LPDDSURFACEDESC2 filter, LPVOID ctx,
                                      LPDDENUMMODESCALLBACK2 cb) {
  enum_ctx e;
  DDSURFACEDESC f1;
  (void)flags;
  if (!cb)
    return DDERR_INVALIDPARAMS;
  if (filter)
    dd_desc1_from_desc2(&f1, filter);
  e.filter = filter ? &f1 : NULL;
  e.cb = NULL;
  e.cb2 = cb;
  e.user = ctx;
  sgfx_plat_enum_modes(enum_one, &e);
  return DD_OK;
}

/* Gives the display mode as a DirectX 6 description. */
static HRESULT do_get_display_mode2(dd_object *dd, LPDDSURFACEDESC2 desc) {
  DDSURFACEDESC d1;
  HRESULT hr;
  if (!desc || desc->dwSize < sizeof(DDSURFACEDESC2))
    return DDERR_INVALIDPARAMS;
  memset(&d1, 0, sizeof(d1));
  d1.dwSize = sizeof(d1);
  hr = do_get_display_mode(dd, &d1);
  if (SUCCEEDED(hr))
    dd_desc2_from_desc1(desc, &d1, 0);
  return hr;
}

/* Gives the primary surface (as a surface object). */
static HRESULT do_get_gdi_surface2(dd_object *dd, dd_surface **out) {
  LPDIRECTDRAWSURFACE s = NULL;
  HRESULT hr = do_get_gdi_surface(dd, &s);
  *out = s ? dd_surf(s) : NULL;
  return hr;
}

/* Gives the 4 MiB of softgfx. */
static HRESULT do_get_vidmem(LPDWORD total, LPDWORD free_mem) {
  if (total)
    *total = DD_VIDMEM;
  if (free_mem)
    *free_mem = DD_VIDMEM;
  return DD_OK;
}

/* Fills the fields that DDDEVICEIDENTIFIER and DDDEVICEIDENTIFIER2
 * share: the driver name, the description and the GUID. */
static void fill_identifier(char *driver, char *description, LARGE_INTEGER *version,
                            GUID *guid) {
  /* The GUID of the softgfx display device. */
  static const GUID id = {0x73676678, 0x6464, 0x7277, {0x73, 0x6F, 0x66, 0x74, 0x67, 0x66, 0x78, 0x31}};
  strcpy(driver, "softgfx");
  strcpy(description, "softgfx display");
  /* The version is 0: the field names of LARGE_INTEGER are not the same
   * on all systems. */
  memset(version, 0, sizeof(*version));
  *guid = id;
}

/* The functions of the tables of versions 4 and 7. I is the interface
 * type, S is the surface pointer type, SM is the field of the surface
 * interface in dd_surface and CB is the type of the EnumSurfaces
 * callback. */
#define DD_NEW_THUNKS(V, I, S, SM, CB)                                                             \
  /* Gives an interface of the object. */                                                          \
  static HRESULT STDMETHODCALLTYPE dd##V##_QueryInterface(I FAR *This, REFIID riid,                \
                                                          LPVOID FAR *ppv) {                       \
    return query(DD##V(This), riid, ppv);                                                          \
  }                                                                                                \
  /* Adds a reference to the object. */                                                            \
  static ULONG STDMETHODCALLTYPE dd##V##_AddRef(I FAR *This) {                                     \
    return ++DD##V(This)->ref;                                                                     \
  }                                                                                                \
  /* Removes a reference from the object. */                                                       \
  static ULONG STDMETHODCALLTYPE dd##V##_Release(I FAR *This) {                                    \
    return release(DD##V(This));                                                                   \
  }                                                                                                \
  /* Compacts the video memory. */                                                                 \
  static HRESULT STDMETHODCALLTYPE dd##V##_Compact(I FAR *This) {                                  \
    return do_compact(DD##V(This));                                                                \
  }                                                                                                \
  /* Makes a clipper. */                                                                           \
  static HRESULT STDMETHODCALLTYPE dd##V##_CreateClipper(I FAR *This, DWORD f,                     \
                                                         LPDIRECTDRAWCLIPPER FAR *o,               \
                                                         IUnknown FAR *u) {                        \
    return do_create_clipper(DD##V(This), f, o, u);                                                \
  }                                                                                                \
  /* Makes a palette. */                                                                           \
  static HRESULT STDMETHODCALLTYPE dd##V##_CreatePalette(I FAR *This, DWORD f, LPPALETTEENTRY e,   \
                                                         LPDIRECTDRAWPALETTE FAR *o,               \
                                                         IUnknown FAR *u) {                        \
    return do_create_palette(DD##V(This), f, e, o, u);                                             \
  }                                                                                                \
  /* Makes a surface. */                                                                           \
  static HRESULT STDMETHODCALLTYPE dd##V##_CreateSurface(I FAR *This, LPDDSURFACEDESC2 d,          \
                                                         S FAR *o, IUnknown FAR *u) {              \
    dd_surface *s = NULL;                                                                          \
    HRESULT hr;                                                                                    \
    if (!o)                                                                                        \
      return DDERR_INVALIDPARAMS;                                                                  \
    hr = do_create_surface2(DD##V(This), d, &s, u);                                                \
    *o = s ? &s->SM : NULL;                                                                        \
    return hr;                                                                                     \
  }                                                                                                \
  /* Makes a surface that uses the memory of an other surface. */                                  \
  static HRESULT STDMETHODCALLTYPE dd##V##_DuplicateSurface(I FAR *This, S s, S FAR *o) {          \
    dd_surface *src = dd_surf(s), *n = NULL;                                                       \
    HRESULT hr;                                                                                    \
    (void)This;                                                                                    \
    if (!o || !src)                                                                                \
      return DDERR_INVALIDPARAMS;                                                                  \
    hr = dd_surface_duplicate(src, &n);                                                            \
    *o = n ? &n->SM : NULL;                                                                        \
    return hr;                                                                                     \
  }                                                                                                \
  /* Calls cb for each display mode. */                                                            \
  static HRESULT STDMETHODCALLTYPE dd##V##_EnumDisplayModes(I FAR *This, DWORD f,                  \
                                                            LPDDSURFACEDESC2 d, LPVOID c,          \
                                                            LPDDENUMMODESCALLBACK2 cb) {           \
    (void)This;                                                                                    \
    return do_enum_display_modes2(f, d, c, cb);                                                    \
  }                                                                                                \
  /* Gives one surface to the callback of the program. */                                          \
  static HRESULT enum_surf_one##V(void *ctx, dd_surface *s, DDSURFACEDESC2 *d) {                   \
    enum_surf##V *e = (enum_surf##V *)ctx;                                                         \
    return e->cb(&s->SM, d, e->user);                                                              \
  }                                                                                                \
  /* Lists the surfaces of the object. */                                                          \
  static HRESULT STDMETHODCALLTYPE dd##V##_EnumSurfaces(I FAR *This, DWORD f, LPDDSURFACEDESC2 d, \
                                                        LPVOID c, CB cb) {                         \
    enum_surf##V e;                                                                                \
    if (!cb || (d && d->dwSize < sizeof(DDSURFACEDESC2)))                                          \
      return DDERR_INVALIDPARAMS;                                                                  \
    e.cb = cb;                                                                                     \
    e.user = c;                                                                                    \
    return dd_enum_surfaces(DD##V(This), f, d, enum_surf_one##V, &e);                              \
  }                                                                                                \
  /* Makes the GDI surface the primary surface. */                                                 \
  static HRESULT STDMETHODCALLTYPE dd##V##_FlipToGDISurface(I FAR *This) {                         \
    return do_flip_to_gdi(DD##V(This));                                                            \
  }                                                                                                \
  /* Gives the capabilities. */                                                                    \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetCaps(I FAR *This, LPDDCAPS a, LPDDCAPS b) {          \
    return do_get_caps(DD##V(This), a, b);                                                         \
  }                                                                                                \
  /* Gives the display mode. */                                                                    \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetDisplayMode(I FAR *This, LPDDSURFACEDESC2 d) {       \
    return do_get_display_mode2(DD##V(This), d);                                                   \
  }                                                                                                \
  /* Gives the FourCC codes. */                                                                    \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetFourCCCodes(I FAR *This, LPDWORD n, LPDWORD c) {     \
    return do_get_fourcc(DD##V(This), n, c);                                                       \
  }                                                                                                \
  /* Gives the primary surface. */                                                                 \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetGDISurface(I FAR *This, S FAR *o) {                  \
    dd_surface *s = NULL;                                                                          \
    HRESULT hr;                                                                                    \
    if (!o)                                                                                        \
      return DDERR_INVALIDPARAMS;                                                                  \
    hr = do_get_gdi_surface2(DD##V(This), &s);                                                     \
    *o = s ? &s->SM : NULL;                                                                        \
    return hr;                                                                                     \
  }                                                                                                \
  /* Gives the refresh rate. */                                                                    \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetMonitorFrequency(I FAR *This, LPDWORD hz) {          \
    return do_get_monitor_frequency(DD##V(This), hz);                                              \
  }                                                                                                \
  /* Gives the scan line. */                                                                       \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetScanLine(I FAR *This, LPDWORD l) {                   \
    return do_get_scan_line(DD##V(This), l);                                                       \
  }                                                                                                \
  /* Gives the vertical blank status. */                                                           \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetVerticalBlankStatus(I FAR *This, LPBOOL b) {         \
    return do_get_vblank_status(DD##V(This), b);                                                   \
  }                                                                                                \
  /* Initializes the object. */                                                                    \
  static HRESULT STDMETHODCALLTYPE dd##V##_Initialize(I FAR *This, GUID FAR *g) {                  \
    return do_initialize(DD##V(This), g);                                                          \
  }                                                                                                \
  /* Sets the display mode of the start again. */                                                  \
  static HRESULT STDMETHODCALLTYPE dd##V##_RestoreDisplayMode(I FAR *This) {                       \
    return do_restore_display_mode(DD##V(This));                                                   \
  }                                                                                                \
  /* Sets the window and the cooperative level. */                                                 \
  static HRESULT STDMETHODCALLTYPE dd##V##_SetCooperativeLevel(I FAR *This, HWND h, DWORD f) {     \
    return do_set_cooperative_level(DD##V(This), h, f);                                            \
  }                                                                                                \
  /* Sets the display mode. softgfx ignores the refresh rate. */                                   \
  static HRESULT STDMETHODCALLTYPE dd##V##_SetDisplayMode(I FAR *This, DWORD w, DWORD h,           \
                                                          DWORD bpp, DWORD rate, DWORD f) {        \
    (void)rate;                                                                                    \
    (void)f;                                                                                       \
    return set_mode(DD##V(This), w, h, bpp);                                                       \
  }                                                                                                \
  /* Waits for the vertical blank. */                                                              \
  static HRESULT STDMETHODCALLTYPE dd##V##_WaitForVerticalBlank(I FAR *This, DWORD f, HANDLE e) {  \
    return do_wait_vblank(DD##V(This), f, e);                                                      \
  }                                                                                                \
  /* Gives the video memory. */                                                                    \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetAvailableVidMem(I FAR *This, LPDDSCAPS2 c,           \
                                                              LPDWORD t, LPDWORD f) {              \
    (void)This;                                                                                    \
    (void)c;                                                                                       \
    return do_get_vidmem(t, f);                                                                    \
  }                                                                                                \
  /* softgfx surfaces have no device contexts. */                                                  \
  static HRESULT STDMETHODCALLTYPE dd##V##_GetSurfaceFromDC(I FAR *This, HDC h, S FAR *o) {        \
    (void)This;                                                                                    \
    (void)h;                                                                                       \
    if (!o)                                                                                        \
      return DDERR_INVALIDPARAMS;                                                                  \
    *o = NULL;                                                                                     \
    return DDERR_NOTFOUND;                                                                         \
  }                                                                                                \
  /* Gives DD_OK: surfaces in system memory are never lost. */                                     \
  static HRESULT STDMETHODCALLTYPE dd##V##_RestoreAllSurfaces(I FAR *This) {                       \
    (void)This;                                                                                    \
    return DD_OK;                                                                                  \
  }                                                                                                \
  /* Gives DD_OK: the program can always use its surfaces. */                                      \
  static HRESULT STDMETHODCALLTYPE dd##V##_TestCooperativeLevel(I FAR *This) {                     \
    (void)This;                                                                                    \
    return DD_OK;                                                                                  \
  }

/* The table entries that versions 4 and 7 share. */
#define DD_NEW_ENTRIES(V)                                                                          \
  dd##V##_QueryInterface, dd##V##_AddRef, dd##V##_Release, dd##V##_Compact,                        \
      dd##V##_CreateClipper, dd##V##_CreatePalette, dd##V##_CreateSurface,                         \
      dd##V##_DuplicateSurface, dd##V##_EnumDisplayModes, dd##V##_EnumSurfaces,                    \
      dd##V##_FlipToGDISurface, dd##V##_GetCaps, dd##V##_GetDisplayMode, dd##V##_GetFourCCCodes,   \
      dd##V##_GetGDISurface, dd##V##_GetMonitorFrequency, dd##V##_GetScanLine,                     \
      dd##V##_GetVerticalBlankStatus, dd##V##_Initialize, dd##V##_RestoreDisplayMode,              \
      dd##V##_SetCooperativeLevel, dd##V##_SetDisplayMode, dd##V##_WaitForVerticalBlank,           \
      dd##V##_GetAvailableVidMem, dd##V##_GetSurfaceFromDC, dd##V##_RestoreAllSurfaces,            \
      dd##V##_TestCooperativeLevel

/* The callbacks of the EnumSurfaces of versions 4 and 7. */
typedef struct enum_surf4 {
  LPDDENUMSURFACESCALLBACK2 cb;
  LPVOID user;
} enum_surf4;
typedef struct enum_surf7 {
  LPDDENUMSURFACESCALLBACK7 cb;
  LPVOID user;
} enum_surf7;

DD_NEW_THUNKS(4, IDirectDraw4, LPDIRECTDRAWSURFACE4, iface4, LPDDENUMSURFACESCALLBACK2)
DD_NEW_THUNKS(7, IDirectDraw7, LPDIRECTDRAWSURFACE7, iface7, LPDDENUMSURFACESCALLBACK7)

/* IDirectDraw4::GetDeviceIdentifier: identifies the softgfx display. */
static HRESULT STDMETHODCALLTYPE dd4_GetDeviceIdentifier(IDirectDraw4 FAR *This,
                                                         LPDDDEVICEIDENTIFIER id, DWORD flags) {
  (void)This;
  (void)flags;
  if (!id)
    return DDERR_INVALIDPARAMS;
  memset(id, 0, sizeof(*id));
  fill_identifier(id->szDriver, id->szDescription, &id->liDriverVersion,
                  &id->guidDeviceIdentifier);
  return DD_OK;
}

/* IDirectDraw7::GetDeviceIdentifier: identifies the softgfx display. */
static HRESULT STDMETHODCALLTYPE dd7_GetDeviceIdentifier(IDirectDraw7 FAR *This,
                                                         LPDDDEVICEIDENTIFIER2 id, DWORD flags) {
  (void)This;
  (void)flags;
  if (!id)
    return DDERR_INVALIDPARAMS;
  memset(id, 0, sizeof(*id));
  fill_identifier(id->szDriver, id->szDescription, &id->liDriverVersion,
                  &id->guidDeviceIdentifier);
  return DD_OK;
}

/* IDirectDraw7::StartModeTest: softgfx does not need a mode test. Gives
 * DDERR_TESTFINISHED. */
static HRESULT STDMETHODCALLTYPE dd7_StartModeTest(IDirectDraw7 FAR *This, LPSIZE modes,
                                                   DWORD count, DWORD flags) {
  (void)This;
  (void)modes;
  (void)count;
  (void)flags;
  return DDERR_TESTFINISHED;
}

/* IDirectDraw7::EvaluateMode: gives DDERR_TESTFINISHED. */
static HRESULT STDMETHODCALLTYPE dd7_EvaluateMode(IDirectDraw7 FAR *This, DWORD flags,
                                                  DWORD FAR *timeout) {
  (void)This;
  (void)flags;
  if (timeout)
    *timeout = 0;
  return DDERR_TESTFINISHED;
}

static const IDirectDraw4Vtbl dd4_vtbl = {DD_NEW_ENTRIES(4), dd4_GetDeviceIdentifier};

static const IDirectDraw7Vtbl dd7_vtbl = {DD_NEW_ENTRIES(7), dd7_GetDeviceIdentifier,
                                          dd7_StartModeTest, dd7_EvaluateMode};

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
  dd->iface4.lpVtbl = (void *)&dd4_vtbl; /* const in some headers only */
  dd->iface7.lpVtbl = (void *)&dd7_vtbl; /* const in some headers only */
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

/* Makes a DirectDraw object and gives its IDirectDraw7 interface. */
HRESULT WINAPI DirectDrawCreateEx(GUID FAR *lpGuid, LPVOID FAR *lplpDD, REFIID iid,
                                  IUnknown FAR *pUnkOuter) {
  LPDIRECTDRAW dd = NULL;
  HRESULT hr;
  if (!lplpDD)
    return DDERR_INVALIDPARAMS;
  *lplpDD = NULL;
  if (!iid || !dd_guid_equal((const GUID *)iid, &IID_IDirectDraw7))
    return DDERR_INVALIDPARAMS;
  hr = DirectDrawCreate(lpGuid, &dd, pUnkOuter);
  if (FAILED(hr))
    return hr;
  hr = query(DD1(dd), iid, lplpDD);
  release(DD1(dd));
  return hr;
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
