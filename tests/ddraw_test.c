/* ddraw_test.c - tests of softgfx DirectDraw with the memory back end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include <ddraw.h>
#include <softgfx.h>

#include "harness.h"

static int mode_count;

/* Counts the display modes. */
static HRESULT WINAPI count_modes(LPDDSURFACEDESC desc, LPVOID ctx) {
  (void)ctx;
  if (desc->dwWidth && desc->dwHeight && desc->ddpfPixelFormat.dwRGBBitCount)
    mode_count++;
  return DDENUMRET_OK;
}

/* Gives the pixel (x, y) of the frame of the window. */
static uint32_t frame_pixel(HWND hwnd, int x, int y) {
  const uint32_t *px;
  int w, h;
  if (!SgfxGetFrame(hwnd, &px, &w, &h) || x >= w || y >= h)
    return 0xDEADBEEF;
  return px[(long)y * w + x];
}

/* Makes an off-screen surface of w x h in the mode format. */
static LPDIRECTDRAWSURFACE offscreen(LPDIRECTDRAW dd, int w, int h) {
  DDSURFACEDESC d;
  LPDIRECTDRAWSURFACE s = NULL;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  d.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
  d.dwWidth = (DWORD)w;
  d.dwHeight = (DWORD)h;
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &s, NULL) == DD_OK);
  return s;
}

/* Tests an 8-bit mode with a flip chain, a palette, blits and keys. */
static void test_8bit(HWND hwnd) {
  LPDIRECTDRAW dd;
  LPDIRECTDRAW2 dd2;
  LPDIRECTDRAWSURFACE primary, back, back2, off;
  LPDIRECTDRAWPALETTE pal;
  PALETTEENTRY pe[256];
  DDSURFACEDESC d;
  DDSCAPS caps;
  DDBLTFX fx;
  DDCOLORKEY key;
  DDCAPS hw;
  RECT r;

  CHECK(DirectDrawCreate(NULL, &dd, NULL) == DD_OK);
  CHECK(dd->lpVtbl->QueryInterface(dd, &IID_IDirectDraw2, (void **)&dd2) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS;
  d.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &primary, NULL) == DDERR_NOCOOPERATIVELEVELSET);
  CHECK(dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN) == DD_OK);
  CHECK(dd->lpVtbl->SetDisplayMode(dd, 333, 222, 8) == DDERR_INVALIDMODE);
  CHECK(dd2->lpVtbl->SetDisplayMode(dd2, 320, 200, 8, 0, 0) == DD_OK);
  mode_count = 0;
  CHECK(dd->lpVtbl->EnumDisplayModes(dd, 0, NULL, NULL, count_modes) == DD_OK);
  CHECK(mode_count > 4);
  memset(&hw, 0, sizeof(hw));
  hw.dwSize = sizeof(hw);
  CHECK(dd->lpVtbl->GetCaps(dd, &hw, NULL) == DD_OK);
  CHECK(hw.dwCaps & DDCAPS_BLTSTRETCH);

  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
  d.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
  d.dwBackBufferCount = 2;
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &primary, NULL) == DD_OK);
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  CHECK(primary->lpVtbl->GetAttachedSurface(primary, &caps, &back) == DD_OK);
  caps.dwCaps = DDSCAPS_FLIP;
  CHECK(back->lpVtbl->GetAttachedSurface(back, &caps, &back2) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(primary->lpVtbl->GetSurfaceDesc(primary, &d) == DD_OK);
  CHECK(d.dwWidth == 320 && d.dwHeight == 200 && d.dwBackBufferCount == 2);
  CHECK(d.ddpfPixelFormat.dwFlags & DDPF_PALETTEINDEXED8);

  memset(pe, 0, sizeof(pe));
  pe[1].peRed = 255;
  pe[2].peGreen = 255;
  pe[3].peBlue = 255;
  CHECK(dd->lpVtbl->CreatePalette(dd, DDPCAPS_8BIT, pe, &pal, NULL) == DD_OK);
  CHECK(primary->lpVtbl->SetPalette(primary, pal) == DD_OK);

  /* Draw 1 (red) in the back buffer and flip. */
  memset(&fx, 0, sizeof(fx));
  fx.dwSize = sizeof(fx);
  fx.dwFillColor = 1;
  CHECK(back->lpVtbl->Blt(back, NULL, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fx) == DD_OK);
  CHECK(frame_pixel(hwnd, 10, 10) != 0xFF0000);
  CHECK(primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT) == DD_OK);
  CHECK(frame_pixel(hwnd, 10, 10) == 0xFF0000);
  /* After the flip the back buffer has the old front memory. Lock it,
   * write 2 (green) at (5, 7) and check after the next flips. */
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(back->lpVtbl->Lock(back, NULL, &d, DDLOCK_WAIT, NULL) == DD_OK);
  CHECK(d.lpSurface != NULL && d.lPitch >= 320);
  memset(d.lpSurface, 0, (size_t)d.lPitch * 200);
  ((unsigned char *)d.lpSurface)[7 * d.lPitch + 5] = 2;
  CHECK(back->lpVtbl->Unlock(back, NULL) == DD_OK);
  CHECK(primary->lpVtbl->Flip(primary, NULL, 0) == DD_OK);
  CHECK(frame_pixel(hwnd, 5, 7) == 0x00FF00);
  CHECK(frame_pixel(hwnd, 6, 7) == 0);
  /* A change of the palette shows at once. */
  pe[2].peGreen = 0;
  pe[2].peRed = 128;
  CHECK(pal->lpVtbl->SetEntries(pal, 0, 2, 1, &pe[2]) == DD_OK);
  CHECK(frame_pixel(hwnd, 5, 7) == 0x800000);

  /* An off-screen sprite with a source color key, by BltFast. */
  off = offscreen(dd, 4, 4);
  memset(&fx, 0, sizeof(fx));
  fx.dwSize = sizeof(fx);
  fx.dwFillColor = 3;
  CHECK(off->lpVtbl->Blt(off, NULL, NULL, NULL, DDBLT_COLORFILL, &fx) == DD_OK);
  r.left = 1;
  r.top = 1;
  r.right = 3;
  r.bottom = 3;
  fx.dwFillColor = 0;
  CHECK(off->lpVtbl->Blt(off, &r, NULL, NULL, DDBLT_COLORFILL, &fx) == DD_OK);
  CHECK(back->lpVtbl->BltFast(back, 0, 0, off, NULL, DDBLTFAST_SRCCOLORKEY) == DDERR_COLORKEYNOTSET);
  key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = 0;
  CHECK(off->lpVtbl->SetColorKey(off, DDCKEY_SRCBLT, &key) == DD_OK);
  fx.dwFillColor = 1;
  CHECK(back->lpVtbl->Blt(back, NULL, NULL, NULL, DDBLT_COLORFILL, &fx) == DD_OK);
  CHECK(back->lpVtbl->BltFast(back, 10, 10, off, NULL, DDBLTFAST_SRCCOLORKEY) == DD_OK);
  CHECK(back->lpVtbl->BltFast(back, 318, 10, off, NULL, 0) == DDERR_INVALIDRECT);
  /* Stretch the sprite 4 x to (100, 100) without a key. */
  r.left = 100;
  r.top = 100;
  r.right = 116;
  r.bottom = 116;
  CHECK(back->lpVtbl->Blt(back, &r, off, NULL, DDBLT_WAIT, NULL) == DD_OK);
  CHECK(primary->lpVtbl->Flip(primary, NULL, 0) == DD_OK);
  CHECK(frame_pixel(hwnd, 10, 10) == 0x0000FF);  /* the corner of the sprite */
  CHECK(frame_pixel(hwnd, 11, 11) == 0xFF0000);  /* the key: the red fill stays */
  CHECK(frame_pixel(hwnd, 100, 100) == 0x0000FF);
  CHECK(frame_pixel(hwnd, 106, 106) == 0);       /* the centre, stretched */
  CHECK(frame_pixel(hwnd, 116, 116) == 0xFF0000);

  /* Writes to the primary surface show at once. */
  fx.dwFillColor = 3;
  CHECK(primary->lpVtbl->Blt(primary, NULL, NULL, NULL, DDBLT_COLORFILL, &fx) == DD_OK);
  CHECK(frame_pixel(hwnd, 200, 150) == 0x0000FF);

  CHECK(off->lpVtbl->Release(off) == 0);
  back2->lpVtbl->Release(back2);
  back->lpVtbl->Release(back);
  CHECK(primary->lpVtbl->Release(primary) == 0);
  CHECK(pal->lpVtbl->Release(pal) == 0);
  dd2->lpVtbl->Release(dd2);
  CHECK(dd->lpVtbl->Release(dd) == 0);
}

/* Tests a 16-bit mode, a mirrored blit and a stretch of the frame. */
static void test_16bit(HWND hwnd) {
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE primary, off;
  DDSURFACEDESC d;
  DDBLTFX fx;
  RECT r;
  CHECK(DirectDrawCreate(NULL, &dd, NULL) == DD_OK);
  CHECK(dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN) == DD_OK);
  CHECK(dd->lpVtbl->SetDisplayMode(dd, 640, 480, 16) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS;
  d.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &primary, NULL) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(primary->lpVtbl->GetSurfaceDesc(primary, &d) == DD_OK);
  CHECK(d.ddpfPixelFormat.dwRGBBitCount == 16 && d.ddpfPixelFormat.dwRBitMask == 0xF800);
  off = offscreen(dd, 2, 1);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(off->lpVtbl->Lock(off, NULL, &d, 0, NULL) == DD_OK);
  ((uint16_t *)d.lpSurface)[0] = 0xF800; /* red */
  ((uint16_t *)d.lpSurface)[1] = 0x001F; /* blue */
  CHECK(off->lpVtbl->Unlock(off, NULL) == DD_OK);
  memset(&fx, 0, sizeof(fx));
  fx.dwSize = sizeof(fx);
  fx.dwDDFX = DDBLTFX_MIRRORLEFTRIGHT;
  r.left = 0;
  r.top = 0;
  r.right = 640;
  r.bottom = 480;
  CHECK(primary->lpVtbl->Blt(primary, &r, off, NULL, DDBLT_DDFX, &fx) == DD_OK);
  CHECK(frame_pixel(hwnd, 10, 10) == 0x0000FF);
  CHECK(frame_pixel(hwnd, 630, 470) == 0xFF0000);
  off->lpVtbl->Release(off);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->Release(dd);
}

/* Runs the tests. */
int main(void) {
  HWND hwnd = SgfxCreateWindow("ddraw test", 320, 200);
  CHECK(hwnd != NULL);
  if (hwnd) {
    test_8bit(hwnd);
    test_16bit(hwnd);
    SgfxDestroyWindow(hwnd);
  }
  return DONE("ddraw");
}
