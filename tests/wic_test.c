/* wic_test.c - tests of the softgfx Windows Imaging Component (WIC).
 *
 * The test makes all its BMP and PNG files in memory. It uses no image
 * file of a system or of a vendor. The PNG files use stored zlib
 * blocks, a fixed Huffman stream that the test encodes, and a dynamic
 * Huffman stream (dyn_zlib below) that zlib.compress (level 9) of
 * Python made from the pixels that px_dyn gives.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COBJMACROS
#include <d2d1.h>
#include <sgfx_d2d.h>
#include <softgfx.h>
#include <wincodec.h>

#include "harness.h"

static IWICImagingFactory *fac;

/* A byte buffer that grows. */
typedef struct buf {
  uint8_t d[8192];
  size_t n;
} buf;

/* Writes one byte at the end of a buffer. */
static void put8(buf *b, unsigned v) {
  if (b->n < sizeof(b->d))
    b->d[b->n++] = (uint8_t)v;
}

/* Writes a 16-bit little-endian value at the end of a buffer. */
static void le16(buf *b, unsigned v) {
  put8(b, v & 255);
  put8(b, (v >> 8) & 255);
}

/* Writes a 32-bit little-endian value at the end of a buffer. */
static void le32(buf *b, uint32_t v) {
  le16(b, v & 0xFFFFu);
  le16(b, v >> 16);
}

/* Writes a 32-bit big-endian value at the end of a buffer. */
static void be32(buf *b, uint32_t v) {
  put8(b, v >> 24);
  put8(b, (v >> 16) & 255);
  put8(b, (v >> 8) & 255);
  put8(b, v & 255);
}

/* Writes n bytes at the end of a buffer. */
static void putn(buf *b, const void *p, size_t n) {
  const uint8_t *s = (const uint8_t *)p;
  while (n--)
    put8(b, *s++);
}

/* Gives 1 when two values are different by 1 or less. */
static int close1(unsigned a, unsigned b) {
  return a + 1 >= b && b + 1 >= a;
}

/* The BMP builder. */

/* Makes a BMP file with an info header of hsize bytes (40, 56 or 124).
 * masks has nmask values; for hsize 40 they follow the header, else
 * they are in the header. */
static void bmp_make(buf *b, unsigned hsize, int32_t w, int32_t h, unsigned bpp, unsigned comp, const uint32_t *masks,
                     unsigned nmask, const uint32_t *pal, unsigned npal, const uint8_t *px, size_t npx) {
  unsigned i, extra = hsize == 40 ? nmask * 4 : 0;
  uint32_t off = 14 + hsize + extra + npal * 4;
  b->n = 0;
  put8(b, 'B');
  put8(b, 'M');
  le32(b, off + (uint32_t)npx);
  le32(b, 0);
  le32(b, off);
  le32(b, hsize);
  le32(b, (uint32_t)w);
  le32(b, (uint32_t)h);
  le16(b, 1);
  le16(b, bpp);
  le32(b, comp);
  le32(b, (uint32_t)npx);
  le32(b, 3780); /* 96 DPI */
  le32(b, 3780);
  le32(b, npal);
  le32(b, 0);
  for (i = 0; i < nmask && hsize > 40; i++)
    le32(b, masks[i]);
  while (b->n < 14 + hsize)
    put8(b, 0);
  for (i = 0; i < nmask && hsize == 40; i++)
    le32(b, masks[i]);
  for (i = 0; i < npal; i++)
    le32(b, pal[i]);
  putn(b, px, npx);
}

/* The PNG builder. */

/* Gives the CRC-32 of n bytes. */
static uint32_t crc32(const uint8_t *p, size_t n) {
  uint32_t c = 0xFFFFFFFFu;
  int k;
  while (n--) {
    c ^= *p++;
    for (k = 0; k < 8; k++)
      c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
  }
  return ~c;
}

/* Gives the Adler-32 of n bytes. */
static uint32_t adler32(const uint8_t *p, size_t n) {
  uint32_t a = 1, s = 0;
  while (n--) {
    a = (a + *p++) % 65521u;
    s = (s + a) % 65521u;
  }
  return (s << 16) | a;
}

/* Writes a PNG chunk. */
static void png_chunk(buf *b, const char *type, const uint8_t *data, size_t n) {
  size_t start;
  be32(b, (uint32_t)n);
  start = b->n;
  putn(b, type, 4);
  putn(b, data, n);
  be32(b, crc32(b->d + start, b->n - start));
}

/* Writes the PNG signature and the IHDR chunk. */
static void png_begin(buf *b, uint32_t w, uint32_t h, unsigned depth, unsigned ctype, unsigned interlace) {
  static const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  static buf hd;
  b->n = 0;
  hd.n = 0;
  putn(b, sig, 8);
  be32(&hd, w);
  be32(&hd, h);
  put8(&hd, depth);
  put8(&hd, ctype);
  put8(&hd, 0);
  put8(&hd, 0);
  put8(&hd, interlace);
  png_chunk(b, "IHDR", hd.d, hd.n);
}

/* A bit writer for deflate (the first bit is the low bit of a byte). */
typedef struct bits {
  buf *b;
  uint32_t acc;
  unsigned n;
} bits;

/* Writes n bits of v, the low bit first. */
static void bits_put(bits *w, uint32_t v, unsigned n) {
  w->acc |= v << w->n;
  w->n += n;
  while (w->n >= 8) {
    put8(w->b, w->acc & 255);
    w->acc >>= 8;
    w->n -= 8;
  }
}

/* Writes a Huffman code of n bits, the high bit first. */
static void bits_huff(bits *w, uint32_t code, unsigned n) {
  while (n--)
    bits_put(w, (code >> n) & 1, 1);
}

/* Writes the fixed Huffman code of a literal or of a symbol. */
static void fixed_sym(bits *w, unsigned s) {
  if (s < 144)
    bits_huff(w, 0x30 + s, 8);
  else if (s < 256)
    bits_huff(w, 0x190 + s - 144, 9);
  else
    bits_huff(w, s - 256, 7);
}

/* Writes a zlib stream of raw. mode 0 makes stored blocks; mode 1
 * makes a fixed Huffman block that copies runs (distance 1). */
static void zlib_make(buf *z, const uint8_t *raw, size_t n, int mode) {
  size_t i = 0;
  z->n = 0;
  put8(z, 0x78);
  put8(z, 0x01);
  if (mode == 0) {
    do {
      size_t len = n - i > 100 ? 100 : n - i;
      put8(z, i + len == n ? 1 : 0);
      le16(z, (unsigned)len);
      le16(z, (unsigned)~len & 0xFFFFu);
      putn(z, raw + i, len);
      i += len;
    } while (i < n);
  } else {
    bits w;
    w.b = z;
    w.acc = 0;
    w.n = 0;
    bits_put(&w, 1, 1); /* the last block */
    bits_put(&w, 1, 2); /* fixed Huffman codes */
    while (i < n) {
      size_t run = 0;
      if (i > 0)
        while (i + run < n && run < 10 && raw[i + run] == raw[i - 1])
          run++;
      if (run >= 3) {
        fixed_sym(&w, 257 + (unsigned)run - 3); /* length 3 to 10 */
        bits_huff(&w, 0, 5);                    /* distance 1 */
        i += run;
      } else {
        fixed_sym(&w, raw[i++]);
      }
    }
    fixed_sym(&w, 256);
    if (w.n)
      bits_put(&w, 0, 8 - w.n);
  }
  be32(z, adler32(raw, n));
}

/* Gives the Paeth predictor. */
static unsigned paeth(unsigned a, unsigned b, unsigned c) {
  int p = (int)a + (int)b - (int)c, pa = abs(p - (int)a), pb = abs(p - (int)b), pc = abs(p - (int)c);
  if (pa <= pb && pa <= pc)
    return a;
  return pb <= pc ? b : c;
}

/* Adds the rows of an image to raw, each with a filter byte. The row y
 * uses the filter y % 5. rows has h rows of rb bytes; bpp is the
 * number of bytes of a pixel (1 or more). */
static void png_filter(buf *raw, const uint8_t *rows, unsigned rb, unsigned h, unsigned bpp) {
  unsigned x, y;
  for (y = 0; y < h; y++) {
    const uint8_t *r = rows + (size_t)y * rb, *u = y ? r - rb : NULL;
    unsigned f = y % 5;
    put8(raw, f);
    for (x = 0; x < rb; x++) {
      unsigned a = x >= bpp ? r[x - bpp] : 0, b = u ? u[x] : 0, c = (u && x >= bpp) ? u[x - bpp] : 0, p = 0;
      if (f == 1)
        p = a;
      else if (f == 2)
        p = b;
      else if (f == 3)
        p = (a + b) / 2;
      else if (f == 4)
        p = paeth(a, b, c);
      put8(raw, (r[x] - p) & 255);
    }
  }
}

/* Writes the IDAT chunk of raw (mode as zlib_make) and the IEND chunk. */
static void png_end(buf *b, const buf *raw, int mode) {
  static buf z;
  zlib_make(&z, raw->d, raw->n, mode);
  png_chunk(b, "IDAT", z.d, z.n);
  png_chunk(b, "IEND", NULL, 0);
}

/* The decode helpers. */

/* Opens a decoder of n bytes in memory. */
static HRESULT open_decoder(const uint8_t *d, size_t n, IWICBitmapDecoder **dec) {
  IWICStream *s = NULL;
  HRESULT hr;
  *dec = NULL;
  hr = IWICImagingFactory_CreateStream(fac, &s);
  if (SUCCEEDED(hr))
    hr = IWICStream_InitializeFromMemory(s, (BYTE *)d, (DWORD)n);
  if (SUCCEEDED(hr))
    hr = IWICImagingFactory_CreateDecoderFromStream(fac, (IStream *)s, NULL, WICDecodeMetadataCacheOnDemand, dec);
  if (s)
    IWICStream_Release(s);
  return hr;
}

/* Decodes n bytes, examines the pixel format of the frame, and copies
 * the frame as 32bppBGRA into out (w x h pixels). */
static HRESULT decode(const uint8_t *d, size_t n, const GUID *fmt, UINT w, UINT h, uint8_t *out) {
  IWICBitmapDecoder *dec = NULL;
  IWICBitmapFrameDecode *fr = NULL;
  IWICFormatConverter *cv = NULL;
  GUID got;
  UINT fw = 0, fh = 0;
  HRESULT hr = open_decoder(d, n, &dec);
  if (SUCCEEDED(hr))
    hr = IWICBitmapDecoder_GetFrame(dec, 0, &fr);
  if (SUCCEEDED(hr))
    hr = IWICBitmapFrameDecode_GetPixelFormat(fr, &got);
  if (SUCCEEDED(hr)) {
    CHECK(memcmp(&got, fmt, sizeof(GUID)) == 0);
    hr = IWICBitmapFrameDecode_GetSize(fr, &fw, &fh);
    CHECK(fw == w && fh == h);
  }
  if (SUCCEEDED(hr))
    hr = IWICImagingFactory_CreateFormatConverter(fac, &cv);
  if (SUCCEEDED(hr))
    hr = IWICFormatConverter_Initialize(cv, (IWICBitmapSource *)fr, &GUID_WICPixelFormat32bppBGRA,
                                        WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom);
  if (SUCCEEDED(hr))
    hr = IWICFormatConverter_CopyPixels(cv, NULL, w * 4, w * h * 4, out);
  if (cv)
    IWICFormatConverter_Release(cv);
  if (fr)
    IWICBitmapFrameDecode_Release(fr);
  if (dec)
    IWICBitmapDecoder_Release(dec);
  return hr;
}

/* Gives 1 when the BGRA pixel p has the values b, g, r, a. */
static int is_px(const uint8_t *p, unsigned b, unsigned g, unsigned r, unsigned a) {
  return p[0] == b && p[1] == g && p[2] == r && p[3] == a;
}

/* The pixel values of the test images. */

/* Gives the red value of the pixel (x, y). */
static unsigned px_r(unsigned x, unsigned y) {
  return (x * 30 + 10 + y) & 255;
}

/* Gives the green value of the pixel (x, y). */
static unsigned px_g(unsigned x, unsigned y) {
  (void)x;
  return (y * 40 + 5) & 255;
}

/* Gives the blue value of the pixel (x, y). */
static unsigned px_b(unsigned x, unsigned y) {
  return ((x + y) * 15) & 255;
}

/* BMP tests. */

/* Tests BMP files of 24 and 32 bits for each pixel. */
static void test_bmp_rgb(void) {
  static buf b;
  static uint8_t px[256], out[64 * 4];
  unsigned x, y;
  /* 3 x 2, 24 bits, rows from the bottom up, rows of 12 bytes. */
  memset(px, 0, sizeof(px));
  for (y = 0; y < 2; y++)
    for (x = 0; x < 3; x++) {
      uint8_t *p = px + (1 - y) * 12 + x * 3;
      p[0] = (uint8_t)px_b(x, y);
      p[1] = (uint8_t)px_g(x, y);
      p[2] = (uint8_t)px_r(x, y);
    }
  bmp_make(&b, 40, 3, 2, 24, 0, NULL, 0, NULL, 0, px, 24);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat24bppBGR, 3, 2, out) == S_OK);
  for (y = 0; y < 2; y++)
    for (x = 0; x < 3; x++)
      CHECK(is_px(out + (y * 3 + x) * 4, px_b(x, y), px_g(x, y), px_r(x, y), 255));
  /* 2 x 2, 32 bits, rows from the top down. */
  for (y = 0; y < 2; y++)
    for (x = 0; x < 2; x++) {
      uint8_t *p = px + y * 8 + x * 4;
      p[0] = (uint8_t)px_b(x, y);
      p[1] = (uint8_t)px_g(x, y);
      p[2] = (uint8_t)px_r(x, y);
      p[3] = 0; /* not used */
    }
  bmp_make(&b, 40, 2, -2, 32, 0, NULL, 0, NULL, 0, px, 16);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat32bppBGR, 2, 2, out) == S_OK);
  CHECK(is_px(out, px_b(0, 0), px_g(0, 0), px_r(0, 0), 255));
  CHECK(is_px(out + 12, px_b(1, 1), px_g(1, 1), px_r(1, 1), 255));
  /* The same with an alpha mask in a 56-byte header. */
  {
    static const uint32_t m[4] = {0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0xFF000000u};
    px[3] = 128;
    px[7] = 0;
    px[11] = 255;
    px[15] = 64;
    bmp_make(&b, 56, 2, -2, 32, 3, m, 4, NULL, 0, px, 16);
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat32bppBGRA, 2, 2, out) == S_OK);
    CHECK(is_px(out, px_b(0, 0), px_g(0, 0), px_r(0, 0), 128));
    CHECK(out[7] == 0 && out[11] == 255 && out[15] == 64);
  }
}

/* Tests BMP files of 16 bits for each pixel. */
static void test_bmp_16(void) {
  static buf b;
  static const uint32_t m565[3] = {0xF800, 0x07E0, 0x001F};
  static const uint16_t v565[4] = {0xF800, 0x07E0, 0x001F, 0xFFFF};
  static const uint16_t v555[2] = {0x7C00, 0x03E0};
  uint8_t px[8], out[16];
  unsigned i;
  for (i = 0; i < 4; i++) {
    px[i * 2] = (uint8_t)(v565[i] & 255);
    px[i * 2 + 1] = (uint8_t)(v565[i] >> 8);
  }
  bmp_make(&b, 40, 4, 1, 16, 3, m565, 3, NULL, 0, px, 8);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat16bppBGR565, 4, 1, out) == S_OK);
  CHECK(is_px(out, 0, 0, 255, 255));
  CHECK(is_px(out + 4, 0, 255, 0, 255));
  CHECK(is_px(out + 8, 255, 0, 0, 255));
  CHECK(is_px(out + 12, 255, 255, 255, 255));
  /* Without masks, 16 bits is 5-5-5. */
  for (i = 0; i < 2; i++) {
    px[i * 2] = (uint8_t)(v555[i] & 255);
    px[i * 2 + 1] = (uint8_t)(v555[i] >> 8);
  }
  bmp_make(&b, 40, 2, 1, 16, 0, NULL, 0, NULL, 0, px, 4);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat16bppBGR555, 2, 1, out) == S_OK);
  CHECK(is_px(out, 0, 0, 255, 255));
  CHECK(is_px(out + 4, 0, 255, 0, 255));
}

/* Tests BMP files with a palette, and RLE8. */
static void test_bmp_indexed(void) {
  static buf b;
  static const uint32_t pal[4] = {0x00000000u, 0x00FF0000u, 0x0000FF00u, 0x000000FFu};
  static uint8_t out[16 * 4 * 4];
  IWICBitmapDecoder *dec = NULL;
  IWICBitmapFrameDecode *fr = NULL;
  IWICPalette *p = NULL;
  WICColor colors[4];
  UINT n = 0;
  /* 1 bit: 10 x 1, the bits 1011000001. */
  {
    uint8_t px[4] = {0xB0, 0x40, 0, 0};
    bmp_make(&b, 40, 10, 1, 1, 0, NULL, 0, pal, 2, px, 4);
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat1bppIndexed, 10, 1, out) == S_OK);
    CHECK(is_px(out, 0, 0, 255, 255));
    CHECK(is_px(out + 4, 0, 0, 0, 255));
    CHECK(is_px(out + 8, 0, 0, 255, 255));
    CHECK(is_px(out + 9 * 4, 0, 0, 255, 255));
    CHECK(is_px(out + 8 * 4, 0, 0, 0, 255));
  }
  /* 4 bits: 3 x 1, the values 1, 2, 3. */
  {
    uint8_t px[4] = {0x12, 0x30, 0, 0};
    bmp_make(&b, 40, 3, 1, 4, 0, NULL, 0, pal, 4, px, 4);
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat4bppIndexed, 3, 1, out) == S_OK);
    CHECK(is_px(out, 0, 0, 255, 255));
    CHECK(is_px(out + 4, 0, 255, 0, 255));
    CHECK(is_px(out + 8, 255, 0, 0, 255));
  }
  /* 8 bits: 2 x 2, from the bottom up; and its palette. */
  {
    uint8_t px[8] = {3, 2, 0, 0, 1, 0, 0, 0};
    bmp_make(&b, 40, 2, 2, 8, 0, NULL, 0, pal, 4, px, 8);
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat8bppIndexed, 2, 2, out) == S_OK);
    CHECK(is_px(out, 0, 0, 255, 255));
    CHECK(is_px(out + 4, 0, 0, 0, 255));
    CHECK(is_px(out + 8, 255, 0, 0, 255));
    CHECK(is_px(out + 12, 0, 255, 0, 255));
    CHECK(open_decoder(b.d, b.n, &dec) == S_OK);
    CHECK(dec && IWICBitmapDecoder_GetFrame(dec, 0, &fr) == S_OK);
    CHECK(IWICImagingFactory_CreatePalette(fac, &p) == S_OK);
    if (fr && p) {
      BYTE idx[4];
      WICRect r = {0, 0, 2, 2};
      CHECK(IWICBitmapFrameDecode_CopyPalette(fr, p) == S_OK);
      CHECK(IWICPalette_GetColorCount(p, &n) == S_OK && n == 4);
      CHECK(IWICPalette_GetColors(p, 4, colors, &n) == S_OK && n == 4);
      CHECK(colors[1] == 0xFFFF0000u && colors[3] == 0xFF0000FFu);
      CHECK(IWICBitmapFrameDecode_CopyPixels(fr, &r, 2, 4, idx) == S_OK);
      CHECK(idx[0] == 1 && idx[1] == 0 && idx[2] == 3 && idx[3] == 2);
      /* A small buffer and a bad rectangle. */
      CHECK(IWICBitmapFrameDecode_CopyPixels(fr, &r, 2, 3, idx) == WINCODEC_ERR_INSUFFICIENTBUFFER);
      r.Width = 3;
      CHECK(IWICBitmapFrameDecode_CopyPixels(fr, &r, 3, 6, idx) == E_INVALIDARG);
    }
    if (p)
      IWICPalette_Release(p);
    if (fr)
      IWICBitmapFrameDecode_Release(fr);
    if (dec)
      IWICBitmapDecoder_Release(dec);
  }
  /* RLE8: 4 x 2. Row 0 (the bottom): a run of 1 of 1, then 3 literal
   * pixels 2, 3 and 1 (and a pad byte). Row 1: a delta to x 2, then a
   * run of 2 of 3. */
  {
    static const uint8_t rle[] = {1, 1, 0, 3, 2, 3, 1, 0, 0, 0, 0, 2, 2, 0, 2, 3, 0, 1};
    bmp_make(&b, 40, 4, 2, 8, 1, NULL, 0, pal, 4, rle, sizeof(rle));
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat8bppIndexed, 4, 2, out) == S_OK);
    CHECK(is_px(out, 0, 0, 0, 255));      /* the delta skips (0, 0) */
    CHECK(is_px(out + 8, 255, 0, 0, 255)); /* (2, 0) */
    CHECK(is_px(out + 12, 255, 0, 0, 255));
    CHECK(is_px(out + 16, 0, 0, 255, 255));
    CHECK(is_px(out + 20, 0, 255, 0, 255));
    CHECK(is_px(out + 24, 255, 0, 0, 255));
    CHECK(is_px(out + 28, 0, 0, 255, 255));
  }
}

/* Tests BMP files that are not correct. */
static void test_bmp_bad(void) {
  static buf b;
  IWICBitmapDecoder *dec = NULL;
  IWICBitmapFrameDecode *fr = NULL;
  uint8_t px[4] = {0, 0, 0, 0}, out[4];
  HRESULT hr;
  bmp_make(&b, 40, 1, 1, 24, 0, NULL, 0, NULL, 0, px, 4);
  b.n = 30; /* the header is cut */
  hr = open_decoder(b.d, b.n, &dec);
  if (SUCCEEDED(hr))
    hr = IWICBitmapDecoder_GetFrame(dec, 0, &fr);
  CHECK(FAILED(hr));
  if (fr)
    IWICBitmapFrameDecode_Release(fr);
  if (dec)
    IWICBitmapDecoder_Release(dec);
  bmp_make(&b, 40, 0x7FFFFFFF, 1, 24, 0, NULL, 0, NULL, 0, px, 4);
  CHECK(FAILED(decode(b.d, b.n, &GUID_WICPixelFormat24bppBGR, 1, 1, out)));
  /* Not an image. */
  CHECK(open_decoder((const uint8_t *)"hello, world", 12, &dec) == WINCODEC_ERR_COMPONENTNOTFOUND);
}

/* PNG tests. */

/* Makes the rows of an RGB image of 8 bits, w x h, at x0, y0, dx, dy
 * (a pass of Adam7, or all the image). */
static unsigned rgb_rows(uint8_t *rows, unsigned w, unsigned h, unsigned x0, unsigned y0, unsigned dx, unsigned dy) {
  unsigned x, y, n = 0;
  for (y = y0; y < h; y += dy)
    for (x = x0; x < w; x += dx) {
      rows[n++] = (uint8_t)px_r(x, y);
      rows[n++] = (uint8_t)px_g(x, y);
      rows[n++] = (uint8_t)px_b(x, y);
    }
  return n;
}

/* Examines the w x h BGRA pixels of out against the RGB test image. */
static void check_rgb(const uint8_t *out, unsigned w, unsigned h) {
  unsigned x, y, bad = 0;
  for (y = 0; y < h; y++)
    for (x = 0; x < w; x++)
      if (!is_px(out + (y * w + x) * 4, px_b(x, y), px_g(x, y), px_r(x, y), 255))
        bad++;
  CHECK(bad == 0);
}

/* Tests PNG files of RGB with stored blocks, fixed Huffman codes, and
 * Adam7 interlace, and the pHYs chunk. */
static void test_png_rgb(void) {
  static buf b, raw;
  static uint8_t rows[1024], out[64 * 4];
  static const unsigned pass[7][4] = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4},
                                      {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};
  IWICBitmapDecoder *dec = NULL;
  IWICBitmapFrameDecode *fr = NULL;
  int mode;
  unsigned i;
  for (mode = 0; mode < 2; mode++) {
    static buf phys;
    raw.n = 0;
    phys.n = 0;
    png_begin(&b, 4, 6, 8, 2, 0);
    be32(&phys, 3780); /* 96 DPI */
    be32(&phys, 7559); /* 192 DPI */
    put8(&phys, 1);
    png_chunk(&b, "pHYs", phys.d, phys.n);
    rgb_rows(rows, 4, 6, 0, 0, 1, 1);
    png_filter(&raw, rows, 12, 6, 3);
    png_end(&b, &raw, mode);
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat24bppBGR, 4, 6, out) == S_OK);
    check_rgb(out, 4, 6);
  }
  /* The resolution, the frame count and the container format. */
  CHECK(open_decoder(b.d, b.n, &dec) == S_OK);
  if (dec) {
    UINT n = 0;
    GUID g;
    double dx = 0, dy = 0;
    CHECK(IWICBitmapDecoder_GetFrameCount(dec, &n) == S_OK && n == 1);
    CHECK(IWICBitmapDecoder_GetContainerFormat(dec, &g) == S_OK);
    CHECK(memcmp(&g, &GUID_ContainerFormatPng, sizeof(g)) == 0);
    CHECK(IWICBitmapDecoder_GetFrame(dec, 1, &fr) == WINCODEC_ERR_FRAMEMISSING);
    CHECK(IWICBitmapDecoder_GetFrame(dec, 0, &fr) == S_OK);
    if (fr) {
      CHECK(IWICBitmapFrameDecode_GetResolution(fr, &dx, &dy) == S_OK);
      CHECK(dx > 95.5 && dx < 96.5 && dy > 191.5 && dy < 192.5);
      IWICBitmapFrameDecode_Release(fr);
    }
    IWICBitmapDecoder_Release(dec);
  }
  /* Adam7: 8 x 8 and 5 x 3 (some passes are empty). */
  for (i = 0; i < 2; i++) {
    unsigned w = i ? 5 : 8, h = i ? 3 : 8, p;
    raw.n = 0;
    png_begin(&b, w, h, 8, 2, 1);
    for (p = 0; p < 7; p++) {
      unsigned pw = (w - pass[p][0] + pass[p][2] - 1) / pass[p][2];
      unsigned ph = (h - pass[p][1] + pass[p][3] - 1) / pass[p][3];
      if (w <= pass[p][0] || h <= pass[p][1])
        continue;
      rgb_rows(rows, w, h, pass[p][0], pass[p][1], pass[p][2], pass[p][3]);
      png_filter(&raw, rows, pw * 3, ph, 3);
    }
    png_end(&b, &raw, 1);
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat24bppBGR, w, h, out) == S_OK);
    check_rgb(out, w, h);
  }
}

/* Tests PNG files of gray, with a palette, and with alpha. */
static void test_png_other(void) {
  static buf b, raw, chunk;
  static uint8_t rows[512], out[64 * 4 * 4];
  unsigned x, y, bad;
  /* Gray, 8 bits, 16 x 4, fixed Huffman codes (the rows give runs). */
  raw.n = 0;
  png_begin(&b, 16, 4, 8, 0, 0);
  for (y = 0; y < 4; y++)
    for (x = 0; x < 16; x++)
      rows[y * 16 + x] = (uint8_t)(x < 8 ? 40 * y : 200);
  png_filter(&raw, rows, 16, 4, 1);
  png_end(&b, &raw, 1);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat8bppGray, 16, 4, out) == S_OK);
  for (bad = 0, y = 0; y < 4; y++)
    for (x = 0; x < 16; x++) {
      unsigned v = x < 8 ? 40 * y : 200;
      bad += !is_px(out + (y * 16 + x) * 4, v, v, v, 255);
    }
  CHECK(bad == 0);
  /* Gray, 1 bit, 10 x 1, and 2 bits, 4 x 1. */
  raw.n = 0;
  png_begin(&b, 10, 1, 1, 0, 0);
  rows[0] = 0xA5;
  rows[1] = 0x80;
  png_filter(&raw, rows, 2, 1, 1);
  png_end(&b, &raw, 0);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat8bppGray, 10, 1, out) == S_OK);
  CHECK(out[0] == 255 && out[4] == 0 && out[8] == 255 && out[28] == 255 && out[32] == 255 && out[36] == 0);
  raw.n = 0;
  png_begin(&b, 4, 1, 2, 0, 0);
  rows[0] = 0x1B; /* 0, 1, 2, 3 */
  png_filter(&raw, rows, 1, 1, 1);
  png_end(&b, &raw, 0);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat8bppGray, 4, 1, out) == S_OK);
  CHECK(out[0] == 0 && out[4] == 85 && out[8] == 170 && out[12] == 255);
  /* A palette of 3 colors, 4 bits, 3 x 2, with tRNS. */
  {
    static const uint8_t plte[9] = {255, 0, 0, 0, 255, 0, 0, 0, 255};
    static const uint8_t trns[2] = {255, 0};
    raw.n = 0;
    png_begin(&b, 3, 2, 4, 3, 0);
    png_chunk(&b, "PLTE", plte, 9);
    png_chunk(&b, "tRNS", trns, 2);
    rows[0] = 0x01;
    rows[1] = 0x20;
    rows[2] = 0x22;
    rows[3] = 0x10;
    png_filter(&raw, rows, 2, 2, 1);
    png_end(&b, &raw, 0);
    CHECK(decode(b.d, b.n, &GUID_WICPixelFormat8bppIndexed, 3, 2, out) == S_OK);
    CHECK(is_px(out, 0, 0, 255, 255));
    CHECK(out[7] == 0);
    CHECK(is_px(out + 8, 255, 0, 0, 255));
    CHECK(is_px(out + 12, 255, 0, 0, 255) && out[23] == 0);
  }
  /* RGBA, 8 bits, 3 x 2. */
  raw.n = 0;
  png_begin(&b, 3, 2, 8, 6, 0);
  for (y = 0; y < 2; y++)
    for (x = 0; x < 3; x++) {
      uint8_t *p = rows + (y * 3 + x) * 4;
      p[0] = (uint8_t)px_r(x, y);
      p[1] = (uint8_t)px_g(x, y);
      p[2] = (uint8_t)px_b(x, y);
      p[3] = (uint8_t)(x * 100 + y);
    }
  png_filter(&raw, rows, 12, 2, 4);
  png_end(&b, &raw, 0);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat32bppBGRA, 3, 2, out) == S_OK);
  for (bad = 0, y = 0; y < 2; y++)
    for (x = 0; x < 3; x++)
      bad += !is_px(out + (y * 3 + x) * 4, px_b(x, y), px_g(x, y), px_r(x, y), x * 100 + y);
  CHECK(bad == 0);
  /* Gray with alpha, 8 bits, 2 x 1. */
  raw.n = 0;
  png_begin(&b, 2, 1, 8, 4, 0);
  rows[0] = 10;
  rows[1] = 20;
  rows[2] = 30;
  rows[3] = 40;
  png_filter(&raw, rows, 4, 1, 2);
  png_end(&b, &raw, 0);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat32bppBGRA, 2, 1, out) == S_OK);
  CHECK(is_px(out, 10, 10, 10, 20) && is_px(out + 4, 30, 30, 30, 40));
  /* RGB, 16 bits, 2 x 1: the high bytes are the values. */
  raw.n = 0;
  png_begin(&b, 2, 1, 16, 2, 0);
  for (x = 0; x < 12; x++)
    rows[x] = (uint8_t)(x & 1 ? 0x5A : 0x10 * (x / 2 + 1));
  png_filter(&raw, rows, 12, 1, 6);
  png_end(&b, &raw, 0);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat32bppBGRA, 2, 1, out) == S_OK);
  CHECK(is_px(out, 0x30, 0x20, 0x10, 255) && is_px(out + 4, 0x60, 0x50, 0x40, 255));
  /* RGB, 8 bits, with a tRNS color key. */
  raw.n = 0;
  chunk.n = 0;
  png_begin(&b, 2, 1, 8, 2, 0);
  le16(&chunk, 0x0100); /* red 1, as 16 bits big-endian */
  le16(&chunk, 0x0200);
  le16(&chunk, 0x0300);
  png_chunk(&b, "tRNS", chunk.d, chunk.n);
  rows[0] = 1;
  rows[1] = 2;
  rows[2] = 3;
  rows[3] = 1;
  rows[4] = 2;
  rows[5] = 4;
  png_filter(&raw, rows, 6, 1, 3);
  png_end(&b, &raw, 0);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat32bppBGRA, 2, 1, out) == S_OK);
  CHECK(out[3] == 0 && is_px(out + 4, 4, 2, 1, 255));
}

/* A zlib stream with a dynamic Huffman block (see the top of the file). */
static const uint8_t dyn_zlib[] = {
    0x78, 0xda, 0x0d, 0xce, 0x21, 0x15, 0xc4, 0x30, 0x10, 0x45, 0xd1, 0x91, 0x10, 0x10, 0x01, 0x81,
    0x81, 0x11, 0x10, 0x50, 0x09, 0x23, 0xa1, 0x20, 0x02, 0x16, 0x06, 0x7e, 0x01, 0x01, 0x95, 0x30,
    0x12, 0x0a, 0x46, 0x40, 0x61, 0x60, 0x05, 0x04, 0x54, 0x42, 0x1d, 0xfc, 0xad, 0x80, 0x77, 0xee,
    0x13, 0x11, 0x41, 0x94, 0xc0, 0x2c, 0x89, 0x55, 0x0a, 0x54, 0x36, 0x36, 0x51, 0x76, 0xd9, 0x31,
    0xe4, 0x47, 0x13, 0xd0, 0xe5, 0xc0, 0x14, 0xe3, 0x92, 0x93, 0x22, 0x31, 0x30, 0x46, 0x61, 0x8e,
    0x05, 0x35, 0x26, 0x6a, 0x54, 0xb6, 0xb8, 0xa1, 0xc7, 0x1f, 0x47, 0xdc, 0x69, 0xf1, 0x80, 0x47,
    0x70, 0xc6, 0x93, 0x2b, 0x1a, 0x44, 0x72, 0x62, 0xcc, 0x05, 0x39, 0x0b, 0x6b, 0x0e, 0xd4, 0xbc,
    0xa3, 0xe5, 0x1f, 0x7b, 0xde, 0x38, 0xb2, 0xc2, 0xb2, 0xd1, 0xf3, 0xc9, 0x99, 0x81, 0x95, 0x8f,
    0x4f, 0xa8, 0x05, 0xb1, 0x26, 0xe6, 0x1a, 0x58, 0xab, 0x40, 0xeb, 0x8f, 0xad, 0xee, 0xec, 0x55,
    0x31, 0xea, 0x46, 0xab, 0x27, 0xbd, 0x1a, 0x66, 0x3d, 0xb8, 0x2a, 0xbe, 0x40, 0x37, 0x46, 0x55,
    0x66, 0xdd, 0x51, 0xf5, 0x47, 0x55, 0x61, 0xd3, 0x80, 0xae, 0x89, 0x43, 0x0b, 0x4d, 0x2f, 0xb8,
    0xde, 0x9c, 0xfa, 0x70, 0xe9, 0xfb, 0x2d, 0x35, 0x65, 0x6c, 0x1b, 0x72, 0xfb, 0xb1, 0xb6, 0x9d,
    0xda, 0x02, 0x5a, 0x13, 0xf6, 0x56, 0x38, 0x5a, 0x82, 0xb5, 0x9b, 0xde, 0x2e, 0xce, 0xf6, 0x62,
    0xb5, 0xe7, 0x13, 0xfa, 0x8e, 0xd8, 0x7f, 0xcc, 0x7d, 0x63, 0xed, 0x0a, 0xed, 0x89, 0xad, 0x17,
    0xf6, 0x2e, 0x18, 0x3d, 0xd0, 0xfa, 0x43, 0xef, 0x2f, 0x66, 0xbf, 0xb8, 0xfa, 0xfd, 0x05, 0xe3,
    0xc7, 0x38, 0x76, 0xe6, 0xa1, 0xa8, 0x63, 0xa3, 0x8e, 0xc2, 0x36, 0x12, 0xfa, 0x08, 0x1c, 0x43,
    0x68, 0xe3, 0x85, 0x8f, 0x87, 0x73, 0xdc, 0x5c, 0xe3, 0xfa, 0x96, 0x0c, 0x8c, 0x76, 0x20, 0x9b,
    0xb1, 0xda, 0x49, 0xb5, 0x0b, 0xcd, 0x6e, 0x76, 0x7b, 0x38, 0xec, 0x85, 0x99, 0xd0, 0x2d, 0x70,
    0x5a, 0xc2, 0xb2, 0xf2, 0x09, 0x7e, 0x20, 0x3a, 0x98, 0xfd, 0x64, 0x75, 0x83, 0xfa, 0xcd, 0xe6,
    0x17, 0xbb, 0xbf, 0x18, 0xfe, 0xd0, 0x3c, 0xd0, 0x5d, 0x30, 0xbd, 0x70, 0x79, 0xfa, 0x82, 0x69,
    0x8c, 0xf3, 0x64, 0x9e, 0x40, 0x9d, 0x07, 0x75, 0x3e, 0x6c, 0xf3, 0x45, 0x9f, 0x17, 0xc7, 0xbc,
    0x69, 0x33, 0xc1, 0x67, 0xe1, 0x9c, 0xc2, 0x35, 0xc3, 0xb7, 0xb4, 0x4e, 0xc6, 0x65, 0xc8, 0xeb,
    0x60, 0x5d, 0xa0, 0xae, 0x17, 0x6d, 0x3d, 0xec, 0xeb, 0xe6, 0x58, 0x17, 0x6c, 0x15, 0xfa, 0x4a,
    0x9c, 0x2b, 0x60, 0x2d, 0xe1, 0x1f, 0x7e, 0x41, 0x30, 0xf0
};

/* Gives the RGBA pixel (x, y) of the dynamic Huffman image. */
static void px_dyn(unsigned x, unsigned y, uint8_t *rgba) {
  rgba[0] = (uint8_t)(x * 20);
  rgba[1] = (uint8_t)(y * 20);
  rgba[2] = (uint8_t)((x ^ y) * 16);
  rgba[3] = (uint8_t)((x + y) % 3 ? 255 : 128);
}

/* Makes the PNG file of the dynamic Huffman image (12 x 12, RGBA). */
static void png_dyn(buf *b) {
  png_begin(b, 12, 12, 8, 6, 0);
  png_chunk(b, "IDAT", dyn_zlib, sizeof(dyn_zlib));
  png_chunk(b, "IEND", NULL, 0);
}

/* Tests a PNG file with dynamic Huffman codes, and bad PNG files. */
static void test_png_dyn(void) {
  static buf b;
  static uint8_t out[12 * 12 * 4];
  IWICBitmapDecoder *dec = NULL;
  IWICBitmapFrameDecode *fr = NULL;
  unsigned x, y, bad = 0;
  HRESULT hr;
  png_dyn(&b);
  CHECK(decode(b.d, b.n, &GUID_WICPixelFormat32bppBGRA, 12, 12, out) == S_OK);
  for (y = 0; y < 12; y++)
    for (x = 0; x < 12; x++) {
      uint8_t c[4];
      px_dyn(x, y, c);
      bad += !is_px(out + (y * 12 + x) * 4, c[2], c[1], c[0], c[3]);
    }
  CHECK(bad == 0);
  /* The IDAT data is cut. */
  png_begin(&b, 12, 12, 8, 6, 0);
  png_chunk(&b, "IDAT", dyn_zlib, sizeof(dyn_zlib) / 2);
  png_chunk(&b, "IEND", NULL, 0);
  hr = open_decoder(b.d, b.n, &dec);
  if (SUCCEEDED(hr))
    hr = IWICBitmapDecoder_GetFrame(dec, 0, &fr);
  CHECK(FAILED(hr));
  if (fr)
    IWICBitmapFrameDecode_Release(fr);
  if (dec)
    IWICBitmapDecoder_Release(dec);
  /* No IHDR chunk: the file is only the signature. */
  b.n = 8;
  dec = NULL;
  fr = NULL;
  hr = open_decoder(b.d, b.n, &dec);
  if (SUCCEEDED(hr))
    hr = IWICBitmapDecoder_GetFrame(dec, 0, &fr);
  CHECK(FAILED(hr));
  if (fr)
    IWICBitmapFrameDecode_Release(fr);
  if (dec)
    IWICBitmapDecoder_Release(dec);
}

/* Tests of the bitmap sources. */

/* Makes a w x h 32bppBGRA bitmap of the RGB test image, with the alpha
 * 255. */
static IWICBitmap *test_bitmap(UINT w, UINT h) {
  static uint8_t px[16 * 16 * 4];
  IWICBitmap *bm = NULL;
  unsigned x, y;
  for (y = 0; y < h; y++)
    for (x = 0; x < w; x++) {
      uint8_t *p = px + (y * w + x) * 4;
      p[0] = (uint8_t)px_b(x, y);
      p[1] = (uint8_t)px_g(x, y);
      p[2] = (uint8_t)px_r(x, y);
      p[3] = 255;
    }
  CHECK(IWICImagingFactory_CreateBitmapFromMemory(fac, w, h, &GUID_WICPixelFormat32bppBGRA, w * 4, w * h * 4, px,
                                                  &bm) == S_OK);
  memset(px, 0, sizeof(px)); /* the bitmap has a copy */
  return bm;
}

/* Gives 1 when the BGRA pixel p is the pixel (x, y) of the test image. */
static int is_test_px(const uint8_t *p, unsigned x, unsigned y) {
  return is_px(p, px_b(x, y), px_g(x, y), px_r(x, y), 255);
}

/* Tests bitmaps and locks. */
static void test_bitmap_lock(void) {
  IWICBitmap *bm = test_bitmap(4, 4), *bm2 = NULL;
  IWICBitmapLock *l1 = NULL, *l2 = NULL, *lw = NULL;
  WICRect r = {1, 1, 2, 2};
  uint8_t out[16 * 4];
  UINT w = 0, h = 0, stride = 0, size = 0;
  BYTE *data = NULL;
  GUID g;
  if (!bm)
    return;
  CHECK(IWICBitmap_CopyPixels(bm, NULL, 16, 64, out) == S_OK);
  CHECK(is_test_px(out, 0, 0) && is_test_px(out + 60, 3, 3));
  CHECK(IWICBitmap_Lock(bm, &r, WICBitmapLockRead, &l1) == S_OK);
  CHECK(IWICBitmap_Lock(bm, &r, WICBitmapLockRead, &l2) == S_OK);
  CHECK(IWICBitmap_Lock(bm, &r, WICBitmapLockWrite, &lw) == WINCODEC_ERR_ALREADYLOCKED);
  if (l1) {
    CHECK(IWICBitmapLock_GetSize(l1, &w, &h) == S_OK && w == 2 && h == 2);
    CHECK(IWICBitmapLock_GetStride(l1, &stride) == S_OK && stride == 16);
    CHECK(IWICBitmapLock_GetDataPointer(l1, &size, &data) == S_OK && data != NULL);
    CHECK(size >= 24);
    CHECK(data && is_test_px(data, 1, 1) && is_test_px(data + 16 + 4, 2, 2));
    CHECK(IWICBitmapLock_GetPixelFormat(l1, &g) == S_OK);
    CHECK(memcmp(&g, &GUID_WICPixelFormat32bppBGRA, sizeof(g)) == 0);
    IWICBitmapLock_Release(l1);
  }
  if (l2)
    IWICBitmapLock_Release(l2);
  CHECK(IWICBitmap_Lock(bm, &r, WICBitmapLockWrite, &lw) == S_OK);
  CHECK(IWICBitmap_Lock(bm, &r, WICBitmapLockRead, &l1) == WINCODEC_ERR_ALREADYLOCKED);
  if (lw) {
    CHECK(IWICBitmapLock_GetDataPointer(lw, &size, &data) == S_OK);
    if (data)
      memset(data, 7, 4);
    IWICBitmapLock_Release(lw);
  }
  CHECK(IWICBitmap_CopyPixels(bm, NULL, 16, 64, out) == S_OK);
  CHECK(is_px(out + 20, 7, 7, 7, 7));
  /* A part of the bitmap as a new bitmap. */
  CHECK(IWICImagingFactory_CreateBitmapFromSourceRect(fac, (IWICBitmapSource *)bm, 2, 0, 2, 3, &bm2) == S_OK);
  if (bm2) {
    CHECK(IWICBitmap_GetSize(bm2, &w, &h) == S_OK && w == 2 && h == 3);
    CHECK(IWICBitmap_CopyPixels(bm2, NULL, 8, 24, out) == S_OK);
    CHECK(is_test_px(out, 2, 0) && is_test_px(out + 20, 3, 2));
    IWICBitmap_Release(bm2);
  }
  /* A new bitmap is clear. */
  CHECK(IWICImagingFactory_CreateBitmap(fac, 3, 3, &GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bm2) ==
        S_OK);
  if (bm2) {
    unsigned i, nz = 0;
    CHECK(IWICBitmap_CopyPixels(bm2, NULL, 12, 36, out) == S_OK);
    for (i = 0; i < 36; i++)
      nz += out[i] != 0;
    CHECK(nz == 0);
    IWICBitmap_Release(bm2);
  }
  IWICBitmap_Release(bm);
}

/* Tests the format converter. */
static void test_converter(void) {
  static const uint8_t px[8] = {200, 100, 50, 128, 10, 20, 30, 255};
  IWICBitmap *bm = NULL;
  IWICFormatConverter *cv = NULL;
  uint8_t out[8];
  BOOL ok = FALSE;
  GUID g;
  CHECK(IWICImagingFactory_CreateBitmapFromMemory(fac, 2, 1, &GUID_WICPixelFormat32bppBGRA, 8, 8, (BYTE *)px, &bm) ==
        S_OK);
  CHECK(IWICImagingFactory_CreateFormatConverter(fac, &cv) == S_OK);
  if (!bm || !cv)
    return;
  CHECK(IWICFormatConverter_CanConvert(cv, &GUID_WICPixelFormat32bppBGRA, &GUID_WICPixelFormat32bppPBGRA, &ok) ==
        S_OK);
  CHECK(ok);
  CHECK(IWICFormatConverter_Initialize(cv, (IWICBitmapSource *)bm, &GUID_WICPixelFormat32bppPBGRA,
                                       WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom) == S_OK);
  CHECK(IWICFormatConverter_GetPixelFormat(cv, &g) == S_OK);
  CHECK(memcmp(&g, &GUID_WICPixelFormat32bppPBGRA, sizeof(g)) == 0);
  CHECK(IWICFormatConverter_CopyPixels(cv, NULL, 8, 8, out) == S_OK);
  CHECK(close1(out[0], 100) && close1(out[1], 50) && close1(out[2], 25) && out[3] == 128);
  CHECK(is_px(out + 4, 10, 20, 30, 255));
  IWICFormatConverter_Release(cv);
  /* To 24bppBGR, the alpha goes. */
  cv = NULL;
  CHECK(IWICImagingFactory_CreateFormatConverter(fac, &cv) == S_OK);
  if (cv) {
    CHECK(IWICFormatConverter_Initialize(cv, (IWICBitmapSource *)bm, &GUID_WICPixelFormat24bppBGR,
                                         WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom) == S_OK);
    CHECK(IWICFormatConverter_CopyPixels(cv, NULL, 8, 8, out) == S_OK);
    CHECK(out[0] == 200 && out[1] == 100 && out[2] == 50 && out[3] == 10);
    IWICFormatConverter_Release(cv);
  }
  IWICBitmap_Release(bm);
}

/* Tests the scaler, the clipper and the flip rotator. */
static void test_transforms(void) {
  IWICBitmap *bm = test_bitmap(3, 2);
  IWICBitmapScaler *sc = NULL;
  IWICBitmapClipper *cl = NULL;
  IWICBitmapFlipRotator *fl = NULL;
  uint8_t out[64 * 4];
  UINT w = 0, h = 0, x, y, bad;
  WICRect r = {1, 0, 2, 2};
  if (!bm)
    return;
  /* Nearest neighbor, 3 x 2 to 6 x 4. */
  CHECK(IWICImagingFactory_CreateBitmapScaler(fac, &sc) == S_OK);
  if (sc) {
    CHECK(IWICBitmapScaler_Initialize(sc, (IWICBitmapSource *)bm, 6, 4, WICBitmapInterpolationModeNearestNeighbor) ==
          S_OK);
    CHECK(IWICBitmapScaler_GetSize(sc, &w, &h) == S_OK && w == 6 && h == 4);
    CHECK(IWICBitmapScaler_CopyPixels(sc, NULL, 24, 96, out) == S_OK);
    for (bad = 0, y = 0; y < 4; y++)
      for (x = 0; x < 6; x++)
        bad += !is_test_px(out + (y * 6 + x) * 4, x / 2, y / 2);
    CHECK(bad == 0);
    IWICBitmapScaler_Release(sc);
  }
  /* Fant, 3 x 2 to 2 x 2: the values are between the values of the
   * source. */
  sc = NULL;
  CHECK(IWICImagingFactory_CreateBitmapScaler(fac, &sc) == S_OK);
  if (sc) {
    CHECK(IWICBitmapScaler_Initialize(sc, (IWICBitmapSource *)bm, 2, 2, WICBitmapInterpolationModeFant) == S_OK);
    CHECK(IWICBitmapScaler_CopyPixels(sc, NULL, 8, 16, out) == S_OK);
    CHECK(out[2] >= px_r(0, 0) && out[2] <= px_r(1, 0) && out[3] == 255);
    CHECK(out[5] == px_g(0, 0) && out[13] == px_g(0, 1));
    IWICBitmapScaler_Release(sc);
  }
  /* The clipper. */
  CHECK(IWICImagingFactory_CreateBitmapClipper(fac, &cl) == S_OK);
  if (cl) {
    WICRect bad_r = {2, 0, 2, 2};
    CHECK(IWICBitmapClipper_Initialize(cl, (IWICBitmapSource *)bm, &bad_r) == E_INVALIDARG);
    CHECK(IWICBitmapClipper_Initialize(cl, (IWICBitmapSource *)bm, &r) == S_OK);
    CHECK(IWICBitmapClipper_GetSize(cl, &w, &h) == S_OK && w == 2 && h == 2);
    CHECK(IWICBitmapClipper_CopyPixels(cl, NULL, 8, 16, out) == S_OK);
    CHECK(is_test_px(out, 1, 0) && is_test_px(out + 4, 2, 0) && is_test_px(out + 12, 2, 1));
    IWICBitmapClipper_Release(cl);
  }
  /* Rotate 90 degrees clockwise: 3 x 2 to 2 x 3. */
  CHECK(IWICImagingFactory_CreateBitmapFlipRotator(fac, &fl) == S_OK);
  if (fl) {
    CHECK(IWICBitmapFlipRotator_Initialize(fl, (IWICBitmapSource *)bm, WICBitmapTransformRotate90) == S_OK);
    CHECK(IWICBitmapFlipRotator_GetSize(fl, &w, &h) == S_OK && w == 2 && h == 3);
    CHECK(IWICBitmapFlipRotator_CopyPixels(fl, NULL, 8, 24, out) == S_OK);
    for (bad = 0, y = 0; y < 3; y++)
      for (x = 0; x < 2; x++)
        bad += !is_test_px(out + (y * 2 + x) * 4, y, 1 - x);
    CHECK(bad == 0);
    IWICBitmapFlipRotator_Release(fl);
  }
  /* Flip horizontal. */
  fl = NULL;
  CHECK(IWICImagingFactory_CreateBitmapFlipRotator(fac, &fl) == S_OK);
  if (fl) {
    CHECK(IWICBitmapFlipRotator_Initialize(fl, (IWICBitmapSource *)bm, WICBitmapTransformFlipHorizontal) == S_OK);
    CHECK(IWICBitmapFlipRotator_CopyPixels(fl, NULL, 12, 24, out) == S_OK);
    CHECK(is_test_px(out, 2, 0) && is_test_px(out + 8, 0, 0) && is_test_px(out + 12, 2, 1));
    IWICBitmapFlipRotator_Release(fl);
  }
  IWICBitmap_Release(bm);
}

/* Tests palettes. */
static void test_palette(void) {
  static const WICColor custom[3] = {0xFF000000u, 0x80FFFFFFu, 0xFFFF0000u};
  static const uint8_t two[16] = {0, 0, 255, 255, 255, 0, 0, 255, 0, 0, 255, 255, 255, 0, 0, 255};
  IWICPalette *p = NULL;
  IWICBitmap *bm = NULL;
  WICBitmapPaletteType t;
  WICColor c[16];
  UINT n = 0;
  BOOL v = FALSE;
  CHECK(IWICImagingFactory_CreatePalette(fac, &p) == S_OK);
  if (!p)
    return;
  CHECK(IWICPalette_InitializePredefined(p, WICBitmapPaletteTypeFixedBW, FALSE) == S_OK);
  CHECK(IWICPalette_GetColorCount(p, &n) == S_OK && n == 2);
  CHECK(IWICPalette_IsBlackWhite(p, &v) == S_OK && v);
  CHECK(IWICPalette_IsGrayscale(p, &v) == S_OK && v);
  CHECK(IWICPalette_GetType(p, &t) == S_OK && t == WICBitmapPaletteTypeFixedBW);
  CHECK(IWICPalette_InitializeCustom(p, (WICColor *)custom, 3) == S_OK);
  CHECK(IWICPalette_GetType(p, &t) == S_OK && t == WICBitmapPaletteTypeCustom);
  CHECK(IWICPalette_HasAlpha(p, &v) == S_OK && v);
  CHECK(IWICPalette_IsGrayscale(p, &v) == S_OK && !v);
  CHECK(IWICPalette_GetColors(p, 16, c, &n) == S_OK && n == 3 && c[2] == 0xFFFF0000u);
  CHECK(IWICImagingFactory_CreateBitmapFromMemory(fac, 2, 2, &GUID_WICPixelFormat32bppBGRA, 8, 16, (BYTE *)two, &bm) ==
        S_OK);
  if (bm) {
    CHECK(IWICPalette_InitializeFromBitmap(p, (IWICBitmapSource *)bm, 4, FALSE) == S_OK);
    CHECK(IWICPalette_GetColors(p, 16, c, &n) == S_OK && n >= 2 && n <= 4);
    CHECK((c[0] == 0xFFFF0000u && c[1] == 0xFF0000FFu) || (c[0] == 0xFF0000FFu && c[1] == 0xFFFF0000u));
    IWICBitmap_Release(bm);
  }
  IWICPalette_Release(p);
}

/* Tests streams in memory and in files, and the decoders that the
 * factory makes from a file name. */
static void test_streams(void) {
  static const char name[] = "wictest.png";
  static buf b;
  static uint8_t out[12 * 12 * 4];
  uint8_t mem[10], got[16];
  IWICStream *s = NULL;
  IWICBitmapDecoder *dec = NULL;
  IWICBitmapFrameDecode *fr = NULL;
  LARGE_INTEGER move;
  ULARGE_INTEGER pos;
  STATSTG st;
  ULONG n = 0;
  WCHAR wname[16];
  FILE *f;
  unsigned i;
  for (i = 0; i < 10; i++)
    mem[i] = (uint8_t)(i * 3);
  CHECK(IWICImagingFactory_CreateStream(fac, &s) == S_OK);
  if (s) {
    CHECK(IWICStream_InitializeFromMemory(s, mem, 10) == S_OK);
    CHECK(IWICStream_Read(s, got, 4, &n) == S_OK && n == 4 && got[3] == 9);
    move.QuadPart = 2;
    CHECK(IWICStream_Seek(s, move, STREAM_SEEK_CUR, &pos) == S_OK && pos.QuadPart == 6);
    CHECK(IWICStream_Read(s, got, 10, &n) == S_FALSE && n == 4 && got[0] == 18);
    memset(&st, 0, sizeof(st));
    CHECK(IWICStream_Stat(s, &st, STATFLAG_NONAME) == S_OK && st.cbSize.QuadPart == 10);
    move.QuadPart = 8;
    CHECK(IWICStream_Seek(s, move, STREAM_SEEK_SET, NULL) == S_OK);
    CHECK(IWICStream_Write(s, got, 2, &n) == S_OK && n == 2 && mem[9] == 21);
    CHECK(FAILED(IWICStream_Write(s, got, 1, &n)));
    IWICStream_Release(s);
  }
  /* A PNG file in the current folder. */
  png_dyn(&b);
  f = fopen(name, "wb");
  CHECK(f != NULL);
  if (!f)
    return;
  CHECK(fwrite(b.d, 1, b.n, f) == b.n);
  fclose(f);
  for (i = 0; i < sizeof(name); i++)
    wname[i] = (WCHAR)name[i];
  CHECK(IWICImagingFactory_CreateDecoderFromFilename(fac, wname, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                     &dec) == S_OK);
  if (dec) {
    CHECK(IWICBitmapDecoder_GetFrame(dec, 0, &fr) == S_OK);
    IWICBitmapDecoder_Release(dec); /* the frame keeps the pixels */
    if (fr) {
      CHECK(IWICBitmapFrameDecode_CopyPixels(fr, NULL, 48, sizeof(out), out) == S_OK);
      CHECK(out[4] == 16 && out[5] == 0 && out[6] == 20 && out[7] == 255);
      IWICBitmapFrameDecode_Release(fr);
    }
  }
  /* A file stream. */
  s = NULL;
  CHECK(IWICImagingFactory_CreateStream(fac, &s) == S_OK);
  if (s) {
    CHECK(IWICStream_InitializeFromFilename(s, wname, GENERIC_READ) == S_OK);
    CHECK(IWICStream_Read(s, got, 8, &n) == S_OK && n == 8 && got[1] == 'P');
    memset(&st, 0, sizeof(st));
    CHECK(IWICStream_Stat(s, &st, STATFLAG_NONAME) == S_OK && st.cbSize.QuadPart == b.n);
    IWICStream_Release(s);
  }
  remove(name);
  wname[0] = 'x';
  CHECK(FAILED(IWICImagingFactory_CreateDecoderFromFilename(fac, wname, NULL, GENERIC_READ,
                                                            WICDecodeMetadataCacheOnDemand, &dec)));
}

/* Tests the decoders that the factory makes by container format, and
 * the functions that softgfx does not have. */
static void test_factory(void) {
  static buf b;
  IWICBitmapDecoder *dec = NULL;
  IWICImagingFactory *f2 = NULL;
  IWICStream *s = NULL;
  DWORD cap = 0;
  CHECK(IWICImagingFactory_QueryInterface(fac, &IID_IWICImagingFactory, (void **)&f2) == S_OK && f2 == fac);
  if (f2)
    IWICImagingFactory_Release(f2);
  png_dyn(&b);
  CHECK(IWICImagingFactory_CreateStream(fac, &s) == S_OK);
  if (!s)
    return;
  CHECK(IWICStream_InitializeFromMemory(s, b.d, (DWORD)b.n) == S_OK);
  CHECK(IWICImagingFactory_CreateDecoder(fac, &GUID_ContainerFormatBmp, NULL, &dec) == S_OK);
  if (dec) {
    CHECK(IWICBitmapDecoder_QueryCapability(dec, (IStream *)s, &cap) == S_OK && cap == 0);
    CHECK(FAILED(IWICBitmapDecoder_Initialize(dec, (IStream *)s, WICDecodeMetadataCacheOnDemand)));
    IWICBitmapDecoder_Release(dec);
  }
  dec = NULL;
  CHECK(IWICImagingFactory_CreateDecoder(fac, &GUID_ContainerFormatPng, NULL, &dec) == S_OK);
  if (dec) {
    LARGE_INTEGER zero;
    UINT n = 0;
    zero.QuadPart = 0;
    CHECK(IWICStream_Seek(s, zero, STREAM_SEEK_SET, NULL) == S_OK);
    CHECK(IWICBitmapDecoder_QueryCapability(dec, (IStream *)s, &cap) == S_OK && cap != 0);
    CHECK(IWICBitmapDecoder_Initialize(dec, (IStream *)s, WICDecodeMetadataCacheOnDemand) == S_OK);
    CHECK(IWICBitmapDecoder_GetFrameCount(dec, &n) == S_OK && n == 1);
    IWICBitmapDecoder_Release(dec);
  }
  dec = NULL;
  CHECK(IWICImagingFactory_CreateDecoder(fac, &GUID_ContainerFormatJpeg, NULL, &dec) ==
        WINCODEC_ERR_COMPONENTNOTFOUND);
  IWICStream_Release(s);
}

/* Tests Direct2D bitmaps from the WIC sources. */
static void test_d2d(void) {
  static buf b;
  static uint8_t mem[16 * 16 * 4];
  ID2D1Factory *d2d = NULL;
  ID2D1RenderTarget *rt = NULL;
  ID2D1Bitmap *bmp = NULL;
  IWICBitmapDecoder *dec = NULL;
  IWICBitmapFrameDecode *fr = NULL;
  IWICFormatConverter *cv = NULL;
  D2D1_RENDER_TARGET_PROPERTIES p;
  D2D1_COLOR_F black = {0.0f, 0.0f, 0.0f, 1.0f};
  D2D1_SIZE_U sz;
  png_dyn(&b);
  CHECK(open_decoder(b.d, b.n, &dec) == S_OK);
  if (dec)
    CHECK(IWICBitmapDecoder_GetFrame(dec, 0, &fr) == S_OK);
  CHECK(IWICImagingFactory_CreateFormatConverter(fac, &cv) == S_OK);
  CHECK(SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &IID_ID2D1Factory, NULL, (void **)&d2d) == S_OK);
  if (!fr || !cv || !d2d)
    return;
  CHECK(IWICFormatConverter_Initialize(cv, (IWICBitmapSource *)fr, &GUID_WICPixelFormat32bppPBGRA,
                                       WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom) == S_OK);
  memset(&p, 0, sizeof(p));
  p.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
  p.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
  CHECK(SgfxD2D1CreateMemoryRenderTarget(d2d, &p, 16, 16, mem, 16 * 4, &rt) == S_OK);
  if (rt) {
    CHECK(ID2D1RenderTarget_CreateBitmapFromWicBitmap(rt, (IWICBitmapSource *)cv, NULL, &bmp) == S_OK);
    if (bmp) {
      sz = ID2D1Bitmap_GetPixelSize(bmp);
      CHECK(sz.width == 12 && sz.height == 12);
      ID2D1RenderTarget_BeginDraw(rt);
      ID2D1RenderTarget_Clear(rt, &black);
      ID2D1RenderTarget_DrawBitmap(rt, bmp, NULL, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR, NULL);
      CHECK(ID2D1RenderTarget_EndDraw(rt, NULL, NULL) == S_OK);
      CHECK(is_px(mem + 4, 16, 0, 20, 255));                         /* (1, 0), opaque */
      CHECK(close1(mem[12], 24) && close1(mem[14], 30) && mem[15] == 255); /* (3, 0), alpha 128 */
      CHECK(is_px(mem + (6 * 16 + 4) * 4, 32, 120, 80, 255));             /* (4, 6) */
      CHECK(is_px(mem + (13 * 16 + 13) * 4, 0, 0, 0, 255));               /* not in the bitmap */
      ID2D1Bitmap_Release(bmp);
    }
    /* The frame is 32bppBGRA: Direct2D takes it as it is too. */
    bmp = NULL;
    CHECK(ID2D1RenderTarget_CreateBitmapFromWicBitmap(rt, (IWICBitmapSource *)fr, NULL, &bmp) == S_OK);
    if (bmp)
      ID2D1Bitmap_Release(bmp);
    ID2D1RenderTarget_Release(rt);
  }
  IWICFormatConverter_Release(cv);
  IWICBitmapFrameDecode_Release(fr);
  IWICBitmapDecoder_Release(dec);
  ID2D1Factory_Release(d2d);
}

/* Runs the tests. */
int main(void) {
  CHECK(SgfxWICCreateImagingFactory(&IID_IWICImagingFactory, (void **)&fac) == S_OK);
  if (!fac)
    return DONE("wic");
  test_bmp_rgb();
  test_bmp_16();
  test_bmp_indexed();
  test_bmp_bad();
  test_png_rgb();
  test_png_other();
  test_png_dyn();
  test_bitmap_lock();
  test_converter();
  test_transforms();
  test_palette();
  test_streams();
  test_factory();
  test_d2d();
  IWICImagingFactory_Release(fac);
  return DONE("wic");
}
