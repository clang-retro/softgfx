/* bitsdc.c - GDI device contexts on bitmaps of softgfx, for GetDC of
 * the DirectDraw and Direct3D 9 surfaces.
 *
 * On Win32, a DC selects a DIB section that holds a copy of the
 * bitmap. The copy goes back to the bitmap when the DC is closed. Win16
 * has no DIB sections, and the other systems have no GDI: there, no DC
 * is available.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../sgfx_int.h"

#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)

struct sgfx_bits_dc {
  HDC hdc;
  HBITMAP dib, old;
  uint8_t *pixels; /* the pixels of the DIB section, top row first */
  long pitch;      /* the bytes of a row of the DIB section */
};

/* Gives 1 when GDI can show the format f: 16 bits (5-6-5 or 5-5-5),
 * 24 bits or 32 bits (8-8-8 RGB). */
static int dc_format_ok(const sgfx_format *f) {
  if (f->bpp == 16)
    return f->bmask == 0x1F && (f->gmask == 0x7E0 || f->gmask == 0x3E0);
  return (f->bpp == 24 || f->bpp == 32) && f->rmask == 0xFF0000 && f->gmask == 0xFF00 &&
         f->bmask == 0xFF;
}

/* Copies the rows of b to the DIB of dc (to_dib 1) or back (to_dib 0). */
static void copy_rows(sgfx_bits_dc *dc, const sgfx_bits *b, int to_dib) {
  size_t n = (size_t)b->width * (size_t)sgfx_bytes_pp(&b->fmt);
  int y;
  for (y = 0; y < b->height; y++) {
    uint8_t *d = dc->pixels + (long)y * dc->pitch, *s = b->bits + (long)y * b->pitch;
    if (to_dib)
      memcpy(d, s, n);
    else
      memcpy(s, d, n);
  }
}

sgfx_bits_dc *sgfx_bits_dc_open(const sgfx_bits *b, void **hdc) {
  struct {
    BITMAPINFOHEADER h;
    DWORD masks[3];
  } bmi;
  sgfx_bits_dc *dc;
  void *pixels = NULL;
  if (!b || !hdc || !dc_format_ok(&b->fmt))
    return NULL;
  dc = (sgfx_bits_dc *)calloc(1, sizeof(*dc));
  if (!dc)
    return NULL;
  memset(&bmi, 0, sizeof(bmi));
  bmi.h.biSize = sizeof(bmi.h);
  bmi.h.biWidth = b->width;
  bmi.h.biHeight = -b->height; /* top row first */
  bmi.h.biPlanes = 1;
  bmi.h.biBitCount = (WORD)b->fmt.bpp;
  bmi.h.biCompression = b->fmt.bpp == 16 ? BI_BITFIELDS : BI_RGB;
  bmi.masks[0] = b->fmt.rmask;
  bmi.masks[1] = b->fmt.gmask;
  bmi.masks[2] = b->fmt.bmask;
  dc->hdc = CreateCompatibleDC(NULL);
  if (dc->hdc)
    dc->dib = CreateDIBSection(dc->hdc, (BITMAPINFO *)&bmi, DIB_RGB_COLORS, &pixels, NULL, 0);
  if (!dc->dib || !pixels) {
    if (dc->hdc)
      DeleteDC(dc->hdc);
    free(dc);
    return NULL;
  }
  dc->pixels = (uint8_t *)pixels;
  dc->pitch = (((long)b->width * b->fmt.bpp + 31) / 32) * 4;
  copy_rows(dc, b, 1);
  dc->old = (HBITMAP)SelectObject(dc->hdc, dc->dib);
  *hdc = (void *)dc->hdc;
  return dc;
}

void sgfx_bits_dc_close(sgfx_bits_dc *dc, const sgfx_bits *b) {
  if (!dc)
    return;
  GdiFlush();
  if (b)
    copy_rows(dc, b, 0);
  SelectObject(dc->hdc, dc->old);
  DeleteObject(dc->dib);
  DeleteDC(dc->hdc);
  free(dc);
}

#else

sgfx_bits_dc *sgfx_bits_dc_open(const sgfx_bits *b, void **hdc) {
  (void)b;
  if (hdc)
    *hdc = NULL;
  return NULL;
}

void sgfx_bits_dc_close(sgfx_bits_dc *dc, const sgfx_bits *b) {
  (void)dc;
  (void)b;
}

#endif
