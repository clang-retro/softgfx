/* wingdemo.c - a WinG example for all the platforms of softgfx.
 *
 * It makes a WinG DC and a top-down 8-bit WinG bitmap with the halftone
 * palette, draws moving color bars in the bitmap through its pointer,
 * and copies the bitmap to the window with WinGStretchBlt (2 x). Push
 * Esc to stop.
 *
 *   wingdemo [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "wingdemo: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <softgfx.h>
#include <wing.h>

#define W 160
#define H 100

/* A BITMAPINFO with 256 colors. */
static struct {
  BITMAPINFOHEADER h;
  RGBQUAD colors[256];
} info;

/* Runs the example. */
int main(int argc, char **argv) {
  HWND hwnd;
  HDC wdc, hdc;
  HBITMAP bmp, old;
  HPALETTE hpal;
  static PALETTEENTRY pe[256]; /* static: the Win16 stack is small */
  static RGBQUAD check[256];
  unsigned char *bits;
  long pitch;
  unsigned long last;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, x, y, i;

  hwnd = SgfxCreateWindow("softgfx WinG demo", W * 2, H * 2);
  if (!hwnd) {
    printf("wingdemo: no window\n");
    return 1;
  }
  wdc = WinGCreateDC();
  if (!wdc || !WinGRecommendDIBFormat((BITMAPINFO *)&info)) {
    printf("wingdemo: WinGCreateDC failed\n");
    return 1;
  }
  info.h.biWidth = W;
  info.h.biHeight = info.h.biHeight < 0 ? -H : H; /* the recommended orientation */
  /* The color table is the halftone palette. */
  hpal = WinGCreateHalftonePalette();
  if (!hpal || GetPaletteEntries(hpal, 0, 256, pe) != 256) {
    printf("wingdemo: no halftone palette\n");
    return 1;
  }
  for (i = 0; i < 256; i++) {
    info.colors[i].rgbRed = pe[i].peRed;
    info.colors[i].rgbGreen = pe[i].peGreen;
    info.colors[i].rgbBlue = pe[i].peBlue;
    info.colors[i].rgbReserved = 0;
  }
  bmp = WinGCreateBitmap(wdc, (BITMAPINFO *)&info, (void **)&bits);
  if (!bmp) {
    printf("wingdemo: WinGCreateBitmap failed\n");
    return 1;
  }
  old = (HBITMAP)SelectObject(wdc, bmp);
  /* The color table of the bitmap must be the halftone palette. */
  if (WinGGetDIBColorTable(wdc, 0, 256, check) != 256) {
    printf("wingdemo: no color table\n");
    return 1;
  }
  for (i = 0; i < 256; i++)
    if (check[i].rgbRed != pe[i].peRed || check[i].rgbGreen != pe[i].peGreen ||
        check[i].rgbBlue != pe[i].peBlue) {
      printf("wingdemo: color %d is %d %d %d, not %d %d %d\n", i, check[i].rgbRed,
             check[i].rgbGreen, check[i].rgbBlue, pe[i].peRed, pe[i].peGreen, pe[i].peBlue);
      return 1;
    }
  pitch = (W + 3) & ~3L;

  last = SgfxTicks();
  for (t = 0; !frames || t < frames; t++) {
    if (!SgfxPumpEvents(hwnd) || SgfxReadKey(hwnd) == SGFX_KEY_ESCAPE)
      break;
    /* At most about 60 frames for each second. */
    while (SgfxTicks() - last < 16)
      ;
    last = SgfxTicks();
    for (y = 0; y < H; y++) {
      /* Row y of the picture: in a bottom-up bitmap it is at H-1-y. */
      unsigned char *row = bits + (info.h.biHeight < 0 ? y : H - 1 - y) * pitch;
      for (x = 0; x < W; x++) {
        int r = ((x + t) / 27) % 6, g = ((y + t / 2) / 17) % 6, b = ((x + y) / 45) % 6;
        row[x] = (unsigned char)(10 + r * 36 + g * 6 + b);
      }
    }
    hdc = GetDC(hwnd);
    WinGStretchBlt(hdc, 0, 0, W * 2, H * 2, wdc, 0, 0, W, H);
    ReleaseDC(hwnd, hdc);
  }

  SelectObject(wdc, old);
  DeleteObject(bmp);
  DeleteObject(hpal);
  DeleteDC(wdc);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("wingdemo: %d frames\n", t);
  return 0;
}
