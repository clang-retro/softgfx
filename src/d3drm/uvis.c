/* uvis.c - user visuals of Direct3D retained mode.
 *
 * A user visual has a callback of the program. The renderer calls the
 * callback with D3DRMUSERVISUAL_CANSEE, and then with
 * D3DRMUSERVISUAL_RENDER when the callback gives a value that is not 0.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Makes a user visual without a callback. */
rm_uvis *rm_uvis_new(rm_d3drm *rm) {
  return (rm_uvis *)rm_obj_new(rm, RM_KIND_UVIS, sizeof(rm_uvis), offsetof(rm_uvis, if1),
                               "UserVisual", NULL);
}

/* IDirect3DRMUserVisual::Init: sets the callback and its argument. */
HRESULT rm_uvis_Init(rm_uvis *u, D3DRMUSERVISUALCALLBACK cb, LPVOID arg) {
  if (!cb)
    return D3DRMERR_BADVALUE;
  u->cb = cb;
  u->arg = arg;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateUserVisual: makes a user visual with a callback. */
HRESULT rm_d3drm_CreateUserVisual(rm_d3drm *rm, D3DRMUSERVISUALCALLBACK cb, LPVOID arg,
                                  rm_uvis **out) {
  rm_uvis *u;
  *out = NULL;
  if (!cb)
    return D3DRMERR_BADVALUE;
  u = rm_uvis_new(rm);
  if (!u)
    return D3DRMERR_BADALLOC;
  u->cb = cb;
  u->arg = arg;
  *out = u;
  return D3DRM_OK;
}
