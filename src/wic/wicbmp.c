/* wicbmp.c - the BMP decoder of the softgfx WIC.
 *
 * The decoder reads the Windows and OS/2 BMP files: the core header
 * (12 bytes), the info header (40 bytes), the headers with masks (52
 * and 56 bytes), the OS/2 2.x header (64 bytes), and the V4 and V5
 * headers. It reads 1, 2, 4, 8, 16, 24 and 32 bits for each pixel,
 * bit fields, and RLE4 and RLE8 compression. Rows can go from the
 * bottom up or from the top down. It gives these formats:
 * - 1, 2, 4 and 8 bits: 1bppIndexed, 2bppIndexed, 4bppIndexed and
 *   8bppIndexed;
 * - RLE4 and RLE8: 8bppIndexed;
 * - 16 bits: 16bppBGR555 or 16bppBGR565, or 32bppBGR for other masks;
 * - 24 bits: 24bppBGR;
 * - 32 bits: 32bppBGR, or 32bppBGRA when the file has an alpha mask.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "wic_int.h"

/* Reads a 16-bit little-endian value. */
static uint32_t le16(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

/* Reads a 32-bit little-endian value. */
static uint32_t le32(const uint8_t *p) {
  return le16(p) | (le16(p + 2) << 16);
}

/* Gives 1 when the data starts like a BMP file. */
int wic_is_bmp(const uint8_t *d, size_t n) {
  return n >= 26 && d[0] == 'B' && d[1] == 'M';
}

/* A channel of a bit field: its mask, its shift and its number of
 * bits. */
typedef struct field {
  uint32_t mask;
  unsigned shift, bits;
} field;

/* Prepares a channel of a mask. */
static field make_field(uint32_t mask) {
  field f;
  f.mask = mask;
  f.shift = 0;
  f.bits = 0;
  if (mask) {
    while (!((mask >> f.shift) & 1))
      f.shift++;
    while (f.shift + f.bits < 32 && ((mask >> (f.shift + f.bits)) & 1))
      f.bits++;
  }
  return f;
}

/* Gives the value of a channel as 8 bits. */
static uint8_t field8(const field *f, uint32_t v) {
  uint32_t x;
  if (!f->bits)
    return 0;
  x = (v & f->mask) >> f->shift;
  if (f->bits >= 8)
    return (uint8_t)(x >> (f->bits - 8));
  return (uint8_t)((x * 255u + ((1u << f->bits) - 1) / 2) / ((1u << f->bits) - 1));
}

/* Decodes RLE8 or RLE4 data into an 8bppIndexed image. Rows go from
 * the bottom up unless top_down is 1. */
static void decode_rle(const uint8_t *s, size_t n, int four, wic_image *img, int top_down) {
  uint32_t x = 0, y = 0;
  size_t i = 0;
#define RLE_PUT(v)                                                                                 \
  do {                                                                                             \
    if (x < img->w && y < img->h)                                                                  \
      img->px[(size_t)(top_down ? y : img->h - 1 - y) * img->stride + x] = (uint8_t)(v);           \
    x++;                                                                                           \
  } while (0)
  while (i + 1 < n && y < img->h) {
    unsigned a = s[i], b = s[i + 1], k;
    i += 2;
    if (a) {
      /* A run: a pixels of the value b (two values for RLE4). */
      for (k = 0; k < a; k++)
        RLE_PUT(four ? ((k & 1) ? (b & 15) : (b >> 4)) : b);
    } else if (b == 0) {
      x = 0;
      y++;
    } else if (b == 1) {
      break;
    } else if (b == 2) {
      if (i + 1 >= n)
        break;
      x += s[i];
      y += s[i + 1];
      i += 2;
    } else {
      /* b literal pixels, padded to 16 bits. */
      size_t bytes = four ? (b + 1) / 2 : b;
      if (i + bytes > n)
        break;
      for (k = 0; k < b; k++)
        RLE_PUT(four ? ((k & 1) ? (s[i + k / 2] & 15) : (s[i + k / 2] >> 4)) : s[i + k]);
      i += (bytes + 1) & ~(size_t)1;
    }
  }
#undef RLE_PUT
}

/* Decodes a BMP file. */
HRESULT wic_decode_bmp(const uint8_t *d, size_t n, wic_image *img) {
  uint32_t off, hsize, comp = 0, ncolors = 0, masks[4] = {0, 0, 0, 0}, xppm = 0, yppm = 0;
  int32_t w, h;
  unsigned bpp, pal_entry = 4, i;
  int top_down = 0, core, has_masks = 0;
  const uint8_t *hd = d + 14, *pal;
  const GUID *fmt;
  size_t src_stride, pal_off;
  HRESULT hr;
  memset(img, 0, sizeof(*img));
  if (!wic_is_bmp(d, n))
    return WINCODEC_ERR_UNKNOWNIMAGEFORMAT;
  off = le32(d + 10);
  hsize = le32(hd);
  core = hsize == 12;
  if ((!core && hsize < 40) || 14 + (size_t)hsize > n)
    return WINCODEC_ERR_BADHEADER;
  if (core) {
    w = (int32_t)le16(hd + 4);
    h = (int32_t)le16(hd + 6);
    bpp = le16(hd + 10);
    pal_entry = 3;
  } else {
    w = (int32_t)le32(hd + 4);
    h = (int32_t)le32(hd + 8);
    bpp = le16(hd + 14);
    comp = le32(hd + 16);
    xppm = le32(hd + 24);
    yppm = le32(hd + 28);
    ncolors = le32(hd + 32);
    if (hsize == 64 && comp > 2)
      return WINCODEC_ERR_UNSUPPORTEDOPERATION; /* OS/2 Huffman or RLE24 */
  }
  if (h < 0) {
    top_down = 1;
    h = -h;
  }
  if (w <= 0 || h <= 0 || (uint32_t)w > WIC_MAX_SIZE || (uint32_t)h > WIC_MAX_SIZE)
    return WINCODEC_ERR_IMAGESIZEOUTOFRANGE;
  pal_off = 14 + (size_t)hsize;
  if (comp == 3 || comp == 6) {
    unsigned nm = comp == 6 ? 4 : 3;
    if (hsize == 40) {
      if (pal_off + nm * 4 > n)
        return WINCODEC_ERR_BADHEADER;
      for (i = 0; i < nm; i++)
        masks[i] = le32(d + pal_off + i * 4);
      pal_off += nm * 4;
    } else {
      for (i = 0; i < nm && 40 + i * 4 + 4 <= hsize; i++)
        masks[i] = le32(hd + 40 + i * 4);
      if (hsize >= 56)
        masks[3] = le32(hd + 52); /* the alpha mask of a V3, V4 or V5 header */
    }
    has_masks = 1;
  } else if (comp != 0 && comp != 1 && comp != 2) {
    return WINCODEC_ERR_UNSUPPORTEDOPERATION; /* JPEG or PNG in a BMP */
  }
  if (!has_masks && hsize >= 56 && bpp == 32 && comp == 0) {
    /* A V4 or V5 header can give an alpha mask without bit fields. */
    masks[3] = le32(hd + 52);
  }
  if ((comp == 1 && bpp != 8) || (comp == 2 && bpp != 4) || (has_masks && bpp != 16 && bpp != 32))
    return WINCODEC_ERR_BADHEADER;
  switch (bpp) {
  case 1:
    fmt = &GUID_WICPixelFormat1bppIndexed;
    break;
  case 2:
    fmt = &GUID_WICPixelFormat2bppIndexed;
    break;
  case 4:
    fmt = comp == 2 ? &GUID_WICPixelFormat8bppIndexed : &GUID_WICPixelFormat4bppIndexed;
    break;
  case 8:
    fmt = &GUID_WICPixelFormat8bppIndexed;
    break;
  case 16:
    if (!has_masks) {
      masks[0] = 0x7C00;
      masks[1] = 0x03E0;
      masks[2] = 0x001F;
    }
    if (masks[0] == 0x7C00 && masks[1] == 0x03E0 && masks[2] == 0x001F && !masks[3])
      fmt = &GUID_WICPixelFormat16bppBGR555;
    else if (masks[0] == 0xF800 && masks[1] == 0x07E0 && masks[2] == 0x001F && !masks[3])
      fmt = &GUID_WICPixelFormat16bppBGR565;
    else
      fmt = masks[3] ? &GUID_WICPixelFormat32bppBGRA : &GUID_WICPixelFormat32bppBGR;
    break;
  case 24:
    fmt = &GUID_WICPixelFormat24bppBGR;
    break;
  case 32:
    if (!has_masks) {
      masks[0] = 0x00FF0000;
      masks[1] = 0x0000FF00;
      masks[2] = 0x000000FF;
    }
    fmt = masks[3] ? &GUID_WICPixelFormat32bppBGRA : &GUID_WICPixelFormat32bppBGR;
    break;
  default:
    return WINCODEC_ERR_BADHEADER;
  }
  hr = wic_image_alloc(img, (UINT)w, (UINT)h, fmt);
  if (FAILED(hr))
    return hr;
  if (xppm && yppm) {
    img->dpix = xppm * 0.0254;
    img->dpiy = yppm * 0.0254;
  }
  if (bpp <= 8) {
    unsigned max = 1u << bpp;
    if (!ncolors || ncolors > max)
      ncolors = max;
    pal = d + pal_off;
    for (i = 0; i < ncolors && pal_off + (size_t)(i + 1) * pal_entry <= n; i++) {
      const uint8_t *e = pal + (size_t)i * pal_entry;
      img->pal[i] = 0xFF000000u | ((WICColor)e[2] << 16) | ((WICColor)e[1] << 8) | e[0];
    }
    img->npal = i;
  }
  if (off >= n) {
    free(img->px);
    img->px = NULL;
    return WINCODEC_ERR_BADIMAGE;
  }
  if (comp == 1 || comp == 2) {
    decode_rle(d + off, n - off, comp == 2, img, top_down);
    return S_OK;
  }
  src_stride = (((size_t)w * bpp + 31) / 32) * 4;
  if (off + src_stride * (size_t)(h - 1) + ((size_t)w * bpp + 7) / 8 > n) {
    free(img->px);
    img->px = NULL;
    return WINCODEC_ERR_BADIMAGE;
  }
  {
    const wic_format *f = wic_format_of(fmt);
    int direct = f->bpp == bpp && (bpp != 32 || (masks[0] == 0x00FF0000 && masks[1] == 0x0000FF00 &&
                                                 masks[2] == 0x000000FF && (!masks[3] || masks[3] == 0xFF000000u)));
    field fr = make_field(masks[0]), fg = make_field(masks[1]), fb = make_field(masks[2]), fa = make_field(masks[3]);
    int32_t y;
    for (y = 0; y < h; y++) {
      const uint8_t *s = d + off + (size_t)(top_down ? y : h - 1 - y) * src_stride;
      uint8_t *o = img->px + (size_t)y * img->stride;
      if (direct) {
        memcpy(o, s, ((size_t)w * bpp + 7) / 8);
      } else {
        int32_t x;
        for (x = 0; x < w; x++) {
          uint32_t v = bpp == 16 ? le16(s + (size_t)x * 2) : le32(s + (size_t)x * 4);
          uint8_t *p = o + (size_t)x * 4;
          p[0] = field8(&fb, v);
          p[1] = field8(&fg, v);
          p[2] = field8(&fr, v);
          p[3] = masks[3] ? field8(&fa, v) : 255;
        }
      }
    }
  }
  return S_OK;
}
