/* frame.c - the frames of retained mode: the hierarchy of a scene, the
 * transforms and the motion.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* The flag of a move callback of IDirect3DRMFrame3 (in rm_cb.order). */
#define CB_FRAME3 0x100

/* Releases the contents of a frame. */
static void frame_free(rm_obj *o) {
  rm_frame *f = (rm_frame *)o;
  int i;
  for (i = 0; i < f->children.n; i++)
    ((rm_frame *)f->children.v[i])->parent = NULL;
  rm_list_clear(&f->children, 1);
  rm_list_clear(&f->visuals, 1);
  rm_list_clear(&f->lights, 1);
  rm_unref(f->material);
  rm_unref(f->texture);
  rm_unref(f->bg_image);
  rm_cb_free(&f->move_cbs);
}

/* Makes a frame. */
rm_frame *rm_frame_new(rm_d3drm *rm) {
  rm_frame *f = (rm_frame *)rm_obj_new(rm, RM_KIND_FRAME, sizeof(rm_frame),
                                       offsetof(rm_frame, if1), "Frame", frame_free);
  if (!f)
    return NULL;
  rm_identity(f->m);
  f->color = 0xFFFFFFFFUL;
  f->bg = 0xFF000000UL;
  f->fog_mode = D3DRMFOG_LINEAR;
  f->fog_method = D3DRMFOGMETHOD_VERTEX;
  f->fog_color = 0xFF000000UL;
  f->fog_start = 1.0f;
  f->fog_end = 100.0f;
  f->fog_density = 1.0f;
  f->mat_mode = D3DRMMATERIAL_FROMMESH;
  f->inherit_axes = TRUE;
  f->axes_dir = rm_vec(0.0f, 0.0f, 1.0f);
  f->axes_up = rm_vec(0.0f, 1.0f, 0.0f);
  f->traversal = D3DRMFRAME_RENDERENABLE | D3DRMFRAME_PICKENABLE;
  return f;
}

/* Gives the transform from a frame to the world. */
void rm_frame_world(rm_frame *f, D3DRMMATRIX4D m) {
  rm_identity(m);
  for (; f; f = f->parent)
    rm_mul(m, m, f->m);
}

/* Gives the root of the hierarchy of a frame. */
rm_frame *rm_frame_root(rm_frame *f) {
  while (f && f->parent)
    f = f->parent;
  return f;
}

/* Gives the transform from a frame to a reference frame (NULL: the
 * world). */
static void to_ref(rm_frame *f, rm_frame *ref, D3DRMMATRIX4D m) {
  D3DRMMATRIX4D r;
  rm_frame_world(f, m);
  if (ref) {
    rm_frame_world(ref, r);
    rm_inverse(r, r);
    rm_mul(m, m, r);
  }
}

/* Gives the transform from a reference frame (NULL: the world) to the
 * parent of a frame. */
static void ref_to_parent(rm_frame *f, rm_frame *ref, D3DRMMATRIX4D m) {
  D3DRMMATRIX4D p;
  rm_frame_world(ref, m);
  rm_frame_world(f->parent, p);
  rm_inverse(p, p);
  rm_mul(m, m, p);
}

/* ---- The hierarchy ---- */

/* IDirect3DRMFrame::AddChild. */
HRESULT rm_frame_AddChild(rm_frame *f, rm_frame *child) {
  rm_frame *a;
  if (!child)
    return D3DRMERR_BADOBJECT;
  for (a = f; a; a = a->parent)
    if (a == child)
      return D3DRMERR_BADVALUE;
  if (child->parent == f)
    return D3DRM_OK;
  if (rm_list_add(&f->children, child, 1))
    return D3DRMERR_BADALLOC;
  if (child->parent) {
    rm_frame *old = child->parent;
    rm_list_remove(&old->children, rm_list_find(&old->children, child), 1);
  }
  child->parent = f;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::DeleteChild. */
HRESULT rm_frame_DeleteChild(rm_frame *f, rm_frame *child) {
  int i = rm_list_find(&f->children, child);
  if (i < 0)
    return D3DRMERR_BADVALUE;
  child->parent = NULL;
  rm_list_remove(&f->children, i, 1);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetChildren. */
HRESULT rm_frame_GetChildren(rm_frame *f, rm_array **out) {
  *out = rm_array_new(RM_ARR_FRAME, &f->children);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* IDirect3DRMFrame::GetParent. */
HRESULT rm_frame_GetParent(rm_frame *f, rm_frame **out) {
  rm_ref(f->parent);
  *out = f->parent;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetScene. */
HRESULT rm_frame_GetScene(rm_frame *f, rm_frame **out) {
  *out = rm_frame_root(f);
  rm_ref(*out);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::AddVisual. */
HRESULT rm_frame_AddVisual(rm_frame *f, rm_obj *v) {
  if (!v)
    return D3DRMERR_BADOBJECT;
  if (v->kind != RM_KIND_FRAME && v->kind != RM_KIND_MESH && v->kind != RM_KIND_MB &&
      v->kind != RM_KIND_TEX)
    return D3DRMERR_BADOBJECT;
  if (rm_list_find(&f->visuals, v) >= 0)
    return D3DRM_OK;
  return rm_list_add(&f->visuals, v, 1) ? D3DRMERR_BADALLOC : D3DRM_OK;
}

/* IDirect3DRMFrame::DeleteVisual. */
HRESULT rm_frame_DeleteVisual(rm_frame *f, rm_obj *v) {
  int i = rm_list_find(&f->visuals, v);
  if (i < 0)
    return D3DRMERR_BADVALUE;
  rm_list_remove(&f->visuals, i, 1);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetVisuals. */
HRESULT rm_frame_GetVisuals(rm_frame *f, rm_array **out) {
  *out = rm_array_new(RM_ARR_VISUAL, &f->visuals);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* IDirect3DRMFrame3::GetVisuals: the visuals into an array of the
 * program. */
HRESULT rm_frame_GetVisuals3(rm_frame *f, LPDWORD count, LPUNKNOWN FAR *out) {
  int i;
  if (!count)
    return D3DRMERR_BADVALUE;
  if (out) {
    if (*count < (DWORD)f->visuals.n)
      return D3DRMERR_BADVALUE;
    for (i = 0; i < f->visuals.n; i++) {
      f->visuals.v[i]->refs++;
      out[i] = (LPUNKNOWN)f->visuals.v[i]->iface;
    }
  }
  *count = (DWORD)f->visuals.n;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::AddLight. */
HRESULT rm_frame_AddLight(rm_frame *f, rm_light *l) {
  if (!l)
    return D3DRMERR_BADOBJECT;
  if (rm_list_find(&f->lights, l) >= 0)
    return D3DRM_OK;
  return rm_list_add(&f->lights, l, 1) ? D3DRMERR_BADALLOC : D3DRM_OK;
}

/* IDirect3DRMFrame::DeleteLight. */
HRESULT rm_frame_DeleteLight(rm_frame *f, rm_light *l) {
  int i = rm_list_find(&f->lights, l);
  if (i < 0)
    return D3DRMERR_BADVALUE;
  rm_list_remove(&f->lights, i, 1);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetLights. */
HRESULT rm_frame_GetLights(rm_frame *f, rm_array **out) {
  *out = rm_array_new(RM_ARR_LIGHT, &f->lights);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* ---- The transform ---- */

/* Combines a matrix with the transform of a frame. */
static HRESULT combine(rm_frame *f, D3DRMCOMBINETYPE type, D3DRMMATRIX4D m) {
  switch (type) {
  case D3DRMCOMBINE_REPLACE:
    memcpy(f->m, m, sizeof(f->m));
    return D3DRM_OK;
  case D3DRMCOMBINE_BEFORE:
    rm_mul(f->m, m, f->m);
    return D3DRM_OK;
  case D3DRMCOMBINE_AFTER:
    rm_mul(f->m, f->m, m);
    return D3DRM_OK;
  }
  return D3DRMERR_BADVALUE;
}

/* IDirect3DRMFrame::AddTransform. */
HRESULT rm_frame_AddTransform(rm_frame *f, D3DRMCOMBINETYPE type, D3DRMMATRIX4D m) {
  if (!m)
    return D3DRMERR_BADVALUE;
  return combine(f, type, m);
}

/* IDirect3DRMFrame::AddTranslation. */
HRESULT rm_frame_AddTranslation(rm_frame *f, D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y,
                                D3DVALUE z) {
  D3DRMMATRIX4D m;
  rm_identity(m);
  m[3][0] = x;
  m[3][1] = y;
  m[3][2] = z;
  return combine(f, type, m);
}

/* IDirect3DRMFrame::AddScale. */
HRESULT rm_frame_AddScale(rm_frame *f, D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y,
                          D3DVALUE z) {
  D3DRMMATRIX4D m;
  rm_identity(m);
  m[0][0] = x;
  m[1][1] = y;
  m[2][2] = z;
  return combine(f, type, m);
}

/* IDirect3DRMFrame::AddRotation. */
HRESULT rm_frame_AddRotation(rm_frame *f, D3DRMCOMBINETYPE type, D3DVALUE x, D3DVALUE y,
                             D3DVALUE z, D3DVALUE theta) {
  D3DRMMATRIX4D m;
  rm_rotation(m, x, y, z, theta);
  return combine(f, type, m);
}

/* IDirect3DRMFrame2::GetTransform: the transform to the parent. */
HRESULT rm_frame_GetTransform(rm_frame *f, D3DRMMATRIX4D m) {
  if (!m)
    return D3DRMERR_BADVALUE;
  memcpy(m, f->m, sizeof(f->m));
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::GetTransform: the transform to a reference
 * frame. */
HRESULT rm_frame_GetTransform3(rm_frame *f, rm_frame *ref, D3DRMMATRIX4D m) {
  if (!m)
    return D3DRMERR_BADVALUE;
  to_ref(f, ref, m);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetPosition. */
HRESULT rm_frame_SetPosition(rm_frame *f, rm_frame *ref, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  D3DRMMATRIX4D m;
  D3DVECTOR p = rm_vec(x, y, z);
  ref_to_parent(f, ref, m);
  p = rm_xform(m, &p);
  f->m[3][0] = p.x;
  f->m[3][1] = p.y;
  f->m[3][2] = p.z;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetPosition. */
HRESULT rm_frame_GetPosition(rm_frame *f, rm_frame *ref, LPD3DVECTOR out) {
  D3DRMMATRIX4D m;
  if (!out)
    return D3DRMERR_BADVALUE;
  to_ref(f, ref, m);
  *out = rm_vec(m[3][0], m[3][1], m[3][2]);
  return D3DRM_OK;
}

/* Sets the rotation part of a frame to rows (x, y, z) in a reference
 * frame. Keeps the position. */
static void set_rows(rm_frame *f, rm_frame *ref, D3DRMMATRIX4D rows) {
  D3DRMMATRIX4D m;
  D3DVALUE t[3];
  int i;
  for (i = 0; i < 3; i++)
    t[i] = f->m[3][i];
  ref_to_parent(f, ref, m);
  rows[3][0] = rows[3][1] = rows[3][2] = 0.0f;
  m[3][0] = m[3][1] = m[3][2] = 0.0f;
  rm_mul(f->m, rows, m);
  for (i = 0; i < 3; i++)
    f->m[3][i] = t[i];
}

/* Sets the orientation of a frame from a direction and an up vector in
 * a reference frame. */
static HRESULT orient(rm_frame *f, rm_frame *ref, D3DVECTOR d, D3DVECTOR u) {
  D3DRMMATRIX4D r;
  D3DVECTOR x, y, z;
  D3DVALUE k;
  if (rm_dot(&d, &d) == 0.0f)
    return D3DRMERR_BADVALUE;
  z = rm_norm(d);
  k = rm_dot(&u, &z);
  y = rm_vec(u.x - k * z.x, u.y - k * z.y, u.z - k * z.z);
  if (rm_dot(&y, &y) < 1e-12f) {
    /* The up vector is on the direction: use an other up vector. */
    u = fabsf(z.y) < 0.9f ? rm_vec(0.0f, 1.0f, 0.0f) : rm_vec(0.0f, 0.0f, 1.0f);
    k = rm_dot(&u, &z);
    y = rm_vec(u.x - k * z.x, u.y - k * z.y, u.z - k * z.z);
  }
  y = rm_norm(y);
  x = rm_cross(&y, &z);
  rm_identity(r);
  r[0][0] = x.x, r[0][1] = x.y, r[0][2] = x.z;
  r[1][0] = y.x, r[1][1] = y.y, r[1][2] = y.z;
  r[2][0] = z.x, r[2][1] = z.y, r[2][2] = z.z;
  set_rows(f, ref, r);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetOrientation. */
HRESULT rm_frame_SetOrientation(rm_frame *f, rm_frame *ref, D3DVALUE dx, D3DVALUE dy,
                                D3DVALUE dz, D3DVALUE ux, D3DVALUE uy, D3DVALUE uz) {
  return orient(f, ref, rm_vec(dx, dy, dz), rm_vec(ux, uy, uz));
}

/* IDirect3DRMFrame::GetOrientation. */
HRESULT rm_frame_GetOrientation(rm_frame *f, rm_frame *ref, LPD3DVECTOR dir, LPD3DVECTOR up) {
  D3DRMMATRIX4D m;
  if (!dir || !up)
    return D3DRMERR_BADVALUE;
  to_ref(f, ref, m);
  *dir = rm_norm(rm_vec(m[2][0], m[2][1], m[2][2]));
  *up = rm_norm(rm_vec(m[1][0], m[1][1], m[1][2]));
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::SetQuaternion. */
HRESULT rm_frame_SetQuaternion(rm_frame *f, rm_frame *ref, D3DRMQUATERNION FAR *q) {
  D3DRMMATRIX4D r;
  if (!q)
    return D3DRMERR_BADVALUE;
  D3DRMMatrixFromQuaternion(r, q);
  set_rows(f, ref, r);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::LookAt: turns the frame to the origin of a target
 * frame. */
HRESULT rm_frame_LookAt(rm_frame *f, rm_frame *target, rm_frame *ref,
                        D3DRMFRAMECONSTRAINT c) {
  D3DVECTOR a, b, d;
  if (!target)
    return D3DRMERR_BADOBJECT;
  rm_frame_GetPosition(f, ref, &a);
  rm_frame_GetPosition(target, ref, &b);
  d = rm_vec(b.x - a.x, b.y - a.y, b.z - a.z);
  /* A constraint keeps one rotation: remove that part of the
   * direction. */
  if (c == D3DRMCONSTRAIN_Y)
    d.y = 0.0f;
  else if (c == D3DRMCONSTRAIN_X)
    d.x = 0.0f;
  if (rm_dot(&d, &d) == 0.0f)
    return D3DRM_OK;
  return orient(f, ref, d, rm_vec(0.0f, 1.0f, 0.0f));
}

/* IDirect3DRMFrame::Transform: from the frame to the world. */
HRESULT rm_frame_Transform(rm_frame *f, D3DVECTOR FAR *dst, D3DVECTOR FAR *src) {
  D3DRMMATRIX4D m;
  if (!dst || !src)
    return D3DRMERR_BADVALUE;
  rm_frame_world(f, m);
  *dst = rm_xform(m, src);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::InverseTransform: from the world to the frame. */
HRESULT rm_frame_InverseTransform(rm_frame *f, D3DVECTOR FAR *dst, D3DVECTOR FAR *src) {
  D3DRMMATRIX4D m;
  if (!dst || !src)
    return D3DRMERR_BADVALUE;
  rm_frame_world(f, m);
  rm_inverse(m, m);
  *dst = rm_xform(m, src);
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::TransformVectors: from the frame to a reference
 * frame. */
HRESULT rm_frame_TransformVectors(rm_frame *f, rm_frame *ref, DWORD n, LPD3DVECTOR dst,
                                  LPD3DVECTOR src) {
  D3DRMMATRIX4D m;
  DWORD i;
  if (!dst || !src)
    return D3DRMERR_BADVALUE;
  to_ref(f, ref, m);
  for (i = 0; i < n; i++)
    dst[i] = rm_xform(m, &src[i]);
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::InverseTransformVectors: from a reference frame
 * to the frame. */
HRESULT rm_frame_InverseTransformVectors(rm_frame *f, rm_frame *ref, DWORD n, LPD3DVECTOR dst,
                                         LPD3DVECTOR src) {
  D3DRMMATRIX4D m;
  DWORD i;
  if (!dst || !src)
    return D3DRMERR_BADVALUE;
  to_ref(f, ref, m);
  rm_inverse(m, m);
  for (i = 0; i < n; i++)
    dst[i] = rm_xform(m, &src[i]);
  return D3DRM_OK;
}

/* ---- The motion ---- */

/* IDirect3DRMFrame::SetRotation: the frame turns theta radians about an
 * axis at each Move of 1. */
HRESULT rm_frame_SetRotation(rm_frame *f, rm_frame *ref, D3DVALUE x, D3DVALUE y, D3DVALUE z,
                             D3DVALUE theta) {
  D3DRMMATRIX4D m;
  D3DVECTOR a = rm_vec(x, y, z);
  ref_to_parent(f, ref, m);
  f->rot_axis = rm_xdir(m, &a);
  f->rot_theta = theta;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetRotation. */
HRESULT rm_frame_GetRotation(rm_frame *f, rm_frame *ref, LPD3DVECTOR axis, LPD3DVALUE theta) {
  D3DRMMATRIX4D m;
  if (!axis || !theta)
    return D3DRMERR_BADVALUE;
  ref_to_parent(f, ref, m);
  rm_inverse(m, m);
  *axis = rm_xdir(m, &f->rot_axis);
  *theta = f->rot_theta;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetVelocity. */
HRESULT rm_frame_SetVelocity(rm_frame *f, rm_frame *ref, D3DVALUE x, D3DVALUE y, D3DVALUE z,
                             BOOL with_rotation) {
  D3DRMMATRIX4D m;
  D3DVECTOR v = rm_vec(x, y, z);
  ref_to_parent(f, ref, m);
  f->vel = rm_xdir(m, &v);
  f->vel_rot = with_rotation;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetVelocity. */
HRESULT rm_frame_GetVelocity(rm_frame *f, rm_frame *ref, LPD3DVECTOR out, BOOL with_rotation) {
  D3DRMMATRIX4D m;
  (void)with_rotation;
  if (!out)
    return D3DRMERR_BADVALUE;
  ref_to_parent(f, ref, m);
  rm_inverse(m, m);
  *out = rm_xdir(m, &f->vel);
  return D3DRM_OK;
}

/* Calls the move callbacks of a frame of one order. */
static void call_moves(rm_frame *f, D3DVALUE delta, DWORD order) {
  rm_cb *c, *next;
  for (c = f->move_cbs; c; c = next) {
    next = c->next;
    if ((c->order & 1) != order)
      continue;
    if (c->order & CB_FRAME3)
      ((D3DRMFRAME3MOVECALLBACK)c->fn)(&f->if3, c->arg, delta);
    else
      ((D3DRMFRAMEMOVECALLBACK)c->fn)(&f->if1, c->arg, delta);
  }
}

/* Moves one frame and its children. */
static void move(rm_frame *f, D3DVALUE delta) {
  int i;
  f->hdr.refs++;
  if (f->rot_theta != 0.0f) {
    D3DRMMATRIX4D r;
    D3DVALUE t[3];
    for (i = 0; i < 3; i++)
      t[i] = f->m[3][i];
    rm_rotation(r, f->rot_axis.x, f->rot_axis.y, f->rot_axis.z, f->rot_theta * delta);
    rm_mul(f->m, f->m, r);
    for (i = 0; i < 3; i++)
      f->m[3][i] = t[i];
  }
  if (f->vel.x != 0.0f || f->vel.y != 0.0f || f->vel.z != 0.0f) {
    D3DVECTOR v = f->vel_rot ? rm_xdir(f->m, &f->vel) : f->vel;
    f->m[3][0] += v.x * delta;
    f->m[3][1] += v.y * delta;
    f->m[3][2] += v.z * delta;
  }
  call_moves(f, delta, D3DRMCALLBACK_PREORDER);
  for (i = 0; i < f->children.n; i++)
    move((rm_frame *)f->children.v[i], delta);
  call_moves(f, delta, D3DRMCALLBACK_POSTORDER);
  rm_obj_Release(&f->hdr);
}

/* IDirect3DRMFrame::Move: applies the motion of the frame and of its
 * children for a time. */
HRESULT rm_frame_Move(rm_frame *f, D3DVALUE delta) {
  move(f, delta);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::AddMoveCallback. */
HRESULT rm_frame_AddMoveCallback(rm_frame *f, D3DRMFRAMEMOVECALLBACK cb, LPVOID arg) {
  return rm_frame_AddMoveCallback2(f, cb, arg, D3DRMCALLBACK_PREORDER);
}

/* IDirect3DRMFrame2::AddMoveCallback, with an order. */
HRESULT rm_frame_AddMoveCallback2(rm_frame *f, D3DRMFRAMEMOVECALLBACK cb, LPVOID arg,
                                  DWORD flags) {
  if (!cb)
    return D3DRMERR_BADVALUE;
  return rm_cb_add(&f->move_cbs, (void (*)(void))cb, arg, flags & 1) ? D3DRMERR_BADALLOC
                                                                       : D3DRM_OK;
}

/* IDirect3DRMFrame3::AddMoveCallback. */
HRESULT rm_frame_AddMoveCallback3(rm_frame *f, D3DRMFRAME3MOVECALLBACK cb, LPVOID arg,
                                  DWORD flags) {
  if (!cb)
    return D3DRMERR_BADVALUE;
  return rm_cb_add(&f->move_cbs, (void (*)(void))cb, arg, (flags & 1) | CB_FRAME3)
             ? D3DRMERR_BADALLOC
             : D3DRM_OK;
}

/* IDirect3DRMFrame::DeleteMoveCallback. */
HRESULT rm_frame_DeleteMoveCallback(rm_frame *f, D3DRMFRAMEMOVECALLBACK cb, LPVOID arg) {
  return rm_cb_del(&f->move_cbs, (void (*)(void))cb, arg) ? D3DRMERR_NOTFOUND : D3DRM_OK;
}

/* IDirect3DRMFrame3::DeleteMoveCallback. */
HRESULT rm_frame_DeleteMoveCallback3(rm_frame *f, D3DRMFRAME3MOVECALLBACK cb, LPVOID arg) {
  return rm_cb_del(&f->move_cbs, (void (*)(void))cb, arg) ? D3DRMERR_NOTFOUND : D3DRM_OK;
}

/* ---- Colors, materials and textures ---- */

/* IDirect3DRMFrame::SetColor. */
HRESULT rm_frame_SetColor(rm_frame *f, D3DCOLOR c) {
  f->color = c;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetColorRGB. */
HRESULT rm_frame_SetColorRGB(rm_frame *f, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  f->color = D3DRMCreateColorRGB(r, g, b);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetColor. */
D3DCOLOR rm_frame_GetColor(rm_frame *f) {
  return f->color;
}

/* IDirect3DRMFrame2::SetMaterial. */
HRESULT rm_frame_SetMaterial(rm_frame *f, rm_mat *m) {
  rm_assign(&f->material, m);
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::GetMaterial. */
HRESULT rm_frame_GetMaterial(rm_frame *f, rm_mat **out) {
  rm_ref(f->material);
  *out = f->material;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetMaterialMode. */
HRESULT rm_frame_SetMaterialMode(rm_frame *f, D3DRMMATERIALMODE mode) {
  if ((unsigned)mode > D3DRMMATERIAL_FROMFRAME)
    return D3DRMERR_BADVALUE;
  f->mat_mode = mode;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetMaterialMode. */
D3DRMMATERIALMODE rm_frame_GetMaterialMode(rm_frame *f) {
  return f->mat_mode;
}

/* IDirect3DRMFrame3::SetMaterialOverride. */
HRESULT rm_frame_SetMaterialOverride(rm_frame *f, LPD3DRMMATERIALOVERRIDE o) {
  if (!o)
    return D3DRMERR_BADVALUE;
  f->override = *o;
  f->override.lpD3DRMTex = NULL;
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::GetMaterialOverride. */
HRESULT rm_frame_GetMaterialOverride(rm_frame *f, LPD3DRMMATERIALOVERRIDE o) {
  if (!o)
    return D3DRMERR_BADVALUE;
  *o = f->override;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetTexture. */
HRESULT rm_frame_SetTexture(rm_frame *f, rm_tex *t) {
  rm_assign(&f->texture, t);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetTexture. */
HRESULT rm_frame_GetTexture(rm_frame *f, rm_tex **out) {
  rm_ref(f->texture);
  *out = f->texture;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetTextureTopology. */
HRESULT rm_frame_SetTextureTopology(rm_frame *f, BOOL u, BOOL v) {
  f->wrap_u = u;
  f->wrap_v = v;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetTextureTopology. */
HRESULT rm_frame_GetTextureTopology(rm_frame *f, BOOL FAR *u, BOOL FAR *v) {
  if (!u || !v)
    return D3DRMERR_BADVALUE;
  *u = f->wrap_u;
  *v = f->wrap_v;
  return D3DRM_OK;
}

/* ---- The scene: background and fog ---- */

/* IDirect3DRMFrame::SetSceneBackground. */
HRESULT rm_frame_SetSceneBackground(rm_frame *f, D3DCOLOR c) {
  f->bg = c;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetSceneBackgroundRGB. */
HRESULT rm_frame_SetSceneBackgroundRGB(rm_frame *f, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  f->bg = D3DRMCreateColorRGB(r, g, b);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetSceneBackground. */
D3DCOLOR rm_frame_GetSceneBackground(rm_frame *f) {
  return f->bg;
}

/* IDirect3DRMFrame::SetSceneBackgroundImage. */
HRESULT rm_frame_SetSceneBackgroundImage(rm_frame *f, rm_tex *t) {
  rm_assign(&f->bg_image, t);
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetSceneBackgroundDepth: not in this library. */
HRESULT rm_frame_SetSceneBackgroundDepth(rm_frame *f, LPDIRECTDRAWSURFACE s) {
  (void)f;
  (void)s;
  return E_NOTIMPL;
}

/* IDirect3DRMFrame::GetSceneBackgroundDepth. */
HRESULT rm_frame_GetSceneBackgroundDepth(rm_frame *f, LPDIRECTDRAWSURFACE FAR *s) {
  (void)f;
  if (!s)
    return D3DRMERR_BADVALUE;
  *s = NULL;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::SetSceneFogEnable. */
HRESULT rm_frame_SetSceneFogEnable(rm_frame *f, BOOL on) {
  f->fog_enable = on;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetSceneFogEnable. */
BOOL rm_frame_GetSceneFogEnable(rm_frame *f) {
  return f->fog_enable;
}

/* IDirect3DRMFrame::SetSceneFogMode. */
HRESULT rm_frame_SetSceneFogMode(rm_frame *f, D3DRMFOGMODE mode) {
  if ((unsigned)mode > D3DRMFOG_EXPONENTIALSQUARED)
    return D3DRMERR_BADVALUE;
  f->fog_mode = mode;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetSceneFogMode. */
D3DRMFOGMODE rm_frame_GetSceneFogMode(rm_frame *f) {
  return f->fog_mode;
}

/* IDirect3DRMFrame::SetSceneFogColor. */
HRESULT rm_frame_SetSceneFogColor(rm_frame *f, D3DCOLOR c) {
  f->fog_color = c;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetSceneFogColor. */
D3DCOLOR rm_frame_GetSceneFogColor(rm_frame *f) {
  return f->fog_color;
}

/* IDirect3DRMFrame::SetSceneFogParams. */
HRESULT rm_frame_SetSceneFogParams(rm_frame *f, D3DVALUE start, D3DVALUE end,
                                   D3DVALUE density) {
  f->fog_start = start;
  f->fog_end = end;
  f->fog_density = density;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetSceneFogParams. */
HRESULT rm_frame_GetSceneFogParams(rm_frame *f, D3DVALUE FAR *start, D3DVALUE FAR *end,
                                   D3DVALUE FAR *density) {
  if (start)
    *start = f->fog_start;
  if (end)
    *end = f->fog_end;
  if (density)
    *density = f->fog_density;
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::SetSceneFogMethod. */
HRESULT rm_frame_SetSceneFogMethod(rm_frame *f, DWORD method) {
  f->fog_method = method;
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::GetSceneFogMethod. */
HRESULT rm_frame_GetSceneFogMethod(rm_frame *f, LPDWORD method) {
  if (!method)
    return D3DRMERR_BADVALUE;
  *method = f->fog_method;
  return D3DRM_OK;
}

/* ---- Other options ---- */

/* IDirect3DRMFrame::SetZbufferMode. */
HRESULT rm_frame_SetZbufferMode(rm_frame *f, D3DRMZBUFFERMODE mode) {
  if ((unsigned)mode > D3DRMZBUFFER_DISABLE)
    return D3DRMERR_BADVALUE;
  f->zmode = mode;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetZbufferMode. */
D3DRMZBUFFERMODE rm_frame_GetZbufferMode(rm_frame *f) {
  return f->zmode;
}

/* IDirect3DRMFrame::SetSortMode. */
HRESULT rm_frame_SetSortMode(rm_frame *f, D3DRMSORTMODE mode) {
  if ((unsigned)mode > D3DRMSORT_BACKTOFRONT)
    return D3DRMERR_BADVALUE;
  f->sort = mode;
  return D3DRM_OK;
}

/* IDirect3DRMFrame::GetSortMode. */
D3DRMSORTMODE rm_frame_GetSortMode(rm_frame *f) {
  return f->sort;
}

/* IDirect3DRMFrame2::SetInheritAxes. */
HRESULT rm_frame_SetInheritAxes(rm_frame *f, BOOL on) {
  f->inherit_axes = on;
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::GetInheritAxes. */
BOOL rm_frame_GetInheritAxes(rm_frame *f) {
  return f->inherit_axes;
}

/* IDirect3DRMFrame2::SetAxes. */
HRESULT rm_frame_SetAxes(rm_frame *f, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux,
                         D3DVALUE uy, D3DVALUE uz) {
  f->axes_dir = rm_vec(dx, dy, dz);
  f->axes_up = rm_vec(ux, uy, uz);
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::GetAxes. */
HRESULT rm_frame_GetAxes(rm_frame *f, LPD3DVECTOR dir, LPD3DVECTOR up) {
  if (!dir || !up)
    return D3DRMERR_BADVALUE;
  *dir = f->axes_dir;
  *up = f->axes_up;
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::SetBox. */
HRESULT rm_frame_SetBox(rm_frame *f, LPD3DRMBOX box) {
  if (!box)
    return D3DRMERR_BADVALUE;
  f->box = *box;
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::GetBox. */
HRESULT rm_frame_GetBox(rm_frame *f, LPD3DRMBOX box) {
  if (!box)
    return D3DRMERR_BADVALUE;
  *box = f->box;
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::SetBoxEnable. */
HRESULT rm_frame_SetBoxEnable(rm_frame *f, BOOL on) {
  f->box_enable = on;
  return D3DRM_OK;
}

/* IDirect3DRMFrame2::GetBoxEnable. */
BOOL rm_frame_GetBoxEnable(rm_frame *f) {
  return f->box_enable;
}

/* Adds a box in a frame, with a transform, to a box. */
static void add_box(D3DRMBOX *acc, int *have, const D3DRMBOX *b, D3DRMMATRIX4D m) {
  int i;
  for (i = 0; i < 8; i++) {
    D3DVECTOR p = rm_vec(i & 1 ? b->max.x : b->min.x, i & 2 ? b->max.y : b->min.y,
                         i & 4 ? b->max.z : b->min.z);
    p = rm_xform(m, &p);
    if (!*have) {
      acc->min = acc->max = p;
      *have = 1;
      continue;
    }
    acc->min.x = p.x < acc->min.x ? p.x : acc->min.x;
    acc->min.y = p.y < acc->min.y ? p.y : acc->min.y;
    acc->min.z = p.z < acc->min.z ? p.z : acc->min.z;
    acc->max.x = p.x > acc->max.x ? p.x : acc->max.x;
    acc->max.y = p.y > acc->max.y ? p.y : acc->max.y;
    acc->max.z = p.z > acc->max.z ? p.z : acc->max.z;
  }
}

/* Adds the boxes of the visuals of a frame and of its children. m is the
 * transform from the frame to the frame of the box. */
static void hier_box(rm_frame *f, D3DRMMATRIX4D m, D3DRMBOX *acc, int *have, int depth) {
  int i;
  if (depth > 64)
    return;
  for (i = 0; i < f->visuals.n; i++) {
    rm_obj *v = f->visuals.v[i];
    D3DRMBOX b;
    if (v->kind == RM_KIND_MB && rm_mb_box((rm_mb *)v, &b))
      add_box(acc, have, &b, m);
    else if (v->kind == RM_KIND_MESH && rm_mesh_GetBox((rm_mesh *)v, &b) == D3DRM_OK)
      add_box(acc, have, &b, m);
    else if (v->kind == RM_KIND_FRAME)
      hier_box((rm_frame *)v, m, acc, have, depth + 1);
  }
  for (i = 0; i < f->children.n; i++) {
    rm_frame *c = (rm_frame *)f->children.v[i];
    D3DRMMATRIX4D cm;
    rm_mul(cm, c->m, m);
    hier_box(c, cm, acc, have, depth + 1);
  }
}

/* IDirect3DRMFrame3::GetHierarchyBox: the box of all the visuals of the
 * frame and its children, in the frame. */
HRESULT rm_frame_GetHierarchyBox(rm_frame *f, LPD3DRMBOX box) {
  D3DRMMATRIX4D m;
  int have = 0;
  if (!box)
    return D3DRMERR_BADVALUE;
  rm_identity(m);
  hier_box(f, m, box, &have, 0);
  if (!have)
    return D3DRMERR_BOXNOTSET;
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::SetTraversalOptions. */
HRESULT rm_frame_SetTraversalOptions(rm_frame *f, DWORD opt) {
  if (opt & ~(DWORD)(D3DRMFRAME_RENDERENABLE | D3DRMFRAME_PICKENABLE))
    return D3DRMERR_BADVALUE;
  f->traversal = opt;
  return D3DRM_OK;
}

/* IDirect3DRMFrame3::GetTraversalOptions. */
HRESULT rm_frame_GetTraversalOptions(rm_frame *f, LPDWORD opt) {
  if (!opt)
    return D3DRMERR_BADVALUE;
  *opt = f->traversal;
  return D3DRM_OK;
}

/* ---- The parts of a later part of the milestone ---- */

/* IDirect3DRMFrame::Load: .x files come in a later part. */
HRESULT rm_frame_Load(rm_frame *f, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                      D3DRMLOADTEXTURECALLBACK cb, LPVOID arg) {
  (void)f;
  (void)src;
  (void)name;
  (void)opt;
  (void)cb;
  (void)arg;
  return E_NOTIMPL;
}

/* IDirect3DRMFrame3::Load: .x files come in a later part. */
HRESULT rm_frame_Load3(rm_frame *f, LPVOID src, LPVOID name, D3DRMLOADOPTIONS opt,
                       D3DRMLOADTEXTURE3CALLBACK cb, LPVOID arg) {
  (void)cb;
  return rm_frame_Load(f, src, name, opt, NULL, arg);
}

/* IDirect3DRMFrame2::Save: .x files come in a later part. */
HRESULT rm_frame_Save(rm_frame *f, LPCSTR name, D3DRMXOFFORMAT fmt, D3DRMSAVEOPTIONS opt) {
  (void)f;
  (void)name;
  (void)fmt;
  (void)opt;
  return E_NOTIMPL;
}

/* IDirect3DRMFrame2::RayPick: picking comes in a later part. */
HRESULT rm_frame_RayPick(rm_frame *f, rm_frame *ref, LPD3DRMRAY ray, DWORD flags,
                         rm_array **out) {
  (void)f;
  (void)ref;
  (void)ray;
  (void)flags;
  (void)out;
  return E_NOTIMPL;
}
