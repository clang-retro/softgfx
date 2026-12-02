/* light.c - the lights, the materials and the wraps of retained mode.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* ---- Lights ---- */

/* Makes a light: a white ambient light. */
rm_light *rm_light_new(rm_d3drm *rm) {
  rm_light *l = (rm_light *)rm_obj_new(rm, RM_KIND_LIGHT, sizeof(rm_light),
                                       offsetof(rm_light, if1), "Light", NULL);
  if (!l)
    return NULL;
  l->type = D3DRMLIGHT_AMBIENT;
  l->r = l->g = l->b = 1.0f;
  l->att0 = 1.0f;
  l->range = 256.0f;
  l->umbra = 0.4f;
  l->penumbra = 0.5f;
  return l;
}

/* IDirect3DRMLight::SetType. */
HRESULT rm_light_SetType(rm_light *l, D3DRMLIGHTTYPE t) {
  if ((unsigned)t > D3DRMLIGHT_PARALLELPOINT)
    return D3DRMERR_BADVALUE;
  l->type = t;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetType. */
D3DRMLIGHTTYPE rm_light_GetType(rm_light *l) {
  return l->type;
}

/* IDirect3DRMLight::SetColor. */
HRESULT rm_light_SetColor(rm_light *l, D3DCOLOR c) {
  l->r = D3DRMColorGetRed(c);
  l->g = D3DRMColorGetGreen(c);
  l->b = D3DRMColorGetBlue(c);
  return D3DRM_OK;
}

/* IDirect3DRMLight::SetColorRGB. */
HRESULT rm_light_SetColorRGB(rm_light *l, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  l->r = r;
  l->g = g;
  l->b = b;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetColor. */
D3DCOLOR rm_light_GetColor(rm_light *l) {
  return D3DRMCreateColorRGB(l->r, l->g, l->b);
}

/* IDirect3DRMLight::SetRange. */
HRESULT rm_light_SetRange(rm_light *l, D3DVALUE v) {
  l->range = v;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetRange. */
D3DVALUE rm_light_GetRange(rm_light *l) {
  return l->range;
}

/* IDirect3DRMLight::SetUmbra: the angle of the full cone of a spot. */
HRESULT rm_light_SetUmbra(rm_light *l, D3DVALUE v) {
  l->umbra = v;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetUmbra. */
D3DVALUE rm_light_GetUmbra(rm_light *l) {
  return l->umbra;
}

/* IDirect3DRMLight::SetPenumbra: the angle of the outer cone of a
 * spot. */
HRESULT rm_light_SetPenumbra(rm_light *l, D3DVALUE v) {
  l->penumbra = v;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetPenumbra. */
D3DVALUE rm_light_GetPenumbra(rm_light *l) {
  return l->penumbra;
}

/* IDirect3DRMLight::SetConstantAttenuation. */
HRESULT rm_light_SetConstantAttenuation(rm_light *l, D3DVALUE v) {
  l->att0 = v;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetConstantAttenuation. */
D3DVALUE rm_light_GetConstantAttenuation(rm_light *l) {
  return l->att0;
}

/* IDirect3DRMLight::SetLinearAttenuation. */
HRESULT rm_light_SetLinearAttenuation(rm_light *l, D3DVALUE v) {
  l->att1 = v;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetLinearAttenuation. */
D3DVALUE rm_light_GetLinearAttenuation(rm_light *l) {
  return l->att1;
}

/* IDirect3DRMLight::SetQuadraticAttenuation. */
HRESULT rm_light_SetQuadraticAttenuation(rm_light *l, D3DVALUE v) {
  l->att2 = v;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetQuadraticAttenuation. */
D3DVALUE rm_light_GetQuadraticAttenuation(rm_light *l) {
  return l->att2;
}

/* IDirect3DRMLight::SetEnableFrame: the light lights only the visuals
 * of this frame and of its children (NULL: all). */
HRESULT rm_light_SetEnableFrame(rm_light *l, rm_frame *f) {
  l->enable_frame = f;
  return D3DRM_OK;
}

/* IDirect3DRMLight::GetEnableFrame. */
HRESULT rm_light_GetEnableFrame(rm_light *l, rm_frame **out) {
  rm_ref(l->enable_frame);
  *out = l->enable_frame;
  return D3DRM_OK;
}

/* ---- Materials ---- */

/* Makes a material: white specular highlights of power 1. */
rm_mat *rm_mat_new(rm_d3drm *rm) {
  rm_mat *m = (rm_mat *)rm_obj_new(rm, RM_KIND_MAT, sizeof(rm_mat), offsetof(rm_mat, if1),
                                   "Material", NULL);
  if (!m)
    return NULL;
  m->power = 1.0f;
  m->spec[0] = m->spec[1] = m->spec[2] = 1.0f;
  return m;
}

/* IDirect3DRMMaterial::SetPower. */
HRESULT rm_mat_SetPower(rm_mat *m, D3DVALUE p) {
  m->power = p;
  return D3DRM_OK;
}

/* IDirect3DRMMaterial::GetPower. */
D3DVALUE rm_mat_GetPower(rm_mat *m) {
  return m->power;
}

/* Sets three values. */
static HRESULT set3(D3DVALUE *d, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  d[0] = r;
  d[1] = g;
  d[2] = b;
  return D3DRM_OK;
}

/* Gives three values. */
static HRESULT get3(const D3DVALUE *s, D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) {
  if (!r || !g || !b)
    return D3DRMERR_BADVALUE;
  *r = s[0];
  *g = s[1];
  *b = s[2];
  return D3DRM_OK;
}

/* IDirect3DRMMaterial::SetSpecular. */
HRESULT rm_mat_SetSpecular(rm_mat *m, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return set3(m->spec, r, g, b);
}

/* IDirect3DRMMaterial::GetSpecular. */
HRESULT rm_mat_GetSpecular(rm_mat *m, D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) {
  return get3(m->spec, r, g, b);
}

/* IDirect3DRMMaterial::SetEmissive. */
HRESULT rm_mat_SetEmissive(rm_mat *m, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  return set3(m->emis, r, g, b);
}

/* IDirect3DRMMaterial::GetEmissive. */
HRESULT rm_mat_GetEmissive(rm_mat *m, D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) {
  return get3(m->emis, r, g, b);
}

/* IDirect3DRMMaterial2::SetAmbient: the color for the ambient light
 * (when not set, the color of the face). */
HRESULT rm_mat_SetAmbient(rm_mat *m, D3DVALUE r, D3DVALUE g, D3DVALUE b) {
  m->has_amb = 1;
  return set3(m->amb, r, g, b);
}

/* IDirect3DRMMaterial2::GetAmbient. */
HRESULT rm_mat_GetAmbient(rm_mat *m, D3DVALUE FAR *r, D3DVALUE FAR *g, D3DVALUE FAR *b) {
  return get3(m->amb, r, g, b);
}

/* ---- Wraps ---- */

/* Releases the contents of a wrap. */
static void wrap_free(rm_obj *o) {
  rm_unref(((rm_wrap *)o)->ref);
}

/* Makes a wrap. */
rm_wrap *rm_wrap_new(rm_d3drm *rm) {
  rm_wrap *w = (rm_wrap *)rm_obj_new(rm, RM_KIND_WRAP, sizeof(rm_wrap), offsetof(rm_wrap, if1),
                                     "Wrap", wrap_free);
  if (!w)
    return NULL;
  w->d = rm_vec(0.0f, 0.0f, 1.0f);
  w->u = rm_vec(0.0f, 1.0f, 0.0f);
  w->su = w->sv = 1.0f;
  return w;
}

/* IDirect3DRMWrap::Init. */
HRESULT rm_wrap_Init(rm_wrap *w, D3DRMWRAPTYPE type, rm_frame *ref, D3DVALUE ox, D3DVALUE oy,
                     D3DVALUE oz, D3DVALUE dx, D3DVALUE dy, D3DVALUE dz, D3DVALUE ux,
                     D3DVALUE uy, D3DVALUE uz, D3DVALUE ou, D3DVALUE ov, D3DVALUE su,
                     D3DVALUE sv) {
  if ((unsigned)type > D3DRMWRAP_BOX)
    return D3DRMERR_BADVALUE;
  w->type = type;
  rm_assign(&w->ref, ref);
  w->o = rm_vec(ox, oy, oz);
  w->d = rm_norm(rm_vec(dx, dy, dz));
  w->u = rm_norm(rm_vec(ux, uy, uz));
  w->ou = ou;
  w->ov = ov;
  w->su = su;
  w->sv = sv;
  return D3DRM_OK;
}

/* Gives the texture coordinates of a wrap for a point and a normal. */
static void wrap_uv(rm_wrap *w, D3DVECTOR p, D3DVECTOR n, D3DVALUE *u, D3DVALUE *v) {
  const D3DVALUE pi = 3.14159265f;
  D3DVECTOR x = rm_cross(&w->u, &w->d), q;
  D3DVALUE px, py, pz;
  q = rm_vec(p.x - w->o.x, p.y - w->o.y, p.z - w->o.z);
  px = rm_dot(&q, &x);
  py = rm_dot(&q, &w->u);
  pz = rm_dot(&q, &w->d);
  switch (w->type) {
  case D3DRMWRAP_CYLINDER:
    *u = (D3DVALUE)atan2(px, pz) / (2.0f * pi) + 0.5f;
    *v = -py;
    break;
  case D3DRMWRAP_SPHERE: {
    D3DVALUE l = (D3DVALUE)sqrt(px * px + py * py + pz * pz);
    *u = (D3DVALUE)atan2(px, pz) / (2.0f * pi) + 0.5f;
    *v = l > 0.0f ? (D3DVALUE)acos(py / l) / pi : 0.0f;
    break;
  }
  case D3DRMWRAP_CHROME:
    /* The normal gives the place on a sphere. */
    *u = 0.5f + 0.5f * rm_dot(&n, &x);
    *v = 0.5f - 0.5f * rm_dot(&n, &w->u);
    break;
  default:
    *u = px;
    *v = -py;
    break;
  }
  *u = *u * w->su + w->ou;
  *v = *v * w->sv + w->ov;
}

/* Applies a wrap to the vertices of an object, with a transform from
 * the object to the frame of the wrap. */
static HRESULT apply(rm_wrap *w, rm_obj *o, D3DRMMATRIX4D m) {
  int i;
  if (!o)
    return D3DRMERR_BADOBJECT;
  if (o->kind == RM_KIND_MB) {
    rm_mb *mb = (rm_mb *)o;
    for (i = 0; i < mb->nverts; i++) {
      D3DVECTOR p = rm_xform(m, &mb->verts[i].p), n = rm_vec(0.0f, 0.0f, 0.0f);
      int f, k;
      /* A normal of a face at the vertex, for the chrome wrap. */
      for (f = 0; f < mb->faces.n && n.x == 0.0f && n.y == 0.0f && n.z == 0.0f; f++) {
        rm_face *fc = (rm_face *)mb->faces.v[f];
        for (k = 0; k < fc->n; k++)
          if (fc->vi[k] == i) {
            n = rm_face_vnormal(fc, k);
            n = rm_norm(rm_xdir(m, &n));
            break;
          }
      }
      wrap_uv(w, p, n, &mb->verts[i].u, &mb->verts[i].v);
    }
    return D3DRM_OK;
  }
  if (o->kind == RM_KIND_MESH) {
    rm_mesh *me = (rm_mesh *)o;
    unsigned g, k;
    for (g = 0; g < me->ngroups; g++)
      for (k = 0; k < me->groups[g].nverts; k++) {
        D3DRMVERTEX *v = &me->groups[g].verts[k];
        D3DVECTOR p = rm_xform(m, &v->position), n = rm_norm(rm_xdir(m, &v->normal));
        wrap_uv(w, p, n, &v->tu, &v->tv);
      }
    return D3DRM_OK;
  }
  return D3DRMERR_BADOBJECT;
}

/* IDirect3DRMWrap::Apply: the object is in the frame of the wrap. */
HRESULT rm_wrap_Apply(rm_wrap *w, rm_obj *o) {
  D3DRMMATRIX4D m;
  rm_identity(m);
  return apply(w, o, m);
}

/* IDirect3DRMWrap::ApplyRelative: the object is in a frame. */
HRESULT rm_wrap_ApplyRelative(rm_wrap *w, rm_frame *f, rm_obj *o) {
  D3DRMMATRIX4D m, r;
  if (!f)
    return D3DRMERR_BADOBJECT;
  rm_frame_world(f, m);
  rm_frame_world(w->ref, r);
  rm_inverse(r, r);
  rm_mul(m, m, r);
  return apply(w, o, m);
}
