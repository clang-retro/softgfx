/* wing_int.h - the internal interface between WinG and the GDI layer.
 *
 * WinG (wing.c) is the same on all systems. The GDI layer gives it the
 * DCs, the bitmap handles, the palettes and the brushes: minigdi.c on
 * the systems without GDI, wing_gdi.c on Windows.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_WING_INT_H
#define SGFX_WING_INT_H

#include "../../include/wing.h"
#include "../sgfx_int.h"

/* A WinG bitmap: a DIB in memory. bits is a top-down view of it: for a
 * bottom-up DIB, bits.bits is the last row in memory and bits.pitch is
 * negative. */
typedef struct sgfx_dib {
  sgfx_bits bits;
  void *mem;
  BITMAPINFOHEADER header;
  sgfx_rgb pal[256];
} sgfx_dib;

/* Makes a memory DC. Gives 0 on failure. */
HDC sgfx_gdi_new_dc(void);

/* Gives the WinG bitmap that hdc holds, or NULL. */
sgfx_dib *sgfx_gdi_dc_dib(HDC hdc);

/* Makes a bitmap handle for dib. The handle owns dib: DeleteObject frees
 * it. Gives 0 on failure (then the caller frees dib). */
HBITMAP sgfx_gdi_new_bitmap(sgfx_dib *dib);

/* Gives the WinG bitmap of a handle, or NULL. */
sgfx_dib *sgfx_gdi_bitmap_dib(HBITMAP hbm);

/* Makes a palette of n entries. */
HPALETTE sgfx_gdi_new_palette(const sgfx_rgb *pal, int n);

/* Makes an 8 x 8 pattern brush. idx has the 64 palette indices of the
 * pattern, row by row from the top. */
HBRUSH sgfx_gdi_new_pattern_brush(const uint8_t *idx, const sgfx_rgb *pal);

/* Shows the rectangle sr of src in the rectangle dr of the DC hdc, which
 * is not a WinG DC (for example, the DC of a window). Gives 1 on
 * success. */
int sgfx_gdi_present(HDC hdc, const sgfx_bits *src, const sgfx_irect *sr, const sgfx_irect *dr);

/* Frees a WinG bitmap and its pixels. */
void sgfx_dib_free(sgfx_dib *dib);

#endif
