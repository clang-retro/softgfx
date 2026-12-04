/* bitmap.c - the bitmaps of softgfx Direct2D.
 *
 * A bitmap keeps its pixels as premultiplied 0xAARRGGBB values (the
 * B8G8R8A8 and R8G8B8A8 formats), or as 8-bit alpha values (A8).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

static const ID2D1BitmapVtbl bitmap_vtbl;

/* Gives the bitmap of softgfx of an interface, or NULL. */
d2d_bitmap *d2d_bitmap_impl(ID2D1Bitmap *b) {
  return b && b->lpVtbl == &bitmap_vtbl ? (d2d_bitmap *)b : NULL;
}

/* Gives the pixel (x, y) as premultiplied 0xAARRGGBB. */
uint32_t d2d_bitmap_pixel(const d2d_bitmap *b, long x, long y) {
  if (x < 0 || y < 0 || x >= (long)b->width || y >= (long)b->height)
    return 0;
  if (b->px)
    return b->px[(size_t)y * b->width + (size_t)x];
  {
    uint32_t a = b->a8[(size_t)y * b->width + (size_t)x];
    return (a << 24) | (a << 16) | (a << 8) | a;
  }
}

/* Gives an interface of a bitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE bm_QueryInterface(ID2D1Bitmap *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1Bitmap, &IID_ID2D1Image, &IID_ID2D1Resource, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ((d2d_bitmap *)This)->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE bm_AddRef(ID2D1Bitmap *This) {
  return (ULONG)++((d2d_bitmap *)This)->ref;
}

/* Removes a reference; frees the bitmap at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE bm_Release(ID2D1Bitmap *This) {
  d2d_bitmap *b = (d2d_bitmap *)This;
  LONG r = --b->ref;
  if (!r) {
    ID2D1Factory_Release(b->factory);
    free(b->px);
    free(b->a8);
    free(b);
  }
  return (ULONG)r;
}

/* Gives the factory. */
static D2D_METHOD void STDMETHODCALLTYPE bm_GetFactory(ID2D1Bitmap *This, ID2D1Factory **f) {
  *f = ((d2d_bitmap *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Gives the size in DIPs. */
static D2D_METHOD D2D1_SIZE_F *STDMETHODCALLTYPE bm_GetSize(ID2D1Bitmap *This, D2D1_SIZE_F *ret) {
  d2d_bitmap *b = (d2d_bitmap *)This;
  ret->width = (float)b->width * 96.0f / b->dpi_x;
  ret->height = (float)b->height * 96.0f / b->dpi_y;
  return ret;
}

/* Gives the size in pixels. */
static D2D_METHOD D2D1_SIZE_U *STDMETHODCALLTYPE bm_GetPixelSize(ID2D1Bitmap *This, D2D1_SIZE_U *ret) {
  d2d_bitmap *b = (d2d_bitmap *)This;
  ret->width = b->width;
  ret->height = b->height;
  return ret;
}

/* Gives the pixel format. */
static D2D_METHOD D2D1_PIXEL_FORMAT *STDMETHODCALLTYPE bm_GetPixelFormat(ID2D1Bitmap *This, D2D1_PIXEL_FORMAT *ret) {
  *ret = ((d2d_bitmap *)This)->format;
  return ret;
}

/* Gives the DPI. */
static D2D_METHOD void STDMETHODCALLTYPE bm_GetDpi(ID2D1Bitmap *This, FLOAT *x, FLOAT *y) {
  d2d_bitmap *b = (d2d_bitmap *)This;
  if (x)
    *x = b->dpi_x;
  if (y)
    *y = b->dpi_y;
}

/* Clips the copy of the rectangle sr (or all of a source of sw x sh) to
 * (dx, dy) of a bitmap. Gives 0 when nothing is left. */
static int clip_copy(const d2d_bitmap *b, const D2D1_POINT_2U *dp, UINT32 sw, UINT32 sh, const D2D1_RECT_U *sr,
                     sgfx_irect *src, long *dx, long *dy) {
  long x0 = sr ? (long)sr->left : 0, y0 = sr ? (long)sr->top : 0;
  long x1 = sr ? (long)sr->right : (long)sw, y1 = sr ? (long)sr->bottom : (long)sh;
  if (x1 > (long)sw)
    x1 = (long)sw;
  if (y1 > (long)sh)
    y1 = (long)sh;
  *dx = dp ? (long)dp->x : 0;
  *dy = dp ? (long)dp->y : 0;
  if (*dx + (x1 - x0) > (long)b->width)
    x1 = x0 + (long)b->width - *dx;
  if (*dy + (y1 - y0) > (long)b->height)
    y1 = y0 + (long)b->height - *dy;
  if (x1 <= x0 || y1 <= y0)
    return 0;
  src->x = (int)x0;
  src->y = (int)y0;
  src->w = (int)(x1 - x0);
  src->h = (int)(y1 - y0);
  return 1;
}

/* Copies a part of another bitmap. The formats must be the same. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE bm_CopyFromBitmap(ID2D1Bitmap *This, const D2D1_POINT_2U *dp, ID2D1Bitmap *src,
                                                   const D2D1_RECT_U *sr) {
  d2d_bitmap *b = (d2d_bitmap *)This, *s = d2d_bitmap_impl(src);
  sgfx_irect r;
  long dx, dy, y;
  if (!s)
    return E_INVALIDARG;
  if ((b->px == NULL) != (s->px == NULL))
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  if (!clip_copy(b, dp, s->width, s->height, sr, &r, &dx, &dy))
    return S_OK;
  for (y = 0; y < r.h; y++) {
    size_t so = (size_t)(r.y + y) * s->width + (size_t)r.x, d = (size_t)(dy + y) * b->width + (size_t)dx;
    if (b->px)
      memmove(b->px + d, s->px + so, (size_t)r.w * 4);
    else
      memmove(b->a8 + d, s->a8 + so, (size_t)r.w);
  }
  return S_OK;
}

/* Copies a part of a render target. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE bm_CopyFromRenderTarget(ID2D1Bitmap *This, const D2D1_POINT_2U *dp,
                                                         ID2D1RenderTarget *rt, const D2D1_RECT_U *sr) {
  d2d_bitmap *b = (d2d_bitmap *)This;
  d2d_rt *t = d2d_rt_impl(rt);
  sgfx_irect r;
  long dx, dy, y, x;
  if (!t)
    return E_INVALIDARG;
  if (!clip_copy(b, dp, t->width, t->height, sr, &r, &dx, &dy))
    return S_OK;
  for (y = 0; y < r.h; y++) {
    const uint32_t *s = t->base + (size_t)(r.y + y) * t->width + (size_t)r.x;
    size_t d = (size_t)(dy + y) * b->width + (size_t)dx;
    if (b->px)
      memmove(b->px + d, s, (size_t)r.w * 4);
    else
      for (x = 0; x < r.w; x++)
        b->a8[d + (size_t)x] = (uint8_t)(s[x] >> 24);
  }
  return S_OK;
}

/* Reads the pixels of a format from memory into a row of the bitmap. */
static void read_row(d2d_bitmap *b, size_t d, const uint8_t *s, UINT32 n) {
  UINT32 x;
  int ign = b->format.alphaMode == D2D1_ALPHA_MODE_IGNORE;
  if (b->a8) {
    memcpy(b->a8 + d, s, n);
    return;
  }
  for (x = 0; x < n; x++, s += 4) {
    uint32_t c0 = s[0], c1 = s[1], c2 = s[2], a = ign ? 255u : s[3];
    if (b->format.format == DXGI_FORMAT_R8G8B8A8_UNORM)
      b->px[d + x] = (a << 24) | (c0 << 16) | (c1 << 8) | c2;
    else
      b->px[d + x] = (a << 24) | (c2 << 16) | (c1 << 8) | c0;
  }
}

/* Copies pixels from memory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE bm_CopyFromMemory(ID2D1Bitmap *This, const D2D1_RECT_U *dr, const void *data,
                                                   UINT32 pitch) {
  d2d_bitmap *b = (d2d_bitmap *)This;
  UINT32 x0 = dr ? dr->left : 0, y0 = dr ? dr->top : 0, x1 = dr ? dr->right : b->width,
         y1 = dr ? dr->bottom : b->height, y;
  if (!data)
    return E_INVALIDARG;
  if (x1 > b->width || y1 > b->height || x0 > x1 || y0 > y1)
    return E_INVALIDARG;
  for (y = y0; y < y1; y++)
    read_row(b, (size_t)y * b->width + x0, (const uint8_t *)data + (size_t)(y - y0) * pitch, x1 - x0);
  return S_OK;
}

static const ID2D1BitmapVtbl bitmap_vtbl = {
    bm_QueryInterface, bm_AddRef,         bm_Release,          bm_GetFactory,
    bm_GetSize,        bm_GetPixelSize,   bm_GetPixelFormat,   bm_GetDpi,
    bm_CopyFromBitmap, bm_CopyFromRenderTarget, bm_CopyFromMemory,
};

/* Makes a bitmap. */
HRESULT d2d_bitmap_create(ID2D1Factory *f, UINT32 w, UINT32 h, const void *data, UINT32 pitch,
                          const D2D1_PIXEL_FORMAT *fmt, float dpix, float dpiy, ID2D1Bitmap **out) {
  d2d_bitmap *b;
  D2D1_PIXEL_FORMAT pf;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  pf.format = fmt ? fmt->format : DXGI_FORMAT_UNKNOWN;
  pf.alphaMode = fmt ? fmt->alphaMode : D2D1_ALPHA_MODE_UNKNOWN;
  if (pf.format == DXGI_FORMAT_UNKNOWN)
    pf.format = DXGI_FORMAT_B8G8R8A8_UNORM;
  if (pf.alphaMode == D2D1_ALPHA_MODE_UNKNOWN)
    pf.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
  if (pf.format != DXGI_FORMAT_B8G8R8A8_UNORM && pf.format != DXGI_FORMAT_R8G8B8A8_UNORM &&
      pf.format != DXGI_FORMAT_A8_UNORM)
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  if (pf.alphaMode == D2D1_ALPHA_MODE_STRAIGHT && pf.format != DXGI_FORMAT_A8_UNORM)
    return D2DERR_UNSUPPORTED_PIXEL_FORMAT;
  if (w > 16384 || h > 16384)
    return D2DERR_MAX_TEXTURE_SIZE_EXCEEDED;
  b = (d2d_bitmap *)calloc(1, sizeof(*b));
  if (!b)
    return E_OUTOFMEMORY;
  b->lpVtbl = &bitmap_vtbl;
  b->ref = 1;
  b->factory = f;
  ID2D1Factory_AddRef(f);
  b->width = w;
  b->height = h;
  b->format = pf;
  b->dpi_x = dpix > 0.0f ? dpix : 96.0f;
  b->dpi_y = dpiy > 0.0f ? dpiy : 96.0f;
  if (pf.format == DXGI_FORMAT_A8_UNORM)
    b->a8 = (uint8_t *)calloc((size_t)w * h + 1, 1);
  else
    b->px = (uint32_t *)calloc((size_t)w * h + 1, 4);
  if (!b->a8 && !b->px) {
    bm_Release((ID2D1Bitmap *)b);
    return E_OUTOFMEMORY;
  }
  if (data)
    bm_CopyFromMemory((ID2D1Bitmap *)b, NULL, data, pitch);
  *out = (ID2D1Bitmap *)b;
  return S_OK;
}
