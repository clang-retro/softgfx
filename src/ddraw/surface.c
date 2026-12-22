/* surface.c - IDirectDrawSurface (1 to 4 and 7) of softgfx.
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
static const IDirectDrawSurface4Vtbl surf4_vtbl;
static const IDirectDrawSurface7Vtbl surf7_vtbl;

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
  if (vt == (const void *)&surf4_vtbl)
    return (dd_surface *)(void *)((char *)p - offsetof(dd_surface, iface4));
  if (vt == (const void *)&surf7_vtbl)
    return (dd_surface *)(void *)((char *)p - offsetof(dd_surface, iface7));
  return NULL;
}

/* Gives the version 3 pointer of a surface pointer of any version. */
static SURF FAR *to3(const void FAR *p) {
  dd_surface *s = dd_surf(p);
  return s ? &s->iface3 : NULL;
}

/* Calls of IUnknown methods of objects that are not softgfx objects use
 * a table type that is not the type of the object. Clang's function
 * sanitizer must not check these calls. */
#if defined(__clang__)
#define NO_FUNCTION_SANITIZE __attribute__((no_sanitize("function")))
#else
#define NO_FUNCTION_SANITIZE
#endif

/* Adds a reference to an object through its IUnknown methods. */
NO_FUNCTION_SANITIZE static void unknown_add_ref(void *p) {
  ((IUnknown FAR *)p)->lpVtbl->AddRef((IUnknown FAR *)p);
}

/* Removes a reference from an object through its IUnknown methods. */
NO_FUNCTION_SANITIZE static void unknown_release(void *p) {
  ((IUnknown FAR *)p)->lpVtbl->Release((IUnknown FAR *)p);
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
  sgfx_bits_dc_close(s->dc, NULL);
  while (s->priv) {
    dd_private *n = s->priv->next;
    if (s->priv->flags & DDSPD_IUNKNOWNPOINTER)
      unknown_release(s->priv->data);
    else
      free(s->priv->data);
    free(s->priv);
    s->priv = n;
  }
  if (s->ext && dd_ext && dd_ext->surf_free)
    dd_ext->surf_free(s);
  if (s->zbuffer)
    s->zbuffer->iface3.lpVtbl->Release(&s->zbuffer->iface3);
  if (s->pal)
    s->pal->iface.lpVtbl->Release(&s->pal->iface);
  if (s->clipper)
    s->clipper->iface.lpVtbl->Release(&s->clipper->iface);
  if (s->dup_of)
    s->dup_of->iface3.lpVtbl->Release(&s->dup_of->iface3);
  if (s->dd) {
    dd_surface **pp = &s->dd->surfaces;
    while (*pp && *pp != s)
      pp = &(*pp)->all_next;
    if (*pp)
      *pp = s->all_next;
    if (s->dd->primary == s)
      s->dd->primary = NULL;
  }
  sgfx_big_free(s->mem);
  sgfx_big_free(s->depth_mem);
  free(s);
}

/* Gives the surface for IUnknown and IDirectDrawSurface 1 to 4 and 7. */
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
  else if (dd_guid_equal(g, &IID_IDirectDrawSurface4))
    *ppv = &s->iface4;
  else if (dd_guid_equal(g, &IID_IDirectDrawSurface7))
    *ppv = &s->iface7;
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

/* Reads a color key range to lo and hi. A high value below the low
 * value is the low value. */
static void key_range(const DDCOLORKEY *k, uint32_t *lo, uint32_t *hi) {
  *lo = k->dwColorSpaceLowValue;
  *hi = k->dwColorSpaceHighValue;
  if (*hi < *lo)
    *hi = *lo;
}

/* Sets the source and destination color keys of fx from the blit flags.
 * ovr_src and ovr_dst are the keys of DDBLT_KEYSRCOVERRIDE and
 * DDBLT_KEYDESTOVERRIDE (NULL when there is no DDBLTFX). Gives DD_OK or
 * an error. */
static HRESULT blit_keys(const dd_surface *d, const dd_surface *s, int src_key, int dst_key,
                         const DDCOLORKEY *ovr_src, const DDCOLORKEY *ovr_dst, sgfx_blit_fx *fx) {
  if (src_key == 2) {
    if (!ovr_src)
      return DDERR_INVALIDPARAMS;
    key_range(ovr_src, &fx->src_lo, &fx->src_hi);
    fx->src_key = 1;
  } else if (src_key) {
    if (!(s->ck_flags & DDCKEY_SRCBLT))
      return DDERR_COLORKEYNOTSET;
    key_range(&s->ck_src, &fx->src_lo, &fx->src_hi);
    fx->src_key = 1;
  }
  if (dst_key == 2) {
    if (!ovr_dst)
      return DDERR_INVALIDPARAMS;
    key_range(ovr_dst, &fx->dst_lo, &fx->dst_hi);
    fx->dst_key = 1;
  } else if (dst_key) {
    if (!(d->ck_flags & DDCKEY_DESTBLT))
      return DDERR_COLORKEYNOTSET;
    key_range(&d->ck_dst, &fx->dst_lo, &fx->dst_hi);
    fx->dst_key = 1;
  }
  return DD_OK;
}

/* Gives DD_OK when softgfx can copy the pixels of s to d: two color
 * surfaces, or two Z-buffers of the same format. */
static HRESULT blit_formats(const dd_surface *d, const dd_surface *s) {
  if ((d->caps ^ s->caps) & DDSCAPS_ZBUFFER)
    return DDERR_INVALIDPIXELFORMAT;
  if ((d->caps & DDSCAPS_ZBUFFER) && !sgfx_format_equal(&d->bits.fmt, &s->bits.fmt))
    return DDERR_INVALIDPIXELFORMAT;
  return DD_OK;
}

/* Copies, stretches or fills. A copy can change the pixel format and
 * can use a source color key, a destination color key, or both. */
static HRESULT STDMETHODCALLTYPE surf_Blt(SURF FAR *This, LPRECT dst_rect, LPDIRECTDRAWSURFACE3 src_if,
                                          LPRECT src_rect, DWORD flags, LPDDBLTFX fx) {
  dd_surface *d = DD_SURF(This), *s = DD_SURF(src_if);
  sgfx_irect dr, sr;
  sgfx_blit_fx bf;
  HRESULT hr;
  DD_SYNC(d);
  if (s)
    DD_SYNC(s);
  if (!rect_of(d, dst_rect, &dr))
    return DDERR_INVALIDRECT;
  if (d->locks)
    return DDERR_SURFACEBUSY;
  /* The emulation layer of DirectX also does not do these. */
  if (flags & (DDBLT_ROTATIONANGLE | DDBLT_ZBUFFER | DDBLT_ALPHADEST | DDBLT_ALPHASRC))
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
  hr = blit_formats(d, s);
  if (FAILED(hr))
    return hr;
  memset(&bf, 0, sizeof(bf));
  hr = blit_keys(d, s, flags & DDBLT_KEYSRCOVERRIDE ? 2 : (flags & DDBLT_KEYSRC) != 0,
                 flags & DDBLT_KEYDESTOVERRIDE ? 2 : (flags & DDBLT_KEYDEST) != 0,
                 fx ? &fx->ddckSrcColorkey : NULL, fx ? &fx->ddckDestColorkey : NULL, &bf);
  if (FAILED(hr))
    return hr;
  if ((flags & DDBLT_DDFX) && fx) {
    if (fx->dwDDFX & DDBLTFX_MIRRORLEFTRIGHT)
      bf.mirror |= 1;
    if (fx->dwDDFX & DDBLTFX_MIRRORUPDOWN)
      bf.mirror |= 2;
    if (fx->dwDDFX & DDBLTFX_ROTATE180)
      bf.mirror ^= 3;
  }
  bf.src_amask = s->amask;
  bf.dst_amask = d->amask;
  sgfx_blit(&d->bits, &dr, &s->bits, &sr, &bf);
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

/* Copies without a change of size, with an optional source or
 * destination color key. The copy can change the pixel format. */
static HRESULT STDMETHODCALLTYPE surf_BltFast(SURF FAR *This, DWORD x, DWORD y,
                                              LPDIRECTDRAWSURFACE3 src_if, LPRECT src_rect,
                                              DWORD trans) {
  dd_surface *d = DD_SURF(This), *s = DD_SURF(src_if);
  sgfx_irect sr, dr;
  sgfx_blit_fx bf;
  HRESULT hr;
  DD_SYNC(d);
  if (s)
    DD_SYNC(s);
  if (!s || !rect_of(s, src_rect, &sr))
    return DDERR_INVALIDPARAMS;
  if (d->locks || s->locks)
    return DDERR_SURFACEBUSY;
  /* BltFast takes one of the two keys. */
  if ((trans & DDBLTFAST_SRCCOLORKEY) && (trans & DDBLTFAST_DESTCOLORKEY))
    return DDERR_INVALIDPARAMS;
  hr = blit_formats(d, s);
  if (FAILED(hr))
    return hr;
  if ((long)x + sr.w > d->bits.width || (long)y + sr.h > d->bits.height || sr.x < 0 || sr.y < 0 ||
      sr.x + sr.w > s->bits.width || sr.y + sr.h > s->bits.height)
    return DDERR_INVALIDRECT;
  memset(&bf, 0, sizeof(bf));
  hr = blit_keys(d, s, (trans & DDBLTFAST_SRCCOLORKEY) != 0, (trans & DDBLTFAST_DESTCOLORKEY) != 0,
                 NULL, NULL, &bf);
  if (FAILED(hr))
    return hr;
  bf.src_amask = s->amask;
  bf.dst_amask = d->amask;
  dr.x = (int)x;
  dr.y = (int)y;
  dr.w = sr.w;
  dr.h = sr.h;
  sgfx_blit(&d->bits, &dr, &s->bits, &sr, &bf);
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

/* Gives a GDI DC on the pixels of the surface (Win32 only), until
 * ReleaseDC. The surface is locked while the DC is open. */
static HRESULT STDMETHODCALLTYPE surf_GetDC(SURF FAR *This, HDC FAR *hdc) {
  dd_surface *s = DD_SURF(This);
  void *h = NULL;
  if (!hdc)
    return DDERR_INVALIDPARAMS;
  *hdc = 0;
  if (s->dc)
    return DDERR_DCALREADYCREATED;
  if (s->locks)
    return DDERR_SURFACEBUSY;
  DD_SYNC(s);
  s->dc = sgfx_bits_dc_open(&s->bits, &h);
  if (!s->dc)
    return DDERR_CANTCREATEDC;
  s->locks++;
  *hdc = (HDC)(uintptr_t)h;
  return DD_OK;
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

/* Writes the pixels of the DC of GetDC to the surface and closes it. */
static HRESULT STDMETHODCALLTYPE surf_ReleaseDC(SURF FAR *This, HDC hdc) {
  dd_surface *s = DD_SURF(This);
  (void)hdc;
  if (!s->dc)
    return DDERR_NODC;
  sgfx_bits_dc_close(s->dc, &s->bits);
  s->dc = NULL;
  s->locks--;
  present_if_primary(s);
  return DD_OK;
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

/* The functions that each table of versions 1, 2, 4 and 7 has. Each one
 * changes the surface pointers to version 3 and calls the version 3
 * function. I is the interface type, S is the surface pointer type and M
 * is the field of the interface in dd_surface. */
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
  /* Flips the chain. */                                                                           \
  static HRESULT STDMETHODCALLTYPE surf##V##_Flip(I FAR *This, S o, DWORD f) {                     \
    return surf_Flip(to3(This), to3(o), f);                                                        \
  }                                                                                                \
  /* Gives the blit status. */                                                                     \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetBltStatus(I FAR *This, DWORD f) {                  \
    return surf_GetBltStatus(to3(This), f);                                                        \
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
  /* Tells if the surface memory is lost. */                                                       \
  static HRESULT STDMETHODCALLTYPE surf##V##_IsLost(I FAR *This) {                                 \
    return surf_IsLost(to3(This));                                                                 \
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

/* The functions of the tables of versions 1 and 2 that use DDSURFACEDESC
 * and DDSCAPS. */
#define SURF_OLD_THUNKS(V, I, S, M)                                                                \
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
  /* Gives the back buffer as a pointer of the same version. */                                    \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetAttachedSurface(I FAR *This, LPDDSCAPS c,          \
                                                                S FAR *out) {                      \
    LPDIRECTDRAWSURFACE3 o = NULL;                                                                 \
    HRESULT hr = surf_GetAttachedSurface(to3(This), c, out ? &o : NULL);                           \
    if (out)                                                                                       \
      *out = o ? &dd_surf(o)->M : NULL;                                                            \
    return hr;                                                                                     \
  }                                                                                                \
  /* Gives the caps. */                                                                            \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetCaps(I FAR *This, LPDDSCAPS c) {                   \
    return surf_GetCaps(to3(This), c);                                                             \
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
  /* Locks the surface memory. */                                                                  \
  static HRESULT STDMETHODCALLTYPE surf##V##_Lock(I FAR *This, LPRECT r, LPDDSURFACEDESC d,        \
                                                  DWORD f, HANDLE e) {                             \
    return surf_Lock(to3(This), r, d, f, e);                                                       \
  }                                                                                                \
  /* Unlocks the surface memory. */                                                                \
  static HRESULT STDMETHODCALLTYPE surf##V##_Unlock(I FAR *This, LPVOID p) {                       \
    return surf_Unlock(to3(This), p);                                                              \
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
SURF_OLD_THUNKS(1, IDirectDrawSurface, LPDIRECTDRAWSURFACE, iface1)
SURF_THUNKS(2, IDirectDrawSurface2, LPDIRECTDRAWSURFACE2, iface2)
SURF_OLD_THUNKS(2, IDirectDrawSurface2, LPDIRECTDRAWSURFACE2, iface2)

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

/* ---- Versions 4 and 7 (DirectX 6 and 7) ---- */

/* DDSURFACEDESC2 has the fields of DDSURFACEDESC at the same offsets up
 * to ddsCaps. */
typedef char dd_desc_check[offsetof(DDSURFACEDESC, ddsCaps) == offsetof(DDSURFACEDESC2, ddsCaps)
                               ? 1
                               : -1];

/* Fills the DirectX 6 description d2 from the description d1 and the
 * caps2 of the surface. */
void dd_desc2_from_desc1(DDSURFACEDESC2 *d2, const DDSURFACEDESC *d1, DWORD caps2) {
  memset(d2, 0, sizeof(*d2));
  memcpy(d2, d1, offsetof(DDSURFACEDESC, ddsCaps));
  d2->dwSize = sizeof(*d2);
  d2->ddsCaps.dwCaps = d1->ddsCaps.dwCaps;
  d2->ddsCaps.dwCaps2 = caps2;
  /* DDSURFACEDESC2 has the depth of a Z-buffer in its pixel format. */
  if (d2->dwFlags & DDSD_ZBUFFERBITDEPTH) {
    d2->dwFlags &= ~DDSD_ZBUFFERBITDEPTH;
    d2->dwMipMapCount = 0;
  }
}

/* Fills the description d1 from the DirectX 6 description d2. A Z-buffer
 * pixel format becomes DDSD_ZBUFFERBITDEPTH. */
void dd_desc1_from_desc2(DDSURFACEDESC *d1, const DDSURFACEDESC2 *d2) {
  memset(d1, 0, sizeof(*d1));
  memcpy(d1, d2, offsetof(DDSURFACEDESC, ddsCaps));
  d1->dwSize = sizeof(*d1);
  d1->ddsCaps.dwCaps = d2->ddsCaps.dwCaps;
  d1->dwFlags &= ~(DDSD_TEXTURESTAGE | DDSD_FVF | DDSD_SRCVBHANDLE | DDSD_DEPTH);
  if ((d1->dwFlags & DDSD_PIXELFORMAT) && (d1->ddpfPixelFormat.dwFlags & DDPF_ZBUFFER)) {
    d1->dwFlags = (d1->dwFlags & ~DDSD_PIXELFORMAT) | DDSD_ZBUFFERBITDEPTH;
    d1->dwZBufferBitDepth = d2->ddpfPixelFormat.dwZBufferBitDepth;
  }
}

/* Makes a surface from a DirectX 6 description. */
HRESULT dd_surface_create2(dd_object *dd, const DDSURFACEDESC2 *desc, dd_surface **out) {
  DDSURFACEDESC d1;
  LPDIRECTDRAWSURFACE s = NULL;
  HRESULT hr;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!desc || desc->dwSize < sizeof(DDSURFACEDESC2))
    return DDERR_INVALIDPARAMS;
  dd_desc1_from_desc2(&d1, desc);
  hr = dd_surface_create(dd, &d1, &s);
  if (FAILED(hr))
    return hr;
  *out = dd_surf(s);
  if (desc->dwFlags & DDSD_CAPS)
    (*out)->caps2 = desc->ddsCaps.dwCaps2;
  return DD_OK;
}

/* Gives the description of the surface s in the DirectX 6 form. */
static void describe2(const dd_surface *s, DDSURFACEDESC2 *d2) {
  DDSURFACEDESC d1;
  describe(s, &d1);
  dd_desc2_from_desc1(d2, &d1, s->caps2);
}

/* Gives the caps of the surface s in the DirectX 6 form. */
static HRESULT get_caps2(dd_surface *s, LPDDSCAPS2 caps) {
  if (!caps)
    return DDERR_INVALIDPARAMS;
  memset(caps, 0, sizeof(*caps));
  caps->dwCaps = s->caps;
  caps->dwCaps2 = s->caps2;
  return DD_OK;
}

/* Gives the description of the surface s in the DirectX 6 form. */
static HRESULT get_desc2(dd_surface *s, LPDDSURFACEDESC2 d) {
  if (!d || d->dwSize < sizeof(DDSURFACEDESC2))
    return DDERR_INVALIDPARAMS;
  describe2(s, d);
  return DD_OK;
}

/* Locks the surface s and gives the DirectX 6 description. */
static HRESULT lock2(dd_surface *s, LPRECT r, LPDDSURFACEDESC2 d, DWORD flags, HANDLE e) {
  DDSURFACEDESC d1;
  HRESULT hr;
  if (!d || d->dwSize < sizeof(DDSURFACEDESC2))
    return DDERR_INVALIDPARAMS;
  memset(&d1, 0, sizeof(d1));
  d1.dwSize = sizeof(d1);
  hr = surf_Lock(&s->iface3, r, &d1, flags, e);
  if (SUCCEEDED(hr))
    dd_desc2_from_desc1(d, &d1, s->caps2);
  return hr;
}

/* Changes the memory of the surface s (the DirectX 6 form). */
static HRESULT set_desc2(dd_surface *s, LPDDSURFACEDESC2 d, DWORD flags) {
  DDSURFACEDESC d1;
  if (!d)
    return DDERR_INVALIDPARAMS;
  dd_desc1_from_desc2(&d1, d);
  return surf_SetSurfaceDesc(&s->iface3, &d1, flags);
}

/* Gives the attached surface of s for the DirectX 6 caps, as a version 3
 * pointer. */
static HRESULT get_attached2(dd_surface *s, LPDDSCAPS2 caps, LPDIRECTDRAWSURFACE3 FAR *out) {
  DDSCAPS c;
  if (!caps)
    return DDERR_INVALIDPARAMS;
  c.dwCaps = caps->dwCaps;
  return surf_GetAttachedSurface(&s->iface3, &c, out);
}

/* Gives the private data item of s with the tag, or NULL. */
static dd_private *find_private(dd_surface *s, const GUID *tag) {
  dd_private *p;
  for (p = s->priv; p; p = p->next)
    if (dd_guid_equal(&p->tag, tag))
      return p;
  return NULL;
}

/* Removes the private data item of s with the tag. Gives DD_OK, or
 * DDERR_NOTFOUND. */
static HRESULT free_private(dd_surface *s, const GUID *tag) {
  dd_private **pp;
  for (pp = &s->priv; *pp; pp = &(*pp)->next) {
    dd_private *p = *pp;
    if (dd_guid_equal(&p->tag, tag)) {
      *pp = p->next;
      if (p->flags & DDSPD_IUNKNOWNPOINTER)
        unknown_release(p->data);
      else
        free(p->data);
      free(p);
      return DD_OK;
    }
  }
  return DDERR_NOTFOUND;
}

/* Keeps size bytes of data (or an IUnknown pointer) with the tag. */
static HRESULT set_private(dd_surface *s, const GUID *tag, LPVOID data, DWORD size, DWORD flags) {
  dd_private *p;
  if (!tag || !data)
    return DDERR_INVALIDPARAMS;
  if ((flags & DDSPD_IUNKNOWNPOINTER) && size != sizeof(IUnknown FAR *))
    return DDERR_INVALIDPARAMS;
  p = (dd_private *)calloc(1, sizeof(*p));
  if (!p)
    return DDERR_OUTOFMEMORY;
  if (flags & DDSPD_IUNKNOWNPOINTER) {
    p->data = data;
    unknown_add_ref(data);
  } else {
    p->data = malloc(size ? size : 1);
    if (!p->data) {
      free(p);
      return DDERR_OUTOFMEMORY;
    }
    memcpy(p->data, data, size);
  }
  free_private(s, tag);
  p->tag = *tag;
  p->flags = flags;
  p->size = size;
  p->serial = s->serial;
  p->next = s->priv;
  s->priv = p;
  return DD_OK;
}

/* Copies the private data with the tag to data. *size is the size of
 * data; the call sets it to the size of the private data. */
static HRESULT get_private(dd_surface *s, const GUID *tag, LPVOID data, LPDWORD size) {
  dd_private *p;
  if (!tag || !size)
    return DDERR_INVALIDPARAMS;
  p = find_private(s, tag);
  if (!p)
    return DDERR_NOTFOUND;
  if ((p->flags & DDSPD_VOLATILE) && p->serial != s->serial)
    return DDERR_EXPIRED;
  if (*size < p->size || !data) {
    *size = p->size;
    return DDERR_MOREDATA;
  }
  *size = p->size;
  if (p->flags & DDSPD_IUNKNOWNPOINTER) {
    *(void **)data = p->data;
    unknown_add_ref(p->data);
  } else {
    memcpy(data, p->data, p->size);
  }
  return DD_OK;
}

/* The functions of the tables of versions 4 and 7 that use
 * DDSURFACEDESC2 and DDSCAPS2. CB is the type of the callback and DM is
 * the field of the DirectDraw interface in dd_object. */
#define SURF_NEW_THUNKS(V, I, S, M, CB, DM)                                                        \
  /* Calls cb for the next surface of the flip chain. */                                           \
  static HRESULT STDMETHODCALLTYPE surf##V##_EnumAttachedSurfaces(I FAR *This, LPVOID c, CB cb) {  \
    dd_surface *s = dd_surf(This);                                                                 \
    DDSURFACEDESC2 d;                                                                              \
    if (!cb)                                                                                       \
      return DDERR_INVALIDPARAMS;                                                                  \
    if (s->next && s->next != front_of(s)) {                                                       \
      describe2(s->next, &d);                                                                      \
      surf_AddRef(&s->next->iface3);                                                               \
      cb(&s->next->M, &d, c);                                                                      \
    }                                                                                              \
    return DD_OK;                                                                                  \
  }                                                                                                \
  /* Overlays are not supported. */                                                                \
  static HRESULT STDMETHODCALLTYPE surf##V##_EnumOverlayZOrders(I FAR *This, DWORD f, LPVOID c,    \
                                                                CB cb) {                           \
    (void)This;                                                                                    \
    (void)f;                                                                                       \
    (void)c;                                                                                       \
    (void)cb;                                                                                      \
    return DDERR_NOTAOVERLAYSURFACE;                                                               \
  }                                                                                                \
  /* Gives the attached surface as a pointer of the same version. */                               \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetAttachedSurface(I FAR *This, LPDDSCAPS2 c,         \
                                                                S FAR *out) {                      \
    LPDIRECTDRAWSURFACE3 o = NULL;                                                                 \
    HRESULT hr;                                                                                    \
    if (!out)                                                                                      \
      return DDERR_INVALIDPARAMS;                                                                  \
    hr = get_attached2(dd_surf(This), c, &o);                                                      \
    *out = o ? &dd_surf(o)->M : NULL;                                                              \
    return hr;                                                                                     \
  }                                                                                                \
  /* Gives the caps. */                                                                            \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetCaps(I FAR *This, LPDDSCAPS2 c) {                  \
    return get_caps2(dd_surf(This), c);                                                            \
  }                                                                                                \
  /* Gives the surface description. */                                                             \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetSurfaceDesc(I FAR *This, LPDDSURFACEDESC2 d) {     \
    return get_desc2(dd_surf(This), d);                                                            \
  }                                                                                                \
  /* The surface is made by CreateSurface. */                                                      \
  static HRESULT STDMETHODCALLTYPE surf##V##_Initialize(I FAR *This, LPDIRECTDRAW dd,              \
                                                        LPDDSURFACEDESC2 d) {                      \
    (void)This;                                                                                    \
    (void)dd;                                                                                      \
    (void)d;                                                                                       \
    return DDERR_ALREADYINITIALIZED;                                                               \
  }                                                                                                \
  /* Locks the surface memory. */                                                                  \
  static HRESULT STDMETHODCALLTYPE surf##V##_Lock(I FAR *This, LPRECT r, LPDDSURFACEDESC2 d,       \
                                                  DWORD f, HANDLE e) {                             \
    return lock2(dd_surf(This), r, d, f, e);                                                       \
  }                                                                                                \
  /* Unlocks the surface memory. */                                                                \
  static HRESULT STDMETHODCALLTYPE surf##V##_Unlock(I FAR *This, LPRECT r) {                       \
    return surf_Unlock(to3(This), r);                                                              \
  }                                                                                                \
  /* Gives the DirectDraw interface of the same version. */                                        \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetDDInterface(I FAR *This, LPVOID FAR *out) {        \
    dd_surface *s = dd_surf(This);                                                                 \
    if (!out)                                                                                      \
      return DDERR_INVALIDPARAMS;                                                                  \
    *out = NULL;                                                                                   \
    if (!s->dd)                                                                                    \
      return DDERR_INVALIDOBJECT;                                                                  \
    s->dd->DM.lpVtbl->AddRef(&s->dd->DM);                                                          \
    *out = &s->dd->DM;                                                                             \
    return DD_OK;                                                                                  \
  }                                                                                                \
  /* Locks the memory pages. */                                                                    \
  static HRESULT STDMETHODCALLTYPE surf##V##_PageLock(I FAR *This, DWORD f) {                      \
    return surf_PageLock(to3(This), f);                                                            \
  }                                                                                                \
  /* Unlocks the memory pages. */                                                                  \
  static HRESULT STDMETHODCALLTYPE surf##V##_PageUnlock(I FAR *This, DWORD f) {                    \
    return surf_PageUnlock(to3(This), f);                                                          \
  }                                                                                                \
  /* Changes the memory of the surface. */                                                         \
  static HRESULT STDMETHODCALLTYPE surf##V##_SetSurfaceDesc(I FAR *This, LPDDSURFACEDESC2 d,       \
                                                            DWORD f) {                             \
    return set_desc2(dd_surf(This), d, f);                                                         \
  }                                                                                                \
  /* Keeps private data with a tag. */                                                             \
  static HRESULT STDMETHODCALLTYPE surf##V##_SetPrivateData(I FAR *This, REFGUID t, LPVOID d,      \
                                                            DWORD n, DWORD f) {                    \
    return set_private(dd_surf(This), (const GUID *)t, d, n, f);                                   \
  }                                                                                                \
  /* Gives private data. */                                                                        \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetPrivateData(I FAR *This, REFGUID t, LPVOID d,      \
                                                            LPDWORD n) {                           \
    return get_private(dd_surf(This), (const GUID *)t, d, n);                                      \
  }                                                                                                \
  /* Removes private data. */                                                                      \
  static HRESULT STDMETHODCALLTYPE surf##V##_FreePrivateData(I FAR *This, REFGUID t) {             \
    if (!t)                                                                                        \
      return DDERR_INVALIDPARAMS;                                                                  \
    return free_private(dd_surf(This), (const GUID *)t);                                           \
  }                                                                                                \
  /* Gives a value that changes after each change of the surface. */                               \
  static HRESULT STDMETHODCALLTYPE surf##V##_GetUniquenessValue(I FAR *This, LPDWORD v) {          \
    if (!v)                                                                                        \
      return DDERR_INVALIDPARAMS;                                                                  \
    *v = (DWORD)dd_surf(This)->serial;                                                             \
    return DD_OK;                                                                                  \
  }                                                                                                \
  /* Changes the uniqueness value. */                                                              \
  static HRESULT STDMETHODCALLTYPE surf##V##_ChangeUniquenessValue(I FAR *This) {                  \
    dd_surf(This)->serial++;                                                                       \
    return DD_OK;                                                                                  \
  }

/* The entries of the tables of versions 4 and 7 after SURF_ENTRIES. */
#define SURF_NEW_ENTRIES(V)                                                                        \
  surf##V##_GetDDInterface, surf##V##_PageLock, surf##V##_PageUnlock, surf##V##_SetSurfaceDesc,    \
      surf##V##_SetPrivateData, surf##V##_GetPrivateData, surf##V##_FreePrivateData,               \
      surf##V##_GetUniquenessValue, surf##V##_ChangeUniquenessValue

SURF_THUNKS(4, IDirectDrawSurface4, LPDIRECTDRAWSURFACE4, iface4)
SURF_NEW_THUNKS(4, IDirectDrawSurface4, LPDIRECTDRAWSURFACE4, iface4, LPDDENUMSURFACESCALLBACK2,
                iface4)
SURF_THUNKS(7, IDirectDrawSurface7, LPDIRECTDRAWSURFACE7, iface7)
SURF_NEW_THUNKS(7, IDirectDrawSurface7, LPDIRECTDRAWSURFACE7, iface7, LPDDENUMSURFACESCALLBACK7,
                iface7)

/* IDirectDrawSurface7::SetPriority: keeps the priority of a managed
 * texture. softgfx does not use it. */
static HRESULT STDMETHODCALLTYPE surf7_SetPriority(IDirectDrawSurface7 FAR *This, DWORD p) {
  dd_surf(This)->priority = p;
  return DD_OK;
}

/* IDirectDrawSurface7::GetPriority. */
static HRESULT STDMETHODCALLTYPE surf7_GetPriority(IDirectDrawSurface7 FAR *This, LPDWORD p) {
  if (!p)
    return DDERR_INVALIDPARAMS;
  *p = dd_surf(This)->priority;
  return DD_OK;
}

/* IDirectDrawSurface7::SetLOD: keeps the first mipmap level of a managed
 * texture. softgfx does not use it. */
static HRESULT STDMETHODCALLTYPE surf7_SetLOD(IDirectDrawSurface7 FAR *This, DWORD lod) {
  dd_surf(This)->lod = lod;
  return DD_OK;
}

/* IDirectDrawSurface7::GetLOD. */
static HRESULT STDMETHODCALLTYPE surf7_GetLOD(IDirectDrawSurface7 FAR *This, LPDWORD lod) {
  if (!lod)
    return DDERR_INVALIDPARAMS;
  *lod = dd_surf(This)->lod;
  return DD_OK;
}

static const IDirectDrawSurface4Vtbl surf4_vtbl = {SURF_ENTRIES(4), SURF_NEW_ENTRIES(4)};

static const IDirectDrawSurface7Vtbl surf7_vtbl = {
    SURF_ENTRIES(7),   SURF_NEW_ENTRIES(7), surf7_SetPriority,
    surf7_GetPriority, surf7_SetLOD,        surf7_GetLOD,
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
  s->iface4.lpVtbl = (void *)&surf4_vtbl;
  s->iface7.lpVtbl = (void *)&surf7_vtbl;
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
  if (dd) {
    s->all_next = dd->surfaces;
    dd->surfaces = s;
  }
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

/* The object dd is freed: its surfaces forget it. */
void dd_surfaces_orphan(dd_object *dd) {
  dd_surface *s = dd->surfaces;
  while (s) {
    dd_surface *n = s->all_next;
    s->dd = NULL;
    s->all_next = NULL;
    s = n;
  }
  dd->surfaces = NULL;
}

/* Gives 1 when the pixel formats a and b are the same. */
static int pf_equal(const DDPIXELFORMAT *a, const DDPIXELFORMAT *b) {
  const DWORD kinds = DDPF_RGB | DDPF_PALETTEINDEXED8 | DDPF_ZBUFFER | DDPF_ALPHAPIXELS;
  if ((a->dwFlags & kinds) != (b->dwFlags & kinds) || a->dwRGBBitCount != b->dwRGBBitCount)
    return 0;
  if (a->dwFlags & DDPF_PALETTEINDEXED8)
    return 1;
  return a->dwRBitMask == b->dwRBitMask && a->dwGBitMask == b->dwGBitMask &&
         a->dwBBitMask == b->dwBBitMask && a->dwRGBAlphaBitMask == b->dwRGBAlphaBitMask;
}

/* Gives 1 when the two color keys are the same. */
static int key_equal(const DDCOLORKEY *a, const DDCOLORKEY *b) {
  return a->dwColorSpaceLowValue == b->dwColorSpaceLowValue &&
         a->dwColorSpaceHighValue == b->dwColorSpaceHighValue;
}

/* Gives 1 when the description d of a surface agrees with each field of
 * the filter f that f->dwFlags names. The caps of f must all be in d. */
static int desc_matches(const DDSURFACEDESC2 *d, const DDSURFACEDESC2 *f) {
  DWORD w = f->dwFlags;
  if ((w & ~d->dwFlags) & (DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_CKSRCBLT |
                           DDSD_CKDESTBLT | DDSD_BACKBUFFERCOUNT))
    return 0;
  if ((w & DDSD_WIDTH) && f->dwWidth != d->dwWidth)
    return 0;
  if ((w & DDSD_HEIGHT) && f->dwHeight != d->dwHeight)
    return 0;
  if ((w & DDSD_CAPS) && ((f->ddsCaps.dwCaps & ~d->ddsCaps.dwCaps) ||
                          (f->ddsCaps.dwCaps2 & ~d->ddsCaps.dwCaps2)))
    return 0;
  if ((w & DDSD_PIXELFORMAT) && !pf_equal(&f->ddpfPixelFormat, &d->ddpfPixelFormat))
    return 0;
  if ((w & DDSD_CKSRCBLT) && !key_equal(&f->ddckCKSrcBlt, &d->ddckCKSrcBlt))
    return 0;
  if ((w & DDSD_CKDESTBLT) && !key_equal(&f->ddckCKDestBlt, &d->ddckCKDestBlt))
    return 0;
  if ((w & DDSD_BACKBUFFERCOUNT) && f->dwBackBufferCount != d->dwBackBufferCount)
    return 0;
  return 1;
}

/* Lists the surfaces of dd, or makes a surface from the filter. With
 * DDENUMSURFACES_DOESEXIST, each callback gets a surface that exists
 * and that agrees (MATCH), does not agree (NOMATCH) or any (ALL). With
 * DDENUMSURFACES_CANBECREATED and MATCH, the callback gets one new
 * surface made from the filter, when softgfx can make it. */
HRESULT dd_enum_surfaces(dd_object *dd, DWORD flags, const DDSURFACEDESC2 *filter, dd_enum_fn fn,
                         void *ctx) {
  DWORD how = flags & (DDENUMSURFACES_ALL | DDENUMSURFACES_MATCH | DDENUMSURFACES_NOMATCH);
  DDSURFACEDESC2 d;
  dd_surface **list, *s;
  long n = 0, i;
  if (!fn || (how != DDENUMSURFACES_ALL && how != DDENUMSURFACES_MATCH &&
              how != DDENUMSURFACES_NOMATCH))
    return DDERR_INVALIDPARAMS;
  if (flags & DDENUMSURFACES_CANBECREATED) {
    dd_surface *ns = NULL;
    if ((flags & DDENUMSURFACES_DOESEXIST) || how != DDENUMSURFACES_MATCH || !filter)
      return DDERR_INVALIDPARAMS;
    if (FAILED(dd_surface_create2(dd, filter, &ns)) || !ns)
      return DD_OK;
    describe2(ns, &d);
    fn(ctx, ns, &d);
    return DD_OK;
  }
  if (!(flags & DDENUMSURFACES_DOESEXIST))
    return DDERR_INVALIDPARAMS;
  if (how != DDENUMSURFACES_ALL && !filter)
    return DDERR_INVALIDPARAMS;
  /* Take the list first: the callbacks can release surfaces. */
  for (s = dd->surfaces; s; s = s->all_next)
    n++;
  if (!n)
    return DD_OK;
  list = (dd_surface **)malloc((size_t)n * sizeof(*list));
  if (!list)
    return DDERR_OUTOFMEMORY;
  n = 0;
  for (s = dd->surfaces; s; s = s->all_next) {
    describe2(s, &d);
    if (how == DDENUMSURFACES_ALL || desc_matches(&d, filter) == (how == DDENUMSURFACES_MATCH)) {
      front_of(s)->ref++;
      list[n++] = s;
    }
  }
  for (i = 0; i < n; i++) {
    describe2(list[i], &d);
    if (fn(ctx, list[i], &d) == DDENUMRET_CANCEL) {
      /* Give back the references of the surfaces that are left. */
      while (++i < n)
        surf_Release(&list[i]->iface3);
      break;
    }
  }
  free(list);
  return DD_OK;
}

/* Makes a duplicate of s: a new surface object with the memory, the
 * format, the caps, the color keys and the palette of s. */
HRESULT dd_surface_duplicate(dd_surface *s, dd_surface **out) {
  const DWORD chain = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_BACKBUFFER |
                      DDSCAPS_FRONTBUFFER | DDSCAPS_COMPLEX | DDSCAPS_MIPMAP;
  dd_surface *n;
  HRESULT hr;
  *out = NULL;
  if ((s->caps & chain) || s->ext)
    return DDERR_CANTDUPLICATE;
  /* A duplicate of a duplicate uses the first surface. */
  if (s->dup_of)
    s = s->dup_of;
  n = new_surface(s->dd, 1, 1, &s->bits.fmt, s->caps, &hr);
  if (!n)
    return hr;
  sgfx_big_free(n->mem);
  n->mem = NULL;
  n->bits = s->bits;
  n->ck_flags = s->ck_flags;
  n->ck_src = s->ck_src;
  n->ck_dst = s->ck_dst;
  n->amask = s->amask;
  n->caps2 = s->caps2;
  if (s->pal) {
    s->pal->iface.lpVtbl->AddRef(&s->pal->iface);
    n->pal = s->pal;
  }
  front_of(s)->ref++;
  n->dup_of = s;
  *out = n;
  return DD_OK;
}
