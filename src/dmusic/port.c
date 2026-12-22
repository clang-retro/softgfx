/* port.c - the port of the software synthesizer (IDirectMusicPort and
 * IDirectMusicPortDownload).
 *
 * The port keeps the events of PlayBuffer in time order. Before each
 * mix, DirectSound calls dm_fill_ports: each active port renders its
 * synthesizer into its DirectSound buffer until it is about
 * FILL_AHEAD_MS in front of the mix position, and plays the events at
 * their frames on the way.
 *
 * The frame of an event time t is anchor_frame + (t - anchor_time) *
 * rate. The anchor is a frame that the buffer played and the time of
 * the master clock at that frame. When the sound device and the master
 * clock differ by more than RESYNC_MS, the port sets the anchor again.
 * The port plays an event that is late at once.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "../dsound/dsound_int.h"
#include "dmusic_int.h"

/* The sound in front of the mix position of DirectSound. */
#define FILL_AHEAD_MS (DS_LATENCY_MS + 40)
/* The largest difference of the sound device and the master clock. */
#define RESYNC_MS 100
/* The length of the DirectSound buffer. */
#define BUFFER_MS 500
/* The frames that the port renders at one time. */
#define RENDER_FRAMES (DM_BLOCK * 8)

/* The default and the largest parameters. */
#define DEFAULT_VOICES 32
#define DEFAULT_RATE 22050

static dm_port *ports; /* all the ports */

#define PORT(p) DM_CONTAINER(p, dm_port, iface)
#define PORT_DL(p) DM_CONTAINER(p, dm_port, idl)

void dm_enter(void) { ds_enter(); }

HRESULT dm_leave(HRESULT hr) { return ds_leave(hr); }

/* Gives the time of the master clock of the DirectMusic object of a
 * port. */
static REFERENCE_TIME port_now(dm_port *p) {
  REFERENCE_TIME t;
  if (p->dm && p->dm->external && IReferenceClock_GetTime(p->dm->external, &t) == S_OK)
    return t;
  return dm_master_time();
}

/* The frames of a time span at the rate of a port. */
static long long span_frames(const dm_port *p, REFERENCE_TIME t) {
  return t * (long long)p->params.dwSampleRate / 10000000;
}

REFERENCE_TIME dm_port_latency(dm_port *p) {
  if (!p->active)
    return port_now(p);
  return p->anchor_time +
         (REFERENCE_TIME)(long)(p->written - p->anchor_frame) * 10000000 / p->params.dwSampleRate;
}

/* Gives the frame of a time. */
static long long frame_of(const dm_port *p, REFERENCE_TIME t) {
  return (long long)p->anchor_frame + span_frames(p, t - p->anchor_time);
}

/* Sets the anchor again when the frames that the buffer played and the
 * master clock differ too much. */
static void resync(dm_port *p, REFERENCE_TIME now) {
  long long d = frame_of(p, now) - (long long)p->played;
  if (d < 0)
    d = -d;
  if (d > (long long)p->params.dwSampleRate * RESYNC_MS / 1000) {
    p->anchor_time = now;
    p->anchor_frame = p->played;
  }
}

/* The time function of the latency clock. */
static REFERENCE_TIME latency_now(dm_clock *c) {
  return c->port ? dm_port_latency(c->port) : dm_master_time();
}

/* Plays the events of a port up to a frame. */
static void play_events(dm_port *p, unsigned long frame) {
  while (p->events) {
    dm_event *e = p->events;
    if (frame_of(p, e->time) > (long long)frame)
      break;
    p->events = e->next;
    dm_synth_midi(p->synth, (int)e->group, e->data, e->len);
    free(e);
  }
}

/* Writes frames of the synthesizer into the DirectSound buffer of a
 * port until it is FILL_AHEAD_MS in front of the mix position. */
static void fill_port(dm_port *p) {
  ds_buffer *b;
  DWORD play, write, frame_bytes = 4, size;
  unsigned long mixed, target;
  REFERENCE_TIME now;
  if (!p->active || !p->dsb)
    return;
  b = ds_buffer_of(p->dsb);
  size = p->dsb_bytes;
  ds_cursors(b, &play, &write);
  p->played += ((play + size - p->last_play) % size) / frame_bytes;
  p->last_play = play;
  mixed = p->played + ((write + size - play) % size) / frame_bytes;
  /* The mixer passed the frames of the port: start again at the mixer. */
  if ((long)(p->written - mixed) < 0) {
    p->written = mixed;
    p->write = write;
  }
  target = mixed + (unsigned long)p->params.dwSampleRate * FILL_AHEAD_MS / 1000;
  now = port_now(p);
  resync(p, now);
  while ((long)(target - p->written) > 0) {
    long n = (long)(target - p->written), room = (long)((size - p->write) / frame_bytes);
    if (n > RENDER_FRAMES)
      n = RENDER_FRAMES;
    if (n > room)
      n = room;
    /* Play the events of the first frame, then render to the next
     * event, which is at least one block later. */
    play_events(p, p->written);
    if (p->events) {
      long long at = frame_of(p, p->events->time) - (long long)p->written;
      if (at < n)
        n = at < DM_BLOCK ? DM_BLOCK : (long)at;
      if (n > room)
        n = room;
    }
    dm_synth_render(p->synth, p->frames, n);
    memcpy(b->data->bytes + p->write, p->frames, (size_t)n * frame_bytes);
    p->write = (p->write + (DWORD)n * frame_bytes) % size;
    p->written += (unsigned long)n;
  }
}

void (*dm_before_fill)(void);

/* Fills each active port. DirectSound calls it before each mix. The
 * performances send their events first. */
static void dm_fill_ports(void) {
  dm_port *p;
  if (dm_before_fill)
    dm_before_fill();
  for (p = ports; p; p = p->next_port)
    fill_port(p);
}

/* Makes the DirectSound buffer of a port and starts it. */
static HRESULT port_start(dm_port *p) {
  WAVEFORMATEX f;
  DSBUFFERDESC d;
  HRESULT hr;
  if (!p->ds) {
    if (p->dm && p->dm->ds) {
      p->ds = p->dm->ds;
      IDirectSound_AddRef(p->ds);
    } else {
      /* No DirectSound object: the port makes its own. */
      if (DirectSoundCreate(NULL, &p->ds, NULL) != DS_OK)
        return DMUS_E_DSOUND_NOT_SET;
      IDirectSound_SetCooperativeLevel(p->ds, (HWND)0, DSSCL_NORMAL);
    }
  }
  if (!p->dsb) {
    memset(&f, 0, sizeof(f));
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = 2;
    f.nSamplesPerSec = p->params.dwSampleRate;
    f.wBitsPerSample = 16;
    f.nBlockAlign = 4;
    f.nAvgBytesPerSec = f.nSamplesPerSec * 4;
    memset(&d, 0, sizeof(d));
    d.dwSize = sizeof(d);
    d.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_GLOBALFOCUS;
    d.dwBufferBytes = p->params.dwSampleRate * BUFFER_MS / 1000 * 4;
    d.lpwfxFormat = &f;
    hr = IDirectSound_CreateSoundBuffer(p->ds, &d, &p->dsb, NULL);
    if (hr != DS_OK)
      return hr;
    p->dsb_bytes = d.dwBufferBytes;
  }
  memset(ds_buffer_of(p->dsb)->data->bytes, 0, p->dsb_bytes);
  p->write = p->last_play = 0;
  p->written = p->played = 0;
  p->anchor_frame = 0;
  p->anchor_time = port_now(p);
  IDirectSoundBuffer_SetCurrentPosition(p->dsb, 0);
  p->active = 1;
  fill_port(p);
  return IDirectSoundBuffer_Play(p->dsb, 0, 0, DSBPLAY_LOOPING);
}

/* Stops a port and its voices. */
static void port_stop(dm_port *p) {
  if (!p->active)
    return;
  p->active = 0;
  if (p->dsb)
    IDirectSoundBuffer_Stop(p->dsb);
  dm_synth_reset(p->synth);
  while (p->events) {
    dm_event *e = p->events;
    p->events = e->next;
    free(e);
  }
}

/* ---- IDirectMusicPort ---- */

static HRESULT STDMETHODCALLTYPE port_QueryInterface(IDirectMusicPort FAR *This, REFIID iid,
                                                     LPVOID FAR *out) {
  dm_port *p = PORT(This);
  if (!out)
    return E_POINTER;
  if (dm_guid_equal(iid, &dm_iid_unknown) || dm_guid_equal(iid, &IID_IDirectMusicPort))
    *out = &p->iface;
  else if (dm_guid_equal(iid, &IID_IDirectMusicPortDownload))
    *out = &p->idl;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  p->ref++;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE port_AddRef(IDirectMusicPort FAR *This) { return ++PORT(This)->ref; }

static ULONG STDMETHODCALLTYPE port_Release(IDirectMusicPort FAR *This) {
  dm_port *p = PORT(This), **pp;
  ULONG n;
  dm_enter();
  n = --p->ref;
  if (n) {
    dm_leave(S_OK);
    return n;
  }
  port_stop(p);
  for (pp = &ports; *pp; pp = &(*pp)->next_port)
    if (*pp == p) {
      *pp = p->next_port;
      break;
    }
  if (!ports)
    ds_before_mix = NULL;
  while (p->downloads) {
    dm_download *d = p->downloads;
    p->downloads = d->next;
    d->loaded = 0;
    IDirectMusicDownload_Release(&d->iface);
  }
  dm_port_free_waves(p);
  if (p->dsb)
    IDirectSoundBuffer_Release(p->dsb);
  if (p->ds)
    IDirectSound_Release(p->ds);
  if (p->latency) {
    p->latency->port = NULL;
    IReferenceClock_Release(&p->latency->iface);
  }
  dm_synth_free(p->synth);
  if (p->dm)
    IDirectMusic8_Release(&p->dm->iface);
  free(p->frames);
  free(p);
  dm_leave(S_OK);
  return 0;
}

HRESULT dm_port_queue(dm_port *p, REFERENCE_TIME t, DWORD group, const BYTE *data, DWORD n) {
  dm_event *e = (dm_event *)malloc(sizeof(dm_event) + (n > 4 ? n - 4 : 0)), **pp;
  if (!e)
    return E_OUTOFMEMORY;
  e->time = t;
  e->group = group;
  e->len = n;
  memcpy(e->data, data, n);
  /* Keep the order of time; an event goes after the events at its time. */
  for (pp = &p->events; *pp && (*pp)->time <= t; pp = &(*pp)->next)
    ;
  e->next = *pp;
  *pp = e;
  return S_OK;
}

void dm_port_flush(dm_port *p, REFERENCE_TIME from) {
  dm_event **pp = &p->events;
  while (*pp && (*pp)->time < from)
    pp = &(*pp)->next;
  while (*pp) {
    dm_event *e = *pp;
    *pp = e->next;
    free(e);
  }
}

static HRESULT STDMETHODCALLTYPE port_PlayBuffer(IDirectMusicPort FAR *This,
                                                 LPDIRECTMUSICBUFFER buf) {
  dm_port *p = PORT(This);
  const BYTE *data;
  DWORD size, at = 0;
  REFERENCE_TIME start;
  if (!buf)
    return E_POINTER;
  if (!dm_buffer_data(buf, &data, &size, &start))
    return E_INVALIDARG;
  dm_enter();
  if (!p->active)
    return dm_leave(DMUS_E_SYNTHINACTIVE);
  while (at + sizeof(DMUS_EVENTHEADER) <= size) {
    const DMUS_EVENTHEADER *h = (const DMUS_EVENTHEADER *)(const void *)(data + at);
    DWORD n = h->cbEvent;
    if (n > size - at - sizeof(*h))
      break;
    if (FAILED(dm_port_queue(p, start + h->rtDelta, h->dwChannelGroup, (const BYTE *)(h + 1), n)))
      return dm_leave(E_OUTOFMEMORY);
    at += DMUS_EVENT_SIZE(n);
  }
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE port_SetReadNotificationHandle(IDirectMusicPort FAR *This,
                                                                HANDLE event) {
  (void)This, (void)event;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE port_Read(IDirectMusicPort FAR *This, LPDIRECTMUSICBUFFER buf) {
  (void)This, (void)buf;
  return DMUS_E_PORT_NOT_CAPTURE;
}

static HRESULT STDMETHODCALLTYPE port_DownloadInstrument(
    IDirectMusicPort FAR *This, IDirectMusicInstrument FAR *inst,
    IDirectMusicDownloadedInstrument FAR *FAR *out, DMUS_NOTERANGE FAR *ranges, DWORD n) {
  return dm_port_download_instrument(PORT(This), inst, out, ranges, n);
}

static HRESULT STDMETHODCALLTYPE port_UnloadInstrument(IDirectMusicPort FAR *This,
                                                       IDirectMusicDownloadedInstrument FAR *inst) {
  return dm_port_unload_instrument(PORT(This), inst);
}

static HRESULT STDMETHODCALLTYPE port_GetLatencyClock(IDirectMusicPort FAR *This,
                                                      IReferenceClock FAR *FAR *out) {
  dm_port *p = PORT(This);
  if (!out)
    return E_POINTER;
  IReferenceClock_AddRef(&p->latency->iface);
  *out = &p->latency->iface;
  return S_OK;
}

/* Gives a peak (0 to 32767) in 1/100 dB below full scale. */
static LONG peak_db(long peak) {
  long lo = 0, hi = 960;
  if (peak <= 0)
    return -9600;
  while (lo < hi) {
    long mid = (lo + hi) / 2;
    if (dm_cb_gain(mid) > peak)
      lo = mid + 1;
    else
      hi = mid;
  }
  return (LONG)(-lo * 10);
}

static HRESULT STDMETHODCALLTYPE port_GetRunningStats(IDirectMusicPort FAR *This,
                                                      LPDMUS_SYNTHSTATS st) {
  dm_port *p = PORT(This);
  if (!st)
    return E_POINTER;
  if (st->dwSize != sizeof(DMUS_SYNTHSTATS) && st->dwSize != sizeof(DMUS_SYNTHSTATS8))
    return E_INVALIDARG;
  dm_enter();
  if (!p->active)
    return dm_leave(DMUS_E_SYNTHINACTIVE);
  st->dwValidStats = DMUS_SYNTHSTATS_VOICES | DMUS_SYNTHSTATS_LOST_NOTES |
                     DMUS_SYNTHSTATS_PEAK_VOLUME | DMUS_SYNTHSTATS_FREE_MEMORY;
  st->dwVoices = (DWORD)dm_synth_active(p->synth);
  st->dwTotalCPU = st->dwCPUPerVoice = 0;
  st->dwLostNotes = p->synth->lost;
  st->dwFreeMemory = DMUS_SYNTHSTATS_SYSTEMMEMORY;
  st->lPeakVolume = peak_db(p->synth->peak);
  if (st->dwSize == sizeof(DMUS_SYNTHSTATS8))
    ((DMUS_SYNTHSTATS8 *)st)->dwSynthMemUse = 0;
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE port_Compact(IDirectMusicPort FAR *This) {
  (void)This;
  return S_OK;
}

void dm_port_caps(DMUS_PORTCAPS *caps) {
  static const char name[] = "softgfx Software Synthesizer";
  int i;
  memset(caps, 0, sizeof(*caps));
  caps->dwSize = sizeof(*caps);
  caps->dwFlags = DMUS_PC_DLS | DMUS_PC_DLS2 | DMUS_PC_SOFTWARESYNTH | DMUS_PC_DIRECTSOUND |
                  DMUS_PC_GMINHARDWARE;
  caps->guidPort = GUID_SgfxSynthPort;
  caps->dwClass = DMUS_PC_OUTPUTCLASS;
  caps->dwType = DMUS_PORT_USER_MODE_SYNTH;
  caps->dwMemorySize = DMUS_PC_SYSTEMMEMORY;
  caps->dwMaxChannelGroups = DM_MAX_GROUPS;
  caps->dwMaxVoices = DM_MAX_VOICES;
  caps->dwMaxAudioChannels = 2;
  caps->dwEffectFlags = DMUS_EFFECT_NONE;
  for (i = 0; name[i]; i++)
    caps->wszDescription[i] = (WCHAR)name[i];
}

static HRESULT STDMETHODCALLTYPE port_GetCaps(IDirectMusicPort FAR *This, LPDMUS_PORTCAPS caps) {
  (void)This;
  if (!caps)
    return E_POINTER;
  if (caps->dwSize != sizeof(*caps))
    return E_INVALIDARG;
  dm_port_caps(caps);
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE port_DeviceIoControl(IDirectMusicPort FAR *This, DWORD code,
                                                      LPVOID in, DWORD nin, LPVOID out, DWORD nout,
                                                      LPDWORD ret, LPOVERLAPPED ov) {
  (void)This, (void)code, (void)in, (void)nin, (void)out, (void)nout, (void)ret, (void)ov;
  return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE port_SetNumChannelGroups(IDirectMusicPort FAR *This, DWORD n) {
  dm_port *p = PORT(This);
  HRESULT hr = S_OK;
  if (!n || n > DM_MAX_GROUPS)
    return E_INVALIDARG;
  dm_enter();
  if (!dm_synth_set_groups(p->synth, (int)n))
    hr = E_OUTOFMEMORY;
  else
    p->params.dwChannelGroups = n;
  return dm_leave(hr);
}

static HRESULT STDMETHODCALLTYPE port_GetNumChannelGroups(IDirectMusicPort FAR *This, LPDWORD n) {
  if (!n)
    return E_POINTER;
  *n = PORT(This)->params.dwChannelGroups;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE port_Activate(IDirectMusicPort FAR *This, BOOL on) {
  dm_port *p = PORT(This);
  HRESULT hr = S_OK;
  dm_enter();
  if (on && p->active)
    hr = S_FALSE;
  else if (on)
    hr = port_start(p);
  else if (!p->active)
    hr = S_FALSE;
  else
    port_stop(p);
  return dm_leave(hr);
}

/* Gives the channel of a group and a channel number, or NULL. */
static dm_channel *channel(dm_port *p, DWORD group, DWORD chan) {
  if (!group || group > (DWORD)p->synth->ngroups || chan > 15)
    return NULL;
  return &p->synth->chans[(group - 1) * 16 + chan];
}

static HRESULT STDMETHODCALLTYPE port_SetChannelPriority(IDirectMusicPort FAR *This, DWORD group,
                                                         DWORD chan, DWORD priority) {
  dm_channel *c;
  dm_enter();
  c = channel(PORT(This), group, chan);
  if (!c)
    return dm_leave(E_INVALIDARG);
  c->priority = priority;
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE port_GetChannelPriority(IDirectMusicPort FAR *This, DWORD group,
                                                         DWORD chan, LPDWORD priority) {
  dm_channel *c;
  if (!priority)
    return E_POINTER;
  dm_enter();
  c = channel(PORT(This), group, chan);
  if (!c)
    return dm_leave(E_INVALIDARG);
  *priority = c->priority;
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE port_SetDirectSound(IDirectMusicPort FAR *This, LPDIRECTSOUND ds,
                                                     LPDIRECTSOUNDBUFFER dsb) {
  dm_port *p = PORT(This);
  dm_enter();
  if (p->active)
    return dm_leave(DMUS_E_SYNTHACTIVE);
  if (dsb)
    return dm_leave(DMUS_E_WAVEFORMATNOTSUPPORTED); /* the port makes its buffer */
  if (p->dsb) {
    IDirectSoundBuffer_Release(p->dsb);
    p->dsb = NULL;
  }
  if (p->ds)
    IDirectSound_Release(p->ds);
  p->ds = ds;
  if (ds)
    IDirectSound_AddRef(ds);
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE port_GetFormat(IDirectMusicPort FAR *This, LPWAVEFORMATEX wfx,
                                                LPDWORD wfx_size, LPDWORD buf_size) {
  dm_port *p = PORT(This);
  WAVEFORMATEX f;
  if (!wfx_size)
    return E_POINTER;
  memset(&f, 0, sizeof(f));
  f.wFormatTag = WAVE_FORMAT_PCM;
  f.nChannels = 2;
  f.nSamplesPerSec = p->params.dwSampleRate;
  f.wBitsPerSample = 16;
  f.nBlockAlign = 4;
  f.nAvgBytesPerSec = f.nSamplesPerSec * 4;
  if (buf_size)
    *buf_size = p->params.dwSampleRate * BUFFER_MS / 1000 * 4;
  if (!wfx) {
    *wfx_size = sizeof(f);
    return S_OK;
  }
  if (*wfx_size < sizeof(f))
    return DMUS_E_INSUFFICIENTBUFFER;
  memcpy(wfx, &f, sizeof(f));
  *wfx_size = sizeof(f);
  return S_OK;
}

static const IDirectMusicPortVtbl port_vtbl = {
    port_QueryInterface,
    port_AddRef,
    port_Release,
    port_PlayBuffer,
    port_SetReadNotificationHandle,
    port_Read,
    port_DownloadInstrument,
    port_UnloadInstrument,
    port_GetLatencyClock,
    port_GetRunningStats,
    port_Compact,
    port_GetCaps,
    port_DeviceIoControl,
    port_SetNumChannelGroups,
    port_GetNumChannelGroups,
    port_Activate,
    port_SetChannelPriority,
    port_GetChannelPriority,
    port_SetDirectSound,
    port_GetFormat,
};

/* ---- IDirectMusicDownload ---- */

#define DL(p) DM_CONTAINER(p, dm_download, iface)

static HRESULT STDMETHODCALLTYPE dl_QueryInterface(IDirectMusicDownload FAR *This, REFIID iid,
                                                   LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (!dm_guid_equal(iid, &dm_iid_unknown) && !dm_guid_equal(iid, &IID_IDirectMusicDownload)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  DL(This)->ref++;
  *out = This;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE dl_AddRef(IDirectMusicDownload FAR *This) { return ++DL(This)->ref; }

static ULONG STDMETHODCALLTYPE dl_Release(IDirectMusicDownload FAR *This) {
  dm_download *d = DL(This);
  ULONG n = --d->ref;
  if (!n) {
    free(d->data);
    free(d);
  }
  return n;
}

static HRESULT STDMETHODCALLTYPE dl_GetBuffer(IDirectMusicDownload FAR *This, void FAR *FAR *data,
                                              DWORD FAR *size) {
  dm_download *d = DL(This);
  if (!data || !size)
    return E_POINTER;
  *data = d->data;
  *size = d->size;
  return S_OK;
}

static const IDirectMusicDownloadVtbl download_vtbl = {
    dl_QueryInterface,
    dl_AddRef,
    dl_Release,
    dl_GetBuffer,
};

/* ---- IDirectMusicPortDownload ---- */

static HRESULT STDMETHODCALLTYPE pdl_QueryInterface(IDirectMusicPortDownload FAR *This, REFIID iid,
                                                    LPVOID FAR *out) {
  return port_QueryInterface(&PORT_DL(This)->iface, iid, out);
}

static ULONG STDMETHODCALLTYPE pdl_AddRef(IDirectMusicPortDownload FAR *This) {
  return port_AddRef(&PORT_DL(This)->iface);
}

static ULONG STDMETHODCALLTYPE pdl_Release(IDirectMusicPortDownload FAR *This) {
  return port_Release(&PORT_DL(This)->iface);
}

static HRESULT STDMETHODCALLTYPE pdl_GetBuffer(IDirectMusicPortDownload FAR *This, DWORD id,
                                               IDirectMusicDownload FAR *FAR *out) {
  dm_port *p = PORT_DL(This);
  dm_download *d;
  if (!out)
    return E_POINTER;
  dm_enter();
  for (d = p->downloads; d; d = d->next)
    if (d->id == id) {
      d->ref++;
      *out = &d->iface;
      return dm_leave(S_OK);
    }
  *out = NULL;
  return dm_leave(DMUS_E_NOT_DOWNLOADED_TO_PORT);
}

static HRESULT STDMETHODCALLTYPE pdl_AllocateBuffer(IDirectMusicPortDownload FAR *This, DWORD size,
                                                    IDirectMusicDownload FAR *FAR *out) {
  dm_download *d;
  (void)This;
  if (!out)
    return E_POINTER;
  if (!size)
    return E_INVALIDARG;
  d = (dm_download *)calloc(1, sizeof(*d));
  if (!d || !(d->data = calloc(1, size))) {
    free(d);
    return E_OUTOFMEMORY;
  }
  d->iface.lpVtbl = (void *)&download_vtbl; /* const in some headers only */
  d->ref = 1;
  d->size = size;
  *out = &d->iface;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE pdl_GetDLId(IDirectMusicPortDownload FAR *This, DWORD FAR *start,
                                             DWORD count) {
  dm_port *p = PORT_DL(This);
  if (!start)
    return E_POINTER;
  dm_enter();
  *start = p->next_id;
  p->next_id += count;
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE pdl_GetAppend(IDirectMusicPortDownload FAR *This,
                                               DWORD FAR *append) {
  (void)This;
  if (!append)
    return E_POINTER;
  *append = 0; /* the synthesizer needs no bytes after a wave */
  return S_OK;
}

/* Gives the download of a pointer of softgfx, or NULL. */
static dm_download *download_of(IDirectMusicDownload *p) {
  return p && (const void *)p->lpVtbl == (const void *)&download_vtbl ? DL(p) : NULL;
}

static HRESULT STDMETHODCALLTYPE pdl_Download(IDirectMusicPortDownload FAR *This,
                                              IDirectMusicDownload FAR *pd) {
  dm_port *p = PORT_DL(This);
  dm_download *d = download_of(pd);
  HRESULT hr;
  if (!d)
    return E_POINTER;
  dm_enter();
  if (d->loaded)
    return dm_leave(DMUS_E_ALREADY_DOWNLOADED);
  hr = dm_synth_download(p->synth, d->data, d->size);
  if (FAILED(hr))
    return dm_leave(hr);
  d->id = ((const DMUS_DOWNLOADINFO *)d->data)->dwDLId;
  d->loaded = 1;
  d->ref++;
  d->next = p->downloads;
  p->downloads = d;
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE pdl_Unload(IDirectMusicPortDownload FAR *This,
                                            IDirectMusicDownload FAR *pd) {
  dm_port *p = PORT_DL(This);
  dm_download *d = download_of(pd), **pp;
  if (!d)
    return E_POINTER;
  dm_enter();
  for (pp = &p->downloads; *pp; pp = &(*pp)->next)
    if (*pp == d) {
      *pp = d->next;
      dm_synth_unload(p->synth, d->id);
      d->loaded = 0;
      IDirectMusicDownload_Release(&d->iface);
      return dm_leave(S_OK);
    }
  return dm_leave(DMUS_E_NOT_DOWNLOADED_TO_PORT);
}

static const IDirectMusicPortDownloadVtbl port_download_vtbl = {
    pdl_QueryInterface, pdl_AddRef,    pdl_Release,  pdl_GetBuffer, pdl_AllocateBuffer,
    pdl_GetDLId,        pdl_GetAppend, pdl_Download, pdl_Unload,
};

/* ---- Creation ---- */

/* Checks the parameters of CreatePort and changes the values that the
 * port does not support. Gives 1 when it changed a value. */
static int fix_params(DMUS_PORTPARAMS8 *p) {
  int changed = 0;
  if (!(p->dwValidParams & DMUS_PORTPARAMS_VOICES))
    p->dwVoices = DEFAULT_VOICES;
  else if (!p->dwVoices || p->dwVoices > DM_MAX_VOICES)
    p->dwVoices = p->dwVoices ? DM_MAX_VOICES : 1, changed = 1;
  if (!(p->dwValidParams & DMUS_PORTPARAMS_CHANNELGROUPS))
    p->dwChannelGroups = 1;
  else if (!p->dwChannelGroups || p->dwChannelGroups > DM_MAX_GROUPS)
    p->dwChannelGroups = p->dwChannelGroups ? DM_MAX_GROUPS : 1, changed = 1;
  if ((p->dwValidParams & DMUS_PORTPARAMS_AUDIOCHANNELS) && p->dwAudioChannels != 2)
    changed = 1;
  p->dwAudioChannels = 2;
  if (!(p->dwValidParams & DMUS_PORTPARAMS_SAMPLERATE))
    p->dwSampleRate = DEFAULT_RATE;
  else if (p->dwSampleRate < 8000 || p->dwSampleRate > 48000)
    p->dwSampleRate = p->dwSampleRate < 8000 ? 8000 : 48000, changed = 1;
  if ((p->dwValidParams & DMUS_PORTPARAMS_EFFECTS) && p->dwEffectFlags != DMUS_EFFECT_NONE)
    changed = 1;
  p->dwEffectFlags = DMUS_EFFECT_NONE;
  if ((p->dwValidParams & DMUS_PORTPARAMS_SHARE) && p->fShare)
    changed = 1;
  p->fShare = FALSE;
  if ((p->dwValidParams & DMUS_PORTPARAMS_FEATURES) && p->dwFeatures)
    changed = 1;
  p->dwFeatures = 0;
  p->dwValidParams = DMUS_PORTPARAMS_VOICES | DMUS_PORTPARAMS_CHANNELGROUPS |
                     DMUS_PORTPARAMS_AUDIOCHANNELS | DMUS_PORTPARAMS_SAMPLERATE |
                     DMUS_PORTPARAMS_EFFECTS | DMUS_PORTPARAMS_SHARE;
  return changed;
}

dm_port *dm_port_of(IDirectMusicPort FAR *port) {
  return port && (const void *)port->lpVtbl == (const void *)&port_vtbl ? PORT(port) : NULL;
}

HRESULT dm_port_create(dm_object *dm, const DMUS_PORTPARAMS8 *params, DWORD params_size,
                       dm_port **out) {
  dm_port *p = (dm_port *)calloc(1, sizeof(*p));
  int changed;
  if (!p)
    return E_OUTOFMEMORY;
  memset(&p->params, 0, sizeof(p->params));
  if (params)
    memcpy(&p->params, params, params_size);
  p->params.dwSize = sizeof(p->params);
  changed = fix_params(&p->params);
  p->synth = dm_synth_new((long)p->params.dwSampleRate, (int)p->params.dwVoices,
                          (int)p->params.dwChannelGroups);
  p->frames = (short *)malloc(sizeof(short) * 2 * RENDER_FRAMES);
  p->latency = dm_clock_new(latency_now, p);
  if (!p->synth || !p->frames || !p->latency) {
    dm_synth_free(p->synth);
    free(p->frames);
    if (p->latency)
      IReferenceClock_Release(&p->latency->iface);
    free(p);
    return E_OUTOFMEMORY;
  }
  p->iface.lpVtbl = (void *)&port_vtbl; /* const in some headers only */
  p->idl.lpVtbl = (void *)&port_download_vtbl;
  p->ref = 1;
  p->next_id = 1;
  p->dm = dm;
  IDirectMusic8_AddRef(&dm->iface);
  p->next_port = ports;
  ports = p;
  ds_before_mix = dm_fill_ports;
  *out = p;
  return changed ? S_FALSE : S_OK;
}
