/* wicformat.c - the pixel formats of the softgfx WIC and the
 * conversion of rows.
 *
 * All conversions go through straight (not premultiplied) blue, green,
 * red and alpha bytes. Formats with 16 bits for each channel lose the
 * low 8 bits.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "wic_int.h"

/* The formats that softgfx knows. */
static const wic_format formats[] = {
    {&GUID_WICPixelFormat1bppIndexed, 1, WF_INDEXED},
    {&GUID_WICPixelFormat2bppIndexed, 2, WF_INDEXED},
    {&GUID_WICPixelFormat4bppIndexed, 4, WF_INDEXED},
    {&GUID_WICPixelFormat8bppIndexed, 8, WF_INDEXED},
    {&GUID_WICPixelFormatBlackWhite, 1, WF_GRAY},
    {&GUID_WICPixelFormat2bppGray, 2, WF_GRAY},
    {&GUID_WICPixelFormat4bppGray, 4, WF_GRAY},
    {&GUID_WICPixelFormat8bppGray, 8, WF_GRAY},
    {&GUID_WICPixelFormat16bppGray, 16, WF_GRAY16},
    {&GUID_WICPixelFormat16bppBGR555, 16, WF_BGR555},
    {&GUID_WICPixelFormat16bppBGR565, 16, WF_BGR565},
    {&GUID_WICPixelFormat16bppBGRA5551, 16, WF_BGRA5551},
    {&GUID_WICPixelFormat24bppBGR, 24, WF_BGR24},
    {&GUID_WICPixelFormat24bppRGB, 24, WF_RGB24},
    {&GUID_WICPixelFormat32bppBGR, 32, WF_BGR32},
    {&GUID_WICPixelFormat32bppBGRA, 32, WF_BGRA32},
    {&GUID_WICPixelFormat32bppPBGRA, 32, WF_PBGRA32},
    {&GUID_WICPixelFormat32bppRGB, 32, WF_RGB32},
    {&GUID_WICPixelFormat32bppRGBA, 32, WF_RGBA32},
    {&GUID_WICPixelFormat32bppPRGBA, 32, WF_PRGBA32},
    {&GUID_WICPixelFormat48bppRGB, 48, WF_RGB48},
    {&GUID_WICPixelFormat48bppBGR, 48, WF_BGR48},
    {&GUID_WICPixelFormat64bppRGBA, 64, WF_RGBA64},
    {&GUID_WICPixelFormat64bppPRGBA, 64, WF_PRGBA64},
    {&GUID_WICPixelFormat64bppBGRA, 64, WF_BGRA64},
    {&GUID_WICPixelFormat64bppPBGRA, 64, WF_PBGRA64},
    {&GUID_WICPixelFormat8bppAlpha, 8, WF_A8},
};

/* Gives 1 when two GUIDs are the same. */
int wic_guid_eq(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Gives the pixel format of a GUID, or NULL. */
const wic_format *wic_format_of(const GUID *g) {
  size_t i;
  if (!g)
    return NULL;
  for (i = 0; i < sizeof(formats) / sizeof(formats[0]); i++)
    if (wic_guid_eq(formats[i].guid, g))
      return &formats[i];
  return NULL;
}

/* Gives the number of bytes of a row of n pixels. */
UINT wic_row_bytes(const wic_format *f, UINT n) {
  return (UINT)(((uint64_t)n * f->bpp + 7) / 8);
}

/* Gives the value of the pixel x of a row of pixels with bpp bits
 * (1, 2, 4 or 8). The first pixel is in the high bits of a byte. */
static unsigned get_bits(const uint8_t *row, UINT x, UINT bpp) {
  UINT bit = x * bpp;
  unsigned b = row[bit >> 3];
  return (b >> (8 - bpp - (bit & 7))) & ((1u << bpp) - 1);
}

/* Sets the value of the pixel x of a row of pixels with bpp bits. */
static void set_bits(uint8_t *row, UINT x, UINT bpp, unsigned v) {
  UINT bit = x * bpp;
  unsigned sh = 8 - bpp - (bit & 7), m = ((1u << bpp) - 1) << sh;
  row[bit >> 3] = (uint8_t)((row[bit >> 3] & ~m) | ((v << sh) & m));
}

/* Divides a premultiplied channel by alpha. */
static uint8_t unpremul(unsigned c, unsigned a) {
  unsigned v;
  if (a == 0)
    return 0;
  if (a == 255)
    return (uint8_t)c;
  v = (c * 255 + a / 2) / a;
  return (uint8_t)(v > 255 ? 255 : v);
}

/* Multiplies a channel by alpha. */
static uint8_t premul(unsigned c, unsigned a) {
  unsigned t = c * a + 128;
  return (uint8_t)((t + (t >> 8)) >> 8);
}

/* Changes n pixels of a row to straight BGRA bytes. */
void wic_row_to_bgra(const wic_format *f, const uint8_t *src, UINT x0, UINT n, const WICColor *pal, UINT npal,
                     uint8_t *dst) {
  UINT i;
  for (i = 0; i < n; i++) {
    UINT x = x0 + i;
    uint8_t *d = dst + (size_t)i * 4;
    const uint8_t *p;
    unsigned v, a;
    switch (f->kind) {
    case WF_INDEXED: {
      WICColor c;
      v = f->bpp == 8 ? src[x] : get_bits(src, x, f->bpp);
      c = v < npal ? pal[v] : 0xFF000000u;
      d[0] = (uint8_t)c;
      d[1] = (uint8_t)(c >> 8);
      d[2] = (uint8_t)(c >> 16);
      d[3] = (uint8_t)(c >> 24);
      break;
    }
    case WF_GRAY:
      v = f->bpp == 8 ? src[x] : get_bits(src, x, f->bpp) * 255u / ((1u << f->bpp) - 1);
      d[0] = d[1] = d[2] = (uint8_t)v;
      d[3] = 255;
      break;
    case WF_GRAY16:
      d[0] = d[1] = d[2] = src[x * 2 + 1];
      d[3] = 255;
      break;
    case WF_BGR555:
    case WF_BGRA5551:
      v = (unsigned)src[x * 2] | ((unsigned)src[x * 2 + 1] << 8);
      d[0] = (uint8_t)(((v & 31) * 255 + 15) / 31);
      d[1] = (uint8_t)((((v >> 5) & 31) * 255 + 15) / 31);
      d[2] = (uint8_t)((((v >> 10) & 31) * 255 + 15) / 31);
      d[3] = f->kind == WF_BGRA5551 ? (v & 0x8000 ? 255 : 0) : 255;
      break;
    case WF_BGR565:
      v = (unsigned)src[x * 2] | ((unsigned)src[x * 2 + 1] << 8);
      d[0] = (uint8_t)(((v & 31) * 255 + 15) / 31);
      d[1] = (uint8_t)((((v >> 5) & 63) * 255 + 31) / 63);
      d[2] = (uint8_t)((((v >> 11) & 31) * 255 + 15) / 31);
      d[3] = 255;
      break;
    case WF_BGR24:
      p = src + (size_t)x * 3;
      d[0] = p[0], d[1] = p[1], d[2] = p[2], d[3] = 255;
      break;
    case WF_RGB24:
      p = src + (size_t)x * 3;
      d[0] = p[2], d[1] = p[1], d[2] = p[0], d[3] = 255;
      break;
    case WF_BGR32:
      p = src + (size_t)x * 4;
      d[0] = p[0], d[1] = p[1], d[2] = p[2], d[3] = 255;
      break;
    case WF_BGRA32:
      p = src + (size_t)x * 4;
      d[0] = p[0], d[1] = p[1], d[2] = p[2], d[3] = p[3];
      break;
    case WF_PBGRA32:
      p = src + (size_t)x * 4;
      a = p[3];
      d[0] = unpremul(p[0], a), d[1] = unpremul(p[1], a), d[2] = unpremul(p[2], a), d[3] = (uint8_t)a;
      break;
    case WF_RGB32:
      p = src + (size_t)x * 4;
      d[0] = p[2], d[1] = p[1], d[2] = p[0], d[3] = 255;
      break;
    case WF_RGBA32:
      p = src + (size_t)x * 4;
      d[0] = p[2], d[1] = p[1], d[2] = p[0], d[3] = p[3];
      break;
    case WF_PRGBA32:
      p = src + (size_t)x * 4;
      a = p[3];
      d[0] = unpremul(p[2], a), d[1] = unpremul(p[1], a), d[2] = unpremul(p[0], a), d[3] = (uint8_t)a;
      break;
    case WF_RGB48: /* 16-bit channels, little-endian: use the high bytes */
      p = src + (size_t)x * 6;
      d[0] = p[5], d[1] = p[3], d[2] = p[1], d[3] = 255;
      break;
    case WF_BGR48:
      p = src + (size_t)x * 6;
      d[0] = p[1], d[1] = p[3], d[2] = p[5], d[3] = 255;
      break;
    case WF_RGBA64:
    case WF_PRGBA64:
      p = src + (size_t)x * 8;
      a = p[7];
      if (f->kind == WF_PRGBA64)
        d[0] = unpremul(p[5], a), d[1] = unpremul(p[3], a), d[2] = unpremul(p[1], a);
      else
        d[0] = p[5], d[1] = p[3], d[2] = p[1];
      d[3] = (uint8_t)a;
      break;
    case WF_BGRA64:
    case WF_PBGRA64:
      p = src + (size_t)x * 8;
      a = p[7];
      if (f->kind == WF_PBGRA64)
        d[0] = unpremul(p[1], a), d[1] = unpremul(p[3], a), d[2] = unpremul(p[5], a);
      else
        d[0] = p[1], d[1] = p[3], d[2] = p[5];
      d[3] = (uint8_t)a;
      break;
    case WF_A8:
      d[0] = d[1] = d[2] = 0;
      d[3] = src[x];
      break;
    default:
      d[0] = d[1] = d[2] = 0;
      d[3] = 255;
      break;
    }
  }
}

/* Gives 1 when wic_row_from_bgra can write a format. */
int wic_can_write(const wic_format *f) {
  return f && f->kind != WF_INDEXED && !(f->kind == WF_GRAY && f->bpp != 8);
}

/* Gives the gray value of a color (ITU-R BT.601 weights). */
static uint8_t gray_of(const uint8_t *p) {
  return (uint8_t)((p[2] * 77u + p[1] * 150u + p[0] * 29u + 128) >> 8);
}

/* Changes n straight BGRA pixels to a format. */
void wic_row_from_bgra(const wic_format *f, const uint8_t *bgra, UINT n, uint8_t *dst) {
  UINT i;
  for (i = 0; i < n; i++) {
    const uint8_t *s = bgra + (size_t)i * 4;
    unsigned a = s[3], v;
    uint8_t *d;
    switch (f->kind) {
    case WF_GRAY:
      dst[i] = gray_of(s);
      break;
    case WF_GRAY16:
      dst[i * 2] = dst[i * 2 + 1] = gray_of(s);
      break;
    case WF_BGR555:
    case WF_BGRA5551:
      v = ((s[2] >> 3u) << 10) | ((s[1] >> 3u) << 5) | (s[0] >> 3u);
      if (f->kind == WF_BGRA5551 && a >= 128)
        v |= 0x8000;
      dst[i * 2] = (uint8_t)v;
      dst[i * 2 + 1] = (uint8_t)(v >> 8);
      break;
    case WF_BGR565:
      v = ((s[2] >> 3u) << 11) | ((s[1] >> 2u) << 5) | (s[0] >> 3u);
      dst[i * 2] = (uint8_t)v;
      dst[i * 2 + 1] = (uint8_t)(v >> 8);
      break;
    case WF_BGR24:
      d = dst + (size_t)i * 3;
      d[0] = s[0], d[1] = s[1], d[2] = s[2];
      break;
    case WF_RGB24:
      d = dst + (size_t)i * 3;
      d[0] = s[2], d[1] = s[1], d[2] = s[0];
      break;
    case WF_BGR32:
      d = dst + (size_t)i * 4;
      d[0] = s[0], d[1] = s[1], d[2] = s[2], d[3] = 255;
      break;
    case WF_BGRA32:
      d = dst + (size_t)i * 4;
      d[0] = s[0], d[1] = s[1], d[2] = s[2], d[3] = (uint8_t)a;
      break;
    case WF_PBGRA32:
      d = dst + (size_t)i * 4;
      d[0] = premul(s[0], a), d[1] = premul(s[1], a), d[2] = premul(s[2], a), d[3] = (uint8_t)a;
      break;
    case WF_RGB32:
      d = dst + (size_t)i * 4;
      d[0] = s[2], d[1] = s[1], d[2] = s[0], d[3] = 255;
      break;
    case WF_RGBA32:
      d = dst + (size_t)i * 4;
      d[0] = s[2], d[1] = s[1], d[2] = s[0], d[3] = (uint8_t)a;
      break;
    case WF_PRGBA32:
      d = dst + (size_t)i * 4;
      d[0] = premul(s[2], a), d[1] = premul(s[1], a), d[2] = premul(s[0], a), d[3] = (uint8_t)a;
      break;
    case WF_RGB48:
      d = dst + (size_t)i * 6;
      d[0] = d[1] = s[2], d[2] = d[3] = s[1], d[4] = d[5] = s[0];
      break;
    case WF_BGR48:
      d = dst + (size_t)i * 6;
      d[0] = d[1] = s[0], d[2] = d[3] = s[1], d[4] = d[5] = s[2];
      break;
    case WF_RGBA64:
    case WF_PRGBA64:
    case WF_BGRA64:
    case WF_PBGRA64: {
      uint8_t c[3];
      int bgr = f->kind == WF_BGRA64 || f->kind == WF_PBGRA64;
      int pm = f->kind == WF_PRGBA64 || f->kind == WF_PBGRA64;
      int k;
      c[0] = bgr ? s[0] : s[2];
      c[1] = s[1];
      c[2] = bgr ? s[2] : s[0];
      d = dst + (size_t)i * 8;
      for (k = 0; k < 3; k++) {
        uint8_t x = pm ? premul(c[k], a) : c[k];
        d[k * 2] = d[k * 2 + 1] = x;
      }
      d[6] = d[7] = (uint8_t)a;
      break;
    }
    case WF_A8:
      dst[i] = (uint8_t)a;
      break;
    default:
      break;
    }
  }
}

/* Copies a rectangle of pixels between rows. */
void wic_copy_rect(const uint8_t *px, UINT stride, UINT bpp, const WICRect *r, UINT dstride, uint8_t *dst) {
  INT y;
  for (y = 0; y < r->Height; y++) {
    const uint8_t *s = px + (size_t)(r->Y + y) * stride;
    uint8_t *d = dst + (size_t)y * dstride;
    if (bpp >= 8) {
      memcpy(d, s + (size_t)r->X * (bpp / 8), (size_t)r->Width * (bpp / 8));
    } else if (((UINT)r->X * bpp) % 8 == 0) {
      memcpy(d, s + (size_t)r->X * bpp / 8, ((size_t)r->Width * bpp + 7) / 8);
    } else {
      INT x;
      for (x = 0; x < r->Width; x++)
        set_bits(d, (UINT)x, bpp, get_bits(s, (UINT)(r->X + x), bpp));
    }
  }
}

/* Allocates the pixels of an image. */
HRESULT wic_image_alloc(wic_image *img, UINT w, UINT h, const GUID *fmt) {
  const wic_format *f = wic_format_of(fmt);
  uint64_t stride, size;
  if (!f)
    return WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT;
  if (!w || !h || w > WIC_MAX_SIZE || h > WIC_MAX_SIZE)
    return WINCODEC_ERR_IMAGESIZEOUTOFRANGE;
  stride = (((uint64_t)w * f->bpp + 7) / 8 + 3) & ~(uint64_t)3;
  size = stride * h;
  if (size > WIC_MAX_BYTES)
    return WINCODEC_ERR_IMAGESIZEOUTOFRANGE;
  img->px = (uint8_t *)calloc(1, (size_t)size);
  if (!img->px)
    return E_OUTOFMEMORY;
  img->w = w;
  img->h = h;
  img->fmt = f->guid;
  img->bpp = f->bpp;
  img->stride = (UINT)stride;
  img->npal = 0;
  img->dpix = 96.0;
  img->dpiy = 96.0;
  return S_OK;
}
