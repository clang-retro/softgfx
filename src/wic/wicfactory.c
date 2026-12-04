/* wicfactory.c - the imaging factory, palettes and streams of the
 * softgfx WIC, and SgfxWICCreateImagingFactory.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wic_int.h"

static const IWICPaletteVtbl wicpalette_vtbl;
static const IWICStreamVtbl wicstream_vtbl;
static const IWICImagingFactoryVtbl wicfactory_vtbl;

/* Palettes. */

/* A palette. */
typedef struct wic_pal {
  const IWICPaletteVtbl *lpVtbl;
  LONG ref;
  WICBitmapPaletteType type;
  WICColor c[256];
  UINT n;
} wic_pal;

/* Makes a palette (no colors). */
HRESULT wic_palette_create(IWICPalette **out) {
  wic_pal *p = (wic_pal *)calloc(1, sizeof(*p));
  *out = NULL;
  if (!p)
    return E_OUTOFMEMORY;
  p->lpVtbl = &wicpalette_vtbl;
  p->ref = 1;
  *out = (IWICPalette *)p;
  return S_OK;
}

/* Reads the colors of any palette (at most 256). */
UINT wic_palette_colors(IWICPalette *p, WICColor *out) {
  UINT n = 0, got = 0;
  if (FAILED(IWICPalette_GetColorCount(p, &n)) || !n)
    return 0;
  if (n > 256)
    n = 256;
  if (FAILED(IWICPalette_GetColors(p, n, out, &got)))
    return 0;
  return got;
}

/* Sets a palette to colors. */
HRESULT wic_palette_set(IWICPalette *p, const WICColor *c, UINT n) {
  if (((wic_pal *)p)->lpVtbl == &wicpalette_vtbl) {
    wic_pal *q = (wic_pal *)p;
    memcpy(q->c, c, n * sizeof(WICColor));
    q->n = n;
    q->type = WICBitmapPaletteTypeCustom;
    return S_OK;
  }
  return IWICPalette_InitializeCustom(p, (WICColor *)c, n);
}

/* Gives the interfaces of a palette. */
static HRESULT pal_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IWICPalette, NULL};
  if (!ppv)
    return E_INVALIDARG;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((wic_pal *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG pal_AddRef(IUnknown *This) {
  return (ULONG)++((wic_pal *)This)->ref;
}

/* Removes a reference. Frees the palette at 0. */
static ULONG pal_Release(IUnknown *This) {
  wic_pal *p = (wic_pal *)This;
  LONG r = --p->ref;
  if (!r)
    free(p);
  return (ULONG)r;
}

/* Adds a color cube of r x g x b levels to a palette. */
static void cube(wic_pal *p, UINT r, UINT g, UINT b) {
  UINT i, j, k;
  for (i = 0; i < r; i++)
    for (j = 0; j < g; j++)
      for (k = 0; k < b; k++)
        p->c[p->n++] = 0xFF000000u | ((i * 255 / (r - 1)) << 16) | ((j * 255 / (g - 1)) << 8) | (k * 255 / (b - 1));
}

/* Sets a palette to a fixed palette. The halftone palettes are color
 * cubes. */
static HRESULT pal_InitializePredefined(IWICPalette *This, WICBitmapPaletteType type, BOOL transparent) {
  wic_pal *p = (wic_pal *)This;
  UINT i, levels = 0;
  p->n = 0;
  switch (type) {
  case WICBitmapPaletteTypeFixedBW:
    p->c[p->n++] = 0xFF000000u;
    p->c[p->n++] = 0xFFFFFFFFu;
    break;
  case WICBitmapPaletteTypeFixedHalftone8:
    cube(p, 2, 2, 2);
    break;
  case WICBitmapPaletteTypeFixedHalftone27:
    cube(p, 3, 3, 3);
    break;
  case WICBitmapPaletteTypeFixedHalftone64:
    cube(p, 4, 4, 4);
    break;
  case WICBitmapPaletteTypeFixedHalftone125:
    cube(p, 5, 5, 5);
    break;
  case WICBitmapPaletteTypeFixedHalftone216:
    cube(p, 6, 6, 6);
    break;
  case WICBitmapPaletteTypeFixedHalftone252:
    cube(p, 6, 7, 6);
    break;
  case WICBitmapPaletteTypeFixedHalftone256:
    cube(p, 8, 8, 4);
    break;
  case WICBitmapPaletteTypeFixedGray4:
    levels = 4;
    break;
  case WICBitmapPaletteTypeFixedGray16:
    levels = 16;
    break;
  case WICBitmapPaletteTypeFixedGray256:
    levels = 256;
    break;
  default:
    return E_INVALIDARG;
  }
  for (i = 0; i < levels; i++) {
    WICColor v = i * 255 / (levels - 1);
    p->c[p->n++] = 0xFF000000u | (v << 16) | (v << 8) | v;
  }
  if (transparent && p->n < 256)
    p->c[p->n++] = 0;
  p->type = type;
  return S_OK;
}

/* Sets a palette to the colors of the program. */
static HRESULT pal_InitializeCustom(IWICPalette *This, WICColor *c, UINT n) {
  wic_pal *p = (wic_pal *)This;
  if ((n && !c) || n > 256)
    return E_INVALIDARG;
  if (n)
    memcpy(p->c, c, n * sizeof(WICColor));
  p->n = n;
  p->type = WICBitmapPaletteTypeCustom;
  return S_OK;
}

/* Sets a palette to the most frequent colors of a bitmap. The colors
 * are put in groups of 5 bits for each channel; each color of the
 * palette is the mean of a group. */
static HRESULT pal_InitializeFromBitmap(IWICPalette *This, IWICBitmapSource *src, UINT count, BOOL transparent) {
  wic_pal *p = (wic_pal *)This;
  IWICFormatConverter *cv = NULL;
  UINT w = 0, h = 0, i, want;
  uint8_t *px = NULL;
  uint32_t *hist = NULL;
  uint64_t (*sum)[3] = NULL;
  HRESULT hr;
  if (!src || count < 2 || count > 256)
    return E_INVALIDARG;
  want = transparent ? count - 1 : count;
  hr = wic_converter_create(&cv);
  if (SUCCEEDED(hr))
    hr = IWICFormatConverter_Initialize(cv, src, &GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, NULL, 0.0,
                                        WICBitmapPaletteTypeCustom);
  if (SUCCEEDED(hr))
    hr = IWICFormatConverter_GetSize(cv, &w, &h);
  if (SUCCEEDED(hr)) {
    px = (uint8_t *)malloc((size_t)w * h * 4);
    hist = (uint32_t *)calloc(32768, sizeof(uint32_t));
    sum = (uint64_t(*)[3])calloc(32768, sizeof(*sum));
    if (!px || !hist || !sum)
      hr = E_OUTOFMEMORY;
  }
  if (SUCCEEDED(hr))
    hr = IWICFormatConverter_CopyPixels(cv, NULL, w * 4, w * h * 4, px);
  if (SUCCEEDED(hr)) {
    size_t k;
    for (k = 0; k < (size_t)w * h; k++) {
      const uint8_t *q = px + k * 4;
      UINT key = ((UINT)(q[2] >> 3) << 10) | ((UINT)(q[1] >> 3) << 5) | (UINT)(q[0] >> 3);
      hist[key]++;
      sum[key][0] += q[2];
      sum[key][1] += q[1];
      sum[key][2] += q[0];
    }
    p->n = 0;
    for (i = 0; i < want; i++) {
      UINT best = 0, key;
      for (key = 1; key < 32768; key++)
        if (hist[key] > hist[best])
          best = key;
      if (!hist[best])
        break;
      p->c[p->n++] = 0xFF000000u | ((WICColor)(sum[best][0] / hist[best]) << 16) |
                     ((WICColor)(sum[best][1] / hist[best]) << 8) | (WICColor)(sum[best][2] / hist[best]);
      hist[best] = 0;
    }
    if (transparent)
      p->c[p->n++] = 0;
    p->type = WICBitmapPaletteTypeMedianCut;
  }
  free(px);
  free(hist);
  free(sum);
  if (cv)
    IWICFormatConverter_Release(cv);
  return hr;
}

/* Sets a palette to the colors of another palette. */
static HRESULT pal_InitializeFromPalette(IWICPalette *This, IWICPalette *other) {
  wic_pal *p = (wic_pal *)This;
  WICBitmapPaletteType t = WICBitmapPaletteTypeCustom;
  if (!other)
    return E_INVALIDARG;
  p->n = wic_palette_colors(other, p->c);
  IWICPalette_GetType(other, &t);
  p->type = t;
  return S_OK;
}

/* Gives the type of the palette. */
static HRESULT pal_GetType(IWICPalette *This, WICBitmapPaletteType *t) {
  if (!t)
    return E_INVALIDARG;
  *t = ((wic_pal *)This)->type;
  return S_OK;
}

/* Gives the number of colors. */
static HRESULT pal_GetColorCount(IWICPalette *This, UINT *n) {
  if (!n)
    return E_INVALIDARG;
  *n = ((wic_pal *)This)->n;
  return S_OK;
}

/* Copies at most n colors. */
static HRESULT pal_GetColors(IWICPalette *This, UINT n, WICColor *c, UINT *actual) {
  wic_pal *p = (wic_pal *)This;
  if (!c || !actual)
    return E_INVALIDARG;
  if (n > p->n)
    n = p->n;
  memcpy(c, p->c, n * sizeof(WICColor));
  *actual = n;
  return S_OK;
}

/* Tells if the palette has only black and white. */
static HRESULT pal_IsBlackWhite(IWICPalette *This, BOOL *out) {
  wic_pal *p = (wic_pal *)This;
  if (!out)
    return E_INVALIDARG;
  *out = p->type == WICBitmapPaletteTypeFixedBW ||
         (p->n == 2 && ((p->c[0] | p->c[1]) & 0xFFFFFFu) == 0xFFFFFFu && ((p->c[0] ^ p->c[1]) & 0xFFFFFFu) == 0xFFFFFFu);
  return S_OK;
}

/* Tells if the palette has only gray colors. */
static HRESULT pal_IsGrayscale(IWICPalette *This, BOOL *out) {
  wic_pal *p = (wic_pal *)This;
  UINT i;
  if (!out)
    return E_INVALIDARG;
  *out = p->n > 0;
  for (i = 0; i < p->n; i++) {
    WICColor c = p->c[i];
    if (((c >> 16) & 255) != ((c >> 8) & 255) || ((c >> 8) & 255) != (c & 255))
      *out = FALSE;
  }
  return S_OK;
}

/* Tells if a color of the palette is not opaque. */
static HRESULT pal_HasAlpha(IWICPalette *This, BOOL *out) {
  wic_pal *p = (wic_pal *)This;
  UINT i;
  if (!out)
    return E_INVALIDARG;
  *out = FALSE;
  for (i = 0; i < p->n; i++)
    if ((p->c[i] >> 24) != 255)
      *out = TRUE;
  return S_OK;
}

/* Streams. */

#define ST_NONE 0
#define ST_MEMORY 1
#define ST_FILE 2
#define ST_WRAP 3

/* A stream: memory of the program, a file, or another stream (all of
 * it or a region of it). */
typedef struct wic_stream {
  const IWICStreamVtbl *lpVtbl;
  LONG ref;
  int kind;
  uint8_t *mem;
  uint64_t size, pos; /* memory and regions */
  FILE *f;
  IStream *inner;
  int region;
  uint64_t base;
} wic_stream;

/* Makes a stream. */
HRESULT wic_stream_create(IWICStream **out) {
  wic_stream *s = (wic_stream *)calloc(1, sizeof(*s));
  *out = NULL;
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = &wicstream_vtbl;
  s->ref = 1;
  *out = (IWICStream *)s;
  return S_OK;
}

/* Gives the interfaces of a stream. */
static HRESULT st_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  /* Copies of IID_IStream and IID_ISequentialStream: on Windows these
   * come from libuuid.a, and softgfx does not need that library. */
  static const IID iid_stream = {0x0000000c, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
  static const IID iid_seq = {0x0c733a30, 0x2a1c, 0x11ce, {0xad, 0xe5, 0x00, 0xaa, 0x00, 0x44, 0x77, 0x3a}};
  static const IID *const ids[] = {&IID_IWICStream, &iid_stream, &iid_seq, NULL};
  if (!ppv)
    return E_INVALIDARG;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((wic_stream *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG st_AddRef(IUnknown *This) {
  return (ULONG)++((wic_stream *)This)->ref;
}

/* Removes a reference. At 0, it closes the file or releases the other
 * stream. */
static ULONG st_Release(IUnknown *This) {
  wic_stream *s = (wic_stream *)This;
  LONG r = --s->ref;
  if (!r) {
    if (s->f)
      fclose(s->f);
    if (s->inner)
      IStream_Release(s->inner);
    free(s);
  }
  return (ULONG)r;
}

/* Gives the size of a file stream. */
static uint64_t file_size(FILE *f) {
  long at = ftell(f), end;
  fseek(f, 0, SEEK_END);
  end = ftell(f);
  fseek(f, at, SEEK_SET);
  return end < 0 ? 0 : (uint64_t)end;
}

/* Reads bytes. */
static HRESULT st_Read(ISequentialStream *This, void *pv, ULONG cb, ULONG *got) {
  wic_stream *s = (wic_stream *)This;
  ULONG n = 0;
  HRESULT hr = S_OK;
  if (!pv)
    return STG_E_INVALIDPOINTER;
  switch (s->kind) {
  case ST_MEMORY:
    n = s->pos >= s->size ? 0 : (ULONG)(s->size - s->pos < cb ? s->size - s->pos : cb);
    memcpy(pv, s->mem + s->pos, n);
    s->pos += n;
    break;
  case ST_FILE:
    n = (ULONG)fread(pv, 1, cb, s->f);
    break;
  case ST_WRAP:
    if (s->region) {
      LARGE_INTEGER at;
      uint64_t left = s->pos >= s->size ? 0 : s->size - s->pos;
      if (cb > left)
        cb = (ULONG)left;
      at.QuadPart = (int64_t)(s->base + s->pos);
      hr = IStream_Seek(s->inner, at, STREAM_SEEK_SET, NULL);
      if (SUCCEEDED(hr) && cb)
        hr = ISequentialStream_Read((ISequentialStream *)s->inner, pv, cb, &n);
      s->pos += n;
    } else {
      hr = ISequentialStream_Read((ISequentialStream *)s->inner, pv, cb, &n);
    }
    break;
  default:
    return WINCODEC_ERR_NOTINITIALIZED;
  }
  if (got)
    *got = n;
  if (FAILED(hr))
    return hr;
  return n < cb ? S_FALSE : S_OK;
}

/* Writes bytes. Memory streams do not become larger. */
static HRESULT st_Write(ISequentialStream *This, const void *pv, ULONG cb, ULONG *put) {
  wic_stream *s = (wic_stream *)This;
  ULONG n = 0;
  HRESULT hr = S_OK;
  if (!pv)
    return STG_E_INVALIDPOINTER;
  switch (s->kind) {
  case ST_MEMORY:
    if (s->pos + cb > s->size) {
      hr = STG_E_MEDIUMFULL;
      break;
    }
    memcpy(s->mem + s->pos, pv, cb);
    s->pos += cb;
    n = cb;
    break;
  case ST_FILE:
    n = (ULONG)fwrite(pv, 1, cb, s->f);
    if (n < cb)
      hr = STG_E_MEDIUMFULL;
    break;
  case ST_WRAP:
    if (s->region) {
      LARGE_INTEGER at;
      if (s->pos + cb > s->size) {
        hr = STG_E_MEDIUMFULL;
        break;
      }
      at.QuadPart = (int64_t)(s->base + s->pos);
      hr = IStream_Seek(s->inner, at, STREAM_SEEK_SET, NULL);
      if (SUCCEEDED(hr))
        hr = ISequentialStream_Write((ISequentialStream *)s->inner, pv, cb, &n);
      s->pos += n;
    } else {
      hr = ISequentialStream_Write((ISequentialStream *)s->inner, pv, cb, &n);
    }
    break;
  default:
    return WINCODEC_ERR_NOTINITIALIZED;
  }
  if (put)
    *put = n;
  return hr;
}

/* Moves the position. */
static HRESULT st_Seek(IStream *This, LARGE_INTEGER move, DWORD origin, ULARGE_INTEGER *out) {
  wic_stream *s = (wic_stream *)This;
  int64_t from, to;
  if (s->kind == ST_NONE)
    return WINCODEC_ERR_NOTINITIALIZED;
  if (s->kind == ST_WRAP && !s->region)
    return IStream_Seek(s->inner, move, origin, out);
  if (s->kind == ST_FILE) {
    if (origin == STREAM_SEEK_SET)
      from = 0;
    else if (origin == STREAM_SEEK_CUR)
      from = ftell(s->f);
    else if (origin == STREAM_SEEK_END)
      from = (int64_t)file_size(s->f);
    else
      return STG_E_INVALIDFUNCTION;
    to = from + move.QuadPart;
    if (to < 0 || to > 0x7FFFFFFF || fseek(s->f, (long)to, SEEK_SET) != 0)
      return STG_E_INVALIDFUNCTION;
  } else {
    if (origin == STREAM_SEEK_SET)
      from = 0;
    else if (origin == STREAM_SEEK_CUR)
      from = (int64_t)s->pos;
    else if (origin == STREAM_SEEK_END)
      from = (int64_t)s->size;
    else
      return STG_E_INVALIDFUNCTION;
    to = from + move.QuadPart;
    if (to < 0 || (uint64_t)to > s->size)
      return STG_E_INVALIDFUNCTION;
    s->pos = (uint64_t)to;
  }
  if (out)
    out->QuadPart = (uint64_t)to;
  return S_OK;
}

/* Changes the size: softgfx streams do not support it. */
static HRESULT st_SetSize(IStream *This, ULARGE_INTEGER size) {
  (void)This;
  (void)size;
  return E_NOTIMPL;
}

/* Copies bytes to another stream. */
static HRESULT st_CopyTo(IStream *This, IStream *dst, ULARGE_INTEGER cb, ULARGE_INTEGER *read,
                         ULARGE_INTEGER *written) {
  uint8_t buf[4096];
  uint64_t left = cb.QuadPart, r = 0, w = 0;
  HRESULT hr = S_OK;
  if (!dst)
    return STG_E_INVALIDPOINTER;
  while (left) {
    ULONG got = 0, put = 0, want = left < sizeof(buf) ? (ULONG)left : (ULONG)sizeof(buf);
    hr = st_Read((ISequentialStream *)This, buf, want, &got);
    if (FAILED(hr) || !got)
      break;
    r += got;
    hr = ISequentialStream_Write((ISequentialStream *)dst, buf, got, &put);
    w += put;
    if (FAILED(hr))
      break;
    left -= got;
  }
  if (read)
    read->QuadPart = r;
  if (written)
    written->QuadPart = w;
  return FAILED(hr) ? hr : S_OK;
}

/* Commits the changes: a file stream flushes its buffers. */
static HRESULT st_Commit(IStream *This, DWORD flags) {
  wic_stream *s = (wic_stream *)This;
  (void)flags;
  if (s->f)
    fflush(s->f);
  return S_OK;
}

/* Reverts the changes: softgfx streams do not support it. */
static HRESULT st_Revert(IStream *This) {
  (void)This;
  return E_NOTIMPL;
}

/* Locks a region: softgfx streams do not support it. */
static HRESULT st_LockRegion(IStream *This, ULARGE_INTEGER off, ULARGE_INTEGER cb, DWORD type) {
  (void)This;
  (void)off;
  (void)cb;
  (void)type;
  return STG_E_INVALIDFUNCTION;
}

/* Unlocks a region: softgfx streams do not support it. */
static HRESULT st_UnlockRegion(IStream *This, ULARGE_INTEGER off, ULARGE_INTEGER cb, DWORD type) {
  (void)This;
  (void)off;
  (void)cb;
  (void)type;
  return STG_E_INVALIDFUNCTION;
}

/* Gives the description of the stream (no name). */
static HRESULT st_Stat(IStream *This, STATSTG *st, DWORD flags) {
  wic_stream *s = (wic_stream *)This;
  (void)flags;
  if (!st)
    return STG_E_INVALIDPOINTER;
  if (s->kind == ST_NONE)
    return WINCODEC_ERR_NOTINITIALIZED;
  if (s->kind == ST_WRAP && !s->region)
    return IStream_Stat(s->inner, st, flags | STATFLAG_NONAME);
  memset(st, 0, sizeof(*st));
  st->type = STGTY_STREAM;
  st->cbSize.QuadPart = s->kind == ST_FILE ? file_size(s->f) : s->size;
  return S_OK;
}

/* Makes a copy of the stream: softgfx streams do not support it. */
static HRESULT st_Clone(IStream *This, IStream **out) {
  (void)This;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Starts the stream on another stream. */
static HRESULT st_InitializeFromIStream(IWICStream *This, IStream *inner) {
  wic_stream *s = (wic_stream *)This;
  if (!inner)
    return E_INVALIDARG;
  if (s->kind != ST_NONE)
    return WINCODEC_ERR_WRONGSTATE;
  s->kind = ST_WRAP;
  s->inner = inner;
  IStream_AddRef(inner);
  return S_OK;
}

/* Starts the stream on a file. GENERIC_READ reads the file; with
 * GENERIC_WRITE, the stream makes a new file. */
static HRESULT st_InitializeFromFilename(IWICStream *This, LPCWSTR name, DWORD access) {
  wic_stream *s = (wic_stream *)This;
  char *path;
  const char *mode;
  if (!name)
    return E_INVALIDARG;
  if (s->kind != ST_NONE)
    return WINCODEC_ERR_WRONGSTATE;
  if ((access & GENERIC_WRITE) && (access & GENERIC_READ))
    mode = "w+b";
  else if (access & GENERIC_WRITE)
    mode = "wb";
  else
    mode = "rb";
  path = dw_path_from_wide((const WCHAR *)name);
  if (!path)
    return E_OUTOFMEMORY;
  s->f = fopen(path, mode);
  free(path);
  if (!s->f)
    return (access & GENERIC_WRITE) ? STG_E_ACCESSDENIED : STG_E_FILENOTFOUND;
  s->kind = ST_FILE;
  return S_OK;
}

/* Starts the stream on memory of the program. */
static HRESULT st_InitializeFromMemory(IWICStream *This, WICInProcPointer mem, DWORD size) {
  wic_stream *s = (wic_stream *)This;
  if (!mem)
    return E_INVALIDARG;
  if (s->kind != ST_NONE)
    return WINCODEC_ERR_WRONGSTATE;
  s->kind = ST_MEMORY;
  s->mem = mem;
  s->size = size;
  s->pos = 0;
  return S_OK;
}

/* Starts the stream on a region of another stream. */
static HRESULT st_InitializeFromIStreamRegion(IWICStream *This, IStream *inner, ULARGE_INTEGER off,
                                              ULARGE_INTEGER max) {
  wic_stream *s = (wic_stream *)This;
  HRESULT hr = st_InitializeFromIStream(This, inner);
  if (FAILED(hr))
    return hr;
  s->region = 1;
  s->base = off.QuadPart;
  s->size = max.QuadPart;
  s->pos = 0;
  return S_OK;
}

/* The factory. */

/* An imaging factory. It has no state. */
typedef struct wic_factory {
  const IWICImagingFactoryVtbl *lpVtbl;
  LONG ref;
} wic_factory;

/* Gives the interfaces of the factory. */
static HRESULT wf_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IWICImagingFactory, NULL};
  if (!ppv)
    return E_INVALIDARG;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((wic_factory *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG wf_AddRef(IUnknown *This) {
  return (ULONG)++((wic_factory *)This)->ref;
}

/* Removes a reference. Frees the factory at 0. */
static ULONG wf_Release(IUnknown *This) {
  wic_factory *f = (wic_factory *)This;
  LONG r = --f->ref;
  if (!r)
    free(f);
  return (ULONG)r;
}

/* Makes a decoder and reads a stream with it. When no decoder knows the
 * data, the result is WINCODEC_ERR_COMPONENTNOTFOUND, as on Windows. */
static HRESULT decode_stream(IStream *s, IWICBitmapDecoder **out) {
  HRESULT hr = wic_decoder_create(NULL, out);
  if (FAILED(hr))
    return hr;
  hr = IWICBitmapDecoder_Initialize(*out, s, WICDecodeMetadataCacheOnDemand);
  if (hr == WINCODEC_ERR_UNKNOWNIMAGEFORMAT)
    hr = WINCODEC_ERR_COMPONENTNOTFOUND;
  if (FAILED(hr)) {
    IWICBitmapDecoder_Release(*out);
    *out = NULL;
  }
  return hr;
}

/* Makes a decoder for a file. */
static HRESULT wf_CreateDecoderFromFilename(IWICImagingFactory *This, LPCWSTR name, const GUID *vendor,
                                            DWORD access, WICDecodeOptions opt, IWICBitmapDecoder **out) {
  IWICStream *s = NULL;
  HRESULT hr;
  (void)This;
  (void)vendor;
  (void)access;
  (void)opt;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!name)
    return E_INVALIDARG;
  hr = wic_stream_create(&s);
  if (SUCCEEDED(hr))
    hr = IWICStream_InitializeFromFilename(s, name, GENERIC_READ);
  if (SUCCEEDED(hr))
    hr = decode_stream((IStream *)s, out);
  if (s)
    IWICStream_Release(s);
  return hr;
}

/* Makes a decoder for a stream. */
static HRESULT wf_CreateDecoderFromStream(IWICImagingFactory *This, IStream *s, const GUID *vendor,
                                          WICDecodeOptions opt, IWICBitmapDecoder **out) {
  (void)This;
  (void)vendor;
  (void)opt;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!s)
    return E_INVALIDARG;
  return decode_stream(s, out);
}

/* Makes a decoder for a Windows file handle (Windows only). */
static HRESULT wf_CreateDecoderFromFileHandle(IWICImagingFactory *This, ULONG_PTR file, const GUID *vendor,
                                              WICDecodeOptions opt, IWICBitmapDecoder **out) {
  (void)This;
  (void)vendor;
  (void)opt;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
#ifdef SGFX_WINDOWS
  {
    size_t cap = 65536, len = 0;
    uint8_t *buf = (uint8_t *)malloc(cap);
    IWICStream *s = NULL;
    HRESULT hr;
    for (;;) {
      DWORD got = 0;
      if (!buf)
        return E_OUTOFMEMORY;
      if (len == cap) {
        uint8_t *m = cap < WIC_MAX_BYTES ? (uint8_t *)realloc(buf, cap * 2) : NULL;
        if (!m) {
          free(buf);
          return E_OUTOFMEMORY;
        }
        buf = m;
        cap *= 2;
      }
      if (!ReadFile((HANDLE)file, buf + len, (DWORD)(cap - len), &got, NULL) || !got)
        break;
      len += got;
    }
    hr = wic_stream_create(&s);
    if (SUCCEEDED(hr))
      hr = IWICStream_InitializeFromMemory(s, buf, (DWORD)len);
    if (SUCCEEDED(hr))
      hr = decode_stream((IStream *)s, out);
    if (s)
      IWICStream_Release(s);
    free(buf);
    return hr;
  }
#else
  (void)file;
  return E_NOTIMPL;
#endif
}

/* Gives the information of a component: softgfx does not have it. */
static HRESULT wf_CreateComponentInfo(IWICImagingFactory *This, REFCLSID clsid, IWICComponentInfo **out) {
  (void)This;
  (void)clsid;
  if (out)
    *out = NULL;
  return WINCODEC_ERR_COMPONENTNOTFOUND;
}

/* Makes a decoder for a container format (BMP or PNG). */
static HRESULT wf_CreateDecoder(IWICImagingFactory *This, REFGUID container, const GUID *vendor,
                                IWICBitmapDecoder **out) {
  (void)This;
  (void)vendor;
  if (!out)
    return E_INVALIDARG;
#ifdef __cplusplus
  return wic_decoder_create(&container, out);
#else
  return wic_decoder_create(container, out);
#endif
}

/* Makes an encoder: softgfx has no encoders. */
static HRESULT wf_CreateEncoder(IWICImagingFactory *This, REFGUID container, const GUID *vendor,
                                IWICBitmapEncoder **out) {
  (void)This;
  (void)container;
  (void)vendor;
  if (out)
    *out = NULL;
  return WINCODEC_ERR_COMPONENTNOTFOUND;
}

/* Makes a palette. */
static HRESULT wf_CreatePalette(IWICImagingFactory *This, IWICPalette **out) {
  (void)This;
  if (!out)
    return E_INVALIDARG;
  return wic_palette_create(out);
}

/* Makes a format converter. */
static HRESULT wf_CreateFormatConverter(IWICImagingFactory *This, IWICFormatConverter **out) {
  (void)This;
  if (!out)
    return E_INVALIDARG;
  return wic_converter_create(out);
}

/* Makes a scaler. */
static HRESULT wf_CreateBitmapScaler(IWICImagingFactory *This, IWICBitmapScaler **out) {
  (void)This;
  if (!out)
    return E_INVALIDARG;
  return wic_scaler_create(out);
}

/* Makes a clipper. */
static HRESULT wf_CreateBitmapClipper(IWICImagingFactory *This, IWICBitmapClipper **out) {
  (void)This;
  if (!out)
    return E_INVALIDARG;
  return wic_clipper_create(out);
}

/* Makes a flip rotator. */
static HRESULT wf_CreateBitmapFlipRotator(IWICImagingFactory *This, IWICBitmapFlipRotator **out) {
  (void)This;
  if (!out)
    return E_INVALIDARG;
  return wic_flip_create(out);
}

/* Makes a stream. */
static HRESULT wf_CreateStream(IWICImagingFactory *This, IWICStream **out) {
  (void)This;
  if (!out)
    return E_INVALIDARG;
  return wic_stream_create(out);
}

/* Makes a color context: softgfx does not have it. */
static HRESULT wf_CreateColorContext(IWICImagingFactory *This, IWICColorContext **out) {
  (void)This;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes a color transform: softgfx does not have it. */
static HRESULT wf_CreateColorTransformer(IWICImagingFactory *This, IWICColorTransform **out) {
  (void)This;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes a bitmap with pixels of zero. */
static HRESULT wf_CreateBitmap(IWICImagingFactory *This, UINT w, UINT h, REFWICPixelFormatGUID fmt,
                               WICBitmapCreateCacheOption opt, IWICBitmap **out) {
  wic_image img;
  HRESULT hr;
  (void)This;
  (void)opt;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  memset(&img, 0, sizeof(img));
#ifdef __cplusplus
  hr = wic_image_alloc(&img, w, h, &fmt);
#else
  hr = wic_image_alloc(&img, w, h, fmt);
#endif
  if (FAILED(hr))
    return hr == WINCODEC_ERR_IMAGESIZEOUTOFRANGE && (!w || !h) ? E_INVALIDARG : hr;
  return wic_bitmap_create(&img, out);
}

/* Makes a bitmap with a copy of a rectangle of a source (NULL: all of
 * it). */
static HRESULT bitmap_from(IWICBitmapSource *src, const WICRect *r, IWICBitmap **out) {
  wic_image img;
  UINT w = 0, h = 0;
  GUID fmt;
  WICRect all;
  HRESULT hr;
  *out = NULL;
  if (!src)
    return E_INVALIDARG;
  memset(&img, 0, sizeof(img));
  hr = IWICBitmapSource_GetSize(src, &w, &h);
  if (SUCCEEDED(hr))
    hr = IWICBitmapSource_GetPixelFormat(src, &fmt);
  if (FAILED(hr))
    return hr;
  if (!r) {
    all.X = 0;
    all.Y = 0;
    all.Width = (INT)w;
    all.Height = (INT)h;
    r = &all;
  }
  hr = wic_image_alloc(&img, (UINT)r->Width, (UINT)r->Height, &fmt);
  if (FAILED(hr))
    return hr;
  IWICBitmapSource_GetResolution(src, &img.dpix, &img.dpiy);
  hr = IWICBitmapSource_CopyPixels(src, r, img.stride, img.stride * img.h, img.px);
  if (FAILED(hr)) {
    free(img.px);
    return hr;
  }
  if (wic_format_of(&fmt)->kind == WF_INDEXED)
    img.npal = wic_source_palette(src, img.pal);
  return wic_bitmap_create(&img, out);
}

/* Makes a bitmap with a copy of the pixels of a source. */
static HRESULT wf_CreateBitmapFromSource(IWICImagingFactory *This, IWICBitmapSource *src,
                                         WICBitmapCreateCacheOption opt, IWICBitmap **out) {
  (void)This;
  (void)opt;
  if (!out)
    return E_INVALIDARG;
  return bitmap_from(src, NULL, out);
}

/* Makes a bitmap with a copy of a rectangle of a source. The rectangle
 * becomes smaller when it is not all in the source. */
static HRESULT wf_CreateBitmapFromSourceRect(IWICImagingFactory *This, IWICBitmapSource *src, UINT x, UINT y,
                                             UINT w, UINT h, IWICBitmap **out) {
  UINT sw = 0, sh = 0;
  WICRect r;
  HRESULT hr;
  (void)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!src)
    return E_INVALIDARG;
  hr = IWICBitmapSource_GetSize(src, &sw, &sh);
  if (FAILED(hr))
    return hr;
  if (x >= sw || y >= sh || !w || !h)
    return E_INVALIDARG;
  r.X = (INT)x;
  r.Y = (INT)y;
  r.Width = (INT)(w > sw - x ? sw - x : w);
  r.Height = (INT)(h > sh - y ? sh - y : h);
  return bitmap_from(src, &r, out);
}

/* Makes a bitmap with a copy of memory of the program. */
static HRESULT wf_CreateBitmapFromMemory(IWICImagingFactory *This, UINT w, UINT h, REFWICPixelFormatGUID fmt,
                                         UINT stride, UINT size, BYTE *buf, IWICBitmap **out) {
  const wic_format *f;
  wic_image img;
  HRESULT hr;
  UINT y, row;
  (void)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
#ifdef __cplusplus
  f = wic_format_of(&fmt);
#else
  f = wic_format_of(fmt);
#endif
  if (!buf || !w || !h)
    return E_INVALIDARG;
  if (!f)
    return WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT;
  row = wic_row_bytes(f, w);
  if (stride < row || (uint64_t)stride * (h - 1) + row > size)
    return E_INVALIDARG;
  memset(&img, 0, sizeof(img));
  hr = wic_image_alloc(&img, w, h, f->guid);
  if (FAILED(hr))
    return hr;
  for (y = 0; y < h; y++)
    memcpy(img.px + (size_t)y * img.stride, buf + (size_t)y * stride, row);
  return wic_bitmap_create(&img, out);
}

/* Makes a bitmap from a GDI bitmap: softgfx does not support it. */
static HRESULT wf_CreateBitmapFromHBITMAP(IWICImagingFactory *This, HBITMAP bmp, HPALETTE pal,
                                          WICBitmapAlphaChannelOption opt, IWICBitmap **out) {
  (void)This;
  (void)bmp;
  (void)pal;
  (void)opt;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes a bitmap from an icon: softgfx does not support it. */
static HRESULT wf_CreateBitmapFromHICON(IWICImagingFactory *This, HICON icon, IWICBitmap **out) {
  (void)This;
  (void)icon;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Lists the components: softgfx does not support it. */
static HRESULT wf_CreateComponentEnumerator(IWICImagingFactory *This, DWORD types, DWORD opt, IEnumUnknown **out) {
  (void)This;
  (void)types;
  (void)opt;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes a metadata encoder: softgfx does not support it. */
static HRESULT wf_CreateFastMetadataEncoderFromDecoder(IWICImagingFactory *This, IWICBitmapDecoder *d,
                                                       IWICFastMetadataEncoder **out) {
  (void)This;
  (void)d;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes a metadata encoder: softgfx does not support it. */
static HRESULT wf_CreateFastMetadataEncoderFromFrameDecode(IWICImagingFactory *This, IWICBitmapFrameDecode *d,
                                                           IWICFastMetadataEncoder **out) {
  (void)This;
  (void)d;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes a metadata writer: softgfx does not support it. */
static HRESULT wf_CreateQueryWriter(IWICImagingFactory *This, REFGUID fmt, const GUID *vendor,
                                    IWICMetadataQueryWriter **out) {
  (void)This;
  (void)fmt;
  (void)vendor;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes a metadata writer: softgfx does not support it. */
static HRESULT wf_CreateQueryWriterFromReader(IWICImagingFactory *This, IWICMetadataQueryReader *r,
                                              const GUID *vendor, IWICMetadataQueryWriter **out) {
  (void)This;
  (void)r;
  (void)vendor;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Makes an imaging factory of softgfx. */
HRESULT WINAPI SgfxWICCreateImagingFactory(REFIID riid, void **factory) {
  wic_factory *f;
  HRESULT hr;
  if (!factory)
    return E_INVALIDARG;
  *factory = NULL;
  f = (wic_factory *)calloc(1, sizeof(*f));
  if (!f)
    return E_OUTOFMEMORY;
  f->lpVtbl = &wicfactory_vtbl;
  f->ref = 1;
  hr = wf_QueryInterface((IUnknown *)f, riid, factory);
  wf_Release((IUnknown *)f);
  return hr;
}

#include "wic_thunks_factory.h"
