/* dls.c - the downloads of the software synthesizer.
 *
 * A download is a DMUS_DOWNLOADINFO structure, an offset table and the
 * parts that the table refers to. The synthesizer reads instruments of
 * DLS level 1 (DMUS_DOWNLOADINFO_INSTRUMENT) and level 2
 * (DMUS_DOWNLOADINFO_INSTRUMENT2), and PCM waves
 * (DMUS_DOWNLOADINFO_WAVE). It copies what it needs: the program can
 * free the download after the call.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

/* A download that is being read. */
typedef struct dl_reader {
  const BYTE *base;
  DWORD size;
  DWORD nparts;
  const ULONG *table;
} dl_reader;

/* Gives the part with index i, when it has at least n bytes, or NULL.
 * Index 0 of a link means no part, but index 0 of the table is the
 * first part: first allows 0. */
static const void *part(const dl_reader *r, ULONG i, DWORD n) {
  ULONG off;
  if (i >= r->nparts)
    return NULL;
  off = r->table[i];
  if (off > r->size || r->size - off < n)
    return NULL;
  return r->base + off;
}

/* Gives a DLS value in its units (the value divided by 65536). */
static long units(LONG v) { return v == (LONG)0x80000000UL ? DM_TC_ZERO : (long)(v / 65536); }

/* Reads a DLS level 1 articulation (DMUS_ARTICPARAMS). */
static void art1(dm_art *a, const DMUS_ARTICPARAMS *p) {
  dm_art_default(a);
  a->lfo_freq = units(p->LFO.pcFrequency);
  a->lfo_delay = units(p->LFO.tcDelay);
  a->lfo_att = -units(p->LFO.gcVolumeScale);
  a->lfo_pitch = units(p->LFO.pcPitchScale);
  a->mw_att = -units(p->LFO.gcMWToVolume);
  a->mw_pitch = units(p->LFO.pcMWToPitch);
  a->eg1.attack = units(p->VolEG.tcAttack);
  a->eg1.decay = units(p->VolEG.tcDecay);
  a->eg1.sustain = units(p->VolEG.ptSustain);
  a->eg1.release = units(p->VolEG.tcRelease);
  a->eg1.vel2attack = units(p->VolEG.tcVel2Attack);
  a->eg1.key2decay = units(p->VolEG.tcKey2Decay);
  a->eg2.attack = units(p->PitchEG.tcAttack);
  a->eg2.decay = units(p->PitchEG.tcDecay);
  a->eg2.sustain = units(p->PitchEG.ptSustain);
  a->eg2.release = units(p->PitchEG.tcRelease);
  a->eg2.vel2attack = units(p->PitchEG.tcVel2Attack);
  a->eg2.key2decay = units(p->PitchEG.tcKey2Decay);
  a->eg2.range = units(p->PitchEG.pcRange);
  a->pan = units(p->Misc.ptDefaultPan);
}

/* Gives the envelope of a destination in the EG1 (0x2xx) or EG2 (0x3xx)
 * ranges, and the time or the level of the envelope that it sets. */
static long *eg_field(dm_art *a, USHORT dst) {
  dm_eg *e = (dst >> 8) == 2 ? &a->eg1 : (dst >> 8) == 3 ? &a->eg2 : NULL;
  if (!e)
    return NULL;
  switch (dst) {
  case CONN_DST_EG1_ATTACKTIME:
  case CONN_DST_EG2_ATTACKTIME:
    return &e->attack;
  case CONN_DST_EG1_DECAYTIME:
  case CONN_DST_EG2_DECAYTIME:
    return &e->decay;
  case CONN_DST_EG1_RELEASETIME:
  case CONN_DST_EG2_RELEASETIME:
    return &e->release;
  case CONN_DST_EG1_SUSTAINLEVEL:
  case CONN_DST_EG2_SUSTAINLEVEL:
    return &e->sustain;
  case CONN_DST_EG1_DELAYTIME:
  case CONN_DST_EG2_DELAYTIME:
    return &e->delay;
  case CONN_DST_EG1_HOLDTIME:
  case CONN_DST_EG2_HOLDTIME:
    return &e->hold;
  default:
    return NULL;
  }
}

/* Applies one connection of DLS level 2. The synthesizer ignores the
 * connections that it does not know (filter, reverb, chorus, and
 * others). */
static void connection(dm_art *a, long *fine, long *att, const CONNECTION *c) {
  long v = units(c->lScale);
  long *f;
  USHORT src = c->usSource, ctl = c->usControl, dst = c->usDestination;
  if (src == CONN_SRC_NONE && ctl == CONN_SRC_NONE) {
    if ((f = eg_field(a, dst)) != NULL)
      *f = v;
    else if (dst == CONN_DST_LFO_FREQUENCY)
      a->lfo_freq = v;
    else if (dst == CONN_DST_LFO_STARTDELAY)
      a->lfo_delay = v;
    else if (dst == CONN_DST_VIB_FREQUENCY)
      a->vib_freq = v;
    else if (dst == CONN_DST_VIB_STARTDELAY)
      a->vib_delay = v;
    else if (dst == CONN_DST_PAN)
      a->pan = v;
    else if (dst == CONN_DST_ATTENUATION)
      *att -= v; /* a gain */
    else if (dst == CONN_DST_PITCH)
      *fine += v;
    return;
  }
  if (src == CONN_SRC_LFO && (dst == CONN_DST_ATTENUATION || dst == CONN_DST_PITCH)) {
    if (ctl == CONN_SRC_NONE && dst == CONN_DST_ATTENUATION)
      a->lfo_att = -v;
    else if (ctl == CONN_SRC_NONE)
      a->lfo_pitch = v;
    else if (ctl == CONN_SRC_CC1 && dst == CONN_DST_ATTENUATION)
      a->mw_att = -v;
    else if (ctl == CONN_SRC_CC1)
      a->mw_pitch = v;
  } else if (src == CONN_SRC_VIBRATO && dst == CONN_DST_PITCH) {
    if (ctl == CONN_SRC_NONE)
      a->vib_pitch = v;
    else if (ctl == CONN_SRC_CC1)
      a->mw_vib = v;
  } else if (src == CONN_SRC_KEYONVELOCITY && ctl == CONN_SRC_NONE) {
    if (dst == CONN_DST_ATTENUATION)
      a->vel2att = -v;
    else if (dst == CONN_DST_EG1_ATTACKTIME)
      a->eg1.vel2attack = v;
    else if (dst == CONN_DST_EG2_ATTACKTIME)
      a->eg2.vel2attack = v;
  } else if (src == CONN_SRC_KEYNUMBER && ctl == CONN_SRC_NONE) {
    if (dst == CONN_DST_EG1_DECAYTIME)
      a->eg1.key2decay = v;
    else if (dst == CONN_DST_EG2_DECAYTIME)
      a->eg2.key2decay = v;
    else if (dst == CONN_DST_PITCH)
      a->key2pitch = v / 128;
  } else if (src == CONN_SRC_EG2 && ctl == CONN_SRC_NONE && dst == CONN_DST_PITCH) {
    a->eg2.range = v;
  } else if (src == CONN_SRC_CHANNELPRESSURE && ctl == CONN_SRC_NONE) {
    if (dst == CONN_DST_PITCH)
      a->press_pitch = v;
    else if (dst == CONN_DST_ATTENUATION)
      a->press_att = -v;
  }
}

/* Reads the articulation at index i of a download into a. Gives 0 when
 * the download is not valid. */
static int read_art(const dl_reader *r, int dls2, ULONG i, dm_art *a, long *fine, long *att) {
  int guard = 0;
  dm_art_default(a);
  if (!dls2) {
    const DMUS_ARTICULATION *h = (const DMUS_ARTICULATION *)part(r, i, sizeof(*h));
    const DMUS_ARTICPARAMS *p;
    if (!h || !(p = (const DMUS_ARTICPARAMS *)part(r, h->ulArt1Idx, sizeof(*p))))
      return 0;
    art1(a, p);
    return 1;
  }
  while (i && guard++ < 64) {
    const DMUS_ARTICULATION2 *h = (const DMUS_ARTICULATION2 *)part(r, i, sizeof(*h));
    const CONNECTIONLIST *l;
    const CONNECTION *c;
    ULONG k;
    if (!h || !(l = (const CONNECTIONLIST *)part(r, h->ulArtIdx, sizeof(*l))))
      return 0;
    if (l->cbSize < sizeof(*l) || l->cConnections > 4096 ||
        !part(r, h->ulArtIdx, l->cbSize + l->cConnections * (DWORD)sizeof(CONNECTION)))
      return 0;
    c = (const CONNECTION *)(const void *)((const BYTE *)l + l->cbSize);
    for (k = 0; k < l->cConnections; k++)
      connection(a, fine, att, &c[k]);
    i = h->ulNextArtIdx;
  }
  return 1;
}

/* Reads an instrument download. */
static HRESULT read_inst(dm_synth *s, const dl_reader *r, const DMUS_DOWNLOADINFO *info, int dls2) {
  const DMUS_INSTRUMENT *in = (const DMUS_INSTRUMENT *)part(r, 0, sizeof(*in));
  const DMUS_REGION *rg;
  dm_inst *inst;
  ULONG i;
  long gfine = 0, gatt = 0;
  int n = 0, k;
  if (!in)
    return DMUS_E_BADINSTRUMENT;
  /* Count the regions (the links can make a loop: stop at the parts). */
  for (i = in->ulFirstRegionIdx; i && n <= (int)r->nparts; n++) {
    if (!(rg = (const DMUS_REGION *)part(r, i, sizeof(*rg))))
      return DMUS_E_BADINSTRUMENT;
    i = rg->ulNextRegionIdx;
  }
  if (n > (int)r->nparts)
    return DMUS_E_BADINSTRUMENT;
  inst = (dm_inst *)calloc(1, sizeof(*inst));
  if (!inst)
    return E_OUTOFMEMORY;
  inst->id = info->dwDLId;
  inst->patch = in->ulPatch;
  inst->regions = (dm_region *)calloc((size_t)(n ? n : 1), sizeof(dm_region));
  inst->arts = (dm_art *)calloc((size_t)n + 1, sizeof(dm_art));
  if (!inst->regions || !inst->arts) {
    dm_inst_free(inst);
    return E_OUTOFMEMORY;
  }
  /* arts[0] is the articulation of the instrument; it has the defaults
   * of DLS when the instrument has none. */
  inst->narts = 1;
  if (in->ulGlobalArtIdx) {
    if (!read_art(r, dls2, in->ulGlobalArtIdx, &inst->arts[0], &gfine, &gatt)) {
      dm_inst_free(inst);
      return DMUS_E_BADARTICULATION;
    }
  } else {
    dm_art_default(&inst->arts[0]);
  }
  for (i = in->ulFirstRegionIdx, k = 0; k < n; k++) {
    dm_region *d = &inst->regions[k];
    long fine = gfine, att = gatt;
    rg = (const DMUS_REGION *)part(r, i, sizeof(*rg));
    d->key_lo = (BYTE)(rg->RangeKey.usLow > 127 ? 127 : rg->RangeKey.usLow);
    d->key_hi = (BYTE)(rg->RangeKey.usHigh > 127 ? 127 : rg->RangeKey.usHigh);
    d->vel_lo = (BYTE)(rg->RangeVelocity.usLow > 127 ? 127 : rg->RangeVelocity.usLow);
    d->vel_hi = (BYTE)(rg->RangeVelocity.usHigh > 127 ? 127 : rg->RangeVelocity.usHigh);
    if (!d->vel_hi && !d->vel_lo)
      d->vel_hi = 127; /* DLS level 1 has no velocity range */
    d->options = rg->fusOptions;
    d->key_group = rg->usKeyGroup;
    d->wave_id = rg->WaveLink.ulTableIndex;
    d->art = &inst->arts[0];
    if (rg->ulRegionArtIdx) {
      dm_art *a = &inst->arts[inst->narts];
      fine = att = 0;
      if (!read_art(r, dls2, rg->ulRegionArtIdx, a, &fine, &att)) {
        dm_inst_free(inst);
        return DMUS_E_BADARTICULATION;
      }
      d->art = a;
      inst->narts++;
    }
    d->unity = rg->WSMP.usUnityNote > 127 ? 60 : rg->WSMP.usUnityNote;
    d->fine = rg->WSMP.sFineTune + fine;
    d->att = units(-rg->WSMP.lAttenuation) + att;
    if (rg->WSMP.cSampleLoops && rg->WLOOP[0].ulLength) {
      d->looped = rg->WLOOP[0].ulType == WLOOP_TYPE_RELEASE ? 2 : 1;
      d->loop_start = rg->WLOOP[0].ulStart;
      d->loop_len = rg->WLOOP[0].ulLength;
    }
    i = rg->ulNextRegionIdx;
  }
  inst->nregions = n;
  inst->next = s->insts;
  s->insts = inst;
  return S_OK;
}

/* Reads a wave download: PCM, mono, 8 or 16 bits. */
static HRESULT read_wave(dm_synth *s, const dl_reader *r, const DMUS_DOWNLOADINFO *info) {
  const DMUS_WAVE *w = (const DMUS_WAVE *)part(r, 0, sizeof(*w));
  const DMUS_WAVEDATA *d;
  const WAVEFORMATEX *f;
  dm_wave *dw;
  unsigned long n, i;
  if (!w)
    return DMUS_E_BADWAVE;
  f = &w->WaveformatEx;
  if (f->wFormatTag != WAVE_FORMAT_PCM)
    return DMUS_E_NOTPCM;
  if (f->nChannels != 1)
    return DMUS_E_NOTMONO;
  if ((f->wBitsPerSample != 8 && f->wBitsPerSample != 16) || !f->nSamplesPerSec)
    return DMUS_E_BADWAVE;
  d = (const DMUS_WAVEDATA *)part(r, w->ulWaveDataIdx, sizeof(ULONG));
  if (!d || !part(r, w->ulWaveDataIdx, sizeof(ULONG) + d->cbSize))
    return DMUS_E_BADWAVE;
  n = d->cbSize / (f->wBitsPerSample / 8);
  dw = (dm_wave *)calloc(1, sizeof(*dw));
  if (!dw)
    return E_OUTOFMEMORY;
  dw->pcm = (short *)malloc(sizeof(short) * (n ? n : 1));
  if (!dw->pcm) {
    free(dw);
    return E_OUTOFMEMORY;
  }
  /* The synthesizer keeps 16-bit samples. */
  for (i = 0; i < n; i++)
    dw->pcm[i] = f->wBitsPerSample == 8 ? (short)(((int)d->byData[i] - 128) * 256)
                                        : (short)(d->byData[2 * i] | (d->byData[2 * i + 1] << 8));
  dw->id = info->dwDLId;
  dw->len = n;
  dw->rate = f->nSamplesPerSec;
  dw->next = s->waves;
  s->waves = dw;
  return S_OK;
}

/* Gives 1 when an instrument or a wave has the download ID id. */
static int id_used(dm_synth *s, DWORD id) {
  dm_inst *i;
  for (i = s->insts; i; i = i->next)
    if (i->id == id)
      return 1;
  return dm_synth_wave(s, id) != NULL;
}

HRESULT dm_synth_download(dm_synth *s, const void *data, DWORD size) {
  const DMUS_DOWNLOADINFO *info = (const DMUS_DOWNLOADINFO *)data;
  dl_reader r;
  if (!data || size < sizeof(*info) + sizeof(ULONG))
    return DMUS_E_BADOFFSETTABLE;
  if (info->cbSize > size || info->dwNumOffsetTableEntries < 1 ||
      info->dwNumOffsetTableEntries > (size - sizeof(*info)) / sizeof(ULONG))
    return DMUS_E_BADOFFSETTABLE;
  r.base = (const BYTE *)data;
  r.size = info->cbSize ? info->cbSize : size;
  r.nparts = info->dwNumOffsetTableEntries;
  r.table = (const ULONG *)(const void *)(info + 1);
  if (id_used(s, info->dwDLId))
    return DMUS_E_ALREADY_DOWNLOADED;
  switch (info->dwDLType) {
  case DMUS_DOWNLOADINFO_INSTRUMENT:
    return read_inst(s, &r, info, 0);
  case DMUS_DOWNLOADINFO_INSTRUMENT2:
    return read_inst(s, &r, info, 1);
  case DMUS_DOWNLOADINFO_WAVE:
  case DMUS_DOWNLOADINFO_ONESHOTWAVE:
    return read_wave(s, &r, info);
  default:
    return DMUS_E_UNKNOWNDOWNLOAD;
  }
}

/* Stops the voices that use an instrument or a wave. */
static void stop_users(dm_synth *s, const dm_inst *inst, const dm_wave *w) {
  int i;
  for (i = 0; i < s->nvoices; i++) {
    dm_voice *v = &s->voices[i];
    if (v->on && ((inst && v->inst == inst) || (w && v->wave == w)))
      dm_voice_stop(v);
  }
}

HRESULT dm_synth_unload(dm_synth *s, DWORD id) {
  dm_inst **pi;
  dm_wave **pw;
  for (pi = &s->insts; *pi; pi = &(*pi)->next)
    if ((*pi)->id == id) {
      dm_inst *inst = *pi;
      stop_users(s, inst, NULL);
      *pi = inst->next;
      dm_inst_free(inst);
      return S_OK;
    }
  for (pw = &s->waves; *pw; pw = &(*pw)->next)
    if ((*pw)->id == id) {
      dm_wave *w = *pw;
      stop_users(s, NULL, w);
      *pw = w->next;
      free(w->pcm);
      free(w);
      return S_OK;
    }
  return DMUS_E_INVALID_DOWNLOADID;
}
