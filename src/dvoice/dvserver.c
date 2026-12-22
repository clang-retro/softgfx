/* dvserver.c - IDirectPlayVoiceServer: the voice session on the host.
 *
 * The server keeps the list of the voice clients and tells each client
 * about the others. The session type sets what it does with speech:
 *   peer        the clients send speech to each other (through the
 *               session engine); the server does not see it
 *   forwarding  the server sends each frame to the clients that the
 *               speaker targets
 *   mixing      the server mixes the speakers that each client hears
 *               into one stream (from DVID_SERVERPLAYER), every 40 ms
 *   echo        the server sends each frame back to its speaker
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dvoice_int.h"

/* A voice client in the session. */
typedef struct sv_client {
  struct sv_client *next;
  DVID id;
  DWORD flags;   /* DVPLAYERCAPS_HALFDUPLEX */
  DVID *targets; /* the targets of its speech */
  DWORD ntargets;
  dv_queue q;       /* mixing: the decoded frames */
  const short *cur; /* mixing: the frame of this period, or NULL */
} sv_client;

typedef struct dv_server {
  IDirectPlayVoiceServer iface;
  dv_base b;
  int started;
  DVSESSIONDESC desc;
  const dv_codec *codec;
  sv_client *clients;
  unsigned long mix_clock;
  BYTE mix_seq;
} dv_server;

#define SV(p) ((dv_server *)(void *)(p))
#define SV_OF_BASE(p) ((dv_server *)(void *)((char *)(p) - offsetof(dv_server, b)))

/* ---- The clients ---- */

/* Gives the client of a player, or NULL. */
static sv_client *find(dv_server *s, DVID id) {
  sv_client *c;
  for (c = s->clients; c && c->id != id; c = c->next)
    ;
  return c;
}

/* Sends DVW_ADD or DVW_DELETE of player c to client "to". */
static void send_player(dv_server *s, DVID to, const sv_client *c, int add) {
  dv_wr w;
  w.n = 0;
  dv_put8(&w, add ? DVW_ADD : DVW_DELETE);
  dv_put32(&w, c->id);
  if (add)
    dv_put32(&w, c->flags);
  dv_send(&s->b, to, &w, 1);
}

/* Removes a client. With "confirm" set, the client asked for it. */
static void remove_client(dv_server *s, sv_client *c, int confirm) {
  sv_client **pp, *o;
  DVMSG_DELETEVOICEPLAYER m;
  for (pp = &s->clients; *pp != c; pp = &(*pp)->next)
    ;
  *pp = c->next;
  if (confirm) {
    dv_wr w;
    w.n = 0;
    dv_put8(&w, DVW_DISCONNECTED);
    dv_send(&s->b, c->id, &w, 1);
  }
  for (o = s->clients; o; o = o->next)
    send_player(s, o->id, c, 0);
  m.dwSize = sizeof(m);
  m.dvidPlayer = c->id;
  m.pvPlayerContext = NULL;
  dv_post(&s->b, DVMSGID_DELETEVOICEPLAYER, &m, sizeof(m));
  free(c->targets);
  free(c);
}

/* Removes all the clients. With "why" not S_OK, each client receives
 * DVW_LOST. */
static void clear_clients(dv_server *s, HRESULT why) {
  while (s->clients) {
    sv_client *c = s->clients;
    s->clients = c->next;
    if (why != S_OK) {
      dv_wr w;
      w.n = 0;
      dv_put8(&w, DVW_LOST);
      dv_put32(&w, (DWORD)why);
      dv_send(&s->b, c->id, &w, 1);
    }
    free(c->targets);
    free(c);
  }
}

/* Accepts a client. */
static void connect_client(dv_server *s, DVID id, DWORD flags) {
  sv_client *c = find(s, id), *o;
  DVMSG_CREATEVOICEPLAYER m;
  dv_wr w;
  int is_new = !c;
  w.n = 0;
  if (!s->started) {
    dv_put8(&w, DVW_REFUSE);
    dv_put32(&w, (DWORD)DVERR_NOVOICESESSION);
    dv_send(&s->b, id, &w, 1);
    return;
  }
  if (!c) {
    static const DVID all = DVID_ALLPLAYERS;
    c = (sv_client *)calloc(1, sizeof(*c));
    if (!c || FAILED(dv_copy_targets(&c->targets, &c->ntargets, &all, 1))) {
      free(c);
      dv_put8(&w, DVW_REFUSE);
      dv_put32(&w, (DWORD)DVERR_OUTOFMEMORY);
      dv_send(&s->b, id, &w, 1);
      return;
    }
    sv_client **pp;
    c->id = id;
    /* The list keeps the order of the connections. */
    for (pp = &s->clients; *pp; pp = &(*pp)->next)
      ;
    *pp = c;
  }
  c->flags = flags & DVPLAYERCAPS_HALFDUPLEX;
  dv_put8(&w, DVW_ACCEPT);
  dv_put32(&w, s->desc.dwSessionType);
  dv_put32(&w, s->desc.dwFlags);
  dv_putbytes(&w, &s->desc.guidCT, sizeof(GUID));
  dv_put32(&w, s->desc.dwBufferQuality);
  dv_put32(&w, s->desc.dwBufferAggressiveness);
  dv_send(&s->b, id, &w, 1);
  /* The new client learns all the players (itself too); the others
   * learn the new client. */
  for (o = s->clients; o; o = o->next) {
    send_player(s, id, o, 1);
    if (o != c && is_new)
      send_player(s, o->id, c, 1);
  }
  if (s->desc.dwFlags & DVSESSION_SERVERCONTROLTARGET) {
    DWORD i;
    w.n = 0;
    dv_put8(&w, DVW_TARGETS);
    dv_put16(&w, (WORD)c->ntargets);
    for (i = 0; i < c->ntargets; i++)
      dv_put32(&w, c->targets[i]);
    dv_send(&s->b, id, &w, 1);
  }
  if (is_new) {
    m.dwSize = sizeof(m);
    m.dvidPlayer = id;
    m.dwFlags = c->flags;
    m.pvPlayerContext = NULL;
    dv_post(&s->b, DVMSGID_CREATEVOICEPLAYER, &m, sizeof(m));
  }
}

/* Gives 1 when the speech of client c goes to player "to". */
static int hears(dv_server *s, const sv_client *c, DVID to) {
  DWORD i;
  for (i = 0; i < c->ntargets; i++)
    if (dv_target_has(&s->b, c->targets[i], to))
      return 1;
  return 0;
}

/* Sends a speech frame from "source" to a player. */
static void send_speech(dv_server *s, DVID to, DVID source, BYTE seq, const BYTE *frame) {
  dv_wr w;
  w.n = 0;
  dv_put8(&w, DVW_SPEECH);
  dv_put32(&w, source);
  dv_put8(&w, seq);
  dv_putbytes(&w, frame, s->codec->frame_bytes);
  dv_send(&s->b, to, &w, 0);
}

/* A speech frame from client c. */
static void speech(dv_server *s, sv_client *c, dv_rd *r) {
  BYTE seq = dv_get8(r);
  WORD n = dv_get16(r), i;
  DVID t[64];
  const BYTE *frame;
  sv_client *o;
  if (n > 64)
    return;
  for (i = 0; i < n; i++)
    t[i] = dv_get32(r);
  frame = dv_getbytes(r, s->codec->frame_bytes);
  if (r->err)
    return;
  /* The client gives its targets unless the server controls them. */
  if (!(s->desc.dwFlags & DVSESSION_SERVERCONTROLTARGET))
    dv_copy_targets(&c->targets, &c->ntargets, t, n);
  switch (s->desc.dwSessionType) {
  case DVSESSIONTYPE_ECHO:
    send_speech(s, c->id, c->id, seq, frame);
    break;
  case DVSESSIONTYPE_FORWARDING:
    for (o = s->clients; o; o = o->next)
      if (o != c && hears(s, c, o->id))
        send_speech(s, o->id, c->id, seq, frame);
    break;
  case DVSESSIONTYPE_MIXING: {
    short pcm[DV_FRAME];
    s->codec->decode(frame, pcm);
    dv_queue_put(&c->q, pcm, dv_ticks());
    break;
  }
  default:
    break;
  }
}

/* Mixing: makes one period (DV_FRAME_MS) of the stream of each
 * client. */
static void mix_once(dv_server *s) {
  sv_client *c, *l;
  long acc[DV_FRAME];
  short pcm[DV_FRAME];
  BYTE frame[DV_MAX_FRAME];
  int i;
  unsigned long now = dv_ticks();
  for (c = s->clients; c; c = c->next)
    c->cur = dv_queue_take(&c->q, now);
  s->mix_seq++;
  for (l = s->clients; l; l = l->next) {
    int any = 0;
    memset(acc, 0, sizeof(acc));
    for (c = s->clients; c; c = c->next) {
      if (c == l || !c->cur || !hears(s, c, l->id))
        continue;
      for (i = 0; i < DV_FRAME; i++)
        acc[i] += c->cur[i];
      any = 1;
    }
    if (!any)
      continue;
    for (i = 0; i < DV_FRAME; i++)
      pcm[i] = (short)(acc[i] > 32767 ? 32767 : acc[i] < -32768 ? -32768 : acc[i]);
    s->codec->encode(pcm, frame);
    send_speech(s, l->id, DVID_SERVERPLAYER, s->mix_seq, frame);
  }
}

/* ---- The hooks ---- */

static void sv_recv(dv_base *b, DPNID from, dv_rd *r, BYTE type) {
  dv_server *s = SV_OF_BASE(b);
  sv_client *c = find(s, from);
  switch (type) {
  case DVW_CONNECT: {
    DWORD flags = dv_get32(r);
    if (!r->err)
      connect_client(s, from, flags);
    break;
  }
  case DVW_DISCONNECT:
    if (c)
      remove_client(s, c, 1);
    break;
  case DVW_SPEAK:
    if (c && s->started)
      speech(s, c, r);
    break;
  default:
    break;
  }
}

static void sv_gone(dv_base *b, DPNID player) {
  dv_server *s = SV_OF_BASE(b);
  sv_client *c = find(s, player);
  if (c)
    remove_client(s, c, 0);
}

static void sv_ended(dv_base *b, HRESULT hr) {
  dv_server *s = SV_OF_BASE(b);
  DVMSG_SESSIONLOST m;
  (void)hr;
  if (!s->started)
    return;
  clear_clients(s, S_OK);
  s->started = 0;
  m.dwSize = sizeof(m);
  m.hrResult = DVERR_SESSIONLOST;
  dv_post(b, DVMSGID_SESSIONLOST, &m, sizeof(m));
}

static void sv_pump(dv_base *b) {
  dv_server *s = SV_OF_BASE(b);
  unsigned long now = dv_ticks();
  if (!s->started || s->desc.dwSessionType != DVSESSIONTYPE_MIXING)
    return;
  while (now - s->mix_clock >= DV_FRAME_MS) {
    s->mix_clock += DV_FRAME_MS;
    mix_once(s);
    /* After a long stop, do not make up for the lost periods. */
    if (now - s->mix_clock > 10 * DV_FRAME_MS)
      s->mix_clock = now;
  }
}

/* Gives DV_OK when the transport is the host of the session. */
static HRESULT sv_check(dp8_obj *o) {
  return o->kind != DP8_CLIENT && o->state == DP8_HOST ? DV_OK : DVERR_TRANSPORTNOTHOST;
}

static void sv_destroy(dv_base *b) {
  dv_server *s = SV_OF_BASE(b);
  clear_clients(s, s->started ? DVERR_SESSIONLOST : S_OK);
  dv_base_free(b);
  free(s);
}

static const dv_kind server_kind = {
    DP8_VOICE_SERVER, &IID_IDirectPlayVoiceServer, sv_check, sv_destroy, sv_recv, sv_gone, sv_ended,
    sv_pump};

/* ---- The methods ---- */

/* Locks the state and checks that the server is initialized (and with
 * "hosting" set, that the session started). */
static HRESULT enter(dv_server *s, int hosting) {
  dp_enter();
  if (!s->b.dp8)
    return DVERR_NOTINITIALIZED;
  if (hosting && !s->started)
    return DVERR_NOTHOSTING;
  return DV_OK;
}

/* IDirectPlayVoiceServer::QueryInterface. */
static HRESULT STDMETHODCALLTYPE sv_QueryInterface(IDirectPlayVoiceServer FAR *This, REFIID riid,
                                                   LPVOID FAR *out) {
  return dv_query(&SV(This)->b, This, riid, out);
}

/* IDirectPlayVoiceServer::AddRef. */
static ULONG STDMETHODCALLTYPE sv_AddRef(IDirectPlayVoiceServer FAR *This) {
  return dv_addref(&SV(This)->b);
}

/* IDirectPlayVoiceServer::Release. */
static ULONG STDMETHODCALLTYPE sv_Release(IDirectPlayVoiceServer FAR *This) {
  return dv_release(&SV(This)->b);
}

/* IDirectPlayVoiceServer::Initialize.
 *   transport: the IDirectPlay8Peer or IDirectPlay8Server of the host
 *   mask, nmask: the messages that the handler receives (0: all) */
static HRESULT STDMETHODCALLTYPE sv_Initialize(IDirectPlayVoiceServer FAR *This,
                                               LPUNKNOWN transport, PDVMESSAGEHANDLER handler,
                                               PVOID ctx, LPDWORD mask, DWORD nmask) {
  HRESULT hr;
  dp_enter();
  hr = dv_initialize(&SV(This)->b, transport, handler, ctx, mask, nmask);
  return dp_leave(hr);
}

/* IDirectPlayVoiceServer::StartSession. */
static HRESULT STDMETHODCALLTYPE sv_StartSession(IDirectPlayVoiceServer FAR *This,
                                                 PDVSESSIONDESC desc, DWORD flags) {
  dv_server *s = SV(This);
  HRESULT hr = enter(s, 0);
  const dv_codec *codec;
  if (FAILED(hr))
    return dp_leave(hr);
  if (s->started)
    return dp_leave(DVERR_HOSTING);
  if (!desc)
    return dp_leave(DVERR_INVALIDPOINTER);
  if (desc->dwSize != sizeof(*desc))
    return dp_leave(DVERR_INVALIDPARAM);
  if (flags ||
      (desc->dwFlags & ~(DWORD)(DVSESSION_NOHOSTMIGRATION | DVSESSION_SERVERCONTROLTARGET)))
    return dp_leave(DVERR_INVALIDFLAGS);
  if (desc->dwSessionType < DVSESSIONTYPE_PEER || desc->dwSessionType > DVSESSIONTYPE_ECHO ||
      desc->dwBufferQuality > DVBUFFERQUALITY_MAX ||
      desc->dwBufferAggressiveness > DVBUFFERAGGRESSIVENESS_MAX)
    return dp_leave(DVERR_INVALIDPARAM);
  /* Peer speech goes from player to player: a client of a server
   * reaches only the server. */
  if (desc->dwSessionType == DVSESSIONTYPE_PEER && s->b.dp8->kind != DP8_PEER)
    return dp_leave(DVERR_NOTSUPPORTED);
  codec = dv_codec_find(&desc->guidCT);
  if (!codec)
    return dp_leave(DVERR_COMPRESSIONNOTSUPPORTED);
  s->desc = *desc;
  s->codec = codec;
  s->started = 1;
  s->mix_clock = dv_ticks();
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceServer::StopSession. The clients receive
 * DVMSGID_SESSIONLOST. */
static HRESULT STDMETHODCALLTYPE sv_StopSession(IDirectPlayVoiceServer FAR *This, DWORD flags) {
  dv_server *s = SV(This);
  HRESULT hr = enter(s, 1);
  if (FAILED(hr))
    return dp_leave(hr);
  if (flags & ~(DWORD)DVFLAGS_NOHOSTMIGRATE)
    return dp_leave(DVERR_INVALIDFLAGS);
  clear_clients(s, DVERR_SESSIONLOST);
  s->started = 0;
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceServer::GetSessionDesc. */
static HRESULT STDMETHODCALLTYPE sv_GetSessionDesc(IDirectPlayVoiceServer FAR *This,
                                                   PDVSESSIONDESC desc) {
  dv_server *s = SV(This);
  HRESULT hr = enter(s, 1);
  if (FAILED(hr))
    return dp_leave(hr);
  if (!desc)
    return dp_leave(DVERR_INVALIDPOINTER);
  if (desc->dwSize != sizeof(*desc))
    return dp_leave(DVERR_INVALIDPARAM);
  *desc = s->desc;
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceServer::SetSessionDesc. Only the buffer quality and
 * the buffer aggressiveness change. */
static HRESULT STDMETHODCALLTYPE sv_SetSessionDesc(IDirectPlayVoiceServer FAR *This,
                                                   PDVSESSIONDESC desc) {
  dv_server *s = SV(This);
  HRESULT hr = enter(s, 1);
  if (FAILED(hr))
    return dp_leave(hr);
  if (!desc)
    return dp_leave(DVERR_INVALIDPOINTER);
  if (desc->dwSize != sizeof(*desc) || desc->dwBufferQuality > DVBUFFERQUALITY_MAX ||
      desc->dwBufferAggressiveness > DVBUFFERAGGRESSIVENESS_MAX)
    return dp_leave(DVERR_INVALIDPARAM);
  s->desc.dwBufferQuality = desc->dwBufferQuality;
  s->desc.dwBufferAggressiveness = desc->dwBufferAggressiveness;
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceServer::GetCaps. */
static HRESULT STDMETHODCALLTYPE sv_GetCaps(IDirectPlayVoiceServer FAR *This, PDVCAPS caps) {
  (void)This;
  if (!caps)
    return DVERR_INVALIDPOINTER;
  if (caps->dwSize != sizeof(*caps))
    return DVERR_INVALIDPARAM;
  caps->dwFlags = 0;
  return DV_OK;
}

/* IDirectPlayVoiceServer::GetCompressionTypes. */
static HRESULT STDMETHODCALLTYPE sv_GetCompressionTypes(IDirectPlayVoiceServer FAR *This,
                                                        LPVOID data, LPDWORD size, LPDWORD count,
                                                        DWORD flags) {
  (void)This;
  return dv_compression_types(data, size, count, flags);
}

/* Finds the client of SetTransmitTargets and GetTransmitTargets. */
static HRESULT target_client(dv_server *s, DVID source, sv_client **out) {
  HRESULT hr = enter(s, 1);
  if (FAILED(hr))
    return hr;
  if (!(s->desc.dwFlags & DVSESSION_SERVERCONTROLTARGET))
    return DVERR_NOTALLOWED;
  *out = find(s, source);
  return *out ? DV_OK : DVERR_INVALIDPLAYER;
}

/* IDirectPlayVoiceServer::SetTransmitTargets (with
 * DVSESSION_SERVERCONTROLTARGET): sets the targets of a client. */
static HRESULT STDMETHODCALLTYPE sv_SetTransmitTargets(IDirectPlayVoiceServer FAR *This,
                                                       DVID source, PDVID targets, DWORD n,
                                                       DWORD flags) {
  dv_server *s = SV(This);
  sv_client *c = NULL;
  HRESULT hr = target_client(s, source, &c);
  dv_wr w;
  DWORD i;
  if (SUCCEEDED(hr))
    hr = dv_check_targets(&s->b, targets, n, flags);
  if (SUCCEEDED(hr))
    hr = dv_copy_targets(&c->targets, &c->ntargets, targets, n);
  if (FAILED(hr))
    return dp_leave(hr);
  w.n = 0;
  dv_put8(&w, DVW_TARGETS);
  dv_put16(&w, (WORD)n);
  for (i = 0; i < n; i++)
    dv_put32(&w, targets[i]);
  dv_send(&s->b, source, &w, 1);
  return dp_leave(DV_OK);
}

/* IDirectPlayVoiceServer::GetTransmitTargets. */
static HRESULT STDMETHODCALLTYPE sv_GetTransmitTargets(IDirectPlayVoiceServer FAR *This,
                                                       DVID source, PDVID targets, LPDWORD n,
                                                       DWORD flags) {
  dv_server *s = SV(This);
  sv_client *c = NULL;
  HRESULT hr = target_client(s, source, &c);
  if (SUCCEEDED(hr))
    hr = dv_get_targets(c->targets, c->ntargets, targets, n, flags);
  return dp_leave(hr);
}

/* IDirectPlayVoiceServer::SetNotifyMask. */
static HRESULT STDMETHODCALLTYPE sv_SetNotifyMask(IDirectPlayVoiceServer FAR *This, LPDWORD mask,
                                                  DWORD n) {
  dv_server *s = SV(This);
  HRESULT hr = enter(s, 0);
  if (SUCCEEDED(hr))
    hr = dv_set_notify_mask(&s->b, mask, n);
  return dp_leave(hr);
}

static const IDirectPlayVoiceServerVtbl server_vtbl = {sv_QueryInterface,
                                                       sv_AddRef,
                                                       sv_Release,
                                                       sv_Initialize,
                                                       sv_StartSession,
                                                       sv_StopSession,
                                                       sv_GetSessionDesc,
                                                       sv_SetSessionDesc,
                                                       sv_GetCaps,
                                                       sv_GetCompressionTypes,
                                                       sv_SetTransmitTargets,
                                                       sv_GetTransmitTargets,
                                                       sv_SetNotifyMask};

HRESULT dv_server_create(void FAR *FAR *out) {
  dv_server *s = (dv_server *)calloc(1, sizeof(*s));
  if (!s)
    return DVERR_OUTOFMEMORY;
  s->iface.lpVtbl = (IDirectPlayVoiceServerVtbl *)&server_vtbl;
  dv_base_init(&s->b, &server_kind);
  *out = &s->iface;
  return DV_OK;
}
