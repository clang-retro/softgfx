/* ddraw_int.h - the internal objects of softgfx DirectDraw.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DDRAW_INT_H
#define SGFX_DDRAW_INT_H

#include "../../include/ddraw.h"
#include "../sgfx_int.h"

typedef struct dd_object dd_object;
typedef struct dd_surface dd_surface;
typedef struct dd_palette dd_palette;
typedef struct dd_clipper dd_clipper;

/* A DirectDraw object. It has two interfaces, because SetDisplayMode
 * of IDirectDraw and of IDirectDraw2 take different arguments. */
struct dd_object {
  IDirectDraw iface1;
  IDirectDraw2 iface2;
  ULONG ref;
  HWND hwnd;
  DWORD coop;
  int mode_set;
  int mode_w, mode_h, mode_bpp;
  dd_surface *primary;
  sgfx_rgb default_pal[256];
};

/* A surface. Each interface version has its own pointer and its own
 * table, so that each call uses the correct function type. The tables of
 * versions 1 and 2 call the functions of version 3. */
struct dd_surface {
  IDirectDrawSurface iface1;
  IDirectDrawSurface2 iface2;
  IDirectDrawSurface3 iface3;
  ULONG ref;
  dd_object *dd;
  DWORD caps;
  sgfx_bits bits;
  void *mem;     /* the memory that the surface owns, or NULL */
  dd_surface *next;  /* the next surface of a flip chain (a ring) */
  dd_surface *owner; /* the front buffer of the chain, or the surface itself */
  dd_palette *pal;
  dd_clipper *clipper;
  DWORD ck_flags; /* DDCKEY_SRCBLT and DDCKEY_DESTBLT */
  DDCOLORKEY ck_src, ck_dst;
  int locks;
};

/* A palette of 2 to 256 entries. */
struct dd_palette {
  IDirectDrawPalette iface;
  ULONG ref;
  dd_object *dd;
  DWORD caps;
  int count;
  sgfx_rgb entries[256];
};

/* A clipper. softgfx clips each blit to the surface; the clipper keeps
 * its window and its clip list for the program. */
struct dd_clipper {
  IDirectDrawClipper iface;
  ULONG ref;
  HWND hwnd;
  RGNDATA *list;
};

/* Gives the surface of an IDirectDrawSurface, 2 or 3 pointer of
 * softgfx, or NULL when p is NULL or is not a softgfx surface. */
dd_surface *dd_surf(const void FAR *p);
#define DD_SURF(p) dd_surf(p)

/* Shows the primary surface of dd in its window. */
void dd_present(dd_object *dd);

/* Makes a palette object. Gives DD_OK on success. */
HRESULT dd_palette_create(dd_object *dd, DWORD flags, const PALETTEENTRY *entries,
                          LPDIRECTDRAWPALETTE *out);

/* Makes a clipper object. Gives DD_OK on success. */
HRESULT dd_clipper_create(LPDIRECTDRAWCLIPPER *out);

/* Makes a surface, or a flip chain for a primary surface with back
 * buffers. Gives DD_OK on success. */
HRESULT dd_surface_create(dd_object *dd, const DDSURFACEDESC *desc, LPDIRECTDRAWSURFACE *out);

/* Sets the format f from a DirectDraw pixel format. Gives 0 when
 * softgfx does not support the format. */
int dd_format_from_pf(sgfx_format *f, const DDPIXELFORMAT *pf);

/* Fills a DirectDraw pixel format from the format f. */
void dd_pf_from_format(DDPIXELFORMAT *pf, const sgfx_format *f);

/* Gives 1 when the two GUIDs are equal. */
int dd_guid_equal(const GUID *a, const GUID *b);

#endif
