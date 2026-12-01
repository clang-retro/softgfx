/* ddplasma.c - a DirectDraw example for all the platforms of softgfx.
 *
 * It sets 320 x 200 with 8 bits, makes a primary surface with one back
 * buffer and a palette, and draws a plasma in the back buffer. A sprite
 * with a source color key moves on the plasma. Each frame flips the
 * surfaces. Push Esc to stop.
 *
 *   ddplasma [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "ddplasma: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ddraw.h>
#include <softgfx.h>

#define W 320
#define H 200
#define SPRITE 32

/* A sine table: 256 steps, values 0 to 63. */
static unsigned char sine[256];

/* Fills the sine table without the math library (a parabola for each
 * half of the period). */
static void make_sine(void) {
  int i;
  for (i = 0; i < 256; i++) {
    int x = i & 127;                     /* 0 to 127 */
    long y = (long)x * (128 - x) / 128;  /* 0 to 32 */
    sine[i] = (unsigned char)(i < 128 ? 32 + y - (y == 32) : 31 - y + (y == 32));
  }
}

/* Writes a message and gives 1, for a failed DirectDraw call. */
static int fail(const char *what, HRESULT hr) {
  printf("ddplasma: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Draws the plasma of frame t into the locked surface desc. */
static void draw_plasma(const DDSURFACEDESC *desc, int t) {
  int x, y;
  for (y = 0; y < H; y++) {
    unsigned char *row = (unsigned char *)desc->lpSurface + (long)y * desc->lPitch;
    int a = sine[(y * 2 + t) & 255] + sine[(y + t * 3) & 255];
    for (x = 0; x < W; x++)
      row[x] = (unsigned char)(a + sine[(x + t * 2) & 255] + sine[(x * 3 - t) & 255]);
  }
}

/* Draws a ring in the sprite surface. Index 0 is the color key. */
static void draw_sprite(const DDSURFACEDESC *desc) {
  int x, y;
  for (y = 0; y < SPRITE; y++) {
    unsigned char *row = (unsigned char *)desc->lpSurface + (long)y * desc->lPitch;
    for (x = 0; x < SPRITE; x++) {
      int dx = x - SPRITE / 2, dy = y - SPRITE / 2, d = dx * dx + dy * dy;
      row[x] = (unsigned char)(d < 16 * 16 && d > 9 * 9 ? 255 : 0);
    }
  }
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE primary, back, sprite;
  LPDIRECTDRAWPALETTE pal;
  PALETTEENTRY pe[256];
  DDSURFACEDESC desc;
  DDSCAPS caps;
  DDCOLORKEY key;
  HRESULT hr;
  HWND hwnd;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i;

  make_sine();
  hwnd = SgfxCreateWindow("softgfx DirectDraw plasma", W, H);
  if (!hwnd) {
    printf("ddplasma: no window\n");
    return 1;
  }
  hr = DirectDrawCreate(NULL, &dd, NULL);
  if (FAILED(hr))
    return fail("DirectDrawCreate", hr);
  hr = dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
  if (FAILED(hr))
    return fail("SetCooperativeLevel", hr);
  hr = dd->lpVtbl->SetDisplayMode(dd, W, H, 8);
  if (FAILED(hr))
    return fail("SetDisplayMode", hr);

  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
  desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
  desc.dwBackBufferCount = 1;
  hr = dd->lpVtbl->CreateSurface(dd, &desc, &primary, NULL);
  if (FAILED(hr))
    return fail("CreateSurface (primary)", hr);
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  hr = primary->lpVtbl->GetAttachedSurface(primary, &caps, &back);
  if (FAILED(hr))
    return fail("GetAttachedSurface", hr);

  /* A palette of blues and purples for 0 to 254, and white at 255. */
  for (i = 0; i < 256; i++) {
    pe[i].peRed = (BYTE)(i < 128 ? i : 255 - i);
    pe[i].peGreen = (BYTE)(i / 4);
    pe[i].peBlue = (BYTE)(64 + i * 3 / 4);
    pe[i].peFlags = 0;
  }
  pe[255].peRed = pe[255].peGreen = pe[255].peBlue = 255;
  hr = dd->lpVtbl->CreatePalette(dd, DDPCAPS_8BIT | DDPCAPS_ALLOW256, pe, &pal, NULL);
  if (FAILED(hr))
    return fail("CreatePalette", hr);
  primary->lpVtbl->SetPalette(primary, pal);

  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN;
  desc.dwWidth = SPRITE;
  desc.dwHeight = SPRITE;
  hr = dd->lpVtbl->CreateSurface(dd, &desc, &sprite, NULL);
  if (FAILED(hr))
    return fail("CreateSurface (sprite)", hr);
  desc.dwSize = sizeof(desc);
  if (SUCCEEDED(sprite->lpVtbl->Lock(sprite, NULL, &desc, DDLOCK_WAIT, 0))) {
    draw_sprite(&desc);
    sprite->lpVtbl->Unlock(sprite, NULL);
  }
  key.dwColorSpaceLowValue = 0;
  key.dwColorSpaceHighValue = 0;
  sprite->lpVtbl->SetColorKey(sprite, DDCKEY_SRCBLT, &key);

  for (t = 0; !frames || t < frames; t++) {
    int k, sx, sy;
    if (!SgfxPumpEvents(hwnd))
      break;
    k = SgfxReadKey(hwnd);
    if (k == SGFX_KEY_ESCAPE)
      break;
    desc.dwSize = sizeof(desc);
    if (FAILED(back->lpVtbl->Lock(back, NULL, &desc, DDLOCK_WAIT, 0)))
      break;
    draw_plasma(&desc, t);
    back->lpVtbl->Unlock(back, NULL);
    sx = (W - SPRITE) / 2 + (sine[(t * 3) & 255] - 32) * 4;
    sy = (H - SPRITE) / 2 + (sine[(t * 2 + 64) & 255] - 32) * 2;
    back->lpVtbl->BltFast(back, (DWORD)sx, (DWORD)sy, sprite, NULL,
                          DDBLTFAST_SRCCOLORKEY | DDBLTFAST_WAIT);
    dd->lpVtbl->WaitForVerticalBlank(dd, DDWAITVB_BLOCKBEGIN, 0);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  sprite->lpVtbl->Release(sprite);
  pal->lpVtbl->Release(pal);
  back->lpVtbl->Release(back);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->RestoreDisplayMode(dd);
  dd->lpVtbl->Release(dd);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("ddplasma: %d frames\n", t);
  return 0;
}
