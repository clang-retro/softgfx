/* wing_test.c - tests of softgfx WinG with the memory back end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include <softgfx.h>
#include <wing.h>

#include "harness.h"

/* Gives the pixel (x, y) of the frame of the window. */
static uint32_t frame_pixel(HWND hwnd, int x, int y) {
  const uint32_t *px;
  int w, h;
  if (!SgfxGetFrame(hwnd, &px, &w, &h) || x >= w || y >= h)
    return 0xDEADBEEF;
  return px[(long)y * w + x];
}

/* A BITMAPINFO with 256 colors. */
typedef struct {
  BITMAPINFOHEADER h;
  RGBQUAD colors[256];
} info256;

/* Tests top-down and bottom-up 8-bit WinG bitmaps. */
static void test_8bit(HWND hwnd) {
  info256 bi;
  HDC wdc = WinGCreateDC(), hdc;
  HBITMAP bmp, old;
  RGBQUAD q[2];
  unsigned char *bits = NULL;
  CHECK(wdc != NULL);
  memset(&bi, 0, sizeof(bi));
  CHECK(WinGRecommendDIBFormat((BITMAPINFO *)&bi));
  CHECK(bi.h.biBitCount == 8 && bi.h.biHeight == -1);
  bi.h.biWidth = 10; /* the pitch is 12 */
  bi.h.biHeight = -4;
  bi.colors[1].rgbRed = 255;
  bi.colors[2].rgbBlue = 255;
  bmp = WinGCreateBitmap(wdc, (BITMAPINFO *)&bi, (void **)&bits);
  CHECK(bmp != NULL && bits != NULL);
  CHECK(WinGGetDIBPointer(bmp, NULL) == bits);
  old = (HBITMAP)SelectObject(wdc, bmp);
  bits[0] = 1;          /* top-left: red */
  bits[3 * 12 + 9] = 2; /* bottom-right: blue */
  hdc = GetDC(hwnd);
  CHECK(WinGBitBlt(hdc, 0, 0, 10, 4, wdc, 0, 0));
  CHECK(frame_pixel(hwnd, 0, 0) == 0xFF0000);
  CHECK(frame_pixel(hwnd, 9, 3) == 0x0000FF);
  CHECK(frame_pixel(hwnd, 1, 0) == 0);
  /* Stretch 2 x to (20, 20). */
  CHECK(WinGStretchBlt(hdc, 20, 20, 20, 8, wdc, 0, 0, 10, 4));
  CHECK(frame_pixel(hwnd, 21, 21) == 0xFF0000);
  CHECK(frame_pixel(hwnd, 39, 27) == 0x0000FF);
  /* Change the color table through the DC. */
  q[0].rgbRed = 0;
  q[0].rgbGreen = 255;
  q[0].rgbBlue = 0;
  CHECK(WinGSetDIBColorTable(wdc, 1, 1, q) == 1);
  CHECK(WinGGetDIBColorTable(wdc, 1, 2, q) == 2);
  CHECK(q[0].rgbGreen == 255 && q[1].rgbBlue == 255);
  CHECK(WinGBitBlt(hdc, 0, 0, 1, 1, wdc, 0, 0));
  CHECK(frame_pixel(hwnd, 0, 0) == 0x00FF00);
  SelectObject(wdc, old);
  DeleteObject(bmp);

  /* A bottom-up bitmap: the first row in memory is the bottom row. */
  bi.h.biHeight = 4;
  bmp = WinGCreateBitmap(wdc, (BITMAPINFO *)&bi, (void **)&bits);
  CHECK(bmp != NULL);
  old = (HBITMAP)SelectObject(wdc, bmp);
  bits[0] = 1; /* the bottom-left pixel */
  CHECK(WinGBitBlt(hdc, 50, 50, 10, 4, wdc, 0, 0));
  CHECK(frame_pixel(hwnd, 50, 53) == 0x00FF00 || frame_pixel(hwnd, 50, 53) == 0xFF0000);
  CHECK(frame_pixel(hwnd, 50, 50) == 0);
  SelectObject(wdc, old);
  DeleteObject(bmp);
  ReleaseDC(hwnd, hdc);
  DeleteDC(wdc);
}

/* Tests the halftone palette, the halftone brush and PatBlt. */
static void test_halftone(void) {
  info256 bi;
  HDC wdc = WinGCreateDC();
  HPALETTE pal = WinGCreateHalftonePalette();
  HBRUSH br;
  HBITMAP bmp;
  PALETTEENTRY pe[256];
  unsigned char *bits;
  int i;
  CHECK(pal != NULL);
  CHECK(GetPaletteEntries(pal, 0, 256, pe) == 256);
  CHECK(pe[255].peRed == 255 && pe[255].peGreen == 255 && pe[255].peBlue == 255);
  memset(&bi, 0, sizeof(bi));
  WinGRecommendDIBFormat((BITMAPINFO *)&bi);
  bi.h.biWidth = 8;
  bi.h.biHeight = -8;
  for (i = 0; i < 256; i++) {
    bi.colors[i].rgbRed = pe[i].peRed;
    bi.colors[i].rgbGreen = pe[i].peGreen;
    bi.colors[i].rgbBlue = pe[i].peBlue;
  }
  bmp = WinGCreateBitmap(wdc, (BITMAPINFO *)&bi, (void **)&bits);
  SelectObject(wdc, bmp);
  /* A pure cube color gives one index without dither. */
  br = WinGCreateHalftoneBrush(wdc, RGB(255, 0, 0), WING_DISPERSED_4x4);
  CHECK(br != NULL);
  SelectObject(wdc, br);
  CHECK(PatBlt(wdc, 0, 0, 8, 8, PATCOPY));
  CHECK(bits[0] == 10 + 5 * 36 && bits[63] == 10 + 5 * 36);
  DeleteObject(br);
  /* A middle gray dithers between two levels of the cube. */
  br = WinGCreateHalftoneBrush(wdc, RGB(128, 128, 128), WING_DISPERSED_8x8);
  SelectObject(wdc, br);
  CHECK(PatBlt(wdc, 0, 0, 8, 8, PATCOPY));
  {
    int lo = 0, hi = 0;
    for (i = 0; i < 64; i++) {
      if (bits[i] == 10 + 2 * 36 + 2 * 6 + 2)
        lo++;
      if (bits[i] == 10 + 3 * 36 + 3 * 6 + 3)
        hi++;
    }
    CHECK(lo + hi == 64 && lo > 0 && hi > 0);
  }
  CHECK(PatBlt(wdc, 0, 0, 8, 8, BLACKNESS));
  CHECK(bits[5] == 0);
  DeleteObject(br);
  DeleteObject(bmp);
  DeleteObject(pal);
  DeleteDC(wdc);
}

/* Tests a 16-bit WinG bitmap (5-5-5) and a copy to an 8-bit bitmap. */
static void test_16bit(HWND hwnd) {
  info256 bi, b8;
  HDC a = WinGCreateDC(), b = WinGCreateDC(), hdc;
  HBITMAP ba, bb;
  uint16_t *px;
  unsigned char *p8;
  memset(&bi, 0, sizeof(bi));
  bi.h.biSize = sizeof(bi.h);
  bi.h.biWidth = 2;
  bi.h.biHeight = -1;
  bi.h.biPlanes = 1;
  bi.h.biBitCount = 16;
  bi.h.biCompression = BI_RGB;
  ba = WinGCreateBitmap(a, (BITMAPINFO *)&bi, (void **)&px);
  CHECK(ba != NULL);
  SelectObject(a, ba);
  px[0] = 0x7C00; /* red in 5-5-5 */
  px[1] = 0x001F; /* blue */
  hdc = GetDC(hwnd);
  CHECK(WinGBitBlt(hdc, 0, 100, 2, 1, a, 0, 0));
  CHECK(frame_pixel(hwnd, 0, 100) == 0xFF0000);
  CHECK(frame_pixel(hwnd, 1, 100) == 0x0000FF);
  /* To an 8-bit bitmap with a palette of red and blue. */
  memset(&b8, 0, sizeof(b8));
  WinGRecommendDIBFormat((BITMAPINFO *)&b8);
  b8.h.biWidth = 2;
  b8.h.biHeight = -1;
  b8.colors[7].rgbRed = 255;
  b8.colors[9].rgbBlue = 255;
  memset(b8.colors + 10, 0x40, sizeof(RGBQUAD) * 246);
  bb = WinGCreateBitmap(b, (BITMAPINFO *)&b8, (void **)&p8);
  SelectObject(b, bb);
  CHECK(WinGBitBlt(b, 0, 0, 2, 1, a, 0, 0));
  CHECK(p8[0] == 7 && p8[1] == 9);
  ReleaseDC(hwnd, hdc);
  DeleteObject(ba);
  DeleteObject(bb);
  DeleteDC(a);
  DeleteDC(b);
}

/* Runs the tests. */
int main(void) {
  HWND hwnd = SgfxCreateWindow("wing test", 320, 200);
  CHECK(hwnd != NULL);
  if (hwnd) {
    test_8bit(hwnd);
    test_halftone();
    test_16bit(hwnd);
    SgfxDestroyWindow(hwnd);
  }
  return DONE("wing");
}
