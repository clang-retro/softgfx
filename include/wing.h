/* wing.h - WinG 1.0: device-independent bitmaps for games.
 *
 * Written for clang-retro softgfx from the published WinG API. A WinG DC
 * holds a WinG bitmap: a DIB that the program writes directly through
 * the pointer of WinGGetDIBPointer. WinGBitBlt and WinGStretchBlt copy
 * the bitmap to a window DC.
 *
 * softgfx implements WinG on all its platforms. On Windows 3.x it does
 * not need WING.DLL. On the other systems, the DCs, bitmaps and palettes
 * are those of the GDI subset in sgfx_win.h.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _INC_WING
#define _INC_WING

#include "sgfx_win.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The dither patterns of WinGCreateHalftoneBrush. */
typedef enum WING_DITHER_TYPE {
  WING_DISPERSED_4x4,
  WING_DISPERSED_8x8,
  WING_CLUSTERED_4x4
} WING_DITHER_TYPE;

/* Makes a WinG DC. Select a WinG bitmap into it with SelectObject.
 * Destroy it with DeleteDC. */
HDC WINAPI WinGCreateDC(void);

/* Fills the header of pFormat with the DIB format that is fastest on
 * this display: 8 bits for each pixel, top-down (biHeight is -1). Gives
 * TRUE on success. */
BOOL WINAPI WinGRecommendDIBFormat(BITMAPINFO FAR *pFormat);

/* Makes a WinG bitmap in the format of pHeader and its color table.
 * biBitCount can be 8, 16, 24 or 32. A negative biHeight makes a
 * top-down bitmap. Puts the address of the pixels in *ppBits when
 * ppBits is not NULL. Gives NULL on failure. */
HBITMAP WINAPI WinGCreateBitmap(HDC hdc, BITMAPINFO const FAR *pHeader, void FAR *FAR *ppBits);

/* Gives the address of the pixels of a WinG bitmap. Copies the header
 * and the color table to pHeader when it is not NULL. */
void FAR *WINAPI WinGGetDIBPointer(HBITMAP hbm, BITMAPINFO FAR *pHeader);

/* Copies count entries of the color table of the bitmap in hdc,
 * starting at entry start, to pColors. Gives the number of entries. */
UINT WINAPI WinGGetDIBColorTable(HDC hdc, UINT start, UINT count, RGBQUAD FAR *pColors);

/* Changes count entries of the color table of the bitmap in hdc,
 * starting at entry start. Gives the number of entries. */
UINT WINAPI WinGSetDIBColorTable(HDC hdc, UINT start, UINT count, RGBQUAD const FAR *pColors);

/* Makes the halftone palette: the 20 static colors, a 6 x 6 x 6 color
 * cube and a gray ramp. Destroy it with DeleteObject. */
HPALETTE WINAPI WinGCreateHalftonePalette(void);

/* Makes an 8 x 8 pattern brush that dithers color with the colors of
 * the halftone palette. Destroy it with DeleteObject. */
HBRUSH WINAPI WinGCreateHalftoneBrush(HDC hdc, COLORREF color, WING_DITHER_TYPE type);

/* Copies a rectangle of the bitmap in hdcSrc to hdcDst without a change
 * of size. Gives TRUE on success. */
BOOL WINAPI WinGBitBlt(HDC hdcDst, int xDst, int yDst, int width, int height, HDC hdcSrc, int xSrc,
                       int ySrc);

/* Copies a rectangle of the bitmap in hdcSrc to a rectangle of a
 * different size in hdcDst. Gives TRUE on success. */
BOOL WINAPI WinGStretchBlt(HDC hdcDst, int xDst, int yDst, int wDst, int hDst, HDC hdcSrc, int xSrc,
                           int ySrc, int wSrc, int hSrc);

#ifdef __cplusplus
}
#endif

#endif /* _INC_WING */
