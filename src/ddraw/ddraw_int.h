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

/* A DirectDraw object. It has one interface for each version, because
 * the versions take different arguments. */
struct dd_object {
  IDirectDraw iface1;
  IDirectDraw2 iface2;
  IDirectDraw4 iface4;
  IDirectDraw7 iface7;
  ULONG ref;
  HWND hwnd;
  DWORD coop;
  int mode_set;
  int mode_w, mode_h, mode_bpp;
  dd_surface *primary;
  dd_surface *surfaces; /* all the surfaces of the object (EnumSurfaces) */
  sgfx_rgb default_pal[256];
};

/* The private data of a surface (SetPrivateData). */
typedef struct dd_private {
  GUID tag;
  DWORD flags;           /* DDSPD_IUNKNOWNPOINTER and DDSPD_VOLATILE */
  DWORD size;
  void *data;            /* the data, or the IUnknown pointer */
  unsigned long serial;  /* the serial of the surface at SetPrivateData */
  struct dd_private *next;
} dd_private;

/* A surface. Each interface version has its own pointer and its own
 * table, so that each call uses the correct function type. The tables of
 * versions 1, 2, 4 and 7 call the functions of version 3. */
struct dd_surface {
  IDirectDrawSurface iface1;
  IDirectDrawSurface2 iface2;
  IDirectDrawSurface3 iface3;
  IDirectDrawSurface4 iface4;
  IDirectDrawSurface7 iface7;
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
  sgfx_bits_dc *dc;      /* GetDC: the DC on a copy of the pixels, or NULL */
  DWORD amask;           /* the alpha bits of the pixel format, or 0 */
  unsigned long serial;  /* changes after each change of the pixels */
  dd_surface *zbuffer;   /* the attached Z-buffer, or NULL */
  /* The depth and stencil values of softgl for a Z-buffer (Direct3D
   * makes them), and their size. The surface frees them. */
  void *depth_mem;
  int depth_w, depth_h;
  /* Called before the CPU or a blit reads or writes the pixels. Direct3D
   * uses it to write the pixels that it drew. */
  void (*sync)(dd_surface *s);
  void *sync_user;
  void *ext; /* the data of an extension (the texture of Direct3D) */
  DWORD caps2;        /* DDSCAPS2.dwCaps2 of CreateSurface (version 4 and 7) */
  dd_private *priv;   /* the private data */
  DWORD priority;     /* SetPriority (version 7) */
  DWORD lod;          /* SetLOD (version 7) */
  dd_surface *all_next; /* the next surface in dd->surfaces */
  dd_surface *dup_of;   /* the surface whose memory a duplicate uses, or NULL */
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

/* Calls the sync function of s, if it has one. */
#define DD_SYNC(s)                                                                                 \
  do {                                                                                             \
    if ((s)->sync)                                                                                 \
      (s)->sync(s);                                                                                \
  } while (0)

/* The functions of an extension of softgfx DirectDraw (Direct3D). The
 * extension sets dd_ext when its library is linked. */
typedef struct dd_extension {
  /* QueryInterface of IDirectDraw for an IID that DirectDraw does not
   * know. Gives E_NOINTERFACE when the extension does not know it too. */
  HRESULT (*dd_query)(dd_object *dd, const GUID *riid, void **ppv);
  /* The same for a surface. */
  HRESULT (*surf_query)(dd_surface *s, const GUID *riid, void **ppv);
  /* The surface s is freed. The extension frees s->ext. */
  void (*surf_free)(dd_surface *s);
} dd_extension;

extern const dd_extension *dd_ext;

/* Gives the surface of an IDirectDrawSurface pointer of any version of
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

/* Gives the version 1 interface of a surface, with one more reference. */
LPDIRECTDRAWSURFACE dd_surface_iface(dd_surface *s);

/* Fills the DirectX 6 description d2 from the description d1 and the
 * caps2 of the surface. */
void dd_desc2_from_desc1(DDSURFACEDESC2 *d2, const DDSURFACEDESC *d1, DWORD caps2);

/* Fills the description d1 from the DirectX 6 description d2. A Z-buffer
 * pixel format becomes DDSD_ZBUFFERBITDEPTH. */
void dd_desc1_from_desc2(DDSURFACEDESC *d1, const DDSURFACEDESC2 *d2);

/* Makes a surface from a DirectX 6 description. Gives the surface in
 * *out (with one reference). Gives DD_OK on success. */
HRESULT dd_surface_create2(dd_object *dd, const DDSURFACEDESC2 *desc, dd_surface **out);

/* The callback of dd_enum_surfaces. It gets a surface with one
 * reference for the program and its description. Gives DDENUMRET_OK to
 * continue or DDENUMRET_CANCEL to stop. */
typedef HRESULT (*dd_enum_fn)(void *ctx, dd_surface *s, DDSURFACEDESC2 *desc);

/* IDirectDraw::EnumSurfaces of all versions, with a DirectX 6 filter
 * (NULL for no filter). */
HRESULT dd_enum_surfaces(dd_object *dd, DWORD flags, const DDSURFACEDESC2 *filter, dd_enum_fn fn,
                         void *ctx);

/* IDirectDraw::DuplicateSurface: makes a surface s2 that uses the
 * memory of s. Gives DD_OK, or DDERR_CANTDUPLICATE for a surface of a
 * flip chain, a complex surface or a Direct3D texture. */
HRESULT dd_surface_duplicate(dd_surface *s, dd_surface **out);

/* The object dd is freed: its surfaces forget it. */
void dd_surfaces_orphan(dd_object *dd);

/* Gives 1 when the two GUIDs are equal. */
int dd_guid_equal(const GUID *a, const GUID *b);

#endif
