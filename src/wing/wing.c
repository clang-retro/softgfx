/* wing.c - WinG 1.0 on the GDI layer of softgfx.
 *
 * The functions of wing.h. The pixels of a WinG bitmap are in memory
 * that the program writes directly. WinGBitBlt and WinGStretchBlt copy
 * them to a window with the display back end, or to an other WinG
 * bitmap with the blits of the core.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "wing_int.h"

/* Frees a WinG bitmap and its pixels. */
void sgfx_dib_free(sgfx_dib *dib) {
  if (!dib)
    return;
  sgfx_big_free(dib->mem);
  free(dib);
}

/* Makes a WinG DC. */
HDC WINAPI WinGCreateDC(void) {
  return sgfx_gdi_new_dc();
}

/* Fills the header of pFormat with the recommended format: 8 bits for
 * each pixel and top-down rows. */
BOOL WINAPI WinGRecommendDIBFormat(BITMAPINFO FAR *pFormat) {
  if (!pFormat)
    return FALSE;
  memset(&pFormat->bmiHeader, 0, sizeof(BITMAPINFOHEADER));
  pFormat->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  pFormat->bmiHeader.biWidth = 1;
  pFormat->bmiHeader.biHeight = -1;
  pFormat->bmiHeader.biPlanes = 1;
  pFormat->bmiHeader.biBitCount = 8;
  pFormat->bmiHeader.biCompression = BI_RGB;
  return TRUE;
}

/* Sets the format f of a DIB from its header and its masks. Gives 0 when
 * softgfx does not support the format. */
static int dib_format(sgfx_format *f, BITMAPINFO const FAR *bi) {
  const BITMAPINFOHEADER FAR *h = &bi->bmiHeader;
  int bpp = h->biBitCount;
  if (h->biPlanes != 1 || (bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32))
    return 0;
  sgfx_format_default(f, bpp);
  if (h->biCompression == BI_BITFIELDS && (bpp == 16 || bpp == 32)) {
    const DWORD FAR *m = (const DWORD FAR *)bi->bmiColors;
    f->rmask = m[0];
    f->gmask = m[1];
    f->bmask = m[2];
    return 1;
  }
  if (h->biCompression != BI_RGB)
    return 0;
  if (bpp == 16) {
    /* A 16-bit DIB with BI_RGB has 5 bits for each color. */
    f->rmask = 0x7C00;
    f->gmask = 0x03E0;
    f->bmask = 0x001F;
  }
  return 1;
}

/* Makes a WinG bitmap in the format of pHeader. */
HBITMAP WINAPI WinGCreateBitmap(HDC hdc, BITMAPINFO const FAR *pHeader, void FAR *FAR *ppBits) {
  const BITMAPINFOHEADER FAR *h;
  sgfx_dib *dib;
  sgfx_format f;
  long width, height, pitch, size;
  HBITMAP hbm;
  int i;
  (void)hdc;
  if (ppBits)
    *ppBits = NULL;
  if (!pHeader)
    return 0;
  h = &pHeader->bmiHeader;
  if (!dib_format(&f, pHeader))
    return 0;
  width = h->biWidth;
  height = h->biHeight < 0 ? -h->biHeight : h->biHeight;
  if (width <= 0 || height <= 0 || width > 32767 || height > 32767)
    return 0;
  pitch = ((width * f.bpp + 31) / 32) * 4;
  size = pitch * height;
  if (size > SGFX_MAX_BITMAP || size / height != pitch)
    return 0;
  dib = (sgfx_dib *)calloc(1, sizeof(*dib));
  if (!dib)
    return 0;
  dib->mem = sgfx_big_alloc(size);
  if (!dib->mem) {
    free(dib);
    return 0;
  }
  dib->header = *h;
  dib->header.biSizeImage = (DWORD)size;
  dib->bits.fmt = f;
  dib->bits.width = (int)width;
  dib->bits.height = (int)height;
  if (h->biHeight < 0) {
    dib->bits.bits = (uint8_t *)dib->mem;
    dib->bits.pitch = pitch;
  } else {
    dib->bits.bits = (uint8_t *)dib->mem + (height - 1) * pitch;
    dib->bits.pitch = -pitch;
  }
  if (f.bpp == 8) {
    int n = h->biClrUsed && h->biClrUsed < 256 ? (int)h->biClrUsed : 256;
    for (i = 0; i < n; i++) {
      dib->pal[i].r = pHeader->bmiColors[i].rgbRed;
      dib->pal[i].g = pHeader->bmiColors[i].rgbGreen;
      dib->pal[i].b = pHeader->bmiColors[i].rgbBlue;
    }
    dib->header.biClrUsed = 256;
  }
  dib->bits.pal = dib->pal;
  hbm = sgfx_gdi_new_bitmap(dib);
  if (!hbm) {
    sgfx_dib_free(dib);
    return 0;
  }
  if (ppBits)
    *ppBits = dib->mem;
  return hbm;
}

/* Gives the address of the pixels of a WinG bitmap, and copies its
 * header and color table to pHeader. */
void FAR *WINAPI WinGGetDIBPointer(HBITMAP hbm, BITMAPINFO FAR *pHeader) {
  sgfx_dib *dib = sgfx_gdi_bitmap_dib(hbm);
  int i;
  if (!dib)
    return NULL;
  if (pHeader) {
    pHeader->bmiHeader = dib->header;
    if (dib->bits.fmt.bpp == 8) {
      for (i = 0; i < 256; i++) {
        pHeader->bmiColors[i].rgbRed = dib->pal[i].r;
        pHeader->bmiColors[i].rgbGreen = dib->pal[i].g;
        pHeader->bmiColors[i].rgbBlue = dib->pal[i].b;
        pHeader->bmiColors[i].rgbReserved = 0;
      }
    } else if (dib->header.biCompression == BI_BITFIELDS) {
      DWORD FAR *m = (DWORD FAR *)pHeader->bmiColors;
      m[0] = dib->bits.fmt.rmask;
      m[1] = dib->bits.fmt.gmask;
      m[2] = dib->bits.fmt.bmask;
    }
  }
  return dib->mem;
}

/* Copies entries of the color table of the bitmap in hdc to pColors. */
UINT WINAPI WinGGetDIBColorTable(HDC hdc, UINT start, UINT count, RGBQUAD FAR *pColors) {
  sgfx_dib *dib = sgfx_gdi_dc_dib(hdc);
  UINT i;
  if (!dib || dib->bits.fmt.bpp != 8 || !pColors || start >= 256)
    return 0;
  if (count > 256 - start)
    count = 256 - start;
  for (i = 0; i < count; i++) {
    pColors[i].rgbRed = dib->pal[start + i].r;
    pColors[i].rgbGreen = dib->pal[start + i].g;
    pColors[i].rgbBlue = dib->pal[start + i].b;
    pColors[i].rgbReserved = 0;
  }
  return count;
}

/* Changes entries of the color table of the bitmap in hdc. */
UINT WINAPI WinGSetDIBColorTable(HDC hdc, UINT start, UINT count, RGBQUAD const FAR *pColors) {
  sgfx_dib *dib = sgfx_gdi_dc_dib(hdc);
  UINT i;
  if (!dib || dib->bits.fmt.bpp != 8 || !pColors || start >= 256)
    return 0;
  if (count > 256 - start)
    count = 256 - start;
  for (i = 0; i < count; i++) {
    dib->pal[start + i].r = pColors[i].rgbRed;
    dib->pal[start + i].g = pColors[i].rgbGreen;
    dib->pal[start + i].b = pColors[i].rgbBlue;
  }
  return count;
}

/* Makes the halftone palette. */
HPALETTE WINAPI WinGCreateHalftonePalette(void) {
  sgfx_rgb pal[256];
  sgfx_halftone_palette(pal);
  return sgfx_gdi_new_palette(pal, 256);
}

/* Makes an 8 x 8 brush that dithers color with the halftone palette. */
HBRUSH WINAPI WinGCreateHalftoneBrush(HDC hdc, COLORREF color, WING_DITHER_TYPE type) {
  sgfx_rgb pal[256];
  uint8_t idx[64];
  int x, y;
  (void)hdc;
  sgfx_halftone_palette(pal);
  for (y = 0; y < 8; y++)
    for (x = 0; x < 8; x++)
      idx[y * 8 + x] = (uint8_t)sgfx_halftone_index(GetRValue(color), GetGValue(color),
                                                    GetBValue(color),
                                                    sgfx_dither_level((int)type, x, y));
  return sgfx_gdi_new_pattern_brush(idx, pal);
}

/* Copies a rectangle of the bitmap in hdcSrc to hdcDst without a change
 * of size. */
BOOL WINAPI WinGBitBlt(HDC hdcDst, int xDst, int yDst, int width, int height, HDC hdcSrc, int xSrc,
                       int ySrc) {
  return WinGStretchBlt(hdcDst, xDst, yDst, width, height, hdcSrc, xSrc, ySrc, width, height);
}

/* Copies between two WinG bitmaps of different formats, pixel by pixel
 * through RGB. */
static void convert_blt(const sgfx_bits *dst, const sgfx_irect *dr, const sgfx_bits *src,
                        const sgfx_irect *sr) {
  int x, y;
  for (y = 0; y < dr->h; y++) {
    int sy = sr->y + (int)((long)y * sr->h / dr->h);
    if (dr->y + y < 0 || dr->y + y >= dst->height)
      continue;
    for (x = 0; x < dr->w; x++) {
      int sx = sr->x + (int)((long)x * sr->w / dr->w);
      uint32_t rgb;
      if (dr->x + x < 0 || dr->x + x >= dst->width)
        continue;
      rgb = sgfx_pixel_to_rgb(&src->fmt, src->pal, sgfx_get_pixel(src, sx, sy));
      sgfx_put_pixel(dst, dr->x + x, dr->y + y, sgfx_rgb_to_pixel(&dst->fmt, dst->pal, rgb));
    }
  }
}

/* Copies a rectangle of the bitmap in hdcSrc to a rectangle of a
 * different size in hdcDst. */
BOOL WINAPI WinGStretchBlt(HDC hdcDst, int xDst, int yDst, int wDst, int hDst, HDC hdcSrc, int xSrc,
                           int ySrc, int wSrc, int hSrc) {
  sgfx_dib *src = sgfx_gdi_dc_dib(hdcSrc), *dst;
  sgfx_irect sr, dr;
  if (!src || wDst <= 0 || hDst <= 0 || wSrc <= 0 || hSrc <= 0)
    return FALSE;
  sr.x = xSrc;
  sr.y = ySrc;
  sr.w = wSrc;
  sr.h = hSrc;
  dr.x = xDst;
  dr.y = yDst;
  dr.w = wDst;
  dr.h = hDst;
  /* The source rectangle must be in the bitmap. */
  if (sr.x < 0 || sr.y < 0 || sr.x + sr.w > src->bits.width || sr.y + sr.h > src->bits.height)
    return FALSE;
  dst = sgfx_gdi_dc_dib(hdcDst);
  if (!dst)
    return sgfx_gdi_present(hdcDst, &src->bits, &sr, &dr) ? TRUE : FALSE;
  if (!sgfx_format_equal(&dst->bits.fmt, &src->bits.fmt))
    convert_blt(&dst->bits, &dr, &src->bits, &sr);
  else if (wDst == wSrc && hDst == hSrc)
    sgfx_copy(&dst->bits, dr.x, dr.y, &src->bits, &sr, 0, 0, 0);
  else
    sgfx_stretch(&dst->bits, &dr, &src->bits, &sr, 0, 0, 0, 0);
  return TRUE;
}
