/* ik.c - interpolators of Direct3D retained mode.
 *
 * An interpolator records keys. The program calls a method of the
 * object interface of the interpolator (for example SetPosition of
 * IDirect3DRMFrame), and the interpolator keeps the values of the call
 * with its current index. The keys of one method (and of the same
 * reference frame, group or index) make a key chain. Interpolate
 * calculates the value of each key chain at an index and calls the
 * method of the attached objects with that value.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* The largest depth of interpolators in interpolators. */
#define MAX_DEPTH 16

/* The methods that make keys. */
enum {
  IK_VP_FRONT,
  IK_VP_BACK,
  IK_VP_FIELD,
  IK_VP_PLANE,
  IK_FR_POSITION,
  IK_FR_ROTATION,
  IK_FR_VELOCITY,
  IK_FR_ORIENTATION,
  IK_FR_COLOR,
  IK_FR_COLORRGB,
  IK_FR_BACKGROUND,
  IK_FR_BACKGROUNDRGB,
  IK_FR_FOGCOLOR,
  IK_FR_FOGPARAMS,
  IK_FR_QUATERNION,
  IK_ME_TRANSLATE,
  IK_ME_VERTICES,
  IK_ME_GROUPCOLOR,
  IK_ME_GROUPCOLORRGB,
  IK_LI_COLOR,
  IK_LI_COLORRGB,
  IK_LI_RANGE,
  IK_LI_UMBRA,
  IK_LI_PENUMBRA,
  IK_LI_CONSTANT,
  IK_LI_LINEAR,
  IK_LI_QUADRATIC,
  IK_TX_SIZE,
  IK_TX_ORIGIN,
  IK_TX_TRANSPARENT,
  IK_MA_POWER,
  IK_MA_SPECULAR,
  IK_MA_EMISSIVE
};

/* The values of one vertex of a SetVertices key: the position, the
 * normal, the texture coordinates and the color (4 values). */
#define VERTEX_VALUES 12

/* Releases the keys of an interpolator. */
static void clear_keys(rm_ik *ik) {
  int i;
  for (i = 0; i < ik->nkeys; i++) {
    rm_unref(ik->keys[i].ref);
    free(ik->keys[i].v);
  }
  free(ik->keys);
  ik->keys = NULL;
  ik->nkeys = ik->capkeys = 0;
}

/* Releases the contents of an interpolator. */
static void ik_free(rm_obj *o) {
  rm_ik *ik = (rm_ik *)o;
  clear_keys(ik);
  rm_list_clear(&ik->attached, 1);
}

/* Gives the class name of an interpolator kind. */
static const char *class_of(int kind) {
  switch (kind) {
  case RM_KIND_IK_VP:
    return "ViewportInterpolator";
  case RM_KIND_IK_FRAME:
    return "FrameInterpolator";
  case RM_KIND_IK_MESH:
    return "MeshInterpolator";
  case RM_KIND_IK_LIGHT:
    return "LightInterpolator";
  case RM_KIND_IK_MAT:
    return "MaterialInterpolator";
  default:
    return "TextureInterpolator";
  }
}

/* Makes an interpolator of a kind (RM_KIND_IK_*). */
rm_ik *rm_ik_new(rm_d3drm *rm, int kind) {
  return (rm_ik *)rm_obj_new(rm, kind, sizeof(rm_ik), offsetof(rm_ik, ifi), class_of(kind),
                             ik_free);
}

/* Gives 1 when an object is an interpolator. */
static int is_ik(const rm_obj *o) {
  return o->kind >= RM_KIND_IK_VP && o->kind <= RM_KIND_IK_TEX;
}

/* Gives the kind of object that an interpolator kind changes. */
static int target_kind(int kind) {
  switch (kind) {
  case RM_KIND_IK_VP:
    return RM_KIND_VP;
  case RM_KIND_IK_FRAME:
    return RM_KIND_FRAME;
  case RM_KIND_IK_MESH:
    return RM_KIND_MESH;
  case RM_KIND_IK_LIGHT:
    return RM_KIND_LIGHT;
  case RM_KIND_IK_MAT:
    return RM_KIND_MAT;
  default:
    return RM_KIND_TEX;
  }
}

/* ---- Keys ---- */

/* Adds a key with the current index. A key of the same chain and the
 * same index is replaced. */
static HRESULT add_key(rm_ik *ik, int method, rm_frame *ref, DWORD c0, DWORD c1, DWORD c2,
                       const D3DVALUE *v, int nv) {
  rm_ikey *k = NULL;
  D3DVALUE *copy = (D3DVALUE *)malloc((size_t)(nv ? nv : 1) * sizeof(D3DVALUE));
  int i;
  if (!copy)
    return D3DRMERR_BADALLOC;
  memcpy(copy, v, (size_t)nv * sizeof(D3DVALUE));
  for (i = 0; i < ik->nkeys; i++) {
    rm_ikey *o = &ik->keys[i];
    if (o->method == method && o->ref == (ref ? &ref->hdr : NULL) && o->chain[0] == c0 &&
        o->chain[1] == c1 && o->chain[2] == c2 && o->index == ik->index)
      k = o;
  }
  if (k) {
    free(k->v);
  } else {
    if (ik->nkeys == ik->capkeys) {
      int cap = ik->capkeys ? ik->capkeys * 2 : 8;
      rm_ikey *n = (rm_ikey *)realloc(ik->keys, (size_t)cap * sizeof(*n));
      if (!n) {
        free(copy);
        return D3DRMERR_BADALLOC;
      }
      ik->keys = n;
      ik->capkeys = cap;
    }
    k = &ik->keys[ik->nkeys++];
    memset(k, 0, sizeof(*k));
    k->method = method;
    k->ref = ref ? &ref->hdr : NULL;
    rm_ref(k->ref);
    k->chain[0] = c0;
    k->chain[1] = c1;
    k->chain[2] = c2;
    k->index = ik->index;
  }
  k->v = copy;
  k->nv = nv;
  return D3DRM_OK;
}

/* Puts the four parts of a color (red, green, blue, alpha) in v. */
static void color_values(D3DCOLOR c, D3DVALUE *v) {
  v[0] = (D3DVALUE)((c >> 16) & 0xFF) / 255.0f;
  v[1] = (D3DVALUE)((c >> 8) & 0xFF) / 255.0f;
  v[2] = (D3DVALUE)(c & 0xFF) / 255.0f;
  v[3] = (D3DVALUE)((c >> 24) & 0xFF) / 255.0f;
}

/* Gives a color from four parts (red, green, blue, alpha). */
static D3DCOLOR value_color(const D3DVALUE *v) {
  return ((D3DCOLOR)rm_byte(v[3]) << 24) | ((D3DCOLOR)rm_byte(v[0]) << 16) |
         ((D3DCOLOR)rm_byte(v[1]) << 8) | (D3DCOLOR)rm_byte(v[2]);
}

/* Adds a key of one, two, three or four values. */
static HRESULT key_n(rm_ik *ik, int method, rm_frame *ref, DWORD c0, D3DVALUE a, D3DVALUE b,
                     D3DVALUE c, D3DVALUE d, int n) {
  D3DVALUE v[4];
  v[0] = a;
  v[1] = b;
  v[2] = c;
  v[3] = d;
  return add_key(ik, method, ref, c0, 0, 0, v, n);
}

/* Adds a key of a color. */
static HRESULT key_color(rm_ik *ik, int method, DWORD c0, D3DCOLOR color) {
  D3DVALUE v[4];
  color_values(color, v);
  return add_key(ik, method, NULL, c0, 0, 0, v, 4);
}

/* IDirect3DRMViewport::SetFront of an interpolator. */
HRESULT rm_ik_SetFront(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_VP_FRONT, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMViewport::SetBack of an interpolator. */
HRESULT rm_ik_SetBack(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_VP_BACK, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMViewport::SetField of an interpolator. */
HRESULT rm_ik_SetField(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_VP_FIELD, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMViewport::SetPlane of an interpolator. */
HRESULT rm_ik_SetPlane(rm_ik *ik, D3DVALUE l, D3DVALUE r, D3DVALUE b, D3DVALUE t) {
  return key_n(ik, IK_VP_PLANE, NULL, 0, l, r, b, t, 4);
}

/* IDirect3DRMFrame::SetPosition of an interpolator. */
HRESULT rm_ik_SetPosition(rm_ik *ik, rm_frame *ref, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  return key_n(ik, IK_FR_POSITION, ref, 0, x, y, z, 0, 3);
}

/* IDirect3DRMFrame::SetRotation of an interpolator. */
HRESULT rm_ik_SetRotation(rm_ik *ik, rm_frame *ref, D3DVALUE x, D3DVALUE y, D3DVALUE z,
                          D3DVALUE theta) {
  return key_n(ik, IK_FR_ROTATION, ref, 0, x, y, z, theta, 4);
}

/* IDirect3DRMFrame::SetVelocity of an interpolator. */
HRESULT rm_ik_SetVelocity(rm_ik *ik, rm_frame *ref, D3DVALUE x, D3DVALUE y, D3DVALUE z,
                          BOOL with_rotation) {
  return key_n(ik, IK_FR_VELOCITY, ref, with_rotation ? 1 : 0, x, y, z, 0, 3);
}

/* IDirect3DRMFrame::SetOrientation of an interpolator. */
HRESULT rm_ik_SetOrientation(rm_ik *ik, rm_frame *ref, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz,
                             D3DVALUE ux, D3DVALUE uy, D3DVALUE uz) {
  D3DVALUE v[6];
  v[0] = dx;
  v[1] = dy;
  v[2] = dz;
  v[3] = ux;
  v[4] = uy;
  v[5] = uz;
  return add_key(ik, IK_FR_ORIENTATION, ref, 0, 0, 0, v, 6);
}

/* IDirect3DRMFrame::SetQuaternion of an interpolator. */
HRESULT rm_ik_SetQuaternion(rm_ik *ik, rm_frame *ref, D3DRMQUATERNION FAR *q) {
  if (!q)
    return D3DRMERR_BADVALUE;
  return key_n(ik, IK_FR_QUATERNION, ref, 0, q->s, q->v.x, q->v.y, q->v.z, 4);
}

/* SetColor of the frame and the light interfaces of an interpolator. */
HRESULT rm_ik_SetColor(rm_ik *ik, D3DCOLOR c) {
  return key_color(ik, ik->hdr.kind == RM_KIND_IK_LIGHT ? IK_LI_COLOR : IK_FR_COLOR, 0, c);
}

/* SetColorRGB of the frame and the light interfaces of an
 * interpolator. */
HRESULT rm_ik_SetColorRGB(rm_ik *ik, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return key_n(ik, ik->hdr.kind == RM_KIND_IK_LIGHT ? IK_LI_COLORRGB : IK_FR_COLORRGB, NULL, 0, r,
               g, b, 0, 3);
}

/* IDirect3DRMFrame::SetSceneBackground of an interpolator. */
HRESULT rm_ik_SetSceneBackground(rm_ik *ik, D3DCOLOR c) {
  return key_color(ik, IK_FR_BACKGROUND, 0, c);
}

/* IDirect3DRMFrame::SetSceneBackgroundRGB of an interpolator. */
HRESULT rm_ik_SetSceneBackgroundRGB(rm_ik *ik, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return key_n(ik, IK_FR_BACKGROUNDRGB, NULL, 0, r, g, b, 0, 3);
}

/* IDirect3DRMFrame::SetSceneFogColor of an interpolator. */
HRESULT rm_ik_SetSceneFogColor(rm_ik *ik, D3DCOLOR c) {
  return key_color(ik, IK_FR_FOGCOLOR, 0, c);
}

/* IDirect3DRMFrame::SetSceneFogParams of an interpolator. */
HRESULT rm_ik_SetSceneFogParams(rm_ik *ik, D3DVALUE start, D3DVALUE end, D3DVALUE density) {
  return key_n(ik, IK_FR_FOGPARAMS, NULL, 0, start, end, density, 0, 3);
}

/* IDirect3DRMMesh::Translate of an interpolator. */
HRESULT rm_ik_Translate(rm_ik *ik, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  return key_n(ik, IK_ME_TRANSLATE, NULL, 0, x, y, z, 0, 3);
}

/* IDirect3DRMMesh::SetVertices of an interpolator. The group, the first
 * index and the count select the key chain. */
HRESULT rm_ik_SetVertices(rm_ik *ik, D3DRMGROUPINDEX g, unsigned index, unsigned count,
                          D3DRMVERTEX FAR *verts) {
  D3DVALUE *v;
  unsigned i;
  HRESULT r;
  if (!verts || count == 0 || count > 65536)
    return D3DRMERR_BADVALUE;
  v = (D3DVALUE *)malloc((size_t)count * VERTEX_VALUES * sizeof(D3DVALUE));
  if (!v)
    return D3DRMERR_BADALLOC;
  for (i = 0; i < count; i++) {
    D3DVALUE *o = &v[i * VERTEX_VALUES];
    o[0] = verts[i].position.x;
    o[1] = verts[i].position.y;
    o[2] = verts[i].position.z;
    o[3] = verts[i].normal.x;
    o[4] = verts[i].normal.y;
    o[5] = verts[i].normal.z;
    o[6] = verts[i].tu;
    o[7] = verts[i].tv;
    color_values(verts[i].color, &o[8]);
  }
  r = add_key(ik, IK_ME_VERTICES, NULL, (DWORD)g, index, count, v, (int)(count * VERTEX_VALUES));
  free(v);
  return r;
}

/* IDirect3DRMMesh::SetGroupColor of an interpolator. */
HRESULT rm_ik_SetGroupColor(rm_ik *ik, D3DRMGROUPINDEX g, D3DCOLOR c) {
  return key_color(ik, IK_ME_GROUPCOLOR, (DWORD)g, c);
}

/* IDirect3DRMMesh::SetGroupColorRGB of an interpolator. */
HRESULT rm_ik_SetGroupColorRGB(rm_ik *ik, D3DRMGROUPINDEX g, D3DVALUE r, D3DVALUE gr,
                               D3DVALUE b) {
  return key_n(ik, IK_ME_GROUPCOLORRGB, NULL, (DWORD)g, r, gr, b, 0, 3);
}

/* IDirect3DRMLight::SetRange of an interpolator. */
HRESULT rm_ik_SetRange(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_LI_RANGE, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMLight::SetUmbra of an interpolator. */
HRESULT rm_ik_SetUmbra(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_LI_UMBRA, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMLight::SetPenumbra of an interpolator. */
HRESULT rm_ik_SetPenumbra(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_LI_PENUMBRA, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMLight::SetConstantAttenuation of an interpolator. */
HRESULT rm_ik_SetConstantAttenuation(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_LI_CONSTANT, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMLight::SetLinearAttenuation of an interpolator. */
HRESULT rm_ik_SetLinearAttenuation(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_LI_LINEAR, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMLight::SetQuadraticAttenuation of an interpolator. */
HRESULT rm_ik_SetQuadraticAttenuation(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_LI_QUADRATIC, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMTexture::SetDecalSize of an interpolator. */
HRESULT rm_ik_SetDecalSize(rm_ik *ik, D3DVALUE w, D3DVALUE h) {
  return key_n(ik, IK_TX_SIZE, NULL, 0, w, h, 0, 0, 2);
}

/* IDirect3DRMTexture::SetDecalOrigin of an interpolator. */
HRESULT rm_ik_SetDecalOrigin(rm_ik *ik, LONG x, LONG y) {
  return key_n(ik, IK_TX_ORIGIN, NULL, 0, (D3DVALUE)x, (D3DVALUE)y, 0, 0, 2);
}

/* IDirect3DRMTexture::SetDecalTransparentColor of an interpolator. */
HRESULT rm_ik_SetDecalTransparentColor(rm_ik *ik, D3DCOLOR c) {
  return key_color(ik, IK_TX_TRANSPARENT, 0, c);
}

/* IDirect3DRMMaterial::SetPower of an interpolator. */
HRESULT rm_ik_SetPower(rm_ik *ik, D3DVALUE v) {
  return key_n(ik, IK_MA_POWER, NULL, 0, v, 0, 0, 0, 1);
}

/* IDirect3DRMMaterial::SetSpecular of an interpolator. */
HRESULT rm_ik_SetSpecular(rm_ik *ik, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return key_n(ik, IK_MA_SPECULAR, NULL, 0, r, g, b, 0, 3);
}

/* IDirect3DRMMaterial::SetEmissive of an interpolator. */
HRESULT rm_ik_SetEmissive(rm_ik *ik, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return key_n(ik, IK_MA_EMISSIVE, NULL, 0, r, g, b, 0, 3);
}

/* ---- The interpolator interface ---- */

/* Gives 1 when interpolator a has interpolator b in its attached
 * interpolators (or is b). */
static int contains(rm_ik *a, rm_ik *b, int depth) {
  int i;
  if (a == b)
    return 1;
  if (depth > MAX_DEPTH)
    return 1;
  for (i = 0; i < a->attached.n; i++)
    if (is_ik(a->attached.v[i]) && contains((rm_ik *)a->attached.v[i], b, depth + 1))
      return 1;
  return 0;
}

/* IDirect3DRMInterpolator::AttachObject: an object of the kind of the
 * interpolator, or an other interpolator. */
HRESULT rm_ik_AttachObject(rm_ik *ik, rm_obj *o) {
  if (!o)
    return D3DRMERR_BADOBJECT;
  if (is_ik(o)) {
    if (contains((rm_ik *)o, ik, 0))
      return D3DRMERR_BADOBJECT;
  } else if (o->kind != target_kind(ik->hdr.kind)) {
    return D3DRMERR_BADOBJECT;
  }
  if (rm_list_find(&ik->attached, o) >= 0)
    return D3DRM_OK;
  return rm_list_add(&ik->attached, o, 1) ? D3DRMERR_BADALLOC : D3DRM_OK;
}

/* IDirect3DRMInterpolator::GetAttachedObjects. */
HRESULT rm_ik_GetAttachedObjects(rm_ik *ik, rm_array **out) {
  *out = rm_array_new(RM_ARR_OBJECT, &ik->attached);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* IDirect3DRMInterpolator::DetachObject. */
HRESULT rm_ik_DetachObject(rm_ik *ik, rm_obj *o) {
  int i = o ? rm_list_find(&ik->attached, o) : -1;
  if (i < 0)
    return D3DRMERR_BADOBJECT;
  rm_list_remove(&ik->attached, i, 1);
  return D3DRM_OK;
}

/* Sets the index of an interpolator and of its attached
 * interpolators. */
static void set_index(rm_ik *ik, D3DVALUE v, int depth) {
  int i;
  if (depth > MAX_DEPTH)
    return;
  ik->index = v;
  for (i = 0; i < ik->attached.n; i++)
    if (is_ik(ik->attached.v[i]))
      set_index((rm_ik *)ik->attached.v[i], v, depth + 1);
}

/* IDirect3DRMInterpolator::SetIndex. */
HRESULT rm_ik_SetIndex(rm_ik *ik, D3DVALUE v) {
  set_index(ik, v, 0);
  return D3DRM_OK;
}

/* IDirect3DRMInterpolator::GetIndex. */
D3DVALUE rm_ik_GetIndex(rm_ik *ik) {
  return ik->index;
}

/* ---- Interpolation ---- */

/* Gives 1 when two keys are in the same key chain. */
static int same_chain(const rm_ikey *a, const rm_ikey *b) {
  return a->method == b->method && a->ref == b->ref && a->chain[0] == b->chain[0] &&
         a->chain[1] == b->chain[1] && a->chain[2] == b->chain[2];
}

/* Calculates the values of a key chain at index t. keys are the keys of
 * the chain in the order of their indices, and out gets nv values. */
static void chain_values(rm_ikey **keys, int n, D3DVALUE t, D3DVALUE start, D3DVALUE period,
                         DWORD opt, int closed, D3DVALUE *out, int nv) {
  int i, k, j, i0, i1, im, i2;
  D3DVALUE t0, t1, u, w[4];
  if (n == 1) {
    memcpy(out, keys[0]->v, (size_t)nv * sizeof(D3DVALUE));
    return;
  }
  /* The segment from key i to key i + 1 that holds t. */
  if (!closed && t <= keys[0]->index) {
    memcpy(out, keys[0]->v, (size_t)nv * sizeof(D3DVALUE));
    return;
  }
  if (!closed && t >= keys[n - 1]->index) {
    memcpy(out, keys[n - 1]->v, (size_t)nv * sizeof(D3DVALUE));
    return;
  }
  i = -1;
  for (k = 0; k < n; k++)
    if (keys[k]->index <= t)
      i = k;
  if (i < 0) {
    /* Closed: t is before the first key, after the last key of the
     * period before. */
    i = n - 1;
    t += period;
  }
  i0 = i;
  i1 = i + 1 < n ? i + 1 : 0;
  t0 = keys[i0]->index;
  t1 = i1 > i0 ? keys[i1]->index : keys[i1]->index + period;
  u = t1 > t0 ? (t - t0) / (t1 - t0) : 0.0f;
  (void)start;
  if (opt & D3DRMINTERPOLATION_NEAREST) {
    memcpy(out, (u < 0.5f ? keys[i0] : keys[i1])->v, (size_t)nv * sizeof(D3DVALUE));
    return;
  }
  if (opt & D3DRMINTERPOLATION_SPLINE) {
    /* A uniform cubic B-spline over the keys before and after the
     * segment. */
    im = i0 > 0 ? i0 - 1 : (closed ? n - 1 : 0);
    i2 = i1 + 1 < n ? i1 + 1 : (closed ? (i1 + 1) % n : n - 1);
    if (!closed && i1 == 0)
      i1 = n - 1;
    w[0] = (1 - u) * (1 - u) * (1 - u) / 6.0f;
    w[1] = (3 * u * u * u - 6 * u * u + 4) / 6.0f;
    w[2] = (-3 * u * u * u + 3 * u * u + 3 * u + 1) / 6.0f;
    w[3] = u * u * u / 6.0f;
    for (j = 0; j < nv; j++)
      out[j] = w[0] * keys[im]->v[j] + w[1] * keys[i0]->v[j] + w[2] * keys[i1]->v[j] +
               w[3] * keys[i2]->v[j];
    return;
  }
  for (j = 0; j < nv; j++)
    out[j] = keys[i0]->v[j] + (keys[i1]->v[j] - keys[i0]->v[j]) * u;
}

/* Calls the method of a key chain on an object with values v. */
static void apply(rm_obj *o, const rm_ikey *k, D3DVALUE *v, DWORD opt, const rm_ikey *prev) {
  rm_frame *f = (rm_frame *)o, *ref = (rm_frame *)k->ref;
  D3DRMQUATERNION q;
  unsigned i;
  switch (k->method) {
  case IK_VP_FRONT:
    rm_vp_SetFront((rm_vp *)o, v[0]);
    break;
  case IK_VP_BACK:
    rm_vp_SetBack((rm_vp *)o, v[0]);
    break;
  case IK_VP_FIELD:
    rm_vp_SetField((rm_vp *)o, v[0]);
    break;
  case IK_VP_PLANE:
    rm_vp_SetPlane((rm_vp *)o, v[0], v[1], v[2], v[3]);
    break;
  case IK_FR_POSITION:
    rm_frame_SetPosition(f, ref, v[0], v[1], v[2]);
    break;
  case IK_FR_ROTATION:
    rm_frame_SetRotation(f, ref, v[0], v[1], v[2], v[3]);
    break;
  case IK_FR_VELOCITY:
    rm_frame_SetVelocity(f, ref, v[0], v[1], v[2], k->chain[0] ? TRUE : FALSE);
    break;
  case IK_FR_ORIENTATION:
    rm_frame_SetOrientation(f, ref, v[0], v[1], v[2], v[3], v[4], v[5]);
    break;
  case IK_FR_QUATERNION: {
    D3DVALUE len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
    if (len > 0.0f) {
      q.s = v[0] / len;
      q.v = rm_vec(v[1] / len, v[2] / len, v[3] / len);
      rm_frame_SetQuaternion(f, ref, &q);
    }
    break;
  }
  case IK_FR_COLOR:
    rm_frame_SetColor(f, value_color(v));
    break;
  case IK_FR_COLORRGB:
    rm_frame_SetColorRGB(f, v[0], v[1], v[2]);
    break;
  case IK_FR_BACKGROUND:
    rm_frame_SetSceneBackground(f, value_color(v));
    break;
  case IK_FR_BACKGROUNDRGB:
    rm_frame_SetSceneBackgroundRGB(f, v[0], v[1], v[2]);
    break;
  case IK_FR_FOGCOLOR:
    rm_frame_SetSceneFogColor(f, value_color(v));
    break;
  case IK_FR_FOGPARAMS:
    rm_frame_SetSceneFogParams(f, v[0], v[1], v[2]);
    break;
  case IK_ME_TRANSLATE:
    rm_mesh_Translate((rm_mesh *)o, v[0], v[1], v[2]);
    break;
  case IK_ME_VERTICES: {
    unsigned count = (unsigned)k->chain[2];
    D3DRMVERTEX *vx = (D3DRMVERTEX *)malloc(count * sizeof(D3DRMVERTEX));
    if (!vx)
      break;
    for (i = 0; i < count; i++) {
      const D3DVALUE *s = &v[i * VERTEX_VALUES];
      vx[i].position = rm_vec(s[0], s[1], s[2]);
      vx[i].normal = rm_norm(rm_vec(s[3], s[4], s[5]));
      vx[i].tu = s[6];
      vx[i].tv = s[7];
      /* Without VERTEXCOLOR, the colors are those of the key before. */
      vx[i].color = value_color((opt & D3DRMINTERPOLATION_VERTEXCOLOR)
                                    ? &s[8]
                                    : &prev->v[i * VERTEX_VALUES + 8]);
    }
    rm_mesh_SetVertices((rm_mesh *)o, (D3DRMGROUPINDEX)k->chain[0], (unsigned)k->chain[1], count,
                        vx);
    free(vx);
    break;
  }
  case IK_ME_GROUPCOLOR:
    rm_mesh_SetGroupColor((rm_mesh *)o, (D3DRMGROUPINDEX)k->chain[0], value_color(v));
    break;
  case IK_ME_GROUPCOLORRGB:
    rm_mesh_SetGroupColorRGB((rm_mesh *)o, (D3DRMGROUPINDEX)k->chain[0], v[0], v[1], v[2]);
    break;
  case IK_LI_COLOR:
    rm_light_SetColor((rm_light *)o, value_color(v));
    break;
  case IK_LI_COLORRGB:
    rm_light_SetColorRGB((rm_light *)o, v[0], v[1], v[2]);
    break;
  case IK_LI_RANGE:
    rm_light_SetRange((rm_light *)o, v[0]);
    break;
  case IK_LI_UMBRA:
    rm_light_SetUmbra((rm_light *)o, v[0]);
    break;
  case IK_LI_PENUMBRA:
    rm_light_SetPenumbra((rm_light *)o, v[0]);
    break;
  case IK_LI_CONSTANT:
    rm_light_SetConstantAttenuation((rm_light *)o, v[0]);
    break;
  case IK_LI_LINEAR:
    rm_light_SetLinearAttenuation((rm_light *)o, v[0]);
    break;
  case IK_LI_QUADRATIC:
    rm_light_SetQuadraticAttenuation((rm_light *)o, v[0]);
    break;
  case IK_TX_SIZE:
    rm_tex_SetDecalSize((rm_tex *)o, v[0], v[1]);
    break;
  case IK_TX_ORIGIN:
    rm_tex_SetDecalOrigin((rm_tex *)o, (LONG)floorf(v[0] + 0.5f), (LONG)floorf(v[1] + 0.5f));
    break;
  case IK_TX_TRANSPARENT:
    rm_tex_SetDecalTransparentColor((rm_tex *)o, value_color(v));
    break;
  case IK_MA_POWER:
    rm_mat_SetPower((rm_mat *)o, v[0]);
    break;
  case IK_MA_SPECULAR:
    rm_mat_SetSpecular((rm_mat *)o, v[0], v[1], v[2]);
    break;
  case IK_MA_EMISSIVE:
    rm_mat_SetEmissive((rm_mat *)o, v[0], v[1], v[2]);
    break;
  default:
    break;
  }
}

/* Interpolates the key chains of an interpolator at index t and gives
 * the values to the object o, or to the attached objects when o is
 * NULL. */
static HRESULT interpolate(rm_ik *ik, D3DVALUE t, rm_obj *o, DWORD opt, int depth) {
  D3DVALUE start, end, period, *vals = NULL;
  rm_ikey **chain = NULL;
  char *done = NULL;
  int i, j, n, a, closed = (opt & D3DRMINTERPOLATION_CLOSED) != 0, maxv = 0;
  HRESULT hr = D3DRM_OK;
  if (depth > MAX_DEPTH)
    return D3DRMERR_BADOBJECT;
  if (o && !is_ik(o) && o->kind != target_kind(ik->hdr.kind))
    return D3DRMERR_BADOBJECT;
  /* The attached interpolators (or o) interpolate their own keys. */
  for (a = 0; a < (o ? 1 : ik->attached.n); a++) {
    rm_obj *x = o ? o : ik->attached.v[a];
    if (is_ik(x))
      interpolate((rm_ik *)x, t, NULL, opt, depth + 1);
  }
  if (ik->nkeys == 0 || (o && is_ik(o)))
    return D3DRM_OK;
  /* The span of the indices. */
  start = end = ik->keys[0].index;
  for (i = 0; i < ik->nkeys; i++) {
    start = ik->keys[i].index < start ? ik->keys[i].index : start;
    end = ik->keys[i].index > end ? ik->keys[i].index : end;
    maxv = ik->keys[i].nv > maxv ? ik->keys[i].nv : maxv;
  }
  period = end - start;
  if (closed && period > 0.0f) {
    t = start + fmodf(t - start, period);
    if (t < start)
      t += period;
  }
  chain = (rm_ikey **)malloc((size_t)ik->nkeys * sizeof(*chain));
  done = (char *)calloc((size_t)ik->nkeys, 1);
  vals = (D3DVALUE *)malloc((size_t)(maxv ? maxv : 1) * sizeof(D3DVALUE));
  if (!chain || !done || !vals) {
    hr = D3DRMERR_BADALLOC;
    goto out;
  }
  for (i = 0; i < ik->nkeys; i++) {
    const rm_ikey *nearest;
    if (done[i])
      continue;
    /* The keys of the chain of key i, in the order of their indices. */
    n = 0;
    for (j = i; j < ik->nkeys; j++) {
      if (done[j] || !same_chain(&ik->keys[i], &ik->keys[j]))
        continue;
      done[j] = 1;
      /* A closed interpolation does not use the keys at the end of the
       * span. */
      if (closed && period > 0.0f && ik->keys[j].index >= end)
        continue;
      chain[n++] = &ik->keys[j];
    }
    if (n == 0)
      continue;
    for (j = 1; j < n; j++) {
      rm_ikey *k = chain[j];
      int m = j;
      while (m > 0 && chain[m - 1]->index > k->index) {
        chain[m] = chain[m - 1];
        m--;
      }
      chain[m] = k;
    }
    chain_values(chain, n, t, start, period, opt, closed && period > 0.0f, vals, chain[0]->nv);
    /* The key at or before t gives the values that are not
     * interpolated. */
    nearest = chain[0];
    for (j = 0; j < n; j++)
      if (chain[j]->index <= t)
        nearest = chain[j];
    for (a = 0; a < (o ? 1 : ik->attached.n); a++) {
      rm_obj *x = o ? o : ik->attached.v[a];
      if (!is_ik(x))
        apply(x, chain[0], vals, opt, nearest);
    }
  }
out:
  free(chain);
  free(done);
  free(vals);
  return hr;
}

/* IDirect3DRMInterpolator::Interpolate: sets the values of the key
 * chains at an index on an object, or on the attached objects when the
 * object is NULL. */
HRESULT rm_ik_Interpolate(rm_ik *ik, D3DVALUE index, rm_obj *o, D3DRMINTERPOLATIONOPTIONS opt) {
  return interpolate(ik, index, o, opt, 0);
}

/* Makes a copy of the keys and the index of an interpolator (Clone).
 * The copy has no attached objects. Gives NULL when no memory. */
rm_ik *rm_ik_clone(rm_ik *ik) {
  rm_ik *n = rm_ik_new(ik->hdr.rm, ik->hdr.kind);
  int i;
  if (!n)
    return NULL;
  n->index = ik->index;
  for (i = 0; i < ik->nkeys; i++) {
    const rm_ikey *k = &ik->keys[i];
    n->index = k->index;
    if (add_key(n, k->method, (rm_frame *)k->ref, k->chain[0], k->chain[1], k->chain[2], k->v,
                k->nv) != D3DRM_OK) {
      rm_unref(n);
      return NULL;
    }
  }
  n->index = ik->index;
  return n;
}
