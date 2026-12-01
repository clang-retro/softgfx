/* wing_gdi.c - the GDI layer of WinG on Windows (Win16 and Win32).
 *
 * The DCs, palettes and brushes are real GDI objects. A WinG bitmap
 * handle is a real 1 x 1 monochrome bitmap, so that SelectObject and
 * DeleteObject of GDI accept it. A table connects each handle to the
 * DIB of softgfx. GDI does not tell softgfx when a program deletes a
 * handle: each new bitmap first frees the DIBs of the handles that are
 * not valid any more.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "wing_int.h"

#ifndef SGFX_WINDOWS
#error "wing_gdi.c is for Windows; use minigdi.c on the other systems"
#endif

#define MAX_DIBS 64

/* A handle and its DIB. */
typedef struct dib_entry {
  HBITMAP hbm;
  sgfx_dib *dib;
} dib_entry;

static dib_entry dibs[MAX_DIBS];
static HBITMAP probe; /* a bitmap to find the bitmap of a DC */

/* Gives 1 when hbm is a valid bitmap handle. */
static int valid_bitmap(HBITMAP hbm) {
  BITMAP bm;
  return GetObject(hbm, sizeof(bm), &bm) != 0;
}

/* Frees the DIBs of the handles that the program deleted. */
static void collect(void) {
  int i;
  for (i = 0; i < MAX_DIBS; i++)
    if (dibs[i].hbm && !valid_bitmap(dibs[i].hbm)) {
      sgfx_dib_free(dibs[i].dib);
      dibs[i].hbm = 0;
      dibs[i].dib = NULL;
    }
}

/* Makes a memory DC. */
HDC sgfx_gdi_new_dc(void) {
  return CreateCompatibleDC(0);
}

/* Gives the WinG bitmap of a handle, or NULL. */
sgfx_dib *sgfx_gdi_bitmap_dib(HBITMAP hbm) {
  int i;
  if (!hbm)
    return NULL;
  for (i = 0; i < MAX_DIBS; i++)
    if (dibs[i].hbm == hbm)
      return dibs[i].dib;
  return NULL;
}

/* Gives the WinG bitmap that hdc holds, or NULL. GDI has no function
 * that gives the bitmap of a DC on Windows 3.x, so this selects a probe
 * bitmap and then the old bitmap again. */
sgfx_dib *sgfx_gdi_dc_dib(HDC hdc) {
  HBITMAP cur;
  if (!hdc)
    return NULL;
  if (!probe)
    probe = CreateBitmap(1, 1, 1, 1, NULL);
  if (!probe)
    return NULL;
  cur = (HBITMAP)SelectObject(hdc, probe);
  if (!cur)
    return NULL;
  SelectObject(hdc, cur);
  return sgfx_gdi_bitmap_dib(cur);
}

/* Makes a bitmap handle that owns dib. */
HBITMAP sgfx_gdi_new_bitmap(sgfx_dib *dib) {
  HBITMAP hbm;
  int i;
  collect();
  for (i = 0; i < MAX_DIBS; i++)
    if (!dibs[i].hbm)
      break;
  if (i == MAX_DIBS)
    return 0;
  hbm = CreateBitmap(1, 1, 1, 1, NULL);
  if (!hbm)
    return 0;
  dibs[i].hbm = hbm;
  dibs[i].dib = dib;
  return hbm;
}

/* Makes a palette of n entries. */
HPALETTE sgfx_gdi_new_palette(const sgfx_rgb *pal, int n) {
  LOGPALETTE *lp = (LOGPALETTE *)malloc(sizeof(LOGPALETTE) + (size_t)n * sizeof(PALETTEENTRY));
  PALETTEENTRY *e;
  HPALETTE hp;
  int i;
  if (!lp)
    return 0;
  lp->palVersion = 0x300;
  lp->palNumEntries = (WORD)n;
  e = lp->palPalEntry;
  for (i = 0; i < n; i++) {
    e[i].peRed = pal[i].r;
    e[i].peGreen = pal[i].g;
    e[i].peBlue = pal[i].b;
    e[i].peFlags = 0;
  }
  hp = CreatePalette(lp);
  free(lp);
  return hp;
}

/* Makes an 8 x 8 pattern brush from a packed DIB with 8 bits. */
HBRUSH sgfx_gdi_new_pattern_brush(const uint8_t *idx, const sgfx_rgb *pal) {
  HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD) + 64);
  BITMAPINFO FAR *bi;
  uint8_t FAR *px;
  HBRUSH br;
  int i;
  if (!mem)
    return 0;
  bi = (BITMAPINFO FAR *)GlobalLock(mem);
  memset(&bi->bmiHeader, 0, sizeof(BITMAPINFOHEADER));
  bi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi->bmiHeader.biWidth = 8;
  bi->bmiHeader.biHeight = 8; /* bottom-up */
  bi->bmiHeader.biPlanes = 1;
  bi->bmiHeader.biBitCount = 8;
  bi->bmiHeader.biCompression = BI_RGB;
  for (i = 0; i < 256; i++) {
    bi->bmiColors[i].rgbRed = pal[i].r;
    bi->bmiColors[i].rgbGreen = pal[i].g;
    bi->bmiColors[i].rgbBlue = pal[i].b;
    bi->bmiColors[i].rgbReserved = 0;
  }
  px = (uint8_t FAR *)&bi->bmiColors[256];
  for (i = 0; i < 64; i++)
    px[(7 - i / 8) * 8 + i % 8] = idx[i];
  GlobalUnlock(mem);
  br = CreateDIBPatternBrush(mem, DIB_RGB_COLORS);
  /* GDI makes a copy of the DIB for the brush. */
  GlobalFree(mem);
  return br;
}

/* Shows a rectangle of a bitmap in a DC with StretchDIBits. */
int sgfx_gdi_present(HDC hdc, const sgfx_bits *src, const sgfx_irect *sr, const sgfx_irect *dr) {
  return sgfx_gdi_present_dc(hdc, src, sr, dr);
}
