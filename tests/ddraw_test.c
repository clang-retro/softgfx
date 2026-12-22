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
/* Tests GetDC and ReleaseDC on the 2 x 1 surface off of 16 bits (red,
 * blue). On Win32, GDI draws black on the first pixel. The other
 * systems have no GDI DC. */
static void test_getdc(LPDIRECTDRAWSURFACE off) {
  DDSURFACEDESC d;
  HDC hdc = NULL, h2 = NULL;
#ifdef _WIN32
  CHECK(off->lpVtbl->GetDC(off, &hdc) == DD_OK && hdc != NULL);
  CHECK(off->lpVtbl->GetDC(off, &h2) == DDERR_DCALREADYCREATED);
  CHECK(PatBlt(hdc, 0, 0, 1, 1, BLACKNESS));
  CHECK(off->lpVtbl->ReleaseDC(off, hdc) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(off->lpVtbl->Lock(off, NULL, &d, 0, NULL) == DD_OK);
  CHECK(((uint16_t *)d.lpSurface)[0] == 0 && ((uint16_t *)d.lpSurface)[1] == 0x001F);
  CHECK(off->lpVtbl->Unlock(off, NULL) == DD_OK);
#else
  (void)d;
  (void)h2;
  CHECK(off->lpVtbl->GetDC(off, &hdc) == DDERR_CANTCREATEDC && hdc == NULL);
#endif
  CHECK(off->lpVtbl->ReleaseDC(off, hdc) == DDERR_NODC);
}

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
  test_getdc(off);
  off->lpVtbl->Release(off);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->Release(dd);
}

/* Tests the surface interface versions 1 to 3 and blits between them. */
static void test_versions(HWND hwnd) {
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE a, b, a1, primary;
  LPDIRECTDRAWSURFACE2 b2;
  LPDIRECTDRAWSURFACE3 a3, p3, back3 = NULL;
  DDSURFACEDESC d;
  DDSCAPS caps;
  DDBLTFX fx;
  CHECK(DirectDrawCreate(NULL, &dd, NULL) == DD_OK);
  CHECK(dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN) == DD_OK);
  CHECK(dd->lpVtbl->SetDisplayMode(dd, 320, 200, 8) == DD_OK);
  a = offscreen(dd, 4, 4);
  b = offscreen(dd, 4, 4);
  CHECK(a->lpVtbl->QueryInterface(a, &IID_IDirectDrawSurface3, (void **)&a3) == DD_OK);
  CHECK(b->lpVtbl->QueryInterface(b, &IID_IDirectDrawSurface2, (void **)&b2) == DD_OK);
  CHECK((void *)a3 != (void *)a && (void *)b2 != (void *)b);
  CHECK(a3->lpVtbl->QueryInterface(a3, &IID_IDirectDrawSurface, (void **)&a1) == DD_OK);
  CHECK(a1 == a);

  /* Fill b with 7 through version 2, copy it to a through version 3 with
   * a version 2 source, and read a through version 1. */
  memset(&fx, 0, sizeof(fx));
  fx.dwSize = sizeof(fx);
  fx.dwFillColor = 7;
  CHECK(b2->lpVtbl->Blt(b2, NULL, NULL, NULL, DDBLT_COLORFILL, &fx) == DD_OK);
  CHECK(a3->lpVtbl->BltFast(a3, 0, 0, (LPDIRECTDRAWSURFACE3)b2, NULL, 0) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(a->lpVtbl->Lock(a, NULL, &d, DDLOCK_WAIT, NULL) == DD_OK);
  CHECK(((uint8_t *)d.lpSurface)[0] == 7 && ((uint8_t *)d.lpSurface)[3 * d.lPitch + 3] == 7);
  CHECK(a->lpVtbl->Unlock(a, NULL) == DD_OK);

  /* GetAttachedSurface gives a pointer of the version of the caller. */
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
  d.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
  d.dwBackBufferCount = 1;
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &primary, NULL) == DD_OK);
  CHECK(primary->lpVtbl->QueryInterface(primary, &IID_IDirectDrawSurface3, (void **)&p3) == DD_OK);
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  CHECK(p3->lpVtbl->GetAttachedSurface(p3, &caps, &back3) == DD_OK);
  CHECK(back3 != NULL);
  if (back3) {
    CHECK(back3->lpVtbl->BltFast(back3, 0, 0, (LPDIRECTDRAWSURFACE3)b, NULL, 0) == DD_OK);
    CHECK(p3->lpVtbl->Flip(p3, NULL, DDFLIP_WAIT) == DD_OK);
    back3->lpVtbl->Release(back3);
  }
  p3->lpVtbl->Release(p3);
  CHECK(primary->lpVtbl->Release(primary) == 0);

  a1->lpVtbl->Release(a1);
  a3->lpVtbl->Release(a3);
  b2->lpVtbl->Release(b2);
  CHECK(a->lpVtbl->Release(a) == 0);
  CHECK(b->lpVtbl->Release(b) == 0);
  CHECK(dd->lpVtbl->Release(dd) == 0);
}

static int mode_count2;

/* Counts the display modes of IDirectDraw7 and checks their
 * descriptions. */
static HRESULT WINAPI count_modes2(LPDDSURFACEDESC2 d, LPVOID ctx) {
  (void)ctx;
  CHECK(d->dwSize == sizeof(DDSURFACEDESC2));
  CHECK(d->dwWidth > 0 && d->ddpfPixelFormat.dwRGBBitCount > 0);
  mode_count2++;
  return DDENUMRET_OK;
}

static int attached_count7;

/* Counts the attached surfaces of a version 7 surface. */
static HRESULT WINAPI count_attached7(LPDIRECTDRAWSURFACE7 s, LPDDSURFACEDESC2 d, LPVOID ctx) {
  (void)ctx;
  CHECK(d->dwSize == sizeof(DDSURFACEDESC2) && (d->ddsCaps.dwCaps & DDSCAPS_BACKBUFFER));
  attached_count7++;
  s->lpVtbl->Release(s);
  return DDENUMRET_OK;
}

/* Tests IDirectDraw4 and 7, IDirectDrawSurface4 and 7, DDSURFACEDESC2,
 * the private data and DirectDrawCreateEx. */
static void test_dx7(HWND hwnd) {
  LPDIRECTDRAW7 dd7 = NULL;
  LPDIRECTDRAW4 dd4 = NULL;
  LPDIRECTDRAW dd1 = NULL;
  LPDIRECTDRAWSURFACE7 primary, back = NULL, off, z, got = NULL;
  LPDIRECTDRAWSURFACE4 off4 = NULL;
  LPDIRECTDRAWSURFACE off1 = NULL;
  LPVOID ddi = NULL;
  DDSURFACEDESC2 d;
  DDSCAPS2 caps;
  DDDEVICEIDENTIFIER2 id;
  DDBLTFX fx;
  DWORD v1, v2, size, prio;
  static const GUID tag = {0x12345678, 0x1234, 0x5678, {1, 2, 3, 4, 5, 6, 7, 8}};
  char data[8] = "softgfx", back_data[8];

  CHECK(DirectDrawCreateEx(NULL, (LPVOID *)&dd7, &IID_IDirectDraw, NULL) == DDERR_INVALIDPARAMS);
  CHECK(DirectDrawCreateEx(NULL, (LPVOID *)&dd7, &IID_IDirectDraw7, NULL) == DD_OK);
  if (!dd7)
    return;
  CHECK(dd7->lpVtbl->QueryInterface(dd7, &IID_IDirectDraw4, (void **)&dd4) == DD_OK);
  CHECK(dd7->lpVtbl->QueryInterface(dd7, &IID_IDirectDraw, (void **)&dd1) == DD_OK);
  CHECK((void *)dd4 != (void *)dd7 && (void *)dd1 != (void *)dd7);
  CHECK(dd7->lpVtbl->SetCooperativeLevel(dd7, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN) == DD_OK);
  CHECK(dd7->lpVtbl->SetDisplayMode(dd7, 320, 200, 16, 0, 0) == DD_OK);
  CHECK(dd7->lpVtbl->TestCooperativeLevel(dd7) == DD_OK);
  memset(&id, 0, sizeof(id));
  CHECK(dd7->lpVtbl->GetDeviceIdentifier(dd7, &id, 0) == DD_OK && id.szDriver[0] != 0);
  CHECK(dd7->lpVtbl->EnumDisplayModes(dd7, 0, NULL, NULL, count_modes2) == DD_OK);
  CHECK(mode_count2 > 0);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(dd7->lpVtbl->GetDisplayMode(dd7, &d) == DD_OK);
  CHECK(d.dwWidth == 320 && d.dwHeight == 200 && d.ddpfPixelFormat.dwRGBBitCount == 16);

  /* A flip chain. */
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
  d.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
  d.dwBackBufferCount = 1;
  CHECK(dd7->lpVtbl->CreateSurface(dd7, &d, &primary, NULL) == DD_OK);
  memset(&caps, 0, sizeof(caps));
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  CHECK(primary->lpVtbl->GetAttachedSurface(primary, &caps, &back) == DD_OK && back != NULL);
  CHECK(primary->lpVtbl->EnumAttachedSurfaces(primary, NULL, count_attached7) == DD_OK);
  CHECK(attached_count7 == 1);

  /* A texture-managed off-screen surface with its caps2. */
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  d.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
  d.ddsCaps.dwCaps2 = DDSCAPS2_HINTSTATIC;
  d.dwWidth = 8;
  d.dwHeight = 8;
  CHECK(dd7->lpVtbl->CreateSurface(dd7, &d, &off, NULL) == DD_OK);
  memset(&caps, 0, sizeof(caps));
  CHECK(off->lpVtbl->GetCaps(off, &caps) == DD_OK);
  CHECK((caps.dwCaps & DDSCAPS_OFFSCREENPLAIN) && caps.dwCaps2 == DDSCAPS2_HINTSTATIC);
  memset(&fx, 0, sizeof(fx));
  fx.dwSize = sizeof(fx);
  fx.dwFillColor = 0x1234;
  CHECK(off->lpVtbl->Blt(off, NULL, NULL, NULL, DDBLT_COLORFILL, &fx) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(off->lpVtbl->Lock(off, NULL, &d, DDLOCK_WAIT, NULL) == DD_OK);
  CHECK(d.dwWidth == 8 && d.lpSurface != NULL && d.ddsCaps.dwCaps2 == DDSCAPS2_HINTSTATIC);
  CHECK(((uint16_t *)d.lpSurface)[9] == 0x1234);
  CHECK(off->lpVtbl->Unlock(off, NULL) == DD_OK);
  d.dwSize = sizeof(DDSURFACEDESC);
  CHECK(off->lpVtbl->Lock(off, NULL, &d, DDLOCK_WAIT, NULL) == DDERR_INVALIDPARAMS);

  /* Blits between the versions. */
  CHECK(back->lpVtbl->BltFast(back, 4, 4, off, NULL, 0) == DD_OK);
  CHECK(primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT) == DD_OK);
  CHECK(off->lpVtbl->QueryInterface(off, &IID_IDirectDrawSurface4, (void **)&off4) == DD_OK);
  CHECK(off->lpVtbl->QueryInterface(off, &IID_IDirectDrawSurface, (void **)&off1) == DD_OK);
  CHECK(off4 && off1 && (void *)off4 != (void *)off);

  /* A Z-buffer from a pixel format (the DirectX 6 way). */
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
  d.ddsCaps.dwCaps = DDSCAPS_ZBUFFER;
  d.dwWidth = 320;
  d.dwHeight = 200;
  d.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
  d.ddpfPixelFormat.dwFlags = DDPF_ZBUFFER;
  d.ddpfPixelFormat.dwZBufferBitDepth = 16;
  CHECK(dd7->lpVtbl->CreateSurface(dd7, &d, &z, NULL) == DD_OK);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(z->lpVtbl->GetSurfaceDesc(z, &d) == DD_OK);
  CHECK((d.ddpfPixelFormat.dwFlags & DDPF_ZBUFFER) && d.ddpfPixelFormat.dwZBufferBitDepth == 16);
  CHECK(!(d.dwFlags & DDSD_ZBUFFERBITDEPTH));
  CHECK(back->lpVtbl->AddAttachedSurface(back, z) == DD_OK);
  memset(&caps, 0, sizeof(caps));
  caps.dwCaps = DDSCAPS_ZBUFFER;
  CHECK(back->lpVtbl->GetAttachedSurface(back, &caps, &got) == DD_OK && got == z);
  if (got)
    got->lpVtbl->Release(got);

  /* The private data and the uniqueness value. */
  size = sizeof(back_data);
  CHECK(off->lpVtbl->GetPrivateData(off, &tag, back_data, &size) == DDERR_NOTFOUND);
  CHECK(off->lpVtbl->SetPrivateData(off, &tag, data, sizeof(data), 0) == DD_OK);
  size = 2;
  CHECK(off->lpVtbl->GetPrivateData(off, &tag, back_data, &size) == DDERR_MOREDATA && size == 8);
  CHECK(off->lpVtbl->GetPrivateData(off, &tag, back_data, &size) == DD_OK);
  CHECK(memcmp(back_data, data, 8) == 0);
  CHECK(off4->lpVtbl->FreePrivateData(off4, &tag) == DD_OK);
  CHECK(off4->lpVtbl->FreePrivateData(off4, &tag) == DDERR_NOTFOUND);
  CHECK(off->lpVtbl->SetPrivateData(off, &tag, (LPVOID)dd1, sizeof(LPVOID),
                                    DDSPD_IUNKNOWNPOINTER) == DD_OK);
  CHECK(off->lpVtbl->GetUniquenessValue(off, &v1) == DD_OK);
  CHECK(off->lpVtbl->ChangeUniquenessValue(off) == DD_OK);
  CHECK(off->lpVtbl->GetUniquenessValue(off, &v2) == DD_OK && v1 != v2);
  CHECK(off->lpVtbl->SetPriority(off, 5) == DD_OK);
  CHECK(off->lpVtbl->GetPriority(off, &prio) == DD_OK && prio == 5);
  CHECK(off->lpVtbl->GetDDInterface(off, &ddi) == DD_OK && ddi == (LPVOID)dd7);
  if (ddi)
    ((LPDIRECTDRAW7)ddi)->lpVtbl->Release((LPDIRECTDRAW7)ddi);

  CHECK(z->lpVtbl->Release(z) == 1); /* the back buffer keeps it */
  off1->lpVtbl->Release(off1);
  off4->lpVtbl->Release(off4);
  CHECK(off->lpVtbl->Release(off) == 0); /* frees the IUnknown private data */
  back->lpVtbl->Release(back);
  CHECK(primary->lpVtbl->Release(primary) == 0);
  dd4->lpVtbl->Release(dd4);
  dd1->lpVtbl->Release(dd1);
  CHECK(dd7->lpVtbl->Release(dd7) == 0);
}

/* Runs the tests. */
/* Makes a w x 1 off-screen surface with the pixel format of bpp bits
 * and the masks r, g, b and a (a = 0 for no alpha). bpp 8 is indexed. */
static LPDIRECTDRAWSURFACE surface_fmt(LPDIRECTDRAW dd, int w, int bpp, DWORD r, DWORD g, DWORD b,
                                       DWORD a) {
  DDSURFACEDESC d;
  LPDIRECTDRAWSURFACE s = NULL;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
  d.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
  d.dwWidth = (DWORD)w;
  d.dwHeight = 1;
  d.ddpfPixelFormat.dwSize = sizeof(d.ddpfPixelFormat);
  d.ddpfPixelFormat.dwFlags = bpp == 8 ? DDPF_RGB | DDPF_PALETTEINDEXED8 : DDPF_RGB;
  if (a)
    d.ddpfPixelFormat.dwFlags |= DDPF_ALPHAPIXELS;
  d.ddpfPixelFormat.dwRGBBitCount = (DWORD)bpp;
  d.ddpfPixelFormat.dwRBitMask = r;
  d.ddpfPixelFormat.dwGBitMask = g;
  d.ddpfPixelFormat.dwBBitMask = b;
  d.ddpfPixelFormat.dwRGBAlphaBitMask = a;
  CHECK(dd->lpVtbl->CreateSurface(dd, &d, &s, NULL) == DD_OK);
  return s;
}

/* Writes the n pixel values v to row 0 of s (bytes for each pixel: 1, 2 or 4). */
static void put_row(LPDIRECTDRAWSURFACE s, const uint32_t *v, int n, int bytes) {
  DDSURFACEDESC d;
  int i;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(s->lpVtbl->Lock(s, NULL, &d, 0, NULL) == DD_OK);
  for (i = 0; i < n; i++) {
    if (bytes == 1)
      ((uint8_t *)d.lpSurface)[i] = (uint8_t)v[i];
    else if (bytes == 2)
      ((uint16_t *)d.lpSurface)[i] = (uint16_t)v[i];
    else
      ((uint32_t *)d.lpSurface)[i] = v[i];
  }
  s->lpVtbl->Unlock(s, NULL);
}

/* Gives pixel x of row 0 of s. */
static uint32_t get_px(LPDIRECTDRAWSURFACE s, int x, int bytes) {
  DDSURFACEDESC d;
  uint32_t v;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  if (s->lpVtbl->Lock(s, NULL, &d, 0, NULL) != DD_OK)
    return 0xDEADBEEF;
  v = bytes == 1 ? ((uint8_t *)d.lpSurface)[x]
                 : bytes == 2 ? ((uint16_t *)d.lpSurface)[x] : ((uint32_t *)d.lpSurface)[x];
  s->lpVtbl->Unlock(s, NULL);
  return v;
}

static int enum_count;

/* Counts the surfaces of EnumSurfaces and releases each one. */
static HRESULT WINAPI count_surfaces(LPDIRECTDRAWSURFACE s, LPDDSURFACEDESC d, LPVOID ctx) {
  (void)d;
  (void)ctx;
  enum_count++;
  s->lpVtbl->Release(s);
  return DDENUMRET_OK;
}

/* Tests destination color keys, blits that change the pixel format,
 * EnumSurfaces and GetScanLine. */
static void test_blit_ext(HWND hwnd) {
  static const uint32_t dst_row[4] = {0x1234, 0x0001, 0x1234, 0x0002};
  static const uint32_t src_row[4] = {0xAAAA, 0xBBBB, 0xCCCC, 0xDDDD};
  static const uint32_t rgb_row[2] = {0x00FF8000UL, 0x000000FFUL};
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE a, b, c32, c8, c1555;
  LPDIRECTDRAWPALETTE pal;
  PALETTEENTRY pe[256];
  DDSURFACEDESC d;
  DDCOLORKEY key;
  DDBLTFX fx;
  DDCAPS caps;
  DWORD line;
  BOOL vb;
  HRESULT hr;
  int i;

  CHECK(DirectDrawCreate(NULL, &dd, NULL) == DD_OK);
  CHECK(dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_NORMAL) == DD_OK);
  memset(&caps, 0, sizeof(caps));
  caps.dwSize = sizeof(caps);
  CHECK(dd->lpVtbl->GetCaps(dd, &caps, NULL) == DD_OK);
  CHECK(caps.dwCKeyCaps & DDCKEYCAPS_DESTBLT);

  /* Blt with the destination key of the surface: only the key pixels change. */
  a = surface_fmt(dd, 4, 16, 0xF800, 0x07E0, 0x001F, 0);
  b = surface_fmt(dd, 4, 16, 0xF800, 0x07E0, 0x001F, 0);
  put_row(a, dst_row, 4, 2);
  put_row(b, src_row, 4, 2);
  CHECK(a->lpVtbl->Blt(a, NULL, b, NULL, DDBLT_KEYDEST, NULL) == DDERR_COLORKEYNOTSET);
  key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = 0x1234;
  CHECK(a->lpVtbl->SetColorKey(a, DDCKEY_DESTBLT, &key) == DD_OK);
  CHECK(a->lpVtbl->Blt(a, NULL, b, NULL, DDBLT_KEYDEST, NULL) == DD_OK);
  CHECK(get_px(a, 0, 2) == 0xAAAA && get_px(a, 1, 2) == 0x0001);
  CHECK(get_px(a, 2, 2) == 0xCCCC && get_px(a, 3, 2) == 0x0002);

  /* Blt with an override range and BltFast with the destination key. */
  put_row(a, dst_row, 4, 2);
  memset(&fx, 0, sizeof(fx));
  fx.dwSize = sizeof(fx);
  fx.ddckDestColorkey.dwColorSpaceLowValue = 0x0001;
  fx.ddckDestColorkey.dwColorSpaceHighValue = 0x0002;
  CHECK(a->lpVtbl->Blt(a, NULL, b, NULL, DDBLT_KEYDESTOVERRIDE, &fx) == DD_OK);
  CHECK(get_px(a, 0, 2) == 0x1234 && get_px(a, 1, 2) == 0xBBBB && get_px(a, 3, 2) == 0xDDDD);
  put_row(a, dst_row, 4, 2);
  CHECK(a->lpVtbl->BltFast(a, 0, 0, b, NULL, DDBLTFAST_DESTCOLORKEY) == DD_OK);
  CHECK(get_px(a, 0, 2) == 0xAAAA && get_px(a, 1, 2) == 0x0001);
  CHECK(a->lpVtbl->BltFast(a, 0, 0, b, NULL, DDBLTFAST_DESTCOLORKEY | DDBLTFAST_SRCCOLORKEY) ==
        DDERR_INVALIDPARAMS);

  /* A blit in one surface with a destination key reads the old pixels. */
  put_row(a, dst_row, 4, 2);
  {
    RECT sr = {1, 0, 3, 0}, dr = {2, 0, 4, 0};
    sr.bottom = dr.bottom = 1;
    CHECK(a->lpVtbl->Blt(a, &dr, a, &sr, DDBLT_KEYDEST, NULL) == DD_OK);
    CHECK(get_px(a, 2, 2) == 0x0001 && get_px(a, 3, 2) == 0x0002);
  }

  /* 32-bit to 16-bit, 16-bit to 32-bit and 16-bit to 1-5-5-5 with alpha. */
  c32 = surface_fmt(dd, 2, 32, 0xFF0000UL, 0x00FF00UL, 0x0000FFUL, 0);
  put_row(c32, rgb_row, 2, 4);
  CHECK(a->lpVtbl->Blt(a, NULL, c32, NULL, 0, NULL) == DD_OK); /* stretched to 4 */
  CHECK(get_px(a, 0, 2) == 0xFC00 && get_px(a, 1, 2) == 0xFC00 && get_px(a, 3, 2) == 0x001F);
  CHECK(c32->lpVtbl->BltFast(c32, 0, 0, a, NULL, 0) == DDERR_INVALIDRECT); /* 4 > 2 */
  {
    RECT r = {2, 0, 4, 1};
    CHECK(c32->lpVtbl->BltFast(c32, 0, 0, a, &r, 0) == DD_OK);
    CHECK(get_px(c32, 1, 4) == 0x0000FFUL);
  }
  c1555 = surface_fmt(dd, 4, 16, 0x7C00, 0x03E0, 0x001F, 0x8000);
  CHECK(c1555->lpVtbl->BltFast(c1555, 0, 0, a, NULL, 0) == DD_OK);
  CHECK(get_px(c1555, 0, 2) == 0xFE00 && get_px(c1555, 3, 2) == 0x801F);

  /* 8-bit with a palette to 16-bit, and 32-bit to 8-bit by the nearest entry. */
  c8 = surface_fmt(dd, 2, 8, 0, 0, 0, 0);
  memset(pe, 0, sizeof(pe));
  pe[1].peRed = 255;
  pe[1].peGreen = 128;
  pe[2].peBlue = 250;
  CHECK(dd->lpVtbl->CreatePalette(dd, DDPCAPS_8BIT | DDPCAPS_ALLOW256, pe, &pal, NULL) == DD_OK);
  CHECK(c8->lpVtbl->SetPalette(c8, pal) == DD_OK);
  put_row(c32, rgb_row, 2, 4);
  CHECK(c8->lpVtbl->Blt(c8, NULL, c32, NULL, 0, NULL) == DD_OK);
  CHECK(get_px(c8, 0, 1) == 1 && get_px(c8, 1, 1) == 2);
  CHECK(a->lpVtbl->BltFast(a, 1, 0, c8, NULL, 0) == DD_OK);
  CHECK(get_px(a, 1, 2) == 0xFC00 && get_px(a, 2, 2) == 0x001F);

  /* EnumSurfaces: 5 surfaces exist, 3 are 4 pixels wide, one more can be made. */
  enum_count = 0;
  CHECK(dd->lpVtbl->EnumSurfaces(dd, DDENUMSURFACES_ALL | DDENUMSURFACES_DOESEXIST, NULL, NULL,
                                 count_surfaces) == DD_OK);
  CHECK(enum_count == 5);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DDSD_WIDTH;
  d.dwWidth = 4;
  enum_count = 0;
  CHECK(dd->lpVtbl->EnumSurfaces(dd, DDENUMSURFACES_MATCH | DDENUMSURFACES_DOESEXIST, &d, NULL,
                                 count_surfaces) == DD_OK);
  CHECK(enum_count == 3);
  enum_count = 0;
  CHECK(dd->lpVtbl->EnumSurfaces(dd, DDENUMSURFACES_NOMATCH | DDENUMSURFACES_DOESEXIST, &d, NULL,
                                 count_surfaces) == DD_OK);
  CHECK(enum_count == 2);
  d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  d.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
  d.dwHeight = 4;
  enum_count = 0;
  CHECK(dd->lpVtbl->EnumSurfaces(dd, DDENUMSURFACES_MATCH | DDENUMSURFACES_CANBECREATED, &d, NULL,
                                 count_surfaces) == DD_OK);
  CHECK(enum_count == 1);
  enum_count = 0;
  CHECK(dd->lpVtbl->EnumSurfaces(dd, DDENUMSURFACES_ALL | DDENUMSURFACES_DOESEXIST, NULL, NULL,
                                 count_surfaces) == DD_OK);
  CHECK(enum_count == 5); /* the callback released the new surface */
  CHECK(dd->lpVtbl->EnumSurfaces(dd, DDENUMSURFACES_ALL, NULL, NULL, count_surfaces) ==
        DDERR_INVALIDPARAMS);

  /* A duplicate uses the memory of the surface. */
  {
    LPDIRECTDRAWSURFACE dup = NULL;
    static const uint32_t one[1] = {0x4321};
    CHECK(dd->lpVtbl->DuplicateSurface(dd, a, &dup) == DD_OK && dup);
    if (dup) {
      put_row(dup, one, 1, 2);
      CHECK(get_px(a, 0, 2) == 0x4321);
      a->lpVtbl->Release(a); /* the duplicate keeps the memory */
      CHECK(get_px(dup, 0, 2) == 0x4321);
      a = dup;
    }
  }

  /* GetScanLine gives a line in the frame or the vertical blank. */
  for (i = 0; i < 50; i++) {
    hr = dd->lpVtbl->GetScanLine(dd, &line);
    CHECK((hr == DD_OK && line < 480) || hr == DDERR_VERTICALBLANKINPROGRESS);
  }
  CHECK(dd->lpVtbl->GetVerticalBlankStatus(dd, &vb) == DD_OK);

  pal->lpVtbl->Release(pal);
  c8->lpVtbl->Release(c8);
  c1555->lpVtbl->Release(c1555);
  c32->lpVtbl->Release(c32);
  b->lpVtbl->Release(b);
  a->lpVtbl->Release(a);
  dd->lpVtbl->Release(dd);
}

int main(void) {
  HWND hwnd = SgfxCreateWindow("ddraw test", 320, 200);
  CHECK(hwnd != NULL);
  if (hwnd) {
    test_8bit(hwnd);
    test_16bit(hwnd);
    test_versions(hwnd);
    test_dx7(hwnd);
    test_blit_ext(hwnd);
    SgfxDestroyWindow(hwnd);
  }
  return DONE("ddraw");
}
