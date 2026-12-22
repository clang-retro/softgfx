/* gmset.c - the built-in instrument set of the software synthesizer.
 *
 * softgfx does not ship or read the GM collection of Windows (gm.dls).
 * When a channel plays a program that no download gives, the
 * synthesizer makes a simple instrument of its own for that program:
 *
 * - A melodic program has one wave of 256 samples (one cycle) for each
 *   of four key ranges. Additive synthesis makes the cycle from a recipe
 *   of harmonics; the higher key ranges have fewer harmonics, so that
 *   the high notes do not alias. The envelope comes from the family of
 *   the program (piano, organ, strings, and others).
 * - The drum kit (program 128) has short waves that noise and swept
 *   sine tones make: kick, snare, toms, hi-hats, cymbals and small
 *   percussion.
 *
 * The sounds are not the sounds of a real GM set, but each program has
 * a sound with the correct pitch and a suitable envelope.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

#define CYCLE 256
/* The rate of a cycle wave: middle C (261.63 Hz) at the unity note 60. */
#define CYCLE_RATE 66977UL
#define DRUM_RATE 22050UL

/* The kinds of harmonic recipes. */
enum { H_SAW, H_SQUARE, H_SINE, H_ORGAN, H_PIANO, H_SOFT, H_BELL };

/* The family of 8 GM programs: its recipe, its brightness (the most
 * harmonics), and its volume envelope in time cents and tenths of a
 * percent. */
typedef struct gm_family {
  BYTE recipe, bright;
  short attack, decay, sustain, release; /* time cents, except sustain */
  short vib;                             /* vibrato depth in cents */
} gm_family;

/* Time cents of some times: 2 ms -10759, 10 ms -7973, 50 ms -5186,
 * 100 ms -3986, 200 ms -2786, 500 ms -1200, 1 s 0, 2 s 1200, 4 s 2400. */
static const gm_family families[16] = {
    {H_PIANO, 24, -10759, 2400, 0, -2786, 0},  /* piano */
    {H_BELL, 12, -10759, 1200, 0, -1200, 0},   /* chromatic percussion */
    {H_ORGAN, 16, -7973, 0, 1000, -3986, 4},   /* organ */
    {H_PIANO, 20, -10759, 1500, 0, -2786, 0},  /* guitar */
    {H_SOFT, 10, -10759, 1500, 300, -3986, 0}, /* bass */
    {H_SAW, 24, -2786, 0, 1000, -2000, 10},    /* strings */
    {H_SAW, 20, -2000, 0, 1000, -1200, 8},     /* ensemble */
    {H_SAW, 18, -5186, 0, 900, -3986, 6},      /* brass */
    {H_SQUARE, 14, -5186, 0, 1000, -3986, 6},  /* reed */
    {H_SINE, 4, -5186, 0, 1000, -3986, 8},     /* pipe */
    {H_SQUARE, 32, -10759, 0, 1000, -3986, 4}, /* synth lead */
    {H_SOFT, 16, -1200, 0, 1000, 0, 6},        /* synth pad */
    {H_BELL, 16, -2786, 1200, 400, 0, 0},      /* synth effects */
    {H_PIANO, 18, -10759, 1200, 0, -2000, 0},  /* ethnic */
    {H_BELL, 8, -10759, -1200, 0, -2786, 0},   /* percussive */
    {H_SOFT, 12, -3986, 600, 500, -1200, 20},  /* sound effects */
};

/* The key ranges of a melodic program and their harmonic limits. */
static const BYTE range_hi[4] = {47, 71, 95, 127};
static const BYTE range_harm[4] = {32, 20, 5, 1};

/* Gives the amplitude in Q12 of harmonic h (from 1) of a recipe. */
static long harmonic(int recipe, int h) {
  switch (recipe) {
  case H_SAW:
    return 4096L / h;
  case H_SQUARE:
    return (h & 1) ? 4096L / h : 512L / h;
  case H_SINE:
    return h == 1 ? 4096 : h == 2 ? 600 : h == 3 ? 150 : 0;
  case H_ORGAN:
    return h == 1   ? 4096
           : h == 2 ? 3000
           : h == 3 ? 2400
           : h == 4 ? 1600
           : h == 6 ? 1000
           : h == 8 ? 800
                    : 0;
  case H_PIANO:
    return 8192L / ((long)h * (h + 1));
  case H_SOFT:
    return 4096L / ((long)h * h);
  default: /* H_BELL: strong odd partials that fall fast */
    return (h == 1 || h == 3 || h == 5 || h == 7) ? 4096L / h : 0;
  }
}

/* Makes a wave of one cycle with at most nh harmonics of a recipe. */
static dm_wave *cycle_wave(int recipe, int nh) {
  dm_wave *w = (dm_wave *)calloc(1, sizeof(*w));
  long acc[CYCLE], peak = 1;
  int i, h;
  if (!w || !(w->pcm = (short *)malloc(sizeof(short) * CYCLE))) {
    free(w);
    return NULL;
  }
  for (i = 0; i < CYCLE; i++) {
    long x = 0;
    for (h = 1; h <= nh; h++)
      x += dm_sine[(h * i) & (CYCLE - 1)] * harmonic(recipe, h) >> 12;
    acc[i] = x;
    if (x > peak)
      peak = x;
    if (-x > peak)
      peak = -x;
  }
  for (i = 0; i < CYCLE; i++)
    w->pcm[i] = (short)(acc[i] * 22000L / peak);
  w->len = CYCLE;
  w->rate = CYCLE_RATE;
  return w;
}

/* Makes the instrument of a melodic program. */
static dm_inst *melodic(int program) {
  const gm_family *f = &families[program >> 3];
  int var = program & 7, k, nh;
  dm_inst *inst = (dm_inst *)calloc(1, sizeof(*inst));
  dm_art *a;
  if (!inst)
    return NULL;
  inst->regions = (dm_region *)calloc(4, sizeof(dm_region));
  inst->arts = a = (dm_art *)calloc(1, sizeof(dm_art));
  if (!inst->regions || !a) {
    dm_inst_free(inst);
    return NULL;
  }
  inst->patch = (DWORD)program;
  inst->narts = 1;
  dm_art_default(a);
  /* Each program of a family is a little different: brighter and
   * shorter for the higher numbers. */
  a->eg1.attack = f->attack;
  a->eg1.decay = f->decay == 0 ? DM_TC_ZERO : f->decay - var * 120;
  a->eg1.sustain = f->sustain;
  a->eg1.release = f->release;
  a->eg1.key2decay = f->sustain < 1000 ? -1200 : 0;
  a->vib_pitch = f->vib;
  a->vib_delay = -1200;
  for (k = 0; k < 4; k++) {
    dm_region *r = &inst->regions[k];
    nh = f->bright + var * 2;
    if (nh > range_harm[k])
      nh = range_harm[k];
    r->wave = cycle_wave(f->recipe, nh);
    if (!r->wave) {
      inst->nregions = k;
      dm_inst_free(inst);
      return NULL;
    }
    r->key_lo = (BYTE)(k ? range_hi[k - 1] + 1 : 0);
    r->key_hi = range_hi[k];
    r->vel_hi = 127;
    r->unity = 60;
    r->att = 30;
    r->looped = 1;
    r->loop_start = 0;
    r->loop_len = CYCLE;
    r->art = a;
    inst->nregions = k + 1;
  }
  return inst;
}

/* ---- The drum kit ---- */

/* The kinds of drum waves. */
enum {
  D_KICK,
  D_SNARE,
  D_CLAP,
  D_STICK,
  D_TOM,
  D_HATC,
  D_HATO,
  D_CRASH,
  D_RIDE,
  D_BELL,
  D_SHAKE,
  D_WOOD,
  D_TRI,
  D_COUNT
};

/* A random number from a linear congruential generator. */
static long noise(unsigned long *seed) {
  *seed = *seed * 1103515245UL + 12345UL;
  return (long)((*seed >> 16) & 0x7FFF) - 16384;
}

/* Makes a drum wave of a kind. */
static dm_wave *drum_wave(int kind) {
  /* length (ms), start and end frequencies (Hz), tone and noise levels,
   * decay shift (the time constant is 2^shift frames), high pass. */
  static const struct {
    short ms, f0, f1, tone, noise;
    BYTE shift, hp;
  } p[D_COUNT] = {
      {300, 160, 45, 30000, 0, 11, 0},       /* kick */
      {250, 190, 160, 12000, 14000, 10, 1},  /* snare */
      {200, 0, 0, 0, 24000, 9, 1},           /* clap */
      {60, 900, 800, 20000, 4000, 7, 0},     /* side stick */
      {400, 140, 100, 28000, 1500, 11, 0},   /* tom */
      {80, 0, 0, 0, 22000, 8, 1},            /* closed hi-hat */
      {450, 0, 0, 0, 20000, 11, 1},          /* open hi-hat */
      {900, 0, 0, 0, 22000, 13, 1},          /* crash */
      {800, 3200, 3200, 3000, 12000, 12, 1}, /* ride */
      {500, 800, 800, 20000, 0, 11, 0},      /* bell */
      {120, 0, 0, 0, 18000, 8, 1},           /* shaker */
      {80, 1000, 950, 24000, 0, 8, 0},       /* wood block */
      {1000, 4000, 4000, 16000, 0, 13, 0},   /* triangle */
  };
  unsigned long n = (unsigned long)p[kind].ms * DRUM_RATE / 1000, i, seed = 12345UL + kind;
  /* The phase and the frequency are Q16 numbers. */
  unsigned long phase = 0, f = (unsigned long)p[kind].f0 << 16,
                f1 = (unsigned long)p[kind].f1 << 16;
  long env = 32767, last = 0;
  dm_wave *w = (dm_wave *)calloc(1, sizeof(*w));
  if (!w || !(w->pcm = (short *)malloc(sizeof(short) * n))) {
    free(w);
    return NULL;
  }
  for (i = 0; i < n; i++) {
    long x = 0, nz;
    if (p[kind].tone) {
      x = (long)dm_sine[(phase >> 16) & 255] * p[kind].tone >> 15;
      phase += (unsigned long)((((unsigned long long)f) * 256) / DRUM_RATE);
      f -= (f - f1) >> 10; /* the sweep to f1 */
    }
    if (p[kind].noise) {
      nz = noise(&seed);
      if (p[kind].hp) { /* the first difference makes the noise bright */
        long d = nz - last;
        last = nz;
        nz = d / 2;
      }
      x += nz * p[kind].noise >> 14;
    }
    /* The clap has three short bursts before its tail. */
    if (kind == D_CLAP && i < 3 * 441UL && (i / 147) % 3 == 2)
      x = 0;
    x = x * env >> 15;
    env -= env >> p[kind].shift;
    if (x > 32767)
      x = 32767;
    if (x < -32768)
      x = -32768;
    w->pcm[i] = (short)x;
  }
  w->len = n;
  w->rate = DRUM_RATE;
  return w;
}

/* The drum sounds of the GM keys 35 to 81: the wave, the unity note
 * (the key that plays the wave at its own pitch), the attenuation in
 * cB and the key group. */
static const struct {
  BYTE kind, unity;
  short att;
  BYTE group;
} drum_keys[47] = {
    {D_KICK, 37, 0, 0},   {D_KICK, 36, 0, 0},   {D_STICK, 37, 20, 0}, {D_SNARE, 38, 0, 0},
    {D_CLAP, 39, 20, 0},  {D_SNARE, 38, 0, 0},  {D_TOM, 47, 0, 0},    {D_HATC, 42, 30, 1},
    {D_TOM, 47, 0, 0},    {D_HATC, 40, 50, 1},  {D_TOM, 47, 0, 0},    {D_HATO, 46, 30, 1},
    {D_TOM, 47, 0, 0},    {D_TOM, 47, 0, 0},    {D_CRASH, 49, 20, 0}, {D_TOM, 47, 0, 0},
    {D_RIDE, 51, 40, 0},  {D_CRASH, 47, 40, 0}, {D_BELL, 65, 60, 0},  {D_SHAKE, 54, 60, 0},
    {D_CRASH, 60, 60, 0}, {D_BELL, 60, 50, 0},  {D_CRASH, 55, 20, 0}, {D_SHAKE, 50, 60, 0},
    {D_RIDE, 55, 40, 0},  {D_TOM, 40, 40, 0},   {D_TOM, 38, 40, 0},   {D_TOM, 36, 40, 0},
    {D_TOM, 38, 40, 0},   {D_TOM, 40, 40, 0},   {D_TOM, 50, 40, 0},   {D_TOM, 52, 40, 0},
    {D_BELL, 60, 60, 0},  {D_BELL, 63, 60, 0},  {D_SHAKE, 64, 70, 0}, {D_SHAKE, 66, 70, 0},
    {D_TRI, 90, 80, 2},   {D_TRI, 84, 80, 2},   {D_SHAKE, 50, 70, 0}, {D_SHAKE, 46, 70, 0},
    {D_WOOD, 60, 40, 0},  {D_WOOD, 66, 40, 0},  {D_WOOD, 72, 40, 0},  {D_TOM, 30, 60, 0},
    {D_TOM, 26, 60, 0},   {D_TRI, 80, 60, 3},   {D_TRI, 81, 60, 3},
};

/* Makes the drum kit. */
static dm_inst *drum_kit(void) {
  dm_wave *waves[D_COUNT];
  dm_inst *inst = (dm_inst *)calloc(1, sizeof(*inst));
  dm_art *a;
  int k;
  memset(waves, 0, sizeof(waves));
  if (!inst)
    return NULL;
  inst->regions = (dm_region *)calloc(47, sizeof(dm_region));
  inst->arts = a = (dm_art *)calloc(1, sizeof(dm_art));
  if (!inst->regions || !a) {
    dm_inst_free(inst);
    return NULL;
  }
  inst->patch = F_INSTRUMENT_DRUMS;
  inst->narts = 1;
  dm_art_default(a);
  a->eg1.release = 0; /* 1 s: a note off does not cut the drum */
  a->key2pitch = 100;
  for (k = 0; k < 47; k++) {
    dm_region *r = &inst->regions[k];
    int kind = drum_keys[k].kind;
    if (!waves[kind] && !(waves[kind] = drum_wave(kind))) {
      inst->nregions = k;
      dm_inst_free(inst);
      return NULL;
    }
    /* The first region of a wave keeps it: dm_inst_free frees each wave
     * one time. */
    r->wave = waves[kind];
    r->key_lo = r->key_hi = (BYTE)(35 + k);
    r->vel_hi = 127;
    r->unity = drum_keys[k].unity;
    r->att = drum_keys[k].att;
    r->key_group = drum_keys[k].group;
    r->art = a;
    inst->nregions = k + 1;
  }
  return inst;
}

dm_inst *dm_gm_build(int program) { return program >= 128 ? drum_kit() : melodic(program & 127); }
