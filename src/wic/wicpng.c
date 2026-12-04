/* wicpng.c - the PNG decoder of the softgfx WIC.
 *
 * The decoder reads all the color types and bit depths of PNG 1.2,
 * interlaced (Adam7) and not interlaced, with transparency (tRNS) and
 * the resolution (pHYs). It gives these formats:
 * - an image with a palette: 8bppIndexed (the palette has the alpha of
 *   tRNS);
 * - gray with 8 bits or less and no tRNS: 8bppGray;
 * - RGB with 8 bits and no tRNS: 24bppBGR;
 * - all the other images: 32bppBGRA. 16-bit samples lose their low
 *   8 bits.
 * The decoder does not check the CRC of the chunks. It ignores the
 * gamma and the color profile.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "wic_int.h"

static const uint8_t png_sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

/* Gives 1 when the data starts like a PNG file. */
int wic_is_png(const uint8_t *d, size_t n) {
  return n >= 8 && memcmp(d, png_sig, 8) == 0;
}

/* Reads a 32-bit big-endian value. */
static uint32_t be32(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* The header and the chunks of a PNG file. */
typedef struct png {
  uint32_t w, h;
  unsigned depth, ct, interlace, channels;
  WICColor pal[256];
  unsigned npal;
  int has_trns;
  unsigned trns[3]; /* gray, or red, green and blue, at the bit depth */
} png;

/* The Adam7 passes: start x, start y, step x, step y. */
static const unsigned adam7[7][4] = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4},
                                     {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};

/* Gives the number of bytes of a row of n pixels, without the filter
 * byte. */
static size_t row_bytes(const png *p, uint32_t n) {
  return ((size_t)n * p->depth * p->channels + 7) / 8;
}

/* The Paeth predictor. */
static uint8_t paeth(int a, int b, int c) {
  int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
  if (pa <= pb && pa <= pc)
    return (uint8_t)a;
  return (uint8_t)(pb <= pc ? b : c);
}

/* Undoes the filters of the rows of a pass in place. Gives 0 for a
 * filter type that is not correct. */
static int unfilter(uint8_t *data, uint32_t rows, size_t rb, unsigned bpp) {
  uint32_t y;
  uint8_t *prev = NULL;
  for (y = 0; y < rows; y++) {
    uint8_t *row = data + y * (rb + 1), *cur = row + 1;
    unsigned type = row[0];
    size_t i;
    switch (type) {
    case 0:
      break;
    case 1:
      for (i = bpp; i < rb; i++)
        cur[i] = (uint8_t)(cur[i] + cur[i - bpp]);
      break;
    case 2:
      if (prev)
        for (i = 0; i < rb; i++)
          cur[i] = (uint8_t)(cur[i] + prev[i]);
      break;
    case 3:
      for (i = 0; i < rb; i++) {
        unsigned a = i >= bpp ? cur[i - bpp] : 0, b = prev ? prev[i] : 0;
        cur[i] = (uint8_t)(cur[i] + ((a + b) >> 1));
      }
      break;
    case 4:
      for (i = 0; i < rb; i++) {
        int a = i >= bpp ? cur[i - bpp] : 0, b = prev ? prev[i] : 0, c = (prev && i >= bpp) ? prev[i - bpp] : 0;
        cur[i] = (uint8_t)(cur[i] + paeth(a, b, c));
      }
      break;
    default:
      return 0;
    }
    prev = cur;
  }
  return 1;
}

/* Gives sample k of pixel x of a row, at the bit depth of the image. */
static unsigned sample(const png *p, const uint8_t *row, uint32_t x, unsigned k) {
  size_t i = (size_t)x * p->channels + k;
  if (p->depth == 8)
    return row[i];
  if (p->depth == 16)
    return ((unsigned)row[i * 2] << 8) | row[i * 2 + 1];
  {
    size_t bit = i * p->depth;
    return (row[bit >> 3] >> (8 - p->depth - (bit & 7))) & ((1u << p->depth) - 1);
  }
}

/* Changes a sample to 8 bits. */
static uint8_t to8(const png *p, unsigned v) {
  switch (p->depth) {
  case 1:
    return (uint8_t)(v * 255);
  case 2:
    return (uint8_t)(v * 85);
  case 4:
    return (uint8_t)(v * 17);
  case 16:
    return (uint8_t)(v >> 8);
  default:
    return (uint8_t)v;
  }
}

/* Writes pixel x of a row of the PNG to pixel (dx, dy) of the image. */
static void put(const png *p, const uint8_t *row, uint32_t x, wic_image *img, uint32_t dx, uint32_t dy) {
  uint8_t *d = img->px + (size_t)dy * img->stride;
  unsigned r, g, b, a = 255;
  switch (img->bpp) {
  case 8:
    d[dx] = p->ct == 3 ? (uint8_t)sample(p, row, x, 0) : to8(p, sample(p, row, x, 0));
    return;
  case 24:
    d += (size_t)dx * 3;
    d[0] = to8(p, sample(p, row, x, 2));
    d[1] = to8(p, sample(p, row, x, 1));
    d[2] = to8(p, sample(p, row, x, 0));
    return;
  default:
    break;
  }
  d += (size_t)dx * 4;
  switch (p->ct) {
  case 0: /* gray */
    g = sample(p, row, x, 0);
    if (p->has_trns && g == p->trns[0])
      a = 0;
    r = b = g = to8(p, g);
    break;
  case 2: /* RGB */
    r = sample(p, row, x, 0);
    g = sample(p, row, x, 1);
    b = sample(p, row, x, 2);
    if (p->has_trns && r == p->trns[0] && g == p->trns[1] && b == p->trns[2])
      a = 0;
    r = to8(p, r);
    g = to8(p, g);
    b = to8(p, b);
    break;
  case 4: /* gray and alpha */
    r = g = b = to8(p, sample(p, row, x, 0));
    a = to8(p, sample(p, row, x, 1));
    break;
  default: /* RGB and alpha */
    r = to8(p, sample(p, row, x, 0));
    g = to8(p, sample(p, row, x, 1));
    b = to8(p, sample(p, row, x, 2));
    a = to8(p, sample(p, row, x, 3));
    break;
  }
  d[0] = (uint8_t)b;
  d[1] = (uint8_t)g;
  d[2] = (uint8_t)r;
  d[3] = (uint8_t)a;
}

/* Reads the IHDR chunk. Gives 0 when the values are not correct. */
static int read_header(png *p, const uint8_t *c) {
  p->w = be32(c);
  p->h = be32(c + 4);
  p->depth = c[8];
  p->ct = c[9];
  p->interlace = c[12];
  if (c[10] != 0 || c[11] != 0 || p->interlace > 1)
    return 0;
  switch (p->ct) {
  case 0:
    p->channels = 1;
    return p->depth == 1 || p->depth == 2 || p->depth == 4 || p->depth == 8 || p->depth == 16;
  case 3:
    p->channels = 1;
    return p->depth == 1 || p->depth == 2 || p->depth == 4 || p->depth == 8;
  case 2:
    p->channels = 3;
    break;
  case 4:
    p->channels = 2;
    break;
  case 6:
    p->channels = 4;
    break;
  default:
    return 0;
  }
  return p->depth == 8 || p->depth == 16;
}

/* Decodes a PNG file. */
HRESULT wic_decode_png(const uint8_t *d, size_t n, wic_image *img) {
  png p;
  size_t pos = 8, idat_len = 0, raw_len = 0, got = 0, off;
  uint8_t *idat = NULL, *raw = NULL;
  int have_header = 0, ended = 0, pass;
  double dpix = 96.0, dpiy = 96.0;
  const GUID *fmt;
  HRESULT hr;
  memset(&p, 0, sizeof(p));
  memset(img, 0, sizeof(*img));
  if (!wic_is_png(d, n))
    return WINCODEC_ERR_UNKNOWNIMAGEFORMAT;
  while (!ended && pos + 12 <= n) {
    uint32_t len = be32(d + pos);
    const uint8_t *type = d + pos + 4, *c = d + pos + 8;
    if (len > n - pos - 12)
      break;
    if (!have_header) {
      if (memcmp(type, "IHDR", 4) != 0 || len != 13 || !read_header(&p, c)) {
        free(idat);
        return WINCODEC_ERR_BADHEADER;
      }
      have_header = 1;
    } else if (memcmp(type, "PLTE", 4) == 0) {
      unsigned i;
      if (len % 3 || len / 3 > 256) {
        free(idat);
        return WINCODEC_ERR_BADIMAGE;
      }
      p.npal = len / 3;
      for (i = 0; i < p.npal; i++)
        p.pal[i] = 0xFF000000u | ((WICColor)c[i * 3] << 16) | ((WICColor)c[i * 3 + 1] << 8) | c[i * 3 + 2];
    } else if (memcmp(type, "tRNS", 4) == 0) {
      if (p.ct == 3) {
        unsigned i;
        for (i = 0; i < len && i < 256; i++)
          p.pal[i] = (p.pal[i] & 0x00FFFFFFu) | ((WICColor)c[i] << 24);
      } else if (p.ct == 0 && len >= 2) {
        p.trns[0] = ((unsigned)c[0] << 8) | c[1];
        p.has_trns = 1;
      } else if (p.ct == 2 && len >= 6) {
        p.trns[0] = ((unsigned)c[0] << 8) | c[1];
        p.trns[1] = ((unsigned)c[2] << 8) | c[3];
        p.trns[2] = ((unsigned)c[4] << 8) | c[5];
        p.has_trns = 1;
      }
    } else if (memcmp(type, "pHYs", 4) == 0) {
      if (len >= 9 && c[8] == 1 && be32(c) && be32(c + 4)) {
        dpix = be32(c) * 0.0254;
        dpiy = be32(c + 4) * 0.0254;
      }
    } else if (memcmp(type, "IDAT", 4) == 0) {
      uint8_t *m = (uint8_t *)realloc(idat, idat_len + len + 1);
      if (!m) {
        free(idat);
        return E_OUTOFMEMORY;
      }
      idat = m;
      memcpy(idat + idat_len, c, len);
      idat_len += len;
    } else if (memcmp(type, "IEND", 4) == 0) {
      ended = 1;
    } else if (!(type[0] & 0x20)) {
      /* An unknown chunk that is critical. */
      free(idat);
      return WINCODEC_ERR_BADIMAGE;
    }
    pos += 12 + (size_t)len;
  }
  if (!have_header || !idat) {
    free(idat);
    return have_header ? WINCODEC_ERR_BADIMAGE : WINCODEC_ERR_BADHEADER;
  }
  if (!p.w || !p.h || p.w > WIC_MAX_SIZE || p.h > WIC_MAX_SIZE) {
    free(idat);
    return WINCODEC_ERR_IMAGESIZEOUTOFRANGE;
  }
  /* The size of the filtered data of all passes. */
  for (pass = 0; pass < 7; pass++) {
    const unsigned *a = adam7[p.interlace ? pass : 6];
    uint32_t pw = p.interlace ? (p.w > a[0] ? (p.w - a[0] + a[2] - 1) / a[2] : 0) : p.w;
    uint32_t ph = p.interlace ? (p.h > a[1] ? (p.h - a[1] + a[3] - 1) / a[3] : 0) : p.h;
    if (pw && ph)
      raw_len += (size_t)ph * (row_bytes(&p, pw) + 1);
    if (!p.interlace)
      break;
  }
  if (raw_len > WIC_MAX_BYTES) {
    free(idat);
    return WINCODEC_ERR_IMAGESIZEOUTOFRANGE;
  }
  raw = (uint8_t *)malloc(raw_len);
  if (!raw) {
    free(idat);
    return E_OUTOFMEMORY;
  }
  if (!wic_inflate(idat, idat_len, raw, raw_len, &got) || got != raw_len) {
    free(idat);
    free(raw);
    return WINCODEC_ERR_BADIMAGE;
  }
  free(idat);
  if (p.ct == 3)
    fmt = &GUID_WICPixelFormat8bppIndexed;
  else if (p.ct == 0 && p.depth <= 8 && !p.has_trns)
    fmt = &GUID_WICPixelFormat8bppGray;
  else if (p.ct == 2 && p.depth == 8 && !p.has_trns)
    fmt = &GUID_WICPixelFormat24bppBGR;
  else
    fmt = &GUID_WICPixelFormat32bppBGRA;
  hr = wic_image_alloc(img, p.w, p.h, fmt);
  if (FAILED(hr)) {
    free(raw);
    return hr;
  }
  img->dpix = dpix;
  img->dpiy = dpiy;
  if (p.ct == 3) {
    memcpy(img->pal, p.pal, sizeof(p.pal));
    img->npal = p.npal;
  }
  off = 0;
  for (pass = 0; pass < 7; pass++) {
    const unsigned *a = adam7[p.interlace ? pass : 6];
    unsigned xs = p.interlace ? a[0] : 0, ys = p.interlace ? a[1] : 0;
    unsigned dx = p.interlace ? a[2] : 1, dy = p.interlace ? a[3] : 1;
    uint32_t pw = p.w > xs ? (p.w - xs + dx - 1) / dx : 0, ph = p.h > ys ? (p.h - ys + dy - 1) / dy : 0, x, y;
    size_t rb = row_bytes(&p, pw);
    unsigned bpp = (p.depth * p.channels + 7) / 8;
    if (pw && ph) {
      if (!unfilter(raw + off, ph, rb, bpp)) {
        free(raw);
        free(img->px);
        img->px = NULL;
        return WINCODEC_ERR_BADIMAGE;
      }
      for (y = 0; y < ph; y++) {
        const uint8_t *row = raw + off + (size_t)y * (rb + 1) + 1;
        for (x = 0; x < pw; x++)
          put(&p, row, x, img, xs + x * dx, ys + y * dy);
      }
      off += (size_t)ph * (rb + 1);
    }
    if (!p.interlace)
      break;
  }
  free(raw);
  return S_OK;
}
