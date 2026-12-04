/* wic.c - the WIC bitmaps of softgfx Direct2D: CreateBitmapFromWicBitmap
 * and the WIC bitmap render target.
 *
 * softgfx uses only these methods of the WIC objects of the program:
 * IWICBitmapSource GetSize, GetPixelFormat and CopyPixels, and
 * IWICBitmap Lock (for a render target). The vtables below have the
 * order of the WIC interfaces.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

typedef struct sgfx_wic_rect {
  INT X, Y, Width, Height;
} sgfx_wic_rect;

typedef struct sgfx_wic_bitmap sgfx_wic_bitmap;
typedef struct sgfx_wic_lock sgfx_wic_lock;

/* The vtable of IWICBitmap (IWICBitmapSource is its first part). */
typedef struct sgfx_wic_bitmap_vtbl {
  HRESULT(STDMETHODCALLTYPE *QueryInterface)(sgfx_wic_bitmap *This, REFIID riid, void **ppv);
  ULONG(STDMETHODCALLTYPE *AddRef)(sgfx_wic_bitmap *This);
  ULONG(STDMETHODCALLTYPE *Release)(sgfx_wic_bitmap *This);
  HRESULT(STDMETHODCALLTYPE *GetSize)(sgfx_wic_bitmap *This, UINT *w, UINT *h);
  HRESULT(STDMETHODCALLTYPE *GetPixelFormat)(sgfx_wic_bitmap *This, GUID *fmt);
  HRESULT(STDMETHODCALLTYPE *GetResolution)(sgfx_wic_bitmap *This, double *x, double *y);
  HRESULT(STDMETHODCALLTYPE *CopyPalette)(sgfx_wic_bitmap *This, IUnknown *pal);
  HRESULT(STDMETHODCALLTYPE *CopyPixels)(sgfx_wic_bitmap *This, const sgfx_wic_rect *r, UINT stride, UINT size,
                                         BYTE *buf);
  HRESULT(STDMETHODCALLTYPE *Lock)(sgfx_wic_bitmap *This, const sgfx_wic_rect *r, DWORD flags, sgfx_wic_lock **lock);
  HRESULT(STDMETHODCALLTYPE *SetPalette)(sgfx_wic_bitmap *This, IUnknown *pal);
  HRESULT(STDMETHODCALLTYPE *SetResolution)(sgfx_wic_bitmap *This, double x, double y);
} sgfx_wic_bitmap_vtbl;

struct sgfx_wic_bitmap {
  const sgfx_wic_bitmap_vtbl *lpVtbl;
};

/* The vtable of IWICBitmapLock. */
typedef struct sgfx_wic_lock_vtbl {
  HRESULT(STDMETHODCALLTYPE *QueryInterface)(sgfx_wic_lock *This, REFIID riid, void **ppv);
  ULONG(STDMETHODCALLTYPE *AddRef)(sgfx_wic_lock *This);
  ULONG(STDMETHODCALLTYPE *Release)(sgfx_wic_lock *This);
  HRESULT(STDMETHODCALLTYPE *GetSize)(sgfx_wic_lock *This, UINT *w, UINT *h);
  HRESULT(STDMETHODCALLTYPE *GetStride)(sgfx_wic_lock *This, UINT *stride);
  HRESULT(STDMETHODCALLTYPE *GetDataPointer)(sgfx_wic_lock *This, UINT *size, BYTE **data);
  HRESULT(STDMETHODCALLTYPE *GetPixelFormat)(sgfx_wic_lock *This, GUID *fmt);
} sgfx_wic_lock_vtbl;

struct sgfx_wic_lock {
  const sgfx_wic_lock_vtbl *lpVtbl;
};

#define WIC_LOCK_WRITE 2

/* The WIC pixel formats that softgfx reads. */
static const GUID fmt_bgr = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0e}};
static const GUID fmt_bgra = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0f}};
static const GUID fmt_pbgra = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10}};
static const GUID fmt_rgba = {0xf5c7ad2d, 0x6a8d, 0x43dd, {0xa7, 0xa8, 0xa2, 0x99, 0x35, 0x26, 0x1a, 0xe9}};
static const GUID fmt_prgba = {0x3cc4a650, 0xa527, 0x4d37, {0xa9, 0x16, 0x31, 0x42, 0xc7, 0xeb, 0xed, 0xba}};

/* Gives 1 when two GUIDs are the same. */
static int same(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Makes a bitmap from a WIC bitmap source. */
HRESULT d2d_bitmap_from_wic(ID2D1Factory *f, IWICBitmapSource *src, const D2D1_BITMAP_PROPERTIES *props,
                            ID2D1Bitmap **out) {
  sgfx_wic_bitmap *w = (sgfx_wic_bitmap *)src;
  UINT width = 0, height = 0, x, y;
  GUID fmt;
  BYTE *buf;
  D2D1_PIXEL_FORMAT pf;
  HRESULT hr;
  int straight = 0, rgba = 0, opaque = 0;
  if (!out || !src)
    return E_INVALIDARG;
  *out = NULL;
  hr = w->lpVtbl->GetSize(w, &width, &height);
  if (SUCCEEDED(hr))
    hr = w->lpVtbl->GetPixelFormat(w, &fmt);
  if (FAILED(hr))
    return hr;
  if (same(&fmt, &fmt_bgra))
    straight = 1;
  else if (same(&fmt, &fmt_rgba))
    straight = rgba = 1;
  else if (same(&fmt, &fmt_prgba))
    rgba = 1;
  else if (same(&fmt, &fmt_bgr))
    opaque = 1;
  else if (!same(&fmt, &fmt_pbgra))
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  if (width > 16384 || height > 16384)
    return D2DERR_MAX_TEXTURE_SIZE_EXCEEDED;
  buf = (BYTE *)malloc((size_t)width * height * 4 + 4);
  if (!buf)
    return E_OUTOFMEMORY;
  hr = w->lpVtbl->CopyPixels(w, NULL, width * 4, width * height * 4, buf);
  if (FAILED(hr)) {
    free(buf);
    return hr;
  }
  /* Change to premultiplied B8G8R8A8. */
  for (y = 0; y < height; y++) {
    BYTE *p = buf + (size_t)y * width * 4;
    for (x = 0; x < width; x++, p += 4) {
      BYTE t;
      if (rgba) {
        t = p[0];
        p[0] = p[2];
        p[2] = t;
      }
      if (opaque)
        p[3] = 255;
      if (straight && p[3] != 255) {
        p[0] = (BYTE)((p[0] * p[3] + 127) / 255);
        p[1] = (BYTE)((p[1] * p[3] + 127) / 255);
        p[2] = (BYTE)((p[2] * p[3] + 127) / 255);
      }
    }
  }
  pf.format = DXGI_FORMAT_B8G8R8A8_UNORM;
  pf.alphaMode = opaque ? D2D1_ALPHA_MODE_IGNORE : D2D1_ALPHA_MODE_PREMULTIPLIED;
  if (props && props->pixelFormat.alphaMode != D2D1_ALPHA_MODE_UNKNOWN)
    pf.alphaMode = props->pixelFormat.alphaMode;
  if (props && props->pixelFormat.format != DXGI_FORMAT_UNKNOWN &&
      props->pixelFormat.format != DXGI_FORMAT_B8G8R8A8_UNORM) {
    free(buf);
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  }
  hr = d2d_bitmap_create(f, width, height, buf, width * 4, &pf, props ? props->dpiX : 0.0f, props ? props->dpiY : 0.0f,
                         out);
  free(buf);
  return hr;
}

/* Gives the size of a WIC bitmap. */
HRESULT d2d_wic_size(IWICBitmap *wic, UINT32 *w, UINT32 *h) {
  sgfx_wic_bitmap *b = (sgfx_wic_bitmap *)wic;
  UINT x = 0, y = 0;
  HRESULT hr = b->lpVtbl->GetSize(b, &x, &y);
  *w = x;
  *h = y;
  return hr;
}

/* Writes the pixels of a WIC render target to its WIC bitmap (the
 * bitmap must be 32bppPBGRA or 32bppBGR). */
HRESULT d2d_wic_write(d2d_rt *rt) {
  sgfx_wic_bitmap *b = (sgfx_wic_bitmap *)rt->wic;
  sgfx_wic_lock *lock = NULL;
  sgfx_wic_rect r;
  UINT stride = 0, size = 0, y, x;
  BYTE *data = NULL;
  HRESULT hr;
  r.X = 0;
  r.Y = 0;
  r.Width = (INT)rt->width;
  r.Height = (INT)rt->height;
  hr = b->lpVtbl->Lock(b, &r, WIC_LOCK_WRITE, &lock);
  if (FAILED(hr))
    return hr;
  hr = lock->lpVtbl->GetStride(lock, &stride);
  if (SUCCEEDED(hr))
    hr = lock->lpVtbl->GetDataPointer(lock, &size, &data);
  if (SUCCEEDED(hr) && data && (size_t)stride * rt->height <= size) {
    for (y = 0; y < rt->height; y++) {
      BYTE *d = data + (size_t)y * stride;
      const uint32_t *s = rt->base + (size_t)y * rt->width;
      for (x = 0; x < rt->width; x++, d += 4) {
        d[0] = (BYTE)s[x];
        d[1] = (BYTE)(s[x] >> 8);
        d[2] = (BYTE)(s[x] >> 16);
        d[3] = (BYTE)(s[x] >> 24);
      }
    }
  }
  lock->lpVtbl->Release(lock);
  return hr;
}
