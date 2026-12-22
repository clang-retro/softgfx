/* fx_int.h - the internal types of the DirectSound 8 effects.
 *
 * An effect is a COM object (ds_fx) with a class (ds_fx_class). The
 * class holds the GUIDs, the parameters and the processing functions.
 * fx.c has the COM part and SetFX. fxdsp.c has the sound processing.
 *
 * The effects process the sound of a buffer after the mixer changes
 * its rate to the rate of the device, and before the volume and the
 * pan. The samples are float values from -32768 to 32767, in pairs of
 * left and right values.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_FX_INT_H
#define SGFX_FX_INT_H

#include "dsound_int.h"

/* The class of an effect. */
typedef struct ds_fx_class {
  const GUID *clsid;    /* GUID_DSFX_ */
  const GUID *iid;      /* IID_IDirectSoundFX */
  const void *vtbl;     /* the table of the interface */
  size_t size;          /* the size of the parameters */
  const void *defaults; /* the parameters of a new effect */
  /* Gives 1 when all the parameters at p are in their ranges. */
  int (*valid)(const void *p);
  /* Makes the state of fx for fx->rate. Gives 0 when there is no
   * memory. */
  int (*start)(ds_fx *fx);
  /* Calculates the coefficients of fx from its parameters. */
  void (*update)(ds_fx *fx);
  /* Processes n frames at lr. */
  void (*process)(ds_fx *fx, float *lr, long n);
} ds_fx_class;

/* An effect of a buffer. */
struct ds_fx {
  const void *lpVtbl; /* the interface: it is at the start */
  ULONG ref;
  const ds_fx_class *cls;
  ds_buffer *buf; /* NULL after SetFX removes the effect */
  long rate;      /* the rate of the state; 0: no state */
  union {
    DSFXGargle gargle;
    DSFXChorus chorus;
    DSFXFlanger flanger;
    DSFXEcho echo;
    DSFXDistortion distortion;
    DSFXCompressor compressor;
    DSFXParamEq parameq;
    DSFXI3DL2Reverb i3dl2;
    DSFXWavesReverb waves;
  } p;
  DWORD preset; /* I3DL2 reverb */
  LONG quality; /* I3DL2 reverb */
  void *state;  /* from ds_fx_alloc */
};

/* Replaces the state of fx with head bytes and then floats float
 * values, all zero. Sets *mem to the float values. Gives the state, or
 * NULL when there is no memory. */
void *ds_fx_alloc(ds_fx *fx, long head, long floats, float **mem);

/* The classes of fxdsp.c. */
extern const ds_fx_class ds_fx_gargle, ds_fx_chorus, ds_fx_flanger, ds_fx_echo, ds_fx_distortion,
    ds_fx_compressor, ds_fx_parameq, ds_fx_i3dl2, ds_fx_waves;

/* The tables of the interfaces (fx.c). */
extern const IDirectSoundFXGargleVtbl ds_fx_Gargle_vtbl;
extern const IDirectSoundFXChorusVtbl ds_fx_Chorus_vtbl;
extern const IDirectSoundFXFlangerVtbl ds_fx_Flanger_vtbl;
extern const IDirectSoundFXEchoVtbl ds_fx_Echo_vtbl;
extern const IDirectSoundFXDistortionVtbl ds_fx_Distortion_vtbl;
extern const IDirectSoundFXCompressorVtbl ds_fx_Compressor_vtbl;
extern const IDirectSoundFXParamEqVtbl ds_fx_ParamEq_vtbl;
extern const IDirectSoundFXI3DL2ReverbVtbl ds_fx_I3DL2Reverb_vtbl;
extern const IDirectSoundFXWavesReverbVtbl ds_fx_WavesReverb_vtbl;

/* The parameters of the I3DL2 environments, in preset order. */
#define DS_FX_PRESETS 30
extern const DSFXI3DL2Reverb ds_fx_presets[DS_FX_PRESETS];

#endif
