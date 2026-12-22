/* dmusic_test.c - tests of DirectMusic: the synthesizer, the downloads
 * of DLS instruments and waves, the buffers, the clocks, the port
 * with the test sound device of the memory back end, and the DLS
 * collections.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dmusic/dmusic_int.h"
#include "harness.h"

#define RATE 22050L

static const GUID GUID_NULL_TEST = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};

/* Renders frames of a synthesizer into a new block (16-bit stereo). */
static short *render(dm_synth *s, long frames) {
  short *out = (short *)malloc(sizeof(short) * 2 * (size_t)frames);
  if (out)
    dm_synth_render(s, out, frames);
  return out;
}

/* Gives the frequency in Hz of the left channel: the rising zero
 * crossings for each second. */
static long frequency(const short *f, long frames) {
  long i, n = 0, first = -1, last = -1;
  for (i = 1; i < frames; i++)
    if (f[2 * (i - 1)] < 0 && f[2 * i] >= 0) {
      if (first < 0)
        first = i;
      last = i;
      n++;
    }
  return n > 1 ? (long)((long long)(n - 1) * RATE / (last - first)) : 0;
}

/* Gives the peak of the samples of both channels. */
static long peak(const short *f, long frames) {
  long i, p = 0;
  for (i = 0; i < 2 * frames; i++) {
    long x = f[i] < 0 ? -f[i] : f[i];
    if (x > p)
      p = x;
  }
  return p;
}

/* Sends a short MIDI message to channel group 1. */
static void midi(dm_synth *s, int status, int d1, int d2) {
  BYTE m[3];
  m[0] = (BYTE)status;
  m[1] = (BYTE)d1;
  m[2] = (BYTE)d2;
  dm_synth_midi(s, 1, m, 3);
}

/* Gives 1 when a is within pct percent of b. */
static int close_to(long a, long b, long pct) {
  long d = a > b ? a - b : b - a;
  return d * 100 <= b * pct;
}

/* Tests the numbers of the synthesizer. */
static void test_numbers(void) {
  CHECK(dm_scale_cents(1000, 0) == 1000);
  CHECK(dm_scale_cents(1000, 1200) == 2000);
  CHECK(dm_scale_cents(1000, -1200) == 500);
  CHECK(close_to((long)dm_scale_cents(100000, 700), 149831, 1));
  CHECK(dm_cb_gain(0) == 32767);
  CHECK(close_to(dm_cb_gain(60), 16384, 2)); /* 6 dB is half */
  CHECK(dm_cb_gain(1000) == 0);
}

/* Tests the built-in instruments: pitch, release, volume, bend, drums. */
static void test_builtin(void) {
  dm_synth *s = dm_synth_new(RATE, 32, 1);
  short *f;
  long p1, p2;
  CHECK(s != NULL);
  if (!s)
    return;
  midi(s, 0xC0, 72, 0);   /* piccolo: a sine that sustains */
  midi(s, 0x90, 69, 100); /* A4: 440 Hz */
  f = render(s, RATE / 2);
  p1 = f ? peak(f + 2 * (RATE / 4), RATE / 4) : 0;
  CHECK(p1 > 2000);
  free(f);
  CHECK(dm_synth_active(s) == 1);

  /* The bend range is 2 semitones: a full bend is 493.9 Hz. */
  midi(s, 0xE0, 0x7F, 0x7F);
  f = render(s, RATE / 2);
  CHECK(f && close_to(frequency(f + 2 * (RATE / 4), RATE / 4), 494, 2));
  free(f);
  midi(s, 0xE0, 0, 0x40);

  /* The volume controller: 64 is about 12 dB lower than 127 (the
   * concave curve of DLS). */
  midi(s, 0xB0, 7, 127);
  f = render(s, RATE / 4);
  p1 = f ? peak(f + 2 * (RATE / 8), RATE / 8) : 0;
  free(f);
  midi(s, 0xB0, 7, 64);
  f = render(s, RATE / 4);
  p2 = f ? peak(f + 2 * (RATE / 8), RATE / 8) : 0;
  free(f);
  CHECK(p2 < p1 * 3 / 10 && p2 > p1 * 2 / 10);
  midi(s, 0xB0, 7, 100);

  /* The sustain pedal keeps the note after the note off. */
  midi(s, 0xB0, 64, 127);
  midi(s, 0x80, 69, 0);
  f = render(s, RATE / 4);
  CHECK(f && peak(f + 2 * (RATE / 8), RATE / 8) > 1000);
  free(f);
  midi(s, 0xB0, 64, 0);
  f = render(s, RATE);
  CHECK(f && peak(f + 2 * (RATE / 2), RATE / 2) == 0);
  free(f);
  CHECK(dm_synth_active(s) == 0);

  /* The drum kit on channel 10: a kick, then the closed hi-hat stops
   * the open hi-hat (one key group). */
  midi(s, 0x99, 36, 127);
  f = render(s, RATE / 10);
  CHECK(f && peak(f, RATE / 10) > 4000);
  free(f);
  midi(s, 0x99, 46, 100);
  midi(s, 0x99, 42, 100);
  f = render(s, RATE / 50);
  free(f);
  CHECK(dm_synth_active(s) <= 2);
  f = render(s, RATE);
  free(f);
  CHECK(dm_synth_active(s) == 0);

  /* Every program has a sound. */
  {
    int prog, bad = 0;
    for (prog = 0; prog < 128; prog++) {
      midi(s, 0xC0, prog, 0);
      midi(s, 0x90, 60, 100);
      f = render(s, RATE * 3 / 10);
      if (!f || peak(f, RATE * 3 / 10) < 500)
        bad++;
      free(f);
      midi(s, 0xB0, 120, 0);
    }
    CHECK(bad == 0);
  }

  /* The voice limit: 40 notes on 32 voices lose 8 notes. */
  midi(s, 0xC0, 19, 0);
  {
    int k;
    for (k = 0; k < 40; k++)
      midi(s, 0x90, 40 + k, 100);
  }
  CHECK(dm_synth_active(s) == 32 && s->lost == 8);
  /* A GM reset stops all. */
  {
    static const BYTE gm[] = {0xF0, 0x7E, 0x7F, 0x09, 0x01, 0xF7};
    dm_synth_midi(s, 1, gm, sizeof(gm));
  }
  CHECK(dm_synth_active(s) == 0);
  dm_synth_free(s);
}

/* ---- Downloads ---- */

/* A download that the tests make: the info, the offset table and the
 * parts. */
typedef struct dl_builder {
  BYTE buf[4096];
  DWORD used;
  ULONG *table;
  int nparts;
} dl_builder;

/* Starts a download with room for n parts. */
static void dl_begin(dl_builder *b, DWORD type, DWORD id, int n) {
  DMUS_DOWNLOADINFO *info = (DMUS_DOWNLOADINFO *)(void *)b->buf;
  memset(b, 0, sizeof(*b));
  info->dwDLType = type;
  info->dwDLId = id;
  info->dwNumOffsetTableEntries = (DWORD)n;
  b->table = (ULONG *)(void *)(info + 1);
  b->used = (DWORD)(sizeof(*info) + sizeof(ULONG) * (size_t)n);
}

/* Adds a part of size bytes and gives it. */
static void *dl_part(dl_builder *b, DWORD size) {
  void *p;
  b->used = (b->used + 7) & ~7UL;
  b->table[b->nparts++] = b->used;
  p = b->buf + b->used;
  b->used += size;
  return p;
}

/* Ends a download and gives its size. */
static DWORD dl_end(dl_builder *b) {
  ((DMUS_DOWNLOADINFO *)(void *)b->buf)->cbSize = b->used;
  return b->used;
}

/* Makes the download of a 16-bit sine wave of 100 samples (one cycle)
 * at 44100 Hz: 441 Hz. */
static DWORD sine_wave(dl_builder *b, DWORD id, int channels) {
  DMUS_WAVE *w;
  DMUS_WAVEDATA *d;
  int i;
  dl_begin(b, DMUS_DOWNLOADINFO_WAVE, id, 2);
  w = (DMUS_WAVE *)dl_part(b, sizeof(*w));
  d = (DMUS_WAVEDATA *)dl_part(b, sizeof(ULONG) + 200);
  w->ulWaveDataIdx = 1;
  w->WaveformatEx.wFormatTag = WAVE_FORMAT_PCM;
  w->WaveformatEx.nChannels = (WORD)channels;
  w->WaveformatEx.nSamplesPerSec = 44100;
  w->WaveformatEx.wBitsPerSample = 16;
  w->WaveformatEx.nBlockAlign = 2;
  d->cbSize = 200;
  for (i = 0; i < 100; i++) {
    short v = dm_sine[(i * 256 / 100) & 255] / 2;
    d->byData[2 * i] = (BYTE)v;
    d->byData[2 * i + 1] = (BYTE)(v >> 8);
  }
  return dl_end(b);
}

/* Makes the download of an instrument (patch) with one looped region
 * on the wave id, unity note 69. dls2 uses a connection list that sets
 * a long release. */
static DWORD sine_inst(dl_builder *b, DWORD id, DWORD patch, DWORD wave, int dls2) {
  DMUS_INSTRUMENT *in;
  DMUS_REGION *r;
  dl_begin(b, dls2 ? DMUS_DOWNLOADINFO_INSTRUMENT2 : DMUS_DOWNLOADINFO_INSTRUMENT, id, 4);
  in = (DMUS_INSTRUMENT *)dl_part(b, sizeof(*in));
  r = (DMUS_REGION *)dl_part(b, sizeof(*r));
  in->ulPatch = patch;
  in->ulFirstRegionIdx = 1;
  r->RangeKey.usHigh = 127;
  r->RangeVelocity.usHigh = 127;
  r->WaveLink.ulTableIndex = wave;
  r->WSMP.cbSize = sizeof(WSMPL);
  r->WSMP.usUnityNote = 69;
  r->WSMP.cSampleLoops = 1;
  r->WLOOP[0].cbSize = sizeof(WLOOP);
  r->WLOOP[0].ulStart = 0;
  r->WLOOP[0].ulLength = 100;
  if (!dls2) {
    DMUS_ARTICULATION *a = (DMUS_ARTICULATION *)dl_part(b, sizeof(*a));
    DMUS_ARTICPARAMS *p = (DMUS_ARTICPARAMS *)dl_part(b, sizeof(*p));
    in->ulGlobalArtIdx = 2;
    a->ulArt1Idx = 3;
    p->VolEG.tcAttack = (LONG)0x80000000UL;
    p->VolEG.tcDecay = (LONG)0x80000000UL;
    p->VolEG.ptSustain = 1000L * 65536;
    p->VolEG.tcRelease = (LONG)0x80000000UL;
    p->PitchEG.tcAttack = p->PitchEG.tcDecay = p->PitchEG.tcRelease = (LONG)0x80000000UL;
    p->LFO.pcFrequency = -851L * 65536;
  } else {
    DMUS_ARTICULATION2 *a = (DMUS_ARTICULATION2 *)dl_part(b, sizeof(*a));
    CONNECTIONLIST *l = (CONNECTIONLIST *)dl_part(b, sizeof(*l) + 2 * sizeof(CONNECTION));
    CONNECTION *c = (CONNECTION *)(void *)(l + 1);
    in->ulGlobalArtIdx = 2;
    a->ulArtIdx = 3;
    l->cbSize = sizeof(*l);
    l->cConnections = 2;
    c[0].usDestination = CONN_DST_EG1_RELEASETIME;
    c[0].lScale = 1200L * 65536; /* 2 s */
    c[1].usDestination = CONN_DST_EG1_SUSTAINLEVEL;
    c[1].lScale = 1000L * 65536;
  }
  return dl_end(b);
}

/* Tests the downloads of waves and instruments. */
static void test_downloads(void) {
  dm_synth *s = dm_synth_new(RATE, 16, 2);
  dl_builder *b = (dl_builder *)malloc(sizeof(dl_builder));
  DWORD n;
  short *f;
  CHECK(s && b);
  if (!s || !b) {
    dm_synth_free(s);
    free(b);
    return;
  }
  n = sine_wave(b, 10, 1);
  CHECK(dm_synth_download(s, b->buf, n) == S_OK);
  CHECK(dm_synth_download(s, b->buf, n) == DMUS_E_ALREADY_DOWNLOADED);
  n = sine_wave(b, 11, 2);
  CHECK(dm_synth_download(s, b->buf, n) == DMUS_E_NOTMONO);
  n = sine_inst(b, 20, 5, 10, 0);
  CHECK(dm_synth_download(s, b->buf, n) == S_OK);
  n = sine_inst(b, 21, (1UL << 16) | 5, 10, 1); /* bank 1 */
  CHECK(dm_synth_download(s, b->buf, n) == S_OK);
  /* A bad offset table. */
  n = sine_inst(b, 22, 6, 10, 0);
  b->table[1] = 99999;
  CHECK(dm_synth_download(s, b->buf, n) == DMUS_E_BADINSTRUMENT);
  ((DMUS_DOWNLOADINFO *)(void *)b->buf)->dwNumOffsetTableEntries = 100000;
  CHECK(dm_synth_download(s, b->buf, n) == DMUS_E_BADOFFSETTABLE);

  /* The downloaded instrument plays the wave at its pitch. */
  midi(s, 0xC0, 5, 0);
  midi(s, 0x90, 69, 127);
  f = render(s, RATE / 4);
  CHECK(f && close_to(frequency(f, RATE / 4), 441, 2));
  free(f);
  midi(s, 0x90, 81, 127);
  f = render(s, RATE / 4);
  CHECK(dm_synth_active(s) == 2);
  midi(s, 0x80, 69, 0);
  free(f);
  f = render(s, RATE / 4);
  CHECK(f && close_to(frequency(f, RATE / 4), 882, 2));
  free(f);
  midi(s, 0xB0, 123, 0);
  f = render(s, RATE / 10);
  free(f);
  CHECK(dm_synth_active(s) == 0);

  /* The DLS level 2 instrument in bank 1 has a long release; group 2
   * plays too. */
  {
    BYTE m[3] = {0xB0, 0, 1};
    dm_synth_midi(s, 2, m, 3);
    m[0] = 0xC0;
    m[1] = 5;
    dm_synth_midi(s, 2, m, 2);
    m[0] = 0x90;
    m[1] = 69;
    m[2] = 127;
    dm_synth_midi(s, 2, m, 3);
    m[0] = 0x80;
    dm_synth_midi(s, 2, m, 3);
    f = render(s, RATE / 4);
    CHECK(f && peak(f + 2 * (RATE / 8), RATE / 8) > 1000); /* still in the release */
    free(f);
  }

  /* Unloading the wave stops its voices. */
  CHECK(dm_synth_unload(s, 10) == S_OK);
  CHECK(dm_synth_active(s) == 0);
  CHECK(dm_synth_unload(s, 10) == DMUS_E_INVALID_DOWNLOADID);
  CHECK(dm_synth_unload(s, 20) == S_OK);
  dm_synth_free(s);
  free(b);
}

/* ---- COM ---- */

/* Lets the device play frames and DirectSound mix again. */
static void play(IReferenceClock *clock, long frames) {
  REFERENCE_TIME t;
  sgfx_mem_audio_play(frames);
  IReferenceClock_GetTime(clock, &t); /* each method mixes */
}

/* Tests the buffers. */
static void test_buffer(IDirectMusic8 *dm) {
  DMUS_BUFFERDESC d;
  IDirectMusicBuffer *b = NULL;
  REFERENCE_TIME t;
  DWORD group, len, used, max;
  BYTE *data, sysex[6] = {0xF0, 0x7E, 0x7F, 0x09, 0x01, 0xF7};
  GUID g;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.cbBuffer = 100;
  CHECK(IDirectMusic8_CreateMusicBuffer(dm, &d, &b, NULL) == S_OK);
  if (!b)
    return;
  CHECK(IDirectMusicBuffer_GetMaxBytes(b, &max) == S_OK && max == 104);
  CHECK(IDirectMusicBuffer_GetStartTime(b, &t) == DMUS_E_BUFFER_EMPTY);
  CHECK(IDirectMusicBuffer_PackStructured(b, 1000, 1, 0x7F3C90) == S_OK);
  CHECK(IDirectMusicBuffer_PackStructured(b, 500, 2, 0x05C0) == S_OK);
  CHECK(IDirectMusicBuffer_PackUnstructured(b, 2000, 1, 6, sysex) == S_OK);
  CHECK(IDirectMusicBuffer_GetUsedBytes(b, &used) == S_OK &&
        used == DMUS_EVENT_SIZE(3) + DMUS_EVENT_SIZE(2) + DMUS_EVENT_SIZE(6));
  CHECK(IDirectMusicBuffer_PackUnstructured(b, 0, 1, 40, sysex) == E_OUTOFMEMORY);
  CHECK(IDirectMusicBuffer_GetStartTime(b, &t) == S_OK && t == 500);
  CHECK(IDirectMusicBuffer_TotalTime(b, &t) == S_OK && t == 1500);
  CHECK(IDirectMusicBuffer_GetNextEvent(b, &t, &group, &len, &data) == S_OK);
  CHECK(t == 1000 && group == 1 && len == 3 && data[0] == 0x90 && data[2] == 0x7F);
  CHECK(IDirectMusicBuffer_GetNextEvent(b, &t, &group, &len, &data) == S_OK);
  CHECK(t == 500 && group == 2 && len == 2 && data[1] == 5);
  CHECK(IDirectMusicBuffer_GetNextEvent(b, &t, &group, &len, &data) == S_OK);
  CHECK(t == 2000 && len == 6 && data[5] == 0xF7);
  CHECK(IDirectMusicBuffer_GetNextEvent(b, &t, &group, &len, &data) == S_FALSE);
  CHECK(IDirectMusicBuffer_GetBufferFormat(b, &g) == S_OK &&
        dm_guid_equal(&g, &KSDATAFORMAT_SUBTYPE_DIRECTMUSIC));
  CHECK(IDirectMusicBuffer_Flush(b) == S_OK);
  CHECK(IDirectMusicBuffer_GetUsedBytes(b, &used) == S_OK && used == 0);
  CHECK(IDirectMusicBuffer_PackStructured(b, 0, 1, 0x40) == DMUS_E_INVALID_EVENT);
  CHECK(IDirectMusicBuffer_Release(b) == 0);
}

/* Tests the DirectMusic object, a port, the clocks and a download
 * through the port. */
static void test_port(void) {
  IDirectMusic *dm7 = NULL;
  IDirectMusic8 *dm = NULL;
  IDirectMusicPort *port = NULL;
  IDirectMusicPortDownload *pdl = NULL;
  IDirectMusicDownload *dl = NULL, *dl2 = NULL;
  IDirectMusicBuffer *buf = NULL;
  IReferenceClock *master = NULL, *lat = NULL;
  DMUS_PORTCAPS caps;
  DMUS_PORTPARAMS params;
  DMUS_CLOCKINFO ci;
  DMUS_BUFFERDESC bd;
  DMUS_SYNTHSTATS8 st;
  REFERENCE_TIME tm = 0, tl = 0;
  GUID g;
  DWORD n, id, size;
  void *data;
  long frames;
  const short *out;
  dl_builder *b = (dl_builder *)malloc(sizeof(dl_builder));

  CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusicSynth, &IID_IDirectMusic, (void **)&dm) ==
        (HRESULT)0x80040111L);
  CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusic, &IID_IDirectMusic, (void **)&dm7) == S_OK);
  if (!dm7 || !b)
    return;
  CHECK(IDirectMusic_QueryInterface(dm7, &IID_IDirectMusic8, (void **)&dm) == S_OK);
  IDirectMusic_Release(dm7);
  if (!dm)
    return;
  test_buffer(dm);

  memset(&caps, 0, sizeof(caps));
  caps.dwSize = sizeof(caps);
  CHECK(IDirectMusic8_EnumPort(dm, 0, &caps) == S_OK);
  CHECK(caps.dwClass == DMUS_PC_OUTPUTCLASS && (caps.dwFlags & DMUS_PC_DLS2) &&
        (caps.dwFlags & DMUS_PC_SOFTWARESYNTH));
  CHECK(IDirectMusic8_EnumPort(dm, 1, &caps) == S_FALSE);
  CHECK(IDirectMusic8_GetDefaultPort(dm, &g) == S_OK && dm_guid_equal(&g, &caps.guidPort));
  memset(&ci, 0, sizeof(ci));
  ci.dwSize = sizeof(ci);
  CHECK(IDirectMusic8_EnumMasterClock(dm, 0, &ci) == S_OK && ci.ctType == DMUS_CLOCK_SYSTEM);
  CHECK(IDirectMusic8_GetMasterClock(dm, &g, &master) == S_OK && master);

  /* The port changes the parameters that it does not support. */
  memset(&params, 0, sizeof(params));
  params.dwSize = sizeof(params);
  params.dwValidParams = DMUS_PORTPARAMS_CHANNELGROUPS | DMUS_PORTPARAMS_EFFECTS;
  params.dwChannelGroups = 2;
  params.dwEffectFlags = DMUS_EFFECT_REVERB;
  CHECK(IDirectMusic8_CreatePort(dm, &GUID_NULL_TEST, &params, &port, NULL) == S_FALSE);
  if (!port) {
    IDirectMusic8_Release(dm);
    return;
  }
  CHECK(params.dwEffectFlags == 0 && params.dwSampleRate == 22050 && params.dwVoices == 32);
  CHECK(IDirectMusicPort_GetNumChannelGroups(port, &n) == S_OK && n == 2);
  CHECK(IDirectMusicPort_SetNumChannelGroups(port, 3) == S_OK);
  CHECK(IDirectMusicPort_GetChannelPriority(port, 1, 9, &n) == S_OK &&
        n == DAUD_STANDARD_VOICE_PRIORITY + DAUD_CHAN10_VOICE_PRIORITY_OFFSET);
  CHECK(IDirectMusicPort_GetChannelPriority(port, 4, 0, &n) == E_INVALIDARG);
  CHECK(IDirectMusicPort_GetLatencyClock(port, &lat) == S_OK && lat);
  size = 0;
  CHECK(IDirectMusicPort_GetFormat(port, NULL, &size, &n) == S_OK && size == sizeof(WAVEFORMATEX));

  /* A download through the port. */
  CHECK(IDirectMusicPort_QueryInterface(port, &IID_IDirectMusicPortDownload, (void **)&pdl) ==
        S_OK);
  if (pdl) {
    CHECK(IDirectMusicPortDownload_GetDLId(pdl, &id, 2) == S_OK && id == 1);
    n = sine_wave(b, id, 1);
    CHECK(IDirectMusicPortDownload_AllocateBuffer(pdl, n, &dl) == S_OK);
    if (dl && IDirectMusicDownload_GetBuffer(dl, &data, &size) == S_OK && size == n) {
      memcpy(data, b->buf, n);
      CHECK(IDirectMusicPortDownload_Download(pdl, dl) == S_OK);
      CHECK(IDirectMusicPortDownload_Download(pdl, dl) == DMUS_E_ALREADY_DOWNLOADED);
      CHECK(IDirectMusicPortDownload_GetBuffer(pdl, id, &dl2) == S_OK && dl2 == dl);
      if (dl2)
        IDirectMusicDownload_Release(dl2);
    }
    n = sine_inst(b, id + 1, 7, id, 0);
    CHECK(IDirectMusicPortDownload_AllocateBuffer(pdl, n, &dl2) == S_OK);
    if (dl2 && IDirectMusicDownload_GetBuffer(dl2, &data, &size) == S_OK) {
      memcpy(data, b->buf, n);
      CHECK(IDirectMusicPortDownload_Download(pdl, dl2) == S_OK);
    }
  }

  /* Play a note through a buffer at the latency time. */
  memset(&bd, 0, sizeof(bd));
  bd.dwSize = sizeof(bd);
  CHECK(IDirectMusic8_CreateMusicBuffer(dm, &bd, &buf, NULL) == S_OK);
  CHECK(IDirectMusicPort_PlayBuffer(port, buf) == DMUS_E_SYNTHINACTIVE);
  CHECK(IDirectMusicPort_Activate(port, TRUE) == S_OK);
  CHECK(IDirectMusicPort_Activate(port, TRUE) == S_FALSE);
  CHECK(IReferenceClock_GetTime(master, &tm) == S_OK && IReferenceClock_GetTime(lat, &tl) == S_OK);
  CHECK(tl > tm);
  sgfx_mem_audio_play(1L << 20);
  sgfx_mem_audio_clear();
  if (buf) {
    IDirectMusicBuffer_PackStructured(buf, tl, 1, 0x07C0);   /* program 7 */
    IDirectMusicBuffer_PackStructured(buf, tl, 1, 0x7F4590); /* note 69 */
    CHECK(IDirectMusicPort_PlayBuffer(port, buf) == S_OK);
  }
  {
    int k;
    for (k = 0; k < 20; k++)
      play(lat, 1024);
  }
  out = (const short *)sgfx_mem_audio_data(&frames);
  CHECK(frames > 8000);
  if (frames > 8000)
    CHECK(peak(out + 2 * (frames - 4000), 4000) > 1000);
  memset(&st, 0, sizeof(st));
  st.dwSize = sizeof(st);
  CHECK(IDirectMusicPort_GetRunningStats(port, (DMUS_SYNTHSTATS *)&st) == S_OK);
  CHECK(st.dwVoices == 1 && st.lPeakVolume < 0 && st.lPeakVolume > -4000);

  /* Unloading the downloads stops the note. */
  if (pdl && dl && dl2) {
    CHECK(IDirectMusicPortDownload_Unload(pdl, dl2) == S_OK);
    CHECK(IDirectMusicPortDownload_Unload(pdl, dl2) == DMUS_E_NOT_DOWNLOADED_TO_PORT);
    CHECK(IDirectMusicPortDownload_Unload(pdl, dl) == S_OK);
  }
  CHECK(IDirectMusicPort_GetRunningStats(port, (DMUS_SYNTHSTATS *)&st) == S_OK && st.dwVoices == 0);
  CHECK(IDirectMusicPort_Activate(port, FALSE) == S_OK);
  if (dl)
    IDirectMusicDownload_Release(dl);
  if (dl2)
    IDirectMusicDownload_Release(dl2);
  if (pdl)
    IDirectMusicPortDownload_Release(pdl);
  if (buf)
    IDirectMusicBuffer_Release(buf);
  IReferenceClock_Release(lat);
  IReferenceClock_Release(master);
  CHECK(IDirectMusicPort_Release(port) == 0);
  CHECK(IDirectMusic8_Release(dm) == 0);
  free(b);
}

/* ---- Collections ---- */

/* A RIFF file that is being written. */
typedef struct riff_writer {
  BYTE buf[4096];
  DWORD n;
  DWORD open[8]; /* the size fields of the open chunks */
  int depth;
} riff_writer;

/* Writes a little-endian value. */
static void put(riff_writer *w, DWORD v, int bytes) {
  int i;
  for (i = 0; i < bytes; i++)
    w->buf[w->n++] = (BYTE)(v >> (8 * i));
}

/* Starts a chunk; a list when type is not 0. */
static void ck_begin(riff_writer *w, DWORD id, DWORD type) {
  put(w, id, 4);
  w->open[w->depth++] = w->n;
  put(w, 0, 4);
  if (type)
    put(w, type, 4);
}

/* Ends the last chunk that started. */
static void ck_end(riff_writer *w) {
  DWORD at = w->open[--w->depth], size = w->n - at - 4, i;
  for (i = 0; i < 4; i++)
    w->buf[at + i] = (BYTE)(size >> (8 * i));
  if (size & 1)
    w->buf[w->n++] = 0;
}

/* Writes an rgnh chunk. */
static void put_rgnh(riff_writer *w, int lo, int hi, int dls2) {
  ck_begin(w, FOURCC_RGNH, 0);
  put(w, (DWORD)lo, 2), put(w, (DWORD)hi, 2), put(w, 0, 2), put(w, 127, 2);
  put(w, 0, 2), put(w, 0, 2);
  if (dls2)
    put(w, 0, 2);
  ck_end(w);
}

/* Writes a wsmp chunk with the unity note and, when loop is not 0, a
 * forward loop of loop samples. */
static void put_wsmp(riff_writer *w, int unity, DWORD loop) {
  ck_begin(w, FOURCC_WSMP, 0);
  put(w, 20, 4), put(w, (DWORD)unity, 2), put(w, 0, 2), put(w, 0, 4), put(w, 0, 4);
  put(w, loop ? 1 : 0, 4);
  if (loop)
    put(w, 16, 4), put(w, 0, 4), put(w, 0, 4), put(w, loop, 4);
  ck_end(w);
}

/* Writes a wlnk chunk for the pool index. */
static void put_wlnk(riff_writer *w, DWORD pool) {
  ck_begin(w, FOURCC_WLNK, 0);
  put(w, 0, 2), put(w, 0, 2), put(w, 1, 4), put(w, pool, 4);
  ck_end(w);
}

/* Writes an articulation list with one connection that sets the release
 * time. */
static void put_art(riff_writer *w, int dls2) {
  ck_begin(w, DM_FOURCC_LIST, dls2 ? FOURCC_LAR2 : FOURCC_LART);
  ck_begin(w, dls2 ? FOURCC_ART2 : FOURCC_ART1, 0);
  put(w, 8, 4), put(w, 1, 4);
  put(w, CONN_SRC_NONE, 2), put(w, CONN_SRC_NONE, 2), put(w, CONN_DST_EG1_RELEASETIME, 2);
  put(w, CONN_TRN_NONE, 2), put(w, (DWORD)(-1200L * 65536L), 4); /* about 0.5 s */
  ck_end(w);
  ck_end(w);
}

/* Writes a DLS file: "Sine" (DLS level 1, program 5, a 16-bit sine wave
 * of 441 Hz at the unity note 69) and "Kit" (DLS level 2, a drum kit:
 * key 36 plays an 8-bit wave, key 38 plays the sine wave). */
static DWORD make_dls(riff_writer *w) {
  DWORD cues, pool, wave0, wave1;
  int i;
  w->n = 0;
  w->depth = 0;
  ck_begin(w, DM_FOURCC_RIFF, FOURCC_DLS);
  ck_begin(w, FOURCC_COLH, 0);
  put(w, 2, 4);
  ck_end(w);
  ck_begin(w, DM_FOURCC_LIST, FOURCC_LINS);
  /* Sine */
  ck_begin(w, DM_FOURCC_LIST, FOURCC_INS);
  ck_begin(w, FOURCC_INSH, 0);
  put(w, 1, 4), put(w, 0, 4), put(w, 5, 4);
  ck_end(w);
  ck_begin(w, DM_FOURCC_LIST, FOURCC_LRGN);
  ck_begin(w, DM_FOURCC_LIST, FOURCC_RGN);
  put_rgnh(w, 0, 127, 0);
  put_wsmp(w, 69, 100);
  put_wlnk(w, 0);
  ck_end(w);
  ck_end(w);
  put_art(w, 0);
  ck_begin(w, DM_FOURCC_LIST, mmioFOURCC('I', 'N', 'F', 'O'));
  ck_begin(w, mmioFOURCC('I', 'N', 'A', 'M'), 0);
  put(w, 'S', 1), put(w, 'i', 1), put(w, 'n', 1), put(w, 'e', 1), put(w, 0, 1);
  ck_end(w);
  ck_end(w);
  ck_end(w);
  /* Kit */
  ck_begin(w, DM_FOURCC_LIST, FOURCC_INS);
  ck_begin(w, FOURCC_INSH, 0);
  put(w, 2, 4), put(w, F_INSTRUMENT_DRUMS, 4), put(w, 0, 4);
  ck_end(w);
  ck_begin(w, DM_FOURCC_LIST, FOURCC_LRGN);
  ck_begin(w, DM_FOURCC_LIST, FOURCC_RGN2);
  put_rgnh(w, 36, 36, 1);
  put_wlnk(w, 1);
  put_art(w, 1);
  ck_end(w);
  ck_begin(w, DM_FOURCC_LIST, FOURCC_RGN2);
  put_rgnh(w, 38, 38, 1);
  put_wsmp(w, 38, 100);
  put_wlnk(w, 0);
  ck_end(w);
  ck_end(w);
  ck_end(w);
  ck_end(w);
  /* The pool table: the offsets come after the wave pool. */
  ck_begin(w, FOURCC_PTBL, 0);
  put(w, 8, 4), put(w, 2, 4);
  cues = w->n;
  put(w, 0, 4), put(w, 0, 4);
  ck_end(w);
  ck_begin(w, DM_FOURCC_LIST, FOURCC_WVPL);
  pool = w->n;
  wave0 = w->n - pool;
  ck_begin(w, DM_FOURCC_LIST, FOURCC_wave);
  ck_begin(w, mmioFOURCC('f', 'm', 't', ' '), 0);
  put(w, WAVE_FORMAT_PCM, 2), put(w, 1, 2), put(w, 44100, 4), put(w, 88200, 4), put(w, 2, 2);
  put(w, 16, 2);
  ck_end(w);
  ck_begin(w, mmioFOURCC('d', 'a', 't', 'a'), 0);
  for (i = 0; i < 100; i++)
    put(w, (DWORD)(WORD)(dm_sine[(i * 256 / 100) & 255] / 2), 2);
  ck_end(w);
  ck_end(w);
  wave1 = w->n - pool;
  ck_begin(w, DM_FOURCC_LIST, FOURCC_wave);
  ck_begin(w, mmioFOURCC('f', 'm', 't', ' '), 0);
  put(w, WAVE_FORMAT_PCM, 2), put(w, 1, 2), put(w, 22050, 4), put(w, 22050, 4), put(w, 1, 2);
  put(w, 8, 2);
  ck_end(w);
  put_wsmp(w, 36, 50);
  ck_begin(w, mmioFOURCC('d', 'a', 't', 'a'), 0);
  for (i = 0; i < 101; i++) /* an odd size: a pad byte follows */
    put(w, (DWORD)((i % 50) < 25 ? 192 : 64), 1);
  ck_end(w);
  ck_end(w);
  ck_end(w);
  ck_end(w);
  for (i = 0; i < 4; i++) {
    w->buf[cues + i] = (BYTE)(wave0 >> (8 * i));
    w->buf[cues + 4 + i] = (BYTE)(wave1 >> (8 * i));
  }
  return w->n;
}

/* A stream on bytes in memory (only Read operates). */
typedef struct mem_stream {
  IStream iface;
  const BYTE *data;
  ULONG size, at;
} mem_stream;

static HRESULT STDMETHODCALLTYPE ms_QueryInterface(IStream *This, REFIID iid, void **out) {
  (void)iid;
  *out = This;
  return S_OK;
}
static ULONG STDMETHODCALLTYPE ms_AddRef(IStream *This) {
  (void)This;
  return 1;
}
static ULONG STDMETHODCALLTYPE ms_Release(IStream *This) {
  (void)This;
  return 1;
}
static HRESULT STDMETHODCALLTYPE ms_Read(IStream *This, void *pv, ULONG cb, ULONG *got) {
  mem_stream *s = (mem_stream *)(void *)This;
  ULONG n = s->size - s->at < cb ? s->size - s->at : cb;
  memcpy(pv, s->data + s->at, n);
  s->at += n;
  if (got)
    *got = n;
  return n == cb ? S_OK : S_FALSE;
}
static HRESULT STDMETHODCALLTYPE ms_Write(IStream *This, const void *pv, ULONG cb, ULONG *n) {
  (void)This, (void)pv, (void)cb, (void)n;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_Seek(IStream *This, LARGE_INTEGER d, DWORD o,
                                         ULARGE_INTEGER *at) {
  (void)This, (void)d, (void)o, (void)at;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_SetSize(IStream *This, ULARGE_INTEGER n) {
  (void)This, (void)n;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_CopyTo(IStream *This, IStream *to, ULARGE_INTEGER cb,
                                           ULARGE_INTEGER *r, ULARGE_INTEGER *w) {
  (void)This, (void)to, (void)cb, (void)r, (void)w;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_Commit(IStream *This, DWORD f) {
  (void)This, (void)f;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_Revert(IStream *This) {
  (void)This;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_Lock(IStream *This, ULARGE_INTEGER o, ULARGE_INTEGER cb,
                                         DWORD t) {
  (void)This, (void)o, (void)cb, (void)t;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_Stat(IStream *This, STATSTG *st, DWORD f) {
  (void)This, (void)st, (void)f;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE ms_Clone(IStream *This, IStream **out) {
  (void)This, (void)out;
  return E_NOTIMPL;
}
static const IStreamVtbl ms_vtbl = {ms_QueryInterface, ms_AddRef,  ms_Release, ms_Read,   ms_Write,
                                    ms_Seek,           ms_SetSize, ms_CopyTo,  ms_Commit, ms_Revert,
                                    ms_Lock,           ms_Lock,    ms_Stat,    ms_Clone};

/* Gives the number of the waves of a port, and the uses of the first. */
static int port_waves(dm_port *p, int *refs) {
  dm_pwave *w;
  int n = 0;
  *refs = p->waves ? p->waves->refs : 0;
  for (w = p->waves; w; w = w->next)
    n++;
  return n;
}

/* Tests the collections and DownloadInstrument. */
static void test_collection(void) {
  riff_writer *w = (riff_writer *)malloc(sizeof(riff_writer));
  IDirectMusic8 *dm = NULL;
  IDirectMusicPort *port = NULL;
  IDirectMusicCollection *coll = NULL;
  IPersistStream *ps = NULL;
  IDirectMusicInstrument *sine = NULL, *kit = NULL, *bad = NULL;
  IDirectMusicDownloadedInstrument *dsine = NULL, *dkit = NULL, *dnone = NULL, *dkit2 = NULL;
  DMUS_PORTPARAMS params;
  DMUS_NOTERANGE range;
  mem_stream ms;
  CLSID clsid;
  WCHAR name[8];
  DWORD patch, size;
  dm_port *p;
  short *f;
  int refs;

  if (!w)
    return;
  size = make_dls(w);
  CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusicCollection, &IID_IDirectMusicCollection,
                              (void **)&coll) == S_OK);
  if (!coll) {
    free(w);
    return;
  }
  CHECK(IDirectMusicCollection_QueryInterface(coll, &IID_IPersistStream, (void **)&ps) == S_OK);
  CHECK(ps->lpVtbl->GetClassID(ps, &clsid) == S_OK &&
        dm_guid_equal(&clsid, &CLSID_DirectMusicCollection));
  /* A stream that is not a DLS file. */
  ms.iface.lpVtbl = &ms_vtbl;
  ms.data = (const BYTE *)"RIFF\4\0\0\0WAVE";
  ms.size = 12;
  ms.at = 0;
  CHECK(ps->lpVtbl->Load(ps, &ms.iface) == DMUS_E_NOTADLSCOL);
  ms.data = w->buf;
  ms.size = size;
  ms.at = 0;
  CHECK(ps->lpVtbl->Load(ps, &ms.iface) == S_OK);
  ps->lpVtbl->Release(ps);

  /* The instruments. */
  CHECK(IDirectMusicCollection_EnumInstrument(coll, 0, &patch, name, 8) == S_OK && patch == 5 &&
        name[0] == 'S' && name[3] == 'e' && name[4] == 0);
  CHECK(IDirectMusicCollection_EnumInstrument(coll, 0, &patch, name, 3) == S_OK && name[2] == 0);
  CHECK(IDirectMusicCollection_EnumInstrument(coll, 1, &patch, NULL, 0) == S_OK &&
        patch == F_INSTRUMENT_DRUMS);
  CHECK(IDirectMusicCollection_EnumInstrument(coll, 2, &patch, NULL, 0) == S_FALSE);
  CHECK(IDirectMusicCollection_GetInstrument(coll, 6, &bad) == DMUS_E_INVALIDPATCH && !bad);
  CHECK(IDirectMusicCollection_GetInstrument(coll, 5, &sine) == S_OK);
  CHECK(IDirectMusicCollection_GetInstrument(coll, F_INSTRUMENT_DRUMS, &kit) == S_OK);
  if (!sine || !kit) {
    IDirectMusicCollection_Release(coll);
    free(w);
    return;
  }
  CHECK(IDirectMusicInstrument_SetPatch(sine, 0x80000000UL | 0x800000UL) == DMUS_E_INVALIDPATCH);
  CHECK(IDirectMusicInstrument_SetPatch(sine, 0x000107) == S_OK); /* bank LSB 1, program 7 */
  CHECK(IDirectMusicInstrument_GetPatch(sine, &patch) == S_OK && patch == 0x000107);

  /* The downloads to a port. */
  CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusic, &IID_IDirectMusic8, (void **)&dm) == S_OK);
  memset(&params, 0, sizeof(params));
  params.dwSize = sizeof(params);
  CHECK(dm && IDirectMusic8_CreatePort(dm, &GUID_NULL_TEST, &params, &port, NULL) == S_OK);
  if (!port) {
    free(w);
    return;
  }
  p = DM_CONTAINER(port, dm_port, iface);
  CHECK(IDirectMusicPort_DownloadInstrument(port, sine, &dsine, NULL, 0) == S_OK && dsine);
  CHECK(port_waves(p, &refs) == 1 && refs == 1);
  CHECK(IDirectMusicPort_DownloadInstrument(port, kit, &dkit, NULL, 0) == S_OK && dkit);
  CHECK(port_waves(p, &refs) == 2);
  IDirectMusicInstrument_Release(kit);

  /* Sine plays at bank LSB 1, program 7. */
  midi(p->synth, 0xB0, 32, 1);
  midi(p->synth, 0xC0, 7, 0);
  midi(p->synth, 0x90, 69, 127);
  f = render(p->synth, RATE / 4);
  CHECK(f && close_to(frequency(f, RATE / 4), 441, 2));
  free(f);
  midi(p->synth, 0x80, 69, 0);
  dm_synth_reset(p->synth);
  /* The kit plays on channel 10: an 8-bit wave and the shared wave. */
  midi(p->synth, 0x99, 36, 127);
  f = render(p->synth, RATE / 10);
  CHECK(f && peak(f, RATE / 10) > 1000);
  free(f);
  dm_synth_reset(p->synth);
  midi(p->synth, 0x99, 38, 127);
  f = render(p->synth, RATE / 4);
  CHECK(f && close_to(frequency(f, RATE / 4), 441, 2)); /* unity note 38 */
  free(f);
  dm_synth_reset(p->synth);

  /* The instruments share the sine wave: it stays until both unload. */
  CHECK(IDirectMusicPort_UnloadInstrument(port, dsine) == S_OK);
  CHECK(port_waves(p, &refs) == 2);
  CHECK(IDirectMusicPort_UnloadInstrument(port, dsine) == DMUS_E_NOT_DOWNLOADED_TO_PORT);
  CHECK(IDirectMusicPort_UnloadInstrument(port, dkit) == S_OK);
  CHECK(port_waves(p, &refs) == 0);
  CHECK(dm_synth_active(p->synth) == 0);

  /* A note range with no region downloads no wave. */
  range.dwLowNote = 40;
  range.dwHighNote = 50;
  CHECK(IDirectMusicCollection_GetInstrument(coll, F_INSTRUMENT_DRUMS, &kit) == S_OK);
  CHECK(IDirectMusicPort_DownloadInstrument(port, kit, &dnone, &range, 1) == S_OK);
  CHECK(port_waves(p, &refs) == 0);
  range.dwLowNote = 30;
  range.dwHighNote = 36;
  CHECK(IDirectMusicPort_DownloadInstrument(port, kit, &dkit2, &range, 1) == S_OK);
  CHECK(port_waves(p, &refs) == 1 && refs == 1);
  IDirectMusicInstrument_Release(kit);
  /* The downloads do not use the collection: release it. */
  CHECK(IDirectMusicCollection_Release(coll) == 1); /* sine keeps it */

  IDirectMusicDownloadedInstrument_Release(dsine);
  IDirectMusicDownloadedInstrument_Release(dkit);
  if (dkit2)
    IDirectMusicDownloadedInstrument_Release(dkit2);
  IDirectMusicDownloadedInstrument_Release(dnone);
  IDirectMusicInstrument_Release(sine); /* the last use of the collection */
  CHECK(IDirectMusicPort_Release(port) == 0);
  CHECK(IDirectMusic8_Release(dm) == 0);
  free(w);
}

/* ---- The performance layer ---- */

/* Writes a Standard MIDI File of one track: a tempo (microseconds a
 * quarter note), 4/4, program 0 and a note of one beat on channel 1.
 * The division is 96 ticks a quarter note. Gives its size. */
static DWORD make_smf(BYTE *f, DWORD tempo) {
  static const BYTE head[] = {'M', 'T', 'h', 'd', 0,   0,   0,   6, 0, 0, 0,
                              1,   0,   96,  'M', 'T', 'r', 'k', 0, 0, 0, 0};
  BYTE *t;
  DWORD n;
  memcpy(f, head, sizeof(head));
  t = f + sizeof(head);
  n = 0;
  /* Tempo, time signature, program, note on. */
  t[n++] = 0, t[n++] = 0xFF, t[n++] = 0x51, t[n++] = 3;
  t[n++] = (BYTE)(tempo >> 16), t[n++] = (BYTE)(tempo >> 8), t[n++] = (BYTE)tempo;
  t[n++] = 0, t[n++] = 0xFF, t[n++] = 0x58, t[n++] = 4;
  t[n++] = 4, t[n++] = 2, t[n++] = 24, t[n++] = 8;
  t[n++] = 0, t[n++] = 0xC0, t[n++] = 0;
  t[n++] = 0, t[n++] = 0x90, t[n++] = 69, t[n++] = 110;
  /* After 96 ticks: note off (running status), end of track. */
  t[n++] = 96, t[n++] = 69, t[n++] = 0;
  t[n++] = 0, t[n++] = 0xFF, t[n++] = 0x2F, t[n++] = 0;
  f[sizeof(head) - 2] = (BYTE)(n >> 8);
  f[sizeof(head) - 1] = (BYTE)n;
  return (DWORD)sizeof(head) + n;
}

/* Copies a byte string to a wide string. */
static void widen(WCHAR *dst, const char *src) {
  while ((*dst++ = (WCHAR)(BYTE)*src++) != 0)
    ;
}

/* The notifications that a performance gave, and the loudest sample. */
typedef struct perf_log {
  int started, stopped, seg_start, seg_end, seg_loop, seg_abort;
  long peak;
} perf_log;

/* Lets the sound play and collects the notifications for ms
 * milliseconds of the master clock, or until the music stops. */
static void run(IDirectMusicPerformance8 *perf, IReferenceClock *clock, perf_log *log, long ms,
                int until_stop) {
  REFERENCE_TIME end = dm_master_time() + (REFERENCE_TIME)ms * 10000;
  while (dm_master_time() < end) {
    DMUS_NOTIFICATION_PMSG *n;
    long frames, pk;
    const short *out;
    play(clock, 256);
    out = (const short *)sgfx_mem_audio_data(&frames);
    pk = frames ? peak(out, frames) : 0;
    if (pk > log->peak)
      log->peak = pk;
    sgfx_mem_audio_clear();
    while (IDirectMusicPerformance8_GetNotificationPMsg(perf, &n) == S_OK) {
      if (dm_guid_equal(&n->guidNotificationType, &GUID_NOTIFICATION_PERFORMANCE)) {
        log->started += n->dwNotificationOption == DMUS_NOTIFICATION_MUSICSTARTED;
        log->stopped += n->dwNotificationOption == DMUS_NOTIFICATION_MUSICSTOPPED;
      } else {
        log->seg_start += n->dwNotificationOption == DMUS_NOTIFICATION_SEGSTART;
        log->seg_end += n->dwNotificationOption == DMUS_NOTIFICATION_SEGEND;
        log->seg_loop += n->dwNotificationOption == DMUS_NOTIFICATION_SEGLOOP;
        log->seg_abort += n->dwNotificationOption == DMUS_NOTIFICATION_SEGABORT;
        CHECK(n->punkUser != NULL);
      }
      IDirectMusicPerformance8_FreePMsg(perf, (DMUS_PMSG *)n);
    }
    if (until_stop && log->stopped)
      break;
  }
}

/* Tests the loader with a file, a memory block and the default
 * collection. Gives a segment of a memory block. */
static IDirectMusicSegment8 *test_loader(IDirectMusicLoader8 *ld, const BYTE *smf, DWORD size) {
  DMUS_OBJECTDESC d;
  IDirectMusicSegment8 *seg = NULL, *fseg = NULL;
  IDirectMusicCollection *gm = NULL, *gm2 = NULL;
  DMUS_TEMPO_PARAM tp;
  MUSIC_TIME len = 0;
  WCHAR name[16];
  FILE *f;

  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(IDirectMusicLoader8_GetObject(ld, &d, &IID_IDirectMusicSegment8, (void **)&seg) ==
        DMUS_E_LOADER_NOCLASSID);
  d.dwValidData = DMUS_OBJ_CLASS | DMUS_OBJ_MEMORY;
  d.guidClass = CLSID_DirectMusicSegment;
  d.pbMemData = (BYTE *)smf;
  d.llMemLength = size;
  CHECK(IDirectMusicLoader8_GetObject(ld, &d, &IID_IDirectMusicSegment8, (void **)&seg) == S_OK);
  if (seg) {
    CHECK(IDirectMusicSegment8_GetLength(seg, &len) == S_OK && len == DMUS_PPQ);
    CHECK(IDirectMusicSegment8_GetParam(seg, &GUID_TempoParam, 0xFFFFFFFF, 0, 0, NULL, &tp) ==
          S_OK);
    CHECK(close_to((long)tp.dblTempo, 120, 1));
  }

  /* A file in the current directory. */
  f = fopen("dmtest.mid", "wb");
  if (f) {
    fwrite(smf, 1, size, f);
    fclose(f);
    widen(name, "dmtest.mid");
    CHECK(IDirectMusicLoader8_LoadObjectFromFile(ld, &CLSID_DirectMusicSegment,
                                                 &IID_IDirectMusicSegment8, name,
                                                 (void **)&fseg) == S_OK);
    if (fseg) {
      IDirectMusicSegment8 *again = NULL;
      CHECK(IDirectMusicSegment8_GetLength(fseg, &len) == S_OK && len == DMUS_PPQ);
      /* The cache gives the same object. */
      CHECK(IDirectMusicLoader8_LoadObjectFromFile(ld, &CLSID_DirectMusicSegment,
                                                   &IID_IDirectMusicSegment8, name,
                                                   (void **)&again) == S_OK &&
            again == fseg);
      if (again)
        IDirectMusicSegment8_Release(again);
      CHECK(IDirectMusicLoader8_ReleaseObjectByUnknown(ld, (IUnknown *)fseg) == S_OK);
      CHECK(IDirectMusicLoader8_ReleaseObjectByUnknown(ld, (IUnknown *)fseg) == S_FALSE);
      CHECK(IDirectMusicSegment8_Release(fseg) == 0);
    }
    remove("dmtest.mid");
  }
  widen(name, "nofile.mid");
  CHECK(IDirectMusicLoader8_LoadObjectFromFile(ld, &CLSID_DirectMusicSegment,
                                               &IID_IDirectMusicSegment8, name,
                                               (void **)&fseg) == DMUS_E_LOADER_FAILEDOPEN);

  /* The default collection is empty: the built-in set plays. */
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwValidData = DMUS_OBJ_OBJECT;
  d.guidObject = GUID_DefaultGMCollection;
  CHECK(IDirectMusicLoader8_GetObject(ld, &d, &IID_IDirectMusicCollection, (void **)&gm) == S_OK);
  CHECK(IDirectMusicLoader8_GetObject(ld, &d, &IID_IDirectMusicCollection, (void **)&gm2) == S_OK &&
        gm2 == gm);
  if (gm) {
    DWORD patch;
    WCHAR iname[DMUS_MAX_NAME];
    CHECK(IDirectMusicCollection_EnumInstrument(gm, 0, &patch, iname, DMUS_MAX_NAME) == S_FALSE);
    if (seg)
      CHECK(IDirectMusicSegment8_SetParam(seg, &GUID_ConnectToDLSCollection, 0xFFFFFFFF, 0, 0,
                                          gm) == S_OK);
    IDirectMusicCollection_Release(gm);
  }
  if (gm2)
    IDirectMusicCollection_Release(gm2);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(IDirectMusicLoader8_EnumObject(ld, &CLSID_DirectMusicCollection, 0, &d) == S_OK &&
        dm_guid_equal(&d.guidObject, &GUID_DefaultGMCollection));
  CHECK(IDirectMusicLoader8_EnumObject(ld, &CLSID_DirectMusicCollection, 1, &d) == S_FALSE);
  return seg;
}

/* Tests the performance: a segment plays to its end, a segment loops
 * until a stop, a note of SendPMsg, the times and the global values. */
static void test_performance(void) {
  IDirectMusicLoader8 *ld = NULL;
  IDirectMusicPerformance8 *perf = NULL;
  IDirectMusicPerformance *perf7 = NULL;
  IDirectMusicSegment8 *seg = NULL;
  IDirectMusicSegmentState8 *state = NULL;
  IDirectMusicAudioPath *path = NULL;
  IDirectMusicPort *port = NULL;
  IReferenceClock *clock = NULL;
  DMUS_NOTE_PMSG *note = NULL;
  DMUS_TIMESIGNATURE ts;
  REFERENCE_TIME r0 = 0, r1 = 0, rq = 0, now = 0;
  MUSIC_TIME mt;
  perf_log log;
  BYTE smf[128];
  DWORD size = make_smf(smf, 500000), group = 0, mch = 9;
  long vol;
  float tempo;
  WORD measure;
  BYTE beat, grid;
  short offset;
  GUID g;

  CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusicLoader, &IID_IDirectMusicLoader8, (void **)&ld) ==
        S_OK);
  CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusicPerformance, &IID_IDirectMusicPerformance8,
                              (void **)&perf) == S_OK);
  if (!ld || !perf)
    return;
  seg = test_loader(ld, smf, size);
  CHECK(IDirectMusicPerformance8_PlaySegmentEx(perf, (IUnknown *)seg, NULL, NULL, 0, 0, NULL, NULL,
                                               NULL) == DMUS_E_NOT_INIT);
  CHECK(IDirectMusicPerformance8_InitAudio(
            perf, NULL, NULL, NULL, DMUS_APATH_SHARED_STEREOPLUSREVERB, 64, 0, NULL) == S_OK);
  CHECK(IDirectMusicPerformance8_InitAudio(perf, NULL, NULL, NULL,
                                           DMUS_APATH_SHARED_STEREOPLUSREVERB, 64, 0,
                                           NULL) == DMUS_E_ALREADY_INITED);
  CHECK(IDirectMusicPerformance8_QueryInterface(perf, &IID_IDirectMusicPerformance,
                                                (void **)&perf7) == S_OK);
  CHECK(IDirectMusicPerformance8_GetDefaultAudioPath(perf, &path) == S_OK && path);
  CHECK(IDirectMusicPerformance8_PChannelInfo(perf, 63, &port, &group, &mch) == S_OK &&
        group == 4 && mch == 15);
  CHECK(IDirectMusicPerformance8_PChannelInfo(perf, 64, NULL, NULL, NULL) == E_INVALIDARG);
  if (path)
    CHECK(IDirectMusicAudioPath_SetVolume(path, 1, 0) == E_INVALIDARG);
  CHECK(IDirectMusicPerformance8_AddNotificationType(perf, &GUID_NOTIFICATION_SEGMENT) == S_OK);
  CHECK(IDirectMusicPerformance8_AddNotificationType(perf, &GUID_NOTIFICATION_PERFORMANCE) == S_OK);
  {
    IDirectMusic8 *dm = NULL;
    /* The master clock of the DirectMusic object of the port. */
    CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusic, &IID_IDirectMusic8, (void **)&dm) == S_OK);
    if (dm) {
      CHECK(IDirectMusic8_GetMasterClock(dm, &g, &clock) == S_OK);
      IDirectMusic8_Release(dm);
    }
  }
  if (!seg || !clock || !port || !perf7)
    goto done;
  sgfx_mem_audio_play(1L << 20);
  sgfx_mem_audio_clear();

  /* The segment plays to its end. */
  CHECK(IDirectMusicSegment8_Download(seg, (IUnknown *)perf) == S_OK);
  CHECK(IDirectMusicPerformance8_PlaySegmentEx(perf, (IUnknown *)seg, NULL, NULL, 0, 0,
                                               (IDirectMusicSegmentState **)&state, NULL,
                                               NULL) == S_OK);
  memset(&log, 0, sizeof(log));
  run(perf, clock, &log, 3000, 1);
  CHECK(log.started == 1 && log.seg_start == 1 && log.seg_end == 1 && log.stopped == 1);
  CHECK(log.seg_loop == 0 && log.seg_abort == 0);
  CHECK(log.peak > 1000);
  CHECK(IDirectMusicPerformance8_IsPlaying(perf, (IDirectMusicSegment *)seg, NULL) == S_FALSE);
  if (state)
    state->lpVtbl->Release(state);

  /* The segment loops until a stop. */
  CHECK(IDirectMusicSegment8_SetRepeats(seg, DMUS_SEG_REPEAT_INFINITE) == S_OK);
  CHECK(IDirectMusicPerformance_PlaySegment(perf7, (IDirectMusicSegment *)seg, 0, 0, NULL) == S_OK);
  memset(&log, 0, sizeof(log));
  run(perf, clock, &log, 1400, 0);
  CHECK(log.seg_start == 1 && log.seg_loop >= 1 && log.seg_end == 0);
  CHECK(IDirectMusicPerformance8_IsPlaying(perf, (IDirectMusicSegment *)seg, NULL) == S_OK);
  CHECK(IDirectMusicPerformance8_GetTime(perf, &now, &mt) == S_OK);
  CHECK(IDirectMusicPerformance8_StopEx(perf, (IUnknown *)seg, 0, 0) == S_OK);
  run(perf, clock, &log, 3000, 1);
  CHECK(log.seg_abort == 1 && log.stopped == 1 && log.seg_end == 0);

  /* A note of SendPMsg. */
  CHECK(IDirectMusicPerformance8_AllocPMsg(perf, sizeof(DMUS_NOTE_PMSG), (DMUS_PMSG **)&note) ==
        S_OK);
  if (note) {
    note->dwFlags = DMUS_PMSGF_REFTIME;
    note->dwType = DMUS_PMSGT_NOTE;
    note->dwPChannel = 0;
    note->bMidiValue = 72;
    note->bVelocity = 120;
    note->mtDuration = DMUS_PPQ / 2;
    CHECK(IDirectMusicPerformance8_SendPMsg(perf, (DMUS_PMSG *)note) == S_OK);
    memset(&log, 0, sizeof(log));
    run(perf, clock, &log, 500, 0);
    CHECK(log.peak > 1000);
  }

  /* The times: 120 beats a minute. */
  CHECK(IDirectMusicPerformance8_GetQueueTime(perf, &rq) == S_OK);
  CHECK(IDirectMusicPerformance8_GetTime(perf, &now, NULL) == S_OK && rq > now);
  CHECK(IDirectMusicPerformance8_ReferenceToMusicTime(perf, rq, &mt) == S_OK);
  CHECK(IDirectMusicPerformance8_MusicToReferenceTime(perf, mt, &r0) == S_OK);
  CHECK(IDirectMusicPerformance8_MusicToReferenceTime(perf, mt + DMUS_PPQ, &r1) == S_OK);
  CHECK(close_to((long)((r1 - r0) / 10000), 500, 1));
  CHECK(IDirectMusicPerformance8_GetResolvedTime(perf, rq, &r0, DMUS_TIME_RESOLVE_MEASURE) ==
            S_OK &&
        r0 >= rq);
  memset(&ts, 0, sizeof(ts));
  ts.bBeatsPerMeasure = 3;
  ts.bBeat = 4;
  ts.wGridsPerBeat = 2;
  CHECK(IDirectMusicPerformance8_RhythmToTime(perf, 2, 1, 1, 5, &ts, &mt) == S_OK &&
        mt == 2 * 3 * DMUS_PPQ + DMUS_PPQ + DMUS_PPQ / 2 + 5);
  CHECK(IDirectMusicPerformance8_TimeToRhythm(perf, mt, &ts, &measure, &beat, &grid, &offset) ==
        S_OK);
  CHECK(measure == 2 && beat == 1 && grid == 1 && offset == 5);

  /* The global values. */
  tempo = 2.0f;
  CHECK(IDirectMusicPerformance8_SetGlobalParam(perf, &GUID_PerfMasterTempo, &tempo,
                                                sizeof(tempo)) == S_OK);
  tempo = 0;
  CHECK(IDirectMusicPerformance8_GetGlobalParam(perf, &GUID_PerfMasterTempo, &tempo,
                                                sizeof(tempo)) == S_OK &&
        tempo == 2.0f);
  CHECK(IDirectMusicPerformance8_GetQueueTime(perf, &rq) == S_OK);
  CHECK(IDirectMusicPerformance8_ReferenceToMusicTime(perf, rq + 10000000, &mt) == S_OK);
  CHECK(IDirectMusicPerformance8_MusicToReferenceTime(perf, mt, &r0) == S_OK);
  CHECK(IDirectMusicPerformance8_MusicToReferenceTime(perf, mt + DMUS_PPQ, &r1) == S_OK);
  CHECK(close_to((long)((r1 - r0) / 10000), 250, 1));
  vol = -600;
  CHECK(IDirectMusicPerformance8_SetGlobalParam(perf, &GUID_PerfMasterVolume, &vol, sizeof(vol)) ==
        S_OK);
  {
    dm_port *p = dm_port_of(port);
    CHECK(p && p->synth->master > 12000 && p->synth->master < 20000);
  }

done:
  if (clock)
    IReferenceClock_Release(clock);
  if (port)
    IDirectMusicPort_Release(port);
  if (path)
    IDirectMusicAudioPath_Release(path);
  if (perf7)
    IDirectMusicPerformance_Release(perf7);
  CHECK(IDirectMusicPerformance8_CloseDown(perf) == S_OK);
  CHECK(IDirectMusicPerformance8_Release(perf) == 0);
  CHECK(IDirectMusicLoader8_Release(ld) == 0);
  if (seg)
    CHECK(IDirectMusicSegment8_Release(seg) == 0);
}

int main(void) {
  test_numbers();
  test_builtin();
  test_downloads();
  test_port();
  test_collection();
  test_performance();
  return DONE("dmusic");
}
