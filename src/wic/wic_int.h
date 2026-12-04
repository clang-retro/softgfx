/* wic_int.h - the internal interface of the softgfx WIC.
 *
 * The parts:
 * - wicformat.c: the pixel formats and the conversion of rows.
 * - wicsource.c: bitmaps, bitmap locks, decoded frames, the format
 *   converter, the scaler, the clipper and the flip rotator.
 * - wicdecode.c: the decoder object.
 * - wicbmp.c: the BMP decoder.
 * - wicpng.c, inflate.c: the PNG decoder and the zlib decoder.
 * - wicfactory.c: the imaging factory, palettes and streams.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_WIC_INT_H
#define SGFX_WIC_INT_H

#ifndef COBJMACROS
#define COBJMACROS
#endif
#include <stddef.h>
#include <stdint.h>

#include "../../include/wincodec.h"
#include "../d2d/d2d_int.h"

/* The kinds of pixel formats. */
enum {
  WF_INDEXED, /* 1, 2, 4 or 8 bits for each pixel: an index in a palette */
  WF_GRAY,    /* 1, 2, 4 or 8 bits of gray */
  WF_GRAY16,
  WF_BGR555,
  WF_BGR565,
  WF_BGRA5551,
  WF_BGR24,
  WF_RGB24,
  WF_BGR32,  /* blue, green, red, not used */
  WF_BGRA32, /* blue, green, red, alpha */
  WF_PBGRA32,
  WF_RGB32,
  WF_RGBA32,
  WF_PRGBA32,
  WF_RGB48,
  WF_BGR48,
  WF_RGBA64,
  WF_PRGBA64,
  WF_BGRA64,
  WF_PBGRA64,
  WF_A8
};

/* A pixel format that softgfx knows. */
typedef struct wic_format {
  const GUID *guid;
  UINT bpp;
  int kind;
} wic_format;

/* Gives the pixel format of a GUID, or NULL. */
const wic_format *wic_format_of(const GUID *g);
/* Gives 1 when two GUIDs are the same. */
int wic_guid_eq(const GUID *a, const GUID *b);
/* Gives the number of bytes of a row of n pixels. */
UINT wic_row_bytes(const wic_format *f, UINT n);
/* Changes n pixels of a row, from pixel x0 of src, to straight blue,
 * green, red and alpha bytes (4 bytes for each pixel). pal has npal
 * colors (0xAARRGGBB) for the indexed formats. */
void wic_row_to_bgra(const wic_format *f, const uint8_t *src, UINT x0, UINT n, const WICColor *pal, UINT npal,
                     uint8_t *dst);
/* Gives 1 when wic_row_from_bgra can write a format. */
int wic_can_write(const wic_format *f);
/* Changes n straight BGRA pixels to a format. */
void wic_row_from_bgra(const wic_format *f, const uint8_t *bgra, UINT n, uint8_t *dst);
/* Copies the rectangle r of pixels (bpp bits each) from rows of
 * stride bytes to rows of dstride bytes. r.X can be at any pixel. */
void wic_copy_rect(const uint8_t *px, UINT stride, UINT bpp, const WICRect *r, UINT dstride, uint8_t *dst);

/* A decoded image or the pixels of a bitmap. */
typedef struct wic_image {
  UINT w, h;
  const GUID *fmt;
  UINT bpp;
  uint8_t *px;
  UINT stride;
  WICColor pal[256];
  UINT npal;
  double dpix, dpiy;
} wic_image;

/* Allocates the pixels of an image (with zeros). Rows have a multiple
 * of 4 bytes. */
HRESULT wic_image_alloc(wic_image *img, UINT w, UINT h, const GUID *fmt);

/* Decoders. Each gives the image in a format of its choice. */

/* Gives 1 when the data starts like a BMP file. */
int wic_is_bmp(const uint8_t *d, size_t n);
/* Gives 1 when the data starts like a PNG file. */
int wic_is_png(const uint8_t *d, size_t n);
/* Decodes a BMP file. */
HRESULT wic_decode_bmp(const uint8_t *d, size_t n, wic_image *img);
/* Decodes a PNG file. */
HRESULT wic_decode_png(const uint8_t *d, size_t n, wic_image *img);
/* Decodes a zlib stream into dst (cap bytes). Gives 1 when the stream
 * is correct, and its size in *out. */
int wic_inflate(const uint8_t *src, size_t n, uint8_t *dst, size_t cap, size_t *out);

/* Objects. */

/* Makes a bitmap that owns its pixels. It takes the pixels of img. */
HRESULT wic_bitmap_create(wic_image *img, IWICBitmap **out);
/* Makes a decoded frame that shows the image of an owner (the decoder,
 * which keeps the image). The frame keeps a reference to the owner. */
HRESULT wic_frame_create(const wic_image *img, IUnknown *owner, IWICBitmapFrameDecode **out);
/* Makes a format converter, a scaler, a clipper or a flip rotator. */
HRESULT wic_converter_create(IWICFormatConverter **out);
HRESULT wic_scaler_create(IWICBitmapScaler **out);
HRESULT wic_clipper_create(IWICBitmapClipper **out);
HRESULT wic_flip_create(IWICBitmapFlipRotator **out);
/* Makes a decoder. container is NULL for a decoder of any format, or
 * the container format of the decoder. */
HRESULT wic_decoder_create(const GUID *container, IWICBitmapDecoder **out);
/* Makes a palette. */
HRESULT wic_palette_create(IWICPalette **out);
/* Makes a stream. */
HRESULT wic_stream_create(IWICStream **out);
/* Reads the colors of any palette (at most 256). Gives the count. */
UINT wic_palette_colors(IWICPalette *p, WICColor *out);
/* Sets a palette of softgfx or of another WIC to colors. */
HRESULT wic_palette_set(IWICPalette *p, const WICColor *c, UINT n);
/* Reads all the bytes from the current position of a stream to its
 * end. Free the result with free. */
HRESULT wic_read_stream(IStream *s, uint8_t **data, size_t *size);
/* Gives the colors of the palette of a source, or 0 colors. */
UINT wic_source_palette(IWICBitmapSource *s, WICColor *out);

/* The largest width and height of an image. */
#define WIC_MAX_SIZE 32768u
/* The largest number of bytes of an image. */
#define WIC_MAX_BYTES 0x40000000u

/* Paths: dw_path_from_wide of softgfx DirectWrite (dwfont.c). */
char *dw_path_from_wide(const WCHAR *s);

#endif /* SGFX_WIC_INT_H */
