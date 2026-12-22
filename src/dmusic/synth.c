/* synth.c - the software synthesizer of DirectMusic.
 *
 * The synthesizer plays the instruments of DLS level 1 and a subset of
 * DLS level 2 on 16 MIDI channels for each channel group. A voice reads
 * a wave with linear interpolation. It has a volume envelope, a pitch
 * envelope, an LFO and a vibrato LFO. Each control block of DM_BLOCK
 * frames calculates the pitch and the gains of each voice again; the
 * gains change linearly in the block.
 *
 * All the arithmetic is integer arithmetic. The gains are Q15 numbers
 * (32767 is 1.0); the envelope levels are Q24 numbers.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

#define LEVEL_ONE (1L << 24) /* an envelope level of 1.0 */
#define MIN_RELEASE 64       /* frames: the shortest release (no click) */

/* ---- Numbers ---- */

unsigned long dm_scale_cents(unsigned long v, long cents) {
  long oct, rem;
  unsigned long long r;
  if (cents > 24000)
    cents = 24000;
  if (cents < -24000)
    return 0;
  oct = cents >= 0 ? cents / 1200 : -((-cents + 1199) / 1200);
  rem = cents - oct * 1200; /* 0 to 1199 */
  r = ((unsigned long long)v * dm_pow2_semi[rem / 100]) >> 30;
  r = (r * dm_pow2_cent[rem % 100]) >> 30;
  if (oct >= 0) {
    if (oct >= 32 || r > (0xFFFFFFFFULL >> oct))
      return 0xFFFFFFFFUL;
    r <<= oct;
  } else {
    r = -oct >= 63 ? 0 : r >> -oct;
  }
  return (unsigned long)r;
}

long dm_cb_gain(long cb) {
  long e;
  if (cb <= 0)
    return 32767;
  /* 60.206 cB is a factor of 2: the exponent of 2 in 1/64 steps. */
  e = (cb * 6400L + 3010L) / 6021L;
  if ((e >> 6) >= 15)
    return 0;
  return (long)dm_pow2_gain[e & 63] >> (e >> 6);
}

/* Gives the frames of a time in time cents. */
static long tc_frames(const dm_synth *s, long tc) {
  if (tc <= -20000)
    return 0;
  return (long)dm_scale_cents((unsigned long)s->rate, tc);
}

/* Gives the LFO increment (Q32 phase for each frame) of a frequency in
 * absolute pitch cents. 8.1758 Hz is 0 cents. */
static DWORD lfo_inc(const dm_synth *s, long pc) {
  unsigned long long hz = dm_scale_cents(535809UL, pc); /* Q16 Hz */
  return (DWORD)((hz << 16) / (unsigned long)s->rate);
}

/* Gives the value of a triangle LFO (-32768 to 32767) at a phase. */
static long tri(DWORD phase) {
  long x = (long)((phase >> 16) & 0xFFFF);
  return x < 32768 ? x * 2 - 32768 : (65535 - x) * 2 - 32768;
}

/* ---- Articulations and instruments ---- */

void dm_art_default(dm_art *a) {
  memset(a, 0, sizeof(*a));
  a->eg1.delay = a->eg1.attack = a->eg1.hold = a->eg1.decay = a->eg1.release = DM_TC_ZERO;
  a->eg1.sustain = 1000;
  a->eg2 = a->eg1;
  a->eg2.sustain = 1000;
  a->lfo_freq = a->vib_freq = -851;    /* 5 Hz */
  a->lfo_delay = a->vib_delay = -7973; /* 10 ms */
  a->key2pitch = 100;
  a->vel2att = 960;
}

void dm_inst_free(dm_inst *inst) {
  int i;
  if (!inst)
    return;
  /* The waves of a built-in instrument belong to it. Two regions can
   * use the same wave: free each wave one time. */
  for (i = 0; i < inst->nregions; i++) {
    dm_wave *w = inst->regions[i].wave;
    int j;
    if (!w)
      continue;
    for (j = i + 1; j < inst->nregions; j++)
      if (inst->regions[j].wave == w)
        inst->regions[j].wave = NULL;
    free(w->pcm);
    free(w);
  }
  free(inst->regions);
  free(inst->arts);
  free(inst);
}

/* ---- Channels ---- */

/* Sets the controllers of a channel to their defaults. all sets the
 * program, the volume and the pan too. */
static void chan_reset(dm_channel *c, int index, int all) {
  c->mod = 0;
  c->expression = 127;
  c->sustain = 0;
  c->pressure = 0;
  c->bend = 0;
  c->rpn = -1;
  c->rpn_msb = c->rpn_lsb = 127;
  if (!all)
    return;
  c->bank_msb = c->bank_lsb = c->program = 0;
  c->volume = 100;
  c->pan = 64;
  c->bend_range = 200;
  c->tuning = 0;
  c->data_msb = 0;
  c->drums = (index & 15) == 9;
  c->priority = DAUD_STANDARD_VOICE_PRIORITY +
                ((index & 15) == 9 ? DAUD_CHAN10_VOICE_PRIORITY_OFFSET : 15 - (index & 15));
}

/* ---- The synthesizer ---- */

dm_synth *dm_synth_new(long rate, int voices, int groups) {
  dm_synth *s = (dm_synth *)calloc(1, sizeof(*s));
  if (!s)
    return NULL;
  if (voices < 1)
    voices = 1;
  if (voices > DM_MAX_VOICES)
    voices = DM_MAX_VOICES;
  s->rate = rate;
  s->nvoices = voices;
  s->master = 32768;
  s->voices = (dm_voice *)calloc((size_t)voices, sizeof(dm_voice));
  s->acc = (long *)malloc(sizeof(long) * 2 * DM_BLOCK);
  if (!s->voices || !s->acc || !dm_synth_set_groups(s, groups)) {
    dm_synth_free(s);
    return NULL;
  }
  return s;
}

void dm_synth_set_volume(dm_synth *s, long mb) {
  if (mb > 600)
    mb = 600;
  /* Twice the gain of 6 dB less: 0 dB is 32768 and 6 dB is 65534. */
  s->master = 2L * dm_cb_gain(60 - mb / 10);
}

void dm_synth_free(dm_synth *s) {
  int i;
  if (!s)
    return;
  while (s->insts) {
    dm_inst *n = s->insts->next;
    dm_inst_free(s->insts);
    s->insts = n;
  }
  while (s->waves) {
    dm_wave *n = s->waves->next;
    free(s->waves->pcm);
    free(s->waves);
    s->waves = n;
  }
  for (i = 0; i < 129; i++)
    dm_inst_free(s->builtin[i]);
  free(s->voices);
  free(s->chans);
  free(s->acc);
  free(s);
}

int dm_synth_set_groups(dm_synth *s, int groups) {
  dm_channel *c;
  int i;
  if (groups < 1)
    groups = 1;
  if (groups > DM_MAX_GROUPS)
    groups = DM_MAX_GROUPS;
  if (groups == s->ngroups)
    return 1;
  c = (dm_channel *)realloc(s->chans, sizeof(dm_channel) * 16 * (size_t)groups);
  if (!c)
    return 0;
  for (i = s->ngroups * 16; i < groups * 16; i++)
    chan_reset(&c[i], i, 1);
  /* Stop the voices of the channel groups that go away. */
  for (i = 0; i < s->nvoices; i++)
    if (s->voices[i].on && s->voices[i].group >= groups)
      s->voices[i].on = 0;
  s->chans = c;
  s->ngroups = groups;
  return 1;
}

int dm_synth_active(const dm_synth *s) {
  int i, n = 0;
  for (i = 0; i < s->nvoices; i++)
    n += s->voices[i].on;
  return n;
}

dm_wave *dm_synth_wave(dm_synth *s, DWORD id) {
  dm_wave *w;
  for (w = s->waves; w; w = w->next)
    if (w->id == id)
      return w;
  return NULL;
}

void dm_voice_stop(dm_voice *v) {
  if (!v->on)
    return;
  v->on = 0;
  if (v->wave)
    v->wave->users--;
  if (v->inst)
    v->inst->users--;
}

void dm_synth_reset(dm_synth *s) {
  int i;
  for (i = 0; i < s->nvoices; i++)
    dm_voice_stop(&s->voices[i]);
  for (i = 0; i < s->ngroups * 16; i++)
    chan_reset(&s->chans[i], i, 1);
}

/* Gives the instrument of a patch: a downloaded one, or NULL. */
static dm_inst *find_patch(dm_synth *s, DWORD patch) {
  dm_inst *i;
  for (i = s->insts; i; i = i->next)
    if (i->patch == patch)
      return i;
  return NULL;
}

/* Gives the instrument of a channel. It tries the bank, then bank 0,
 * then the built-in set. */
static dm_inst *chan_inst(dm_synth *s, const dm_channel *c) {
  DWORD drums = c->drums ? F_INSTRUMENT_DRUMS : 0;
  DWORD bank = ((DWORD)c->bank_msb << 16) | ((DWORD)c->bank_lsb << 8);
  int b = c->drums ? 128 : c->program;
  dm_inst *i = find_patch(s, drums | bank | c->program);
  if (!i && bank)
    i = find_patch(s, drums | c->program);
  if (!i && drums && c->program)
    i = find_patch(s, drums);
  if (i)
    return i;
  if (!s->builtin[b])
    s->builtin[b] = dm_gm_build(b);
  return s->builtin[b];
}

/* Starts the release of an envelope. */
static void eg_release(dm_egstate *e, int volume) {
  if (e->state == DM_EG_OFF || e->state == DM_EG_RELEASE)
    return;
  if (volume && (e->state == DM_EG_ATTACK || e->state == DM_EG_DELAY)) {
    /* The attack level is an amplitude; the release level is in dB.
     * Find the level that has the same gain. */
    long amp = e->state == DM_EG_DELAY ? 0 : e->level >> 9, lo = 0, hi = 960;
    while (lo < hi) {
      long mid = (lo + hi) / 2;
      if (dm_cb_gain(mid) > amp)
        lo = mid + 1;
      else
        hi = mid;
    }
    e->level = LEVEL_ONE - (long)(((long long)lo << 24) / 960);
  }
  e->state = DM_EG_RELEASE;
}

/* Starts the release of a voice. */
static void voice_release(dm_voice *v) {
  v->released = 1;
  v->sustained = 0;
  eg_release(&v->eg1, 1);
  eg_release(&v->eg2, 0);
}

/* Sets up an envelope for a note. */
static void eg_start(const dm_synth *s, dm_egstate *e, const dm_eg *p, int key, int vel,
                     int volume) {
  long attack = p->attack == DM_TC_ZERO ? 0 : tc_frames(s, p->attack + p->vel2attack * vel / 128);
  long decay = p->decay == DM_TC_ZERO ? 0 : tc_frames(s, p->decay + p->key2decay * key / 128);
  long release = tc_frames(s, p->release);
  long sus = p->sustain < 0 ? 0 : p->sustain > 1000 ? 1000 : p->sustain;
  if (volume && release < MIN_RELEASE)
    release = MIN_RELEASE;
  e->state = DM_EG_DELAY;
  e->level = 0;
  e->left = tc_frames(s, p->delay);
  e->attack_step = attack > 0 ? LEVEL_ONE / attack : LEVEL_ONE;
  e->hold = tc_frames(s, p->hold);
  e->decay_step = decay > 0 ? LEVEL_ONE / decay : LEVEL_ONE;
  e->sustain = (long)(((long long)sus << 24) / 1000);
  e->release_step = release > 0 ? LEVEL_ONE / release : LEVEL_ONE;
  if (e->attack_step < 1)
    e->attack_step = 1;
  if (e->decay_step < 1)
    e->decay_step = 1;
  if (e->release_step < 1)
    e->release_step = 1;
  /* With no delay and no attack, the note starts at the full level. */
  if (!e->left && e->attack_step >= LEVEL_ONE) {
    e->state = DM_EG_HOLD;
    e->level = LEVEL_ONE;
    e->left = e->hold;
  }
}

/* Moves an envelope n frames forward. */
static void eg_step(dm_egstate *e, long n) {
  while (n > 0) {
    switch (e->state) {
    case DM_EG_DELAY:
      if (e->left > n) {
        e->left -= n;
        return;
      }
      n -= e->left;
      e->state = DM_EG_ATTACK;
      break;
    case DM_EG_ATTACK:
      e->level += e->attack_step * n;
      if (e->level < LEVEL_ONE)
        return;
      n = (e->level - LEVEL_ONE) / e->attack_step;
      e->level = LEVEL_ONE;
      e->left = e->hold;
      e->state = DM_EG_HOLD;
      break;
    case DM_EG_HOLD:
      if (e->left > n) {
        e->left -= n;
        return;
      }
      n -= e->left;
      e->state = DM_EG_DECAY;
      break;
    case DM_EG_DECAY:
      e->level -= e->decay_step * n;
      if (e->level > e->sustain)
        return;
      e->level = e->sustain;
      e->state = DM_EG_SUSTAIN;
      return;
    case DM_EG_RELEASE:
      e->level -= e->release_step * n;
      if (e->level > 0)
        return;
      e->level = 0;
      e->state = DM_EG_OFF;
      return;
    default:
      return;
    }
  }
}

/* Gives the gain in Q15 of a volume envelope, and its attenuation in
 * cB when it is not in the attack. */
static long eg_gain(const dm_egstate *e, long *att) {
  *att = 0;
  if (e->state == DM_EG_DELAY)
    return 0;
  if (e->state == DM_EG_ATTACK)
    return e->level >> 9;
  /* The envelope is linear in dB: 0 is -96 dB. */
  *att = (((LEVEL_ONE - e->level) >> 8) * 960L) >> 16;
  return 32767;
}

/* ---- Notes ---- */

/* Finds a voice for a new note: a free one, else the one with the
 * lowest priority that is released and quiet, else the oldest. */
static dm_voice *voice_alloc(dm_synth *s, DWORD priority) {
  dm_voice *best = NULL;
  int i;
  for (i = 0; i < s->nvoices; i++) {
    dm_voice *v = &s->voices[i];
    if (!v->on)
      return v;
  }
  for (i = 0; i < s->nvoices; i++) {
    dm_voice *v = &s->voices[i];
    DWORD p = s->chans[v->group * 16 + v->chan].priority;
    if (p > priority)
      continue;
    if (!best || (v->released && !best->released) ||
        (v->released == best->released && v->age < best->age))
      best = v;
  }
  if (best) {
    dm_voice_stop(best);
    s->lost++;
  }
  return best;
}

/* Starts the voice of one region. */
static void voice_start(dm_synth *s, dm_inst *inst, const dm_region *r, int group, int chan,
                        int key, int vel) {
  dm_channel *c = &s->chans[group * 16 + chan];
  dm_wave *w = r->wave ? r->wave : dm_synth_wave(s, r->wave_id);
  const dm_art *a = r->art;
  dm_voice *v;
  int i;
  if (!w || !w->len || !a)
    return;
  /* A key group (exclusive class) stops the other notes of the group;
   * the same note stops itself unless the region allows more. */
  for (i = 0; i < s->nvoices; i++) {
    dm_voice *o = &s->voices[i];
    if (!o->on || o->group != group || o->chan != chan)
      continue;
    if (r->key_group && o->rgn && o->rgn->key_group == r->key_group && o->inst == inst)
      voice_release(o), o->eg1.release_step = LEVEL_ONE / MIN_RELEASE;
    else if (o->key == key && !o->released && o->rgn == r &&
             !(r->options & F_RGN_OPTION_SELFNONEXCLUSIVE))
      voice_release(o);
  }
  v = voice_alloc(s, c->priority);
  if (!v)
    return;
  memset(v, 0, sizeof(*v));
  v->on = 1;
  v->group = group;
  v->chan = chan;
  v->key = key;
  v->vel = vel;
  v->age = ++s->clock;
  v->rgn = r;
  v->art = a;
  v->inst = inst;
  v->wave = w;
  inst->users++;
  w->users++;
  v->base_cents = (long)(key - r->unity) * a->key2pitch + r->fine;
  v->base_att = r->att + (long)dm_curve_cb[vel] * a->vel2att / 960;
  v->step = (unsigned long)(((unsigned long long)w->rate << 16) / (unsigned long)s->rate);
  eg_start(s, &v->eg1, &a->eg1, key, vel, 1);
  eg_start(s, &v->eg2, &a->eg2, key, vel, 0);
  v->lfo_phase = v->vib_phase = 0x40000000UL;
  v->lfo_inc = lfo_inc(s, a->lfo_freq);
  v->vib_inc = lfo_inc(s, a->vib_freq);
  v->lfo_wait = tc_frames(s, a->lfo_delay);
  v->vib_wait = tc_frames(s, a->vib_delay);
}

/* Plays a note on. */
static void note_on(dm_synth *s, int group, int chan, int key, int vel) {
  dm_channel *c = &s->chans[group * 16 + chan];
  dm_inst *inst = chan_inst(s, c);
  int i;
  if (!inst)
    return;
  for (i = 0; i < inst->nregions; i++) {
    const dm_region *r = &inst->regions[i];
    if (key >= r->key_lo && key <= r->key_hi && vel >= r->vel_lo && vel <= r->vel_hi)
      voice_start(s, inst, r, group, chan, key, vel);
  }
}

/* Plays a note off. */
static void note_off(dm_synth *s, int group, int chan, int key) {
  dm_channel *c = &s->chans[group * 16 + chan];
  int i;
  for (i = 0; i < s->nvoices; i++) {
    dm_voice *v = &s->voices[i];
    if (!v->on || v->released || v->group != group || v->chan != chan || v->key != key)
      continue;
    if (c->sustain)
      v->sustained = 1;
    else
      voice_release(v);
  }
}

/* Releases (or, with cut, stops) all the voices of a channel. */
static void chan_off(dm_synth *s, int group, int chan, int cut) {
  dm_channel *c = &s->chans[group * 16 + chan];
  int i;
  for (i = 0; i < s->nvoices; i++) {
    dm_voice *v = &s->voices[i];
    if (!v->on || v->group != group || v->chan != chan)
      continue;
    if (cut)
      dm_voice_stop(v);
    else if (c->sustain)
      v->sustained = 1;
    else
      voice_release(v);
  }
}

/* Applies the data entry of the selected RPN. */
static void rpn_data(dm_channel *c, int lsb, int value) {
  if (c->rpn_msb != 0)
    return;
  if (!lsb)
    c->data_msb = (BYTE)value;
  switch (c->rpn_lsb) {
  case 0: /* the pitch bend range: semitones and cents */
    if (lsb)
      c->bend_range = c->bend_range / 100 * 100 + value;
    else
      c->bend_range = value * 100L;
    break;
  case 1: /* the fine tuning: 8192 is 0, 100 cents up and down */
  case 2: /* the coarse tuning: 64 is 0, in semitones */
    break;
  default:
    return;
  }
  if (c->rpn_lsb == 1)
    c->tuning = c->tuning - c->tuning % 100 +
                ((((long)c->data_msb << 7) | (lsb ? value : 0)) - 8192) * 100L / 8192;
  else if (c->rpn_lsb == 2 && !lsb)
    c->tuning = c->tuning % 100 + ((long)value - 64) * 100L;
}

/* Plays a control change. */
static void control(dm_synth *s, int group, int chan, int cc, int value) {
  dm_channel *c = &s->chans[group * 16 + chan];
  int i;
  switch (cc) {
  case 0:
    c->bank_msb = (BYTE)value;
    break;
  case 32:
    c->bank_lsb = (BYTE)value;
    break;
  case 1:
    c->mod = (BYTE)value;
    break;
  case 7:
    c->volume = (BYTE)value;
    break;
  case 10:
    c->pan = (BYTE)value;
    break;
  case 11:
    c->expression = (BYTE)value;
    break;
  case 64:
    c->sustain = value >= 64;
    if (!c->sustain)
      for (i = 0; i < s->nvoices; i++) {
        dm_voice *v = &s->voices[i];
        if (v->on && v->sustained && v->group == group && v->chan == chan)
          voice_release(v);
      }
    break;
  case 6:
  case 38:
    if (c->rpn >= 0)
      rpn_data(c, cc == 38, value);
    break;
  case 100:
    c->rpn_lsb = (BYTE)value;
    c->rpn = 0;
    break;
  case 101:
    c->rpn_msb = (BYTE)value;
    c->rpn = 0;
    break;
  case 98:
  case 99:
    c->rpn = -1; /* NRPN: not used */
    break;
  case 120:
    chan_off(s, group, chan, 1);
    break;
  case 121:
    chan_reset(c, chan, 0);
    break;
  case 123:
  case 124:
  case 125:
  case 126:
  case 127:
    chan_off(s, group, chan, 0);
    break;
  default:
    break;
  }
}

/* Gives 1 when a system exclusive message is a GM or GS reset. */
static int is_reset(const BYTE *m, DWORD len) {
  static const BYTE gm[] = {0xF0, 0x7E, 0x7F, 0x09, 0x01, 0xF7};
  static const BYTE gs[] = {0xF0, 0x41, 0x10, 0x42, 0x12, 0x40, 0x00, 0x7F, 0x00, 0x41, 0xF7};
  return (len == sizeof(gm) && !memcmp(m, gm, len)) || (len == sizeof(gs) && !memcmp(m, gs, len));
}

void dm_synth_midi(dm_synth *s, int group, const BYTE *msg, DWORD len) {
  int status, chan, d1, d2;
  if (!len || group < 1 || group > s->ngroups)
    return;
  group--;
  status = msg[0];
  if (status == 0xF0) {
    if (is_reset(msg, len))
      dm_synth_reset(s);
    return;
  }
  if (status < 0x80 || status >= 0xF0)
    return;
  chan = status & 15;
  d1 = len > 1 ? msg[1] & 127 : 0;
  d2 = len > 2 ? msg[2] & 127 : 0;
  switch (status & 0xF0) {
  case 0x80:
    note_off(s, group, chan, d1);
    break;
  case 0x90:
    if (d2)
      note_on(s, group, chan, d1, d2);
    else
      note_off(s, group, chan, d1);
    break;
  case 0xB0:
    control(s, group, chan, d1, d2);
    break;
  case 0xC0:
    s->chans[group * 16 + chan].program = (BYTE)d1;
    break;
  case 0xD0:
    s->chans[group * 16 + chan].pressure = (BYTE)d1;
    break;
  case 0xE0:
    s->chans[group * 16 + chan].bend = ((d2 << 7) | d1) - 8192;
    break;
  default:
    break;
  }
}

/* ---- Rendering ---- */

/* Calculates the step and the gains of a voice for the next block, and
 * moves its envelopes and LFOs forward. Gives 0 when the voice ends. */
static int voice_control(dm_synth *s, dm_voice *v, long *gl, long *gr) {
  const dm_channel *c = &s->chans[v->group * 16 + v->chan];
  const dm_art *a = v->art;
  long lfo = 0, vib = 0, cents, att, eg_att, gain, pan;
  eg_step(&v->eg1, DM_BLOCK);
  eg_step(&v->eg2, DM_BLOCK);
  if (v->eg1.state == DM_EG_OFF)
    return 0;
  if (v->lfo_wait > 0)
    v->lfo_wait -= DM_BLOCK;
  else {
    lfo = tri(v->lfo_phase);
    v->lfo_phase += v->lfo_inc * (DWORD)DM_BLOCK;
  }
  if (v->vib_wait > 0)
    v->vib_wait -= DM_BLOCK;
  else {
    vib = tri(v->vib_phase);
    v->vib_phase += v->vib_inc * (DWORD)DM_BLOCK;
  }
  cents = v->base_cents + c->tuning + (long)c->bend * c->bend_range / 8192 +
          (long)(((long long)v->eg2.level * a->eg2.range) >> 24) +
          lfo * (a->lfo_pitch + a->mw_pitch * c->mod / 128) / 32768 +
          vib * (a->vib_pitch + a->mw_vib * c->mod / 128) / 32768 +
          a->press_pitch * c->pressure / 128;
  v->step = dm_scale_cents(
      (unsigned long)(((unsigned long long)v->wave->rate << 16) / (unsigned long)s->rate), cents);
  gain = eg_gain(&v->eg1, &eg_att);
  att = v->base_att + dm_curve_cb[c->volume] + dm_curve_cb[c->expression] + eg_att +
        lfo * (a->lfo_att + a->mw_att * c->mod / 128) / 32768 + a->press_att * c->pressure / 128;
  if (att >= 960)
    gain = 0;
  else
    gain = gain * dm_cb_gain(att) >> 15;
  gain = gain * s->master >> 15;
  pan = ((long)c->pan - 64) * 500 / 64 + a->pan;
  if (pan < -500)
    pan = -500;
  if (pan > 500)
    pan = 500;
  pan = (pan + 500) * 128 / 1000;
  *gl = gain * dm_pan_gain[pan] >> 15;
  *gr = gain * dm_pan_gain[128 - pan] >> 15;
  return 1;
}

/* Mixes n frames of a voice into acc. The gains go from the last gains
 * to gl and gr. Gives 0 when the wave ends. */
static int voice_mix(dm_voice *v, long *acc, long n, long gl, long gr) {
  const dm_region *r = v->rgn;
  const short *pcm = v->wave->pcm;
  unsigned long len = v->wave->len, pos = v->pos, step = v->step;
  unsigned long frac = v->frac, si = step >> 16, sf = step & 0xFFFF;
  /* The wave loops while the loop is a forward loop, or a release loop
   * of a note that is not released. */
  int loop = (r->looped == 1 || (r->looped == 2 && !v->released)) && r->loop_len &&
             r->loop_start + r->loop_len <= len;
  unsigned long lend = loop ? r->loop_start + r->loop_len : len;
  long l = v->gl, rr = v->gr, dl = (gl - v->gl) / n, dr = (gr - v->gr) / n;
  long i;
  for (i = 0; i < n; i++) {
    long a = pcm[pos], b, x;
    unsigned long nx = pos + 1;
    if (nx >= lend)
      nx = loop ? r->loop_start : pos;
    b = pcm[nx];
    x = a + (((b - a) * (long)frac) >> 16);
    acc[2 * i] += (x * l) >> 15;
    acc[2 * i + 1] += (x * rr) >> 15;
    l += dl;
    rr += dr;
    frac += sf;
    pos += si + (frac >> 16);
    frac &= 0xFFFF;
    while (pos >= lend) {
      if (!loop) {
        v->pos = pos;
        return 0;
      }
      pos -= r->loop_len;
    }
  }
  v->pos = pos;
  v->frac = (unsigned short)frac;
  v->gl = gl;
  v->gr = gr;
  return 1;
}

void dm_synth_render(dm_synth *s, short *out, long frames) {
  long *acc = s->acc, peak = 0;
  while (frames > 0) {
    long n = frames > DM_BLOCK ? DM_BLOCK : frames, i;
    memset(acc, 0, sizeof(long) * 2 * (size_t)n);
    for (i = 0; i < s->nvoices; i++) {
      dm_voice *v = &s->voices[i];
      long gl, gr;
      if (!v->on)
        continue;
      if (!voice_control(s, v, &gl, &gr) || !voice_mix(v, acc, n, gl, gr))
        dm_voice_stop(v);
    }
    /* Half gain leaves room for a few loud voices. */
    for (i = 0; i < 2 * n; i++) {
      long x = acc[i] >> 1;
      if (x > 32767)
        x = 32767;
      if (x < -32768)
        x = -32768;
      if (x > peak)
        peak = x;
      else if (-x > peak)
        peak = -x;
      out[i] = (short)x;
    }
    out += 2 * n;
    frames -= n;
  }
  s->peak = peak > 32767 ? 32767 : peak;
}
