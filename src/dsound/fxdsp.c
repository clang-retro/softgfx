/* fxdsp.c - the sound processing of the nine standard effects.
 *
 * The effects use common building blocks: a delay line, a low-pass
 * filter with one pole, a biquad filter and a reverb with comb and
 * all-pass filters. The I3DL2 reverb and the Waves reverb use the same
 * reverb. The chorus and the flanger use the same modulated delay.
 *
 * The functions do not use the math library, so that a program that
 * uses only DirectSound does not need it.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "fx_int.h"

#define FX_PI 3.14159265f
#define FX_LOG2_10 3.32192809f

/* ---- Math ---- */

/* The bits of a float, to make and to read powers of 2. */
typedef union fx_bits {
  float f;
  DWORD u;
} fx_bits;

/* Gives 2^x. */
static float fx_exp2(float x) {
  fx_bits s;
  long i;
  float f, p;
  if (x < -126.0f)
    return 0.0f;
  if (x > 126.0f)
    x = 126.0f;
  i = (long)x;
  if ((float)i > x)
    i--;
  f = x - (float)i;
  p = 1.0f +
      f * (0.69314718f + f * (0.24022651f + f * (0.05550411f + f * (0.00961813f + f * 0.00133336f))));
  s.u = (DWORD)(i + 127) << 23;
  return p * s.f;
}

/* Gives log2(x) for x > 0. */
static float fx_log2(float x) {
  fx_bits s;
  long e;
  float t, t2;
  if (x <= 1e-30f)
    return -100.0f;
  s.f = x;
  e = (long)((s.u >> 23) & 255) - 127;
  s.u = (s.u & 0x007FFFFFUL) | 0x3F800000UL;
  /* ln(m) = 2 atanh((m - 1) / (m + 1)) for m from 1 to 2. */
  t = (s.f - 1.0f) / (s.f + 1.0f);
  t2 = t * t;
  return (float)e + 2.88539008f * t * (1.0f + t2 * (0.33333333f + t2 * (0.2f + t2 * 0.14285714f)));
}

/* Gives the gain of x dB. */
static float fx_db(float x) {
  return fx_exp2(x * (FX_LOG2_10 / 20.0f));
}

/* Gives the square root of x. */
static float fx_sqrt(float x) {
  return x > 0.0f ? fx_exp2(0.5f * fx_log2(x)) : 0.0f;
}

/* Gives sin(x). */
static float fx_sin(float x) {
  float x2;
  long k = (long)((x + FX_PI) / (2.0f * FX_PI));
  if (x + FX_PI < 0.0f)
    k--;
  x -= (float)k * 2.0f * FX_PI;
  if (x > 0.5f * FX_PI)
    x = FX_PI - x;
  else if (x < -0.5f * FX_PI)
    x = -FX_PI - x;
  x2 = x * x;
  return x * (1.0f - x2 / 6.0f * (1.0f - x2 / 20.0f * (1.0f - x2 / 42.0f * (1.0f - x2 / 72.0f))));
}

/* Gives cos(x). */
static float fx_cos(float x) {
  return fx_sin(x + 0.5f * FX_PI);
}

/* Gives v limited to lo and hi. */
static float fx_clamp(float v, float lo, float hi) {
  return v < lo ? lo : v > hi ? hi : v;
}

/* Gives the angle of a frequency in Hz at rate, below the Nyquist
 * frequency. */
static float fx_omega(float hz, long rate) {
  return 2.0f * FX_PI * fx_clamp(hz / (float)rate, 0.0f, 0.45f);
}

/* ---- Delay line ---- */

typedef struct fx_line {
  float *buf;
  long len, pos;
} fx_line;

/* Sets l to len values at mem. Gives the memory after the line. */
static float *line_init(fx_line *l, float *mem, long len) {
  l->buf = mem;
  l->len = len;
  l->pos = 0;
  return mem + len;
}

/* Adds a value to l. */
static void line_put(fx_line *l, float v) {
  l->buf[l->pos] = v;
  if (++l->pos >= l->len)
    l->pos = 0;
}

/* Gives the value that was put d values ago (1 to len). */
static float line_tap(const fx_line *l, long d) {
  long i = l->pos - d;
  if (i < 0)
    i += l->len;
  return l->buf[i];
}

/* Gives the value at a delay of d values, with linear interpolation. */
static float line_tapf(const fx_line *l, float d) {
  long i;
  float f, a;
  d = fx_clamp(d, 1.0f, (float)(l->len - 1));
  i = (long)d;
  f = d - (float)i;
  a = line_tap(l, i);
  return a + (line_tap(l, i + 1) - a) * f;
}

/* Gives the length of a line for ms milliseconds at rate. */
static long line_frames(float ms, long rate) {
  return (long)(ms * (float)rate / 1000.0f) + 2;
}

/* ---- Filters ---- */

/* Gives the coefficient c of the low-pass filter y = (1 - c) x + c y'
 * that has the gain g at the angle w. */
static float lowpass_coef(float g, float w) {
  float a, b;
  if (g >= 0.999f)
    return 0.0f;
  if (g < 0.01f)
    g = 0.01f;
  a = 1.0f - g * g;
  b = 1.0f - g * g * fx_cos(w);
  return (b - fx_sqrt(b * b - a * a)) / a;
}

/* A biquad filter for two channels (transposed direct form II). */
typedef struct fx_biquad {
  float b0, b1, b2, a1, a2;
  float z[2][2];
} fx_biquad;

/* Sets the coefficients of q (divided by a0). */
static void biquad_set(fx_biquad *q, float b0, float b1, float b2, float a0, float a1, float a2) {
  q->b0 = b0 / a0;
  q->b1 = b1 / a0;
  q->b2 = b2 / a0;
  q->a1 = a1 / a0;
  q->a2 = a2 / a0;
}

/* Filters x on channel ch. */
static float biquad_run(fx_biquad *q, int ch, float x) {
  float *z = q->z[ch], y = q->b0 * x + z[0];
  z[0] = q->b1 * x - q->a1 * y + z[1];
  z[1] = q->b2 * x - q->a2 * y;
  return y;
}

/* ---- Gargle: amplitude modulation ---- */

typedef struct gargle_state {
  float phase, step;
} gargle_state;

/* Gives 1 when the gargle parameters are in range. */
static int gargle_valid(const void *v) {
  const DSFXGargle *p = (const DSFXGargle *)v;
  return p->dwRateHz >= DSFXGARGLE_RATEHZ_MIN && p->dwRateHz <= DSFXGARGLE_RATEHZ_MAX &&
         p->dwWaveShape <= DSFXGARGLE_WAVE_SQUARE;
}

/* Makes the gargle state. */
static int gargle_start(ds_fx *fx) {
  return ds_fx_alloc(fx, sizeof(gargle_state), 0, NULL) != NULL;
}

/* Calculates the step of the modulation. */
static void gargle_update(ds_fx *fx) {
  gargle_state *s = (gargle_state *)fx->state;
  s->step = (float)fx->p.gargle.dwRateHz / (float)fx->rate;
}

/* Multiplies the sound by a triangle or a square wave from 0 to 1. */
static void gargle_process(ds_fx *fx, float *lr, long n) {
  gargle_state *s = (gargle_state *)fx->state;
  int square = fx->p.gargle.dwWaveShape == DSFXGARGLE_WAVE_SQUARE;
  long i;
  for (i = 0; i < n; i++) {
    float ph = s->phase, m;
    if (square)
      m = ph < 0.5f ? 1.0f : 0.0f;
    else
      m = ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph;
    lr[2 * i] *= m;
    lr[2 * i + 1] *= m;
    ph += s->step;
    s->phase = ph >= 1.0f ? ph - 1.0f : ph;
  }
}

/* ---- Chorus and flanger: a modulated delay ---- */

/* The longest delay of the line, in milliseconds: the base delay and
 * the same again for the modulation. */
#define MOD_MS (2.0f * DSFXCHORUS_DELAY_MAX + 1.0f)

typedef struct mod_state {
  fx_line line[2];
  float phase, step, offset; /* the LFO and the phase of the right side */
  float base, depth;         /* in frames */
  float feedback, wet;
} mod_state;

/* Gives 1 when the modulated delay parameters are in range. The chorus
 * and the flanger have the same ranges, but for the delay. */
static int mod_valid(const DSFXChorus *p, float max_delay) {
  return p->fWetDryMix >= DSFXCHORUS_WETDRYMIX_MIN && p->fWetDryMix <= DSFXCHORUS_WETDRYMIX_MAX &&
         p->fDepth >= DSFXCHORUS_DEPTH_MIN && p->fDepth <= DSFXCHORUS_DEPTH_MAX &&
         p->fFeedback >= DSFXCHORUS_FEEDBACK_MIN && p->fFeedback <= DSFXCHORUS_FEEDBACK_MAX &&
         p->fFrequency >= DSFXCHORUS_FREQUENCY_MIN && p->fFrequency <= DSFXCHORUS_FREQUENCY_MAX &&
         (p->lWaveform == DSFXCHORUS_WAVE_TRIANGLE || p->lWaveform == DSFXCHORUS_WAVE_SIN) &&
         p->fDelay >= DSFXCHORUS_DELAY_MIN && p->fDelay <= max_delay &&
         p->lPhase >= DSFXCHORUS_PHASE_MIN && p->lPhase <= DSFXCHORUS_PHASE_MAX;
}

/* Gives 1 when the chorus parameters are in range. */
static int chorus_valid(const void *v) {
  return mod_valid((const DSFXChorus *)v, DSFXCHORUS_DELAY_MAX);
}

/* Gives 1 when the flanger parameters are in range. */
static int flanger_valid(const void *v) {
  return mod_valid((const DSFXChorus *)v, DSFXFLANGER_DELAY_MAX);
}

/* Makes the two delay lines. */
static int mod_start(ds_fx *fx) {
  long len = line_frames(MOD_MS, fx->rate);
  float *mem;
  mod_state *s = (mod_state *)ds_fx_alloc(fx, sizeof(mod_state), 2 * len, &mem);
  if (!s)
    return 0;
  line_init(&s->line[1], line_init(&s->line[0], mem, len), len);
  return 1;
}

/* Calculates the delays, the LFO step and the mix. */
static void mod_update(ds_fx *fx) {
  mod_state *s = (mod_state *)fx->state;
  const DSFXChorus *p = &fx->p.chorus;
  s->base = p->fDelay * (float)fx->rate / 1000.0f;
  s->depth = s->base * p->fDepth / 100.0f;
  s->step = p->fFrequency / (float)fx->rate;
  s->offset = (float)(p->lPhase - DSFXCHORUS_PHASE_ZERO) * 0.25f;
  s->feedback = p->fFeedback / 100.0f;
  s->wet = p->fWetDryMix / 100.0f;
}

/* Gives the LFO value (-1 to 1) at phase ph (cycles). */
static float lfo(float ph, int sine) {
  ph -= (float)(long)ph;
  if (ph < 0.0f)
    ph += 1.0f;
  if (sine)
    return fx_sin(2.0f * FX_PI * ph);
  return ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
}

/* Mixes the sound with a copy at a delay that the LFO changes. */
static void mod_process(ds_fx *fx, float *lr, long n) {
  mod_state *s = (mod_state *)fx->state;
  int sine = fx->p.chorus.lWaveform == DSFXCHORUS_WAVE_SIN, ch;
  long i;
  for (i = 0; i < n; i++) {
    for (ch = 0; ch < 2; ch++) {
      float x = lr[2 * i + ch];
      float d = s->base + s->depth * lfo(s->phase + (ch ? s->offset : 0.0f), sine) + 1.0f;
      float y = line_tapf(&s->line[ch], d);
      line_put(&s->line[ch], x + s->feedback * y);
      lr[2 * i + ch] = x + (y - x) * s->wet;
    }
    s->phase += s->step;
    if (s->phase >= 1.0f)
      s->phase -= 1.0f;
  }
}

/* ---- Echo ---- */

typedef struct echo_state {
  fx_line line[2];
  long delay[2];
  float feedback, wet;
} echo_state;

/* Gives 1 when the echo parameters are in range. */
static int echo_valid(const void *v) {
  const DSFXEcho *p = (const DSFXEcho *)v;
  return p->fWetDryMix >= DSFXECHO_WETDRYMIX_MIN && p->fWetDryMix <= DSFXECHO_WETDRYMIX_MAX &&
         p->fFeedback >= DSFXECHO_FEEDBACK_MIN && p->fFeedback <= DSFXECHO_FEEDBACK_MAX &&
         p->fLeftDelay >= DSFXECHO_LEFTDELAY_MIN && p->fLeftDelay <= DSFXECHO_LEFTDELAY_MAX &&
         p->fRightDelay >= DSFXECHO_RIGHTDELAY_MIN && p->fRightDelay <= DSFXECHO_RIGHTDELAY_MAX &&
         p->lPanDelay >= DSFXECHO_PANDELAY_MIN && p->lPanDelay <= DSFXECHO_PANDELAY_MAX;
}

/* Makes two delay lines for the longest delay. */
static int echo_start(ds_fx *fx) {
  long len = line_frames(DSFXECHO_LEFTDELAY_MAX, fx->rate);
  float *mem;
  echo_state *s = (echo_state *)ds_fx_alloc(fx, sizeof(echo_state), 2 * len, &mem);
  if (!s)
    return 0;
  line_init(&s->line[1], line_init(&s->line[0], mem, len), len);
  return 1;
}

/* Calculates the delays in frames. */
static void echo_update(ds_fx *fx) {
  echo_state *s = (echo_state *)fx->state;
  const DSFXEcho *p = &fx->p.echo;
  s->delay[0] = (long)fx_clamp(p->fLeftDelay * (float)fx->rate / 1000.0f, 1.0f,
                               (float)(s->line[0].len - 1));
  s->delay[1] = (long)fx_clamp(p->fRightDelay * (float)fx->rate / 1000.0f, 1.0f,
                               (float)(s->line[1].len - 1));
  s->feedback = p->fFeedback / 100.0f;
  s->wet = p->fWetDryMix / 100.0f;
}

/* Adds the delayed sound. With lPanDelay, each echo goes to the other
 * side. */
static void echo_process(ds_fx *fx, float *lr, long n) {
  echo_state *s = (echo_state *)fx->state;
  int pan = fx->p.echo.lPanDelay != 0;
  long i;
  for (i = 0; i < n; i++) {
    float xl = lr[2 * i], xr = lr[2 * i + 1];
    float yl = line_tap(&s->line[0], s->delay[0]), yr = line_tap(&s->line[1], s->delay[1]);
    line_put(&s->line[0], xl + s->feedback * (pan ? yr : yl));
    line_put(&s->line[1], xr + s->feedback * (pan ? yl : yr));
    lr[2 * i] = xl + (yl - xl) * s->wet;
    lr[2 * i + 1] = xr + (yr - xr) * s->wet;
  }
}

/* ---- Distortion ---- */

typedef struct distortion_state {
  float lowpass, z[2]; /* the low-pass filter before the distortion */
  float drive, gain;
  fx_biquad eq; /* the band-pass filter after the distortion */
} distortion_state;

/* Gives 1 when the distortion parameters are in range. */
static int distortion_valid(const void *v) {
  const DSFXDistortion *p = (const DSFXDistortion *)v;
  return p->fGain >= DSFXDISTORTION_GAIN_MIN && p->fGain <= DSFXDISTORTION_GAIN_MAX &&
         p->fEdge >= DSFXDISTORTION_EDGE_MIN && p->fEdge <= DSFXDISTORTION_EDGE_MAX &&
         p->fPostEQCenterFrequency >= DSFXDISTORTION_POSTEQCENTERFREQUENCY_MIN &&
         p->fPostEQCenterFrequency <= DSFXDISTORTION_POSTEQCENTERFREQUENCY_MAX &&
         p->fPostEQBandwidth >= DSFXDISTORTION_POSTEQBANDWIDTH_MIN &&
         p->fPostEQBandwidth <= DSFXDISTORTION_POSTEQBANDWIDTH_MAX &&
         p->fPreLowpassCutoff >= DSFXDISTORTION_PRELOWPASSCUTOFF_MIN &&
         p->fPreLowpassCutoff <= DSFXDISTORTION_PRELOWPASSCUTOFF_MAX;
}

/* Makes the distortion state. */
static int distortion_start(ds_fx *fx) {
  return ds_fx_alloc(fx, sizeof(distortion_state), 0, NULL) != NULL;
}

/* Calculates the filters and the drive. */
static void distortion_update(ds_fx *fx) {
  distortion_state *s = (distortion_state *)fx->state;
  const DSFXDistortion *p = &fx->p.distortion;
  float w = fx_omega(p->fPostEQCenterFrequency, fx->rate);
  float q = p->fPostEQCenterFrequency / p->fPostEQBandwidth;
  float alpha = fx_sin(w) / (2.0f * q);
  /* exp(-w) is 2^(-w log2(e)). */
  s->lowpass = fx_exp2(-fx_omega(p->fPreLowpassCutoff, fx->rate) * 1.44269504f);
  s->drive = 1.0f + p->fEdge * 0.3f;
  s->gain = fx_db(p->fGain);
  biquad_set(&s->eq, alpha, 0.0f, -alpha, 1.0f + alpha, -2.0f * fx_cos(w), 1.0f - alpha);
}

/* Filters, clips with a soft curve, and filters again. */
static void distortion_process(ds_fx *fx, float *lr, long n) {
  distortion_state *s = (distortion_state *)fx->state;
  long i;
  int ch;
  for (i = 0; i < n; i++)
    for (ch = 0; ch < 2; ch++) {
      float x = lr[2 * i + ch] / 32768.0f, a;
      s->z[ch] = x + (s->z[ch] - x) * s->lowpass;
      /* The curve has the gain drive near 0 and gives 1 at 1. */
      x = s->z[ch] * s->drive;
      a = x < 0.0f ? -x : x;
      x = x / (1.0f + (s->drive - 1.0f) * a / s->drive);
      lr[2 * i + ch] = biquad_run(&s->eq, ch, x) * s->gain * 32768.0f;
    }
}

/* ---- Compressor ---- */

typedef struct compressor_state {
  fx_line line[2]; /* the predelay */
  long delay;
  float env, attack, release;
  float threshold, slope, makeup; /* log2 values */
} compressor_state;

/* Gives 1 when the compressor parameters are in range. */
static int compressor_valid(const void *v) {
  const DSFXCompressor *p = (const DSFXCompressor *)v;
  return p->fGain >= DSFXCOMPRESSOR_GAIN_MIN && p->fGain <= DSFXCOMPRESSOR_GAIN_MAX &&
         p->fAttack >= DSFXCOMPRESSOR_ATTACK_MIN && p->fAttack <= DSFXCOMPRESSOR_ATTACK_MAX &&
         p->fRelease >= DSFXCOMPRESSOR_RELEASE_MIN && p->fRelease <= DSFXCOMPRESSOR_RELEASE_MAX &&
         p->fThreshold >= DSFXCOMPRESSOR_THRESHOLD_MIN &&
         p->fThreshold <= DSFXCOMPRESSOR_THRESHOLD_MAX && p->fRatio >= DSFXCOMPRESSOR_RATIO_MIN &&
         p->fRatio <= DSFXCOMPRESSOR_RATIO_MAX && p->fPredelay >= DSFXCOMPRESSOR_PREDELAY_MIN &&
         p->fPredelay <= DSFXCOMPRESSOR_PREDELAY_MAX;
}

/* Makes the predelay lines. */
static int compressor_start(ds_fx *fx) {
  long len = line_frames(DSFXCOMPRESSOR_PREDELAY_MAX, fx->rate);
  float *mem;
  compressor_state *s = (compressor_state *)ds_fx_alloc(fx, sizeof(compressor_state), 2 * len, &mem);
  if (!s)
    return 0;
  line_init(&s->line[1], line_init(&s->line[0], mem, len), len);
  return 1;
}

/* Gives the coefficient of an envelope that moves in ms milliseconds:
 * exp(-1 / frames). */
static float env_coef(float ms, long rate) {
  return fx_exp2(-1.44269504f * 1000.0f / (ms * (float)rate));
}

/* Calculates the envelope speeds and the gain curve. */
static void compressor_update(ds_fx *fx) {
  compressor_state *s = (compressor_state *)fx->state;
  const DSFXCompressor *p = &fx->p.compressor;
  s->delay = (long)(p->fPredelay * (float)fx->rate / 1000.0f);
  s->attack = env_coef(p->fAttack, fx->rate);
  s->release = env_coef(p->fRelease, fx->rate);
  s->threshold = p->fThreshold * (FX_LOG2_10 / 20.0f);
  s->slope = 1.0f - 1.0f / p->fRatio;
  s->makeup = p->fGain * (FX_LOG2_10 / 20.0f);
}

/* Follows the level and lowers the gain above the threshold. The
 * predelay lets the gain change before the loud sound comes. */
static void compressor_process(ds_fx *fx, float *lr, long n) {
  compressor_state *s = (compressor_state *)fx->state;
  long i;
  int ch;
  for (i = 0; i < n; i++) {
    float l = lr[2 * i], r = lr[2 * i + 1], level, over, g;
    level = (l < 0.0f ? -l : l) > (r < 0.0f ? -r : r) ? (l < 0.0f ? -l : l) : (r < 0.0f ? -r : r);
    level /= 32768.0f;
    g = level > s->env ? s->attack : s->release;
    s->env = level + (s->env - level) * g;
    over = fx_log2(s->env) - s->threshold;
    g = fx_exp2(s->makeup - (over > 0.0f ? over * s->slope : 0.0f));
    for (ch = 0; ch < 2; ch++) {
      float x = lr[2 * i + ch];
      if (s->delay) {
        line_put(&s->line[ch], x);
        x = line_tap(&s->line[ch], s->delay);
      }
      lr[2 * i + ch] = x * g;
    }
  }
}

/* ---- Parametric equalizer ---- */

typedef struct parameq_state {
  fx_biquad eq;
} parameq_state;

/* Gives 1 when the equalizer parameters are in range. */
static int parameq_valid(const void *v) {
  const DSFXParamEq *p = (const DSFXParamEq *)v;
  return p->fCenter >= DSFXPARAMEQ_CENTER_MIN && p->fCenter <= DSFXPARAMEQ_CENTER_MAX &&
         p->fBandwidth >= DSFXPARAMEQ_BANDWIDTH_MIN && p->fBandwidth <= DSFXPARAMEQ_BANDWIDTH_MAX &&
         p->fGain >= DSFXPARAMEQ_GAIN_MIN && p->fGain <= DSFXPARAMEQ_GAIN_MAX;
}

/* Makes the equalizer state. */
static int parameq_start(ds_fx *fx) {
  return ds_fx_alloc(fx, sizeof(parameq_state), 0, NULL) != NULL;
}

/* Calculates a peak filter with a bandwidth in semitones. */
static void parameq_update(ds_fx *fx) {
  parameq_state *s = (parameq_state *)fx->state;
  const DSFXParamEq *p = &fx->p.parameq;
  float w = fx_omega(p->fCenter, fx->rate), sw = fx_sin(w), cw = fx_cos(w);
  float a = fx_exp2(p->fGain * (FX_LOG2_10 / 40.0f));
  /* sinh(ln(2) / 2 * octaves * w / sin(w)), with e^x as 2^(x log2(e)). */
  float x = 0.34657359f * (p->fBandwidth / 12.0f) * w / sw * 1.44269504f;
  float alpha = sw * 0.5f * (fx_exp2(x) - fx_exp2(-x));
  biquad_set(&s->eq, 1.0f + alpha * a, -2.0f * cw, 1.0f - alpha * a, 1.0f + alpha / a, -2.0f * cw,
             1.0f - alpha / a);
}

/* Filters both channels. */
static void parameq_process(ds_fx *fx, float *lr, long n) {
  parameq_state *s = (parameq_state *)fx->state;
  long i;
  for (i = 0; i < n; i++) {
    lr[2 * i] = biquad_run(&s->eq, 0, lr[2 * i]);
    lr[2 * i + 1] = biquad_run(&s->eq, 1, lr[2 * i + 1]);
  }
}

/* ---- Reverb: early reflections, comb filters and all-pass filters ---- */

#define REV_COMBS 6
#define REV_TAPS 4
#define REV_PRE_MS 420.0f /* the reflections delay and the reverb delay */

/* The comb and all-pass delays in milliseconds. The right side is a
 * little longer, so that the two sides are different. */
static const float comb_ms[REV_COMBS] = {29.7f, 37.1f, 41.1f, 43.7f, 47.3f, 53.9f};
static const float allpass_ms[2] = {5.0f, 1.7f};
#define REV_SPREAD_MS 0.6f
/* The early reflections after the reflections delay. */
static const float tap_ms[REV_TAPS] = {0.0f, 4.3f, 8.9f, 13.7f};
static const float tap_gain[REV_TAPS] = {0.5f, -0.4f, 0.3f, -0.25f};

/* The values of a reverb, from the parameters of the I3DL2 or the
 * Waves reverb. */
typedef struct rev_config {
  float dry;         /* the gain of the dry sound */
  float room;        /* the gain of all the reverb sound */
  float room_hf;     /* the gain at hf_ref of the reverb input */
  float reflections; /* the gain of the early reflections */
  float refl_delay;  /* seconds */
  float reverb;      /* the gain of the late reverb */
  float rev_delay;   /* seconds after the reflections */
  float decay;       /* seconds */
  float hf_ratio;    /* the decay at hf_ref divided by decay */
  float hf_ref;      /* Hz */
  float diffusion;   /* 0 to 1 */
  float density;     /* 0 to 1 */
  int combs;         /* the comb filters for each side */
} rev_config;

typedef struct rev_state {
  fx_line pre;
  fx_line comb[2][REV_COMBS];
  fx_line allpass[2][2];
  long comb_delay[2][REV_COMBS], tap[REV_TAPS], late;
  float comb_fb[2][REV_COMBS], damp[2][REV_COMBS], lp[2][REV_COMBS];
  float hf_c, hf_z;
  float dry, room, reflections, reverb, allpass_g;
  int combs;
} rev_state;

/* Makes the delay lines of the reverb for the longest delays. */
static int rev_start(ds_fx *fx) {
  long rate = fx->rate, total = line_frames(REV_PRE_MS, rate), lens[2][REV_COMBS + 2];
  int ch, k;
  float *mem;
  rev_state *s;
  for (ch = 0; ch < 2; ch++) {
    float spread = ch ? REV_SPREAD_MS : 0.0f;
    for (k = 0; k < REV_COMBS; k++)
      total += lens[ch][k] = line_frames(comb_ms[k] + spread, rate);
    for (k = 0; k < 2; k++)
      total += lens[ch][REV_COMBS + k] = line_frames(allpass_ms[k] + spread, rate);
  }
  s = (rev_state *)ds_fx_alloc(fx, sizeof(rev_state), total, &mem);
  if (!s)
    return 0;
  mem = line_init(&s->pre, mem, line_frames(REV_PRE_MS, rate));
  for (ch = 0; ch < 2; ch++) {
    for (k = 0; k < REV_COMBS; k++)
      mem = line_init(&s->comb[ch][k], mem, lens[ch][k]);
    for (k = 0; k < 2; k++)
      mem = line_init(&s->allpass[ch][k], mem, lens[ch][REV_COMBS + k]);
  }
  return 1;
}

/* Calculates the delays and the gains of the reverb from c. Each comb
 * filter loses 60 dB in the decay time, and its low-pass filter makes
 * the decay at hf_ref hf_ratio times as long. */
static void rev_update(ds_fx *fx, const rev_config *c) {
  rev_state *s = (rev_state *)fx->state;
  long rate = fx->rate, pre_max = s->pre.len - 1;
  float fs = (float)rate, w = fx_omega(c->hf_ref, rate);
  float scale = 0.6f + 0.4f * c->density;
  int ch, k;
  s->combs = c->combs;
  s->dry = c->dry;
  s->room = c->room;
  s->reflections = c->reflections;
  s->reverb = c->reverb * 2.0f / (float)c->combs;
  s->allpass_g = 0.7f * c->diffusion;
  s->hf_c = lowpass_coef(c->room_hf, w);
  for (k = 0; k < REV_TAPS; k++)
    s->tap[k] = (long)fx_clamp((c->refl_delay + tap_ms[k] / 1000.0f) * fs, 1.0f, (float)pre_max);
  s->late = (long)fx_clamp((c->refl_delay + c->rev_delay) * fs, 1.0f, (float)pre_max);
  for (ch = 0; ch < 2; ch++)
    for (k = 0; k < REV_COMBS; k++) {
      long d = (long)((float)(s->comb[ch][k].len - 2) * scale);
      float g, g_hf;
      if (d < 1)
        d = 1;
      s->comb_delay[ch][k] = d;
      /* 10^(-3 d / (T fs)) loses 60 dB in T seconds. */
      g = fx_exp2(-3.0f * FX_LOG2_10 * (float)d / (c->decay * fs));
      s->comb_fb[ch][k] = g;
      if (c->hf_ratio >= 1.0f) {
        s->damp[ch][k] = 0.0f;
      } else {
        g_hf = fx_exp2(-3.0f * FX_LOG2_10 * (float)d / (c->decay * c->hf_ratio * fs));
        s->damp[ch][k] = lowpass_coef(g_hf / g, w);
      }
    }
}

/* Adds the reflections and the reverb of the two channels. */
static void rev_process(ds_fx *fx, float *lr, long n) {
  rev_state *s = (rev_state *)fx->state;
  long i;
  int ch, k;
  for (i = 0; i < n; i++) {
    float in = (lr[2 * i] + lr[2 * i + 1]) * 0.5f, early = 0.0f, late;
    s->hf_z = in + (s->hf_z - in) * s->hf_c;
    line_put(&s->pre, s->hf_z);
    for (k = 0; k < REV_TAPS; k++)
      early += tap_gain[k] * line_tap(&s->pre, s->tap[k]);
    early *= s->reflections;
    late = line_tap(&s->pre, s->late) * s->reverb;
    for (ch = 0; ch < 2; ch++) {
      float sum = 0.0f;
      for (k = 0; k < s->combs; k++) {
        float y = line_tap(&s->comb[ch][k], s->comb_delay[ch][k]);
        s->lp[ch][k] = y + (s->lp[ch][k] - y) * s->damp[ch][k];
        line_put(&s->comb[ch][k], late + s->comb_fb[ch][k] * s->lp[ch][k]);
        sum += y;
      }
      for (k = 0; k < 2; k++) {
        fx_line *a = &s->allpass[ch][k];
        float d = line_tap(a, a->len - 1), y = d - s->allpass_g * sum;
        line_put(a, sum + s->allpass_g * y);
        sum = y;
      }
      lr[2 * i + ch] = lr[2 * i + ch] * s->dry + (early + sum) * s->room;
    }
  }
}

/* ---- I3DL2 reverb ---- */

const DSFXI3DL2Reverb ds_fx_presets[DS_FX_PRESETS] = {
    {I3DL2_ENVIRONMENT_PRESET_DEFAULT},         {I3DL2_ENVIRONMENT_PRESET_GENERIC},
    {I3DL2_ENVIRONMENT_PRESET_PADDEDCELL},      {I3DL2_ENVIRONMENT_PRESET_ROOM},
    {I3DL2_ENVIRONMENT_PRESET_BATHROOM},        {I3DL2_ENVIRONMENT_PRESET_LIVINGROOM},
    {I3DL2_ENVIRONMENT_PRESET_STONEROOM},       {I3DL2_ENVIRONMENT_PRESET_AUDITORIUM},
    {I3DL2_ENVIRONMENT_PRESET_CONCERTHALL},     {I3DL2_ENVIRONMENT_PRESET_CAVE},
    {I3DL2_ENVIRONMENT_PRESET_ARENA},           {I3DL2_ENVIRONMENT_PRESET_HANGAR},
    {I3DL2_ENVIRONMENT_PRESET_CARPETEDHALLWAY}, {I3DL2_ENVIRONMENT_PRESET_HALLWAY},
    {I3DL2_ENVIRONMENT_PRESET_STONECORRIDOR},   {I3DL2_ENVIRONMENT_PRESET_ALLEY},
    {I3DL2_ENVIRONMENT_PRESET_FOREST},          {I3DL2_ENVIRONMENT_PRESET_CITY},
    {I3DL2_ENVIRONMENT_PRESET_MOUNTAINS},       {I3DL2_ENVIRONMENT_PRESET_QUARRY},
    {I3DL2_ENVIRONMENT_PRESET_PLAIN},           {I3DL2_ENVIRONMENT_PRESET_PARKINGLOT},
    {I3DL2_ENVIRONMENT_PRESET_SEWERPIPE},       {I3DL2_ENVIRONMENT_PRESET_UNDERWATER},
    {I3DL2_ENVIRONMENT_PRESET_SMALLROOM},       {I3DL2_ENVIRONMENT_PRESET_MEDIUMROOM},
    {I3DL2_ENVIRONMENT_PRESET_LARGEROOM},       {I3DL2_ENVIRONMENT_PRESET_MEDIUMHALL},
    {I3DL2_ENVIRONMENT_PRESET_LARGEHALL},       {I3DL2_ENVIRONMENT_PRESET_PLATE},
};

/* Gives 1 when the I3DL2 parameters are in range. */
static int i3dl2_valid(const void *v) {
  const DSFXI3DL2Reverb *p = (const DSFXI3DL2Reverb *)v;
#define RANGE_OK(x, n) ((x) >= DSFX_I3DL2REVERB_##n##_MIN && (x) <= DSFX_I3DL2REVERB_##n##_MAX)
  return RANGE_OK(p->lRoom, ROOM) && RANGE_OK(p->lRoomHF, ROOMHF) &&
         RANGE_OK(p->flRoomRolloffFactor, ROOMROLLOFFFACTOR) &&
         RANGE_OK(p->flDecayTime, DECAYTIME) && RANGE_OK(p->flDecayHFRatio, DECAYHFRATIO) &&
         RANGE_OK(p->lReflections, REFLECTIONS) &&
         RANGE_OK(p->flReflectionsDelay, REFLECTIONSDELAY) && RANGE_OK(p->lReverb, REVERB) &&
         RANGE_OK(p->flReverbDelay, REVERBDELAY) && RANGE_OK(p->flDiffusion, DIFFUSION) &&
         RANGE_OK(p->flDensity, DENSITY) && RANGE_OK(p->flHFReference, HFREFERENCE);
#undef RANGE_OK
}

/* Calculates the reverb from the I3DL2 parameters. The gains are in
 * mB. The quality sets the comb filters (3 to 6). */
static void i3dl2_update(ds_fx *fx) {
  const DSFXI3DL2Reverb *p = &fx->p.i3dl2;
  rev_config c;
  c.dry = 1.0f;
  c.room = fx_db((float)p->lRoom / 100.0f);
  c.room_hf = fx_db((float)p->lRoomHF / 100.0f);
  c.reflections = fx_db((float)p->lReflections / 100.0f);
  c.refl_delay = p->flReflectionsDelay;
  c.reverb = fx_db((float)p->lReverb / 100.0f);
  c.rev_delay = p->flReverbDelay;
  c.decay = p->flDecayTime;
  c.hf_ratio = p->flDecayHFRatio;
  c.hf_ref = p->flHFReference;
  c.diffusion = p->flDiffusion / 100.0f;
  c.density = p->flDensity / 100.0f;
  c.combs = 3 + (int)fx->quality;
  rev_update(fx, &c);
}

/* ---- Waves reverb ---- */

/* Gives 1 when the Waves reverb parameters are in range. */
static int waves_valid(const void *v) {
  const DSFXWavesReverb *p = (const DSFXWavesReverb *)v;
#define RANGE_OK(x, n) ((x) >= DSFX_WAVESREVERB_##n##_MIN && (x) <= DSFX_WAVESREVERB_##n##_MAX)
  return RANGE_OK(p->fInGain, INGAIN) && RANGE_OK(p->fReverbMix, REVERBMIX) &&
         RANGE_OK(p->fReverbTime, REVERBTIME) && RANGE_OK(p->fHighFreqRTRatio, HIGHFREQRTRATIO);
#undef RANGE_OK
}

/* Calculates the reverb from the Waves parameters: an input gain, a
 * reverb level and a decay time, with no early reflections. */
static void waves_update(ds_fx *fx) {
  const DSFXWavesReverb *p = &fx->p.waves;
  rev_config c;
  c.dry = fx_db(p->fInGain);
  c.room = c.dry;
  c.room_hf = 1.0f;
  c.reflections = 0.0f;
  c.refl_delay = 0.005f;
  c.reverb = fx_db(p->fReverbMix);
  c.rev_delay = 0.01f;
  c.decay = p->fReverbTime / 1000.0f;
  c.hf_ratio = p->fHighFreqRTRatio;
  c.hf_ref = 3000.0f;
  c.diffusion = 1.0f;
  c.density = 1.0f;
  c.combs = 4;
  rev_update(fx, &c);
}

/* ---- The classes ---- */

static const DSFXGargle gargle_defaults = {20, DSFXGARGLE_WAVE_TRIANGLE};
static const DSFXChorus chorus_defaults = {
    50.0f, 10.0f, 25.0f, 1.1f, DSFXCHORUS_WAVE_SIN, 16.0f, DSFXCHORUS_PHASE_90};
static const DSFXFlanger flanger_defaults = {
    50.0f, 100.0f, -50.0f, 0.25f, DSFXFLANGER_WAVE_SIN, 2.0f, DSFXFLANGER_PHASE_ZERO};
static const DSFXEcho echo_defaults = {50.0f, 50.0f, 500.0f, 500.0f, 0};
static const DSFXDistortion distortion_defaults = {-18.0f, 15.0f, 2400.0f, 2400.0f, 8000.0f};
static const DSFXCompressor compressor_defaults = {0.0f, 10.0f, 200.0f, -20.0f, 3.0f, 4.0f};
static const DSFXParamEq parameq_defaults = {8000.0f, 12.0f, 0.0f};
static const DSFXWavesReverb waves_defaults = {
    DSFX_WAVESREVERB_INGAIN_DEFAULT, DSFX_WAVESREVERB_REVERBMIX_DEFAULT,
    DSFX_WAVESREVERB_REVERBTIME_DEFAULT, DSFX_WAVESREVERB_HIGHFREQRTRATIO_DEFAULT};

/* Makes a class from its parts. */
#define FX_CLASS(var, cls, iface, P, defaults, valid, start, update, process)                       \
  const ds_fx_class var = {&cls,  &IID_IDirectSoundFX##iface, &ds_fx_##iface##_vtbl, sizeof(P),   \
                           &defaults, valid, start, update, process}

FX_CLASS(ds_fx_gargle, GUID_DSFX_STANDARD_GARGLE, Gargle, DSFXGargle, gargle_defaults,
         gargle_valid, gargle_start, gargle_update, gargle_process);
FX_CLASS(ds_fx_chorus, GUID_DSFX_STANDARD_CHORUS, Chorus, DSFXChorus, chorus_defaults,
         chorus_valid, mod_start, mod_update, mod_process);
FX_CLASS(ds_fx_flanger, GUID_DSFX_STANDARD_FLANGER, Flanger, DSFXFlanger, flanger_defaults,
         flanger_valid, mod_start, mod_update, mod_process);
FX_CLASS(ds_fx_echo, GUID_DSFX_STANDARD_ECHO, Echo, DSFXEcho, echo_defaults, echo_valid,
         echo_start, echo_update, echo_process);
FX_CLASS(ds_fx_distortion, GUID_DSFX_STANDARD_DISTORTION, Distortion, DSFXDistortion,
         distortion_defaults, distortion_valid, distortion_start, distortion_update,
         distortion_process);
FX_CLASS(ds_fx_compressor, GUID_DSFX_STANDARD_COMPRESSOR, Compressor, DSFXCompressor,
         compressor_defaults, compressor_valid, compressor_start, compressor_update,
         compressor_process);
FX_CLASS(ds_fx_parameq, GUID_DSFX_STANDARD_PARAMEQ, ParamEq, DSFXParamEq, parameq_defaults,
         parameq_valid, parameq_start, parameq_update, parameq_process);
FX_CLASS(ds_fx_i3dl2, GUID_DSFX_STANDARD_I3DL2REVERB, I3DL2Reverb, DSFXI3DL2Reverb,
         ds_fx_presets[0], i3dl2_valid, rev_start, i3dl2_update, rev_process);
FX_CLASS(ds_fx_waves, GUID_DSFX_WAVES_REVERB, WavesReverb, DSFXWavesReverb, waves_defaults,
         waves_valid, rev_start, waves_update, rev_process);
