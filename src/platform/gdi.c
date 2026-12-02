/* gdi.c - the GDI display back end, for Windows 3.0 and later (Win16)
 * and for Win32. A window is a normal window of the program. A frame is
 * sent to it with StretchDIBits.
 *
 * Windows 3.x has no top-down DIBs. Thus on Win16 this back end gives
 * the rows of a bitmap to GDI as a bottom-up DIB and mirrors the
 * destination rectangle up to down. Windows 3.x also has no DIBs with
 * 16 or 32 bits: these are changed to 24 bits in bands.
 *
 * Input: the keys come from the messages of a softgfx window, or from
 * GetAsyncKeyState when the program has its own windows. The mouse
 * comes from GetCursorPos and GetAsyncKeyState, the wheel from the
 * messages. The joysticks come from the joystick functions of the
 * multimedia system (joyGetPosEx on Win32, joyGetPos on Win16).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "common.h"

#include <mmsystem.h>

#ifdef _WIN32
#define SGFX_EXPORT
#define SGFX_HINST ((HINSTANCE)GetModuleHandle(NULL))
#define SGFX_TOPDOWN 1
#else
/* The instance handle of the program, from the start code of the C
 * library. */
extern uint16_t __win16_hinstance;
#define SGFX_EXPORT __export
#define SGFX_HINST ((HINSTANCE)__win16_hinstance)
#define SGFX_TOPDOWN 0
#endif

#define SGFX_CLASS "softgfx"
#define SGFX_STYLE (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#define SGFX_MAX_WINDOWS 4

/* The state of one window. */
typedef struct gdi_window {
  HWND hwnd;
  int closed;
  sgfx_keyq keys;
} gdi_window;

static gdi_window windows[SGFX_MAX_WINDOWS];
static int class_done;

/* A BITMAPINFO with space for 256 colors or for 3 masks. */
static struct {
  BITMAPINFOHEADER h;
  RGBQUAD colors[256];
} bmi;

/* Gives the state of the window hwnd, or NULL. */
static gdi_window *find_window(HWND hwnd) {
  int i;
  for (i = 0; i < SGFX_MAX_WINDOWS; i++)
    if (windows[i].hwnd == hwnd && hwnd)
      return &windows[i];
  return NULL;
}

/* Sends the key of a WM_KEYDOWN or WM_KEYUP message to the input core.
 * Bits 16 to 23 of lp are the scan code; bit 24 is set for an extended
 * key (the 0xE0 prefix). */
static void gdi_key_message(LPARAM lp, int down) {
  int code = (int)((lp >> 16) & 0xFF);
  if (lp & 0x01000000L)
    code |= 0x80;
  sgfx_input_key(code, down);
}

/* Sets all the keys to up, when the window loses the focus. */
static void gdi_release_keys(void) {
  const uint8_t *keys = sgfx_input_keys();
  int i;
  for (i = 1; i < 256; i++)
    if (keys[i])
      sgfx_input_key(i, 0);
}

/* The window procedure of softgfx windows: keys, close and paint. */
LRESULT CALLBACK SGFX_EXPORT sgfx_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  gdi_window *w = find_window(hwnd);
  switch (msg) {
  case WM_CHAR:
    if (w)
      sgfx_keyq_push(&w->keys, (int)(wp & 0xFF));
    return 0;
  case WM_KEYUP:
  case WM_SYSKEYUP:
    gdi_key_message(lp, 0);
    return msg == WM_SYSKEYUP ? DefWindowProc(hwnd, msg, wp, lp) : 0;
  case WM_SYSKEYDOWN:
    gdi_key_message(lp, 1);
    return DefWindowProc(hwnd, msg, wp, lp);
  case 0x020A: /* WM_MOUSEWHEEL */
    sgfx_input_mouse_move(0, 0, (short)HIWORD(wp));
    return 0;
  case WM_KILLFOCUS:
    gdi_release_keys();
    return 0;
  case WM_KEYDOWN: {
    int k = 0;
    gdi_key_message(lp, 1);
    switch (wp) {
    case VK_LEFT:
      k = SGFX_KEY_LEFT;
      break;
    case VK_RIGHT:
      k = SGFX_KEY_RIGHT;
      break;
    case VK_UP:
      k = SGFX_KEY_UP;
      break;
    case VK_DOWN:
      k = SGFX_KEY_DOWN;
      break;
    default:
      break;
    }
    if (w && k)
      sgfx_keyq_push(&w->keys, k);
    return 0;
  }
  case WM_CLOSE:
    if (w)
      w->closed = 1;
    return 0;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    BeginPaint(hwnd, &ps);
    EndPaint(hwnd, &ps);
    return 0;
  }
  default:
    return DefWindowProc(hwnd, msg, wp, lp);
  }
}

/* Gives the outer size of a window with a client area of width x
 * height. */
static void outer_size(int width, int height, int *ow, int *oh) {
  RECT r;
  r.left = 0;
  r.top = 0;
  r.right = width;
  r.bottom = height;
  AdjustWindowRect(&r, SGFX_STYLE, FALSE);
  *ow = (int)(r.right - r.left);
  *oh = (int)(r.bottom - r.top);
}

/* Makes and shows a window with a client area of width x height. */
sgfx_hwnd sgfx_plat_create_window(const char *title, int width, int height) {
  gdi_window *w = find_window(0);
  int ow, oh, i;
  HWND hwnd;
  for (i = 0; i < SGFX_MAX_WINDOWS && !w; i++)
    if (!windows[i].hwnd)
      w = &windows[i];
  if (!w)
    return 0;
  if (!class_done) {
    WNDCLASS wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = sgfx_wndproc;
    wc.hInstance = SGFX_HINST;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = SGFX_CLASS;
    if (!RegisterClass(&wc))
      return 0;
    class_done = 1;
  }
  outer_size(width, height, &ow, &oh);
  hwnd = CreateWindow(SGFX_CLASS, title ? title : "softgfx", SGFX_STYLE, CW_USEDEFAULT,
                      CW_USEDEFAULT, ow, oh, 0, 0, SGFX_HINST, NULL);
  if (!hwnd)
    return 0;
  memset(w, 0, sizeof(*w));
  w->hwnd = hwnd;
  ShowWindow(hwnd, SW_SHOW);
  UpdateWindow(hwnd);
  return hwnd;
}

/* Destroys a window of sgfx_plat_create_window. */
void sgfx_plat_destroy_window(sgfx_hwnd hwnd) {
  gdi_window *w = find_window(hwnd);
  DestroyWindow(hwnd);
  if (w)
    w->hwnd = 0;
}

/* Sends the waiting messages to the window procedures. Gives 0 when the
 * user closed the window. */
int sgfx_plat_pump(sgfx_hwnd hwnd) {
  MSG msg;
  gdi_window *w = find_window(hwnd);
  while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }
  return w ? !w->closed : 1;
}

/* Gives the next key of a softgfx window, or 0. */
int sgfx_plat_read_key(sgfx_hwnd hwnd) {
  gdi_window *w = find_window(hwnd);
  return w ? sgfx_keyq_pop(&w->keys) : 0;
}

/* Gives the size of the client area. */
void sgfx_plat_client_size(sgfx_hwnd hwnd, int *width, int *height) {
  RECT r;
  GetClientRect(hwnd, &r);
  *width = (int)(r.right - r.left);
  *height = (int)(r.bottom - r.top);
}

/* Fills the header of bmi for a DIB of width x height pixels with bpp
 * bits. A negative height is a top-down DIB. */
static void fill_header(long width, long height, int bpp) {
  memset(&bmi.h, 0, sizeof(bmi.h));
  bmi.h.biSize = sizeof(BITMAPINFOHEADER);
  bmi.h.biWidth = width;
  bmi.h.biHeight = height;
  bmi.h.biPlanes = 1;
  bmi.h.biBitCount = (WORD)bpp;
  bmi.h.biCompression = BI_RGB;
}

/* Sends the rows sy to sy + sh - 1 of a DIB to the rectangle (dx, dy,
 * dw, dh) of hdc. bits is row 0 (the top row) of the DIB, with rows
 * rows. When bottom_up is not 0, bits is the bottom row in memory and
 * the rows go up: this is the normal DIB of GDI. */
static void send_dib(HDC hdc, int dx, int dy, int dw, int dh, const void *bits, int rows, int sx,
                     int sy, int sw, int sh, int bottom_up) {
  if (bottom_up) {
    bmi.h.biHeight = rows;
    StretchDIBits(hdc, dx, dy, dw, dh, sx, rows - sy - sh, sw, sh, (void FAR *)bits,
                  (BITMAPINFO FAR *)&bmi, DIB_RGB_COLORS, SRCCOPY);
    return;
  }
#if SGFX_TOPDOWN
  bmi.h.biHeight = -rows;
  /* In a top-down DIB, the source y of StretchDIBits is from the
   * bottom row. */
  StretchDIBits(hdc, dx, dy, dw, dh, sx, rows - sy - sh, sw, sh, bits, (BITMAPINFO *)&bmi,
                DIB_RGB_COLORS, SRCCOPY);
#else
  /* GDI reads the rows as a bottom-up DIB: row 0 is at the bottom.
   * The negative destination height mirrors it up to down. */
  bmi.h.biHeight = rows;
  StretchDIBits(hdc, dx, dy + dh, dw, -dh, sx, sy, sw, sh, (void FAR *)bits, (BITMAPINFO FAR *)&bmi,
                DIB_RGB_COLORS, SRCCOPY);
#endif
}

/* Gives 1 when GDI can take the format f directly as a DIB. */
static int native_format(const sgfx_format *f) {
  if (f->bpp == 8)
    return 1;
  if (f->bpp == 24)
    return f->rmask == 0xFF0000UL && f->gmask == 0xFF00 && f->bmask == 0xFF;
#ifdef _WIN32
  return f->bpp == 16 || f->bpp == 32;
#else
  return 0;
#endif
}

/* Shows the rectangle sr of src in the rectangle dr of the DC hdc. */
int sgfx_gdi_present_dc(HDC hdc, const sgfx_bits *src, const sgfx_irect *sr,
                        const sgfx_irect *dr) {
  int i;
  if (native_format(&src->fmt)) {
    int bpp = src->fmt.bpp;
    long pitch = src->pitch < 0 ? -src->pitch : src->pitch;
    const uint8_t *base = src->bits;
    if (src->pitch < 0)
      base += (long)(src->height - 1) * src->pitch;
    fill_header(pitch / sgfx_bytes_pp(&src->fmt), src->height, bpp);
    if (bpp == 8) {
      for (i = 0; i < 256; i++) {
        bmi.colors[i].rgbRed = src->pal ? src->pal[i].r : (BYTE)i;
        bmi.colors[i].rgbGreen = src->pal ? src->pal[i].g : (BYTE)i;
        bmi.colors[i].rgbBlue = src->pal ? src->pal[i].b : (BYTE)i;
        bmi.colors[i].rgbReserved = 0;
      }
    }
#ifdef _WIN32
    if (bpp == 16 || bpp == 32) {
      DWORD *m = (DWORD *)bmi.colors;
      bmi.h.biCompression = BI_BITFIELDS;
      m[0] = src->fmt.rmask;
      m[1] = src->fmt.gmask;
      m[2] = src->fmt.bmask;
    }
#endif
    send_dib(hdc, dr->x, dr->y, dr->w, dr->h, base, src->height, sr->x, sr->y, sr->w, sr->h,
             src->pitch < 0);
  } else {
    /* Change bands of rows to 24 bits, each at most about 32 KiB. */
    long row = ((long)sr->w * 3 + 3) & ~3L;
    int band = (int)(32000L / row), y;
    uint8_t *buf;
    if (band < 1)
      band = 1;
    if (band > sr->h)
      band = sr->h;
    buf = (uint8_t *)malloc((size_t)(row * band));
    if (!buf)
      return 0;
    for (y = 0; y < sr->h; y += band) {
      int n = sr->h - y < band ? sr->h - y : band, r, x;
      int d0 = (int)((long)y * dr->h / sr->h), d1 = (int)((long)(y + n) * dr->h / sr->h);
      for (r = 0; r < n; r++) {
        uint8_t *o = buf + (long)r * row;
        for (x = 0; x < sr->w; x++, o += 3) {
          uint32_t v = sgfx_pixel_to_rgb(&src->fmt, src->pal,
                                         sgfx_get_pixel(src, sr->x + x, sr->y + y + r));
          o[0] = (uint8_t)v;
          o[1] = (uint8_t)(v >> 8);
          o[2] = (uint8_t)(v >> 16);
        }
      }
      fill_header(sr->w, n, 24);
      if (d1 > d0)
        send_dib(hdc, dr->x, dr->y + d0, dr->w, d1 - d0, buf, n, 0, 0, sr->w, n, 0);
    }
    free(buf);
  }
  return 1;
}

/* Shows the rectangle sr of src in the rectangle dr of the client area
 * of the window. */
int sgfx_plat_present(sgfx_hwnd hwnd, const sgfx_bits *src, const sgfx_irect *sr,
                      const sgfx_irect *dr) {
  HDC hdc = GetDC(hwnd);
  int ok;
  if (!hdc)
    return 0;
  ok = sgfx_gdi_present_dc(hdc, src, sr, dr);
  ReleaseDC(hwnd, hdc);
  return ok;
}

/* Changes the client area of the window to the size of the mode. */
int sgfx_plat_set_mode(sgfx_hwnd hwnd, int width, int height, int bpp) {
  int ow, oh;
  (void)bpp;
  outer_size(width, height, &ow, &oh);
  SetWindowPos(hwnd, 0, 0, 0, ow, oh, SWP_NOMOVE | SWP_NOZORDER);
  return 1;
}

/* Does nothing: the window keeps the size of the last mode. */
void sgfx_plat_restore_mode(sgfx_hwnd hwnd) {
  (void)hwnd;
}

/* Gives the window display modes: on Win16 only 8 bits, because a
 * surface is at most 64 KiB there. */
void sgfx_plat_enum_modes(int (*cb)(void *ctx, int width, int height, int bpp), void *ctx) {
#ifdef _WIN32
  sgfx_enum_window_modes(cb, ctx, 32);
#else
  sgfx_enum_window_modes(cb, ctx, 8);
#endif
}

/* Gives the size and the bits of the screen. */
void sgfx_plat_display_mode(int *width, int *height, int *bpp) {
  HDC hdc = GetDC(0);
  *width = GetDeviceCaps(hdc, HORZRES);
  *height = GetDeviceCaps(hdc, VERTRES);
  *bpp = GetDeviceCaps(hdc, BITSPIXEL) * GetDeviceCaps(hdc, PLANES);
  ReleaseDC(0, hdc);
}

/* Waits to the next 1/60 second. Windows 3.x does not tell the vertical
 * blank. */
void sgfx_plat_wait_vblank(void) {
  unsigned long t = sgfx_plat_ticks();
  unsigned long next = (t / 17 + 1) * 17;
#ifdef _WIN32
  Sleep((DWORD)(next - t));
#else
  while (sgfx_plat_ticks() < next)
    ;
#endif
}

/* Gives the milliseconds since Windows started. */
unsigned long sgfx_plat_ticks(void) {
  return (unsigned long)GetTickCount();
}

/* Gives "gdi". */
const char *sgfx_plat_name(void) {
  return "gdi";
}

/* The GDI back end does not keep the frame. Gives 0. */
int sgfx_plat_frame(sgfx_hwnd hwnd, const uint32_t **pixels, int *width, int *height) {
  (void)hwnd;
  (void)pixels;
  (void)width;
  (void)height;
  return 0;
}

/* The virtual key of each key code, for GetAsyncKeyState. 0 is no key.
 * The left keys of Shift, Ctrl and Alt are special: see gdi_poll_keys. */
static const unsigned char vk_of_dik[256] = {
    /* 0x00 */ 0, 0x1B, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0xBD, 0xBB, 0x08, 0x09,
    /* 0x10 */ 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', 0xDB, 0xDD, 0x0D, 0xA2, 'A', 'S',
    /* 0x20 */ 'D', 'F', 'G', 'H', 'J', 'K', 'L', 0xBA, 0xDE, 0xC0, 0xA0, 0xDC, 'Z', 'X', 'C', 'V',
    /* 0x30 */ 'B', 'N', 'M', 0xBC, 0xBE, 0xBF, 0xA1, 0x6A, 0xA4, 0x20, 0x14, 0x70, 0x71, 0x72,
    0x73, 0x74,
    /* 0x40 */ 0x75, 0x76, 0x77, 0x78, 0x79, 0x90, 0x91, 0x67, 0x68, 0x69, 0x6D, 0x64, 0x65, 0x66,
    0x6B, 0x61,
    /* 0x50 */ 0x62, 0x63, 0x60, 0x6E, 0, 0, 0xE2, 0x7A, 0x7B, 0, 0, 0, 0, 0, 0, 0,
    /* 0x60 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    /* 0x70 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    /* 0x80 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    /* 0x90 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xA3, 0, 0,
    /* 0xA0 */ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    /* 0xB0 */ 0, 0, 0, 0, 0, 0x6F, 0, 0x2C, 0xA5, 0, 0, 0, 0, 0, 0, 0,
    /* 0xC0 */ 0, 0, 0, 0, 0, 0x13, 0, 0x24, 0x26, 0x21, 0, 0x25, 0, 0x27, 0, 0x23,
    /* 0xD0 */ 0x28, 0x22, 0x2D, 0x2E, 0, 0, 0, 0, 0, 0, 0, 0x5B, 0x5C, 0x5D, 0, 0,
};

/* Gives 1 when a softgfx window exists: its messages give the keys. */
static int gdi_have_window(void) {
  int i;
  for (i = 0; i < SGFX_MAX_WINDOWS; i++)
    if (windows[i].hwnd)
      return 1;
  return 0;
}

/* Gives 1 when the virtual key vk is down. A key that went down and up
 * after the last call also gives 1 in *tap. */
static int gdi_vk_down(int vk, int *tap) {
  short v = (short)GetAsyncKeyState(vk);
  *tap = (v & 1) != 0;
  return (v & 0x8000) != 0;
}

/* Reads the keys with GetAsyncKeyState. Windows 95 does not tell the
 * left and the right Shift, Ctrl and Alt keys apart: then the generic
 * key gives the left key. */
static void gdi_poll_keys(void) {
  static const int pairs[3][3] = {
      {0x2A, 0x36, 0x10}, /* DIK_LSHIFT, DIK_RSHIFT, VK_SHIFT */
      {0x1D, 0x9D, 0x11}, /* DIK_LCONTROL, DIK_RCONTROL, VK_CONTROL */
      {0x38, 0xB8, 0x12}, /* DIK_LMENU, DIK_RMENU, VK_MENU */
  };
  const uint8_t *keys = sgfx_input_keys();
  int code, i, tap;
  for (code = 1; code < 256; code++) {
    int down;
    if (!vk_of_dik[code] || code == 0x2A || code == 0x36 || code == 0x1D || code == 0x9D ||
        code == 0x38 || code == 0xB8)
      continue;
    down = gdi_vk_down(vk_of_dik[code], &tap);
    if (!down && tap && !keys[code]) {
      sgfx_input_key(code, 1);
      sgfx_input_key(code, 0);
    } else {
      sgfx_input_key(code, down);
    }
  }
  for (i = 0; i < 3; i++) {
    int l = gdi_vk_down(vk_of_dik[pairs[i][0]], &tap);
    int r = gdi_vk_down(vk_of_dik[pairs[i][1]], &tap);
    if (!l && !r && gdi_vk_down(pairs[i][2], &tap))
      l = 1;
    sgfx_input_key(pairs[i][0], l);
    sgfx_input_key(pairs[i][1], r);
  }
}

/* The last position of the cursor. */
static POINT cursor;
static int have_cursor;

/* Reads the mouse: the movement of the cursor and the buttons. */
static void gdi_poll_mouse(void) {
  static const int vk[3] = {0x01, 0x02, 0x04}; /* left, right, middle */
  POINT p;
  int b;
  GetCursorPos(&p);
  if (have_cursor)
    sgfx_input_mouse_move(p.x - cursor.x, p.y - cursor.y, 0);
  cursor = p;
  have_cursor = 1;
  for (b = 0; b < 3; b++) {
    int tap, down = gdi_vk_down(vk[b], &tap);
    sgfx_input_mouse_button(b, down);
  }
}

/* The joysticks of the multimedia system: their ranges. */
#define GDI_JOY 2
static int joy_ok[GDI_JOY];
static long joy_min[GDI_JOY][6], joy_max[GDI_JOY][6];

/* Gives the position -32768 to 32767 of v in the range lo to hi. */
static long joy_axis_value(unsigned long v, long lo, long hi) {
  if (hi <= lo)
    return 0;
  return (long)(((double)(long)v - (double)lo) * 65535.0 / (double)(hi - lo) - 32768.0);
}

/* Finds the joysticks. */
static void gdi_joy_open(void) {
  UINT j;
  for (j = 0; j < GDI_JOY; j++) {
    JOYCAPS caps;
    int axes;
    joy_ok[j] = 0;
    if (joyGetDevCaps(j, &caps, sizeof(caps)) != JOYERR_NOERROR)
      continue;
#ifdef _WIN32
    {
      JOYINFOEX info;
      memset(&info, 0, sizeof(info));
      info.dwSize = sizeof(info);
      info.dwFlags = JOY_RETURNALL;
      if (joyGetPosEx(j, &info) != JOYERR_NOERROR)
        continue;
    }
    axes = (int)caps.wNumAxes;
    if (axes > 6)
      axes = 6;
    joy_min[j][3] = (long)caps.wRmin;
    joy_max[j][3] = (long)caps.wRmax;
    joy_min[j][4] = (long)caps.wUmin;
    joy_max[j][4] = (long)caps.wUmax;
    joy_min[j][5] = (long)caps.wVmin;
    joy_max[j][5] = (long)caps.wVmax;
#else
    {
      JOYINFO info;
      if (joyGetPos(j, &info) != JOYERR_NOERROR)
        continue;
    }
    axes = 3;
#endif
    joy_min[j][0] = (long)caps.wXmin;
    joy_max[j][0] = (long)caps.wXmax;
    joy_min[j][1] = (long)caps.wYmin;
    joy_max[j][1] = (long)caps.wYmax;
    joy_min[j][2] = (long)caps.wZmin;
    joy_max[j][2] = (long)caps.wZmax;
    if (axes < 2)
      axes = 2;
    joy_ok[j] = 1;
#ifdef _WIN32
    sgfx_input_joy_attach((int)j, "Joystick", axes, (int)caps.wNumButtons,
                          (caps.wCaps & JOYCAPS_HASPOV) ? 1 : 0);
#else
    sgfx_input_joy_attach((int)j, "Joystick", axes, 4, 0);
#endif
  }
}

/* Reads the joysticks. */
static void gdi_joy_poll(void) {
  int j, i;
  for (j = 0; j < GDI_JOY; j++) {
    if (!joy_ok[j])
      continue;
#ifdef _WIN32
    {
      JOYINFOEX info;
      unsigned long pos[6];
      memset(&info, 0, sizeof(info));
      info.dwSize = sizeof(info);
      info.dwFlags = JOY_RETURNALL;
      if (joyGetPosEx((UINT)j, &info) != JOYERR_NOERROR)
        continue;
      pos[0] = info.dwXpos;
      pos[1] = info.dwYpos;
      pos[2] = info.dwZpos;
      pos[3] = info.dwRpos;
      pos[4] = info.dwUpos;
      pos[5] = info.dwVpos;
      for (i = 0; i < 6; i++)
        sgfx_input_joy_axis(j, i, joy_axis_value(pos[i], joy_min[j][i], joy_max[j][i]));
      for (i = 0; i < 32; i++)
        sgfx_input_joy_button(j, i, (info.dwButtons >> i) & 1);
      sgfx_input_joy_pov(j, 0, info.dwPOV == 0xFFFF ? -1 : (long)info.dwPOV);
    }
#else
    {
      JOYINFO info;
      if (joyGetPos((UINT)j, &info) != JOYERR_NOERROR)
        continue;
      sgfx_input_joy_axis(j, 0, joy_axis_value(info.wXpos, joy_min[j][0], joy_max[j][0]));
      sgfx_input_joy_axis(j, 1, joy_axis_value(info.wYpos, joy_min[j][1], joy_max[j][1]));
      sgfx_input_joy_axis(j, 2, joy_axis_value(info.wZpos, joy_min[j][2], joy_max[j][2]));
      for (i = 0; i < 4; i++)
        sgfx_input_joy_button(j, i, (info.wButtons >> i) & 1);
    }
#endif
  }
}

/* Starts the input devices: finds the joysticks. */
void sgfx_plat_input_open(void) {
  have_cursor = 0;
  gdi_joy_open();
}

/* Stops the input devices. */
void sgfx_plat_input_close(void) {
}

/* Reads the keyboard, the mouse and the joysticks. */
void sgfx_plat_input_poll(sgfx_hwnd hwnd) {
  MSG msg;
  (void)hwnd;
  if (gdi_have_window()) {
    /* The messages of the softgfx windows give the keys. */
    while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }
  } else {
    gdi_poll_keys();
  }
  gdi_poll_mouse();
  gdi_joy_poll();
}
