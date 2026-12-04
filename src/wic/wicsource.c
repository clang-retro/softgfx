/* wicsource.c - the bitmap sources of the softgfx WIC: bitmaps, bitmap
 * locks, decoded frames, the format converter, the scaler, the clipper
 * and the flip rotator.
 *
 * All the sources share the methods of IUnknown and IWICBitmapSource
 * (the functions src_). Each kind gives its pixels through a function
 * of its operation table.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "wic_int.h"

static const IWICBitmapVtbl wicbitmap_vtbl;
static const IWICBitmapFrameDecodeVtbl wicframe_vtbl;
static const IWICFormatConverterVtbl wicconv_vtbl;
static const IWICBitmapScalerVtbl wicscaler_vtbl;
static const IWICBitmapClipperVtbl wicclipper_vtbl;
static const IWICBitmapFlipRotatorVtbl wicflip_vtbl;
static const IWICBitmapLockVtbl wiclock_vtbl;

typedef struct wic_src wic_src;

/* The operations of a kind of source. */
typedef struct src_ops {
  const IID *iid; /* the interface of the kind */
  /* Copies the pixels of a rectangle that is in the source. */
  HRESULT (*copy)(wic_src *s, const WICRect *r, UINT stride, BYTE *buf);
  /* Copies the palette to p. */
  HRESULT (*palette)(wic_src *s, IWICPalette *p);
  /* Frees the data of the kind. */
  void (*destroy)(wic_src *s);
} src_ops;

/* The common part of all sources. */
struct wic_src {
  const void *lpVtbl;
  LONG ref;
  const src_ops *ops;
  int ready;
  UINT w, h;
  const wic_format *fmt;
  double dpix, dpiy;
};

/* The common methods. */

/* Gives the interfaces of a source. */
static HRESULT src_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  wic_src *s = (wic_src *)This;
  const IID *ids[4];
  int n = 0;
  if (!ppv)
    return E_INVALIDARG;
  ids[n++] = &IID_IWICBitmapSource;
  ids[n++] = s->ops->iid;
  ids[n++] = NULL;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  s->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG src_AddRef(IUnknown *This) {
  return (ULONG)++((wic_src *)This)->ref;
}

/* Removes a reference. Frees the source at 0. */
static ULONG src_Release(IUnknown *This) {
  wic_src *s = (wic_src *)This;
  LONG r = --s->ref;
  if (!r) {
    s->ops->destroy(s);
    free(s);
  }
  return (ULONG)r;
}

/* Gives the size in pixels. */
static HRESULT src_GetSize(IWICBitmapSource *This, UINT *w, UINT *h) {
  wic_src *s = (wic_src *)This;
  if (!w || !h)
    return E_INVALIDARG;
  if (!s->ready)
    return WINCODEC_ERR_NOTINITIALIZED;
  *w = s->w;
  *h = s->h;
  return S_OK;
}

/* Gives the pixel format. */
static HRESULT src_GetPixelFormat(IWICBitmapSource *This, WICPixelFormatGUID *fmt) {
  wic_src *s = (wic_src *)This;
  if (!fmt)
    return E_INVALIDARG;
  if (!s->ready)
    return WINCODEC_ERR_NOTINITIALIZED;
  *fmt = *s->fmt->guid;
  return S_OK;
}

/* Gives the resolution in dots for each inch. */
static HRESULT src_GetResolution(IWICBitmapSource *This, double *x, double *y) {
  wic_src *s = (wic_src *)This;
  if (!x || !y)
    return E_INVALIDARG;
  if (!s->ready)
    return WINCODEC_ERR_NOTINITIALIZED;
  *x = s->dpix;
  *y = s->dpiy;
  return S_OK;
}

/* Copies the palette. */
static HRESULT src_CopyPalette(IWICBitmapSource *This, IWICPalette *p) {
  wic_src *s = (wic_src *)This;
  if (!p)
    return E_INVALIDARG;
  if (!s->ready)
    return WINCODEC_ERR_NOTINITIALIZED;
  return s->ops->palette(s, p);
}

/* Copies the pixels of a rectangle (NULL: all the pixels). */
static HRESULT src_CopyPixels(IWICBitmapSource *This, const WICRect *prc, UINT stride, UINT size, BYTE *buf) {
  wic_src *s = (wic_src *)This;
  WICRect r;
  uint64_t need;
  UINT row;
  if (!s->ready)
    return WINCODEC_ERR_NOTINITIALIZED;
  if (!buf)
    return E_INVALIDARG;
  if (prc) {
    r = *prc;
  } else {
    r.X = 0;
    r.Y = 0;
    r.Width = (INT)s->w;
    r.Height = (INT)s->h;
  }
  if (r.X < 0 || r.Y < 0 || r.Width < 0 || r.Height < 0 || (UINT)r.X + (UINT)r.Width > s->w ||
      (UINT)r.Y + (UINT)r.Height > s->h)
    return E_INVALIDARG;
  if (!r.Width || !r.Height)
    return S_OK;
  row = wic_row_bytes(s->fmt, (UINT)r.Width);
  if (stride < row)
    return E_INVALIDARG;
  need = (uint64_t)stride * (UINT)(r.Height - 1) + row;
  if (size < need)
    return WINCODEC_ERR_INSUFFICIENTBUFFER;
  return s->ops->copy(s, &r, stride, buf);
}

/* Makes a source of a kind with size bytes. */
static wic_src *src_new(size_t size, const void *vtbl, const src_ops *ops) {
  wic_src *s = (wic_src *)calloc(1, size);
  if (!s)
    return NULL;
  s->lpVtbl = vtbl;
  s->ref = 1;
  s->ops = ops;
  s->dpix = 96.0;
  s->dpiy = 96.0;
  return s;
}

/* Reads all the pixels of a source into an image in its own format,
 * with its palette. */
static HRESULT read_source(IWICBitmapSource *src, wic_image *img) {
  UINT w = 0, h = 0;
  GUID fmt;
  HRESULT hr;
  memset(img, 0, sizeof(*img));
  if (!src)
    return E_INVALIDARG;
  hr = IWICBitmapSource_GetSize(src, &w, &h);
  if (SUCCEEDED(hr))
    hr = IWICBitmapSource_GetPixelFormat(src, &fmt);
  if (FAILED(hr))
    return hr;
  hr = wic_image_alloc(img, w, h, &fmt);
  if (FAILED(hr))
    return hr;
  IWICBitmapSource_GetResolution(src, &img->dpix, &img->dpiy);
  hr = IWICBitmapSource_CopyPixels(src, NULL, img->stride, img->stride * img->h, img->px);
  if (FAILED(hr)) {
    free(img->px);
    img->px = NULL;
    return hr;
  }
  if (wic_format_of(&fmt)->kind == WF_INDEXED)
    img->npal = wic_source_palette(src, img->pal);
  return S_OK;
}

/* Gives the colors of the palette of a source, or 0 colors. */
UINT wic_source_palette(IWICBitmapSource *s, WICColor *out) {
  IWICPalette *p = NULL;
  UINT n = 0;
  if (FAILED(wic_palette_create(&p)))
    return 0;
  if (SUCCEEDED(IWICBitmapSource_CopyPalette(s, p)))
    n = wic_palette_colors(p, out);
  IWICPalette_Release(p);
  return n;
}

/* Bitmaps and decoded frames. */

/* A bitmap, or a decoded frame (which shows the image of its owner). */
typedef struct wic_bmp {
  wic_src s;
  wic_image img;
  IUnknown *owner; /* a frame: the decoder; a bitmap: NULL */
  LONG read_locks;
  int write_lock;
} wic_bmp;

/* Copies pixels of a bitmap. */
static HRESULT bmp_copy(wic_src *s, const WICRect *r, UINT stride, BYTE *buf) {
  wic_bmp *b = (wic_bmp *)s;
  wic_copy_rect(b->img.px, b->img.stride, b->img.bpp, r, stride, buf);
  return S_OK;
}

/* Copies the palette of a bitmap. */
static HRESULT bmp_palette(wic_src *s, IWICPalette *p) {
  wic_bmp *b = (wic_bmp *)s;
  if (!b->img.npal)
    return WINCODEC_ERR_PALETTEUNAVAILABLE;
  return wic_palette_set(p, b->img.pal, b->img.npal);
}

/* Frees the pixels of a bitmap, or releases the owner of a frame. */
static void bmp_destroy(wic_src *s) {
  wic_bmp *b = (wic_bmp *)s;
  if (b->owner)
    b->owner->lpVtbl->Release(b->owner);
  else
    free(b->img.px);
}

static const src_ops bitmap_ops = {&IID_IWICBitmap, bmp_copy, bmp_palette, bmp_destroy};
static const src_ops frame_ops = {&IID_IWICBitmapFrameDecode, bmp_copy, bmp_palette, bmp_destroy};

/* Makes a bitmap. It takes the pixels of img. */
HRESULT wic_bitmap_create(wic_image *img, IWICBitmap **out) {
  wic_bmp *b;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  b = (wic_bmp *)src_new(sizeof(wic_bmp), &wicbitmap_vtbl, &bitmap_ops);
  if (!b) {
    free(img->px);
    img->px = NULL;
    return E_OUTOFMEMORY;
  }
  b->img = *img;
  img->px = NULL;
  b->s.ready = 1;
  b->s.w = b->img.w;
  b->s.h = b->img.h;
  b->s.fmt = wic_format_of(b->img.fmt);
  b->s.dpix = b->img.dpix;
  b->s.dpiy = b->img.dpiy;
  *out = (IWICBitmap *)b;
  return S_OK;
}

/* Makes a decoded frame that shows the image of an owner. */
HRESULT wic_frame_create(const wic_image *img, IUnknown *owner, IWICBitmapFrameDecode **out) {
  wic_bmp *b = (wic_bmp *)src_new(sizeof(wic_bmp), &wicframe_vtbl, &frame_ops);
  *out = NULL;
  if (!b)
    return E_OUTOFMEMORY;
  b->img = *img;
  b->owner = owner;
  owner->lpVtbl->AddRef(owner);
  b->s.ready = 1;
  b->s.w = img->w;
  b->s.h = img->h;
  b->s.fmt = wic_format_of(img->fmt);
  b->s.dpix = img->dpix;
  b->s.dpiy = img->dpiy;
  *out = (IWICBitmapFrameDecode *)b;
  return S_OK;
}

/* A lock of a rectangle of a bitmap. */
typedef struct wic_lock {
  const IWICBitmapLockVtbl *lpVtbl;
  LONG ref;
  wic_bmp *b;
  WICRect r;
  int write;
} wic_lock;

/* Locks a rectangle of the bitmap (NULL: all the bitmap). */
static HRESULT bm_Lock(IWICBitmap *This, const WICRect *prc, DWORD flags, IWICBitmapLock **out) {
  wic_bmp *b = (wic_bmp *)This;
  wic_lock *l;
  WICRect r;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!(flags & (WICBitmapLockRead | WICBitmapLockWrite)))
    return E_INVALIDARG;
  if (prc) {
    r = *prc;
  } else {
    r.X = 0;
    r.Y = 0;
    r.Width = (INT)b->img.w;
    r.Height = (INT)b->img.h;
  }
  if (r.X < 0 || r.Y < 0 || r.Width <= 0 || r.Height <= 0 || (UINT)r.X + (UINT)r.Width > b->img.w ||
      (UINT)r.Y + (UINT)r.Height > b->img.h)
    return E_INVALIDARG;
  if (b->write_lock || ((flags & WICBitmapLockWrite) && b->read_locks))
    return WINCODEC_ERR_ALREADYLOCKED;
  l = (wic_lock *)calloc(1, sizeof(*l));
  if (!l)
    return E_OUTOFMEMORY;
  l->lpVtbl = &wiclock_vtbl;
  l->ref = 1;
  l->b = b;
  l->r = r;
  l->write = (flags & WICBitmapLockWrite) != 0;
  if (l->write)
    b->write_lock = 1;
  else
    b->read_locks++;
  b->s.ref++;
  *out = (IWICBitmapLock *)l;
  return S_OK;
}

/* Sets the palette of the bitmap. */
static HRESULT bm_SetPalette(IWICBitmap *This, IWICPalette *p) {
  wic_bmp *b = (wic_bmp *)This;
  if (!p)
    return E_INVALIDARG;
  b->img.npal = wic_palette_colors(p, b->img.pal);
  return S_OK;
}

/* Sets the resolution of the bitmap. */
static HRESULT bm_SetResolution(IWICBitmap *This, double x, double y) {
  wic_bmp *b = (wic_bmp *)This;
  b->s.dpix = b->img.dpix = x;
  b->s.dpiy = b->img.dpiy = y;
  return S_OK;
}

/* Gives the metadata of a frame: softgfx has none. */
static HRESULT fr_GetMetadataQueryReader(IWICBitmapFrameDecode *This, IWICMetadataQueryReader **out) {
  (void)This;
  if (out)
    *out = NULL;
  return WINCODEC_ERR_UNSUPPORTEDOPERATION;
}

/* Gives the color contexts of a frame: softgfx has none. */
static HRESULT fr_GetColorContexts(IWICBitmapFrameDecode *This, UINT n, IWICColorContext **c, UINT *actual) {
  (void)This;
  (void)n;
  (void)c;
  if (!actual)
    return E_INVALIDARG;
  *actual = 0;
  return S_OK;
}

/* Gives the thumbnail of a frame: softgfx has none. */
static HRESULT fr_GetThumbnail(IWICBitmapFrameDecode *This, IWICBitmapSource **out) {
  (void)This;
  if (out)
    *out = NULL;
  return WINCODEC_ERR_CODECNOTHUMBNAIL;
}

/* Bitmap locks. */

/* Gives the interfaces of a lock. */
static HRESULT lk_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IWICBitmapLock, NULL};
  if (!ppv)
    return E_INVALIDARG;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((wic_lock *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG lk_AddRef(IUnknown *This) {
  return (ULONG)++((wic_lock *)This)->ref;
}

/* Removes a reference. At 0, it unlocks the bitmap. */
static ULONG lk_Release(IUnknown *This) {
  wic_lock *l = (wic_lock *)This;
  LONG r = --l->ref;
  if (!r) {
    if (l->write)
      l->b->write_lock = 0;
    else
      l->b->read_locks--;
    src_Release((IUnknown *)l->b);
    free(l);
  }
  return (ULONG)r;
}

/* Gives the size of the locked rectangle. */
static HRESULT lk_GetSize(IWICBitmapLock *This, UINT *w, UINT *h) {
  wic_lock *l = (wic_lock *)This;
  if (!w || !h)
    return E_INVALIDARG;
  *w = (UINT)l->r.Width;
  *h = (UINT)l->r.Height;
  return S_OK;
}

/* Gives the number of bytes from a row to the next row. */
static HRESULT lk_GetStride(IWICBitmapLock *This, UINT *stride) {
  if (!stride)
    return E_INVALIDARG;
  *stride = ((wic_lock *)This)->b->img.stride;
  return S_OK;
}

/* Gives the address of the first pixel of the rectangle and the size
 * of the memory to the end of the rectangle. */
static HRESULT lk_GetDataPointer(IWICBitmapLock *This, UINT *size, WICInProcPointer *data) {
  wic_lock *l = (wic_lock *)This;
  const wic_image *img = &l->b->img;
  if (!size || !data)
    return E_INVALIDARG;
  *data = img->px + (size_t)l->r.Y * img->stride + (size_t)l->r.X * img->bpp / 8;
  *size = img->stride * (UINT)(l->r.Height - 1) + wic_row_bytes(l->b->s.fmt, (UINT)l->r.Width);
  return S_OK;
}

/* Gives the pixel format. */
static HRESULT lk_GetPixelFormat(IWICBitmapLock *This, WICPixelFormatGUID *fmt) {
  if (!fmt)
    return E_INVALIDARG;
  *fmt = *((wic_lock *)This)->b->img.fmt;
  return S_OK;
}

/* The format converter. */

/* A format converter. */
typedef struct wic_conv {
  wic_src s;
  IWICBitmapSource *src;
  const wic_format *sf;
  WICColor pal[256];
  UINT npal;
} wic_conv;

/* Copies converted pixels: it reads each row of the source, changes it
 * to BGRA and then to the format of the converter. */
static HRESULT conv_copy(wic_src *s, const WICRect *r, UINT stride, BYTE *buf) {
  wic_conv *c = (wic_conv *)s;
  UINT srow, w = (UINT)r->Width;
  uint8_t *tmp, *bgra;
  HRESULT hr = S_OK;
  INT y;
  if (c->sf == s->fmt)
    return IWICBitmapSource_CopyPixels(c->src, r, stride, stride * (UINT)(r->Height - 1) + wic_row_bytes(s->fmt, w),
                                       buf);
  srow = wic_row_bytes(c->sf, w);
  tmp = (uint8_t *)malloc((size_t)srow + 8);
  bgra = (uint8_t *)malloc((size_t)w * 4);
  if (!tmp || !bgra) {
    free(tmp);
    free(bgra);
    return E_OUTOFMEMORY;
  }
  for (y = 0; y < r->Height && SUCCEEDED(hr); y++) {
    WICRect row;
    row.X = r->X;
    row.Y = r->Y + y;
    row.Width = r->Width;
    row.Height = 1;
    hr = IWICBitmapSource_CopyPixels(c->src, &row, srow, srow, tmp);
    if (SUCCEEDED(hr)) {
      wic_row_to_bgra(c->sf, tmp, 0, w, c->pal, c->npal, bgra);
      wic_row_from_bgra(s->fmt, bgra, w, buf + (size_t)y * stride);
    }
  }
  free(tmp);
  free(bgra);
  return hr;
}

/* Copies the palette of the source when the format does not change. */
static HRESULT conv_palette(wic_src *s, IWICPalette *p) {
  wic_conv *c = (wic_conv *)s;
  if (c->sf == s->fmt)
    return IWICBitmapSource_CopyPalette(c->src, p);
  return WINCODEC_ERR_PALETTEUNAVAILABLE;
}

/* Releases the source. */
static void conv_destroy(wic_src *s) {
  wic_conv *c = (wic_conv *)s;
  if (c->src)
    IWICBitmapSource_Release(c->src);
}

static const src_ops conv_ops = {&IID_IWICFormatConverter, conv_copy, conv_palette, conv_destroy};

/* Makes a format converter. */
HRESULT wic_converter_create(IWICFormatConverter **out) {
  wic_src *s = src_new(sizeof(wic_conv), &wicconv_vtbl, &conv_ops);
  *out = (IWICFormatConverter *)s;
  return s ? S_OK : E_OUTOFMEMORY;
}

/* Starts the converter: the source and the format of the result. The
 * converter does not dither and does not make indexed pixels. */
static HRESULT cv_Initialize(IWICFormatConverter *This, IWICBitmapSource *src, REFWICPixelFormatGUID dst,
                             WICBitmapDitherType dither, IWICPalette *pal, double alpha,
                             WICBitmapPaletteType translate) {
  wic_conv *c = (wic_conv *)This;
  const wic_format *df;
  GUID sfmt;
  HRESULT hr;
  (void)dither;
  (void)pal;
  (void)alpha;
  (void)translate;
  if (!src)
    return E_INVALIDARG;
  if (c->s.ready)
    return WINCODEC_ERR_WRONGSTATE;
  hr = IWICBitmapSource_GetPixelFormat(src, &sfmt);
  if (FAILED(hr))
    return hr;
  c->sf = wic_format_of(&sfmt);
  df = wic_format_of(dst);
  if (!c->sf || !df || (df != c->sf && !wic_can_write(df)))
    return WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT;
  hr = IWICBitmapSource_GetSize(src, &c->s.w, &c->s.h);
  if (FAILED(hr))
    return hr;
  IWICBitmapSource_GetResolution(src, &c->s.dpix, &c->s.dpiy);
  if (c->sf->kind == WF_INDEXED)
    c->npal = wic_source_palette(src, c->pal);
  c->src = src;
  IWICBitmapSource_AddRef(src);
  c->s.fmt = df;
  c->s.ready = 1;
  return S_OK;
}

/* Tells if the converter can change one format to another. */
static HRESULT cv_CanConvert(IWICFormatConverter *This, REFWICPixelFormatGUID src, REFWICPixelFormatGUID dst,
                             BOOL *can) {
  const wic_format *sf = wic_format_of(src), *df = wic_format_of(dst);
  (void)This;
  if (!can)
    return E_INVALIDARG;
  *can = sf && df && (sf == df || wic_can_write(df));
  return S_OK;
}

/* The scaler and the flip rotator: they keep all the pixels of the
 * source. */

/* A scaler or a flip rotator. */
typedef struct wic_cached {
  wic_src s;
  wic_image img; /* the pixels of the source */
  WICBitmapInterpolationMode mode;
  WICBitmapTransformOptions opt;
} wic_cached;

/* Copies the palette of the source. */
static HRESULT cached_palette(wic_src *s, IWICPalette *p) {
  wic_cached *c = (wic_cached *)s;
  if (!c->img.npal)
    return WINCODEC_ERR_PALETTEUNAVAILABLE;
  return wic_palette_set(p, c->img.pal, c->img.npal);
}

/* Frees the pixels of the source. */
static void cached_destroy(wic_src *s) {
  free(((wic_cached *)s)->img.px);
}

/* Gives the value of a pixel of an image as a number of bpp bits (at
 * most 32 bits) or copies it (more bits). */
static void copy_pixel(const wic_image *img, UINT sx, UINT sy, uint8_t *drow, UINT dx) {
  const uint8_t *srow = img->px + (size_t)sy * img->stride;
  if (img->bpp >= 8) {
    memcpy(drow + (size_t)dx * (img->bpp / 8), srow + (size_t)sx * (img->bpp / 8), img->bpp / 8);
  } else {
    UINT sb = sx * img->bpp, db = dx * img->bpp;
    unsigned m = (1u << img->bpp) - 1;
    unsigned v = (srow[sb >> 3] >> (8 - img->bpp - (sb & 7))) & m;
    unsigned sh = 8 - img->bpp - (db & 7);
    drow[db >> 3] = (uint8_t)((drow[db >> 3] & ~(m << sh)) | (v << sh));
  }
}

/* Gives 1 when the scaler can interpolate a format (8 bits for each
 * channel). */
static int can_filter(const wic_format *f) {
  switch (f->kind) {
  case WF_GRAY:
    return f->bpp == 8;
  case WF_BGR24:
  case WF_RGB24:
  case WF_BGR32:
  case WF_BGRA32:
  case WF_PBGRA32:
  case WF_RGB32:
  case WF_RGBA32:
  case WF_PRGBA32:
  case WF_A8:
    return 1;
  default:
    return 0;
  }
}

/* The weights of the source pixels for one pixel of the result. */
typedef struct taps {
  UINT first, n;
  int *w; /* n weights with the sum 65536 */
} taps;

/* Computes the weights of a tent filter for an axis from n source
 * pixels to m pixels. When the image becomes smaller, the filter is
 * wider, so that all source pixels have an effect. */
static taps *make_taps(UINT n, UINT m) {
  double scale = (double)n / m, radius = scale > 1.0 ? scale : 1.0;
  taps *t = (taps *)calloc(m, sizeof(taps));
  UINT i;
  if (!t)
    return NULL;
  for (i = 0; i < m; i++) {
    double c = (i + 0.5) * scale - 0.5, sum = 0;
    long lo = (long)floor(c - radius) + 1, hi = (long)ceil(c + radius) - 1, k;
    int total = 0;
    double *tmp;
    if (lo < 0)
      lo = 0;
    if (hi > (long)n - 1)
      hi = (long)n - 1;
    if (hi < lo)
      hi = lo;
    t[i].first = (UINT)lo;
    t[i].n = (UINT)(hi - lo + 1);
    t[i].w = (int *)malloc(t[i].n * sizeof(int));
    tmp = (double *)malloc(t[i].n * sizeof(double));
    if (!t[i].w || !tmp) {
      free(tmp);
      t[i].n = 0;
      continue;
    }
    for (k = lo; k <= hi; k++) {
      double d = fabs((double)k - c) / radius, v = d < 1.0 ? 1.0 - d : 0.0;
      tmp[k - lo] = v;
      sum += v;
    }
    for (k = 0; k < (long)t[i].n; k++) {
      t[i].w[k] = sum > 0 ? (int)(tmp[k] / sum * 65536.0 + 0.5) : (k == 0 ? 65536 : 0);
      total += t[i].w[k];
    }
    t[i].w[0] += 65536 - total; /* the sum is exactly 65536 */
    free(tmp);
  }
  return t;
}

/* Frees the weights of an axis. */
static void free_taps(taps *t, UINT m) {
  UINT i;
  if (!t)
    return;
  for (i = 0; i < m; i++)
    free(t[i].w);
  free(t);
}

/* Copies scaled pixels. */
static HRESULT scaler_copy(wic_src *s, const WICRect *r, UINT stride, BYTE *buf) {
  wic_cached *c = (wic_cached *)s;
  const wic_image *img = &c->img;
  INT x, y;
  if (c->mode == WICBitmapInterpolationModeNearestNeighbor || !can_filter(s->fmt) ||
      (img->w == s->w && img->h == s->h)) {
    for (y = 0; y < r->Height; y++) {
      UINT dy = (UINT)(r->Y + y), sy = (UINT)(((uint64_t)dy * 2 + 1) * img->h / (2 * (uint64_t)s->h));
      uint8_t *drow = buf + (size_t)y * stride;
      for (x = 0; x < r->Width; x++) {
        UINT dx = (UINT)(r->X + x), sx = (UINT)(((uint64_t)dx * 2 + 1) * img->w / (2 * (uint64_t)s->w));
        copy_pixel(img, sx, sy, drow, (UINT)x);
      }
    }
    return S_OK;
  } else {
    UINT ch = img->bpp / 8, k;
    taps *tx = make_taps(img->w, s->w), *ty = make_taps(img->h, s->h);
    int64_t *acc = (int64_t *)malloc((size_t)r->Width * ch * sizeof(int64_t));
    HRESULT hr = S_OK;
    if (!tx || !ty || !acc) {
      hr = E_OUTOFMEMORY;
    } else {
      for (y = 0; y < r->Height; y++) {
        const taps *vy = &ty[r->Y + y];
        uint8_t *drow = buf + (size_t)y * stride;
        memset(acc, 0, (size_t)r->Width * ch * sizeof(int64_t));
        for (k = 0; k < vy->n; k++) {
          const uint8_t *srow = img->px + (size_t)(vy->first + k) * img->stride;
          int wy = vy->w[k];
          for (x = 0; x < r->Width; x++) {
            const taps *vx = &tx[r->X + x];
            UINT j, q;
            for (q = 0; q < ch; q++) {
              int64_t v = 0;
              for (j = 0; j < vx->n; j++)
                v += (int64_t)vx->w[j] * srow[(size_t)(vx->first + j) * ch + q];
              acc[(size_t)x * ch + q] += v * wy;
            }
          }
        }
        for (x = 0; x < r->Width * (INT)ch; x++) {
          int64_t v = (acc[x] + ((int64_t)1 << 31)) >> 32;
          drow[x] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
        }
      }
    }
    free(acc);
    free_taps(tx, s->w);
    free_taps(ty, s->h);
    return hr;
  }
}

static const src_ops scaler_ops = {&IID_IWICBitmapScaler, scaler_copy, cached_palette, cached_destroy};

/* Makes a scaler. */
HRESULT wic_scaler_create(IWICBitmapScaler **out) {
  wic_src *s = src_new(sizeof(wic_cached), &wicscaler_vtbl, &scaler_ops);
  *out = (IWICBitmapScaler *)s;
  return s ? S_OK : E_OUTOFMEMORY;
}

/* Starts the scaler: it reads all the pixels of the source. Nearest
 * neighbor keeps the pixels. The other modes use a tent filter for the
 * formats with 8 bits for each channel, and nearest neighbor for the
 * other formats. */
static HRESULT sc_Initialize(IWICBitmapScaler *This, IWICBitmapSource *src, UINT w, UINT h,
                             WICBitmapInterpolationMode mode) {
  wic_cached *c = (wic_cached *)This;
  HRESULT hr;
  if (!src || !w || !h || w > WIC_MAX_SIZE || h > WIC_MAX_SIZE)
    return E_INVALIDARG;
  if (c->s.ready)
    return WINCODEC_ERR_WRONGSTATE;
  hr = read_source(src, &c->img);
  if (FAILED(hr))
    return hr;
  c->mode = mode;
  c->s.w = w;
  c->s.h = h;
  c->s.fmt = wic_format_of(c->img.fmt);
  c->s.dpix = c->img.dpix;
  c->s.dpiy = c->img.dpiy;
  c->s.ready = 1;
  return S_OK;
}

/* Copies rotated and flipped pixels. */
static HRESULT flip_copy(wic_src *s, const WICRect *r, UINT stride, BYTE *buf) {
  wic_cached *c = (wic_cached *)s;
  const wic_image *img = &c->img;
  UINT rot = (UINT)c->opt & 3;
  INT x, y;
  for (y = 0; y < r->Height; y++) {
    uint8_t *drow = buf + (size_t)y * stride;
    for (x = 0; x < r->Width; x++) {
      UINT dx = (UINT)(r->X + x), dy = (UINT)(r->Y + y), sx, sy;
      /* First undo the flip, then undo the rotation. */
      if (c->opt & WICBitmapTransformFlipHorizontal)
        dx = s->w - 1 - dx;
      if (c->opt & WICBitmapTransformFlipVertical)
        dy = s->h - 1 - dy;
      switch (rot) {
      case 1: /* 90 degrees clockwise */
        sx = dy;
        sy = img->h - 1 - dx;
        break;
      case 2:
        sx = img->w - 1 - dx;
        sy = img->h - 1 - dy;
        break;
      case 3:
        sx = img->w - 1 - dy;
        sy = dx;
        break;
      default:
        sx = dx;
        sy = dy;
        break;
      }
      copy_pixel(img, sx, sy, drow, (UINT)x);
    }
  }
  return S_OK;
}

static const src_ops flip_ops = {&IID_IWICBitmapFlipRotator, flip_copy, cached_palette, cached_destroy};

/* Makes a flip rotator. */
HRESULT wic_flip_create(IWICBitmapFlipRotator **out) {
  wic_src *s = src_new(sizeof(wic_cached), &wicflip_vtbl, &flip_ops);
  *out = (IWICBitmapFlipRotator *)s;
  return s ? S_OK : E_OUTOFMEMORY;
}

/* Starts the flip rotator: it reads all the pixels of the source. The
 * rotation is clockwise and comes before the flip. */
static HRESULT fl_Initialize(IWICBitmapFlipRotator *This, IWICBitmapSource *src, WICBitmapTransformOptions opt) {
  wic_cached *c = (wic_cached *)This;
  HRESULT hr;
  if (!src || ((UINT)opt & ~(3u | WICBitmapTransformFlipHorizontal | WICBitmapTransformFlipVertical)))
    return E_INVALIDARG;
  if (c->s.ready)
    return WINCODEC_ERR_WRONGSTATE;
  hr = read_source(src, &c->img);
  if (FAILED(hr))
    return hr;
  c->opt = opt;
  c->s.fmt = wic_format_of(c->img.fmt);
  if ((UINT)opt & 1) {
    c->s.w = c->img.h;
    c->s.h = c->img.w;
    c->s.dpix = c->img.dpiy;
    c->s.dpiy = c->img.dpix;
  } else {
    c->s.w = c->img.w;
    c->s.h = c->img.h;
    c->s.dpix = c->img.dpix;
    c->s.dpiy = c->img.dpiy;
  }
  c->s.ready = 1;
  return S_OK;
}

/* The clipper. */

/* A clipper: a rectangle of its source. */
typedef struct wic_clip {
  wic_src s;
  IWICBitmapSource *src;
  WICRect r;
} wic_clip;

/* Copies pixels of the rectangle of the source. */
static HRESULT clip_copy(wic_src *s, const WICRect *r, UINT stride, BYTE *buf) {
  wic_clip *c = (wic_clip *)s;
  WICRect q = *r;
  q.X += c->r.X;
  q.Y += c->r.Y;
  return IWICBitmapSource_CopyPixels(c->src, &q, stride,
                                     stride * (UINT)(r->Height - 1) + wic_row_bytes(s->fmt, (UINT)r->Width), buf);
}

/* Copies the palette of the source. */
static HRESULT clip_palette(wic_src *s, IWICPalette *p) {
  return IWICBitmapSource_CopyPalette(((wic_clip *)s)->src, p);
}

/* Releases the source. */
static void clip_destroy(wic_src *s) {
  wic_clip *c = (wic_clip *)s;
  if (c->src)
    IWICBitmapSource_Release(c->src);
}

static const src_ops clip_ops = {&IID_IWICBitmapClipper, clip_copy, clip_palette, clip_destroy};

/* Makes a clipper. */
HRESULT wic_clipper_create(IWICBitmapClipper **out) {
  wic_src *s = src_new(sizeof(wic_clip), &wicclipper_vtbl, &clip_ops);
  *out = (IWICBitmapClipper *)s;
  return s ? S_OK : E_OUTOFMEMORY;
}

/* Starts the clipper with a rectangle of the source. */
static HRESULT cl_Initialize(IWICBitmapClipper *This, IWICBitmapSource *src, const WICRect *r) {
  wic_clip *c = (wic_clip *)This;
  UINT w = 0, h = 0;
  GUID fmt;
  HRESULT hr;
  if (!src || !r)
    return E_INVALIDARG;
  if (c->s.ready)
    return WINCODEC_ERR_WRONGSTATE;
  hr = IWICBitmapSource_GetSize(src, &w, &h);
  if (SUCCEEDED(hr))
    hr = IWICBitmapSource_GetPixelFormat(src, &fmt);
  if (FAILED(hr))
    return hr;
  if (r->X < 0 || r->Y < 0 || r->Width <= 0 || r->Height <= 0 || (UINT)r->X + (UINT)r->Width > w ||
      (UINT)r->Y + (UINT)r->Height > h)
    return E_INVALIDARG;
  c->s.fmt = wic_format_of(&fmt);
  if (!c->s.fmt)
    return WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT;
  IWICBitmapSource_GetResolution(src, &c->s.dpix, &c->s.dpiy);
  c->src = src;
  IWICBitmapSource_AddRef(src);
  c->r = *r;
  c->s.w = (UINT)r->Width;
  c->s.h = (UINT)r->Height;
  c->s.ready = 1;
  return S_OK;
}

#include "wic_thunks_source.h"
