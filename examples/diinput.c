/* diinput.c - a DirectInput example for all the platforms of softgfx.
 *
 * It shows the state of the keyboard as a grid of 256 cells (one cell
 * for each key code), a cursor that the mouse moves, the mouse buttons,
 * and the first joystick when there is one. It writes each key change
 * from the buffer of the keyboard. Push Esc to stop.
 *
 *   diinput [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "diinput: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ddraw.h>
#include <dinput.h>
#include <softgfx.h>

#define W 320
#define H 200

/* The colors of the palette. */
#define C_BACK 0
#define C_CELL 1
#define C_KEY 2
#define C_CURSOR 3
#define C_BUTTON 4
#define C_FRAME 5

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("diinput: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Fills a rectangle of the locked surface desc with color c. */
static void fill(const DDSURFACEDESC *desc, int x, int y, int w, int h, int c) {
  int i;
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (x + w > W)
    w = W - x;
  if (y + h > H)
    h = H - y;
  for (i = 0; i < h; i++)
    memset((unsigned char *)desc->lpSurface + (long)(y + i) * desc->lPitch + x, c, (size_t)w);
}

/* Remembers the GUID of the first joystick. */
static BOOL CALLBACK first_joystick(LPCDIDEVICEINSTANCEA info, LPVOID ctx) {
  *(GUID *)ctx = info->guidInstance;
  printf("diinput: joystick \"%s\"\n", info->tszProductName);
  return DIENUM_STOP;
}

/* Makes a device with a data format and the non-exclusive foreground
 * level. Gives NULL on failure. */
static LPDIRECTINPUTDEVICEA make_device(LPDIRECTINPUTA di, REFGUID guid, LPCDIDATAFORMAT df,
                                       HWND hwnd) {
  LPDIRECTINPUTDEVICEA dev;
  HRESULT hr = di->lpVtbl->CreateDevice(di, guid, &dev, NULL);
  if (FAILED(hr)) {
    fail("CreateDevice", hr);
    return NULL;
  }
  if (FAILED(hr = dev->lpVtbl->SetDataFormat(dev, df)) ||
      FAILED(hr = dev->lpVtbl->SetCooperativeLevel(dev, hwnd,
                                                   DISCL_NONEXCLUSIVE | DISCL_FOREGROUND))) {
    fail("SetDataFormat", hr);
    dev->lpVtbl->Release(dev);
    return NULL;
  }
  return dev;
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE primary, back;
  LPDIRECTDRAWPALETTE pal;
  LPDIRECTINPUTA di;
  LPDIRECTINPUTDEVICEA kb, mouse, joy = NULL;
  LPDIRECTINPUTDEVICE2A joy2 = NULL;
  PALETTEENTRY pe[256];
  DDSURFACEDESC desc;
  DDSCAPS caps;
  DIPROPDWORD buf;
  GUID joy_guid;
  HRESULT hr;
  HWND hwnd;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, i, quit = 0;
  long cx = W / 2, cy = 150;

  hwnd = SgfxCreateWindow("diinput", W, H);
  if (!hwnd) {
    printf("diinput: no window\n");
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
    return fail("CreateSurface", hr);
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  hr = primary->lpVtbl->GetAttachedSurface(primary, &caps, &back);
  if (FAILED(hr))
    return fail("GetAttachedSurface", hr);
  memset(pe, 0, sizeof(pe));
  pe[C_BACK].peBlue = 48;
  pe[C_CELL].peRed = pe[C_CELL].peGreen = pe[C_CELL].peBlue = 72;
  pe[C_KEY].peRed = 255;
  pe[C_KEY].peGreen = 208;
  pe[C_CURSOR].peRed = pe[C_CURSOR].peGreen = pe[C_CURSOR].peBlue = 255;
  pe[C_BUTTON].peRed = 224;
  pe[C_BUTTON].peGreen = 48;
  pe[C_FRAME].peGreen = 160;
  pe[C_FRAME].peBlue = 96;
  hr = dd->lpVtbl->CreatePalette(dd, DDPCAPS_8BIT | DDPCAPS_ALLOW256, pe, &pal, NULL);
  if (FAILED(hr))
    return fail("CreatePalette", hr);
  primary->lpVtbl->SetPalette(primary, pal);

  hr = DirectInputCreate(NULL, DIRECTINPUT_VERSION, &di, NULL);
  if (FAILED(hr))
    return fail("DirectInputCreate", hr);
  kb = make_device(di, &GUID_SysKeyboard, &c_dfDIKeyboard, hwnd);
  mouse = make_device(di, &GUID_SysMouse, &c_dfDIMouse, hwnd);
  if (!kb || !mouse)
    return 1;
  memset(&joy_guid, 0, sizeof(joy_guid));
  di->lpVtbl->EnumDevices(di, DIDEVTYPE_JOYSTICK, first_joystick, &joy_guid, DIEDFL_ATTACHEDONLY);
  if (joy_guid.Data1)
    joy = make_device(di, &joy_guid, &c_dfDIJoystick, hwnd);
  buf.diph.dwSize = sizeof(buf);
  buf.diph.dwHeaderSize = sizeof(buf.diph);
  buf.diph.dwObj = 0;
  buf.diph.dwHow = DIPH_DEVICE;
  buf.dwData = 32;
  kb->lpVtbl->SetProperty(kb, DIPROP_BUFFERSIZE, &buf.diph);
  kb->lpVtbl->Acquire(kb);
  mouse->lpVtbl->Acquire(mouse);
  if (joy) {
    joy->lpVtbl->QueryInterface(joy, &IID_IDirectInputDevice2A, (LPVOID *)&joy2);
    joy->lpVtbl->Acquire(joy);
  }

  for (t = 0; (!frames || t < frames) && !quit; t++) {
    DIDEVICEOBJECTDATA data[32];
    DIMOUSESTATE ms;
    DIJOYSTATE js;
    BYTE keys[256];
    DWORD n = 32;
    if (!SgfxPumpEvents(hwnd))
      break;
    if (SUCCEEDED(kb->lpVtbl->GetDeviceData(kb, sizeof(data[0]), data, &n, 0))) {
      for (i = 0; i < (int)n; i++) {
        printf("diinput: key 0x%02lx %s\n", (unsigned long)data[i].dwOfs,
               (data[i].dwData & 0x80) ? "down" : "up");
        if (data[i].dwOfs == DIK_ESCAPE && (data[i].dwData & 0x80))
          quit = 1;
      }
      fflush(stdout);
    }
    if (FAILED(kb->lpVtbl->GetDeviceState(kb, sizeof(keys), keys)))
      memset(keys, 0, sizeof(keys));
    if (FAILED(mouse->lpVtbl->GetDeviceState(mouse, sizeof(ms), &ms)))
      memset(&ms, 0, sizeof(ms));
    cx += ms.lX;
    cy += ms.lY;
    cx = cx < 0 ? 0 : cx >= W ? W - 1 : cx;
    cy = cy < 0 ? 0 : cy >= H ? H - 1 : cy;

    desc.dwSize = sizeof(desc);
    if (FAILED(back->lpVtbl->Lock(back, NULL, &desc, DDLOCK_WAIT, 0)))
      break;
    fill(&desc, 0, 0, W, H, C_BACK);
    /* The keyboard: 32 x 8 cells, the key codes in rows. */
    for (i = 0; i < 256; i++)
      fill(&desc, 16 + (i & 31) * 9, 16 + (i >> 5) * 9, 8, 8, keys[i] ? C_KEY : C_CELL);
    /* The mouse buttons. */
    for (i = 0; i < 4; i++)
      fill(&desc, 16 + i * 12, 100, 10, 10, ms.rgbButtons[i] ? C_BUTTON : C_CELL);
    /* The joystick: a frame and its position. */
    if (joy2 && SUCCEEDED(joy2->lpVtbl->Poll(joy2)) &&
        SUCCEEDED(joy->lpVtbl->GetDeviceState(joy, sizeof(js), &js))) {
      fill(&desc, 240, 100, 64, 64, C_FRAME);
      fill(&desc, 240 + (int)(js.lX * 60 / 65535), 100 + (int)(js.lY * 60 / 65535), 4, 4,
           C_CURSOR);
      for (i = 0; i < 4; i++)
        fill(&desc, 240 + i * 12, 170, 10, 10, js.rgbButtons[i] ? C_BUTTON : C_CELL);
    }
    /* The cursor. */
    fill(&desc, (int)cx - 6, (int)cy, 13, 1, C_CURSOR);
    fill(&desc, (int)cx, (int)cy - 6, 1, 13, C_CURSOR);
    back->lpVtbl->Unlock(back, NULL);
    dd->lpVtbl->WaitForVerticalBlank(dd, DDWAITVB_BLOCKBEGIN, 0);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  if (joy2)
    joy2->lpVtbl->Release(joy2);
  if (joy)
    joy->lpVtbl->Release(joy);
  mouse->lpVtbl->Release(mouse);
  kb->lpVtbl->Release(kb);
  di->lpVtbl->Release(di);
  pal->lpVtbl->Release(pal);
  back->lpVtbl->Release(back);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->RestoreDisplayMode(dd);
  dd->lpVtbl->Release(dd);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("diinput: %d frames\n", t);
  return 0;
}
