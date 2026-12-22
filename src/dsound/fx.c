/* fx.c - the effects of the DirectSound 8 buffers (SetFX).
 *
 * This file has the COM objects of the effects, SetFX,
 * GetObjectInPath and the effect chain of a buffer. fxdsp.c has the
 * sound processing.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "fx_int.h"

/* All the classes, for SetFX. */
static const ds_fx_class *const classes[] = {
    &ds_fx_gargle,     &ds_fx_chorus,  &ds_fx_flanger, &ds_fx_echo, &ds_fx_distortion,
    &ds_fx_compressor, &ds_fx_parameq, &ds_fx_i3dl2,   &ds_fx_waves,
};
#define NCLASSES (sizeof(classes) / sizeof(classes[0]))

/* Gives the class of clsid, or NULL. */
static const ds_fx_class *class_of(const GUID *clsid) {
  size_t i;
  for (i = 0; i < NCLASSES; i++)
    if (ds_guid_equal(classes[i]->clsid, clsid))
      return classes[i];
  return NULL;
}

/* Gives the rate of the device, or a default rate before it opens. */
static long device_rate(void) {
  return ds_dev.fmt.rate > 0 ? ds_dev.fmt.rate : 22050L;
}

void *ds_fx_alloc(ds_fx *fx, long head, long floats, float **mem) {
  char *p;
  head = (head + 7) & ~7L;
  sgfx_big_free(fx->state);
  fx->state = p = (char *)sgfx_big_alloc(head + floats * (long)sizeof(float));
  if (p && mem)
    *mem = (float *)(void *)(p + head);
  return p;
}

/* Makes the state of fx for rate. Gives 0 when there is no memory. */
static int fx_start(ds_fx *fx, long rate) {
  fx->rate = rate;
  if (!fx->cls->start(fx)) {
    sgfx_big_free(fx->state);
    fx->state = NULL;
    fx->rate = 0;
    return 0;
  }
  fx->cls->update(fx);
  return 1;
}

/* Frees an effect. */
static void fx_destroy(ds_fx *fx) {
  sgfx_big_free(fx->state);
  free(fx);
}

/* The methods that all the effect interfaces share. They take the
 * effect object. */

/* QueryInterface: IUnknown and the interface of the class. */
static HRESULT fx_qi(ds_fx *fx, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (iid && (ds_guid_equal(iid, &ds_iid_unknown) || ds_guid_equal(iid, fx->cls->iid))) {
    fx->ref++;
    *out = fx;
    return S_OK;
  }
  *out = NULL;
  return E_NOINTERFACE;
}

/* AddRef. */
static ULONG fx_addref(ds_fx *fx) {
  return ++fx->ref;
}

/* Release. The buffer holds one reference while the effect is set. */
static ULONG fx_release(ds_fx *fx) {
  ULONG n;
  ds_enter();
  n = --fx->ref;
  if (!n)
    fx_destroy(fx);
  ds_leave(DS_OK);
  return n;
}

/* SetAllParameters. */
static HRESULT fx_set(ds_fx *fx, const void *p) {
  ds_enter();
  if (!p || !fx->cls->valid(p))
    return ds_leave(E_INVALIDARG);
  memcpy(&fx->p, p, fx->cls->size);
  if (fx->state)
    fx->cls->update(fx);
  return ds_leave(S_OK);
}

/* GetAllParameters. */
static HRESULT fx_get(ds_fx *fx, void *p) {
  if (!p)
    return E_POINTER;
  ds_enter();
  memcpy(p, &fx->p, fx->cls->size);
  return ds_leave(S_OK);
}

/* Gives the effect of an interface pointer. */
#define FX_OF(p) ((ds_fx *)(void *)(p))

/* Makes the shared methods of the interface IDirectSoundFX<N>. Each
 * method has the type of its interface, so that the calls through the
 * table have the correct types. */
#define FX_METHODS(N)                                                                              \
  static HRESULT STDMETHODCALLTYPE N##_QueryInterface(IDirectSoundFX##N FAR *This, REFIID iid,     \
                                                      LPVOID FAR *out) {                           \
    return fx_qi(FX_OF(This), iid, out);                                                           \
  }                                                                                                \
  static ULONG STDMETHODCALLTYPE N##_AddRef(IDirectSoundFX##N FAR *This) {                         \
    return fx_addref(FX_OF(This));                                                                 \
  }                                                                                                \
  static ULONG STDMETHODCALLTYPE N##_Release(IDirectSoundFX##N FAR *This) {                        \
    return fx_release(FX_OF(This));                                                                \
  }                                                                                                \
  static HRESULT STDMETHODCALLTYPE N##_SetAllParameters(IDirectSoundFX##N FAR *This,               \
                                                        LPCDSFX##N p) {                            \
    return fx_set(FX_OF(This), p);                                                                 \
  }                                                                                                \
  static HRESULT STDMETHODCALLTYPE N##_GetAllParameters(IDirectSoundFX##N FAR *This,               \
                                                        LPDSFX##N p) {                             \
    return fx_get(FX_OF(This), p);                                                                 \
  }
/* The shared entries of the table of IDirectSoundFX<N>. */
#define FX_ENTRIES(N)                                                                              \
  N##_QueryInterface, N##_AddRef, N##_Release, N##_SetAllParameters, N##_GetAllParameters
/* Makes the methods and the table of an interface with no more
 * methods. */
#define FX_INTERFACE(N)                                                                            \
  FX_METHODS(N)                                                                                    \
  const IDirectSoundFX##N##Vtbl ds_fx_##N##_vtbl = {FX_ENTRIES(N)};

FX_INTERFACE(Gargle)
FX_INTERFACE(Chorus)
FX_INTERFACE(Flanger)
FX_INTERFACE(Echo)
FX_INTERFACE(Distortion)
FX_INTERFACE(Compressor)
FX_INTERFACE(ParamEq)
FX_INTERFACE(WavesReverb)
FX_METHODS(I3DL2Reverb)

/* IDirectSoundFXI3DL2Reverb::SetPreset. Sets the parameters of an
 * environment. */
static HRESULT STDMETHODCALLTYPE I3DL2Reverb_SetPreset(IDirectSoundFXI3DL2Reverb FAR *This,
                                                       DWORD preset) {
  ds_fx *fx = FX_OF(This);
  ds_enter();
  if (preset >= DS_FX_PRESETS)
    return ds_leave(E_INVALIDARG);
  fx->preset = preset;
  fx->p.i3dl2 = ds_fx_presets[preset];
  if (fx->state)
    fx->cls->update(fx);
  return ds_leave(S_OK);
}

/* IDirectSoundFXI3DL2Reverb::GetPreset. Gives the last environment of
 * SetPreset. */
static HRESULT STDMETHODCALLTYPE I3DL2Reverb_GetPreset(IDirectSoundFXI3DL2Reverb FAR *This,
                                                       LPDWORD preset) {
  if (!preset)
    return E_POINTER;
  *preset = FX_OF(This)->preset;
  return S_OK;
}

/* IDirectSoundFXI3DL2Reverb::SetQuality. A higher quality uses more
 * delay lines. */
static HRESULT STDMETHODCALLTYPE I3DL2Reverb_SetQuality(IDirectSoundFXI3DL2Reverb FAR *This,
                                                        LONG quality) {
  ds_fx *fx = FX_OF(This);
  ds_enter();
  if (quality < DSFX_I3DL2REVERB_QUALITY_MIN || quality > DSFX_I3DL2REVERB_QUALITY_MAX)
    return ds_leave(E_INVALIDARG);
  fx->quality = quality;
  if (fx->state)
    fx->cls->update(fx);
  return ds_leave(S_OK);
}

/* IDirectSoundFXI3DL2Reverb::GetQuality. */
static HRESULT STDMETHODCALLTYPE I3DL2Reverb_GetQuality(IDirectSoundFXI3DL2Reverb FAR *This,
                                                        LONG FAR *quality) {
  if (!quality)
    return E_POINTER;
  *quality = FX_OF(This)->quality;
  return S_OK;
}

const IDirectSoundFXI3DL2ReverbVtbl ds_fx_I3DL2Reverb_vtbl = {
    FX_ENTRIES(I3DL2Reverb), I3DL2Reverb_SetPreset, I3DL2Reverb_GetPreset,
    I3DL2Reverb_SetQuality,  I3DL2Reverb_GetQuality,
};

/* Makes an effect of class cls for buffer b, with the default
 * parameters. Gives NULL when there is no memory. */
static ds_fx *fx_create(const ds_fx_class *cls, ds_buffer *b) {
  ds_fx *fx = (ds_fx *)calloc(1, sizeof(*fx));
  if (!fx)
    return NULL;
  fx->lpVtbl = cls->vtbl;
  fx->ref = 1;
  fx->cls = cls;
  fx->buf = b;
  fx->quality = DSFX_I3DL2REVERB_QUALITY_DEFAULT;
  memcpy(&fx->p, cls->defaults, cls->size);
  if (!fx_start(fx, device_rate())) {
    fx_destroy(fx);
    return NULL;
  }
  return fx;
}

/* Sets the effects of b. count 0 removes all the effects. An unknown
 * class or a request for hardware fails all the effects. */
HRESULT ds_fx_set(ds_buffer *b, DWORD count, LPCDSEFFECTDESC desc, LPDWORD results) {
  DWORD i;
  HRESULT hr = DS_OK;
  ds_fx_free(b);
  if (!count)
    return DS_OK;
  for (i = 0; i < count; i++) {
    const ds_fx_class *cls;
    DWORD r = DSFXR_LOCSOFTWARE;
    if (desc[i].dwSize != sizeof(DSEFFECTDESC))
      return DSERR_INVALIDPARAM;
    cls = class_of(&desc[i].guidDSFXClass);
    if (!cls)
      r = DSFXR_UNKNOWN;
    else if (desc[i].dwFlags & DSFX_LOCHARDWARE)
      r = DSFXR_FAILED;
    if (r != DSFXR_LOCSOFTWARE)
      hr = DSERR_FXUNAVAILABLE;
    if (results)
      results[i] = r;
  }
  if (hr != DS_OK)
    return hr;
  b->fx = (ds_fx **)calloc(count, sizeof(*b->fx));
  if (!b->fx)
    return DSERR_OUTOFMEMORY;
  for (i = 0; i < count; i++) {
    b->fx[i] = fx_create(class_of(&desc[i].guidDSFXClass), b);
    if (!b->fx[i]) {
      if (results)
        results[i] = DSFXR_FAILED;
      ds_fx_free(b);
      return DSERR_OUTOFMEMORY;
    }
    b->nfx = i + 1;
  }
  return DS_OK;
}

/* Gives the interface iid of effect index of the class cls. */
HRESULT ds_fx_object(ds_buffer *b, REFGUID cls, DWORD index, REFGUID iid, LPVOID FAR *out) {
  DWORD i;
  int all = ds_guid_equal(cls, &GUID_All_Objects);
  *out = NULL;
  for (i = 0; i < b->nfx; i++) {
    ds_fx *fx = b->fx[i];
    if (!all && !ds_guid_equal(cls, fx->cls->clsid))
      continue;
    if (index--)
      continue;
    return fx_qi(fx, iid, out);
  }
  return DSERR_OBJECTNOTFOUND;
}

/* Removes all the effects of b. An effect that the program holds stays
 * until its last Release. */
void ds_fx_free(ds_buffer *b) {
  DWORD i;
  for (i = 0; i < b->nfx; i++) {
    b->fx[i]->buf = NULL;
    if (!--b->fx[i]->ref)
      fx_destroy(b->fx[i]);
  }
  free(b->fx);
  b->fx = NULL;
  b->nfx = 0;
}

/* Processes n frames of b with its effects, in order. An effect that
 * cannot make its state for a new device rate passes the sound. */
void ds_fx_process(ds_buffer *b, long *acc, long n) {
  static float lr[2 * DS_CHUNK];
  long i, rate = device_rate();
  DWORD k;
  for (i = 0; i < 2 * n; i++)
    lr[i] = (float)acc[i];
  for (k = 0; k < b->nfx; k++) {
    ds_fx *fx = b->fx[k];
    if (fx->rate != rate && !fx_start(fx, rate))
      continue;
    fx->cls->process(fx, lr, n);
  }
  for (i = 0; i < 2 * n; i++) {
    float v = lr[i];
    acc[i] = v > 32767.0f ? 32767L : v < -32768.0f ? -32768L : (long)v;
  }
}
