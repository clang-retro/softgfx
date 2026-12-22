/* dmusic_test.c - tests of DirectMusic: the synthesizer, the downloads
 * of DLS instruments and waves, the buffers, the clocks and the port
 * with the test sound device of the memory back end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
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

  CHECK(SgfxDirectMusicCreate(&CLSID_DirectMusicCollection, &IID_IDirectMusic, (void **)&dm) ==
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

int main(void) {
  test_numbers();
  test_builtin();
  test_downloads();
  test_port();
  return DONE("dmusic");
}
