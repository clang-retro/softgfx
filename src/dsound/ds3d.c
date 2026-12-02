/* ds3d.c - 3D sound: the listener (IDirectSound3DListener on the
 * primary buffer) and the 3D buffers (IDirectSound3DBuffer).
 *
 * The 3D calculation gives three values for each buffer: a gain from
 * the distance and the cones, a pan from the direction of the sound,
 * and a frequency factor from the Doppler effect. The math functions
 * are here, so that the library does not need the math library.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "dsound_int.h"

/* The speed of sound in meters for each second. */
#define SPEED_OF_SOUND 343.3f

/* Gives the square root of x. */
static float f_sqrt(float x) {
  union {
    float f;
    uint32_t u;
  } v;
  float y;
  int i;
  if (x <= 0.0f)
    return 0.0f;
  v.f = x;
  v.u = (v.u >> 1) + 0x1FC00000UL;
  y = v.f;
  for (i = 0; i < 4; i++)
    y = 0.5f * (y + x / y);
  return y;
}

/* Gives the logarithm of x (x > 0) to the base 2. */
static float f_log2(float x) {
  union {
    float f;
    uint32_t u;
  } v;
  float m, s, s2, ln;
  int e;
  v.f = x;
  e = (int)((v.u >> 23) & 0xFF) - 127;
  v.u = (v.u & 0x007FFFFFUL) | 0x3F800000UL;
  m = v.f; /* 1 <= m < 2 */
  s = (m - 1.0f) / (m + 1.0f);
  s2 = s * s;
  ln = 2.0f * s * (1.0f + s2 * (1.0f / 3 + s2 * (1.0f / 5 + s2 * (1.0f / 7 + s2 / 9))));
  return (float)e + ln * 1.44269504f;
}

/* Gives 2 to the power x. */
static float f_exp2(float x) {
  float r = 1.0f, t, f, sum;
  int i, n;
  if (x < -60.0f)
    return 0.0f;
  if (x > 60.0f)
    x = 60.0f;
  n = (int)x;
  if ((float)n > x)
    n--;
  f = (x - (float)n) * 0.69314718f; /* e^f = 2^(x - n) */
  sum = 1.0f;
  t = 1.0f;
  for (i = 1; i < 8; i++) {
    t *= f / (float)i;
    sum += t;
  }
  for (i = 0; i < n; i++)
    r *= 2.0f;
  for (i = 0; i > n; i--)
    r *= 0.5f;
  return r * sum;
}

/* Gives the cosine of an angle of 0 to 360 degrees. */
static float f_cos_deg(float deg) {
  float x, x2;
  int neg = 0;
  if (deg > 180.0f)
    deg = 360.0f - deg;
  if (deg > 90.0f) {
    deg = 180.0f - deg;
    neg = 1;
  }
  x = deg * 0.0174532925f;
  x2 = x * x;
  x = 1.0f - x2 / 2 * (1.0f - x2 / 12 * (1.0f - x2 / 30 * (1.0f - x2 / 56 * (1.0f - x2 / 90))));
  return neg ? -x : x;
}

/* Gives the dot product of two vectors. */
static float dot(const D3DVECTOR *a, const D3DVECTOR *b) {
  return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* Sets v to (x, y, z). */
static void vset(D3DVECTOR *v, float x, float y, float z) {
  v->x = x;
  v->y = y;
  v->z = z;
}

/* Sets the default 3D values of a buffer. */
void ds3d_buffer_init(ds_buffer *b) {
  DS3DBUFFER *p = &b->cur3d;
  memset(p, 0, sizeof(*p));
  p->dwSize = sizeof(*p);
  p->dwInsideConeAngle = DS3D_DEFAULTCONEANGLE;
  p->dwOutsideConeAngle = DS3D_DEFAULTCONEANGLE;
  vset(&p->vConeOrientation, 0.0f, 0.0f, 1.0f);
  p->lConeOutsideVolume = DS3D_DEFAULTCONEOUTSIDEVOLUME;
  p->flMinDistance = DS3D_DEFAULTMINDISTANCE;
  p->flMaxDistance = DS3D_DEFAULTMAXDISTANCE;
  p->dwMode = DS3DMODE_NORMAL;
  b->def3d = *p;
  b->deferred = 0;
  b->gain3d = 1.0f;
  b->pan3d = 0.0f;
  b->doppler = 1.0f;
}

/* Sets the default values of the listener. */
void ds3d_listener_init(void) {
  DS3DLISTENER *l = &ds_dev.lis;
  memset(l, 0, sizeof(*l));
  l->dwSize = sizeof(*l);
  vset(&l->vOrientFront, 0.0f, 0.0f, 1.0f);
  vset(&l->vOrientTop, 0.0f, 1.0f, 0.0f);
  l->flDistanceFactor = DS3D_DEFAULTDISTANCEFACTOR;
  l->flRolloffFactor = DS3D_DEFAULTROLLOFFFACTOR;
  l->flDopplerFactor = DS3D_DEFAULTDOPPLERFACTOR;
  ds_dev.lis_def = *l;
  ds_dev.lis_deferred = 0;
}

/* Calculates the 3D gain, pan and Doppler factor of b from the current
 * values of b and of the listener. */
void ds3d_update(ds_buffer *b) {
  const DS3DLISTENER *l = &ds_dev.lis;
  const DS3DBUFFER *p = &b->cur3d;
  D3DVECTOR rel, front, right, dir;
  float d, dd, g = 1.0f, s = 0.0f, ratio = 1.0f, n;
  b->gain3d = 1.0f;
  b->pan3d = 0.0f;
  b->doppler = 1.0f;
  if (p->dwMode == DS3DMODE_DISABLE)
    return;
  if (p->dwMode == DS3DMODE_HEADRELATIVE) {
    rel = p->vPosition;
    vset(&front, 0.0f, 0.0f, 1.0f);
    vset(&right, 1.0f, 0.0f, 0.0f);
  } else {
    vset(&rel, p->vPosition.x - l->vPosition.x, p->vPosition.y - l->vPosition.y,
         p->vPosition.z - l->vPosition.z);
    front = l->vOrientFront;
    n = f_sqrt(dot(&front, &front));
    if (n > 0.0f)
      vset(&front, front.x / n, front.y / n, front.z / n);
    else
      vset(&front, 0.0f, 0.0f, 1.0f);
    /* right = top x front (left-handed coordinates). */
    vset(&right, l->vOrientTop.y * front.z - l->vOrientTop.z * front.y,
         l->vOrientTop.z * front.x - l->vOrientTop.x * front.z,
         l->vOrientTop.x * front.y - l->vOrientTop.y * front.x);
    n = f_sqrt(dot(&right, &right));
    if (n > 0.0f)
      vset(&right, right.x / n, right.y / n, right.z / n);
  }
  d = f_sqrt(dot(&rel, &rel));
  /* The distance: the gain is (min / distance) ^ rolloff. */
  dd = d < p->flMinDistance ? p->flMinDistance : d;
  if (dd > p->flMaxDistance)
    dd = p->flMaxDistance;
  if (l->flRolloffFactor > 0.0f && dd > p->flMinDistance && p->flMinDistance > 0.0f)
    g = f_exp2(l->flRolloffFactor * f_log2(p->flMinDistance / dd));
  if ((b->flags & DSBCAPS_MUTE3DATMAXDISTANCE) && d > p->flMaxDistance)
    g = 0.0f;
  if (d > 0.0f) {
    vset(&dir, rel.x / d, rel.y / d, rel.z / d);
    s = dot(&dir, &right);
    s = s < -1.0f ? -1.0f : s > 1.0f ? 1.0f : s;
    /* The cones: the angle between the cone orientation and the
     * direction from the sound to the listener. */
    if (p->dwInsideConeAngle < 360 || p->dwOutsideConeAngle < 360) {
      D3DVECTOR o = p->vConeOrientation;
      float on = f_sqrt(dot(&o, &o)), c, ci, co, go;
      if (on > 0.0f) {
        c = -dot(&o, &dir) / on;
        ci = f_cos_deg((float)p->dwInsideConeAngle / 2);
        co = f_cos_deg((float)p->dwOutsideConeAngle / 2);
        go = (float)ds_db_gain(p->lConeOutsideVolume) / 32768.0f;
        if (c < ci) {
          if (c <= co || ci <= co)
            g *= go;
          else
            g *= 1.0f + (ci - c) / (ci - co) * (go - 1.0f);
        }
      }
    }
    /* The Doppler effect, with the speed of sound in units of the
     * program. */
    if (l->flDopplerFactor > 0.0f && l->flDistanceFactor > 0.0f) {
      float c = SPEED_OF_SOUND / l->flDistanceFactor;
      float vs = -dot(&p->vVelocity, &dir) * l->flDopplerFactor;
      float vl =
          p->dwMode == DS3DMODE_HEADRELATIVE ? 0.0f : dot(&l->vVelocity, &dir) * l->flDopplerFactor;
      if (vs > 0.9f * c)
        vs = 0.9f * c;
      if (vl < -0.9f * c)
        vl = -0.9f * c;
      ratio = (c + vl) / (c - vs);
      ratio = ratio < 0.25f ? 0.25f : ratio > 4.0f ? 4.0f : ratio;
    }
  }
  b->gain3d = g;
  b->pan3d = s;
  b->doppler = ratio;
}

/* Gives 1 when apply is DS3D_IMMEDIATE or DS3D_DEFERRED. */
static int valid_apply(DWORD apply) {
  return apply == DS3D_IMMEDIATE || apply == DS3D_DEFERRED;
}

/* Applies all the deferred values of the listener and the buffers. */
static void commit(void) {
  ds_buffer *b;
  ds_dev.lis = ds_dev.lis_def;
  ds_dev.lis_deferred = 0;
  for (b = ds_dev.buffers; b; b = b->next)
    if (b->deferred) {
      b->cur3d = b->def3d;
      b->deferred = 0;
    }
}

/* Sets a field of the 3D values of buffer b: the deferred value, and
 * the current value for DS3D_IMMEDIATE. */
#define SET3D(field, value)                                                                        \
  do {                                                                                             \
    b->def3d.field = (value);                                                                      \
    if (apply == DS3D_IMMEDIATE)                                                                   \
      b->cur3d.field = (value);                                                                    \
    else                                                                                           \
      b->deferred = 1;                                                                             \
  } while (0)

/* Sets a field of the listener in the same way. */
#define SETLIS(field, value)                                                                       \
  do {                                                                                             \
    ds_dev.lis_def.field = (value);                                                                \
    if (apply == DS3D_IMMEDIATE)                                                                   \
      ds_dev.lis.field = (value);                                                                  \
    else                                                                                           \
      ds_dev.lis_deferred = 1;                                                                     \
  } while (0)

/* The QueryInterface, AddRef and Release methods (buffer.c). */
HRESULT STDMETHODCALLTYPE ds3d_buffer_QueryInterface(IDirectSound3DBuffer FAR *This, REFIID riid,
                                                     LPVOID FAR *out);
ULONG STDMETHODCALLTYPE ds3d_buffer_AddRef(IDirectSound3DBuffer FAR *This);
ULONG STDMETHODCALLTYPE ds3d_buffer_Release(IDirectSound3DBuffer FAR *This);
HRESULT STDMETHODCALLTYPE ds3d_listener_QueryInterface(IDirectSound3DListener FAR *This,
                                                       REFIID riid, LPVOID FAR *out);
ULONG STDMETHODCALLTYPE ds3d_listener_AddRef(IDirectSound3DListener FAR *This);
ULONG STDMETHODCALLTYPE ds3d_listener_Release(IDirectSound3DListener FAR *This);

/* Gives the buffer of an IDirectSound3DBuffer pointer. */
static ds_buffer *b3d(IDirectSound3DBuffer FAR *p) {
  return DS_CONTAINER(p, ds_buffer, i3d);
}

/* IDirectSound3DBuffer::GetAllParameters. */
static HRESULT STDMETHODCALLTYPE b3d_GetAllParameters(IDirectSound3DBuffer FAR *This,
                                                      LPDS3DBUFFER p) {
  ds_enter();
  if (!p || p->dwSize != sizeof(DS3DBUFFER))
    return ds_leave(DSERR_INVALIDPARAM);
  *p = b3d(This)->def3d;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetConeAngles. */
static HRESULT STDMETHODCALLTYPE b3d_GetConeAngles(IDirectSound3DBuffer FAR *This, LPDWORD in,
                                                   LPDWORD out) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!in && !out)
    return ds_leave(DSERR_INVALIDPARAM);
  if (in)
    *in = b->def3d.dwInsideConeAngle;
  if (out)
    *out = b->def3d.dwOutsideConeAngle;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetConeOrientation. */
static HRESULT STDMETHODCALLTYPE b3d_GetConeOrientation(IDirectSound3DBuffer FAR *This,
                                                        LPD3DVECTOR v) {
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = b3d(This)->def3d.vConeOrientation;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetConeOutsideVolume. */
static HRESULT STDMETHODCALLTYPE b3d_GetConeOutsideVolume(IDirectSound3DBuffer FAR *This,
                                                          LPLONG v) {
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = b3d(This)->def3d.lConeOutsideVolume;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetMaxDistance. */
static HRESULT STDMETHODCALLTYPE b3d_GetMaxDistance(IDirectSound3DBuffer FAR *This, LPD3DVALUE v) {
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = b3d(This)->def3d.flMaxDistance;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetMinDistance. */
static HRESULT STDMETHODCALLTYPE b3d_GetMinDistance(IDirectSound3DBuffer FAR *This, LPD3DVALUE v) {
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = b3d(This)->def3d.flMinDistance;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetMode. */
static HRESULT STDMETHODCALLTYPE b3d_GetMode(IDirectSound3DBuffer FAR *This, LPDWORD v) {
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = b3d(This)->def3d.dwMode;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetPosition. */
static HRESULT STDMETHODCALLTYPE b3d_GetPosition(IDirectSound3DBuffer FAR *This, LPD3DVECTOR v) {
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = b3d(This)->def3d.vPosition;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::GetVelocity. */
static HRESULT STDMETHODCALLTYPE b3d_GetVelocity(IDirectSound3DBuffer FAR *This, LPD3DVECTOR v) {
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = b3d(This)->def3d.vVelocity;
  return ds_leave(DS_OK);
}

/* Gives 1 when the 3D values of p are in their ranges. */
static int valid_3d(const DS3DBUFFER FAR *p) {
  return p->dwInsideConeAngle <= 360 && p->dwOutsideConeAngle <= 360 &&
         p->dwInsideConeAngle <= p->dwOutsideConeAngle && p->lConeOutsideVolume <= 0 &&
         p->lConeOutsideVolume >= DSBVOLUME_MIN && p->flMinDistance > 0.0f &&
         p->flMaxDistance > 0.0f && p->dwMode <= DS3DMODE_DISABLE;
}

/* IDirectSound3DBuffer::SetAllParameters. */
static HRESULT STDMETHODCALLTYPE b3d_SetAllParameters(IDirectSound3DBuffer FAR *This,
                                                      LPCDS3DBUFFER p, DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!p || p->dwSize != sizeof(DS3DBUFFER) || !valid_apply(apply) || !valid_3d(p))
    return ds_leave(DSERR_INVALIDPARAM);
  b->def3d = *p;
  if (apply == DS3D_IMMEDIATE)
    b->cur3d = *p;
  else
    b->deferred = 1;
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetConeAngles. */
static HRESULT STDMETHODCALLTYPE b3d_SetConeAngles(IDirectSound3DBuffer FAR *This, DWORD in,
                                                   DWORD out, DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply) || in > 360 || out > 360 || in > out)
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(dwInsideConeAngle, in);
  SET3D(dwOutsideConeAngle, out);
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetConeOrientation. */
static HRESULT STDMETHODCALLTYPE b3d_SetConeOrientation(IDirectSound3DBuffer FAR *This, D3DVALUE x,
                                                        D3DVALUE y, D3DVALUE z, DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply))
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(vConeOrientation.x, x);
  SET3D(vConeOrientation.y, y);
  SET3D(vConeOrientation.z, z);
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetConeOutsideVolume. */
static HRESULT STDMETHODCALLTYPE b3d_SetConeOutsideVolume(IDirectSound3DBuffer FAR *This, LONG v,
                                                          DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply) || v > DSBVOLUME_MAX || v < DSBVOLUME_MIN)
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(lConeOutsideVolume, v);
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetMaxDistance. */
static HRESULT STDMETHODCALLTYPE b3d_SetMaxDistance(IDirectSound3DBuffer FAR *This, D3DVALUE v,
                                                    DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply) || !(v > 0.0f))
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(flMaxDistance, v);
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetMinDistance. */
static HRESULT STDMETHODCALLTYPE b3d_SetMinDistance(IDirectSound3DBuffer FAR *This, D3DVALUE v,
                                                    DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply) || !(v > 0.0f))
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(flMinDistance, v);
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetMode. */
static HRESULT STDMETHODCALLTYPE b3d_SetMode(IDirectSound3DBuffer FAR *This, DWORD v, DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply) || v > DS3DMODE_DISABLE)
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(dwMode, v);
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetPosition. */
static HRESULT STDMETHODCALLTYPE b3d_SetPosition(IDirectSound3DBuffer FAR *This, D3DVALUE x,
                                                 D3DVALUE y, D3DVALUE z, DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply))
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(vPosition.x, x);
  SET3D(vPosition.y, y);
  SET3D(vPosition.z, z);
  return ds_leave(DS_OK);
}

/* IDirectSound3DBuffer::SetVelocity. */
static HRESULT STDMETHODCALLTYPE b3d_SetVelocity(IDirectSound3DBuffer FAR *This, D3DVALUE x,
                                                 D3DVALUE y, D3DVALUE z, DWORD apply) {
  ds_buffer *b = b3d(This);
  ds_enter();
  if (!valid_apply(apply))
    return ds_leave(DSERR_INVALIDPARAM);
  SET3D(vVelocity.x, x);
  SET3D(vVelocity.y, y);
  SET3D(vVelocity.z, z);
  return ds_leave(DS_OK);
}

const IDirectSound3DBufferVtbl ds3d_buffer_vtbl = {
    ds3d_buffer_QueryInterface,
    ds3d_buffer_AddRef,
    ds3d_buffer_Release,
    b3d_GetAllParameters,
    b3d_GetConeAngles,
    b3d_GetConeOrientation,
    b3d_GetConeOutsideVolume,
    b3d_GetMaxDistance,
    b3d_GetMinDistance,
    b3d_GetMode,
    b3d_GetPosition,
    b3d_GetVelocity,
    b3d_SetAllParameters,
    b3d_SetConeAngles,
    b3d_SetConeOrientation,
    b3d_SetConeOutsideVolume,
    b3d_SetMaxDistance,
    b3d_SetMinDistance,
    b3d_SetMode,
    b3d_SetPosition,
    b3d_SetVelocity,
};

/* IDirectSound3DListener::GetAllParameters. */
static HRESULT STDMETHODCALLTYPE lis_GetAllParameters(IDirectSound3DListener FAR *This,
                                                      LPDS3DLISTENER p) {
  (void)This;
  ds_enter();
  if (!p || p->dwSize != sizeof(DS3DLISTENER))
    return ds_leave(DSERR_INVALIDPARAM);
  *p = ds_dev.lis_def;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::GetDistanceFactor. */
static HRESULT STDMETHODCALLTYPE lis_GetDistanceFactor(IDirectSound3DListener FAR *This,
                                                       LPD3DVALUE v) {
  (void)This;
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = ds_dev.lis_def.flDistanceFactor;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::GetDopplerFactor. */
static HRESULT STDMETHODCALLTYPE lis_GetDopplerFactor(IDirectSound3DListener FAR *This,
                                                      LPD3DVALUE v) {
  (void)This;
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = ds_dev.lis_def.flDopplerFactor;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::GetOrientation. */
static HRESULT STDMETHODCALLTYPE lis_GetOrientation(IDirectSound3DListener FAR *This,
                                                    LPD3DVECTOR front, LPD3DVECTOR top) {
  (void)This;
  ds_enter();
  if (!front || !top)
    return ds_leave(DSERR_INVALIDPARAM);
  *front = ds_dev.lis_def.vOrientFront;
  *top = ds_dev.lis_def.vOrientTop;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::GetPosition. */
static HRESULT STDMETHODCALLTYPE lis_GetPosition(IDirectSound3DListener FAR *This, LPD3DVECTOR v) {
  (void)This;
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = ds_dev.lis_def.vPosition;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::GetRolloffFactor. */
static HRESULT STDMETHODCALLTYPE lis_GetRolloffFactor(IDirectSound3DListener FAR *This,
                                                      LPD3DVALUE v) {
  (void)This;
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = ds_dev.lis_def.flRolloffFactor;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::GetVelocity. */
static HRESULT STDMETHODCALLTYPE lis_GetVelocity(IDirectSound3DListener FAR *This, LPD3DVECTOR v) {
  (void)This;
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  *v = ds_dev.lis_def.vVelocity;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::SetAllParameters. */
static HRESULT STDMETHODCALLTYPE lis_SetAllParameters(IDirectSound3DListener FAR *This,
                                                      LPCDS3DLISTENER p, DWORD apply) {
  (void)This;
  ds_enter();
  if (!p || p->dwSize != sizeof(DS3DLISTENER) || !valid_apply(apply) ||
      !(p->flDistanceFactor > 0.0f) || p->flRolloffFactor < 0.0f || p->flRolloffFactor > 10.0f ||
      p->flDopplerFactor < 0.0f || p->flDopplerFactor > 10.0f)
    return ds_leave(DSERR_INVALIDPARAM);
  ds_dev.lis_def = *p;
  if (apply == DS3D_IMMEDIATE)
    ds_dev.lis = *p;
  else
    ds_dev.lis_deferred = 1;
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::SetDistanceFactor. */
static HRESULT STDMETHODCALLTYPE lis_SetDistanceFactor(IDirectSound3DListener FAR *This, D3DVALUE v,
                                                       DWORD apply) {
  (void)This;
  ds_enter();
  if (!valid_apply(apply) || !(v > 0.0f))
    return ds_leave(DSERR_INVALIDPARAM);
  SETLIS(flDistanceFactor, v);
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::SetDopplerFactor. */
static HRESULT STDMETHODCALLTYPE lis_SetDopplerFactor(IDirectSound3DListener FAR *This, D3DVALUE v,
                                                      DWORD apply) {
  (void)This;
  ds_enter();
  if (!valid_apply(apply) || v < 0.0f || v > 10.0f)
    return ds_leave(DSERR_INVALIDPARAM);
  SETLIS(flDopplerFactor, v);
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::SetOrientation. */
static HRESULT STDMETHODCALLTYPE lis_SetOrientation(IDirectSound3DListener FAR *This, D3DVALUE fx,
                                                    D3DVALUE fy, D3DVALUE fz, D3DVALUE tx,
                                                    D3DVALUE ty, D3DVALUE tz, DWORD apply) {
  (void)This;
  ds_enter();
  if (!valid_apply(apply))
    return ds_leave(DSERR_INVALIDPARAM);
  SETLIS(vOrientFront.x, fx);
  SETLIS(vOrientFront.y, fy);
  SETLIS(vOrientFront.z, fz);
  SETLIS(vOrientTop.x, tx);
  SETLIS(vOrientTop.y, ty);
  SETLIS(vOrientTop.z, tz);
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::SetPosition. */
static HRESULT STDMETHODCALLTYPE lis_SetPosition(IDirectSound3DListener FAR *This, D3DVALUE x,
                                                 D3DVALUE y, D3DVALUE z, DWORD apply) {
  (void)This;
  ds_enter();
  if (!valid_apply(apply))
    return ds_leave(DSERR_INVALIDPARAM);
  SETLIS(vPosition.x, x);
  SETLIS(vPosition.y, y);
  SETLIS(vPosition.z, z);
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::SetRolloffFactor. */
static HRESULT STDMETHODCALLTYPE lis_SetRolloffFactor(IDirectSound3DListener FAR *This, D3DVALUE v,
                                                      DWORD apply) {
  (void)This;
  ds_enter();
  if (!valid_apply(apply) || v < 0.0f || v > 10.0f)
    return ds_leave(DSERR_INVALIDPARAM);
  SETLIS(flRolloffFactor, v);
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::SetVelocity. */
static HRESULT STDMETHODCALLTYPE lis_SetVelocity(IDirectSound3DListener FAR *This, D3DVALUE x,
                                                 D3DVALUE y, D3DVALUE z, DWORD apply) {
  (void)This;
  ds_enter();
  if (!valid_apply(apply))
    return ds_leave(DSERR_INVALIDPARAM);
  SETLIS(vVelocity.x, x);
  SETLIS(vVelocity.y, y);
  SETLIS(vVelocity.z, z);
  return ds_leave(DS_OK);
}

/* IDirectSound3DListener::CommitDeferredSettings. */
static HRESULT STDMETHODCALLTYPE lis_CommitDeferredSettings(IDirectSound3DListener FAR *This) {
  (void)This;
  ds_enter();
  commit();
  return ds_leave(DS_OK);
}

const IDirectSound3DListenerVtbl ds3d_listener_vtbl = {
    ds3d_listener_QueryInterface,
    ds3d_listener_AddRef,
    ds3d_listener_Release,
    lis_GetAllParameters,
    lis_GetDistanceFactor,
    lis_GetDopplerFactor,
    lis_GetOrientation,
    lis_GetPosition,
    lis_GetRolloffFactor,
    lis_GetVelocity,
    lis_SetAllParameters,
    lis_SetDistanceFactor,
    lis_SetDopplerFactor,
    lis_SetOrientation,
    lis_SetPosition,
    lis_SetRolloffFactor,
    lis_SetVelocity,
    lis_CommitDeferredSettings,
};
