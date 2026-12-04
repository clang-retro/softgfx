/* minigdi.c - the GDI subset of softgfx for the systems without GDI
 * (Unix, Mac OS X, DOS). It gives the DCs, bitmaps, palettes and
 * pattern brushes that WinG needs, as declared in sgfx_win.h.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "wing_int.h"

#ifdef SGFX_WINDOWS
#error "minigdi.c is for the systems without GDI; use wing_gdi.c on Windows"
#endif

/* The types of GDI objects. */
enum { OBJ_BITMAP_T = 1, OBJ_PALETTE_T, OBJ_BRUSH_T };

struct sgfx_gdiobj {
  int type;
  sgfx_dib *dib;      /* OBJ_BITMAP_T */
  int count;          /* OBJ_PALETTE_T: number of entries */
  PALETTEENTRY *pal;  /* OBJ_PALETTE_T */
  uint8_t pattern[64]; /* OBJ_BRUSH_T: the 8 x 8 halftone indices */
  uint32_t rgb[64];    /* OBJ_BRUSH_T: the same pattern as 0x00RRGGBB */
};

struct sgfx_dc {
  HWND hwnd; /* a window DC, or NULL for a memory DC */
  HBITMAP bitmap;
  HBRUSH brush;
  HPALETTE palette;
};

/* The default bitmap of a new memory DC, as in GDI. It has no pixels,
 * and DeleteObject does not destroy it. */
static struct sgfx_gdiobj stock_bitmap = {OBJ_BITMAP_T, NULL, 0, NULL, {0}, {0}};

/* Gives the window of a window DC, or the pixels of the bitmap of a
 * memory DC, for the DC render target of Direct2D. */
static int dc_info(void *hdc, sgfx_hwnd *hwnd, sgfx_bits *bits) {
  HDC dc = (HDC)hdc;
  if (!dc)
    return 0;
  if (dc->hwnd) {
    *hwnd = (sgfx_hwnd)dc->hwnd;
    return 1;
  }
  if (dc->bitmap && dc->bitmap->dib) {
    *bits = dc->bitmap->dib->bits;
    return 2;
  }
  return 0;
}

/* Gives the DC of a window. */
HDC WINAPI GetDC(HWND hwnd) {
  HDC dc;
  sgfx_dc_info = dc_info;
  if (!hwnd)
    return NULL;
  dc = (HDC)calloc(1, sizeof(*dc));
  if (dc)
    dc->hwnd = hwnd;
  return dc;
}

/* Releases a DC from GetDC. */
int WINAPI ReleaseDC(HWND hwnd, HDC hdc) {
  (void)hwnd;
  if (!hdc || !hdc->hwnd)
    return 0;
  free(hdc);
  return 1;
}

/* Makes a memory DC. It holds the default bitmap. */
HDC WINAPI CreateCompatibleDC(HDC hdc) {
  HDC dc = (HDC)calloc(1, sizeof(struct sgfx_dc));
  (void)hdc;
  sgfx_dc_info = dc_info;
  if (dc)
    dc->bitmap = &stock_bitmap;
  return dc;
}

/* Destroys a memory DC. The objects that it holds stay. */
BOOL WINAPI DeleteDC(HDC hdc) {
  if (!hdc || hdc->hwnd)
    return FALSE;
  free(hdc);
  return TRUE;
}

/* Selects a bitmap or a brush into a DC and gives the old one. */
HGDIOBJ WINAPI SelectObject(HDC hdc, HGDIOBJ obj) {
  HGDIOBJ old;
  if (!hdc || !obj)
    return NULL;
  switch (obj->type) {
  case OBJ_BITMAP_T:
    if (hdc->hwnd)
      return NULL;
    old = hdc->bitmap;
    hdc->bitmap = obj;
    return old;
  case OBJ_BRUSH_T:
    old = hdc->brush;
    hdc->brush = obj;
    return old;
  default:
    return NULL;
  }
}

/* Destroys a bitmap, a brush or a palette. */
BOOL WINAPI DeleteObject(HGDIOBJ obj) {
  if (!obj || obj == &stock_bitmap)
    return FALSE;
  if (obj->type == OBJ_BITMAP_T)
    sgfx_dib_free(obj->dib);
  free(obj->pal);
  free(obj);
  return TRUE;
}

/* Makes a logical palette. */
HPALETTE WINAPI CreatePalette(const LOGPALETTE *lp) {
  HGDIOBJ p;
  if (!lp || lp->palNumEntries == 0)
    return NULL;
  p = (HGDIOBJ)calloc(1, sizeof(*p));
  if (!p)
    return NULL;
  p->pal = (PALETTEENTRY *)malloc(lp->palNumEntries * sizeof(PALETTEENTRY));
  if (!p->pal) {
    free(p);
    return NULL;
  }
  p->type = OBJ_PALETTE_T;
  p->count = lp->palNumEntries;
  memcpy(p->pal, lp->palPalEntry, lp->palNumEntries * sizeof(PALETTEENTRY));
  return p;
}

/* Gives entries of a palette. */
UINT WINAPI GetPaletteEntries(HPALETTE pal, UINT start, UINT count, LPPALETTEENTRY out) {
  if (!pal || pal->type != OBJ_PALETTE_T || start >= (UINT)pal->count)
    return 0;
  if (!out)
    return (UINT)pal->count;
  if (count > (UINT)pal->count - start)
    count = (UINT)pal->count - start;
  memcpy(out, pal->pal + start, count * sizeof(PALETTEENTRY));
  return count;
}

/* Changes entries of a palette. */
UINT WINAPI SetPaletteEntries(HPALETTE pal, UINT start, UINT count, const PALETTEENTRY *in) {
  if (!pal || pal->type != OBJ_PALETTE_T || !in || start >= (UINT)pal->count)
    return 0;
  if (count > (UINT)pal->count - start)
    count = (UINT)pal->count - start;
  memcpy(pal->pal + start, in, count * sizeof(PALETTEENTRY));
  return count;
}

/* Selects a palette into a DC and gives the old one. */
HPALETTE WINAPI SelectPalette(HDC hdc, HPALETTE pal, BOOL background) {
  HPALETTE old;
  (void)background;
  if (!hdc || !pal || pal->type != OBJ_PALETTE_T)
    return NULL;
  old = hdc->palette;
  hdc->palette = pal;
  return old;
}

/* Gives the number of entries of the palette of the DC. The back ends
 * use the color table of each DIB, so the palette does not change the
 * display. */
UINT WINAPI RealizePalette(HDC hdc) {
  if (!hdc || !hdc->palette)
    return 0;
  return (UINT)hdc->palette->count;
}

/* Fills a rectangle of the bitmap in a memory DC. */
BOOL WINAPI PatBlt(HDC hdc, int x, int y, int w, int h, DWORD rop) {
  sgfx_dib *dib = sgfx_gdi_dc_dib(hdc);
  const sgfx_bits *b;
  int i, j;
  if (!dib)
    return FALSE;
  b = &dib->bits;
  if (w < 0) {
    x += w;
    w = -w;
  }
  if (h < 0) {
    y += h;
    h = -h;
  }
  for (j = y; j < y + h; j++) {
    if (j < 0 || j >= b->height)
      continue;
    for (i = x; i < x + w; i++) {
      uint32_t rgb;
      if (i < 0 || i >= b->width)
        continue;
      if (rop == BLACKNESS)
        rgb = 0;
      else if (rop == WHITENESS)
        rgb = 0xFFFFFFUL;
      else if (rop == PATCOPY && hdc->brush)
        rgb = hdc->brush->rgb[(j & 7) * 8 + (i & 7)];
      else
        return FALSE;
      if (b->fmt.bpp == 8 && rop == PATCOPY && hdc->brush)
        sgfx_put_pixel(b, i, j, hdc->brush->pattern[(j & 7) * 8 + (i & 7)]);
      else
        sgfx_put_pixel(b, i, j, sgfx_rgb_to_pixel(&b->fmt, b->pal, rgb));
    }
  }
  return TRUE;
}

/* Makes a memory DC for WinG. */
HDC sgfx_gdi_new_dc(void) {
  return CreateCompatibleDC(NULL);
}

/* Gives the WinG bitmap that hdc holds, or NULL. */
sgfx_dib *sgfx_gdi_dc_dib(HDC hdc) {
  if (!hdc || hdc->hwnd || !hdc->bitmap)
    return NULL;
  return hdc->bitmap->dib;
}

/* Makes a bitmap handle that owns dib. */
HBITMAP sgfx_gdi_new_bitmap(sgfx_dib *dib) {
  HGDIOBJ o = (HGDIOBJ)calloc(1, sizeof(*o));
  if (!o)
    return NULL;
  o->type = OBJ_BITMAP_T;
  o->dib = dib;
  return o;
}

/* Gives the WinG bitmap of a handle, or NULL. */
sgfx_dib *sgfx_gdi_bitmap_dib(HBITMAP hbm) {
  if (!hbm || hbm->type != OBJ_BITMAP_T)
    return NULL;
  return hbm->dib;
}

/* Makes a palette of n entries. */
HPALETTE sgfx_gdi_new_palette(const sgfx_rgb *pal, int n) {
  HGDIOBJ p;
  int i;
  if (n <= 0)
    return NULL;
  p = (HGDIOBJ)calloc(1, sizeof(*p));
  if (!p)
    return NULL;
  p->pal = (PALETTEENTRY *)malloc((size_t)n * sizeof(PALETTEENTRY));
  if (!p->pal) {
    free(p);
    return NULL;
  }
  p->type = OBJ_PALETTE_T;
  p->count = n;
  for (i = 0; i < n; i++) {
    p->pal[i].peRed = pal[i].r;
    p->pal[i].peGreen = pal[i].g;
    p->pal[i].peBlue = pal[i].b;
    p->pal[i].peFlags = 0;
  }
  return p;
}

/* Makes an 8 x 8 pattern brush. */
HBRUSH sgfx_gdi_new_pattern_brush(const uint8_t *idx, const sgfx_rgb *pal) {
  HGDIOBJ o = (HGDIOBJ)calloc(1, sizeof(*o));
  int i;
  if (!o)
    return NULL;
  o->type = OBJ_BRUSH_T;
  for (i = 0; i < 64; i++) {
    const sgfx_rgb *e = &pal[idx[i]];
    o->pattern[i] = idx[i];
    o->rgb[i] = ((uint32_t)e->r << 16) | ((uint32_t)e->g << 8) | e->b;
  }
  return o;
}

/* Shows a rectangle of a bitmap in a window DC. */
int sgfx_gdi_present(HDC hdc, const sgfx_bits *src, const sgfx_irect *sr, const sgfx_irect *dr) {
  if (!hdc || !hdc->hwnd)
    return 0;
  return sgfx_plat_present((sgfx_hwnd)hdc->hwnd, src, sr, dr);
}
