/* clip.c - clipped visuals of Direct3D retained mode.
 *
 * A clipped visual has a visual and planes. The renderer draws only the
 * parts of the visual on the side of each plane that its normal points
 * to (render.c).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Releases the contents of a clipped visual. */
static void clip_free(rm_obj *o) {
  rm_clip *c = (rm_clip *)o;
  int i;
  for (i = 0; i < c->nplanes; i++)
    rm_unref(c->planes[i].ref);
  free(c->planes);
  rm_unref(c->visual);
}

/* Makes a clipped visual without a visual and planes. */
rm_clip *rm_clip_new(rm_d3drm *rm) {
  rm_clip *c = (rm_clip *)rm_obj_new(rm, RM_KIND_CLIP, sizeof(rm_clip), offsetof(rm_clip, if1),
                                     "ClippedVisual", clip_free);
  if (c)
    c->next_id = 1;
  return c;
}

/* Gives the index of the plane with an ID, or -1. */
static int find(const rm_clip *c, DWORD id) {
  int i;
  for (i = 0; i < c->nplanes; i++)
    if (c->planes[i].id == id)
      return i;
  return -1;
}

/* Sets a plane from a point and a normal in the coordinates of a frame
 * (NULL: the world). The plane keeps the frame. */
static HRESULT set(rm_plane *pl, rm_frame *ref, const D3DVECTOR *p, const D3DVECTOR *n) {
  if (!p || !n || rm_dot(n, n) == 0.0f)
    return D3DRMERR_BADVALUE;
  rm_assign(&pl->ref, ref);
  pl->p = *p;
  pl->n = rm_norm(*n);
  return D3DRM_OK;
}

/* IDirect3DRMClippedVisual::Init: sets the visual. */
HRESULT rm_clip_Init(rm_clip *c, rm_obj *visual) {
  if (!visual)
    return D3DRMERR_BADOBJECT;
  rm_assign(&c->visual, visual);
  return D3DRM_OK;
}

/* IDirect3DRMClippedVisual::AddPlane: adds a plane and gives its ID. */
HRESULT rm_clip_AddPlane(rm_clip *c, rm_frame *ref, LPD3DVECTOR p, LPD3DVECTOR n, DWORD flags,
                         LPDWORD id) {
  rm_plane *pl;
  HRESULT r;
  (void)flags;
  if (c->nplanes == c->capplanes) {
    int cap = c->capplanes ? c->capplanes * 2 : 4;
    rm_plane *np = (rm_plane *)realloc(c->planes, (size_t)cap * sizeof(*np));
    if (!np)
      return D3DRMERR_BADALLOC;
    c->planes = np;
    c->capplanes = cap;
  }
  pl = &c->planes[c->nplanes];
  memset(pl, 0, sizeof(*pl));
  r = set(pl, ref, p, n);
  if (r != D3DRM_OK)
    return r;
  pl->id = c->next_id++;
  c->nplanes++;
  if (id)
    *id = pl->id;
  return D3DRM_OK;
}

/* IDirect3DRMClippedVisual::DeletePlane. */
HRESULT rm_clip_DeletePlane(rm_clip *c, DWORD id, DWORD flags) {
  int i = find(c, id);
  (void)flags;
  if (i < 0)
    return D3DRMERR_BADVALUE;
  rm_unref(c->planes[i].ref);
  memmove(&c->planes[i], &c->planes[i + 1], (size_t)(c->nplanes - i - 1) * sizeof(rm_plane));
  c->nplanes--;
  return D3DRM_OK;
}

/* IDirect3DRMClippedVisual::GetPlaneIDs: gives the count of planes, and
 * their IDs when ids is not NULL. */
HRESULT rm_clip_GetPlaneIDs(rm_clip *c, LPDWORD count, LPDWORD ids, DWORD flags) {
  int i;
  (void)flags;
  if (!count)
    return D3DRMERR_BADVALUE;
  if (ids) {
    if (*count < (DWORD)c->nplanes)
      return D3DRMERR_BADVALUE;
    for (i = 0; i < c->nplanes; i++)
      ids[i] = c->planes[i].id;
  }
  *count = (DWORD)c->nplanes;
  return D3DRM_OK;
}

/* IDirect3DRMClippedVisual::GetPlane: gives a plane in the coordinates
 * of a frame (NULL: the world). */
HRESULT rm_clip_GetPlane(rm_clip *c, DWORD id, rm_frame *ref, LPD3DVECTOR p, LPD3DVECTOR n,
                         DWORD flags) {
  D3DRMMATRIX4D from, to, inv;
  D3DVECTOR wp, wn;
  int i = find(c, id);
  (void)flags;
  if (i < 0 || !p || !n)
    return D3DRMERR_BADVALUE;
  rm_frame_world(c->planes[i].ref, from);
  rm_frame_world(ref, to);
  rm_inverse(inv, to);
  wp = rm_xform(from, &c->planes[i].p);
  wn = rm_xdir(from, &c->planes[i].n);
  *p = rm_xform(inv, &wp);
  *n = rm_norm(rm_xdir(inv, &wn));
  return D3DRM_OK;
}

/* IDirect3DRMClippedVisual::SetPlane. */
HRESULT rm_clip_SetPlane(rm_clip *c, DWORD id, rm_frame *ref, LPD3DVECTOR p, LPD3DVECTOR n,
                         DWORD flags) {
  int i = find(c, id);
  (void)flags;
  if (i < 0)
    return D3DRMERR_BADVALUE;
  return set(&c->planes[i], ref, p, n);
}

/* IDirect3DRM3::CreateClippedVisual: makes a clipped visual of a
 * visual. */
HRESULT rm_d3drm_CreateClippedVisual(rm_d3drm *rm, rm_obj *visual, rm_clip **out) {
  rm_clip *c;
  *out = NULL;
  if (!visual)
    return D3DRMERR_BADOBJECT;
  c = rm_clip_new(rm);
  if (!c)
    return D3DRMERR_BADALLOC;
  rm_assign(&c->visual, visual);
  *out = c;
  return D3DRM_OK;
}
