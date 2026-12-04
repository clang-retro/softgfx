/* present.c - the system part of the softgfx Direct2D render targets:
 * the window render target and the DC render target.
 *
 * On Windows, the targets use GDI: the window target sends its pixels
 * to the DC of the window, and the DC target copies the pixels of the
 * DC into a DIB section and back. This is the GDI path of Direct2D: it
 * operates where d2d1.dll is not available or cannot make a target.
 *
 * On the other systems, the window is a window of softgfx and the DC is
 * a DC of the GDI subset of softgfx (sgfx_win.h).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

/* Gives a view of the pixels of a target as a 32-bit bitmap. */
static void target_bits(const d2d_rt *rt, sgfx_bits *b) {
  memset(b, 0, sizeof(*b));
  b->bits = (uint8_t *)rt->base;
  b->pitch = (long)rt->width * 4;
  b->width = (int)rt->width;
  b->height = (int)rt->height;
  sgfx_format_default(&b->fmt, 32);
}

#ifdef SGFX_WINDOWS

/* The DIB section of a DC target or of GetDC. */
typedef struct gdi_sys {
  HDC dc;
  HBITMAP dib, old;
  uint32_t *bits;
  UINT32 w, h;
} gdi_sys;

/* Frees the DIB section of a target. */
void d2d_present_free(d2d_rt *rt) {
  gdi_sys *s = (gdi_sys *)rt->sys;
  if (!s)
    return;
  if (s->dc) {
    SelectObject(s->dc, s->old);
    DeleteDC(s->dc);
  }
  if (s->dib)
    DeleteObject(s->dib);
  free(s);
  rt->sys = NULL;
}

/* Makes the DIB section of a target with its size. Gives 0 on failure. */
static gdi_sys *dib(d2d_rt *rt) {
  gdi_sys *s = (gdi_sys *)rt->sys;
  BITMAPINFO bi;
  void *bits = NULL;
  if (s && s->w == rt->width && s->h == rt->height)
    return s;
  d2d_present_free(rt);
  s = (gdi_sys *)calloc(1, sizeof(*s));
  if (!s)
    return NULL;
  memset(&bi, 0, sizeof(bi));
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = (LONG)(rt->width ? rt->width : 1);
  bi.bmiHeader.biHeight = -(LONG)(rt->height ? rt->height : 1);
  bi.bmiHeader.biPlanes = 1;
  bi.bmiHeader.biBitCount = 32;
  bi.bmiHeader.biCompression = BI_RGB;
  s->dc = CreateCompatibleDC(NULL);
  s->dib = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
  if (!s->dc || !s->dib || !bits) {
    rt->sys = s;
    d2d_present_free(rt);
    return NULL;
  }
  s->old = (HBITMAP)SelectObject(s->dc, s->dib);
  s->bits = (uint32_t *)bits;
  s->w = rt->width;
  s->h = rt->height;
  rt->sys = s;
  return s;
}

/* Gives the size of the client area of a window. */
void d2d_window_size(HWND hwnd, UINT32 *w, UINT32 *h) {
  RECT r;
  if (!GetClientRect(hwnd, &r)) {
    *w = *h = 0;
    return;
  }
  *w = (UINT32)(r.right - r.left);
  *h = (UINT32)(r.bottom - r.top);
}

/* Shows the pixels of a window target in its client area. */
HRESULT d2d_present_hwnd(d2d_rt *rt) {
  sgfx_bits b;
  sgfx_irect sr, dr;
  UINT32 w, h;
  HDC hdc;
  int ok;
  if (!rt->width || !rt->height)
    return S_OK;
  target_bits(rt, &b);
  d2d_window_size(rt->hwnd, &w, &h);
  sr.x = sr.y = dr.x = dr.y = 0;
  sr.w = (int)rt->width;
  sr.h = (int)rt->height;
  dr.w = w ? (int)w : sr.w;
  dr.h = h ? (int)h : sr.h;
  hdc = GetDC(rt->hwnd);
  if (!hdc)
    return D2DERR_RECREATE_TARGET;
  ok = sgfx_gdi_present_dc(hdc, &b, &sr, &dr);
  ReleaseDC(rt->hwnd, hdc);
  return ok ? S_OK : D2DERR_RECREATE_TARGET;
}

/* Binds a DC target: copies the pixels of the DC into the target. */
HRESULT d2d_dc_bind(d2d_rt *rt, HDC hdc, const RECT *r) {
  gdi_sys *s;
  size_t i, n;
  rt->hdc = hdc;
  rt->dc_rect = *r;
  if (!rt->width || !rt->height)
    return S_OK;
  s = dib(rt);
  if (!s)
    return E_OUTOFMEMORY;
  BitBlt(s->dc, 0, 0, (int)rt->width, (int)rt->height, hdc, (int)r->left, (int)r->top, SRCCOPY);
  GdiFlush();
  n = (size_t)rt->width * rt->height;
  for (i = 0; i < n; i++)
    rt->base[i] = s->bits[i] | 0xFF000000u;
  return S_OK;
}

/* Writes the pixels of a DC target to its DC. */
HRESULT d2d_present_dc(d2d_rt *rt) {
  gdi_sys *s;
  if (!rt->hdc)
    return D2DERR_WRONG_STATE;
  if (!rt->width || !rt->height)
    return S_OK;
  s = dib(rt);
  if (!s)
    return E_OUTOFMEMORY;
  GdiFlush();
  memcpy(s->bits, rt->base, (size_t)rt->width * rt->height * 4);
  if (!BitBlt(rt->hdc, (int)rt->dc_rect.left, (int)rt->dc_rect.top, (int)rt->width, (int)rt->height, s->dc, 0, 0,
              SRCCOPY))
    return D2DERR_WIN32_ERROR;
  return S_OK;
}

/* Gives a DC with the pixels of the target (GDI interop). */
HRESULT d2d_gdi_get_dc(d2d_rt *rt, D2D1_DC_INITIALIZE_MODE mode, HDC *hdc) {
  gdi_sys *s;
  if (!hdc)
    return E_INVALIDARG;
  *hdc = NULL;
  if (!rt->drawing)
    return D2DERR_WRONG_STATE;
  s = dib(rt);
  if (!s)
    return E_OUTOFMEMORY;
  GdiFlush();
  if (mode == D2D1_DC_INITIALIZE_MODE_CLEAR)
    memset(s->bits, 0, (size_t)rt->width * rt->height * 4);
  else
    memcpy(s->bits, rt->px, (size_t)rt->width * rt->height * 4);
  *hdc = s->dc;
  return S_OK;
}

/* Takes the pixels back from the DC of d2d_gdi_get_dc. */
HRESULT d2d_gdi_release_dc(d2d_rt *rt, const RECT *update) {
  gdi_sys *s = (gdi_sys *)rt->sys;
  long x0 = 0, y0 = 0, x1 = (long)rt->width, y1 = (long)rt->height, x, y;
  if (!s)
    return D2DERR_WRONG_STATE;
  GdiFlush();
  if (update) {
    x0 = update->left > 0 ? update->left : 0;
    y0 = update->top > 0 ? update->top : 0;
    x1 = update->right < x1 ? update->right : x1;
    y1 = update->bottom < y1 ? update->bottom : y1;
  }
  for (y = y0; y < y1; y++)
    for (x = x0; x < x1; x++)
      rt->px[(size_t)y * rt->width + (size_t)x] = s->bits[(size_t)y * rt->width + (size_t)x] | 0xFF000000u;
  return S_OK;
}

#else /* not Windows */

/* Frees nothing: these systems keep no data. */
void d2d_present_free(d2d_rt *rt) {
  (void)rt;
}

/* Gives the size of the client area of a window of softgfx. */
void d2d_window_size(HWND hwnd, UINT32 *w, UINT32 *h) {
  int x = 0, y = 0;
  sgfx_plat_client_size((sgfx_hwnd)hwnd, &x, &y);
  *w = x > 0 ? (UINT32)x : 0;
  *h = y > 0 ? (UINT32)y : 0;
}

/* Shows the pixels of a window target in the window. */
HRESULT d2d_present_hwnd(d2d_rt *rt) {
  sgfx_bits b;
  sgfx_irect sr, dr;
  UINT32 w, h;
  if (!rt->width || !rt->height)
    return S_OK;
  target_bits(rt, &b);
  d2d_window_size(rt->hwnd, &w, &h);
  sr.x = sr.y = dr.x = dr.y = 0;
  sr.w = (int)rt->width;
  sr.h = (int)rt->height;
  dr.w = w ? (int)w : sr.w;
  dr.h = h ? (int)h : sr.h;
  return sgfx_plat_present((sgfx_hwnd)rt->hwnd, &b, &sr, &dr) ? S_OK : D2DERR_RECREATE_TARGET;
}

/* Binds a DC target. The pixels of a memory DC come into the target;
 * a window DC gives no pixels. */
HRESULT d2d_dc_bind(d2d_rt *rt, HDC hdc, const RECT *r) {
  sgfx_hwnd hwnd = NULL;
  sgfx_bits bits;
  int kind;
  if (!sgfx_dc_info)
    return E_INVALIDARG;
  kind = sgfx_dc_info(hdc, &hwnd, &bits);
  if (!kind)
    return E_INVALIDARG;
  rt->hdc = hdc;
  rt->dc_rect = *r;
  if (kind == 2) {
    UINT32 x, y;
    for (y = 0; y < rt->height; y++) {
      for (x = 0; x < rt->width; x++) {
        long sx = (long)r->left + (long)x, sy = (long)r->top + (long)y;
        uint32_t c = 0;
        if (sx >= 0 && sy >= 0 && sx < bits.width && sy < bits.height)
          c = sgfx_pixel_to_rgb(&bits.fmt, bits.pal, sgfx_get_pixel(&bits, (int)sx, (int)sy));
        rt->base[(size_t)y * rt->width + x] = c | 0xFF000000u;
      }
    }
  }
  return S_OK;
}

/* Writes the pixels of a DC target to its DC. */
HRESULT d2d_present_dc(d2d_rt *rt) {
  sgfx_hwnd hwnd = NULL;
  sgfx_bits bits, b;
  int kind;
  if (!rt->hdc || !sgfx_dc_info)
    return D2DERR_WRONG_STATE;
  if (!rt->width || !rt->height)
    return S_OK;
  kind = sgfx_dc_info(rt->hdc, &hwnd, &bits);
  if (kind == 1) {
    sgfx_irect sr, dr;
    target_bits(rt, &b);
    sr.x = sr.y = 0;
    sr.w = dr.w = (int)rt->width;
    sr.h = dr.h = (int)rt->height;
    dr.x = (int)rt->dc_rect.left;
    dr.y = (int)rt->dc_rect.top;
    return sgfx_plat_present(hwnd, &b, &sr, &dr) ? S_OK : D2DERR_RECREATE_TARGET;
  }
  if (kind == 2) {
    UINT32 x, y;
    for (y = 0; y < rt->height; y++) {
      for (x = 0; x < rt->width; x++) {
        long dx = (long)rt->dc_rect.left + (long)x, dy = (long)rt->dc_rect.top + (long)y;
        if (dx >= 0 && dy >= 0 && dx < bits.width && dy < bits.height)
          sgfx_put_pixel(&bits, (int)dx, (int)dy,
                         sgfx_rgb_to_pixel(&bits.fmt, bits.pal, rt->base[(size_t)y * rt->width + x] & 0xFFFFFFu));
      }
    }
    return S_OK;
  }
  return D2DERR_WRONG_STATE;
}

/* The GDI subset of softgfx cannot draw into a target. */
HRESULT d2d_gdi_get_dc(d2d_rt *rt, D2D1_DC_INITIALIZE_MODE mode, HDC *hdc) {
  (void)rt;
  (void)mode;
  if (hdc)
    *hdc = NULL;
  return D2DERR_TARGET_NOT_GDI_COMPATIBLE;
}

/* The GDI subset of softgfx cannot draw into a target. */
HRESULT d2d_gdi_release_dc(d2d_rt *rt, const RECT *update) {
  (void)rt;
  (void)update;
  return D2DERR_TARGET_NOT_GDI_COMPATIBLE;
}

#endif
