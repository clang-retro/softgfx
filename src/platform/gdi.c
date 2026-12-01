/* gdi.c - the GDI display back end, for Windows 3.0 and later (Win16)
 * and for Win32. A window is a normal window of the program. A frame is
 * sent to it with StretchDIBits.
 *
 * Windows 3.x has no top-down DIBs. Thus on Win16 this back end gives
 * the rows of a bitmap to GDI as a bottom-up DIB and mirrors the
 * destination rectangle up to down. Windows 3.x also has no DIBs with
 * 16 or 32 bits: these are changed to 24 bits in bands.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "common.h"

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

/* The window procedure of softgfx windows: keys, close and paint. */
LRESULT CALLBACK SGFX_EXPORT sgfx_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  gdi_window *w = find_window(hwnd);
  switch (msg) {
  case WM_CHAR:
    if (w)
      sgfx_keyq_push(&w->keys, (int)(wp & 0xFF));
    return 0;
  case WM_KEYDOWN: {
    int k = 0;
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

/* Shows the rectangle sr of src in the rectangle dr of the DC hdc when
 * the two sizes are different. softgfx stretches the pixels (nearest
 * pixel) into bands of rows, each at most about 32 KiB, and GDI copies
 * each band without a change of size. Wine shows an 8-bit DIB that
 * StretchDIBits stretches with the wrong colors (as RGB 3-3-2), so GDI
 * does not stretch. */
static int present_stretched(HDC hdc, const sgfx_bits *src, const sgfx_irect *sr,
                             const sgfx_irect *dr) {
  int bpp = sgfx_bytes_pp(&src->fmt), band, y, r, x;
  long row = ((long)dr->w * bpp + 3) & ~3L;
  sgfx_bits b = *src;
  sgfx_irect bs, bd;
  uint8_t *buf;
  band = (int)(32000L / row);
  if (band < 1)
    band = 1;
  if (band > dr->h)
    band = dr->h;
  buf = (uint8_t *)malloc((size_t)(row * band));
  if (!buf)
    return 0;
  b.bits = buf;
  b.pitch = row;
  b.width = dr->w;
  for (y = 0; y < dr->h; y += band) {
    int n = dr->h - y < band ? dr->h - y : band;
    for (r = 0; r < n; r++) {
      long sy = sr->y + (long)(y + r) * sr->h / dr->h;
      const uint8_t *s = src->bits + sy * src->pitch;
      uint8_t *o = buf + (long)r * row;
      for (x = 0; x < dr->w; x++, o += bpp)
        memcpy(o, s + (sr->x + (long)x * sr->w / dr->w) * bpp, (size_t)bpp);
    }
    b.height = n;
    bs.x = 0;
    bs.y = 0;
    bs.w = dr->w;
    bs.h = n;
    bd.x = dr->x;
    bd.y = dr->y + y;
    bd.w = dr->w;
    bd.h = n;
    sgfx_gdi_present_dc(hdc, &b, &bs, &bd);
  }
  free(buf);
  return 1;
}

/* Shows the rectangle sr of src in the rectangle dr of the DC hdc. */
int sgfx_gdi_present_dc(HDC hdc, const sgfx_bits *src, const sgfx_irect *sr,
                        const sgfx_irect *dr) {
  int i;
  if (sr->w != dr->w || sr->h != dr->h)
    return present_stretched(hdc, src, sr, dr);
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
