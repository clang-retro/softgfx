/* texture.c - the IDirect3DTexture2 interface of softgfx and the
 * texture handles.
 *
 * A texture is a DirectDraw surface. softgfx sends the pixels of the
 * surface to softgl when a device uses the texture and the pixels
 * changed (the serial of the surface).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* The texture handles: handle h is entry h - 1. */
static d3d_texture **handles;
static DWORD nhandles;

/* Gives the texture of an IDirect3DTexture2 pointer. */
#define TEX(p) ((d3d_texture *)(void *)(p))

/* Gives the texture of a handle, or NULL. */
d3d_texture *d3d_texture_get(D3DTEXTUREHANDLE h) {
  if (!h || h > nhandles)
    return NULL;
  return handles[h - 1];
}

/* Puts the texture t in the handle table at its handle. */
void d3d_texture_rehandle(d3d_texture *t) {
  if (t->handle && t->handle <= nhandles)
    handles[t->handle - 1] = t;
}

/* Gives a free handle for t. Gives 0 when no memory is available. */
static D3DTEXTUREHANDLE new_handle(d3d_texture *t) {
  DWORD i;
  d3d_texture **n;
  for (i = 0; i < nhandles; i++)
    if (!handles[i]) {
      handles[i] = t;
      return i + 1;
    }
  n = (d3d_texture **)realloc(handles, (size_t)(nhandles + 16) * sizeof(*n));
  if (!n)
    return 0;
  memset(n + nhandles, 0, 16 * sizeof(*n));
  handles = n;
  handles[nhandles] = t;
  nhandles += 16;
  return i + 1;
}

/* Gives the smallest power of two that is n or more, at most
 * D3D_MAX_TEX. */
static int pow2(int n) {
  int p = 1;
  while (p < n && p < D3D_MAX_TEX)
    p <<= 1;
  return p;
}

/* Sends the pixels of the surface of t to the bound texture. Changes
 * the size to powers of two when necessary (nearest pixel). */
static void upload(d3d_texture *t, int keyed) {
  dd_surface *s = t->surf;
  const sgfx_bits *b = &s->bits;
  const sgfx_rgb *pal = b->pal;
  uint32_t amask = s->amask, *buf;
  uint32_t klo = s->ck_src.dwColorSpaceLowValue, khi = s->ck_src.dwColorSpaceHighValue;
  int w = b->width, h = b->height, pw = pow2(w), ph = pow2(h), x, y;
  int shift = 0;
  uint32_t amax = 0;
  if (w <= 0 || h <= 0 || !b->bits)
    return;
  buf = (uint32_t *)malloc((size_t)pw * (size_t)ph * 4);
  if (!buf)
    return;
  if (amask) {
    while (!((amask >> shift) & 1))
      shift++;
    amax = amask >> shift;
  }
  for (y = 0; y < ph; y++) {
    int sy = (int)((long)y * h / ph);
    for (x = 0; x < pw; x++) {
      int sx = (int)((long)x * w / pw);
      uint32_t v = sgfx_get_pixel(b, sx, sy);
      uint32_t a = amask ? (((v & amask) >> shift) * 255 + amax / 2) / amax : 255;
      uint32_t key = v & ~amask;
      if (keyed && key >= klo && key <= khi)
        a = 0;
      buf[(long)y * pw + x] = sgfx_pixel_to_rgb(&b->fmt, pal, v) | (a << 24);
    }
  }
  glTexImage2D(GL_TEXTURE_2D, 0, (amask || keyed) ? GL_RGBA : GL_RGB, pw, ph, 0, GL_BGRA,
               GL_UNSIGNED_INT_8_8_8_8_REV, buf);
  free(buf);
}

/* Binds the texture t in the current context. */
void d3d_texture_bind(d3d_texture *t, int keyed) {
  if (!t->name)
    glGenTextures(1, &t->name);
  glBindTexture(GL_TEXTURE_2D, t->name);
  DD_SYNC(t->surf);
  if (!t->uploaded || t->serial != t->surf->serial || t->keyed != keyed) {
    upload(t, keyed);
    t->uploaded = 1;
    t->serial = t->surf->serial;
    t->keyed = keyed;
  }
}

/* The methods of IDirect3DTexture2. The references are the references
 * of the surface. */

static HRESULT STDMETHODCALLTYPE tex_QueryInterface(IDirect3DTexture2 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  d3d_texture *t = TEX(This);
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(riid, &iid_unknown) || d3d_guid_equal(riid, &IID_IDirect3DTexture2)) {
    t->surf->iface1.lpVtbl->AddRef(&t->surf->iface1);
    *ppv = &t->iface;
    return D3D_OK;
  }
  if (d3d_guid_equal(riid, &IID_IDirect3DTexture)) {
    t->surf->iface1.lpVtbl->AddRef(&t->surf->iface1);
    *ppv = &t->iface1;
    return D3D_OK;
  }
  return t->surf->iface1.lpVtbl->QueryInterface(&t->surf->iface1, riid, ppv);
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE tex_AddRef(IDirect3DTexture2 FAR *This) {
  dd_surface *s = TEX(This)->surf;
  return s->iface1.lpVtbl->AddRef(&s->iface1);
}

/* Removes a reference from the object. */
static ULONG STDMETHODCALLTYPE tex_Release(IDirect3DTexture2 FAR *This) {
  dd_surface *s = TEX(This)->surf;
  return s->iface1.lpVtbl->Release(&s->iface1);
}

/* Gives the handle of the texture. All the devices use the same
 * handle. */
static HRESULT STDMETHODCALLTYPE tex_GetHandle(IDirect3DTexture2 FAR *This, LPDIRECT3DDEVICE2 dev,
                                               LPD3DTEXTUREHANDLE h) {
  d3d_texture *t = TEX(This);
  (void)dev;
  if (!h)
    return DDERR_INVALIDPARAMS;
  if (!t->handle) {
    t->handle = new_handle(t);
    if (!t->handle)
      return E_OUTOFMEMORY;
  }
  *h = t->handle;
  return D3D_OK;
}

/* The palette of the surface changed: send the pixels again. */
static HRESULT STDMETHODCALLTYPE tex_PaletteChanged(IDirect3DTexture2 FAR *This, DWORD start,
                                                    DWORD count) {
  (void)start;
  (void)count;
  TEX(This)->uploaded = 0;
  return D3D_OK;
}

/* Copies the pixels (and the palette) of the texture src to this
 * texture. The two surfaces must have the same size. */
static HRESULT STDMETHODCALLTYPE tex_Load(IDirect3DTexture2 FAR *This, LPDIRECT3DTEXTURE2 src) {
  d3d_texture *st = d3d_texture_from(src);
  if (!st)
    return DDERR_INVALIDPARAMS;
  return d3d_texture_load(TEX(This), st);
}

/* Copies the pixels of the texture st to the texture t. */
HRESULT d3d_texture_load(d3d_texture *t, d3d_texture *st) {
  dd_surface *d, *s;
  sgfx_irect r;
  int x, y;
  d = t->surf;
  s = st->surf;
  if (s == d)
    return D3D_OK;
  if (s->bits.width != d->bits.width || s->bits.height != d->bits.height)
    return D3DERR_TEXTURE_LOAD_FAILED;
  if (d->locks || s->locks)
    return D3DERR_TEXTURE_LOCKED;
  DD_SYNC(s);
  DD_SYNC(d);
  if (s->pal && d->pal && s->pal != d->pal) {
    memcpy(d->pal->entries, s->pal->entries, sizeof(d->pal->entries));
  }
  if (sgfx_format_equal(&s->bits.fmt, &d->bits.fmt) && s->amask == d->amask) {
    r.x = 0;
    r.y = 0;
    r.w = s->bits.width;
    r.h = s->bits.height;
    sgfx_copy(&d->bits, 0, 0, &s->bits, &r, 0, 0, 0);
  } else {
    for (y = 0; y < s->bits.height; y++)
      for (x = 0; x < s->bits.width; x++) {
        uint32_t v = sgfx_get_pixel(&s->bits, x, y);
        uint32_t rgb = sgfx_pixel_to_rgb(&s->bits.fmt, s->bits.pal, v);
        sgfx_put_pixel(&d->bits, x, y, sgfx_rgb_to_pixel(&d->bits.fmt, d->bits.pal, rgb));
      }
  }
  d->ck_flags = s->ck_flags;
  d->ck_src = s->ck_src;
  d->ck_dst = s->ck_dst;
  d->serial++;
  t->uploaded = 0;
  return D3D_OK;
}

static const IDirect3DTexture2Vtbl tex_vtbl = {tex_QueryInterface, tex_AddRef,
                                               tex_Release,        tex_GetHandle,
                                               tex_PaletteChanged, tex_Load};

/* The methods of IDirect3DTexture (DirectX 3). */

/* Gives the texture of an IDirect3DTexture pointer. */
#define TEX1(p) ((d3d_texture *)(void *)((char *)(p)-offsetof(d3d_texture, iface1)))

/* Gives an interface of the object (the version 1 interface). */
static HRESULT STDMETHODCALLTYPE tex1_QueryInterface(IDirect3DTexture FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return tex_QueryInterface(&TEX1(This)->iface, riid, ppv);
}

/* Adds a reference to the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE tex1_AddRef(IDirect3DTexture FAR *This) {
  return tex_AddRef(&TEX1(This)->iface);
}

/* Removes a reference from the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE tex1_Release(IDirect3DTexture FAR *This) {
  return tex_Release(&TEX1(This)->iface);
}

/* The texture is ready when it is made. */
static HRESULT STDMETHODCALLTYPE tex1_Initialize(IDirect3DTexture FAR *This, LPDIRECT3DDEVICE dev,
                                                 LPDIRECTDRAWSURFACE s) {
  (void)This;
  (void)dev;
  (void)s;
  return DDERR_ALREADYINITIALIZED;
}

/* Gives the handle of the texture. The handle does not depend on the
 * device. */
static HRESULT STDMETHODCALLTYPE tex1_GetHandle(IDirect3DTexture FAR *This, LPDIRECT3DDEVICE dev,
                                                LPD3DTEXTUREHANDLE h) {
  (void)dev;
  return tex_GetHandle(&TEX1(This)->iface, NULL, h);
}

/* IDirect3DTexture::PaletteChanged. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE tex1_PaletteChanged(IDirect3DTexture FAR *This, DWORD start,
                                                     DWORD count) {
  return tex_PaletteChanged(&TEX1(This)->iface, start, count);
}

/* IDirect3DTexture::Load. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE tex1_Load(IDirect3DTexture FAR *This, LPDIRECT3DTEXTURE src) {
  d3d_texture *st = d3d_texture_from(src);
  if (!st)
    return DDERR_INVALIDPARAMS;
  return d3d_texture_load(TEX1(This), st);
}

/* softgfx keeps textures in system memory: nothing to do. */
static HRESULT STDMETHODCALLTYPE tex1_Unload(IDirect3DTexture FAR *This) {
  (void)This;
  return D3D_OK;
}

static const IDirect3DTextureVtbl tex1_vtbl = {tex1_QueryInterface, tex1_AddRef,
                                               tex1_Release,        tex1_Initialize,
                                               tex1_GetHandle,      tex1_PaletteChanged,
                                               tex1_Load,           tex1_Unload};

/* Gives the texture of an IDirect3DTexture2 or IDirect3DTexture pointer
 * of softgfx. */
d3d_texture *d3d_texture_from(const void FAR *p) {
  const IDirect3DTexture2 FAR *i = (const IDirect3DTexture2 FAR *)p;
  if (!i)
    return NULL;
  if (i->lpVtbl == (const void *)&tex_vtbl)
    return TEX(i);
  if (i->lpVtbl == (const void *)&tex1_vtbl)
    return TEX1(i);
  return NULL;
}

/* Makes the texture of the surface s if necessary and gives it. */
HRESULT d3d_texture_query(dd_surface *s, int v1, void **ppv) {
  d3d_texture *t = (d3d_texture *)s->ext;
  if (!t) {
    t = (d3d_texture *)calloc(1, sizeof(*t));
    if (!t)
      return E_OUTOFMEMORY;
    t->iface.lpVtbl = (void *)&tex_vtbl;   /* const in some headers only */
    t->iface1.lpVtbl = (void *)&tex1_vtbl; /* const in some headers only */
    t->surf = s;
    s->ext = t;
  }
  s->iface1.lpVtbl->AddRef(&s->iface1);
  if (v1)
    *ppv = &t->iface1;
  else
    *ppv = &t->iface;
  return D3D_OK;
}

/* Frees the texture of the surface s. */
void d3d_texture_free(dd_surface *s) {
  d3d_texture *t = (d3d_texture *)s->ext;
  if (!t)
    return;
  if (t->handle && t->handle <= nhandles && handles[t->handle - 1] == t)
    handles[t->handle - 1] = NULL;
  if (t->name) {
    /* The textures are shared with the root context. */
    sgl_context *cur = sgl_get_current();
    sgl_make_current(d3d_gl_root());
    glDeleteTextures(1, &t->name);
    sgl_make_current(cur);
  }
  free(t);
  s->ext = NULL;
}
