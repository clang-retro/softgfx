/* mix.c - the software mixer of DirectSound.
 *
 * The mixer reads a buffer at its own rate and adds it to a block of
 * device frames. It uses linear interpolation between two frames of the
 * buffer. The gains are fixed point numbers: 32768 is 1.0.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "dsound_int.h"

/* 2^(-i/64) for i = 0 to 63, as gains. */
static const unsigned short pow2_table[64] = {
    32768, 32415, 32066, 31720, 31379, 31041, 30706, 30376, 30048, 29725, 29405, 29088, 28774,
    28464, 28158, 27855, 27554, 27258, 26964, 26674, 26386, 26102, 25821, 25543, 25268, 24995,
    24726, 24460, 24196, 23936, 23678, 23423, 23170, 22921, 22674, 22430, 22188, 21949, 21713,
    21479, 21247, 21019, 20792, 20568, 20347, 20127, 19911, 19696, 19484, 19274, 19066, 18861,
    18658, 18457, 18258, 18061, 17867, 17674, 17484, 17296, 17109, 16925, 16743, 16562,
};

/* Gives the gain of a volume in 1/100 dB. 6.02 dB is a factor of 2,
 * thus the exponent of 2 in 1/64 steps is -volume * 64 / 602.06. */
long ds_db_gain(long volume) {
  long e;
  if (volume >= 0)
    return 32768;
  if (volume <= DSBVOLUME_MIN)
    return 0;
  e = (-volume * 6400L + 30103L) / 60206L;
  if ((e >> 6) >= 15)
    return 0;
  return (long)pow2_table[e & 63] >> (e >> 6);
}

/* Gives the rate of b with the Doppler factor, in frames for each
 * second. */
static unsigned long rate_of(const ds_buffer *b) {
  unsigned long f = b->freq ? b->freq : b->fmt.nSamplesPerSec;
  if ((b->flags & DSBCAPS_CTRL3D) && b->cur3d.dwMode != DS3DMODE_DISABLE && b->doppler != 1.0f) {
    float d = (float)f * b->doppler;
    f = d < 100.0f ? 100UL : d > 200000.0f ? 200000UL : (unsigned long)d;
  }
  return f;
}

/* Gives the Q16 step of b for each device frame. */
DWORD ds_step(const ds_buffer *b) {
  unsigned long f = rate_of(b), r = (unsigned long)ds_dev.fmt.rate;
  if (!r)
    return 0x10000UL;
  return (DWORD)(((f / r) << 16) + ((f % r) << 16) / r);
}

/* Reads frame k of a buffer with 8-bit mono samples. */
#define GET_U8_MONO(k, l, r)                                                                       \
  do {                                                                                             \
    l = ((long)p[k] - 128) * 256;                                                                  \
    r = l;                                                                                         \
  } while (0)
/* Reads frame k of a buffer with 8-bit stereo samples. */
#define GET_U8_STEREO(k, l, r)                                                                     \
  do {                                                                                             \
    l = ((long)p[2 * (k)] - 128) * 256;                                                            \
    r = ((long)p[2 * (k) + 1] - 128) * 256;                                                        \
  } while (0)
/* Reads frame k of a buffer with 16-bit mono samples. */
#define GET_S16_MONO(k, l, r)                                                                      \
  do {                                                                                             \
    l = q[k];                                                                                      \
    r = l;                                                                                         \
  } while (0)
/* Reads frame k of a buffer with 16-bit stereo samples. */
#define GET_S16_STEREO(k, l, r)                                                                    \
  do {                                                                                             \
    l = q[2 * (k)];                                                                                \
    r = q[2 * (k) + 1];                                                                            \
  } while (0)

/* The loop of the mixer for one sample format. */
#define MIX_LOOP(GET)                                                                              \
  for (i = 0; i < n; i++) {                                                                        \
    DWORD j;                                                                                       \
    long l0, r0, l1, r1, l, r, f = (long)(frac >> 1);                                              \
    if (pos >= frames) {                                                                           \
      if (!looping)                                                                                \
        break;                                                                                     \
      pos %= frames;                                                                               \
    }                                                                                              \
    j = pos + 1;                                                                                   \
    if (j >= frames)                                                                               \
      j = looping ? 0 : pos;                                                                       \
    GET(pos, l0, r0);                                                                              \
    GET(j, l1, r1);                                                                                \
    l = l0 + (((l1 - l0) * f) >> 15);                                                              \
    r = r0 + (((r1 - r0) * f) >> 15);                                                              \
    if (mono)                                                                                      \
      l = r = (l + r) >> 1;                                                                        \
    acc[2 * i] += (l * gl) >> 15;                                                                  \
    acc[2 * i + 1] += (r * gr) >> 15;                                                              \
    frac += step;                                                                                  \
    pos += frac >> 16;                                                                             \
    frac &= 0xFFFFUL;                                                                              \
  }

/* Gives the left and the right gains of b (with the primary volume and
 * pan, and the 3D sound). */
static void gains(const ds_buffer *b, long *gl, long *gr, int *mono) {
  long v = ds_db_gain(b->volume), l = 32768, r = 32768;
  *mono = 0;
  if (!b->primary && (b->flags & DSBCAPS_CTRL3D) && b->cur3d.dwMode != DS3DMODE_DISABLE) {
    float s = b->pan3d;
    v = (long)((float)v * b->gain3d);
    if (s > 0)
      l = (long)(32768.0f * (1.0f - 0.8f * s));
    else if (s < 0)
      r = (long)(32768.0f * (1.0f + 0.8f * s));
    *mono = 1;
  } else if (b->pan > 0) {
    l = ds_db_gain(-b->pan);
  } else if (b->pan < 0) {
    r = ds_db_gain(b->pan);
  }
  if (!b->primary) {
    long m = ds_db_gain(ds_dev.volume);
    v = (v * m) >> 15;
    if (ds_dev.pan > 0)
      l = (l * ds_db_gain(-ds_dev.pan)) >> 15;
    else if (ds_dev.pan < 0)
      r = (r * ds_db_gain(ds_dev.pan)) >> 15;
  }
  *gl = (l * v) >> 15;
  *gr = (r * v) >> 15;
}

/* Mixes n device frames of b into acc with the gains gl and gr. */
static void mix_into(ds_buffer *b, long *acc, long n, unsigned long start, long gl, long gr,
                     int mono) {
  const unsigned char *p = b->data->bytes;
  const short *q = (const short *)(const void *)p;
  DWORD pos = b->pos, frac = b->frac, frames = b->frames, step = ds_step(b);
  int looping = b->looping;
  long i;
  if (b->fmt.wBitsPerSample == 8) {
    if (b->fmt.nChannels == 1) {
      MIX_LOOP(GET_U8_MONO)
    } else {
      MIX_LOOP(GET_U8_STEREO)
    }
  } else {
    if (b->fmt.nChannels == 1) {
      MIX_LOOP(GET_S16_MONO)
    } else {
      MIX_LOOP(GET_S16_STEREO)
    }
  }
  b->pos = pos;
  b->frac = frac;
  b->mixed += (unsigned long)i;
  if (b->mixed > 0x40000000UL)
    b->mixed = 0x40000000UL;
  if (i < n) {
    b->pos = frames;
    b->frac = 0;
    b->draining = 1;
    b->end_mark = start + (unsigned long)i;
  }
}

/* Mixes n device frames of b into acc. A buffer with effects is mixed
 * at full gain into its own block, processed, and then added with its
 * gains. */
void ds_mix_buffer(ds_buffer *b, long *acc, long n, unsigned long start) {
  static long fx_acc[2 * DS_CHUNK];
  long i, gl, gr;
  int mono;
  gains(b, &gl, &gr, &mono);
  if (!b->nfx) {
    mix_into(b, acc, n, start, gl, gr, mono);
    return;
  }
  memset(fx_acc, 0, sizeof(fx_acc[0]) * 2 * (size_t)n);
  mix_into(b, fx_acc, n, start, 32768L, 32768L, mono);
  ds_fx_process(b, fx_acc, n);
  for (i = 0; i < n; i++) {
    acc[2 * i] += (fx_acc[2 * i] * gl) >> 15;
    acc[2 * i + 1] += (fx_acc[2 * i + 1] * gr) >> 15;
  }
}
