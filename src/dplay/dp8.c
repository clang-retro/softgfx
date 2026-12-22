/* dp8.c - the peer, client and server objects of DirectPlay 8.
 *
 * A DirectPlay 8 object holds a session object of the engine of
 * DirectPlay 4 (session.c, players.c and link.c). The engine does the
 * network work. This file changes the system messages of the engine
 * into the messages of DirectPlay 8 and gives them to the message
 * handler of the program.
 *
 * The objects give their messages when the engine receives: during
 * each call to DirectPlay, while the program waits in softgfx, and in
 * IDirectPlay8ThreadPool::DoWork. On Win32 the network thread of the
 * engine also gives them.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../include/dplobby8.h"
#include "dp8_int.h"

/* The defaults of the enumeration (DPN_SP_CAPS). */
#define ENUM_COUNT 5
#define ENUM_RETRY_MS 1500UL
#define ENUM_TIMEOUT_MS 1500UL
/* The bytes of an enumeration reply that the session description can
 * use. The rest is for the response data of the host. */
#define ENUM_HEADER 200
/* The time that Connect looks for the host. */
#define FIND_MS 3000UL

static dp8_obj *dp8_objects;

/* ---- Strings: the engine keeps the strings of DirectPlay 8 in UTF-8 ---- */

/* Gives a new UTF-8 copy of a WCHAR string, or NULL for NULL. Each
 * 16-bit unit is encoded alone, so that each string comes back the
 * same. */
static char *u8_from_w(const WCHAR *s) {
  DWORD i, n = 0, k = 0;
  char *u;
  if (!s)
    return NULL;
  for (i = 0; s[i]; i++)
    n += s[i] < 0x80 ? 1 : s[i] < 0x800 ? 2 : 3;
  u = (char *)malloc(n + 1);
  if (!u)
    return NULL;
  for (i = 0; s[i]; i++) {
    unsigned c = s[i];
    if (c < 0x80) {
      u[k++] = (char)c;
    } else if (c < 0x800) {
      u[k++] = (char)(0xC0 | (c >> 6));
      u[k++] = (char)(0x80 | (c & 0x3F));
    } else {
      u[k++] = (char)(0xE0 | (c >> 12));
      u[k++] = (char)(0x80 | ((c >> 6) & 0x3F));
      u[k++] = (char)(0x80 | (c & 0x3F));
    }
  }
  u[k] = 0;
  return u;
}

/* Writes a UTF-8 string as WCHAR at out (when out is not NULL). Gives
 * the number of WCHAR with the 0, or 0 for NULL. */
static DWORD w_from_u8(const char *s, WCHAR *out) {
  const unsigned char *p = (const unsigned char *)s;
  DWORD n = 0;
  if (!s)
    return 0;
  while (*p) {
    unsigned c = *p++;
    if (c >= 0xE0 && p[0] && p[1]) {
      c = ((c & 0x0F) << 12) | ((p[0] & 0x3FU) << 6) | (p[1] & 0x3FU);
      p += 2;
    } else if (c >= 0xC0 && p[0]) {
      c = ((c & 0x1F) << 6) | (p[0] & 0x3FU);
      p++;
    }
    if (out)
      out[n] = (WCHAR)c;
    n++;
  }
  if (out)
    out[n] = 0;
  return n + 1;
}

/* ---- Messages, contexts and handles ---- */

/* Gives a new handle (never 0). */
static DPNHANDLE new_handle(dp8_obj *o) {
  if (!++o->next_handle)
    ++o->next_handle;
  return o->next_handle;
}

/* Puts a new message of a type at the end of the queue. Gives NULL
 * when memory is short. */
static dp8_ev *post(dp8_obj *o, DWORD type) {
  dp8_ev *e = (dp8_ev *)calloc(1, sizeof(*e));
  if (!e)
    return NULL;
  e->type = type;
  if (o->tail)
    o->tail->next = e;
  else
    o->head = e;
  o->tail = e;
  return e;
}

/* Puts a message with a copy of a block of data. */
static dp8_ev *post_data(dp8_obj *o, DWORD type, const void *data, DWORD size) {
  dp8_ev *e = post(o, type);
  if (e && size) {
    e->block = malloc(size);
    if (e->block) {
      memcpy(e->block, data, size);
      e->data = (BYTE *)e->block;
      e->size = size;
    }
  }
  return e;
}

/* Puts the end of an asynchronous operation (when it is not
 * synchronous). */
static void post_done(dp8_obj *o, DPNHANDLE handle, PVOID ctx, HRESULT hr) {
  dp8_ev *e = post(o, DPN_MSGID_ASYNC_OP_COMPLETE);
  if (e) {
    e->handle = handle;
    e->context = ctx;
    e->hr = hr;
  }
}

/* Gives the result of an operation that ends now: hr when it is
 * synchronous; else DPNSUCCESS_PENDING and a completion message. */
static HRESULT op_result(dp8_obj *o, HRESULT hr, PVOID ctx, PDPNHANDLE handle, DWORD flags) {
  DPNHANDLE h;
  if (flags & DPNOP_SYNC)
    return hr;
  h = new_handle(o);
  if (handle)
    *handle = h;
  post_done(o, h, ctx, hr);
  return DPNSUCCESS_PENDING;
}

static void ev_free(dp8_ev *e) {
  free(e->block);
  free(e);
}

/* Gives the slot of the context of id in a list, or NULL. */
static dp8_ctx **ctx_slot(dp8_ctx **list, DWORD id) {
  for (; *list; list = &(*list)->next)
    if ((*list)->id == id)
      return list;
  return NULL;
}

static PVOID ctx_get(dp8_ctx *list, DWORD id) {
  dp8_ctx **s = ctx_slot(&list, id);
  return s ? (*s)->ctx : NULL;
}

static void ctx_set(dp8_ctx **list, DWORD id, PVOID ctx) {
  dp8_ctx **s = ctx_slot(list, id), *c;
  if (s) {
    (*s)->ctx = ctx;
    return;
  }
  c = (dp8_ctx *)malloc(sizeof(*c));
  if (!c)
    return;
  c->id = id;
  c->ctx = ctx;
  c->next = *list;
  *list = c;
}

/* Removes the context of id. Gives it. */
static PVOID ctx_take(dp8_ctx **list, DWORD id) {
  dp8_ctx **s = ctx_slot(list, id), *c;
  PVOID v;
  if (!s)
    return NULL;
  c = *s;
  *s = c->next;
  v = c->ctx;
  free(c);
  return v;
}

static void ctx_free(dp8_ctx **list) {
  while (*list) {
    dp8_ctx *c = *list;
    *list = c->next;
    free(c);
  }
}

/* ---- Providers and addresses ---- */

/* Gives the provider of the engine for a DirectPlay 8 provider GUID. */
static const dp_sp_ops *sp_of(const GUID *g) {
  if (dp_guid_equal(g, &CLSID_DP8SP_TCPIP))
    g = &DPSPGUID_TCPIP;
  return dp_sp_find(g);
}

/* Gives the DirectPlay 8 GUID of a provider of the engine. */
static const GUID *dp8_guid_of(const dp_sp_ops *ops) {
  return dp_guid_equal(ops->guid, &DPSPGUID_TCPIP) ? &CLSID_DP8SP_TCPIP : ops->guid;
}

/* Gives 1 for a TCP/IP provider (its dp_addr is an IPv4 address and a
 * port in network order). */
static int sp_is_ip(const dp_sp_ops *ops) { return dp_guid_equal(ops->guid, &DPSPGUID_TCPIP); }

/* Makes an address for a dp_addr of the provider of o (or only the
 * provider when a is NULL). Gives NULL when memory is short. */
static IDirectPlay8Address *make_addr(dp8_obj *o, const dp_addr *a) {
  IDirectPlay8Address *addr;
  const dp_sp_ops *ops = o->dp->sp.ops;
  char host[16];
  if (!ops || dp8_addr_create(&addr) != DPN_OK)
    return NULL;
  if (a && sp_is_ip(ops)) {
    sprintf(host, "%u.%u.%u.%u", a->b[0], a->b[1], a->b[2], a->b[3]);
    dp8_addr_set_host(addr, dp8_guid_of(ops), host, (DWORD)((a->b[4] << 8) | a->b[5]));
  } else {
    dp8_addr_set_host(addr, dp8_guid_of(ops), NULL, a ? 0 : o->dp->sp.port);
  }
  return addr;
}

/* Selects the provider of an address for the engine, with the host
 * name and the port of the address. */
static HRESULT use_address(dp8_obj *o, IDirectPlay8Address *a, HRESULT bad) {
  dp_object *dp = o->dp;
  const dp_sp_ops *ops;
  GUID g;
  char *host;
  if (!a || dp8_addr_get_sp(a, &g) != DPN_OK)
    return bad;
  ops = sp_of(&g);
  if (!ops)
    return bad;
  if (dp->sp.open && dp->sp.ops != ops)
    dp_sp_close(dp);
  dp->sp.ops = ops;
  dp->initialized = 1;
  host = dp8_addr_host(a);
  dp->sp.inet[0] = 0;
  if (host) {
    strncpy(dp->sp.inet, host, sizeof(dp->sp.inet) - 1);
    dp->sp.inet[sizeof(dp->sp.inet) - 1] = 0;
    free(host);
  }
  dp->sp.port = (WORD)dp8_addr_port(a);
  return DPN_OK;
}

/* ---- Players and groups of the engine ---- */

/* Gives the player of a peer, or 0. */
static DPNID player_of_peer(dp_object *dp, DWORD peer) {
  dp_ent *e;
  for (e = dp->ents; e; e = e->next)
    if (!e->group && e->peer == peer)
      return e->id;
  return 0;
}

DPNID dp8_server_id(dp8_obj *o) { return o->dp ? player_of_peer(o->dp, DP_HOST_PEER) : 0; }

/* Gives the peer of the engine that connects to a player, or NULL. */
static dp_peer *peer_of(dp8_obj *o, DPNID player) {
  dp_object *dp = o->dp;
  dp_ent *e = dp_player(dp, player);
  dp_peer *p;
  if (!e || e->peer == dp->my_peer)
    return NULL;
  for (p = dp->peers; p; p = p->next)
    if (p->id == e->peer || dp->state == DP_CLIENT)
      return p;
  return NULL;
}

/* Converts an error of the engine. */
static HRESULT map_hr(HRESULT hr) {
  switch (hr) {
  case DP_OK:
    return DPN_OK;
  case DPERR_INVALIDPLAYER:
    return DPNERR_INVALIDPLAYER;
  case DPERR_INVALIDGROUP:
    return DPNERR_INVALIDGROUP;
  case DPERR_CANTADDPLAYER:
    return DPNERR_SESSIONFULL;
  case DPERR_ACCESSDENIED:
    return DPNERR_NOTALLOWED;
  case DPERR_INVALIDPASSWORD:
    return DPNERR_INVALIDPASSWORD;
  case DPERR_OUTOFMEMORY:
    return DPNERR_OUTOFMEMORY;
  case DPERR_TIMEOUT:
    return DPNERR_TIMEDOUT;
  case DPERR_SESSIONLOST:
  case DPERR_CONNECTIONLOST:
    return DPNERR_CONNECTIONLOST;
  case DPERR_NOCONNECTION:
    return DPNERR_NOCONNECTION;
  default:
    return FAILED(hr) ? DPNERR_GENERIC : DPN_OK;
  }
}

/* Gives 1 when o is in a session. */
static int in_session(dp8_obj *o) { return o->state == DP8_HOST || o->state == DP8_JOINED; }

int dp8_in_session(dp8_obj *o) { return in_session(o); }

/* Tells the voice hooks that the session ended. */
static void voice_ended(dp8_obj *o, HRESULT hr) {
  int i;
  for (i = 0; i < 2; i++)
    if (o->voice[i])
      o->voice[i]->ended(o->voice[i]->ctx, hr);
}

/* Puts a DESTROY_PLAYER or a DESTROY_GROUP for each player and group
 * of the session, with a reason. */
static void post_destroy_all(dp8_obj *o, DWORD player_reason, DWORD group_reason) {
  dp_ent *e;
  if (o->kind == DP8_CLIENT || !o->dp)
    return;
  for (e = o->dp->ents; e; e = e->next) {
    dp8_ev *v = post(o, e->group ? DPN_MSGID_DESTROY_GROUP : DPN_MSGID_DESTROY_PLAYER);
    if (v) {
      v->id = e->id;
      v->value = e->group ? group_reason : player_reason;
    }
  }
}

/* Ends the session after the host ended it or the connection was lost. */
static void session_end(dp8_obj *o, HRESULT hr) {
  dp8_ev *e;
  if (!in_session(o))
    return;
  e = post(o, DPN_MSGID_TERMINATE_SESSION);
  if (e)
    e->hr = hr;
  voice_ended(o, hr);
  post_destroy_all(o, DPNDESTROYPLAYERREASON_SESSIONTERMINATED,
                   DPNDESTROYGROUPREASON_SESSIONTERMINATED);
  dp_close(o->dp);
  o->state = DP8_LOST;
}

/* The host: destroys the groups that destroy themselves (with
 * DPNGROUP_AUTODESTRUCT) when their owner has no player. */
static void auto_destruct(dp8_obj *o) {
  dp_object *dp = o->dp;
  for (;;) {
    dp_ent *e;
    dp_op op;
    dp8_ev *v;
    if (dp->state != DP_HOST)
      return;
    for (e = dp->ents; e; e = e->next) {
      DWORD f = (e->flags & DP_GROUP_DP8) >> DP_GROUP_DP8_SHIFT;
      if (e->group && (f & DPNGROUP_AUTODESTRUCT) && !player_of_peer(dp, e->peer))
        break;
    }
    if (!e)
      return;
    memset(&op, 0, sizeof(op));
    op.code = DP_OP_DESTROY;
    op.id = e->id;
    op.group = 1;
    op.flags = DP_OPF_DP8 | DPNDESTROYGROUPREASON_AUTODESTRUCTED;
    if (FAILED(dp_do_op(dp, &op)))
      return;
    v = post(o, DPN_MSGID_DESTROY_GROUP);
    if (v) {
      v->id = op.id;
      v->value = DPNDESTROYGROUPREASON_AUTODESTRUCTED;
    }
  }
}

/* Changes one message of the engine into the messages of o. Takes the
 * memory of m. */
static void convert(dp8_obj *o, dp_msg *m) {
  dp8_ev *e;
  if (m->sys == 2) {
    dp8_voice *v = m->size ? o->voice[(m->data[0] & DP8_VOICE_TO_SERVER) ? DP8_VOICE_SERVER
                                                                         : DP8_VOICE_CLIENT]
                           : NULL;
    if (v)
      v->recv(v->ctx, m->from, m->data, m->size);
    free(m);
    return;
  }
  if (!m->sys) {
    /* A client receives only from its server. */
    if (o->kind == DP8_CLIENT && m->from != dp8_server_id(o)) {
      free(m);
      return;
    }
    e = post(o, DPN_MSGID_RECEIVE);
    if (!e) {
      free(m);
      return;
    }
    e->id = m->from;
    e->block = m;
    e->data = m->data;
    e->size = m->size;
    return;
  }
  {
    const dp_sys *s = (const dp_sys *)(const void *)m->data;
    int group = s->ptype == DPPLAYERTYPE_GROUP;
    switch (s->type) {
    case DPSYS_CREATEPLAYERORGROUP:
      if (o->kind != DP8_CLIENT &&
          (e = post(o, group ? DPN_MSGID_CREATE_GROUP : DPN_MSGID_CREATE_PLAYER)) != NULL)
        e->id = s->id;
      break;
    case DPSYS_DESTROYPLAYERORGROUP:
      if (!group && s->id == o->me) {
        /* The host destroyed the local player. */
        session_end(o, DPNERR_HOSTTERMINATEDSESSION);
      } else {
        int i;
        for (i = 0; i < 2 && !group; i++)
          if (o->voice[i])
            o->voice[i]->gone(o->voice[i]->ctx, s->id);
        if (o->kind == DP8_CLIENT ||
            !(e = post(o, group ? DPN_MSGID_DESTROY_GROUP : DPN_MSGID_DESTROY_PLAYER)))
          break;
        e->id = s->id;
        e->value = s->value ? s->value : DPNDESTROYPLAYERREASON_NORMAL;
        if (!group)
          auto_destruct(o);
      }
      break;
    case DPSYS_ADDPLAYERTOGROUP:
    case DPSYS_DELETEPLAYERFROMGROUP:
      if (o->kind != DP8_CLIENT &&
          (e = post(o, s->type == DPSYS_ADDPLAYERTOGROUP ? DPN_MSGID_ADD_PLAYER_TO_GROUP
                                                         : DPN_MSGID_REMOVE_PLAYER_FROM_GROUP))) {
        e->id = s->id;
        e->id2 = s->id2;
      }
      break;
    case DPSYS_SETPLAYERORGROUPNAME:
    case DPSYS_SETPLAYERORGROUPDATA: {
      DWORD t = group                       ? DPN_MSGID_GROUP_INFO
                : o->kind == DP8_PEER       ? DPN_MSGID_PEER_INFO
                : o->kind == DP8_SERVER     ? DPN_MSGID_CLIENT_INFO
                : s->id == dp8_server_id(o) ? DPN_MSGID_SERVER_INFO
                                            : 0;
      if (t && (e = post(o, t)) != NULL)
        e->id = s->id;
      break;
    }
    case DPSYS_SETSESSIONDESC:
      post(o, DPN_MSGID_APPLICATION_DESC);
      break;
    case DPSYS_SESSIONLOST:
      session_end(o, s->value ? DPNERR_HOSTTERMINATEDSESSION : DPNERR_CONNECTIONLOST);
      break;
    default:
      break;
    }
  }
  free(m);
}

/* Takes the messages of the engine. */
static void drain(dp8_obj *o) {
  dp_object *dp = o->dp;
  while (dp->queue) {
    dp_msg *m = dp->queue;
    dp->queue = m->next;
    if (!dp->queue)
      dp->queue_tail = NULL;
    convert(o, m);
  }
}

/* ---- The enumeration ---- */

/* Makes the block of an ENUM_HOSTS_RESPONSE: the application
 * description, its strings and data, and the response data. */
static void post_found(dp8_obj *o, const dp_found *f) {
  DWORD nname = w_from_u8(f->desc.name, NULL);
  DWORD size = (DWORD)sizeof(DPN_APPLICATION_DESC) + nname * (DWORD)sizeof(WCHAR) +
               f->desc.appsize + f->nreply;
  DPN_APPLICATION_DESC *d;
  BYTE *p;
  dp8_ev *e = post(o, DPN_MSGID_ENUM_HOSTS_RESPONSE);
  if (!e)
    return;
  e->block = calloc(1, size);
  if (!e->block)
    return;
  d = (DPN_APPLICATION_DESC *)e->block;
  p = (BYTE *)(d + 1);
  d->dwSize = sizeof(*d);
  d->dwFlags = f->desc.user[0];
  d->guidInstance = f->desc.instance;
  d->guidApplication = f->desc.application;
  d->dwMaxPlayers = f->desc.max_players;
  d->dwCurrentPlayers = f->current;
  if (nname) {
    d->pwszSessionName = (WCHAR *)(void *)p;
    w_from_u8(f->desc.name, d->pwszSessionName);
    p += nname * sizeof(WCHAR);
  }
  if (f->desc.appsize) {
    d->pvApplicationReservedData = p;
    d->dwApplicationReservedDataSize = f->desc.appsize;
    memcpy(p, f->desc.appdata, f->desc.appsize);
    p += f->desc.appsize;
  }
  e->data = f->nreply ? p : NULL;
  e->size = f->nreply;
  if (f->nreply)
    memcpy(p, f->reply, f->nreply);
  e->from = f->addr;
  e->value = (DWORD)f->rtt;
  e->context = o->enum_ctx;
}

/* Stops the enumeration with a result. */
static void enum_stop(dp8_obj *o, HRESULT hr) {
  if (!o->enum_on)
    return;
  o->enum_on = 0;
  if (!o->enum_sync)
    post_done(o, o->enum_handle, o->enum_ctx, hr);
}

/* Reports the replies, sends the next request, and ends the
 * enumeration after the last request and its time. */
static void enum_step(dp8_obj *o) {
  dp_object *dp = o->dp;
  unsigned long now;
  const dp_found *f;
  if (!o->enum_on)
    return;
  for (f = dp->found; f; f = f->next)
    post_found(o, f);
  dp_found_free(dp);
  now = dp_ticks();
  if (o->enum_left && now - o->enum_last >= o->enum_retry) {
    dp_enum_send(dp);
    o->enum_last = now;
    if (o->enum_left != INFINITE)
      o->enum_left--;
  } else if (!o->enum_left && o->enum_timeout != INFINITE &&
             now - o->enum_last >= o->enum_timeout) {
    enum_stop(o, DPN_OK);
  }
}

/* ---- Requests of other computers (the host) ---- */

/* The engine gives a join request. */
static void on_join(dp_object *dp, dp_peer *p, const unsigned char *data, DWORD size) {
  dp8_obj *o = (dp8_obj *)dp->owner;
  dp8_ev *e;
  if (dp->desc.max_players && dp_player_count(dp) >= dp->desc.max_players) {
    dp_join_answer(dp, p->conn, DPNERR_SESSIONFULL, NULL, 0);
    return;
  }
  e = post_data(o, DPN_MSGID_INDICATE_CONNECT, data, size);
  if (!e) {
    dp_join_answer(dp, p->conn, DPNERR_OUTOFMEMORY, NULL, 0);
    return;
  }
  e->from = p->addr;
  e->conn = p->conn;
}

/* The engine gives an enumeration request. */
static void on_enum(dp_object *dp, const dp_addr *from, const unsigned char *data, DWORD size) {
  dp8_obj *o = (dp8_obj *)dp->owner;
  dp8_ev *e;
  if (dp->desc.user[0] & DPNSESSION_NOENUMS)
    return;
  e = post_data(o, DPN_MSGID_ENUM_HOSTS_QUERY, data, size);
  if (e)
    e->from = *from;
}

/* ---- Giving the messages to the handler ---- */

/* Puts a RETURN_BUFFER for a buffer that the handler gave. */
static void post_return(dp8_obj *o, PVOID buffer, PVOID ctx) {
  dp8_ev *e;
  if (!buffer)
    return;
  e = post(o, DPN_MSGID_RETURN_BUFFER);
  if (e) {
    e->data = (BYTE *)buffer;
    e->context = ctx;
  }
}

/* Gives one message to the handler and does what the answer asks.
 * Gives 1 when the message keeps its memory (a receive buffer). */
static int deliver(dp8_obj *o, dp8_ev *e) {
  PFNDPNMESSAGEHANDLER h = o->handler;
  PVOID u = o->user;
  HRESULT hr;
  switch (e->type) {
  case DPN_MSGID_RECEIVE: {
    DPNMSG_RECEIVE m;
    memset(&m, 0, sizeof(m));
    m.dwSize = sizeof(m);
    m.dpnidSender = e->id;
    m.pvPlayerContext = ctx_get(o->ctxs, e->id);
    m.pReceiveData = e->data;
    m.dwReceiveDataSize = e->size;
    m.hBufferHandle = new_handle(o);
    if (h(u, e->type, &m) == DPNSUCCESS_PENDING) {
      dp8_buf *b = (dp8_buf *)malloc(sizeof(*b));
      if (b) {
        b->handle = m.hBufferHandle;
        b->block = e->block;
        b->next = o->bufs;
        o->bufs = b;
        return 1;
      }
    }
    return 0;
  }
  case DPN_MSGID_CREATE_PLAYER: {
    DPNMSG_CREATE_PLAYER m;
    m.dwSize = sizeof(m);
    m.dpnidPlayer = e->id;
    m.pvPlayerContext = e->context;
    if (e->id != o->me) {
      dp_ent *p = dp_player(o->dp, e->id);
      m.pvPlayerContext = p ? ctx_take(&o->pend, p->peer) : NULL;
    }
    h(u, e->type, &m);
    ctx_set(&o->ctxs, e->id, m.pvPlayerContext);
    return 0;
  }
  case DPN_MSGID_CREATE_GROUP: {
    DPNMSG_CREATE_GROUP m;
    dp_ent *g = dp_group(o->dp, e->id);
    m.dwSize = sizeof(m);
    m.dpnidGroup = e->id;
    m.dpnidOwner = e->id2 ? e->id2 : g ? player_of_peer(o->dp, g->peer) : 0;
    m.pvGroupContext = e->context;
    m.pvOwnerContext = ctx_get(o->ctxs, m.dpnidOwner);
    h(u, e->type, &m);
    ctx_set(&o->ctxs, e->id, m.pvGroupContext);
    return 0;
  }
  case DPN_MSGID_DESTROY_PLAYER:
  case DPN_MSGID_DESTROY_GROUP: {
    /* The two messages have the same form. */
    DPNMSG_DESTROY_PLAYER m;
    m.dwSize = e->type == DPN_MSGID_DESTROY_PLAYER ? sizeof(DPNMSG_DESTROY_PLAYER)
                                                   : sizeof(DPNMSG_DESTROY_GROUP);
    m.dpnidPlayer = e->id;
    m.pvPlayerContext = ctx_take(&o->ctxs, e->id);
    m.dwReason = e->value;
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_ADD_PLAYER_TO_GROUP:
  case DPN_MSGID_REMOVE_PLAYER_FROM_GROUP: {
    DPNMSG_ADD_PLAYER_TO_GROUP m;
    m.dwSize = sizeof(m);
    m.dpnidGroup = e->id;
    m.pvGroupContext = ctx_get(o->ctxs, e->id);
    m.dpnidPlayer = e->id2;
    m.pvPlayerContext = ctx_get(o->ctxs, e->id2);
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_PEER_INFO:
  case DPN_MSGID_CLIENT_INFO:
  case DPN_MSGID_SERVER_INFO:
  case DPN_MSGID_GROUP_INFO: {
    /* The four messages have the same form. */
    DPNMSG_PEER_INFO m;
    m.dwSize = sizeof(m);
    m.dpnidPeer = e->id;
    m.pvPlayerContext = ctx_get(o->ctxs, e->id);
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_ASYNC_OP_COMPLETE: {
    DPNMSG_ASYNC_OP_COMPLETE m;
    m.dwSize = sizeof(m);
    m.hAsyncOp = e->handle;
    m.pvUserContext = e->context;
    m.hResultCode = e->hr;
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_SEND_COMPLETE: {
    DPNMSG_SEND_COMPLETE m;
    memset(&m, 0, sizeof(m));
    m.dwSize = sizeof(m);
    m.hAsyncOp = e->handle;
    m.pvUserContext = e->context;
    m.hResultCode = e->hr;
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_CONNECT_COMPLETE: {
    DPNMSG_CONNECT_COMPLETE m;
    m.dwSize = sizeof(m);
    m.hAsyncOp = e->handle;
    m.pvUserContext = e->context;
    m.hResultCode = e->hr;
    m.pvApplicationReplyData = e->data;
    m.dwApplicationReplyDataSize = e->size;
    m.dpnidLocal = e->id;
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_TERMINATE_SESSION: {
    DPNMSG_TERMINATE_SESSION m;
    m.dwSize = sizeof(m);
    m.hResultCode = e->hr;
    m.pvTerminateData = e->data;
    m.dwTerminateDataSize = e->size;
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_APPLICATION_DESC:
    h(u, e->type, NULL);
    return 0;
  case DPN_MSGID_RETURN_BUFFER: {
    DPNMSG_RETURN_BUFFER m;
    m.dwSize = sizeof(m);
    m.hResultCode = DPN_OK;
    m.pvBuffer = e->data;
    m.pvUserContext = e->context;
    e->data = NULL; /* the memory of the program */
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_INDICATED_CONNECT_ABORTED: {
    DPNMSG_INDICATED_CONNECT_ABORTED m;
    m.dwSize = sizeof(m);
    m.pvPlayerContext = e->context;
    h(u, e->type, &m);
    return 0;
  }
  case DPN_MSGID_ENUM_HOSTS_RESPONSE: {
    DPNMSG_ENUM_HOSTS_RESPONSE m;
    if (!e->block)
      return 0;
    m.dwSize = sizeof(m);
    m.pAddressSender = make_addr(o, &e->from);
    m.pAddressDevice = make_addr(o, NULL);
    m.pApplicationDescription = (const DPN_APPLICATION_DESC *)e->block;
    m.pvResponseData = e->data;
    m.dwResponseDataSize = e->size;
    m.pvUserContext = e->context;
    m.dwRoundTripLatencyMS = e->value;
    h(u, e->type, &m);
    if (m.pAddressSender)
      IDirectPlay8Address_Release(m.pAddressSender);
    if (m.pAddressDevice)
      IDirectPlay8Address_Release(m.pAddressDevice);
    return 0;
  }
  case DPN_MSGID_ENUM_HOSTS_QUERY: {
    DPNMSG_ENUM_HOSTS_QUERY m;
    memset(&m, 0, sizeof(m));
    m.dwSize = sizeof(m);
    m.pAddressSender = make_addr(o, &e->from);
    m.pAddressDevice = make_addr(o, NULL);
    m.pvReceivedData = e->data;
    m.dwReceivedDataSize = e->size;
    m.dwMaxResponseDataSize = DP_MTU - ENUM_HEADER - o->dp->desc.appsize;
    hr = h(u, e->type, &m);
    if (SUCCEEDED(hr) && o->dp->state == DP_HOST)
      dp_enum_answer(o->dp, &e->from, m.pvResponseData,
                     m.dwResponseDataSize <= m.dwMaxResponseDataSize ? m.dwResponseDataSize : 0);
    post_return(o, m.pvResponseData, m.pvResponseContext);
    if (m.pAddressSender)
      IDirectPlay8Address_Release(m.pAddressSender);
    if (m.pAddressDevice)
      IDirectPlay8Address_Release(m.pAddressDevice);
    return 0;
  }
  case DPN_MSGID_INDICATE_CONNECT: {
    DPNMSG_INDICATE_CONNECT m;
    DWORD peer;
    memset(&m, 0, sizeof(m));
    m.dwSize = sizeof(m);
    m.pvUserConnectData = e->data;
    m.dwUserConnectDataSize = e->size;
    m.pAddressPlayer = make_addr(o, &e->from);
    m.pAddressDevice = make_addr(o, NULL);
    hr = h(u, e->type, &m);
    peer = dp_join_answer(o->dp, e->conn, SUCCEEDED(hr) ? DP_OK : DPNERR_HOSTREJECTEDCONNECTION,
                          m.pvReplyData, m.dwReplyDataSize);
    if (peer) {
      ctx_set(&o->pend, peer, m.pvPlayerContext);
    } else if (SUCCEEDED(hr)) {
      dp8_ev *a = post(o, DPN_MSGID_INDICATED_CONNECT_ABORTED);
      if (a)
        a->context = m.pvPlayerContext;
    }
    post_return(o, m.pvReplyData, m.pvReplyContext);
    if (m.pAddressPlayer)
      IDirectPlay8Address_Release(m.pAddressPlayer);
    if (m.pAddressDevice)
      IDirectPlay8Address_Release(m.pAddressDevice);
    return 0;
  }
  default:
    return 0;
  }
}

/* Gives the handler the waiting messages of o, one at a time. */
/* Tells the registered lobby (RegisterLobby) the status of the
 * session. */
static void lobby_status(dp8_obj *o, DWORD status) {
  if (o->lobby)
    IDirectPlay8LobbiedApplication_UpdateStatus(o->lobby, o->lobby_conn, status, 0);
}

/* Gives the lobby status that a message causes, or 0. */
static DWORD lobby_status_of(const dp8_ev *e) {
  if (e->type == DPN_MSGID_CONNECT_COMPLETE)
    return SUCCEEDED(e->hr) ? DPLSESSION_CONNECTED : DPLSESSION_COULDNOTCONNECT;
  if (e->type == DPN_MSGID_TERMINATE_SESSION)
    return DPLSESSION_TERMINATED;
  return 0;
}

HRESULT dp8_register_lobby(dp8_obj *o, DPNHANDLE h, IDirectPlay8LobbiedApplication *lobby,
                           DWORD flags) {
  if (flags != DPNLOBBY_REGISTER && flags != DPNLOBBY_UNREGISTER)
    return DPNERR_INVALIDFLAGS;
  if (flags == DPNLOBBY_REGISTER && !lobby)
    return DPNERR_INVALIDPOINTER;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (flags == DPNLOBBY_REGISTER) {
    if (o->lobby)
      return dp_leave(DPNERR_ALREADYREGISTERED);
    IDirectPlay8LobbiedApplication_AddRef(lobby);
    o->lobby = lobby;
    o->lobby_conn = h;
  } else {
    if (!o->lobby)
      return dp_leave(DPNERR_NOTREADY);
    IDirectPlay8LobbiedApplication_Release(o->lobby);
    o->lobby = NULL;
  }
  return dp_leave(DPN_OK);
}

void dp8_dispatch(dp8_obj *o) {
  dp8_ev *e;
  DWORD status;
  if (o->dispatching || !o->handler)
    return;
  o->dispatching = 1;
  while ((e = o->head) != NULL) {
    o->head = e->next;
    if (!o->head)
      o->tail = NULL;
    status = lobby_status_of(e);
    if (deliver(o, e))
      free(e); /* the program keeps the block */
    else
      ev_free(e);
    if (status)
      lobby_status(o, status);
  }
  o->dispatching = 0;
}

/* After each pump of the engine: reports the enumeration, takes the
 * messages of the engine and gives them to the handlers. */
static void after_pump(void) {
  static int busy;
  dp8_obj *o;
  if (busy)
    return;
  busy = 1;
  for (o = dp8_objects; o; o = o->next) {
    int i;
    if (!o->dp || o->dispatching)
      continue;
    enum_step(o);
    drain(o);
    dp8_dispatch(o);
    for (i = 0; i < 2; i++)
      if (o->voice[i])
        o->voice[i]->pump(o->voice[i]->ctx);
  }
  busy = 0;
}

/* ---- The object ---- */

dp8_obj *dp8_new(int kind) {
  dp8_obj *o = (dp8_obj *)calloc(1, sizeof(*o));
  if (!o)
    return NULL;
  o->kind = kind;
  o->ref = 1;
  dp_enter();
  o->next = dp8_objects;
  dp8_objects = o;
  dp_after_pump = after_pump;
  dp_leave(DPN_OK);
  return o;
}

/* Releases the messages, the buffers and the contexts. */
static void obj_clear(dp8_obj *o) {
  while (o->head) {
    dp8_ev *e = o->head;
    o->head = e->next;
    ev_free(e);
  }
  o->tail = NULL;
  while (o->bufs) {
    dp8_buf *b = o->bufs;
    o->bufs = b->next;
    free(b->block);
    free(b);
  }
  ctx_free(&o->ctxs);
  ctx_free(&o->pend);
}

ULONG dp8_release(dp8_obj *o) {
  dp8_obj **pp;
  ULONG n;
  dp_enter();
  n = --o->ref;
  if (n) {
    dp_leave(DPN_OK);
    return n;
  }
  if (o->state != DP8_NEW) {
    o->handler = NULL; /* no message after the last Release */
    dp8_close(o, 0);
  }
  for (pp = &dp8_objects; *pp; pp = &(*pp)->next)
    if (*pp == o) {
      *pp = o->next;
      break;
    }
  if (!dp8_objects)
    dp_after_pump = NULL;
  dp_leave(DPN_OK);
  free(o);
  return 0;
}

HRESULT dp8_initialize(dp8_obj *o, PVOID ctx, PFNDPNMESSAGEHANDLER handler, DWORD flags) {
  (void)flags;
  if (!handler)
    return DPNERR_INVALIDPARAM;
  if (o->state != DP8_NEW)
    return DPNERR_ALREADYINITIALIZED;
  o->dp = dp_object_new(NULL);
  if (!o->dp)
    return DPNERR_OUTOFMEMORY;
  dp_enter();
  o->dp->owner = o;
  o->dp->on_join = on_join;
  o->dp->on_enum = on_enum;
  o->user = ctx;
  o->handler = handler;
  o->state = DP8_IDLE;
  o->caps.dwSize = sizeof(o->caps);
  o->caps.dwConnectTimeout = 200;
  o->caps.dwConnectRetries = 14;
  o->caps.dwTimeoutUntilKeepAlive = 60000;
  o->caps.dwMaxRecvMsgSize = DP_MAX_MSG;
  o->caps.dwNumSendRetries = 10;
  o->caps.dwMaxSendRetryInterval = DP_RTO_MAX;
  return dp_leave(DPN_OK);
}

HRESULT dp8_close(dp8_obj *o, DWORD flags) {
  (void)flags;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  enum_stop(o, DPNERR_USERCANCEL);
  voice_ended(o, DPNERR_USERCANCEL);
  if (in_session(o)) {
    post_destroy_all(o, DPNDESTROYPLAYERREASON_NORMAL, DPNDESTROYGROUPREASON_NORMAL);
    dp_close(o->dp);
    lobby_status(o, DPLSESSION_DISCONNECTED);
  }
  /* The program receives the last messages before Close returns. */
  dp8_dispatch(o);
  if (o->lobby) {
    IDirectPlay8LobbiedApplication_Release(o->lobby);
    o->lobby = NULL;
  }
  obj_clear(o);
  o->dp->owner = NULL;
  o->dp->on_join = NULL;
  o->dp->on_enum = NULL;
  dp_object_free(o->dp);
  o->dp = NULL;
  free(o->name);
  free(o->data);
  o->name = NULL;
  o->data = NULL;
  o->size = 0;
  o->me = 0;
  o->state = DP8_NEW;
  return dp_leave(DPN_OK);
}

/* ---- Providers ---- */

/* Gives the providers (sp is NULL) or the devices of a provider in the
 * buffer of the caller: the structures, then their names. */
HRESULT dp8_enum_sps(dp8_obj *o, const GUID *sp, const GUID *app, DPN_SERVICE_PROVIDER_INFO *info,
                     LPDWORD size, LPDWORD count, DWORD flags) {
  const dp_sp_ops *list[8];
  DWORD n = 0, need = 0, i;
  int k;
  (void)app;
  (void)flags;
  if (!size || !count)
    return DPNERR_INVALIDPOINTER;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  if (sp) {
    list[0] = sp_of(sp);
    if (!list[0])
      return DPNERR_DOESNOTEXIST;
    n = 1;
  } else {
    const dp_sp_ops *s;
    for (k = 0; (s = dp_sp_at(k)) != NULL && n < 8; k++) {
      for (i = 0; i < n; i++)
        if (dp_guid_equal(list[i]->guid, s->guid))
          break;
      if (i == n)
        list[n++] = s;
    }
  }
  for (i = 0; i < n; i++)
    need += (DWORD)sizeof(*info) + (DWORD)(strlen(list[i]->name) + 1) * (DWORD)sizeof(WCHAR);
  if (!info || *size < need) {
    *size = need;
    *count = n;
    return DPNERR_BUFFERTOOSMALL;
  }
  {
    WCHAR *names = (WCHAR *)(void *)(info + n);
    for (i = 0; i < n; i++) {
      memset(&info[i], 0, sizeof(info[i]));
      /* A device has the GUID of its provider: each provider has one. */
      info[i].guid = *dp8_guid_of(list[i]);
      info[i].dwFlags = sp ? DPNSPINFO_DEFAULTDEVICE : 0;
      info[i].pwszName = names;
      names += w_from_u8(list[i]->name, names);
    }
  }
  *size = need;
  *count = n;
  return DPN_OK;
}

HRESULT dp8_sp_caps(dp8_obj *o, const GUID *sp, DPN_SP_CAPS *caps, int set) {
  const dp_sp_ops *ops;
  if (!sp || !caps)
    return DPNERR_INVALIDPOINTER;
  if (caps->dwSize != sizeof(*caps))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  ops = sp_of(sp);
  if (!ops)
    return DPNERR_DOESNOTEXIST;
  if (set)
    return DPN_OK; /* the engine has fixed buffers */
  memset(caps, 0, sizeof(*caps));
  caps->dwSize = sizeof(*caps);
  caps->dwFlags = DPNSPCAPS_SUPPORTSALLADAPTERS | DPNSPCAPS_SUPPORTSTHREADPOOL |
                  (sp_is_ip(ops) ? DPNSPCAPS_SUPPORTSBROADCAST : 0);
  caps->dwNumThreads = 1;
  caps->dwDefaultEnumCount = ENUM_COUNT;
  caps->dwDefaultEnumRetryInterval = ENUM_RETRY_MS;
  caps->dwDefaultEnumTimeout = ENUM_TIMEOUT_MS;
  caps->dwMaxEnumPayloadSize = DP_MTU - ENUM_HEADER;
  caps->dwBuffersPerThread = 1;
  caps->dwSystemBufferSize = DP_MTU + DP_HDR + DP_RHDR;
  return DPN_OK;
}

HRESULT dp8_get_caps(dp8_obj *o, DPN_CAPS *caps) {
  if (!caps)
    return DPNERR_INVALIDPOINTER;
  if (caps->dwSize != sizeof(DPN_CAPS) && caps->dwSize != sizeof(DPN_CAPS_EX))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  memcpy((BYTE *)caps + sizeof(DWORD), (BYTE *)&o->caps + sizeof(DWORD),
         caps->dwSize - sizeof(DWORD));
  return DPN_OK;
}

HRESULT dp8_set_caps(dp8_obj *o, const DPN_CAPS *caps) {
  if (!caps)
    return DPNERR_INVALIDPOINTER;
  if (caps->dwSize != sizeof(DPN_CAPS) && caps->dwSize != sizeof(DPN_CAPS_EX))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  memcpy((BYTE *)&o->caps + sizeof(DWORD), (const BYTE *)caps + sizeof(DWORD),
         caps->dwSize - sizeof(DWORD));
  return DPN_OK;
}

/* ---- The session ---- */

/* Copies the strings and the data of an application description into
 * a DPSESSIONDESC2 for the engine (UTF-8 strings). */
static void desc_to_dp(const DPN_APPLICATION_DESC *d, DPSESSIONDESC2 *sd, char **name, char **pw,
                       int any_password) {
  memset(sd, 0, sizeof(*sd));
  sd->dwSize = sizeof(*sd);
  sd->guidInstance = d->guidInstance;
  sd->guidApplication = d->guidApplication;
  sd->dwMaxPlayers = d->dwMaxPlayers;
  sd->dwUser1 = d->dwFlags;
  *name = u8_from_w(d->pwszSessionName);
  *pw = (any_password || (d->dwFlags & DPNSESSION_REQUIREPASSWORD)) ? u8_from_w(d->pwszPassword)
                                                                    : NULL;
  sd->SGFX_U1 lpszSessionNameA = *name;
  sd->SGFX_U2 lpszPasswordA = *pw;
}

/* Copies the application data of a description into the session. */
static void set_appdata(dp_desc *d, const DPN_APPLICATION_DESC *a) {
  free(d->appdata);
  d->appdata = NULL;
  d->appsize = 0;
  if (a->dwApplicationReservedDataSize && a->pvApplicationReservedData) {
    d->appdata = (unsigned char *)malloc(a->dwApplicationReservedDataSize);
    if (d->appdata) {
      memcpy(d->appdata, a->pvApplicationReservedData, a->dwApplicationReservedDataSize);
      d->appsize = a->dwApplicationReservedDataSize;
    }
  }
}

/* Creates the local player with the local information. */
static HRESULT create_me(dp8_obj *o, PVOID player_ctx) {
  dp_op op;
  HRESULT hr;
  dp8_ev *e;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_CREATE;
  op.sname = o->name;
  op.data = o->data;
  op.size = o->size;
  hr = dp_do_op(o->dp, &op);
  if (FAILED(hr))
    return map_hr(hr);
  o->me = op.id;
  if (o->kind != DP8_CLIENT && (e = post(o, DPN_MSGID_CREATE_PLAYER)) != NULL) {
    e->id = o->me;
    e->context = player_ctx;
  }
  return DPN_OK;
}

HRESULT dp8_host(dp8_obj *o, const DPN_APPLICATION_DESC *desc, IDirectPlay8Address **devices,
                 DWORD count, PVOID player_ctx, DWORD flags) {
  DPSESSIONDESC2 sd;
  char *name, *pw;
  HRESULT hr;
  (void)flags;
  if (!desc || !devices || !count)
    return DPNERR_INVALIDPOINTER;
  if (desc->dwSize != sizeof(*desc) ||
      !(desc->dwFlags & DPNSESSION_CLIENT_SERVER) != (o->kind == DP8_PEER))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (o->state != DP8_IDLE)
    return dp_leave(o->state == DP8_HOST ? DPNERR_HOSTING : DPNERR_ALREADYCONNECTED);
  enum_stop(o, DPNERR_USERCANCEL);
  hr = use_address(o, devices[0], DPNERR_INVALIDDEVICEADDRESS);
  if (FAILED(hr))
    return dp_leave(hr);
  desc_to_dp(desc, &sd, &name, &pw, 0);
  hr = dps_open(o->dp, 0, &sd, DPOPEN_CREATE);
  free(name);
  free(pw);
  if (FAILED(hr))
    return dp_leave(hr == DPERR_CANNOTCREATESERVER ? DPNERR_INVALIDDEVICEADDRESS : map_hr(hr));
  set_appdata(&o->dp->desc, desc);
  o->state = DP8_HOST;
  hr = create_me(o, player_ctx);
  if (FAILED(hr)) {
    dp_close(o->dp);
    o->state = DP8_IDLE;
  }
  lobby_status(o, SUCCEEDED(hr) ? DPLSESSION_CONNECTED : DPLSESSION_COULDNOTCONNECT);
  return dp_leave(hr);
}

/* Sends enumeration requests until a session of the application (and
 * of the instance, when it is not GUID_NULL) answers. */
static const dp_found *find_session(dp8_obj *o, const DPN_APPLICATION_DESC *desc) {
  dp_object *dp = o->dp;
  unsigned long start = dp_ticks(), last = 0;
  dp_wr_free(&dp->enum_data);
  dp->enum_app = desc->guidApplication;
  dp_found_free(dp);
  for (;;) {
    const dp_found *f;
    unsigned long now = dp_ticks();
    for (f = dp->found; f; f = f->next)
      if (dp_guid_equal(&desc->guidInstance, &dp_guid_null) ||
          dp_guid_equal(&desc->guidInstance, &f->desc.instance))
        return f;
    if (now - start >= FIND_MS)
      return NULL;
    if (!last || now - last >= DP_ENUM_RESEND_MS) {
      dp_enum_send(dp);
      last = now ? now : 1;
    }
    dp_pump_all();
    dp_sleep();
  }
}

/* Puts the players, the groups and the members of a session that the
 * local peer joined. */
static void post_session(dp8_obj *o) {
  dp_ent *e;
  dp_lnk *l;
  dp8_ev *v;
  for (e = o->dp->ents; e; e = e->next)
    if (!e->group && (v = post(o, DPN_MSGID_CREATE_PLAYER)) != NULL)
      v->id = e->id;
  for (e = o->dp->ents; e; e = e->next)
    if (e->group && (v = post(o, DPN_MSGID_CREATE_GROUP)) != NULL)
      v->id = e->id;
  for (l = o->dp->lnks; l; l = l->next)
    if (!l->is_group && (v = post(o, DPN_MSGID_ADD_PLAYER_TO_GROUP)) != NULL) {
      v->id = l->group;
      v->id2 = l->member;
    }
}

/* Joins the session at an address. */
static HRESULT join(dp8_obj *o, const DPN_APPLICATION_DESC *desc, IDirectPlay8Address *host,
                    const void *data, DWORD size, PVOID player_ctx) {
  dp_object *dp = o->dp;
  const dp_found *f;
  DPSESSIONDESC2 sd;
  char *name, *pw;
  HRESULT hr = dp_sp_open(dp, 0);
  if (FAILED(hr))
    return DPNERR_INVALIDDEVICEADDRESS;
  f = find_session(o, desc);
  if (!f)
    return DPNERR_NOCONNECTION;
  desc_to_dp(desc, &sd, &name, &pw, 1);
  sd.guidInstance = f->desc.instance;
  dp_wr_free(&dp->join_data);
  dp_putbytes(&dp->join_data, data, size);
  hr = dps_open(dp, 0, &sd, DPOPEN_JOIN);
  free(name);
  free(pw);
  (void)host;
  if (FAILED(hr)) {
    if (hr == DPERR_INVALIDPASSWORD || hr == DPNERR_SESSIONFULL)
      return hr == DPERR_INVALIDPASSWORD ? DPNERR_INVALIDPASSWORD : hr;
    return hr == DPERR_NOCONNECTION ? DPNERR_NOCONNECTION : DPNERR_HOSTREJECTEDCONNECTION;
  }
  /* The session state has all that came before: drop its messages. */
  dp_queue_free(dp);
  o->state = DP8_JOINED;
  if (o->kind == DP8_PEER)
    post_session(o);
  hr = create_me(o, player_ctx);
  if (FAILED(hr)) {
    while (o->head) { /* drop the messages of the session */
      dp8_ev *e = o->head;
      o->head = e->next;
      ev_free(e);
    }
    o->tail = NULL;
    dp_close(dp);
    o->state = DP8_IDLE;
  }
  return hr;
}

HRESULT dp8_connect(dp8_obj *o, const DPN_APPLICATION_DESC *desc, IDirectPlay8Address *host,
                    IDirectPlay8Address *device, const void *data, DWORD size, PVOID player_ctx,
                    PVOID ctx, PDPNHANDLE handle, DWORD flags) {
  HRESULT hr;
  dp8_ev *e;
  DPNHANDLE h = 0;
  if (!desc || !host || (size && !data))
    return DPNERR_INVALIDPOINTER;
  if (desc->dwSize != sizeof(*desc))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (o->state != DP8_IDLE)
    return dp_leave(o->state == DP8_HOST ? DPNERR_HOSTING : DPNERR_ALREADYCONNECTED);
  enum_stop(o, DPNERR_USERCANCEL);
  hr = use_address(o, host, DPNERR_INVALIDHOSTADDRESS);
  if (FAILED(hr) && device)
    hr = use_address(o, device, DPNERR_INVALIDDEVICEADDRESS);
  if (SUCCEEDED(hr))
    hr = join(o, desc, host, data, size, player_ctx);
  if (!(flags & DPNOP_SYNC)) {
    h = new_handle(o);
    if (handle)
      *handle = h;
  }
  e = post_data(o, DPN_MSGID_CONNECT_COMPLETE, o->dp->join_reply.p, o->dp->join_reply.len);
  if (e) {
    e->handle = h;
    e->context = ctx;
    e->hr = hr;
    e->id = SUCCEEDED(hr) ? o->me : 0;
  }
  dp_wr_free(&o->dp->join_reply);
  if (flags & DPNOP_SYNC) {
    dp8_dispatch(o);
    return dp_leave(hr);
  }
  return dp_leave(DPNSUCCESS_PENDING);
}

HRESULT dp8_enum_hosts(dp8_obj *o, const DPN_APPLICATION_DESC *desc, IDirectPlay8Address *host,
                       IDirectPlay8Address *device, PVOID data, DWORD size, DWORD count,
                       DWORD retry, DWORD timeout, PVOID ctx, PDPNHANDLE handle, DWORD flags) {
  dp_object *dp;
  HRESULT hr;
  if (!desc || (!host && !device) || (size && !data))
    return DPNERR_INVALIDPOINTER;
  if (desc->dwSize != sizeof(*desc))
    return DPNERR_INVALIDPARAM;
  if (size > DP_MTU - ENUM_HEADER)
    return DPNERR_ENUMQUERYTOOLARGE;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  dp = o->dp;
  if (in_session(o))
    return dp_leave(DPNERR_ALREADYCONNECTED);
  if (o->enum_on)
    return dp_leave(DPNERR_INVALIDCOMMAND);
  hr = host ? use_address(o, host, DPNERR_INVALIDHOSTADDRESS)
            : use_address(o, device, DPNERR_INVALIDDEVICEADDRESS);
  if (SUCCEEDED(hr) && FAILED(dp_sp_open(dp, 0)))
    hr = DPNERR_INVALIDDEVICEADDRESS;
  if (FAILED(hr))
    return dp_leave(hr);
  dp->enum_app = desc->guidApplication;
  dp_wr_free(&dp->enum_data);
  dp_putbytes(&dp->enum_data, data, size);
  dp_found_free(dp);
  o->enum_on = 1;
  o->enum_sync = (flags & DPNOP_SYNC) != 0;
  o->enum_ctx = ctx;
  o->enum_left = count ? count : ENUM_COUNT;
  o->enum_retry = retry ? retry : ENUM_RETRY_MS;
  o->enum_timeout = timeout ? timeout : ENUM_TIMEOUT_MS;
  o->enum_last = dp_ticks() - o->enum_retry;
  if (o->enum_sync) {
    o->enum_handle = 0;
    while (o->enum_on) {
      dp_pump_all(); /* the responses go to the handler here */
      enum_step(o);
      dp8_dispatch(o);
      if (o->enum_on)
        dp_sleep();
    }
    return dp_leave(DPN_OK);
  }
  o->enum_handle = new_handle(o);
  if (handle)
    *handle = o->enum_handle;
  enum_step(o);
  return dp_leave(DPNSUCCESS_PENDING);
}

HRESULT dp8_cancel(dp8_obj *o, DPNHANDLE handle, DWORD flags) {
  HRESULT hr = DPN_OK;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (handle) {
    if (o->enum_on && handle == o->enum_handle)
      enum_stop(o, DPNERR_USERCANCEL);
    else
      hr = DPNERR_INVALIDHANDLE; /* the other operations end at once */
  } else if (flags & (DPNCANCEL_ENUM | DPNCANCEL_ALL_OPERATIONS)) {
    enum_stop(o, DPNERR_USERCANCEL);
  } else if (!(flags & (DPNCANCEL_CONNECT | DPNCANCEL_SEND | DPNCANCEL_PLAYER_SENDS))) {
    hr = DPNERR_INVALIDFLAGS;
  }
  return dp_leave(hr);
}

HRESULT dp8_terminate(dp8_obj *o, PVOID data, DWORD size) {
  dp8_ev *e;
  if (size && !data)
    return DPNERR_INVALIDPOINTER;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (o->state != DP8_HOST)
    return dp_leave(DPNERR_NOTHOST);
  e = post_data(o, DPN_MSGID_TERMINATE_SESSION, data, size);
  if (e)
    e->hr = DPNERR_HOSTTERMINATEDSESSION;
  post_destroy_all(o, DPNDESTROYPLAYERREASON_SESSIONTERMINATED,
                   DPNDESTROYGROUPREASON_SESSIONTERMINATED);
  dp_close(o->dp);
  o->state = DP8_LOST;
  return dp_leave(DPN_OK);
}

HRESULT dp8_destroy_player(dp8_obj *o, DPNID player, const void *data, DWORD size) {
  dp_op op;
  HRESULT hr;
  dp8_ev *e;
  if (size && !data)
    return DPNERR_INVALIDPOINTER;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (o->state != DP8_HOST)
    return dp_leave(DPNERR_NOTHOST);
  if (player == o->me || !dp_player(o->dp, player))
    return dp_leave(DPNERR_INVALIDPLAYER);
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_DESTROY;
  op.id = player;
  op.flags = DP_OPF_DP8 | DPNDESTROYPLAYERREASON_HOSTDESTROYEDPLAYER;
  hr = map_hr(dp_do_op(o->dp, &op));
  if (SUCCEEDED(hr) && (e = post(o, DPN_MSGID_DESTROY_PLAYER)) != NULL) {
    e->id = player;
    e->value = DPNDESTROYPLAYERREASON_HOSTDESTROYEDPLAYER;
  }
  if (SUCCEEDED(hr))
    auto_destruct(o);
  return dp_leave(hr);
}

/* ---- Sending and receiving ---- */

HRESULT dp8_send(dp8_obj *o, DPNID to, const DPN_BUFFER_DESC *bufs, DWORD count, PVOID ctx,
                 PDPNHANDLE handle, DWORD flags) {
  dp_object *dp;
  BYTE *msg;
  DWORD size = 0, i;
  dp_ent *g;
  HRESULT hr;
  if (count && !bufs)
    return DPNERR_INVALIDPOINTER;
  for (i = 0; i < count; i++) {
    if (bufs[i].dwBufferSize && !bufs[i].pBufferData)
      return DPNERR_INVALIDPOINTER;
    size += bufs[i].dwBufferSize;
  }
  if (size > DP_MAX_MSG - 64)
    return DPNERR_SENDTOOLARGE;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  dp = o->dp;
  if (!in_session(o))
    return dp_leave(o->state == DP8_LOST ? DPNERR_CONNECTIONLOST : DPNERR_NOCONNECTION);
  g = to ? dp_ent_find(dp, to) : NULL;
  if (to && !g)
    return dp_leave(DPNERR_INVALIDPLAYER);
  msg = (BYTE *)malloc(size ? size : 1);
  if (!msg)
    return dp_leave(DPNERR_OUTOFMEMORY);
  for (size = 0, i = 0; i < count; i++) {
    memcpy(msg + size, bufs[i].pBufferData, bufs[i].dwBufferSize);
    size += bufs[i].dwBufferSize;
  }
  hr = map_hr(
      dp_route(dp, DP_KIND_DATA, o->me, to, (flags & DPNSEND_GUARANTEED) ? DPSEND_GUARANTEED : 0, msg, size));
  /* The engine does not give a message to its sender: DirectPlay 8
   * does, unless DPNSEND_NOLOOPBACK is set. */
  if (SUCCEEDED(hr) && o->kind != DP8_CLIENT &&
      (to == o->me ||
       (!(flags & DPNSEND_NOLOOPBACK) && (!to || (g->group && dp_in_group(dp, to, o->me, 0)))))) {
    dp8_ev *e = post_data(o, DPN_MSGID_RECEIVE, msg, size);
    if (e)
      e->id = o->me;
  }
  free(msg);
  if ((flags & DPNOP_SYNC) || FAILED(hr))
    return dp_leave(hr);
  {
    DPNHANDLE h = new_handle(o);
    if (handle)
      *handle = h;
    if (!(flags & DPNSEND_NOCOMPLETE)) {
      dp8_ev *e = post(o, DPN_MSGID_SEND_COMPLETE);
      if (e) {
        e->handle = h;
        e->context = ctx;
        e->hr = hr;
      }
    }
  }
  return dp_leave(DPNSUCCESS_PENDING);
}

HRESULT dp8_return_buffer(dp8_obj *o, DPNHANDLE buffer) {
  dp8_buf **pp;
  dp_enter();
  for (pp = &o->bufs; *pp; pp = &(*pp)->next)
    if ((*pp)->handle == buffer) {
      dp8_buf *b = *pp;
      *pp = b->next;
      free(b->block);
      free(b);
      return dp_leave(DPN_OK);
    }
  return dp_leave(DPNERR_INVALIDHANDLE);
}

HRESULT dp8_queue_info(dp8_obj *o, DPNID player, LPDWORD msgs, LPDWORD bytes) {
  dp_peer *p;
  dp_pkt *k;
  DWORD n = 0, b = 0;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (!in_session(o))
    return dp_leave(DPNERR_NOCONNECTION);
  if (!dp_player(o->dp, player))
    return dp_leave(DPNERR_INVALIDPLAYER);
  p = peer_of(o, player);
  for (k = p ? p->queue : NULL; k; k = k->next) {
    n++;
    b += (DWORD)k->len;
  }
  if (msgs)
    *msgs = n;
  if (bytes)
    *bytes = b;
  return dp_leave(DPN_OK);
}

HRESULT dp8_connection_info(dp8_obj *o, DPNID player, DPN_CONNECTION_INFO *info) {
  dp_peer *p;
  if (!info)
    return DPNERR_INVALIDPOINTER;
  if (info->dwSize != sizeof(*info))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (!in_session(o))
    return dp_leave(DPNERR_NOCONNECTION);
  p = peer_of(o, player);
  if (!p)
    return dp_leave(DPNERR_INVALIDPLAYER);
  memset(info, 0, sizeof(*info));
  info->dwSize = sizeof(*info);
  /* The engine keeps the retransmission time, about two round trips. */
  info->dwRoundTripLatencyMS = (DWORD)(p->rto / 2);
  return dp_leave(DPN_OK);
}

/* ---- The application description ---- */

HRESULT dp8_get_desc(dp8_obj *o, DPN_APPLICATION_DESC *desc, LPDWORD size) {
  const dp_desc *d;
  DWORD nname, npw, need;
  BYTE *p;
  if (!size)
    return DPNERR_INVALIDPOINTER;
  if (desc && *size >= sizeof(*desc) && desc->dwSize != sizeof(*desc))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (!in_session(o))
    return dp_leave(DPNERR_NOCONNECTION);
  d = &o->dp->desc;
  nname = w_from_u8(d->name, NULL);
  npw = o->state == DP8_HOST ? w_from_u8(d->password, NULL) : 0;
  need = (DWORD)sizeof(*desc) + (nname + npw) * (DWORD)sizeof(WCHAR) + d->appsize;
  if (!desc || *size < need) {
    *size = need;
    return dp_leave(DPNERR_BUFFERTOOSMALL);
  }
  memset(desc, 0, sizeof(*desc));
  desc->dwSize = sizeof(*desc);
  desc->dwFlags = d->user[0];
  desc->guidInstance = d->instance;
  desc->guidApplication = d->application;
  desc->dwMaxPlayers = d->max_players;
  desc->dwCurrentPlayers = dp_player_count(o->dp);
  p = (BYTE *)(desc + 1);
  if (nname) {
    desc->pwszSessionName = (WCHAR *)(void *)p;
    p += w_from_u8(d->name, desc->pwszSessionName) * sizeof(WCHAR);
  }
  if (npw) {
    desc->pwszPassword = (WCHAR *)(void *)p;
    p += w_from_u8(d->password, desc->pwszPassword) * sizeof(WCHAR);
  }
  if (d->appsize) {
    desc->pvApplicationReservedData = p;
    desc->dwApplicationReservedDataSize = d->appsize;
    memcpy(p, d->appdata, d->appsize);
  }
  *size = need;
  return dp_leave(DPN_OK);
}

HRESULT dp8_set_desc(dp8_obj *o, const DPN_APPLICATION_DESC *desc) {
  dp_op op;
  DPSESSIONDESC2 sd;
  char *name, *pw;
  HRESULT hr;
  if (!desc)
    return DPNERR_INVALIDPOINTER;
  if (desc->dwSize != sizeof(*desc))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (o->state != DP8_HOST)
    return dp_leave(DPNERR_NOTHOST);
  if (desc->dwMaxPlayers && desc->dwMaxPlayers < dp_player_count(o->dp))
    return dp_leave(DPNERR_INVALIDPARAM);
  desc_to_dp(desc, &sd, &name, &pw, 0);
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_SETDESC;
  dp_desc_in(&op.desc, &sd, 0);
  free(name);
  free(pw);
  op.desc.instance = o->dp->desc.instance;
  op.desc.application = o->dp->desc.application;
  op.desc.user[0] = (o->dp->desc.user[0] & DPNSESSION_CLIENT_SERVER) |
                    (desc->dwFlags & ~(DWORD)DPNSESSION_CLIENT_SERVER);
  if (op.desc.password)
    op.desc.flags |= DPSESSION_PASSWORDREQUIRED;
  set_appdata(&op.desc, desc);
  hr = map_hr(dp_do_op(o->dp, &op));
  dp_desc_free(&op.desc);
  if (SUCCEEDED(hr))
    post(o, DPN_MSGID_APPLICATION_DESC);
  return dp_leave(hr);
}

/* ---- Groups ---- */

/* Does a change of a group or of the local player for o. */
static HRESULT do_op(dp8_obj *o, dp_op *op) { return map_hr(dp_do_op(o->dp, op)); }

/* Starts a method that needs a session (and is not for a client).
 * Gives an error, or DPN_OK with the lock held. */
static HRESULT need_session(dp8_obj *o) {
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (!in_session(o))
    return dp_leave(o->state == DP8_LOST ? DPNERR_CONNECTIONLOST : DPNERR_NOCONNECTION);
  return DPN_OK;
}

/* Sets the name and the data of a player or a group from the fields of
 * an information structure. */
static HRESULT set_name_data(dp8_obj *o, DPNID id, int group, DWORD info_flags, const WCHAR *name,
                             const void *data, DWORD size) {
  dp_op op;
  HRESULT hr = DPN_OK;
  if (info_flags & DPNINFO_NAME) {
    char *u = u8_from_w(name);
    memset(&op, 0, sizeof(op));
    op.code = DP_OP_SETNAME;
    op.id = id;
    op.group = group;
    op.flags = DP_OPF_DP8;
    op.sname = u;
    hr = do_op(o, &op);
    free(u);
  }
  if (SUCCEEDED(hr) && (info_flags & DPNINFO_DATA)) {
    memset(&op, 0, sizeof(op));
    op.code = DP_OP_SETDATA;
    op.id = id;
    op.group = group;
    op.flags = DP_OPF_DP8;
    op.data = (const unsigned char *)data;
    op.size = size;
    hr = do_op(o, &op);
  }
  return hr;
}

HRESULT dp8_create_group(dp8_obj *o, const DPN_GROUP_INFO *info, PVOID group_ctx, PVOID ctx,
                         PDPNHANDLE handle, DWORD flags) {
  dp_op op;
  char *name;
  HRESULT hr;
  dp8_ev *e;
  if (!info)
    return DPNERR_INVALIDPOINTER;
  if (info->dwSize != sizeof(*info))
    return DPNERR_INVALIDPARAM;
  hr = need_session(o);
  if (FAILED(hr))
    return hr;
  name = (info->dwInfoFlags & DPNINFO_NAME) ? u8_from_w(info->pwszName) : NULL;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_CREATE;
  op.group = 1;
  op.flags = (info->dwGroupFlags << DP_GROUP_DP8_SHIFT) & DP_GROUP_DP8;
  op.sname = name;
  if (info->dwInfoFlags & DPNINFO_DATA) {
    op.data = (const unsigned char *)info->pvData;
    op.size = info->dwDataSize;
  }
  hr = do_op(o, &op);
  free(name);
  if (FAILED(hr))
    hr = DPNERR_CANTCREATEGROUP;
  else if ((e = post(o, DPN_MSGID_CREATE_GROUP)) != NULL) {
    e->id = op.id;
    e->id2 = o->me;
    e->context = group_ctx;
  }
  return dp_leave(op_result(o, hr, ctx, handle, flags));
}

HRESULT dp8_destroy_group(dp8_obj *o, DPNID group, PVOID ctx, PDPNHANDLE handle, DWORD flags) {
  dp_op op;
  HRESULT hr = need_session(o);
  dp8_ev *e;
  if (FAILED(hr))
    return hr;
  if (!dp_group(o->dp, group))
    return dp_leave(DPNERR_INVALIDGROUP);
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_DESTROY;
  op.id = group;
  op.group = 1;
  op.flags = DP_OPF_DP8 | DPNDESTROYGROUPREASON_NORMAL;
  hr = do_op(o, &op);
  if (SUCCEEDED(hr) && (e = post(o, DPN_MSGID_DESTROY_GROUP)) != NULL) {
    e->id = group;
    e->value = DPNDESTROYGROUPREASON_NORMAL;
  }
  return dp_leave(op_result(o, hr, ctx, handle, flags));
}

HRESULT dp8_member(dp8_obj *o, int add, DPNID group, DPNID player, PVOID ctx, PDPNHANDLE handle,
                   DWORD flags) {
  dp_op op;
  HRESULT hr = need_session(o);
  dp8_ev *e;
  if (FAILED(hr))
    return hr;
  if (!dp_group(o->dp, group))
    return dp_leave(DPNERR_INVALIDGROUP);
  if (!dp_player(o->dp, player))
    return dp_leave(DPNERR_INVALIDPLAYER);
  if (dp_in_group(o->dp, group, player, 0) == add)
    return dp_leave(add ? DPNERR_PLAYERALREADYINGROUP : DPNERR_PLAYERNOTINGROUP);
  memset(&op, 0, sizeof(op));
  op.code = add ? DP_OP_ADDMEMBER : DP_OP_DELMEMBER;
  op.id = group;
  op.id2 = player;
  hr = do_op(o, &op);
  if (SUCCEEDED(hr) && (e = post(o, add ? DPN_MSGID_ADD_PLAYER_TO_GROUP
                                        : DPN_MSGID_REMOVE_PLAYER_FROM_GROUP)) != NULL) {
    e->id = group;
    e->id2 = player;
  }
  return dp_leave(op_result(o, hr, ctx, handle, flags));
}

HRESULT dp8_set_group_info(dp8_obj *o, DPNID group, const DPN_GROUP_INFO *info, PVOID ctx,
                           PDPNHANDLE handle, DWORD flags) {
  HRESULT hr;
  dp8_ev *e;
  if (!info)
    return DPNERR_INVALIDPOINTER;
  if (info->dwSize != sizeof(*info))
    return DPNERR_INVALIDPARAM;
  hr = need_session(o);
  if (FAILED(hr))
    return hr;
  if (!dp_group(o->dp, group))
    return dp_leave(DPNERR_INVALIDGROUP);
  hr =
      set_name_data(o, group, 1, info->dwInfoFlags, info->pwszName, info->pvData, info->dwDataSize);
  if (SUCCEEDED(hr) && (e = post(o, DPN_MSGID_GROUP_INFO)) != NULL)
    e->id = group;
  return dp_leave(op_result(o, hr, ctx, handle, flags));
}

/* Writes the name and the data of an entity after an information
 * structure (DPN_PLAYER_INFO and DPN_GROUP_INFO start the same). Gives
 * the bytes, or DPNERR_BUFFERTOOSMALL with *size set. */
static HRESULT info_out(const dp_ent *e, DPN_PLAYER_INFO *info, LPDWORD size, DWORD extra) {
  DWORD nname = w_from_u8(e->sname, NULL);
  DWORD need = (DWORD)sizeof(*info) + nname * (DWORD)sizeof(WCHAR) + e->size;
  BYTE *p;
  if (!info || *size < need) {
    *size = need;
    return DPNERR_BUFFERTOOSMALL;
  }
  memset(info, 0, sizeof(*info));
  info->dwSize = sizeof(*info);
  info->dwInfoFlags = DPNINFO_NAME | DPNINFO_DATA;
  info->dwPlayerFlags = extra;
  p = (BYTE *)(info + 1);
  if (nname) {
    info->pwszName = (WCHAR *)(void *)p;
    p += w_from_u8(e->sname, info->pwszName) * sizeof(WCHAR);
  }
  if (e->size) {
    info->pvData = p;
    info->dwDataSize = e->size;
    memcpy(p, e->data, e->size);
  }
  *size = need;
  return DPN_OK;
}

HRESULT dp8_get_group_info(dp8_obj *o, DPNID group, DPN_GROUP_INFO *info, LPDWORD size) {
  dp_ent *g;
  HRESULT hr;
  if (!size)
    return DPNERR_INVALIDPOINTER;
  if (info && *size >= sizeof(*info) && info->dwSize != sizeof(*info))
    return DPNERR_INVALIDPARAM;
  hr = need_session(o);
  if (FAILED(hr))
    return hr;
  g = dp_group(o->dp, group);
  if (!g)
    return dp_leave(DPNERR_INVALIDGROUP);
  return dp_leave(info_out(g, (DPN_PLAYER_INFO *)(void *)info, size,
                           (g->flags & DP_GROUP_DP8) >> DP_GROUP_DP8_SHIFT));
}

HRESULT dp8_enum_ids(dp8_obj *o, DPNID group, DPNID *ids, LPDWORD count, DWORD flags) {
  dp_ent *e;
  DWORD n = 0, cap;
  HRESULT hr;
  if (!count)
    return DPNERR_INVALIDPOINTER;
  if (!group && !(flags & (DPNENUM_PLAYERS | DPNENUM_GROUPS)))
    return DPNERR_INVALIDFLAGS;
  hr = need_session(o);
  if (FAILED(hr))
    return hr;
  if (group && !dp_group(o->dp, group))
    return dp_leave(DPNERR_INVALIDGROUP);
  cap = ids ? *count : 0;
  for (e = o->dp->ents; e; e = e->next) {
    int take = group ? !e->group && dp_in_group(o->dp, group, e->id, 0)
                     : (flags & (e->group ? DPNENUM_GROUPS : DPNENUM_PLAYERS)) != 0;
    if (!take)
      continue;
    if (n < cap)
      ids[n] = e->id;
    n++;
  }
  *count = n;
  if (n > cap)
    return dp_leave(DPNERR_BUFFERTOOSMALL);
  return dp_leave(group && !n ? DPNSUCCESS_NOPLAYERSINGROUP : DPN_OK);
}

/* ---- Players ---- */

HRESULT dp8_set_info(dp8_obj *o, const DPN_PLAYER_INFO *info, PVOID ctx, PDPNHANDLE handle,
                     DWORD flags) {
  HRESULT hr = DPN_OK;
  dp8_ev *e;
  if (!info)
    return DPNERR_INVALIDPOINTER;
  if (info->dwSize != sizeof(*info) ||
      ((info->dwInfoFlags & DPNINFO_DATA) && info->dwDataSize && !info->pvData))
    return DPNERR_INVALIDPARAM;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  if (info->dwInfoFlags & DPNINFO_NAME) {
    free(o->name);
    o->name = u8_from_w(info->pwszName);
  }
  if (info->dwInfoFlags & DPNINFO_DATA) {
    free(o->data);
    o->data = NULL;
    o->size = 0;
    if (info->dwDataSize && (o->data = (BYTE *)malloc(info->dwDataSize)) != NULL) {
      memcpy(o->data, info->pvData, info->dwDataSize);
      o->size = info->dwDataSize;
    }
  }
  if (!in_session(o))
    return dp_leave(op_result(o, DPN_OK, ctx, handle, flags));
  hr =
      set_name_data(o, o->me, 0, info->dwInfoFlags, info->pwszName, info->pvData, info->dwDataSize);
  if (SUCCEEDED(hr) && o->kind == DP8_PEER && (e = post(o, DPN_MSGID_PEER_INFO)) != NULL)
    e->id = o->me;
  return dp_leave(op_result(o, hr, ctx, handle, flags));
}

HRESULT dp8_get_info(dp8_obj *o, DPNID player, DPN_PLAYER_INFO *info, LPDWORD size) {
  dp_ent *e;
  HRESULT hr;
  if (!size)
    return DPNERR_INVALIDPOINTER;
  if (info && *size >= sizeof(*info) && info->dwSize != sizeof(*info))
    return DPNERR_INVALIDPARAM;
  hr = need_session(o);
  if (FAILED(hr))
    return hr;
  e = dp_player(o->dp, player);
  if (!e)
    return dp_leave(o->kind == DP8_CLIENT ? DPNERR_NOHOSTPLAYER : DPNERR_INVALIDPLAYER);
  return dp_leave(info_out(e, info, size,
                           (player == o->me ? DPNPLAYER_LOCAL : 0) |
                               (e->peer == DP_HOST_PEER ? DPNPLAYER_HOST : 0)));
}

HRESULT dp8_context(dp8_obj *o, DPNID id, int group, PVOID *ctx) {
  dp8_ctx **s, *list;
  if (!ctx)
    return DPNERR_INVALIDPOINTER;
  if (o->state == DP8_NEW)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  list = o->ctxs;
  s = ctx_slot(&list, id);
  if (!s || !o->dp || (group ? !dp_group(o->dp, id) : !dp_player(o->dp, id)))
    return dp_leave(group ? DPNERR_INVALIDGROUP : DPNERR_INVALIDPLAYER);
  *ctx = (*s)->ctx;
  return dp_leave(DPN_OK);
}

/* ---- Addresses ---- */

HRESULT dp8_get_address(dp8_obj *o, DPNID player, IDirectPlay8Address **addr) {
  dp_peer *p;
  HRESULT hr;
  if (!addr)
    return DPNERR_INVALIDPOINTER;
  hr = need_session(o);
  if (FAILED(hr))
    return hr;
  p = peer_of(o, player);
  /* The host connects to each peer; a peer connects only to the host. */
  if (!p)
    return dp_leave(DPNERR_INVALIDPLAYER);
  *addr = make_addr(o, &p->addr);
  return dp_leave(*addr ? DPN_OK : DPNERR_OUTOFMEMORY);
}

HRESULT dp8_local_addresses(dp8_obj *o, IDirectPlay8Address **addrs, LPDWORD count) {
  HRESULT hr;
  if (!count)
    return DPNERR_INVALIDPOINTER;
  hr = need_session(o);
  if (FAILED(hr))
    return hr;
  if (o->state != DP8_HOST)
    return dp_leave(DPNERR_NOTHOST);
  if (!addrs || *count < 1) {
    *count = 1;
    return dp_leave(DPNERR_BUFFERTOOSMALL);
  }
  /* The provider and the port: the engine does not list the adapters. */
  addrs[0] = make_addr(o, NULL);
  if (addrs[0] && sp_is_ip(o->dp->sp.ops) && !o->dp->sp.port)
    dp8_addr_set_host(addrs[0], &CLSID_DP8SP_TCPIP, NULL, DP_DEFAULT_PORT);
  *count = 1;
  return dp_leave(addrs[0] ? DPN_OK : DPNERR_OUTOFMEMORY);
}

/* ---- The transport of DirectPlay Voice ---- */

HRESULT dp8_voice_attach(dp8_obj *o, int slot, dp8_voice *v) {
  dp_enter();
  if (v && o->voice[slot])
    return dp_leave(DPNERR_ALREADYREGISTERED);
  o->voice[slot] = v;
  if (o->dp)
    o->dp->voice = o->voice[0] || o->voice[1];
  return dp_leave(DPN_OK);
}

HRESULT dp8_voice_send(dp8_obj *o, DPNID to, const void *data, DWORD size, int reliable) {
  HRESULT hr;
  if (size > DP_MAX_MSG - 64)
    return DPNERR_SENDTOOLARGE;
  dp_enter();
  if (!in_session(o))
    return dp_leave(DPNERR_NOCONNECTION);
  if (to && !dp_ent_find(o->dp, to))
    return dp_leave(DPNERR_INVALIDPLAYER);
  hr = dp_route(o->dp, DP_KIND_VOICE, o->me, to, reliable ? DPSEND_GUARANTEED : 0, data, size);
  return dp_leave(map_hr(hr));
}
