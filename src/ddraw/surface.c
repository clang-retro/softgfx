/* surface.c - IDirectDrawSurface, 2 and 3 of softgfx.
 *
 * Each surface is in system memory. The primary surface is shown in the
 * window of the DirectDraw object (or on the screen on DOS) after each
 * change: Unlock, Blt, BltFast, Flip and a change of its palette.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "ddraw_int.h"

typedef IDirectDrawSurface3 SURF;

/* The interface tables. They are defined at the end of this file. */
static const IDirectDrawSurfaceVtbl surf1_vtbl;
static const IDirectDrawSurface2Vtbl surf2_vtbl;
static const IDirectDrawSurface3Vtbl surf3_vtbl;

/* Gives the surface of an interface pointer of any version, or NULL when
 * p is NULL or is not a softgfx surface. */
dd_surface *dd_surf(const void FAR *p) {
  const void *vt;
  if (!p)
    return NULL;
  vt = (const void *)((const IDirectDrawSurface FAR *)p)->lpVtbl;
  if (vt == (const void *)&surf1_vtbl)
    return (dd_surface *)(void *)((char *)p - offsetof(dd_surface, iface1));
  if (vt == (const void *)&surf2_vtbl)
    return (dd_surface *)(void *)((char *)p - offsetof(dd_surface, iface2));
  if (vt == (const void *)&surf3_vtbl)
    return (dd_surface *)(void *)((char *)p - offsetof(dd_surface, iface3));
  return NULL;
}

/* Gives the version 3 pointer of a surface pointer of any version. */
static SURF FAR *to3(const void FAR *p) {
  dd_surface *s = dd_surf(p);
  return s ? &s->iface3 : NULL;
}

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Sets the format f from a DirectDraw pixel format. */
int dd_format_from_pf(sgfx_format *f, const DDPIXELFORMAT *pf) {
  if (pf->dwFlags & DDPF_PALETTEINDEXED8) {
    sgfx_format_default(f, 8);
    return 1;
  }
  if (!(pf->dwFlags & DDPF_RGB))
    return 0;
  switch (pf->dwRGBBitCount) {
  case 16:
  case 24:
  case 32:
    f->bpp = (int)pf->dwRGBBitCount;
    f->rmask = pf->dwRBitMask;
    f->gmask = pf->dwGBitMask;
    f->bmask = pf->dwBBitMask;
    if (!f->rmask || !f->gmask || !f->bmask)
      sgfx_format_default(f, f->bpp);
    return 1;
  default:
    return 0;
  }
}

/* Fills a DirectDraw pixel format from the format f. */
void dd_pf_from_format(DDPIXELFORMAT *pf, const sgfx_format *f) {
  memset(pf, 0, sizeof(*pf));
  pf->dwSize = sizeof(*pf);
  pf->dwRGBBitCount = (DWORD)f->bpp;
  if (f->bpp == 8) {
    pf->dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
    return;
  }
  pf->dwFlags = DDPF_RGB;
  pf->dwRBitMask = f->rmask;
  pf->dwGBitMask = f->gmask;
  pf->dwBBitMask = f->bmask;
}

/* Gives the front buffer of the flip chain of s. */
static dd_surface *front_of(dd_surface *s) {
  return s->owner ? s->owner : s;
}

/* Marks a change of the pixels of s, and shows the primary surface when
 * s is its front buffer. */
static void present_if_primary(dd_surface *s) {
  s->serial++;
  if (s->dd && s->dd->primary == s)
    dd_present(s->dd);
}

/* Frees a surface and its memory. */
static void free_surface(dd_surface *s) {
  if (s->ext && dd_ext && dd_ext->surf_free)
    dd_ext->surf_free(s);
  if (s->zbuffer)
    s->zbuffer->iface3.lpVtbl->Release(&s->zbuffer->iface3);
  if (s->pal)
    s->pal->iface.lpVtbl->Release(&s->pal->iface);
  if (s->clipper)
    s->clipper->iface.lpVtbl->Release(&s->clipper->iface);
  if (s->dd && s->dd->primary == s)
    s->dd->primary = NULL;
  sgfx_big_free(s->mem);
  free(s);
}

/* Gives the surface for IUnknown and IDirectDrawSurface 1 to 3. */
static HRESULT STDMETHODCALLTYPE surf_QueryInterface(SURF FAR *This, REFIID riid, LPVOID FAR *ppv) {
  const GUID *g = (const GUID *)riid;
  dd_surface *s = DD_SURF(This);
  if (!ppv)
    return E_POINTER;
  *ppv = NULL;
  if (dd_guid_equal(g, &iid_unknown) || dd_guid_equal(g, &IID_IDirectDrawSurface))
    *ppv = &s->iface1;
  else if (dd_guid_equal(g, &IID_IDirectDrawSurface2))
    *ppv = &s->iface2;
  else if (dd_guid_equal(g, &IID_IDirectDrawSurface3))
    *ppv = &s->iface3;
  if (*ppv) {
    front_of(s)->ref++;
    return DD_OK;
  }
  *ppv = NULL;
  if (dd_ext && dd_ext->surf_query)
    return dd_ext->surf_query(s, g, ppv);
  return E_NOINTERFACE;
}

/* Gives the version 1 interface of a surface, with one more reference. */
LPDIRECTDRAWSURFACE dd_surface_iface(dd_surface *s) {
  front_of(s)->ref++;
  return &s->iface1;
}

/* Adds a reference. A flip chain has one count for all its surfaces. */
static ULONG STDMETHODCALLTYPE surf_AddRef(SURF FAR *This) {
  return ++front_of(DD_SURF(This))->ref;
}

/* Removes a reference. Frees the surface (and its flip chain) after the
 * last one. */
static ULONG STDMETHODCALLTYPE surf_Release(SURF FAR *This) {
  dd_surface *f = front_of(DD_SURF(This)), *s;
  ULONG r = --f->ref;
  if (r)
    return r;
  s = f->next;
  while (s && s != f) {
    dd_surface *n = s->next;
    free_surface(s);
    s = n;
  }
  free_surface(f);
  return 0;
}

/* softgfx makes the back buffers with the primary surface: gives
 * DDERR_CANNOTATTACHSURFACE. */
static HRESULT STDMETHODCALLTYPE surf_AddAttachedSurface(SURF FAR *This, LPDIRECTDRAWSURFACE3 s) {
  dd_surface *d = DD_SURF(This), *z = DD_SURF(s);
  /* Only a Z-buffer of the same size can be attached. */
  if (!z || !(z->caps & DDSCAPS_ZBUFFER) || (d->caps & DDSCAPS_ZBUFFER))
    return DDERR_CANNOTATTACHSURFACE;
  if (z->bits.width != d->bits.width || z->bits.height != d->bits.height)
    return DDERR_CANNOTATTACHSURFACE;
  if (d->zbuffer)
    return DDERR_SURFACEALREADYATTACHED;
  surf_AddRef(&z->iface3);
  d->zbuffer = z;
  return DD_OK;
}

/* Overlays are not supported. */
static HRESULT STDMETHODCALLTYPE surf_AddOverlayDirtyRect(SURF FAR *This, LPRECT r) {
  (void)This;
  (void)r;
  return DDERR_NOTAOVERLAYSURFACE;
}

/* Changes a RECT (or the full surface when r is NULL) to an sgfx_irect.
 * Gives 0 when the RECT is not correct. */
static int rect_of(const dd_surface *s, const RECT *r, sgfx_irect *out) {
  if (!r) {
    out->x = 0;
    out->y = 0;
    out->w = s->bits.width;
    out->h = s->bits.height;
    return 1;
  }
  if (r->right < r->left || r->bottom < r->top)
    return 0;
  out->x = (int)r->left;
  out->y = (int)r->top;
  out->w = (int)(r->right - r->left);
  out->h = (int)(r->bottom - r->top);
  return 1;
}

/* Copies, stretches or fills. */
static HRESULT STDMETHODCALLTYPE surf_Blt(SURF FAR *This, LPRECT dst_rect, LPDIRECTDRAWSURFACE3 src_if,
                                          LPRECT src_rect, DWORD flags, LPDDBLTFX fx) {
  dd_surface *d = DD_SURF(This), *s = DD_SURF(src_if);
  sgfx_irect dr, sr;
  int keyed = 0, mirror = 0;
  uint32_t klo = 0, khi = 0;
  DD_SYNC(d);
  if (s)
    DD_SYNC(s);
  if (!rect_of(d, dst_rect, &dr))
    return DDERR_INVALIDRECT;
  if (d->locks)
    return DDERR_SURFACEBUSY;
  if (flags & (DDBLT_KEYDEST | DDBLT_KEYDESTOVERRIDE | DDBLT_ROTATIONANGLE | DDBLT_ZBUFFER |
               DDBLT_ALPHADEST | DDBLT_ALPHASRC))
    return DDERR_UNSUPPORTED;
  if (flags & (DDBLT_COLORFILL | DDBLT_DEPTHFILL)) {
    if (!fx)
      return DDERR_INVALIDPARAMS;
    sgfx_fill(&d->bits, &dr, flags & DDBLT_COLORFILL ? fx->dwFillColor : fx->dwFillDepth);
    present_if_primary(d);
    return DD_OK;
  }
  if ((flags & DDBLT_ROP) && fx && fx->dwROP != SRCCOPY) {
    /* Only BLACKNESS and WHITENESS without a source. */
    if (fx->dwROP == BLACKNESS || fx->dwROP == WHITENESS) {
      uint32_t v = sgfx_rgb_to_pixel(&d->bits.fmt, d->bits.pal,
                                     fx->dwROP == BLACKNESS ? 0 : 0xFFFFFFUL);
      sgfx_fill(&d->bits, &dr, v);
      present_if_primary(d);
      return DD_OK;
    }
    return DDERR_NORASTEROPHW;
  }
  if (!s)
    return DDERR_INVALIDPARAMS;
  if (!rect_of(s, src_rect, &sr))
    return DDERR_INVALIDRECT;
  if (s->locks)
    return DDERR_SURFACEBUSY;
  if (sr.x < 0 || sr.y < 0 || sr.x + sr.w > s->bits.width || sr.y + sr.h > s->bits.height)
    return DDERR_INVALIDRECT;
  if (!sgfx_format_equal(&d->bits.fmt, &s->bits.fmt))
    return DDERR_INVALIDPIXELFORMAT;
  if (flags & DDBLT_KEYSRCOVERRIDE) {
    if (!fx)
      return DDERR_INVALIDPARAMS;
    keyed = 1;
    klo = fx->ddckSrcColorkey.dwColorSpaceLowValue;
    khi = fx->ddckSrcColorkey.dwColorSpaceHighValue;
  } else if (flags & DDBLT_KEYSRC) {
    if (!(s->ck_flags & DDCKEY_SRCBLT))
      return DDERR_COLORKEYNOTSET;
    keyed = 1;
    klo = s->ck_src.dwColorSpaceLowValue;
    khi = s->ck_src.dwColorSpaceHighValue;
  }
  if (keyed && khi < klo)
    khi = klo;
  if ((flags & DDBLT_DDFX) && fx) {
    if (fx->dwDDFX & DDBLTFX_MIRRORLEFTRIGHT)
      mirror |= 1;
    if (fx->dwDDFX & DDBLTFX_MIRRORUPDOWN)
      mirror |= 2;
    if (fx->dwDDFX & DDBLTFX_ROTATE180)
      mirror ^= 3;
  }
  if (dr.w == sr.w && dr.h == sr.h && !mirror)
    sgfx_copy(&d->bits, dr.x, dr.y, &s->bits, &sr, keyed, klo, khi);
  else
    sgfx_stretch(&d->bits, &dr, &s->bits, &sr, mirror, keyed, klo, khi);
  present_if_primary(d);
  return DD_OK;
}

/* Does each blit of a batch. */
static HRESULT STDMETHODCALLTYPE surf_BltBatch(SURF FAR *This, LPDDBLTBATCH batch, DWORD count,
                                               DWORD flags) {
  DWORD i;
  (void)flags;
  if (!batch)
    return DDERR_INVALIDPARAMS;
  for (i = 0; i < count; i++) {
    HRESULT hr = surf_Blt(This, batch[i].lprDest, (LPDIRECTDRAWSURFACE3)batch[i].lpDDSSrc,
                          batch[i].lprSrc, batch[i].dwFlags, batch[i].lpDDBltFx);
    if (FAILED(hr))
      return hr;
  }
  return DD_OK;
}

/* Copies without a change of size, with an optional source color key. */
static HRESULT STDMETHODCALLTYPE surf_BltFast(SURF FAR *This, DWORD x, DWORD y,
                                              LPDIRECTDRAWSURFACE3 src_if, LPRECT src_rect,
                                              DWORD trans) {
  dd_surface *d = DD_SURF(This), *s = DD_SURF(src_if);
  sgfx_irect sr;
  int keyed = 0;
  uint32_t klo = 0, khi = 0;
  DD_SYNC(d);
  if (s)
    DD_SYNC(s);
  if (!s || !rect_of(s, src_rect, &sr))
    return DDERR_INVALIDPARAMS;
  if (d->locks || s->locks)
    return DDERR_SURFACEBUSY;
  if (trans & DDBLTFAST_DESTCOLORKEY)
    return DDERR_UNSUPPORTED;
  if (!sgfx_format_equal(&d->bits.fmt, &s->bits.fmt))
    return DDERR_INVALIDPIXELFORMAT;
  if ((long)x + sr.w > d->bits.width || (long)y + sr.h > d->bits.height || sr.x < 0 || sr.y < 0 ||
      sr.x + sr.w > s->bits.width || sr.y + sr.h > s->bits.height)
    return DDERR_INVALIDRECT;
  if (trans & DDBLTFAST_SRCCOLORKEY) {
    if (!(s->ck_flags & DDCKEY_SRCBLT))
      return DDERR_COLORKEYNOTSET;
    keyed = 1;
    klo = s->ck_src.dwColorSpaceLowValue;
    khi = s->ck_src.dwColorSpaceHighValue;
    if (khi < klo)
      khi = klo;
  }
  sgfx_copy(&d->bits, (int)x, (int)y, &s->bits, &sr, keyed, klo, khi);
  present_if_primary(d);
  return DD_OK;
}

/* softgfx does not detach back buffers. */
static HRESULT STDMETHODCALLTYPE surf_DeleteAttachedSurface(SURF FAR *This, DWORD flags,
                                                            LPDIRECTDRAWSURFACE3 s) {
  dd_surface *d = DD_SURF(This), *z = DD_SURF(s);
  (void)flags;
  /* Only the Z-buffer can be detached. */
  if (!d->zbuffer || (z && z != d->zbuffer))
    return DDERR_CANNOTDETACHSURFACE;
  z = d->zbuffer;
  d->zbuffer = NULL;
  surf_Release(&z->iface3);
  return DD_OK;
}

/* Fills desc for the surface s. */
static void describe(const dd_surface *s, DDSURFACEDESC *desc) {
  memset(desc, 0, sizeof(*desc));
  desc->dwSize = sizeof(*desc);
  desc->dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT;
  desc->dwWidth = (DWORD)s->bits.width;
  desc->dwHeight = (DWORD)s->bits.height;
  desc->lPitch = (LONG)s->bits.pitch;
  desc->ddsCaps.dwCaps = s->caps;
  dd_pf_from_format(&desc->ddpfPixelFormat, &s->bits.fmt);
  if (s->amask) {
    desc->ddpfPixelFormat.dwFlags |= DDPF_ALPHAPIXELS;
    desc->ddpfPixelFormat.dwRGBAlphaBitMask = s->amask;
  }
  if (s->caps & DDSCAPS_ZBUFFER) {
    desc->ddpfPixelFormat.dwFlags = DDPF_ZBUFFER;
    desc->ddpfPixelFormat.dwZBufferBitDepth = (DWORD)s->bits.fmt.bpp;
    desc->ddpfPixelFormat.dwRBitMask = 0;
    desc->ddpfPixelFormat.dwGBitMask = 0;
    desc->ddpfPixelFormat.dwBBitMask = 0;
    desc->dwFlags |= DDSD_ZBUFFERBITDEPTH;
    desc->dwZBufferBitDepth = (DWORD)s->bits.fmt.bpp;
  }
  if (s->owner == s && s->next) {
    dd_surface *b = s->next;
    desc->dwFlags |= DDSD_BACKBUFFERCOUNT;
    while (b && b != s) {
      desc->dwBackBufferCount++;
      b = b->next;
    }
  }
  if (s->ck_flags & DDCKEY_SRCBLT) {
    desc->dwFlags |= DDSD_CKSRCBLT;
    desc->ddckCKSrcBlt = s->ck_src;
  }
  if (s->ck_flags & DDCKEY_DESTBLT) {
    desc->dwFlags |= DDSD_CKDESTBLT;
    desc->ddckCKDestBlt = s->ck_dst;
  }
}

/* Calls cb for the next surface of the flip chain. */
static HRESULT STDMETHODCALLTYPE surf_EnumAttachedSurfaces(SURF FAR *This, LPVOID ctx,
                                                           LPDDENUMSURFACESCALLBACK cb) {
  dd_surface *s = DD_SURF(This);
  DDSURFACEDESC desc;
  if (!cb)
    return DDERR_INVALIDPARAMS;
  if (s->next && s->next != front_of(s)) {
    describe(s->next, &desc);
    surf_AddRef(&s->next->iface3);
    cb(&s->next->iface1, &desc, ctx);
  }
  return DD_OK;
}

/* Overlays are not supported. */
static HRESULT STDMETHODCALLTYPE surf_EnumOverlayZOrders(SURF FAR *This, DWORD flags, LPVOID ctx,
                                                         LPDDENUMSURFACESCALLBACK cb) {
  (void)This;
  (void)flags;
  (void)ctx;
  (void)cb;
  return DDERR_NOTAOVERLAYSURFACE;
}

/* Exchanges the memory of the surfaces of the flip chain and shows the
 * new front buffer. */
static HRESULT STDMETHODCALLTYPE surf_Flip(SURF FAR *This, LPDIRECTDRAWSURFACE3 override,
                                           DWORD flags) {
  dd_surface *f = DD_SURF(This), *s, *last;
  uint8_t *bits;
  void *mem;
  (void)flags;
  if (f->owner != f || !f->next)
    return DDERR_NOTFLIPPABLE;
  if (f->locks)
    return DDERR_SURFACEBUSY;
  /* Direct3D writes what it drew before the memory moves. */
  s = f;
  do {
    DD_SYNC(s);
    s = s->next;
  } while (s && s != f);
  if (override) {
    dd_surface *o = DD_SURF(override);
    if (!o || o->owner != f || o == f)
      return DDERR_INVALIDPARAMS;
    bits = f->bits.bits;
    mem = f->mem;
    f->bits.bits = o->bits.bits;
    f->mem = o->mem;
    o->bits.bits = bits;
    o->mem = mem;
  } else {
    /* Rotate: each surface takes the memory of the next one. */
    bits = f->bits.bits;
    mem = f->mem;
    s = f;
    last = f;
    while (s->next != f) {
      s->bits.bits = s->next->bits.bits;
      s->mem = s->next->mem;
      last = s->next;
      s = s->next;
    }
    last->bits.bits = bits;
    last->mem = mem;
  }
  /* The memory of each surface of the chain changed. */
  for (s = f->next; s && s != f; s = s->next)
    s->serial++;
  present_if_primary(f);
  return DD_OK;
}

/* Gives the back buffer (the next surface of the flip chain). */
static HRESULT STDMETHODCALLTYPE surf_GetAttachedSurface(SURF FAR *This, LPDDSCAPS caps,
                                                         LPDIRECTDRAWSURFACE3 FAR *out) {
  dd_surface *s = DD_SURF(This);
  if (!caps || !out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (s->zbuffer && (caps->dwCaps & DDSCAPS_ZBUFFER)) {
    surf_AddRef(&s->zbuffer->iface3);
    *out = &s->zbuffer->iface3;
    return DD_OK;
  }
  if (s->next && (s->next->caps & caps->dwCaps) == caps->dwCaps) {
    surf_AddRef(&s->next->iface3);
    *out = &s->next->iface3;
    return DD_OK;
  }
  return DDERR_NOTFOUND;
}

/* Gives DD_OK: blits are done at once. */
static HRESULT STDMETHODCALLTYPE surf_GetBltStatus(SURF FAR *This, DWORD flags) {
  (void)This;
  (void)flags;
  return DD_OK;
}

/* Gives the capabilities of the surface. */
static HRESULT STDMETHODCALLTYPE surf_GetCaps(SURF FAR *This, LPDDSCAPS caps) {
  if (!caps)
    return DDERR_INVALIDPARAMS;
  caps->dwCaps = DD_SURF(This)->caps;
  return DD_OK;
}

/* Gives the clipper of the surface. */
static HRESULT STDMETHODCALLTYPE surf_GetClipper(SURF FAR *This, LPDIRECTDRAWCLIPPER FAR *out) {
  dd_surface *s = DD_SURF(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!s->clipper)
    return DDERR_NOCLIPPERATTACHED;
  s->clipper->iface.lpVtbl->AddRef(&s->clipper->iface);
  *out = &s->clipper->iface;
  return DD_OK;
}

/* Gives a color key of the surface. */
static HRESULT STDMETHODCALLTYPE surf_GetColorKey(SURF FAR *This, DWORD flags, LPDDCOLORKEY key) {
  dd_surface *s = DD_SURF(This);
  if (!key)
    return DDERR_INVALIDPARAMS;
  if (flags & DDCKEY_SRCBLT) {
    if (!(s->ck_flags & DDCKEY_SRCBLT))
      return DDERR_NOCOLORKEY;
    *key = s->ck_src;
    return DD_OK;
  }
  if (flags & DDCKEY_DESTBLT) {
    if (!(s->ck_flags & DDCKEY_DESTBLT))
      return DDERR_NOCOLORKEY;
    *key = s->ck_dst;
    return DD_OK;
  }
  return DDERR_INVALIDPARAMS;
}

/* GDI on surfaces is not supported yet. */
static HRESULT STDMETHODCALLTYPE surf_GetDC(SURF FAR *This, HDC FAR *hdc) {
  (void)This;
  if (hdc)
    *hdc = 0;
  return DDERR_CANTCREATEDC;
}

/* Gives DD_OK: flips are done at once. */
static HRESULT STDMETHODCALLTYPE surf_GetFlipStatus(SURF FAR *This, DWORD flags) {
  (void)This;
  (void)flags;
  return DD_OK;
}

/* Overlays are not supported. */
static HRESULT STDMETHODCALLTYPE surf_GetOverlayPosition(SURF FAR *This, LPLONG x, LPLONG y) {
  (void)This;
  (void)x;
  (void)y;
  return DDERR_NOTAOVERLAYSURFACE;
}

/* Gives the palette of the surface. */
static HRESULT STDMETHODCALLTYPE surf_GetPalette(SURF FAR *This, LPDIRECTDRAWPALETTE FAR *out) {
  dd_surface *s = DD_SURF(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!s->pal)
    return DDERR_NOPALETTEATTACHED;
  s->pal->iface.lpVtbl->AddRef(&s->pal->iface);
  *out = &s->pal->iface;
  return DD_OK;
}

/* Gives the pixel format of the surface. */
static HRESULT STDMETHODCALLTYPE surf_GetPixelFormat(SURF FAR *This, LPDDPIXELFORMAT pf) {
  if (!pf)
    return DDERR_INVALIDPARAMS;
  dd_pf_from_format(pf, &DD_SURF(This)->bits.fmt);
  return DD_OK;
}

/* Gives the description of the surface. */
static HRESULT STDMETHODCALLTYPE surf_GetSurfaceDesc(SURF FAR *This, LPDDSURFACEDESC desc) {
  if (!desc || desc->dwSize < sizeof(DDSURFACEDESC))
    return DDERR_INVALIDPARAMS;
  describe(DD_SURF(This), desc);
  return DD_OK;
}

/* The surface is made by CreateSurface: gives DDERR_ALREADYINITIALIZED. */
static HRESULT STDMETHODCALLTYPE surf_Initialize(SURF FAR *This, LPDIRECTDRAW dd,
                                                 LPDDSURFACEDESC desc) {
  (void)This;
  (void)dd;
  (void)desc;
  return DDERR_ALREADYINITIALIZED;
}

/* Gives DD_OK: surfaces in system memory are never lost. */
static HRESULT STDMETHODCALLTYPE surf_IsLost(SURF FAR *This) {
  (void)This;
  return DD_OK;
}

/* Gives the address of the pixels of the surface, or of the rectangle
 * rect. */
static HRESULT STDMETHODCALLTYPE surf_Lock(SURF FAR *This, LPRECT rect, LPDDSURFACEDESC desc,
                                           DWORD flags, HANDLE event) {
  dd_surface *s = DD_SURF(This);
  (void)flags;
  (void)event;
  if (!desc || desc->dwSize < sizeof(DDSURFACEDESC))
    return DDERR_INVALIDPARAMS;
  DD_SYNC(s);
  describe(s, desc);
  desc->dwFlags |= DDSD_LPSURFACE;
  desc->lpSurface = s->bits.bits;
  if (rect) {
    if (rect->left < 0 || rect->top < 0 || rect->right > s->bits.width ||
        rect->bottom > s->bits.height || rect->left > rect->right || rect->top > rect->bottom)
      return DDERR_INVALIDRECT;
    desc->lpSurface = s->bits.bits + (long)rect->top * s->bits.pitch +
                      (long)rect->left * sgfx_bytes_pp(&s->bits.fmt);
  }
  s->locks++;
  return DD_OK;
}

/* GDI on surfaces is not supported yet. */
static HRESULT STDMETHODCALLTYPE surf_ReleaseDC(SURF FAR *This, HDC hdc) {
  (void)This;
  (void)hdc;
  return DDERR_NODC;
}

/* Gives DD_OK: surfaces in system memory are never lost. */
static HRESULT STDMETHODCALLTYPE surf_Restore(SURF FAR *This) {
  (void)This;
  return DD_OK;
}

/* Attaches a clipper to the surface, or removes it. */
static HRESULT STDMETHODCALLTYPE surf_SetClipper(SURF FAR *This, LPDIRECTDRAWCLIPPER c) {
  dd_surface *s = DD_SURF(This);
  if (c)
    c->lpVtbl->AddRef(c);
  if (s->clipper)
    s->clipper->iface.lpVtbl->Release(&s->clipper->iface);
  s->clipper = (dd_clipper *)(void *)c;
  return DD_OK;
}

/* Sets or removes a color key. */
static HRESULT STDMETHODCALLTYPE surf_SetColorKey(SURF FAR *This, DWORD flags, LPDDCOLORKEY key) {
  dd_surface *s = DD_SURF(This);
  DWORD which = flags & (DDCKEY_SRCBLT | DDCKEY_DESTBLT);
  if (!which)
    return DDERR_INVALIDPARAMS;
  if (!key) {
    s->ck_flags &= ~which;
    return DD_OK;
  }
  if (which & DDCKEY_SRCBLT) {
    s->ck_src = *key;
    if (!(flags & DDCKEY_COLORSPACE))
      s->ck_src.dwColorSpaceHighValue = key->dwColorSpaceLowValue;
  }
  if (which & DDCKEY_DESTBLT) {
    s->ck_dst = *key;
    if (!(flags & DDCKEY_COLORSPACE))
      s->ck_dst.dwColorSpaceHighValue = key->dwColorSpaceLowValue;
  }
  s->ck_flags |= which;
  return DD_OK;
}

/* Overlays are not supported. */
static HRESULT STDMETHODCALLTYPE surf_SetOverlayPosition(SURF FAR *This, LONG x, LONG y) {
  (void)This;
  (void)x;
  (void)y;
  return DDERR_NOTAOVERLAYSURFACE;
}

/* Attaches a palette to an 8-bit surface, or removes it. */
static HRESULT STDMETHODCALLTYPE surf_SetPalette(SURF FAR *This, LPDIRECTDRAWPALETTE p) {
  dd_surface *s = DD_SURF(This);
  dd_palette *np = (dd_palette *)(void *)p;
  if (s->bits.fmt.bpp != 8)
    return DDERR_NOTPALETTIZED;
  if (p)
    p->lpVtbl->AddRef(p);
  if (s->pal)
    s->pal->iface.lpVtbl->Release(&s->pal->iface);
  s->pal = np;
  s->bits.pal = np ? np->entries : (s->dd ? s->dd->default_pal : NULL);
  present_if_primary(s);
  return DD_OK;
}

/* Ends a Lock. Shows the primary surface. */
static HRESULT STDMETHODCALLTYPE surf_Unlock(SURF FAR *This, LPVOID p) {
  dd_surface *s = DD_SURF(This);
  (void)p;
  if (!s->locks)
    return DDERR_NOTLOCKED;
  s->locks--;
  present_if_primary(s);
  return DD_OK;
}

/* Overlays are not supported. */
static HRESULT STDMETHODCALLTYPE surf_UpdateOverlay(SURF FAR *This, LPRECT a, LPDIRECTDRAWSURFACE3 d,
                                                    LPRECT b, DWORD flags, LPDDOVERLAYFX fx) {
  (void)This;
  (void)a;
  (void)d;
  (void)b;
  (void)flags;
  (void)fx;
  return DDERR_NOTAOVERLAYSURFACE;
}

/* Overlays are not supported. */
static HRESULT STDMETHODCALLTYPE surf_UpdateOverlayDisplay(SURF FAR *This, DWORD flags) {
  (void)This;
  (void)flags;
  return DDERR_NOTAOVERLAYSURFACE;
}

/* Overlays are not supported. */
static HRESULT STDMETHODCALLTYPE surf_UpdateOverlayZOrder(SURF FAR *This, DWORD flags,
                                                          LPDIRECTDRAWSURFACE3 s) {
  (void)This;
  (void)flags;
  (void)s;
  return DDERR_NOTAOVERLAYSURFACE;
}

/* Gives the IDirectDraw interface of the object that made the surface. */
static HRESULT STDMETHODCALLTYPE surf_GetDDInterface(SURF FAR *This, LPVOID FAR *out) {
  dd_surface *s = DD_SURF(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  if (!s->dd) {
    *out = NULL;
    return DDERR_INVALIDOBJECT;
  }
  s->dd->iface1.lpVtbl->AddRef(&s->dd->iface1);
  *out = &s->dd->iface1;
  return DD_OK;
}

/* Gives DD_OK: the memory of a surface does not move. */
static HRESULT STDMETHODCALLTYPE surf_PageLock(SURF FAR *This, DWORD flags) {
  (void)This;
  (void)flags;
  return DD_OK;
}

/* Gives DD_OK: the memory of a surface does not move. */
static HRESULT STDMETHODCALLTYPE surf_PageUnlock(SURF FAR *This, DWORD flags) {
  (void)This;
  (void)flags;
  return DD_OK;
}

/* Changes the memory of a surface to memory of the program
 * (DDSD_LPSURFACE, with DDSD_PITCH and optionally a new size and pixel
 * format). The program keeps the memory and frees it after the surface. */
static HRESULT STDMETHODCALLTYPE surf_SetSurfaceDesc(SURF FAR *This, LPDDSURFACEDESC desc,
                                                     DWORD flags) {
  dd_surface *s = DD_SURF(This);
  sgfx_format f = s->bits.fmt;
  (void)flags;
  if (!desc || !(desc->dwFlags & DDSD_LPSURFACE) || !desc->lpSurface)
    return DDERR_INVALIDPARAMS;
  if (s->next || s->locks)
    return DDERR_SURFACEBUSY;
  if ((desc->dwFlags & DDSD_PIXELFORMAT) && !dd_format_from_pf(&f, &desc->ddpfPixelFormat))
    return DDERR_INVALIDPIXELFORMAT;
  DD_SYNC(s);
  s->serial++;
  if (desc->dwFlags & DDSD_WIDTH)
    s->bits.width = (int)desc->dwWidth;
  if (desc->dwFlags & DDSD_HEIGHT)
    s->bits.height = (int)desc->dwHeight;
  s->bits.pitch = desc->dwFlags & DDSD_PITCH
                      ? (long)desc->lPitch
                      : (long)s->bits.width * sgfx_bytes_pp(&f);
  s->bits.fmt = f;
  sgfx_big_free(s->mem);
  s->mem = NULL;
  s->bits.bits = (uint8_t *)desc->lpSurface;
  return DD_OK;
}

static const IDirectDrawSurface3Vtbl surf3_vtbl = {
    surf_QueryInterface,
    surf_AddRef,
    surf_Release,
    surf_AddAttachedSurface,
    surf_AddOverlayDirtyRect,
    surf_Blt,
    surf_BltBatch,
    surf_BltFast,
    surf_DeleteAttachedSurface,
    surf_EnumAttachedSurfaces,
    surf_EnumOverlayZOrders,
    surf_Flip,
    surf_GetAttachedSurface,
    surf_GetBltStatus,
    surf_GetCaps,
    surf_GetClipper,
    surf_GetColorKey,
    surf_GetDC,
    surf_GetFlipStatus,
    surf_GetOverlayPosition,
    surf_GetPalette,
    surf_GetPixelFormat,
    surf_GetSurfaceDesc,
    surf_Initialize,
    surf_IsLost,
    surf_Lock,
    surf_ReleaseDC,
    surf_Restore,
    surf_SetClipper,
    surf_SetColorKey,
    surf_SetOverlayPosition,
    surf_SetPalette,
    surf_Unlock,
    surf_UpdateOverlay,
    surf_UpdateOverlayDisplay,
    surf_UpdateOverlayZOrder,
    surf_GetDDInterface,
    surf_PageLock,
    surf_PageUnlock,
    surf_SetSurfaceDesc,
};

/* The functions of the tables of versions 1 and 2. Each one changes the
 * surface pointers to version 3 and calls the version 3 function. I is
 * the interface type, S is the surface pointer type and M is the field of
 * the interface in dd_surface. */
#define SURF_THUNKS(V, I, S, M)                                                                    \
  /* Gives the surface for an interface. */                                                       \
  static HRESULT STDMETHODCALLTYPE surf##V##_QueryInterface(I FAR *This, REFIID r,                 \
                                                            LPVOID FAR *ppv) {                     \
    return surf_QueryInterface(to3(This), r, ppv);                                                 \
  }                                                                                                \
  /* Adds a reference. */                                                                          \
  static ULONG STDMETHODCALLTYPE surf##V##_AddRef(I FAR *This) {                                   \
    return surf_AddRef(to3(This));                                                                 \
  }                                                                                                \
  /* Removes a reference. */                                                                       \
  static ULONG STDMETHODCALLTYPE surf##V##_Release(I FAR *This) {                                  \
    return surf_Release(to3(This));                                                                \
  }                                                                                                \
  /* Attaches a surface. */                                                                        \
  static HRESULT STDMETHODCALLTYPE surf##V##_AddAttachedSurface(I FAR *This, S a) {                \
    return surf_AddAttachedSurface(to3(This), to3(a));                                             \
  }                                                                                                \
  /* Marks an overlay area. */                                                                     \
  static HRESULT STDMETHODCALLTYPE surf##V##_AddOverlayDirtyRect(I FAR *This, LPRECT r) {          \
    return surf_AddOverlayDirtyRect(to3(This), r);                                                 \
  }                                                                                                \
  /* Copies, stretches or fills. */                                                                \
  static HRESULT STDMETHODCALLTYPE surf##V##_Blt(I FAR *This, LPRECT d, S s, LPRECT sr, DWORD f,  \
                                                 LPDDBLTFX fx) {                                   \
    return surf_Blt(to3(This), d, to3(s), sr, f, fx);                                              \
  }                                                                                                \
  /* Does a list of blits. */                                                                      \
  static HRESULT STDMETHODCALLTYPE surf##V##_BltBatch(I FAR *This, LPDDBLTBATCH b, DWORD n,        \
                                                      DWORD f) {                                   \
    return surf_BltBatch(to3(This), b, n, f);                                                      \
  }                                                                                                \
  /* Copies without a change of size. */                                                           \
  static HRESULT STDMETHODCALLTYPE surf##V##_BltFast(I FAR *This, DWORD x, DWORD y, S s,           \
                                                     LPRECT sr, DWORD t) {                         \
    return surf_BltFast(to3(This), x, y, to3(s), sr, t);                                           \
  }                                                                                                \
  /* Detaches a surface. */                                                                        \
  static HRESULT STDMETHODCALLTYPE surf##V##_DeleteAttachedSurface(I FAR *This, DWORD f, S a) {    \
    return surf_DeleteAttachedSurface(to3(This), f, to3(a));                                       \
  }                                                                                                \
  /* Calls cb for the attached surfaces. */                                                        \
  static HRESULT STDMETHODCALLTYPE surf##V##_EnumAttachedSurfaces(I FAR *This, LPVOID c,           \
                                                                  LPDDENUMSURFACESCALLBACK cb) {   \
    return surf_EnumAttachedSurfaces(to3(This), c, cb);                                            \
  }                                                                                                \
  /* Calls cb for the overlays. */                                                                 \
  static HRESULT STDMETHODCALLTYPE surf##V##_EnumOverlayZOrders(I FAR *This, DWORD f, LPVOID c,    \
                                                                LPDDENUMSURFACESCALLBACK cb) {     \
    return surf_EnumOverlayZOrders(to3(This), f, c, cb);                                           \
  }                                                                                                \
  /* Flips the chain. */                                                                           \
  static HRESULT STDMETHODCALLTYPE surf##V##_Flip(I FAR *This, S o, DWORD f) {                     \
    return surf_Flip(to3(This), to3(o), f);                                                        \
  }                                                                                                \
  /* Gives the back buffer as a pointer of the same version. */                                    \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetAttachedSurface(I FAR *This, LPDDSCAPS c,          \
                                                                S FAR *out) {                      \
    LPDIRECTDRAWSURFACE3 o = NULL;                                                                 \
    HRESULT hr = surf_GetAttachedSurface(to3(This), c, out ? &o : NULL);                           \
    if (out)                                                                                       \
      *out = o ? &dd_surf(o)->M : NULL;                                                            \
    return hr;                                                                                     \
  }                                                                                                \
  /* Gives the blit status. */                                                                     \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetBltStatus(I FAR *This, DWORD f) {                  \
    return surf_GetBltStatus(to3(This), f);                                                        \
  }                                                                                                \
  /* Gives the caps. */                                                                            \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetCaps(I FAR *This, LPDDSCAPS c) {                   \
    return surf_GetCaps(to3(This), c);                                                             \
  }                                                                                                \
  /* Gives the clipper. */                                                                         \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetClipper(I FAR *This,                               \
                                                        LPDIRECTDRAWCLIPPER FAR *c) {              \
    return surf_GetClipper(to3(This), c);                                                          \
  }                                                                                                \
  /* Gives a color key. */                                                                         \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetColorKey(I FAR *This, DWORD f, LPDDCOLORKEY k) {   \
    return surf_GetColorKey(to3(This), f, k);                                                      \
  }                                                                                                \
  /* Gives a device context. */                                                                    \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetDC(I FAR *This, HDC FAR *h) {                      \
    return surf_GetDC(to3(This), h);                                                               \
  }                                                                                                \
  /* Gives the flip status. */                                                                     \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetFlipStatus(I FAR *This, DWORD f) {                 \
    return surf_GetFlipStatus(to3(This), f);                                                       \
  }                                                                                                \
  /* Gives the overlay position. */                                                                \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetOverlayPosition(I FAR *This, LPLONG x, LPLONG y) { \
    return surf_GetOverlayPosition(to3(This), x, y);                                               \
  }                                                                                                \
  /* Gives the palette. */                                                                         \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetPalette(I FAR *This,                               \
                                                        LPDIRECTDRAWPALETTE FAR *p) {              \
    return surf_GetPalette(to3(This), p);                                                          \
  }                                                                                                \
  /* Gives the pixel format. */                                                                    \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetPixelFormat(I FAR *This, LPDDPIXELFORMAT p) {      \
    return surf_GetPixelFormat(to3(This), p);                                                      \
  }                                                                                                \
  /* Gives the surface description. */                                                             \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetSurfaceDesc(I FAR *This, LPDDSURFACEDESC d) {      \
    return surf_GetSurfaceDesc(to3(This), d);                                                      \
  }                                                                                                \
  /* Initializes the surface. */                                                                   \
  static HRESULT STDMETHODCALLTYPE surf##V##_Initialize(I FAR *This, LPDIRECTDRAW dd,              \
                                                        LPDDSURFACEDESC d) {                       \
    return surf_Initialize(to3(This), dd, d);                                                      \
  }                                                                                                \
  /* Tells if the surface memory is lost. */                                                       \
  static HRESULT STDMETHODCALLTYPE surf##V##_IsLost(I FAR *This) {                                 \
    return surf_IsLost(to3(This));                                                                 \
  }                                                                                                \
  /* Locks the surface memory. */                                                                  \
  static HRESULT STDMETHODCALLTYPE surf##V##_Lock(I FAR *This, LPRECT r, LPDDSURFACEDESC d,        \
                                                  DWORD f, HANDLE e) {                             \
    return surf_Lock(to3(This), r, d, f, e);                                                       \
  }                                                                                                \
  /* Releases a device context. */                                                                 \
  static HRESULT STDMETHODCALLTYPE surf##V##_ReleaseDC(I FAR *This, HDC h) {                       \
    return surf_ReleaseDC(to3(This), h);                                                           \
  }                                                                                                \
  /* Restores the surface memory. */                                                               \
  static HRESULT STDMETHODCALLTYPE surf##V##_Restore(I FAR *This) {                                \
    return surf_Restore(to3(This));                                                                \
  }                                                                                                \
  /* Sets the clipper. */                                                                          \
  static HRESULT STDMETHODCALLTYPE surf##V##_SetClipper(I FAR *This, LPDIRECTDRAWCLIPPER c) {      \
    return surf_SetClipper(to3(This), c);                                                          \
  }                                                                                                \
  /* Sets a color key. */                                                                          \
  static HRESULT STDMETHODCALLTYPE surf##V##_SetColorKey(I FAR *This, DWORD f, LPDDCOLORKEY k) {   \
    return surf_SetColorKey(to3(This), f, k);                                                      \
  }                                                                                                \
  /* Sets the overlay position. */                                                                 \
  static HRESULT STDMETHODCALLTYPE surf##V##_SetOverlayPosition(I FAR *This, LONG x, LONG y) {     \
    return surf_SetOverlayPosition(to3(This), x, y);                                               \
  }                                                                                                \
  /* Sets the palette. */                                                                          \
  static HRESULT STDMETHODCALLTYPE surf##V##_SetPalette(I FAR *This, LPDIRECTDRAWPALETTE p) {      \
    return surf_SetPalette(to3(This), p);                                                          \
  }                                                                                                \
  /* Unlocks the surface memory. */                                                                \
  static HRESULT STDMETHODCALLTYPE surf##V##_Unlock(I FAR *This, LPVOID p) {                       \
    return surf_Unlock(to3(This), p);                                                              \
  }                                                                                                \
  /* Moves an overlay. */                                                                          \
  static HRESULT STDMETHODCALLTYPE surf##V##_UpdateOverlay(I FAR *This, LPRECT a, S d, LPRECT b,   \
                                                           DWORD f, LPDDOVERLAYFX fx) {            \
    return surf_UpdateOverlay(to3(This), a, to3(d), b, f, fx);                                     \
  }                                                                                                \
  /* Shows the overlays. */                                                                        \
  static HRESULT STDMETHODCALLTYPE surf##V##_UpdateOverlayDisplay(I FAR *This, DWORD f) {          \
    return surf_UpdateOverlayDisplay(to3(This), f);                                                \
  }                                                                                                \
  /* Changes the overlay order. */                                                                 \
  static HRESULT STDMETHODCALLTYPE surf##V##_UpdateOverlayZOrder(I FAR *This, DWORD f, S r) {      \
    return surf_UpdateOverlayZOrder(to3(This), f, to3(r));                                         \
  }

/* The table entries that all versions have. */
#define SURF_ENTRIES(V)                                                                            \
  surf##V##_QueryInterface, surf##V##_AddRef, surf##V##_Release, surf##V##_AddAttachedSurface,     \
      surf##V##_AddOverlayDirtyRect, surf##V##_Blt, surf##V##_BltBatch, surf##V##_BltFast,         \
      surf##V##_DeleteAttachedSurface, surf##V##_EnumAttachedSurfaces,                             \
      surf##V##_EnumOverlayZOrders, surf##V##_Flip, surf##V##_GetAttachedSurface,                  \
      surf##V##_GetBltStatus, surf##V##_GetCaps, surf##V##_GetClipper, surf##V##_GetColorKey,      \
      surf##V##_GetDC, surf##V##_GetFlipStatus, surf##V##_GetOverlayPosition,                      \
      surf##V##_GetPalette, surf##V##_GetPixelFormat, surf##V##_GetSurfaceDesc,                    \
      surf##V##_Initialize, surf##V##_IsLost, surf##V##_Lock, surf##V##_ReleaseDC,                 \
      surf##V##_Restore, surf##V##_SetClipper, surf##V##_SetColorKey,                              \
      surf##V##_SetOverlayPosition, surf##V##_SetPalette, surf##V##_Unlock,                        \
      surf##V##_UpdateOverlay, surf##V##_UpdateOverlayDisplay, surf##V##_UpdateOverlayZOrder

SURF_THUNKS(1, IDirectDrawSurface, LPDIRECTDRAWSURFACE, iface1)
SURF_THUNKS(2, IDirectDrawSurface2, LPDIRECTDRAWSURFACE2, iface2)

/* Gives the IDirectDraw interface (version 2). */
static HRESULT STDMETHODCALLTYPE surf2_GetDDInterface(IDirectDrawSurface2 FAR *This,
                                                      LPVOID FAR *out) {
  return surf_GetDDInterface(to3(This), out);
}

/* Locks the memory pages (version 2). */
static HRESULT STDMETHODCALLTYPE surf2_PageLock(IDirectDrawSurface2 FAR *This, DWORD flags) {
  return surf_PageLock(to3(This), flags);
}

/* Unlocks the memory pages (version 2). */
static HRESULT STDMETHODCALLTYPE surf2_PageUnlock(IDirectDrawSurface2 FAR *This, DWORD flags) {
  return surf_PageUnlock(to3(This), flags);
}

static const IDirectDrawSurfaceVtbl surf1_vtbl = {SURF_ENTRIES(1)};

static const IDirectDrawSurface2Vtbl surf2_vtbl = {
    SURF_ENTRIES(2),
    surf2_GetDDInterface,
    surf2_PageLock,
    surf2_PageUnlock,
};

/* Makes one surface of width x height in format f with the caps. */
static dd_surface *new_surface(dd_object *dd, int width, int height, const sgfx_format *f,
                               DWORD caps, HRESULT *hr) {
  dd_surface *s;
  long pitch, size;
  if (width <= 0 || height <= 0 || width > 32767 || height > 32767) {
    *hr = DDERR_INVALIDPARAMS;
    return NULL;
  }
  pitch = ((long)width * sgfx_bytes_pp(f) + 3) & ~3L;
  size = pitch * height;
  if (size > SGFX_MAX_BITMAP || size / height != pitch) {
    *hr = DDERR_TOOBIGSIZE;
    return NULL;
  }
  s = (dd_surface *)calloc(1, sizeof(*s));
  if (!s) {
    *hr = DDERR_OUTOFMEMORY;
    return NULL;
  }
  s->mem = sgfx_big_alloc(size);
  if (!s->mem) {
    free(s);
    *hr = DDERR_OUTOFMEMORY;
    return NULL;
  }
  /* The tables are const in some headers only. */
  s->iface1.lpVtbl = (void *)&surf1_vtbl;
  s->iface2.lpVtbl = (void *)&surf2_vtbl;
  s->iface3.lpVtbl = (void *)&surf3_vtbl;
  s->ref = 1;
  s->dd = dd;
  s->caps = caps;
  s->owner = s;
  s->bits.bits = (uint8_t *)s->mem;
  s->bits.pitch = pitch;
  s->bits.width = width;
  s->bits.height = height;
  s->bits.fmt = *f;
  s->bits.pal = f->bpp == 8 && dd ? dd->default_pal : NULL;
  *hr = DD_OK;
  return s;
}

/* Gives the format of the display mode of dd. */
static void mode_format(const dd_object *dd, sgfx_format *f) {
  sgfx_format_default(f, dd->mode_bpp);
}

/* Makes a surface, or a flip chain for a primary surface with back
 * buffers. */
HRESULT dd_surface_create(dd_object *dd, const DDSURFACEDESC *desc, LPDIRECTDRAWSURFACE *out) {
  DWORD caps;
  sgfx_format f;
  dd_surface *s;
  HRESULT hr;
  if (!desc || !out || desc->dwSize < sizeof(DDSURFACEDESC))
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  caps = desc->dwFlags & DDSD_CAPS ? desc->ddsCaps.dwCaps : DDSCAPS_OFFSCREENPLAIN;
  if (caps & (DDSCAPS_OVERLAY | DDSCAPS_MODEX | DDSCAPS_LIVEVIDEO | DDSCAPS_HWCODEC))
    return DDERR_INVALIDCAPS;
  /* softgfx keeps every surface in system memory. Programs that ask for
   * video memory get it too: it is the same memory. */
  if (!(caps & DDSCAPS_SYSTEMMEMORY))
    caps |= DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM;
  if (caps & DDSCAPS_PRIMARYSURFACE) {
    DWORD i, n = 0;
    dd_surface *prev;
    if (!dd->coop)
      return DDERR_NOCOOPERATIVELEVELSET;
    if (dd->primary)
      return DDERR_PRIMARYSURFACEALREADYEXISTS;
    if (caps & DDSCAPS_FLIP) {
      if (!(desc->dwFlags & DDSD_BACKBUFFERCOUNT) || desc->dwBackBufferCount == 0)
        return DDERR_INVALIDPARAMS;
      n = desc->dwBackBufferCount;
      if (n > 3)
        return DDERR_INVALIDPARAMS;
    }
    if (!dd->mode_set && dd->hwnd) {
      /* The primary surface is the client area of the window. */
      int w, h;
      sgfx_plat_client_size((sgfx_hwnd)dd->hwnd, &w, &h);
      dd->mode_w = w;
      dd->mode_h = h;
    }
    mode_format(dd, &f);
    caps |= DDSCAPS_VISIBLE;
    if (n)
      caps |= DDSCAPS_FRONTBUFFER;
    s = new_surface(dd, dd->mode_w, dd->mode_h, &f, caps, &hr);
    if (!s)
      return hr;
    prev = s;
    for (i = 0; i < n; i++) {
      DWORD bcaps = (caps & ~(DDSCAPS_PRIMARYSURFACE | DDSCAPS_VISIBLE | DDSCAPS_FRONTBUFFER)) |
                    (i == 0 ? DDSCAPS_BACKBUFFER : 0);
      dd_surface *b = new_surface(dd, dd->mode_w, dd->mode_h, &f, bcaps, &hr);
      if (!b) {
        prev->next = s;
        surf_Release(&s->iface3);
        return hr;
      }
      b->owner = s;
      prev->next = b;
      prev = b;
    }
    if (n)
      prev->next = s;
    dd->primary = s;
    *out = &s->iface1;
    return DD_OK;
  }
  if ((desc->dwFlags & (DDSD_WIDTH | DDSD_HEIGHT)) != (DDSD_WIDTH | DDSD_HEIGHT))
    return DDERR_INVALIDPARAMS;
  if (desc->dwFlags & DDSD_PIXELFORMAT) {
    if (!dd_format_from_pf(&f, &desc->ddpfPixelFormat))
      return DDERR_INVALIDPIXELFORMAT;
  } else if (caps & DDSCAPS_ZBUFFER) {
    sgfx_format_default(&f, desc->dwFlags & DDSD_ZBUFFERBITDEPTH ? (int)desc->dwZBufferBitDepth
                                                                  : 16);
    if (f.bpp != 16 && f.bpp != 24 && f.bpp != 32)
      return DDERR_INVALIDPIXELFORMAT;
    f.rmask = f.gmask = f.bmask = 0;
  } else {
    mode_format(dd, &f);
  }
  s = new_surface(dd, (int)desc->dwWidth, (int)desc->dwHeight, &f, caps, &hr);
  if (!s)
    return hr;
  if ((desc->dwFlags & DDSD_PIXELFORMAT) &&
      (desc->ddpfPixelFormat.dwFlags & DDPF_ALPHAPIXELS) && f.bpp > 8)
    s->amask = desc->ddpfPixelFormat.dwRGBAlphaBitMask;
  if (desc->dwFlags & DDSD_CKSRCBLT) {
    s->ck_src = desc->ddckCKSrcBlt;
    s->ck_flags |= DDCKEY_SRCBLT;
  }
  if (desc->dwFlags & DDSD_CKDESTBLT) {
    s->ck_dst = desc->ddckCKDestBlt;
    s->ck_flags |= DDCKEY_DESTBLT;
  }
  *out = &s->iface1;
  return DD_OK;
}
