/* shadow.c - shadows of Direct3D retained mode.
 *
 * A shadow is a visual. The renderer draws the visual of the shadow
 * flat on a plane, away from the light of the shadow (render.c). The
 * plane is in world coordinates.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Releases the contents of a shadow. */
static void shadow_free(rm_obj *o) {
  rm_shadow *s = (rm_shadow *)o;
  rm_unref(s->visual);
  rm_unref(s->light);
}

/* Makes a shadow without a visual and a light. The plane is y = 0. */
rm_shadow *rm_shadow_new(rm_d3drm *rm) {
  rm_shadow *s = (rm_shadow *)rm_obj_new(rm, RM_KIND_SHADOW, sizeof(rm_shadow),
                                         offsetof(rm_shadow, if1), "Shadow", shadow_free);
  if (s)
    s->n = rm_vec(0.0f, 1.0f, 0.0f);
  return s;
}

/* Gives 1 when an object can have a shadow: a mesh, a mesh builder, a
 * progressive mesh or a frame. */
static int can_shadow(const rm_obj *v) {
  return v->kind == RM_KIND_MESH || v->kind == RM_KIND_MB || v->kind == RM_KIND_PMESH ||
         v->kind == RM_KIND_FRAME;
}

/* IDirect3DRMShadow::SetPlane of IDirect3DRMShadow2: sets the plane. A
 * normal of length 0 gives D3DRMERR_BADVALUE. */
HRESULT rm_shadow_SetPlane(rm_shadow *s, D3DVALUE px, D3DVALUE py, D3DVALUE pz, D3DVALUE nx,
                           D3DVALUE ny, D3DVALUE nz, DWORD flags) {
  D3DVECTOR n = rm_vec(nx, ny, nz);
  (void)flags;
  if (rm_dot(&n, &n) == 0.0f)
    return D3DRMERR_BADVALUE;
  s->p = rm_vec(px, py, pz);
  s->n = rm_norm(n);
  return D3DRM_OK;
}

/* IDirect3DRMShadow::Init: sets the visual, the light and the plane. */
HRESULT rm_shadow_Init(rm_shadow *s, rm_obj *visual, rm_light *light, D3DVALUE px, D3DVALUE py,
                       D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz) {
  HRESULT r;
  if (!visual || !light || !can_shadow(visual))
    return D3DRMERR_BADOBJECT;
  r = rm_shadow_SetPlane(s, px, py, pz, nx, ny, nz, 0);
  if (r != D3DRM_OK)
    return r;
  rm_assign(&s->visual, visual);
  rm_assign(&s->light, light);
  return D3DRM_OK;
}

/* IDirect3DRMShadow2::GetVisual. */
HRESULT rm_shadow_GetVisual(rm_shadow *s, rm_obj **out) {
  if (!s->visual)
    return D3DRMERR_BADOBJECT;
  rm_ref(s->visual);
  *out = s->visual;
  return D3DRM_OK;
}

/* IDirect3DRMShadow2::SetVisual. */
HRESULT rm_shadow_SetVisual(rm_shadow *s, rm_obj *visual, DWORD flags) {
  (void)flags;
  if (!visual || !can_shadow(visual))
    return D3DRMERR_BADOBJECT;
  rm_assign(&s->visual, visual);
  return D3DRM_OK;
}

/* IDirect3DRMShadow2::GetLight. */
HRESULT rm_shadow_GetLight(rm_shadow *s, rm_light **out) {
  if (!s->light)
    return D3DRMERR_BADOBJECT;
  rm_ref(s->light);
  *out = s->light;
  return D3DRM_OK;
}

/* IDirect3DRMShadow2::SetLight. */
HRESULT rm_shadow_SetLight(rm_shadow *s, rm_light *light, DWORD flags) {
  (void)flags;
  if (!light)
    return D3DRMERR_BADOBJECT;
  rm_assign(&s->light, light);
  return D3DRM_OK;
}

/* IDirect3DRMShadow2::GetPlane. */
HRESULT rm_shadow_GetPlane(rm_shadow *s, LPD3DVALUE px, LPD3DVALUE py, LPD3DVALUE pz,
                           LPD3DVALUE nx, LPD3DVALUE ny, LPD3DVALUE nz) {
  if (!px || !py || !pz || !nx || !ny || !nz)
    return D3DRMERR_BADVALUE;
  *px = s->p.x;
  *py = s->p.y;
  *pz = s->p.z;
  *nx = s->n.x;
  *ny = s->n.y;
  *nz = s->n.z;
  return D3DRM_OK;
}

/* IDirect3DRMShadow2::GetOptions. */
HRESULT rm_shadow_GetOptions(rm_shadow *s, LPDWORD flags) {
  if (!flags)
    return D3DRMERR_BADVALUE;
  *flags = s->options;
  return D3DRM_OK;
}

/* IDirect3DRMShadow2::SetOptions: D3DRMSHADOW_TRUEALPHA or 0. */
HRESULT rm_shadow_SetOptions(rm_shadow *s, DWORD flags) {
  if (flags & ~(DWORD)D3DRMSHADOW_TRUEALPHA)
    return D3DRMERR_BADVALUE;
  s->options = flags;
  return D3DRM_OK;
}

/* Makes a shadow with a visual, a light and a plane. */
static HRESULT make(rm_d3drm *rm, rm_obj *visual, rm_light *light, D3DVALUE px, D3DVALUE py,
                    D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz, rm_shadow **out) {
  rm_shadow *s = rm_shadow_new(rm);
  HRESULT r;
  *out = NULL;
  if (!s)
    return D3DRMERR_BADALLOC;
  r = rm_shadow_Init(s, visual, light, px, py, pz, nx, ny, nz);
  if (r != D3DRM_OK) {
    rm_unref(s);
    return r;
  }
  *out = s;
  return D3DRM_OK;
}

/* IDirect3DRM::CreateShadow: gives the shadow as a visual. */
HRESULT rm_d3drm_CreateShadow(rm_d3drm *rm, rm_obj *visual, rm_light *light, D3DVALUE px,
                              D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz,
                              rm_obj **out) {
  rm_shadow *s;
  HRESULT r = make(rm, visual, light, px, py, pz, nx, ny, nz, &s);
  *out = s ? &s->hdr : NULL;
  return r;
}

/* IDirect3DRM3::CreateShadow: gives the shadow as IDirect3DRMShadow2. */
HRESULT rm_d3drm_CreateShadow3(rm_d3drm *rm, rm_obj *visual, rm_light *light, D3DVALUE px,
                               D3DVALUE py, D3DVALUE pz, D3DVALUE nx, D3DVALUE ny, D3DVALUE nz,
                               rm_shadow **out) {
  return make(rm, visual, light, px, py, pz, nx, ny, nz, out);
}
