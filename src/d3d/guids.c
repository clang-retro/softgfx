/* guids.c - defines the interface IDs that d3d.h declares, and connects
 * Direct3D to softgfx DirectDraw.
 *
 * d3d.h refers to sgfx_d3d_linked, so a program that includes d3d.h
 * links this file. Its constructor sets dd_ext before main starts.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../ddraw/ddraw_int.h"

#include "../sgfx_guid.h"

#undef DEFINE_GUID
#ifdef __cplusplus
#define SGFX_GUID_EXTERN extern "C"
#else
#define SGFX_GUID_EXTERN
#endif
/* Defines a GUID in this file. */
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)                               \
  SGFX_GUID_EXTERN SGFX_GUID_WEAK const GUID FAR name = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}

/* The first include of d3d.h, so its GUIDs are definitions here. */
#define SGFX_D3D_BUILD 1
#include "../../include/d3d.h"

#include "d3d_int.h"

/* The symbol that d3d.h refers to. */
const int sgfx_d3d_linked = 1;

/* QueryInterface of IDirectDraw for the Direct3D IIDs. */
static HRESULT ext_dd_query(dd_object *dd, const GUID *riid, void **ppv) {
  if (d3d_guid_equal(riid, &IID_IDirect3D7))
    return d3d_create(dd, 7, ppv);
  if (d3d_guid_equal(riid, &IID_IDirect3D3))
    return d3d_create(dd, 3, ppv);
  if (d3d_guid_equal(riid, &IID_IDirect3D2))
    return d3d_create(dd, 2, ppv);
  if (d3d_guid_equal(riid, &IID_IDirect3D))
    return d3d_create(dd, 1, ppv);
  return E_NOINTERFACE;
}

/* QueryInterface of a surface for IDirect3DTexture2. */
static HRESULT ext_surf_query(dd_surface *s, const GUID *riid, void **ppv) {
  if (d3d_guid_equal(riid, &IID_IDirect3DTexture2))
    return d3d_texture_query(s, 0, ppv);
  if (d3d_guid_equal(riid, &IID_IDirect3DTexture))
    return d3d_texture_query(s, 1, ppv);
  if (d3d_is_device_guid(riid))
    return d3d_device_query(s, riid, ppv);
  return E_NOINTERFACE;
}

static const dd_extension d3d_ext = {ext_dd_query, ext_surf_query, d3d_texture_free};

/* Connects Direct3D to DirectDraw before main starts. */
__attribute__((constructor)) static void d3d_register(void) {
  dd_ext = &d3d_ext;
}
