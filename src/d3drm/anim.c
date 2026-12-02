/* anim.c - animations and animation sets of Direct3D retained mode.
 *
 * An animation has rotation keys, scale keys and position keys. SetTime
 * calculates the value of each kind of key at a time and sets the
 * transform of the frame of the animation.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>

#include "d3drm_int.h"

/* Releases the contents of an animation. */
static void anim_free(rm_obj *o) {
  rm_anim *a = (rm_anim *)o;
  free(a->keys);
  rm_unref(a->frame);
}

/* Makes an animation. */
rm_anim *rm_anim_new(rm_d3drm *rm) {
  rm_anim *a = (rm_anim *)rm_obj_new(rm, RM_KIND_ANIM, sizeof(rm_anim), offsetof(rm_anim, if1),
                                     "Animation", anim_free);
  if (a) {
    a->options = D3DRMANIMATION_CLOSED | D3DRMANIMATION_LINEARPOSITION;
    a->next_id = 1;
  }
  return a;
}

/* Releases the contents of an animation set. */
static void aset_free(rm_obj *o) {
  rm_list_clear(&((rm_aset *)o)->anims, 1);
}

/* Makes an animation set. */
rm_aset *rm_aset_new(rm_d3drm *rm) {
  return (rm_aset *)rm_obj_new(rm, RM_KIND_ASET, sizeof(rm_aset), offsetof(rm_aset, if1),
                               "AnimationSet", aset_free);
}

/* ---- Keys ---- */

/* Adds a key in the order of time, after the keys of the same time.
 * Gives the new key, or NULL when no memory. */
static rm_key *add_key(rm_anim *a, DWORD type, D3DVALUE time) {
  int i;
  rm_key *k;
  if (a->nkeys == a->capkeys) {
    int cap = a->capkeys ? a->capkeys * 2 : 16;
    k = (rm_key *)realloc(a->keys, (size_t)cap * sizeof(*k));
    if (!k)
      return NULL;
    a->keys = k;
    a->capkeys = cap;
  }
  for (i = a->nkeys; i > 0 && a->keys[i - 1].time > time; i--)
    ;
  memmove(&a->keys[i + 1], &a->keys[i], (size_t)(a->nkeys - i) * sizeof(rm_key));
  a->nkeys++;
  k = &a->keys[i];
  memset(k, 0, sizeof(*k));
  k->type = type;
  k->time = time;
  k->id = a->next_id++;
  return k;
}

/* Removes key i. */
static void remove_key(rm_anim *a, int i) {
  memmove(&a->keys[i], &a->keys[i + 1], (size_t)(a->nkeys - i - 1) * sizeof(rm_key));
  a->nkeys--;
}

/* IDirect3DRMAnimation::AddRotateKey. */
HRESULT rm_anim_AddRotateKey(rm_anim *a, D3DVALUE time, D3DRMQUATERNION FAR *q) {
  rm_key *k;
  if (!q)
    return D3DRMERR_BADVALUE;
  k = add_key(a, D3DRMANIMATION_ROTATEKEY, time);
  if (!k)
    return D3DRMERR_BADALLOC;
  k->v[0] = q->s;
  k->v[1] = q->v.x;
  k->v[2] = q->v.y;
  k->v[3] = q->v.z;
  return D3DRM_OK;
}

/* Adds a key of three values. */
static HRESULT add_vector(rm_anim *a, DWORD type, D3DVALUE time, D3DVALUE x, D3DVALUE y,
                          D3DVALUE z) {
  rm_key *k = add_key(a, type, time);
  if (!k)
    return D3DRMERR_BADALLOC;
  k->v[0] = x;
  k->v[1] = y;
  k->v[2] = z;
  return D3DRM_OK;
}

/* IDirect3DRMAnimation::AddPositionKey. */
HRESULT rm_anim_AddPositionKey(rm_anim *a, D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  return add_vector(a, D3DRMANIMATION_POSITIONKEY, time, x, y, z);
}

/* IDirect3DRMAnimation::AddScaleKey. */
HRESULT rm_anim_AddScaleKey(rm_anim *a, D3DVALUE time, D3DVALUE x, D3DVALUE y, D3DVALUE z) {
  return add_vector(a, D3DRMANIMATION_SCALEKEY, time, x, y, z);
}

/* IDirect3DRMAnimation::DeleteKey: removes all the keys at a time. */
HRESULT rm_anim_DeleteKey(rm_anim *a, D3DVALUE time) {
  int i, found = 0;
  for (i = a->nkeys - 1; i >= 0; i--)
    if (a->keys[i].time == time) {
      remove_key(a, i);
      found = 1;
    }
  return found ? D3DRM_OK : D3DRMERR_NOSUCHKEY;
}

/* IDirect3DRMAnimation2::DeleteKeyByID. */
HRESULT rm_anim_DeleteKeyByID(rm_anim *a, DWORD id) {
  int i;
  for (i = 0; i < a->nkeys; i++)
    if (a->keys[i].id == id) {
      remove_key(a, i);
      return D3DRM_OK;
    }
  return D3DRMERR_NOSUCHKEY;
}

/* Copies the value of a key structure of the program into a key. */
static void key_value(rm_key *k, const D3DRMANIMATIONKEY *key) {
  if (k->type == D3DRMANIMATION_ROTATEKEY) {
    k->v[0] = key->dqRotateKey.s;
    k->v[1] = key->dqRotateKey.v.x;
    k->v[2] = key->dqRotateKey.v.y;
    k->v[3] = key->dqRotateKey.v.z;
  } else {
    k->v[0] = key->dvPositionKey.x;
    k->v[1] = key->dvPositionKey.y;
    k->v[2] = key->dvPositionKey.z;
  }
}

/* IDirect3DRMAnimation2::AddKey: adds a key, and writes its ID into the
 * key structure. */
HRESULT rm_anim_AddKey(rm_anim *a, LPD3DRMANIMATIONKEY key) {
  rm_key *k;
  if (!key || key->dwKeyType < D3DRMANIMATION_ROTATEKEY ||
      key->dwKeyType > D3DRMANIMATION_POSITIONKEY)
    return D3DRMERR_BADVALUE;
  k = add_key(a, key->dwKeyType, key->dvTime);
  if (!k)
    return D3DRMERR_BADALLOC;
  key_value(k, key);
  key->dwID = k->id;
  return D3DRM_OK;
}

/* IDirect3DRMAnimation2::ModifyKey: changes the value of the key with
 * the ID of the key structure. */
HRESULT rm_anim_ModifyKey(rm_anim *a, LPD3DRMANIMATIONKEY key) {
  int i;
  if (!key)
    return D3DRMERR_BADVALUE;
  for (i = 0; i < a->nkeys; i++)
    if (a->keys[i].id == key->dwID) {
      key_value(&a->keys[i], key);
      return D3DRM_OK;
    }
  return D3DRMERR_NOSUCHKEY;
}

/* IDirect3DRMAnimation2::GetKeys: gives the keys from time1 to time2.
 * With no key array, it gives the count. */
HRESULT rm_anim_GetKeys(rm_anim *a, D3DVALUE time1, D3DVALUE time2, DWORD FAR *count,
                        LPD3DRMANIMATIONKEY keys) {
  DWORD n = 0;
  int i;
  if (!count)
    return D3DRMERR_BADVALUE;
  for (i = 0; i < a->nkeys; i++) {
    const rm_key *k = &a->keys[i];
    D3DRMANIMATIONKEY *o;
    if (k->time < time1 || k->time > time2)
      continue;
    if (keys) {
      if (n >= *count)
        return D3DRMERR_BADVALUE;
      o = &keys[n];
      o->dwSize = sizeof(*o);
      o->dwKeyType = k->type;
      o->dvTime = k->time;
      o->dwID = k->id;
      if (k->type == D3DRMANIMATION_ROTATEKEY) {
        o->dqRotateKey.s = k->v[0];
        o->dqRotateKey.v.x = k->v[1];
        o->dqRotateKey.v.y = k->v[2];
        o->dqRotateKey.v.z = k->v[3];
      } else {
        o->dvPositionKey.x = k->v[0];
        o->dvPositionKey.y = k->v[1];
        o->dvPositionKey.z = k->v[2];
      }
    }
    n++;
  }
  *count = n;
  return n ? D3DRM_OK : D3DRMERR_NOSUCHKEY;
}

/* ---- Options and the frame ---- */

/* IDirect3DRMAnimation::SetOptions. OPEN and CLOSED, and LINEARPOSITION
 * and SPLINEPOSITION, cannot be together. */
HRESULT rm_anim_SetOptions(rm_anim *a, D3DRMANIMATIONOPTIONS flags) {
  if ((flags & (D3DRMANIMATION_OPEN | D3DRMANIMATION_CLOSED)) ==
          (D3DRMANIMATION_OPEN | D3DRMANIMATION_CLOSED) ||
      (flags & (D3DRMANIMATION_LINEARPOSITION | D3DRMANIMATION_SPLINEPOSITION)) ==
          (D3DRMANIMATION_LINEARPOSITION | D3DRMANIMATION_SPLINEPOSITION))
    return D3DRMERR_BADVALUE;
  a->options = flags;
  return D3DRM_OK;
}

/* IDirect3DRMAnimation::GetOptions. */
D3DRMANIMATIONOPTIONS rm_anim_GetOptions(rm_anim *a) {
  return a->options;
}

/* IDirect3DRMAnimation::SetFrame: the frame that the animation moves. */
HRESULT rm_anim_SetFrame(rm_anim *a, rm_frame *f) {
  rm_assign(&a->frame, f);
  return D3DRM_OK;
}

/* IDirect3DRMAnimation2::GetFrame. */
HRESULT rm_anim_GetFrame(rm_anim *a, rm_frame **out) {
  rm_ref(a->frame);
  *out = a->frame;
  return D3DRM_OK;
}

/* ---- The value at a time ---- */

/* Finds the keys of a type around a time. Gives the count of keys of the
 * type. idx gets the indices of the keys of the type (at most max), *seg
 * the first key of the segment and *f the place in the segment. */
static int segment(rm_anim *a, DWORD type, D3DVALUE time, int *idx, int max, int *seg,
                   D3DVALUE *f) {
  int n = 0, i;
  D3DVALUE t0, t1;
  for (i = 0; i < a->nkeys && n < max; i++)
    if (a->keys[i].type == type)
      idx[n++] = i;
  if (n == 0)
    return 0;
  t0 = a->keys[idx[0]].time;
  t1 = a->keys[idx[n - 1]].time;
  if ((a->options & D3DRMANIMATION_CLOSED) && t1 > t0) {
    time = t0 + (D3DVALUE)fmod(time - t0, t1 - t0);
    if (time < t0)
      time += t1 - t0;
  }
  *seg = 0;
  *f = 0.0f;
  if (n == 1 || time <= t0)
    return n;
  if (time >= t1) {
    *seg = n - 1;
    return n;
  }
  for (i = 0; i + 1 < n && a->keys[idx[i + 1]].time <= time; i++)
    ;
  *seg = i;
  if (i + 1 < n) {
    D3DVALUE a0 = a->keys[idx[i]].time, a1 = a->keys[idx[i + 1]].time;
    *f = a1 > a0 ? (time - a0) / (a1 - a0) : 0.0f;
  }
  return n;
}

/* Gives a value of a Catmull-Rom spline through p0, p1, p2 and p3, at f
 * between p1 and p2. */
static D3DVALUE spline(D3DVALUE p0, D3DVALUE p1, D3DVALUE p2, D3DVALUE p3, D3DVALUE f) {
  D3DVALUE f2 = f * f, f3 = f2 * f;
  return 0.5f * (2.0f * p1 + (p2 - p0) * f + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * f2 +
                 (3.0f * p1 - p0 - 3.0f * p2 + p3) * f3);
}

/* Calculates the vector of a type of key at a time. Gives 0 when the
 * animation has no key of the type. */
static int vector_at(rm_anim *a, DWORD type, D3DVALUE time, int spl, D3DVALUE *out) {
  int *idx = (int *)malloc(((size_t)a->nkeys + 1) * sizeof(int));
  int n, s, c;
  D3DVALUE f;
  if (!idx)
    return 0;
  n = segment(a, type, time, idx, a->nkeys, &s, &f);
  if (n == 0) {
    free(idx);
    return 0;
  }
  for (c = 0; c < 3; c++) {
    const rm_key *k1 = &a->keys[idx[s]];
    const rm_key *k2 = &a->keys[idx[s + 1 < n ? s + 1 : s]];
    if (spl) {
      const rm_key *k0 = &a->keys[idx[s > 0 ? s - 1 : s]];
      const rm_key *k3 = &a->keys[idx[s + 2 < n ? s + 2 : n - 1]];
      out[c] = spline(k0->v[c], k1->v[c], k2->v[c], k3->v[c], f);
    } else {
      out[c] = k1->v[c] + (k2->v[c] - k1->v[c]) * f;
    }
  }
  free(idx);
  return 1;
}

/* Calculates the rotation at a time. Gives 0 when the animation has no
 * rotation key. */
static int rotation_at(rm_anim *a, D3DVALUE time, D3DRMQUATERNION *q) {
  int *idx = (int *)malloc(((size_t)a->nkeys + 1) * sizeof(int));
  D3DRMQUATERNION q1, q2;
  const rm_key *k1, *k2;
  int n, s;
  D3DVALUE f;
  if (!idx)
    return 0;
  n = segment(a, D3DRMANIMATION_ROTATEKEY, time, idx, a->nkeys, &s, &f);
  if (n == 0) {
    free(idx);
    return 0;
  }
  k1 = &a->keys[idx[s]];
  k2 = &a->keys[idx[s + 1 < n ? s + 1 : s]];
  q1.s = k1->v[0];
  q1.v = rm_vec(k1->v[1], k1->v[2], k1->v[3]);
  q2.s = k2->v[0];
  q2.v = rm_vec(k2->v[1], k2->v[2], k2->v[3]);
  free(idx);
  D3DRMQuaternionSlerp(q, &q1, &q2, f);
  return 1;
}

/* IDirect3DRMAnimation::SetTime: sets the transform of the frame to the
 * values of the keys at a time. Rotation keys and scale keys set the
 * orientation and the size. Position keys set the position. */
HRESULT rm_anim_SetTime(rm_anim *a, D3DVALUE time) {
  D3DRMQUATERNION q;
  D3DVALUE s[3] = {1.0f, 1.0f, 1.0f}, p[3];
  int rot, scale, r, c;
  rm_frame *f = a->frame;
  if (!f)
    return D3DRM_OK;
  rot = rotation_at(a, time, &q);
  scale = vector_at(a, D3DRMANIMATION_SCALEKEY, time, 0, s);
  if (rot || scale) {
    D3DRMMATRIX4D m;
    if (rot) {
      D3DRMMatrixFromQuaternion(m, &q);
    } else {
      /* Only scale keys: keep the orientation of the frame. */
      for (r = 0; r < 3; r++) {
        D3DVECTOR row = rm_norm(rm_vec(f->m[r][0], f->m[r][1], f->m[r][2]));
        m[r][0] = row.x;
        m[r][1] = row.y;
        m[r][2] = row.z;
      }
    }
    for (r = 0; r < 3; r++)
      for (c = 0; c < 3; c++)
        f->m[r][c] = m[r][c] * s[r];
  }
  if (vector_at(a, D3DRMANIMATION_POSITIONKEY, time,
                (a->options & D3DRMANIMATION_SPLINEPOSITION) != 0, p)) {
    f->m[3][0] = p[0];
    f->m[3][1] = p[1];
    f->m[3][2] = p[2];
  }
  return D3DRM_OK;
}

/* ---- Animation sets ---- */

/* IDirect3DRMAnimationSet::AddAnimation. */
HRESULT rm_aset_AddAnimation(rm_aset *s, rm_anim *a) {
  if (!a)
    return D3DRMERR_BADOBJECT;
  if (rm_list_find(&s->anims, a) >= 0)
    return D3DRM_OK;
  return rm_list_add(&s->anims, a, 1) ? D3DRMERR_BADALLOC : D3DRM_OK;
}

/* IDirect3DRMAnimationSet::DeleteAnimation. */
HRESULT rm_aset_DeleteAnimation(rm_aset *s, rm_anim *a) {
  int i = rm_list_find(&s->anims, a);
  if (i < 0)
    return D3DRMERR_BADVALUE;
  rm_list_remove(&s->anims, i, 1);
  return D3DRM_OK;
}

/* IDirect3DRMAnimationSet::SetTime: sets the time of each animation. */
HRESULT rm_aset_SetTime(rm_aset *s, D3DVALUE time) {
  int i;
  for (i = 0; i < s->anims.n; i++)
    rm_anim_SetTime((rm_anim *)s->anims.v[i], time);
  return D3DRM_OK;
}

/* IDirect3DRMAnimationSet2::GetAnimations. */
HRESULT rm_aset_GetAnimations(rm_aset *s, rm_array **out) {
  *out = rm_array_new(RM_ARR_ANIMATION, &s->anims);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* ---- The makers of IDirect3DRM ---- */

/* IDirect3DRM::CreateAnimation. */
HRESULT rm_d3drm_CreateAnimation(rm_d3drm *rm, rm_anim **out) {
  *out = rm_anim_new(rm);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* IDirect3DRM::CreateAnimationSet. */
HRESULT rm_d3drm_CreateAnimationSet(rm_d3drm *rm, rm_aset **out) {
  *out = rm_aset_new(rm);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}
