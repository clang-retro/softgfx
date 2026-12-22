/* core_int.h - the internal parts of the core of Direct3D 8 and 9.
 *
 * core.c (the device) and coreres.c (the resources and the formats)
 * share these declarations. The libraries of the versions use only
 * d3dcore.h.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D3D_CORE_INT_H
#define SGFX_D3D_CORE_INT_H

#include "d3d_int.h"

/* A texture palette of 256 PALETTEENTRY values (red, green, blue,
 * flags). The flags are the alpha. */
typedef struct core_pal {
  BYTE e[256][4];
} core_pal;

/* A device of Direct3D 8 or 9. */
struct d3dc_device {
  ULONG ref;
  void *iface;                /* the interface object of the version */
  void (*on_free)(void *iface);
  d3dc_vtbls vt;
  dd_object *dd;              /* the hidden DirectDraw object (one reference) */
  IDirect3D7 *d3d7;           /* one reference */
  IDirect3DDevice7 *dev7;     /* one reference */
  d3d_device *dev;            /* the device of dev7 */
  HWND focus;
  d3dc_swap swap;             /* the implicit swap chain */
  d3dc_surf *rt, *ds;         /* the targets, one reference each */
  d3dc_surf *mrt[D3D_EXTRA_RTS]; /* the render targets 1 to 3, one reference each */
  int in_scene;
  core_pal *pals;             /* the texture palettes */
  UINT npals, cur_pal;
  unsigned long pal_serial;   /* changes after each change of the current palette */
  WORD gamma[3 * 256];
  DWORD clip_union, clip_inter;
  d3dc_surf *auto_ds;         /* the automatic depth stencil surface, or NULL */
};

/* Makes a render target (usage D3DC_USAGE_RENDERTARGET) or depth stencil
 * surface (D3DC_USAGE_DEPTHSTENCIL) with a DirectDraw surface for its
 * pixels. owned 0 gives a standalone surface with one reference (and a
 * reference of the device). owned 1 gives a surface that the core frees
 * with core_surf_destroy (a level or a surface of the device). */
HRESULT core_surf_dds(d3dc_device *d, UINT w, UINT h, uint32_t format, DWORD usage, int owned,
                      d3dc_surf **out);
/* Frees a surface that the core owns. */
void core_surf_destroy(d3dc_surf *s);
/* Adds (add 1) or removes (add 0) a reference of the core to s. The
 * core keeps no references to its implicit surfaces. */
void core_hold(d3dc_surf *s, int add);

/* Gives the dd_surface of a surface, or NULL. */
#define CORE_DDS(s) ((dd_surface *)(s)->dds)

/* Copies the pixels of the rectangle sr of src to the rectangle dr of
 * dst with format conversion (nearest pixel or linear when linear is 1).
 * The two surfaces are not compressed. */
HRESULT core_blit(d3dc_surf *src, const sgfx_irect *sr, d3dc_surf *dst, const sgfx_irect *dr,
                  int linear);

#endif
