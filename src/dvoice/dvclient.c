/* dvclient.c - IDirectPlayVoiceClient: records, sends and plays voice.
 *
 * The client reads the input device in frames of 40 ms. Voice
 * activation decides which frames to send; it sends the frames to its
 * targets (peer sessions) or to the server (the other session types).
 * The frames that come from each player go into a queue. The output
 * stream mixes the queues into a looping DirectSound buffer ahead of
 * the play position. A player with a 3D buffer has a stream of its own.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dvoice_int.h"

/* The output buffers hold one second; the client writes 160 ms ahead
 * of the play position. */
#define OUT_BYTES (DV_RATE * 2)
#define OUT_LEAD (4 * DV_FRAME * 2)
/* A player stops speaking when no frame came for this time. */
#define STOP_MS 200
/* The connect timeout of a synchronous Connect. */
#define CONNECT_MS 5000
/* The input level above which automatic voice activation sends. */
#define AUTO_THRESHOLD 10

/* The states of the client. */
#define CL_IDLE 0
#define CL_CONNECTING 1
#define CL_CONNECTED 2

/* An output stream: a looping DirectSound buffer. */
typedef struct dv_out {
  LPDIRECTSOUNDBUFFER buf;
  DWORD write; /* the next byte to write */
  int playing;
} dv_out;

/* A voice player that the client hears. */
typedef struct cl_player {
  struct cl_player *next;
  DVID id;
  DWORD flags;
  dv_queue q;
  int speaking;
  DWORD peak;    /* the peak level of the last frame played */
  dv_out *out3d; /* Create3DSoundBuffer */
} cl_player;

typedef struct dv_client {
  IDirectPlayVoiceClient iface;
  dv_base b;
  int state;
  int sync, done; /* Connect */
  HRESULT connect_hr;
  DVSESSIONDESC desc;
  const dv_codec *codec;
  DVCLIENTCONFIG cfg;
  DVSOUNDDEVICECONFIG snd;
  int half; /* half duplex: no input device */
  LPDIRECTSOUND ds;
  LPDIRECTSOUNDCAPTURE dsc;
  LPDIRECTSOUNDCAPTUREBUFFER cap;
  DWORD cap_read;
  dv_out main;
  DVID *targets;
  DWORD ntargets;
  cl_player *players;
  int sending, hang;
  BYTE seq;
  DWORD in_peak, out_peak;
  unsigned long last_notify;
} dv_client;

#define CL(p) ((dv_client *)(void *)(p))
#define CL_OF_BASE(p) ((dv_client *)(void *)((char *)(p) - offsetof(dv_client, b)))

/* ---- Sound ---- */

/* Makes an output buffer of one second (flags: DSBCAPS_CTRL3D for a
 * player buffer). */
static HRESULT make_buffer(LPDIRECTSOUND ds, DWORD flags, LPDIRECTSOUNDBUFFER *out) {
  DSBUFFERDESC d;
  WAVEFORMATEX f;
  dv_voice_format(&f);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = flags | DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME | DSBCAPS_GLOBALFOCUS;
  d.dwBufferBytes = OUT_BYTES;
  d.lpwfxFormat = &f;
  return IDirectSound_CreateSoundBuffer(ds, &d, out, NULL);
}

/* Copies n bytes into a sound buffer at an offset (the copy can wrap). */
static void out_write(LPDIRECTSOUNDBUFFER buf, DWORD at, const void *src, DWORD n) {
  LPVOID p1, p2;
  DWORD n1, n2;
  if (FAILED(IDirectSoundBuffer_Lock(buf, at, n, &p1, &n1, &p2, &n2, 0)))
    return;
  memcpy(p1, src, (size_t)n1);
  if (p2)
    memcpy(p2, (const BYTE *)src + n1, (size_t)n2);
  IDirectSoundBuffer_Unlock(buf, p1, n1, p2, n2);
}

/* Gives the next frame of an output stream in pcm, and its peak. */
typedef DWORD (*mix_fn)(dv_client *c, cl_player *only, short *pcm);

/* Writes frames to an output stream until it is OUT_LEAD ahead of the
 * play position. */
static void out_fill(dv_client *c, dv_out *o, cl_player *only, mix_fn mix) {
  DWORD play, wc, ahead;
  short pcm[DV_FRAME];
  if (!o->buf || FAILED(IDirectSoundBuffer_GetCurrentPosition(o->buf, &play, &wc)))
    return;
  if (!o->playing) {
    o->write = wc;
    if (FAILED(IDirectSoundBuffer_Play(o->buf, 0, 0, DSBPLAY_LOOPING)))
      return;
    o->playing = 1;
  }
  ahead = (o->write + OUT_BYTES - play) % OUT_BYTES;
  /* The play position passed the written data: start again after the
   * write position of the buffer. */
  if (ahead > OUT_BYTES / 2) {
    o->write = wc;
    ahead = (wc + OUT_BYTES - play) % OUT_BYTES;
  }
  while (ahead < OUT_LEAD) {
    mix(c, only, pcm);
    out_write(o->buf, o->write, pcm, sizeof(pcm));
    o->write = (o->write + sizeof(pcm)) % OUT_BYTES;
    ahead += sizeof(pcm);
  }
}

/* Takes the next frame of a player (NULL when there is none or the
 * playback is muted). */
static const short *take(dv_client *c, cl_player *p) {
  const short *f = dv_queue_take(&p->q, dv_ticks());
  p->peak = f ? dv_peak(f, DV_FRAME) : 0;
  return (c->cfg.dwFlags & DVCLIENTCONFIG_PLAYBACKMUTE) ? NULL : f;
}

/* The main stream: the sum of the players without a 3D buffer. */
static DWORD mix_main(dv_client *c, cl_player *only, short *pcm) {
  long acc[DV_FRAME];
  cl_player *p;
  int i;
  (void)only;
  memset(acc, 0, sizeof(acc));
  for (p = c->players; p; p = p->next) {
    const short *f;
    if (p->out3d || !(f = take(c, p)))
      continue;
    for (i = 0; i < DV_FRAME; i++)
      acc[i] += f[i];
  }
  for (i = 0; i < DV_FRAME; i++)
    pcm[i] = (short)(acc[i] > 32767 ? 32767 : acc[i] < -32768 ? -32768 : acc[i]);
  return c->out_peak = dv_peak(pcm, DV_FRAME);
}

/* The stream of one player with a 3D buffer. */
static DWORD mix_one(dv_client *c, cl_player *only, short *pcm) {
  const short *f = take(c, only);
  if (f)
    memcpy(pcm, f, sizeof(short) * DV_FRAME);
  else
    memset(pcm, 0, sizeof(short) * DV_FRAME);
  return only->peak;
}

/* Releases an output stream. */
static void out_free(dv_out *o) {
  if (o->buf) {
    IDirectSoundBuffer_Stop(o->buf);
    IDirectSoundBuffer_Release(o->buf);
  }
  o->buf = NULL;
  o->playing = 0;
}

/* Opens the devices of DVSOUNDDEVICECONFIG. Without an input device
 * the client is half duplex. */
static HRESULT open_sound(dv_client *c, const DVSOUNDDEVICECONFIG *s) {
  DSCBUFFERDESC d;
  WAVEFORMATEX f;
  static const GUID null_guid = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};
  c->snd = *s;
  if (s->lpdsPlaybackDevice) {
    c->ds = s->lpdsPlaybackDevice;
    IDirectSound_AddRef(c->ds);
  } else if (FAILED(DirectSoundCreate(memcmp(&s->guidPlaybackDevice, &null_guid, sizeof(GUID))
                                          ? &s->guidPlaybackDevice
                                          : NULL,
                                      &c->ds, NULL))) {
    return DVERR_PLAYBACKSYSTEMERROR;
  } else {
    /* A DirectSound object of the client has the priority level. */
    IDirectSound_SetCooperativeLevel(c->ds, s->hwndAppWindow, DSSCL_PRIORITY);
  }
  if (s->lpdsMainBuffer) {
    WAVEFORMATEX got;
    DSBCAPS caps;
    caps.dwSize = sizeof(caps);
    if (FAILED(IDirectSoundBuffer_GetFormat(s->lpdsMainBuffer, &got, sizeof(got), NULL)) ||
        got.nSamplesPerSec != DV_RATE || got.nChannels != 1 || got.wBitsPerSample != 16 ||
        FAILED(IDirectSoundBuffer_GetCaps(s->lpdsMainBuffer, &caps)) ||
        caps.dwBufferBytes != OUT_BYTES)
      return DVERR_INVALIDBUFFER;
    c->main.buf = s->lpdsMainBuffer;
    IDirectSoundBuffer_AddRef(c->main.buf);
  } else if (FAILED(make_buffer(c->ds, 0, &c->main.buf))) {
    return DVERR_PLAYBACKSYSTEMERROR;
  }
  IDirectSoundBuffer_SetVolume(c->main.buf, c->cfg.lPlaybackVolume);
  c->half = 1;
  if (s->dwFlags & DVSOUNDCONFIG_HALFDUPLEX)
    return DV_OK;
  if (s->lpdsCaptureDevice) {
    c->dsc = s->lpdsCaptureDevice;
    IDirectSoundCapture_AddRef(c->dsc);
  } else if (FAILED(DirectSoundCaptureCreate(memcmp(&s->guidCaptureDevice, &null_guid, sizeof(GUID))
                                                 ? &s->guidCaptureDevice
                                                 : NULL,
                                             &c->dsc, NULL))) {
    c->dsc = NULL;
    return DV_OK;
  }
  dv_voice_format(&f);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(DSCBUFFERDESC1);
  d.dwBufferBytes = OUT_BYTES;
  d.lpwfxFormat = &f;
  if (SUCCEEDED(IDirectSoundCapture_CreateCaptureBuffer(c->dsc, &d, &c->cap, NULL)) &&
      SUCCEEDED(IDirectSoundCaptureBuffer_Start(c->cap, DSCBSTART_LOOPING))) {
    c->half = 0;
    c->cap_read = 0;
    return DV_OK;
  }
  if (c->cap)
    IDirectSoundCaptureBuffer_Release(c->cap);
  c->cap = NULL;
  IDirectSoundCapture_Release(c->dsc);
  c->dsc = NULL;
  return DV_OK;
}

/* Releases the players, the devices and the targets: the client goes
 * back to CL_IDLE. */
static void close_all(dv_client *c) {
  while (c->players) {
    cl_player *p = c->players;
    c->players = p->next;
    if (p->out3d) {
      out_free(p->out3d);
      free(p->out3d);
    }
    free(p);
  }
  if (c->cap) {
    IDirectSoundCaptureBuffer_Stop(c->cap);
    IDirectSoundCaptureBuffer_Release(c->cap);
  }
  if (c->dsc)
    IDirectSoundCapture_Release(c->dsc);
  out_free(&c->main);
  if (c->ds)
    IDirectSound_Release(c->ds);
  c->cap = NULL;
  c->dsc = NULL;
  c->ds = NULL;
  free(c->targets);
  c->targets = NULL;
  c->ntargets = 0;
  c->sending = c->hang = 0;
  c->state = CL_IDLE;
}

/* ---- The players ---- */

static cl_player *find(dv_client *c, DVID id) {
  cl_player *p;
  for (p = c->players; p && p->id != id; p = p->next)
    ;
  return p;
}

/* Adds a player. With "tell" set, the handler receives
 * DVMSGID_CREATEVOICEPLAYER. */
static void add_player(dv_client *c, DVID id, DWORD flags, int tell) {
  cl_player *p;
  DVMSG_CREATEVOICEPLAYER m;
  if (find(c, id))
    return;
  p = (cl_player *)calloc(1, sizeof(*p));
  if (!p)
    return;
  p->id = id;
  p->flags = flags;
  p->next = c->players;
  c->players = p;
  if (!tell)
    return;
  m.dwSize = sizeof(m);
  m.dvidPlayer = id;
  m.dwFlags = flags | (id == c->b.dp8->me ? DVPLAYERCAPS_LOCAL : 0);
  m.pvPlayerContext = NULL;
  dv_post(&c->b, DVMSGID_CREATEVOICEPLAYER, &m, sizeof(m));
}

/* Removes a player and tells the handler. */
static void remove_player(dv_client *c, cl_player *p) {
  cl_player **pp;
  DVMSG_DELETEVOICEPLAYER m;
  for (pp = &c->players; *pp != p; pp = &(*pp)->next)
    ;
  *pp = p->next;
  if (p->speaking) {
    DVMSG_PLAYERVOICESTOP s;
    s.dwSize = sizeof(s);
    s.dvidSourcePlayerID = p->id;
    s.pvPlayerContext = NULL;
    dv_post(&c->b, DVMSGID_PLAYERVOICESTOP, &s, sizeof(s));
  }
  m.dwSize = sizeof(m);
  m.dvidPlayer = p->id;
  m.pvPlayerContext = NULL;
  dv_post(&c->b, DVMSGID_DELETEVOICEPLAYER, &m, sizeof(m));
  if (p->out3d) {
    out_free(p->out3d);
    free(p->out3d);
  }
  free(p);
}

/* A speech frame from a player. */
static void heard(dv_client *c, dv_rd *r) {
  DVID source = dv_get32(r);
  cl_player *p;
  short pcm[DV_FRAME];
  const BYTE *frame;
  dv_get8(r); /* the sequence number */
  frame = dv_getbytes(r, c->codec->frame_bytes);
  if (r->err || !(p = find(c, source)))
    return;
  if (source == c->b.dp8->me && c->desc.dwSessionType != DVSESSIONTYPE_ECHO)
    return;
  c->codec->decode(frame, pcm);
  dv_queue_put(&p->q, pcm, dv_ticks());
  if (!p->speaking) {
    DVMSG_PLAYERVOICESTART m;
    p->speaking = 1;
    m.dwSize = sizeof(m);
    m.dvidSourcePlayerID = source;
    m.pvPlayerContext = NULL;
    dv_post(&c->b, DVMSGID_PLAYERVOICESTART, &m, sizeof(m));
  }
}

/* Ends a Connect with a result. */
static void connect_end(dv_client *c, HRESULT hr) {
  c->connect_hr = hr;
  c->done = 1;
  if (FAILED(hr))
    close_all(c);
  else
    c->state = CL_CONNECTED;
  if (!c->sync) {
    DVMSG_CONNECTRESULT m;
    m.dwSize = sizeof(m);
    m.hrResult = hr;
    dv_post(&c->b, DVMSGID_CONNECTRESULT, &m, sizeof(m));
  }
}

/* The server accepted the client. */
static void accepted(dv_client *c, dv_rd *r) {
  DVSESSIONDESC d;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwSessionType = dv_get32(r);
  d.dwFlags = dv_get32(r);
  if (!r->err && r->n >= sizeof(GUID))
    memcpy(&d.guidCT, dv_getbytes(r, sizeof(GUID)), sizeof(GUID));
  d.dwBufferQuality = dv_get32(r);
  d.dwBufferAggressiveness = dv_get32(r);
  if (r->err)
    return;
  c->desc = d;
  c->codec = dv_codec_find(&d.guidCT);
  if (!c->codec) {
    connect_end(c, DVERR_COMPRESSIONNOTSUPPORTED);
    return;
  }
  /* The stream that a mixing server makes comes from the server. */
  if (d.dwSessionType == DVSESSIONTYPE_MIXING)
    add_player(c, DVID_SERVERPLAYER, 0, 0);
  connect_end(c, DV_OK);
}

/* Reads a target list into the client and tells the handler. */
static void set_targets(dv_client *c, dv_rd *r) {
  DVID t[64];
  WORD n = dv_get16(r), i;
  if (n > 64)
    return;
  for (i = 0; i < n; i++)
    t[i] = dv_get32(r);
  if (r->err || FAILED(dv_copy_targets(&c->targets, &c->ntargets, t, n)))
    return;
  dv_post_targets(&c->b, t, n);
}

/* Tells the handler that the session ended, and closes. */
static void lost(dv_client *c, HRESULT hr) {
  DVMSG_SESSIONLOST m;
  if (c->state == CL_CONNECTING) {
    connect_end(c, DVERR_CONNECTIONLOST);
    return;
  }
  close_all(c);
  m.dwSize = sizeof(m);
  m.hrResult = hr;
  dv_post(&c->b, DVMSGID_SESSIONLOST, &m, sizeof(m));
}

/* ---- Recording ---- */

/* Gives 1 when a frame with this peak level is voice. */
static int is_voice(const dv_client *c, DWORD peak) {
  DWORD f = c->cfg.dwFlags;
  if (f & (DVCLIENTCONFIG_RECORDMUTE | DVCLIENTCONFIG_MUTEGLOBAL))
    return 0;
  if ((f & DVCLIENTCONFIG_MANUALVOICEACTIVATED) && c->cfg.dwThreshold != DVTHRESHOLD_DEFAULT)
    return peak > c->cfg.dwThreshold;
  return peak > AUTO_THRESHOLD;
}

/* Sends one recorded frame to the targets. */
static void transmit(dv_client *c, const short *pcm) {
  BYTE frame[DV_MAX_FRAME];
  dv_wr w;
  DWORD i;
  if (!c->ntargets)
    return;
  c->codec->encode(pcm, frame);
  w.n = 0;
  if (c->desc.dwSessionType == DVSESSIONTYPE_PEER) {
    dv_put8(&w, DVW_SPEECH);
    dv_put32(&w, c->b.dp8->me);
    dv_put8(&w, c->seq);
    dv_putbytes(&w, frame, c->codec->frame_bytes);
    for (i = 0; i < c->ntargets; i++)
      dv_send(&c->b, c->targets[i], &w, 0);
  } else {
    dv_put8(&w, DVW_SPEAK);
    dv_put8(&w, c->seq);
    dv_put16(&w, (WORD)c->ntargets);
    for (i = 0; i < c->ntargets; i++)
      dv_put32(&w, c->targets[i]);
    dv_putbytes(&w, frame, c->codec->frame_bytes);
    dv_send(&c->b, dp8_server_id(c->b.dp8), &w, 0);
  }
  c->seq++;
}

/* Voice activation of one recorded frame. */
static void recorded(dv_client *c, const short *pcm) {
  DWORD peak = dv_peak(pcm, DV_FRAME);
  int was = c->sending;
  c->in_peak = peak;
  if (is_voice(c, peak))
    c->hang = DV_HANGOVER_FRAMES;
  else if (c->hang)
    c->hang--;
  c->sending = c->hang > 0;
  if (c->sending != was) {
    DVMSG_RECORDSTART m; /* the same layout as DVMSG_RECORDSTOP */
    m.dwSize = sizeof(m);
    m.dwPeakLevel = peak;
    m.pvLocalPlayerContext = NULL;
    dv_post(&c->b, c->sending ? DVMSGID_RECORDSTART : DVMSGID_RECORDSTOP, &m, sizeof(m));
  }
  if (c->sending)
    transmit(c, pcm);
}

/* Reads the complete frames of the input buffer. */
static void record(dv_client *c) {
  DWORD cpos, rpos, avail;
  short pcm[DV_FRAME];
  if (!c->cap || FAILED(IDirectSoundCaptureBuffer_GetCurrentPosition(c->cap, &cpos, &rpos)))
    return;
  avail = (rpos + OUT_BYTES - c->cap_read) % OUT_BYTES;
  while (avail >= sizeof(pcm)) {
    LPVOID p1, p2;
    DWORD n1, n2;
    if (FAILED(IDirectSoundCaptureBuffer_Lock(c->cap, c->cap_read, sizeof(pcm), &p1, &n1, &p2, &n2,
                                              0)))
      return;
    memcpy(pcm, p1, (size_t)n1);
    if (p2)
      memcpy((BYTE *)pcm + n1, p2, (size_t)n2);
    IDirectSoundCaptureBuffer_Unlock(c->cap, p1, n1, p2, n2);
    c->cap_read = (c->cap_read + sizeof(pcm)) % OUT_BYTES;
    avail -= sizeof(pcm);
    recorded(c, pcm);
  }
}

/* ---- The hooks ---- */

static void cl_recv(dv_base *b, DPNID from, dv_rd *r, BYTE type) {
  dv_client *c = CL_OF_BASE(b);
  /* Only the server controls the session; any player can speak in a
   * peer session. */
  if (type != DVW_SPEECH && from != dp8_server_id(b->dp8))
    return;
  if (c->state == CL_CONNECTING) {
    if (type == DVW_ACCEPT) {
      accepted(c, r);
    } else if (type == DVW_REFUSE) {
      HRESULT hr = (HRESULT)dv_get32(r);
      connect_end(c, r->err ? DVERR_GENERIC : hr);
    }
    return;
  }
  if (c->state != CL_CONNECTED)
    return;
  switch (type) {
  case DVW_ADD: {
    DVID id = dv_get32(r);
    DWORD flags = dv_get32(r);
    if (!r->err)
      add_player(c, id, flags & DVPLAYERCAPS_HALFDUPLEX, 1);
    break;
  }
  case DVW_DELETE: {
    cl_player *p = find(c, dv_get32(r));
    if (!r->err && p)
      remove_player(c, p);
    break;
  }
  case DVW_TARGETS:
    set_targets(c, r);
    break;
  case DVW_LOST: {
    HRESULT hr = (HRESULT)dv_get32(r);
    lost(c, r->err ? DVERR_SESSIONLOST : hr);
    break;
  }
  case DVW_SPEECH:
    heard(c, r);
    break;
  default:
    break;
  }
}

static void cl_gone(dv_base *b, DPNID player) {
  dv_client *c = CL_OF_BASE(b);
  cl_player *p = c->state == CL_CONNECTED ? find(c, player) : NULL;
  if (p)
    remove_player(c, p);
}

static void cl_ended(dv_base *b, HRESULT hr) {
  dv_client *c = CL_OF_BASE(b);
  (void)hr;
  if (c->state != CL_IDLE)
    lost(c, DVERR_SESSIONLOST);
}

/* Posts the level messages of DVCLIENTCONFIG.dwNotifyPeriod. */
static void notify_levels(dv_client *c, unsigned long now) {
  cl_player *p;
  if (!c->cfg.dwNotifyPeriod || now - c->last_notify < c->cfg.dwNotifyPeriod)
    return;
  c->last_notify = now;
  if (!c->half) {
    DVMSG_INPUTLEVEL m;
    m.dwSize = sizeof(m);
    m.dwPeakLevel = c->in_peak;
    m.lRecordVolume = c->cfg.lRecordVolume;
    m.pvLocalPlayerContext = NULL;
    dv_post(&c->b, DVMSGID_INPUTLEVEL, &m, sizeof(m));
  }
  {
    DVMSG_OUTPUTLEVEL m;
    m.dwSize = sizeof(m);
    m.dwPeakLevel = c->out_peak;
    m.lOutputVolume = c->cfg.lPlaybackVolume;
    m.pvLocalPlayerContext = NULL;
    dv_post(&c->b, DVMSGID_OUTPUTLEVEL, &m, sizeof(m));
  }
  for (p = c->players; p; p = p->next) {
    DVMSG_PLAYEROUTPUTLEVEL m;
    if (!p->speaking)
      continue;
    m.dwSize = sizeof(m);
    m.dvidSourcePlayerID = p->id;
    m.dwPeakLevel = p->peak;
    m.pvPlayerContext = NULL;
    dv_post(&c->b, DVMSGID_PLAYEROUTPUTLEVEL, &m, sizeof(m));
  }
}

static void cl_pump(dv_base *b) {
  dv_client *c = CL_OF_BASE(b);
  unsigned long now = dv_ticks();
  cl_player *p;
  if (c->state != CL_CONNECTED)
    return;
  record(c);
  out_fill(c, &c->main, NULL, mix_main);
  for (p = c->players; p; p = p->next) {
    if (p->out3d)
      out_fill(c, p->out3d, p, mix_one);
    if (p->speaking && !p->q.count && now - p->q.last >= STOP_MS) {
      DVMSG_PLAYERVOICESTOP m;
      p->speaking = 0;
      m.dwSize = sizeof(m);
      m.dvidSourcePlayerID = p->id;
      m.pvPlayerContext = NULL;
      dv_post(b, DVMSGID_PLAYERVOICESTOP, &m, sizeof(m));
    }
  }
  notify_levels(c, now);
}

/* A client can use any transport that is in a session. */
static HRESULT cl_check(dp8_obj *o) {
  (void)o;
  return DV_OK;
}

/* Tells the server that the client leaves. */
static void leave(dv_client *c) {
  dv_wr w;
  w.n = 0;
  dv_put8(&w, DVW_DISCONNECT);
  dv_send(&c->b, dp8_server_id(c->b.dp8), &w, 1);
  close_all(c);
}

static void cl_destroy(dv_base *b) {
  dv_client *c = CL_OF_BASE(b);
  if (c->state != CL_IDLE && b->dp8)
    leave(c);
  close_all(c);
  dv_base_free(b);
  free(c);
}

static const dv_kind client_kind = {
    DP8_VOICE_CLIENT, &IID_IDirectPlayVoiceClient, cl_check, cl_destroy, cl_recv, cl_gone, cl_ended,
    cl_pump};

/* ---- The methods ---- */

/* Locks the state and checks that the client is initialized (and with
 * "connected" set, that it is in the voice session). */
static HRESULT enter(dv_client *c, int connected) {
  dp_enter();
  if (!c->b.dp8)
    return DVERR_NOTINITIALIZED;
  if (connected && c->state != CL_CONNECTED)
    return DVERR_NOTCONNECTED;
  return DV_OK;
}

/* Checks a DVCLIENTCONFIG. */
static HRESULT check_config(const DVCLIENTCONFIG *cfg) {
  const DWORD known = DVCLIENTCONFIG_RECORDMUTE | DVCLIENTCONFIG_PLAYBACKMUTE |
                      DVCLIENTCONFIG_MANUALVOICEACTIVATED | DVCLIENTCONFIG_AUTORECORDVOLUME |
                      DVCLIENTCONFIG_MUTEGLOBAL | DVCLIENTCONFIG_ECHOSUPPRESSION;
  if (!cfg)
    return DVERR_INVALIDPOINTER;
  if (cfg->dwSize != sizeof(*cfg))
    return DVERR_INVALIDPARAM;
  if (cfg->dwFlags & ~known)
    return DVERR_INVALIDFLAGS;
  if ((cfg->dwFlags & DVCLIENTCONFIG_MANUALVOICEACTIVATED) && cfg->dwThreshold > DVTHRESHOLD_MAX &&
      cfg->dwThreshold != DVTHRESHOLD_DEFAULT)
    return DVERR_INVALIDPARAM;
  if (cfg->lPlaybackVolume > DSBVOLUME_MAX || cfg->lPlaybackVolume < DSBVOLUME_MIN ||
      cfg->lRecordVolume > DSBVOLUME_MAX || cfg->lRecordVolume < DSBVOLUME_MIN ||
      cfg->dwBufferQuality > DVBUFFERQUALITY_MAX ||
      cfg->dwBufferAggressiveness > DVBUFFERAGGRESSIVENESS_MAX ||
      (cfg->dwNotifyPeriod && cfg->dwNotifyPeriod < DVNOTIFYPERIOD_MINPERIOD))
    return DVERR_INVALIDPARAM;
  return DV_OK;
}

/* IDirectPlayVoiceClient::QueryInterface. */
static HRESULT STDMETHODCALLTYPE cl_QueryInterface(IDirectPlayVoiceClient FAR *This, REFIID riid,
                                                   LPVOID FAR *out) {
  return dv_query(&CL(This)->b, This, riid, out);
}

/* IDirectPlayVoiceClient::AddRef. */
static ULONG STDMETHODCALLTYPE cl_AddRef(IDirectPlayVoiceClient FAR *This) {
  return dv_addref(&CL(This)->b);
}

/* IDirectPlayVoiceClient::Release. */
static ULONG STDMETHODCALLTYPE cl_Release(IDirectPlayVoiceClient FAR *This) {
  return dv_release(&CL(This)->b);
}

/* IDirectPlayVoiceClient::Initialize.
 *   transport: an IDirectPlay8Peer or IDirectPlay8Client in a session
 *   mask, nmask: the messages that the handler receives (0: all) */
static HRESULT STDMETHODCALLTYPE cl_Initialize(IDirectPlayVoiceClient FAR *This,
                                               LPUNKNOWN transport, PDVMESSAGEHANDLER handler,
                                               PVOID ctx, LPDWORD mask, DWORD nmask) {
  HRESULT hr;
  dp_enter();
  hr = dv_initialize(&CL(This)->b, transport, handler, ctx, mask, nmask);
  return dp_leave(hr);
}

/* Gives 1 when Connect has its result. */
static int connect_done(dv_base *b) { return CL_OF_BASE(b)->done; }

/* IDirectPlayVoiceClient::Connect. Without DVFLAGS_SYNC, Connect gives
 * DVERR_PENDING and the handler receives DVMSGID_CONNECTRESULT. */
static HRESULT STDMETHODCALLTYPE cl_Connect(IDirectPlayVoiceClient FAR *This,
                                            PDVSOUNDDEVICECONFIG snd, PDVCLIENTCONFIG cfg,
                                            DWORD flags) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 0);
  dv_wr w;
  static const DVID all = DVID_ALLPLAYERS;
  if (FAILED(hr))
    return dp_leave(hr);
  if (c->state == CL_CONNECTING)
    return dp_leave(DVERR_ALREADYPENDING);
  if (c->state == CL_CONNECTED)
    return dp_leave(DVERR_CONNECTED);
  if (!snd)
    return dp_leave(DVERR_INVALIDPOINTER);
  if (snd->dwSize != sizeof(*snd))
    return dp_leave(DVERR_INVALIDPARAM);
  if (flags & ~(DWORD)DVFLAGS_SYNC)
    return dp_leave(DVERR_INVALIDFLAGS);
  hr = check_config(cfg);
  if (FAILED(hr))
    return dp_leave(hr);
  if (!c->b.handler && !(flags & DVFLAGS_SYNC))
    return dp_leave(DVERR_NOCALLBACK);
  c->cfg = *cfg;
  hr = open_sound(c, snd);
  if (SUCCEEDED(hr))
    hr = dv_copy_targets(&c->targets, &c->ntargets, &all, 1);
  if (FAILED(hr)) {
    close_all(c);
    return dp_leave(hr);
  }
  c->state = CL_CONNECTING;
  c->sync = (flags & DVFLAGS_SYNC) != 0;
  c->done = 0;
  c->last_notify = dv_ticks();
  w.n = 0;
  dv_put8(&w, DVW_CONNECT);
  dv_put32(&w, c->half ? DVPLAYERCAPS_HALFDUPLEX : 0);
  hr = dv_send(&c->b, dp8_server_id(c->b.dp8), &w, 1);
  if (FAILED(hr)) {
    close_all(c);
    return dp_leave(hr);
  }
  if (!c->sync)
    return dp_leave(DVERR_PENDING);
  if (!dv_wait(&c->b, connect_done, CONNECT_MS)) {
    close_all(c);
    return dp_leave(DVERR_TIMEOUT);
  }
  return dp_leave(c->connect_hr);
}

/* IDirectPlayVoiceClient::Disconnect. Without DVFLAGS_SYNC, Disconnect
 * gives DVERR_PENDING and the handler receives
 * DVMSGID_DISCONNECTRESULT. */
static HRESULT STDMETHODCALLTYPE cl_Disconnect(IDirectPlayVoiceClient FAR *This, DWORD flags) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 0);
  DVMSG_DISCONNECTRESULT m;
  if (FAILED(hr))
    return dp_leave(hr);
  if (flags & ~(DWORD)DVFLAGS_SYNC)
    return dp_leave(DVERR_INVALIDFLAGS);
  if (c->state == CL_IDLE)
    return dp_leave(DVERR_NOTCONNECTED);
  if (c->state == CL_CONNECTING)
    connect_end(c, DVERR_CONNECTABORTED);
  else
    leave(c);
  if (flags & DVFLAGS_SYNC)
    return dp_leave(DV_OK);
  m.dwSize = sizeof(m);
  m.hrResult = DV_OK;
  dv_post(&c->b, DVMSGID_DISCONNECTRESULT, &m, sizeof(m));
  return dp_leave(DVERR_PENDING);
}

/* IDirectPlayVoiceClient::GetSessionDesc. */
static HRESULT STDMETHODCALLTYPE cl_GetSessionDesc(IDirectPlayVoiceClient FAR *This,
                                                   PDVSESSIONDESC desc) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  if (FAILED(hr))
    return dp_leave(hr);
  if (!desc)
    return dp_leave(DVERR_INVALIDPOINTER);
  if (desc->dwSize != sizeof(*desc))
    return dp_leave(DVERR_INVALIDPARAM);
  *desc = c->desc;
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceClient::GetClientConfig. */
static HRESULT STDMETHODCALLTYPE cl_GetClientConfig(IDirectPlayVoiceClient FAR *This,
                                                    PDVCLIENTCONFIG cfg) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  if (FAILED(hr))
    return dp_leave(hr);
  if (!cfg)
    return dp_leave(DVERR_INVALIDPOINTER);
  if (cfg->dwSize != sizeof(*cfg))
    return dp_leave(DVERR_INVALIDPARAM);
  *cfg = c->cfg;
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceClient::SetClientConfig. */
static HRESULT STDMETHODCALLTYPE cl_SetClientConfig(IDirectPlayVoiceClient FAR *This,
                                                    PDVCLIENTCONFIG cfg) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  if (SUCCEEDED(hr))
    hr = check_config(cfg);
  if (FAILED(hr))
    return dp_leave(hr);
  c->cfg = *cfg;
  if (c->main.buf)
    IDirectSoundBuffer_SetVolume(c->main.buf, cfg->lPlaybackVolume);
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceClient::GetCaps. */
static HRESULT STDMETHODCALLTYPE cl_GetCaps(IDirectPlayVoiceClient FAR *This, PDVCAPS caps) {
  (void)This;
  if (!caps)
    return DVERR_INVALIDPOINTER;
  if (caps->dwSize != sizeof(*caps))
    return DVERR_INVALIDPARAM;
  caps->dwFlags = 0;
  return DV_OK;
}

/* IDirectPlayVoiceClient::GetCompressionTypes. */
static HRESULT STDMETHODCALLTYPE cl_GetCompressionTypes(IDirectPlayVoiceClient FAR *This,
                                                        LPVOID data, LPDWORD size, LPDWORD count,
                                                        DWORD flags) {
  (void)This;
  return dv_compression_types(data, size, count, flags);
}

/* IDirectPlayVoiceClient::SetTransmitTargets. */
static HRESULT STDMETHODCALLTYPE cl_SetTransmitTargets(IDirectPlayVoiceClient FAR *This,
                                                       PDVID targets, DWORD n, DWORD flags) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  if (SUCCEEDED(hr) && (c->desc.dwFlags & DVSESSION_SERVERCONTROLTARGET))
    hr = DVERR_NOTALLOWED;
  if (SUCCEEDED(hr))
    hr = dv_check_targets(&c->b, targets, n, flags);
  if (SUCCEEDED(hr))
    hr = dv_copy_targets(&c->targets, &c->ntargets, targets, n);
  return dp_leave(hr);
}

/* IDirectPlayVoiceClient::GetTransmitTargets. */
static HRESULT STDMETHODCALLTYPE cl_GetTransmitTargets(IDirectPlayVoiceClient FAR *This,
                                                       PDVID targets, LPDWORD n, DWORD flags) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  if (SUCCEEDED(hr))
    hr = dv_get_targets(c->targets, c->ntargets, targets, n, flags);
  return dp_leave(hr);
}

/* IDirectPlayVoiceClient::Create3DSoundBuffer: the voice of a player
 * goes to a 3D buffer of its own.
 *   source: a buffer of the voice format (8 kHz, 16-bit, mono, one
 *           second, with DSBCAPS_CTRL3D), or NULL: the client makes it */
static HRESULT STDMETHODCALLTYPE cl_Create3DSoundBuffer(IDirectPlayVoiceClient FAR *This, DVID id,
                                                        LPDIRECTSOUNDBUFFER source, DWORD priority,
                                                        DWORD flags,
                                                        LPDIRECTSOUND3DBUFFER FAR *out) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  cl_player *p;
  dv_out *o;
  (void)priority;
  (void)flags;
  if (FAILED(hr))
    return dp_leave(hr);
  if (!out)
    return dp_leave(DVERR_INVALIDPOINTER);
  p = find(c, id);
  if (!p)
    return dp_leave(id == DVID_REMAINING ? DVERR_NOTSUPPORTED : DVERR_INVALIDPLAYER);
  if (p->out3d)
    return dp_leave(DVERR_ALREADYBUFFERED);
  o = (dv_out *)calloc(1, sizeof(*o));
  if (!o)
    return dp_leave(DVERR_OUTOFMEMORY);
  if (source) {
    o->buf = source;
    IDirectSoundBuffer_AddRef(source);
  } else if (FAILED(make_buffer(c->ds, DSBCAPS_CTRL3D, &o->buf))) {
    free(o);
    return dp_leave(DVERR_NO3DSOUND);
  }
  if (FAILED(IDirectSoundBuffer_QueryInterface(o->buf, &IID_IDirectSound3DBuffer, (LPVOID *)out))) {
    out_free(o);
    free(o);
    return dp_leave(DVERR_NO3DSOUND);
  }
  p->out3d = o;
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceClient::Delete3DSoundBuffer: releases the 3D buffer
 * of a player (*buf too). */
static HRESULT STDMETHODCALLTYPE cl_Delete3DSoundBuffer(IDirectPlayVoiceClient FAR *This, DVID id,
                                                        LPDIRECTSOUND3DBUFFER FAR *buf) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  cl_player *p;
  if (FAILED(hr))
    return dp_leave(hr);
  if (!buf)
    return dp_leave(DVERR_INVALIDPOINTER);
  p = find(c, id);
  if (!p)
    return dp_leave(DVERR_INVALIDPLAYER);
  if (!p->out3d)
    return dp_leave(DVERR_NOTBUFFERED);
  out_free(p->out3d);
  free(p->out3d);
  p->out3d = NULL;
  if (*buf)
    IDirectSound3DBuffer_Release(*buf);
  *buf = NULL;
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceClient::SetNotifyMask. */
static HRESULT STDMETHODCALLTYPE cl_SetNotifyMask(IDirectPlayVoiceClient FAR *This, LPDWORD mask,
                                                  DWORD n) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 0);
  if (SUCCEEDED(hr))
    hr = dv_set_notify_mask(&c->b, mask, n);
  return dp_leave(hr);
}

/* IDirectPlayVoiceClient::GetSoundDeviceConfig. The interface pointers
 * have no new reference. */
static HRESULT STDMETHODCALLTYPE cl_GetSoundDeviceConfig(IDirectPlayVoiceClient FAR *This,
                                                         PDVSOUNDDEVICECONFIG cfg, LPDWORD size) {
  dv_client *c = CL(This);
  HRESULT hr = enter(c, 1);
  if (FAILED(hr))
    return dp_leave(hr);
  if (!size || (*size && !cfg))
    return dp_leave(DVERR_INVALIDPOINTER);
  if (*size < sizeof(*cfg)) {
    *size = sizeof(*cfg);
    return dp_leave(DVERR_BUFFERTOOSMALL);
  }
  *size = sizeof(*cfg);
  *cfg = c->snd;
  cfg->dwSize = sizeof(*cfg);
  cfg->lpdsPlaybackDevice = c->ds;
  cfg->lpdsCaptureDevice = c->dsc;
  cfg->lpdsMainBuffer = c->main.buf;
  if (c->half)
    cfg->dwFlags |= DVSOUNDCONFIG_HALFDUPLEX;
  return dp_leave(DV_OK);
}

static const IDirectPlayVoiceClientVtbl client_vtbl = {cl_QueryInterface,
                                                       cl_AddRef,
                                                       cl_Release,
                                                       cl_Initialize,
                                                       cl_Connect,
                                                       cl_Disconnect,
                                                       cl_GetSessionDesc,
                                                       cl_GetClientConfig,
                                                       cl_SetClientConfig,
                                                       cl_GetCaps,
                                                       cl_GetCompressionTypes,
                                                       cl_SetTransmitTargets,
                                                       cl_GetTransmitTargets,
                                                       cl_Create3DSoundBuffer,
                                                       cl_Delete3DSoundBuffer,
                                                       cl_SetNotifyMask,
                                                       cl_GetSoundDeviceConfig};

HRESULT dv_client_create(void FAR *FAR *out) {
  dv_client *c = (dv_client *)calloc(1, sizeof(*c));
  if (!c)
    return DVERR_OUTOFMEMORY;
  c->iface.lpVtbl = (IDirectPlayVoiceClientVtbl *)&client_vtbl;
  dv_base_init(&c->b, &client_kind);
  *out = &c->iface;
  return DV_OK;
}
