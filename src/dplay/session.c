/* session.c - EnumSessions, Open, Close and the protocol of a session.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dplay_int.h"

/* Reads a 32-bit value at p. */
static DWORD get32(const unsigned char *p) {
  return (DWORD)p[0] | ((DWORD)p[1] << 8) | ((DWORD)p[2] << 16) | ((DWORD)p[3] << 24);
}

/* Opens the endpoint of the service provider for a host or a client. */
HRESULT dp_sp_open(dp_object *dp, int host) {
  HRESULT hr;
  if (dp->sp.open && dp->sp.host == host)
    return DP_OK;
  dp_sp_close(dp);
  hr = dp->sp.ops->open(&dp->sp, host);
  if (SUCCEEDED(hr)) {
    dp->sp.open = 1;
    dp->sp.host = host;
  }
  return hr;
}

/* Closes the endpoint. */
void dp_sp_close(dp_object *dp) {
  if (dp->sp.open)
    dp->sp.ops->close(&dp->sp);
  dp->sp.open = 0;
}

/* Releases the sessions that EnumSessions found. */
void dp_found_free(dp_object *dp) {
  while (dp->found) {
    dp_found *f = dp->found;
    dp->found = f->next;
    dp_desc_free(&f->desc);
    free(f->reply);
    free(f);
  }
}

/* Sends the enumeration requests. */
void dp_enum_send(dp_object *dp) {
  dp_addr to[8];
  dp_wr w;
  int n, i;
  memset(&w, 0, sizeof(w));
  dp_putguid(&w, &dp->enum_app);
  dp_put32(&w, dp->enum_flags);
  dp_putstr(&w, dp->enum_password);
  dp_putblob(&w, dp->enum_data.p, dp->enum_data.len);
  n = dp->sp.ops->enum_targets(&dp->sp, to, 8);
  for (i = 0; i < n && !w.err; i++)
    dp_send_raw(dp, &to[i], DP_T_ENUM_REQ, 0, w.p, (int)w.len);
  dp_wr_free(&w);
  dp->enum_last = dp_ticks();
}

/* Answers an enumeration request with optional data. */
void dp_enum_answer(dp_object *dp, const dp_addr *to, const void *reply, DWORD n) {
  dp_desc d;
  dp_wr w;
  if (dp->state != DP_HOST)
    return;
  d = dp->desc;
  d.password = NULL;
  memset(&w, 0, sizeof(w));
  dp_desc_put(&w, &d);
  dp_put32(&w, dp_player_count(dp));
  dp_put8(&w, dp->desc.password != NULL);
  dp_putblob(&w, reply, n);
  if (!w.err && w.len <= DP_MTU)
    dp_send_raw(dp, to, DP_T_ENUM_REPLY, 0, w.p, (int)w.len);
  dp_wr_free(&w);
}

/* The host answers an enumeration request. */
static void enum_reply(dp_object *dp, const dp_addr *from, const unsigned char *b, int len) {
  dp_rd r;
  GUID app;
  const char *pw;
  const unsigned char *data;
  DWORD size;
  r.p = b;
  r.len = (DWORD)len;
  r.pos = 0;
  r.err = 0;
  dp_getguid(&r, &app);
  dp_get32(&r);
  pw = dp_getstr(&r);
  data = dp_getblob(&r, &size);
  if (r.err)
    return;
  if (!dp_guid_equal(&app, &dp_guid_null) && !dp_guid_equal(&app, &dp->desc.application))
    return;
  /* A private session answers only a request with its password. */
  if ((dp->desc.flags & DPSESSION_PRIVATE) && dp->desc.password &&
      (!pw || strcmp(pw, dp->desc.password) != 0))
    return;
  if (dp->on_enum)
    dp->on_enum(dp, from, data, size);
  else
    dp_enum_answer(dp, from, NULL, 0);
}

/* A client records an enumeration reply. */
static void enum_record(dp_object *dp, const dp_addr *from, const unsigned char *b, int len) {
  dp_rd r;
  dp_desc d;
  DWORD cur, nreply;
  int pw;
  dp_found *f;
  const unsigned char *reply;
  r.p = b;
  r.len = (DWORD)len;
  r.pos = 0;
  r.err = 0;
  dp_desc_get(&r, &d);
  cur = dp_get32(&r);
  pw = (int)dp_get8(&r);
  reply = dp_getblob(&r, &nreply);
  if (r.err)
    return;
  for (f = dp->found; f; f = f->next)
    if (dp_guid_equal(&f->desc.instance, &d.instance))
      break;
  if (!f) {
    f = (dp_found *)calloc(1, sizeof(*f));
    if (!f)
      return;
    f->next = dp->found;
    dp->found = f;
  } else {
    dp_desc_free(&f->desc);
    free(f->reply);
    f->reply = NULL;
    f->nreply = 0;
  }
  dp_desc_copy(&f->desc, &d);
  f->addr = *from;
  f->current = cur;
  f->has_password = pw;
  f->seen = dp_ticks();
  f->rtt = f->seen - dp->enum_last;
  if (nreply) {
    f->reply = (unsigned char *)malloc(nreply);
    if (f->reply) {
      memcpy(f->reply, reply, nreply);
      f->nreply = nreply;
    }
  }
}

/* Releases the list of a remote session. */
void dp_list_free(dp_object *dp) {
  DWORD i;
  for (i = 0; i < dp->list_n; i++) {
    free(dp->list[i].sname);
    free(dp->list[i].lname);
  }
  free(dp->list);
  dp->list = NULL;
  dp->list_n = dp->list_total = 0;
}

/* Writes one entry of the list. */
static void list_put(dp_wr *w, int kind, DPID id, DPID id2, DWORD flags, DPID parent,
                     const char *sname, const char *lname) {
  dp_put8(w, (unsigned)kind);
  dp_put32(w, id);
  dp_put32(w, id2);
  dp_put32(w, flags);
  dp_put32(w, parent);
  dp_putstr(w, sname);
  dp_putstr(w, lname);
}

/* The host answers a request for its players, groups and links. The
 * request has the instance, the password and the first entry. The reply
 * has the instance, the count of all entries, the first entry, the
 * count in this reply and the entries that fit in one datagram. Hidden
 * groups and their links are not in the list. */
static void list_reply(dp_object *dp, const dp_addr *from, const unsigned char *b, int len) {
  dp_rd r;
  GUID inst;
  const char *pw;
  DWORD start, total = 0, idx = 0, count = 0, count_pos;
  dp_ent *e;
  dp_lnk *l;
  dp_wr w;
  r.p = b;
  r.len = (DWORD)len;
  r.pos = 0;
  r.err = 0;
  dp_getguid(&r, &inst);
  pw = dp_getstr(&r);
  start = dp_get32(&r);
  if (r.err || !dp_guid_equal(&inst, &dp->desc.instance))
    return;
  if (dp->desc.password && (!pw || strcmp(pw, dp->desc.password) != 0))
    return;
  for (e = dp->ents; e; e = e->next)
    if (!(e->group && (e->flags & DPGROUP_HIDDEN)))
      total++;
  for (l = dp->lnks; l; l = l->next)
    if (dp_group(dp, l->group) && !(dp_group(dp, l->group)->flags & DPGROUP_HIDDEN))
      total++;
  memset(&w, 0, sizeof(w));
  dp_putguid(&w, &inst);
  dp_put32(&w, total);
  dp_put32(&w, start);
  count_pos = w.len;
  dp_put32(&w, 0);
  /* Add entries from start while the datagram has space. */
  for (e = dp->ents; e && !w.err; e = e->next) {
    DWORD before = w.len;
    if (e->group && (e->flags & DPGROUP_HIDDEN))
      continue;
    if (idx++ < start)
      continue;
    list_put(&w, e->group ? DP_R_GROUP : DP_R_PLAYER, e->id, 0, e->flags, e->parent, e->sname,
             e->lname);
    if (w.len > DP_MTU) {
      w.len = before;
      goto send;
    }
    count++;
  }
  for (l = dp->lnks; l && !w.err; l = l->next) {
    DWORD before = w.len;
    dp_ent *g = dp_group(dp, l->group);
    if (!g || (g->flags & DPGROUP_HIDDEN))
      continue;
    if (idx++ < start)
      continue;
    list_put(&w, DP_R_LINK, l->group, l->member, (DWORD)l->is_group, 0, NULL, NULL);
    if (w.len > DP_MTU) {
      w.len = before;
      break;
    }
    count++;
  }
send:
  if (!w.err) {
    w.p[count_pos] = (unsigned char)count;
    w.p[count_pos + 1] = (unsigned char)(count >> 8);
    w.p[count_pos + 2] = (unsigned char)(count >> 16);
    w.p[count_pos + 3] = (unsigned char)(count >> 24);
    dp_send_raw(dp, from, DP_T_LIST_REPLY, 0, w.p, (int)w.len);
  }
  dp_wr_free(&w);
}

/* Adds the entries of a reply to dp->list when the reply is the next
 * part of the list that the object waits for. */
static void list_record(dp_object *dp, const unsigned char *b, int len) {
  dp_rd r;
  GUID inst;
  DWORD total, start, count, i;
  dp_ritem *grown;
  r.p = b;
  r.len = (DWORD)len;
  r.pos = 0;
  r.err = 0;
  dp_getguid(&r, &inst);
  total = dp_get32(&r);
  start = dp_get32(&r);
  count = dp_get32(&r);
  if (r.err || dp->list_done || !dp_guid_equal(&inst, &dp->list_instance) || start != dp->list_n ||
      count > (DWORD)len || start + count > total)
    return;
  grown = (dp_ritem *)realloc(dp->list, sizeof(dp_ritem) * (size_t)(start + count + 1));
  if (!grown)
    return;
  dp->list = grown;
  dp->list_total = total;
  for (i = 0; i < count; i++) {
    dp_ritem *it = &dp->list[dp->list_n];
    const char *sn, *ln;
    it->kind = (int)dp_get8(&r);
    it->id = dp_get32(&r);
    it->id2 = dp_get32(&r);
    it->flags = dp_get32(&r);
    it->parent = dp_get32(&r);
    sn = dp_getstr(&r);
    ln = dp_getstr(&r);
    if (r.err)
      break;
    it->sname = dp_strdup(sn);
    it->lname = dp_strdup(ln);
    dp->list_n++;
  }
  if (dp->list_n >= dp->list_total)
    dp->list_done = 1;
}

/* Gets the list of a found session from its host. It sends a request
 * for the next part again and again until the list is complete or the
 * time of an enumeration passes. */
HRESULT dp_list_fetch(dp_object *dp, const GUID *instance) {
  dp_found *f;
  unsigned long start, last = 0;
  DWORD have = (DWORD)-1;
  if (dp->state != DP_CLOSED)
    return DPERR_INVALIDPARAMS;
  for (f = dp->found; f; f = f->next)
    if (dp_guid_equal(&f->desc.instance, instance))
      break;
  if (!f)
    return DPERR_NOSESSIONS;
  dp_list_free(dp);
  dp->list_instance = *instance;
  dp->list_done = 0;
  start = dp_ticks();
  while (!dp->list_done) {
    unsigned long now = dp_ticks();
    if (dp->list_n != have) {
      /* New entries came: the time starts again for the next part. */
      have = dp->list_n;
      start = now;
      last = 0;
    }
    if (now - start >= DP_ENUM_TIMEOUT_MS)
      break;
    if (!last || now - last >= DP_ENUM_RESEND_MS) {
      dp_wr w;
      memset(&w, 0, sizeof(w));
      dp_putguid(&w, instance);
      dp_putstr(&w, dp->enum_password);
      dp_put32(&w, dp->list_n);
      if (!w.err)
        dp_send_raw(dp, &f->addr, DP_T_LIST_REQ, 0, w.p, (int)w.len);
      dp_wr_free(&w);
      last = now ? now : 1;
    }
    dp_pump_all();
    if (!dp->list_done)
      dp_sleep();
  }
  if (!dp->list_done) {
    dp_list_free(dp);
    return DPERR_TIMEOUT;
  }
  return DP_OK;
}

/* Sends a message to a peer. Gives 0 on success. */
static int send_msg(dp_object *dp, dp_peer *p, dp_wr *w, int rel) {
  int r = -1;
  if (!w->err)
    r = dp_peer_send(dp, p, w->p, w->len, rel);
  dp_wr_free(w);
  return r;
}

/* Gives the peer of a datagram, or NULL. */
static dp_peer *find_peer(dp_object *dp, const dp_addr *from, DWORD conn) {
  dp_peer *p;
  for (p = dp->peers; p; p = p->next)
    if (p->conn == conn && memcmp(&p->addr, from, sizeof(*from)) == 0)
      return p;
  return NULL;
}

/* Makes the client lose the session. */
static void session_lost(dp_object *dp, int bye) {
  dp_sys s;
  if (dp->state != DP_CLIENT)
    return;
  dp->state = DP_LOST;
  memset(&s, 0, sizeof(s));
  s.type = DPSYS_SESSIONLOST;
  s.value = (DWORD)bye; /* 1: the host closed the session */
  dp_sys_post(dp, &s);
}

static HRESULT host_op(dp_object *dp, dp_op *op, DWORD origin, DWORD opid, dp_peer *from);

/* Destroys the players of a client that left. The other objects of the
 * session receive DPSYS_DESTROYPLAYERORGROUP. The groups of the client
 * stay. */
void dp_peer_left(dp_object *dp, DWORD peer, int bye) {
  for (;;) {
    dp_ent *e;
    dp_op op;
    for (e = dp->ents; e; e = e->next)
      if (!e->group && e->peer == peer)
        break;
    if (!e)
      break;
    memset(&op, 0, sizeof(op));
    op.code = DP_OP_DESTROY;
    op.id = e->id;
    op.flags = bye ? DP_REASON_NORMAL : DP_REASON_LOST;
    if (FAILED(host_op(dp, &op, peer, 0, NULL)))
      break;
  }
}

/* Removes the dead peers. */
static void reap(dp_object *dp) {
  dp_peer **pp = &dp->peers;
  while (*pp) {
    dp_peer *p = *pp;
    if (!p->dead) {
      pp = &p->next;
      continue;
    }
    *pp = p->next;
    if (dp->state == DP_HOST && p->joined)
      dp_peer_left(dp, p->id, p->dead == DP_DEAD_BYE);
    else if (dp->state == DP_CLIENT)
      session_lost(dp, p->dead == DP_DEAD_BYE);
    dp_peer_free(p);
  }
}

/* Receives and handles the datagrams of one object. */
void dp_pump(dp_object *dp) {
  unsigned char buf[DP_HDR + DP_RHDR + DP_MTU + 16];
  dp_addr from;
  dp_peer *p;
  unsigned long now;
  int n, guard = 0;
  if (!dp->sp.open)
    return;
  while (guard++ < 512 && (n = dp->sp.ops->recv(&dp->sp, &from, buf, sizeof(buf))) >= 0) {
    const unsigned char *body = buf + DP_HDR;
    int t, len = n - DP_HDR;
    DWORD conn;
    if (n < DP_HDR || memcmp(buf, "SGDP", 4) != 0)
      continue;
    t = buf[4];
    conn = get32(buf + 8);
    if (t == DP_T_ENUM_REQ) {
      if (dp->state == DP_HOST)
        enum_reply(dp, &from, body, len);
      continue;
    }
    if (t == DP_T_ENUM_REPLY) {
      if (dp->state == DP_CLOSED)
        enum_record(dp, &from, body, len);
      continue;
    }
    if (t == DP_T_LIST_REQ) {
      if (dp->state == DP_HOST)
        list_reply(dp, &from, body, len);
      continue;
    }
    if (t == DP_T_LIST_REPLY) {
      if (dp->state == DP_CLOSED)
        list_record(dp, body, len);
      continue;
    }
    p = find_peer(dp, &from, conn);
    if (!p && dp->state == DP_HOST && t == DP_T_REL && len >= DP_RHDR && get32(body) == 0 && conn) {
      p = dp_peer_new(dp, &from, conn);
    }
    if (!p)
      continue;
    if (t == DP_T_BYE) {
      p->dead = DP_DEAD_BYE;
      continue;
    }
    dp_peer_input(dp, p, t, body, len);
  }
  now = dp_ticks();
  for (p = dp->peers; p; p = p->next)
    dp_peer_timers(dp, p, now);
  reap(dp);
  if (dp->enum_async && dp->state == DP_CLOSED && now - dp->enum_last >= DP_ENUM_RESEND_MS * 3)
    dp_enum_send(dp);
}

/* Gives 1 when a session passes the filter of EnumSessions. */
static int enum_pass(const dp_found *f, DWORD flags) {
  if (f->has_password && !(flags & DPENUMSESSIONS_PASSWORDREQUIRED))
    return 0;
  if (flags & DPENUMSESSIONS_ALL)
    return 1;
  if (f->desc.flags & (DPSESSION_NEWPLAYERSDISABLED | DPSESSION_JOINDISABLED))
    return 0;
  if (f->desc.max_players && f->current >= f->desc.max_players)
    return 0;
  return 1;
}

/* Calls the callback for each found session. Gives 0 when the callback
 * stops the enumeration. */
static int enum_report(dp_object *dp, int wide, LPDPENUMSESSIONSCALLBACK2 cb, LPVOID ctx,
                       DWORD flags) {
  dp_found *f;
  GUID *list;
  int n = 0, i;
  for (f = dp->found; f; f = f->next)
    n++;
  if (!n)
    return 1;
  /* The callback can call other methods: keep only the IDs. */
  list = (GUID *)malloc(sizeof(GUID) * (size_t)n);
  if (!list)
    return 1;
  n = 0;
  for (f = dp->found; f; f = f->next)
    if (enum_pass(f, flags))
      list[n++] = f->desc.instance;
  for (i = 0; i < n; i++) {
    DPSESSIONDESC2 *sd;
    DWORD timeout = 0;
    BOOL go;
    for (f = dp->found; f; f = f->next)
      if (dp_guid_equal(&f->desc.instance, &list[i]))
        break;
    if (!f)
      continue;
    sd = (DPSESSIONDESC2 *)malloc((size_t)dp_desc_size(&f->desc, 0, wide));
    if (!sd)
      break;
    dp_desc_out(&f->desc, f->current, 0, wide, sd);
    if (f->has_password)
      sd->dwFlags |= DPSESSION_PASSWORDREQUIRED;
    go = cb(sd, &timeout, 0, ctx);
    free(sd);
    if (!go) {
      free(list);
      return 0;
    }
  }
  free(list);
  return 1;
}

/* EnumSessions. */
HRESULT dps_enum_sessions(dp_object *dp, int wide, LPDPSESSIONDESC2 sd, DWORD timeout,
                          LPDPENUMSESSIONSCALLBACK2 cb, LPVOID ctx, DWORD flags) {
  HRESULT hr;
  if (flags & DPENUMSESSIONS_STOPASYNC) {
    dp->enum_async = 0;
    return DP_OK;
  }
  if (!sd || sd->dwSize != sizeof(DPSESSIONDESC2) || !cb)
    return DPERR_INVALIDPARAMS;
  if (!dp->sp.ops)
    return DPERR_UNINITIALIZED;
  if (dp->state != DP_CLOSED)
    return DPERR_GENERIC;
  hr = dp_sp_open(dp, 0);
  if (FAILED(hr))
    return hr;
  if (!timeout)
    timeout = DP_ENUM_TIMEOUT_MS;
  free(dp->enum_password);
  dp->enum_app = sd->guidApplication;
  dp->enum_password = dp_strin(sd->SGFX_U2 lpszPasswordA, wide);
  dp->enum_flags = flags;
  if (flags & DPENUMSESSIONS_ASYNC) {
    DWORD to = timeout;
    if (!dp->enum_async) {
      dp->enum_async = 1;
      dp_found_free(dp);
      dp_enum_send(dp);
    }
    dp_pump(dp);
    if (enum_report(dp, wide, cb, ctx, flags))
      cb(NULL, &to, DPESC_TIMEDOUT, ctx);
    return DP_OK;
  }
  dp->enum_async = 0;
  for (;;) {
    unsigned long start = dp_ticks(), last = 0;
    DWORD to = timeout;
    dp_found_free(dp);
    for (;;) {
      unsigned long now = dp_ticks();
      if (now - start >= timeout)
        break;
      if (!last || now - last >= DP_ENUM_RESEND_MS) {
        dp_enum_send(dp);
        last = now ? now : 1;
      }
      dp_pump_all();
      dp_sleep();
    }
    if (!enum_report(dp, wide, cb, ctx, flags))
      return DP_OK;
    if (!cb(NULL, &to, DPESC_TIMEDOUT, ctx))
      return DP_OK;
    if (to)
      timeout = to;
  }
}

/* Waits until *flag is not 0, the object leaves state, or ms pass. */
static void wait_for(dp_object *dp, volatile int *flag, int state, unsigned long ms) {
  unsigned long start = dp_ticks();
  while (!*flag && dp->state == state && dp_ticks() - start < ms) {
    dp_pump_all();
    if (*flag || dp->state != state)
      break;
    dp_sleep();
  }
}

/* Removes all the peers. Sends DP_T_BYE to each when bye is set. */
static void drop_peers(dp_object *dp, int bye) {
  while (dp->peers) {
    dp_peer *p = dp->peers;
    int i;
    dp->peers = p->next;
    for (i = 0; bye && i < 3; i++)
      dp_send_raw(dp, &p->addr, DP_T_BYE, p->conn, NULL, 0);
    dp_peer_free(p);
  }
}

/* Open. */
HRESULT dps_open(dp_object *dp, int wide, LPCDPSESSIONDESC2 sd, DWORD flags) {
  DWORD mode = flags & (DPOPEN_JOIN | DPOPEN_CREATE);
  HRESULT hr;
  if (flags & ~(DWORD)(DPOPEN_JOIN | DPOPEN_CREATE | DPOPEN_RETURNSTATUS))
    return DPERR_INVALIDFLAGS;
  if (mode != DPOPEN_JOIN && mode != DPOPEN_CREATE)
    return DPERR_INVALIDFLAGS;
  if (!sd || sd->dwSize != sizeof(DPSESSIONDESC2))
    return DPERR_INVALIDPARAMS;
  if (!dp->sp.ops)
    return DPERR_UNINITIALIZED;
  if (dp->state != DP_CLOSED)
    return DPERR_ALREADYINITIALIZED;
  dp->enum_async = 0;
  dp_queue_free(dp);
  if (mode == DPOPEN_CREATE) {
    DWORD r[4];
    int i;
    if (sd->dwFlags & DPSESSION_SECURESERVER)
      return DPERR_UNSUPPORTED;
    hr = dp_sp_open(dp, 1);
    if (FAILED(hr))
      return hr;
    dp_desc_in(&dp->desc, sd, wide);
    for (i = 0; i < 4; i++)
      r[i] = dp_random();
    memcpy(&dp->desc.instance, r, sizeof(GUID));
    dp->desc.flags &= ~(DWORD)DPSESSION_PASSWORDREQUIRED;
    if (dp->desc.password)
      dp->desc.flags |= DPSESSION_PASSWORDREQUIRED;
    dp->state = DP_HOST;
    dp->my_peer = DP_HOST_PEER;
    dp->next_peer = DP_HOST_PEER + 1;
    dp->next_id = 0x00010000UL + (dp_random() & 0xFF00UL);
    dp_found_free(dp);
    return DP_OK;
  } else {
    dp_found *f;
    dp_peer *p;
    dp_wr w;
    char *pw;
    for (f = dp->found; f; f = f->next)
      if (dp_guid_equal(&f->desc.instance, &sd->guidInstance))
        break;
    if (!f)
      return DPERR_NOSESSIONS;
    hr = dp_sp_open(dp, 0);
    if (FAILED(hr))
      return hr;
    dp->conn = dp_random() | 1;
    p = dp_peer_new(dp, &f->addr, dp->conn);
    if (!p)
      return DPERR_OUTOFMEMORY;
    p->id = DP_HOST_PEER;
    p->joined = 1;
    dp->state = DP_CLIENT;
    dp->join_state = 0;
    dp->join_hr = DPERR_NOCONNECTION;
    pw = dp_strin(sd->SGFX_U2 lpszPasswordA, wide);
    memset(&w, 0, sizeof(w));
    dp_put8(&w, DP_M_JOIN_REQ);
    dp_putstr(&w, pw);
    dp_putblob(&w, dp->join_data.p, dp->join_data.len);
    free(pw);
    dp_wr_free(&dp->join_reply);
    send_msg(dp, p, &w, 1);
    wait_for(dp, &dp->join_state, DP_CLIENT, DP_JOIN_TIMEOUT_MS);
    if (dp->join_state == 1 && dp->state == DP_CLIENT) {
      dp_found_free(dp);
      return DP_OK;
    }
    hr = dp->join_state == -1 ? dp->join_hr : DPERR_NOCONNECTION;
    drop_peers(dp, 1);
    dp_state_free(dp);
    dp_desc_free(&dp->desc);
    dp_queue_free(dp);
    dp->state = DP_CLOSED;
    return hr;
  }
}

/* Close: leaves the session. A host ends the session: its clients lose
 * it. */
void dp_close(dp_object *dp) {
  unsigned long start;
  dp_peer *p;
  int busy;
  if (dp->state == DP_CLOSED)
    return;
  /* Give the reliable messages a short time to arrive. */
  start = dp_ticks();
  do {
    busy = 0;
    for (p = dp->peers; p; p = p->next)
      if (!p->dead && !dp_peer_idle(p))
        busy = 1;
    if (!busy)
      break;
    dp_pump_all();
    dp_sleep();
  } while (dp_ticks() - start < 500);
  drop_peers(dp, 1);
  dp_state_free(dp);
  dp_desc_free(&dp->desc);
  dp_queue_free(dp);
  dp->state = DP_CLOSED;
  dp->enum_async = 0;
  dp_sp_close(dp);
}

/* Writes an event to all the joined clients. */
static void broadcast_event(dp_object *dp, const dp_op *op, DWORD origin, DWORD opid, HRESULT hr,
                            dp_peer *only) {
  dp_peer *p;
  dp_wr w;
  memset(&w, 0, sizeof(w));
  dp_put8(&w, DP_M_EVENT);
  dp_put32(&w, origin);
  dp_put32(&w, opid);
  dp_put32(&w, (DWORD)hr);
  dp_op_put(&w, op);
  if (!w.err) {
    for (p = dp->peers; p; p = p->next)
      if (p->joined && !p->dead && (!only || p == only))
        dp_peer_send(dp, p, w.p, w.len, 1);
  }
  dp_wr_free(&w);
}

/* Checks, applies and sends an operation on the host. */
static HRESULT host_op(dp_object *dp, dp_op *op, DWORD origin, DWORD opid, dp_peer *from) {
  HRESULT hr = dp_op_check(dp, op, origin);
  if (FAILED(hr)) {
    if (from) {
      dp_op none;
      memset(&none, 0, sizeof(none));
      broadcast_event(dp, &none, origin, opid, hr, from);
    }
    return hr;
  }
  dp_op_apply(dp, op, origin);
  broadcast_event(dp, op, origin, opid, DP_OK, NULL);
  return DP_OK;
}

/* Does an operation. */
HRESULT dp_do_op(dp_object *dp, dp_op *op) {
  dp_peer *p;
  dp_wr w;
  if (dp->state == DP_HOST)
    return host_op(dp, op, dp->my_peer, 0, NULL);
  if (dp->state == DP_LOST)
    return DPERR_SESSIONLOST;
  if (dp->state != DP_CLIENT || !(p = dp->peers))
    return DPERR_INVALIDOBJECT;
  memset(&w, 0, sizeof(w));
  dp_put8(&w, DP_M_OP);
  dp_put32(&w, ++dp->op_seq);
  dp_op_put(&w, op);
  dp->op_wait = dp->op_seq;
  dp->op_done = 0;
  if (send_msg(dp, p, &w, 1))
    return DPERR_NOMEMORY;
  wait_for(dp, &dp->op_done, DP_CLIENT, DP_OP_TIMEOUT_MS);
  dp->op_wait = 0;
  if (!dp->op_done)
    return dp->state == DP_CLIENT ? DPERR_TIMEOUT : DPERR_CONNECTIONLOST;
  op->id = dp->op_id;
  return dp->op_hr;
}

/* Gives 1 when a player of the peer receives the message. */
static int peer_receives(dp_object *dp, DWORD peer, DPID from, DPID to) {
  dp_ent *e;
  for (e = dp->ents; e; e = e->next)
    if (!e->group && e->peer == peer && dp_receives(dp, e, from, to))
      return 1;
  return 0;
}

/* The message type of each kind of message. */
static const unsigned char kind_type[] = {DP_M_DATA, DP_M_CHAT, DP_M_VOICE};

/* Writes a data, chat or voice message. */
static void put_data(dp_wr *w, int kind, DPID from, DPID to, const void *data, DWORD size) {
  dp_put8(w, kind_type[kind]);
  dp_put32(w, from);
  dp_put32(w, to);
  dp_putblob(w, data, size);
}

/* Sends a message to the peers with recipients, except the peer
 * "except". */
static void forward(dp_object *dp, int kind, DPID from, DPID to, const void *data, DWORD size,
                    int rel, dp_peer *except) {
  dp_peer *p;
  dp_wr w;
  memset(&w, 0, sizeof(w));
  put_data(&w, kind, from, to, data, size);
  if (!w.err) {
    for (p = dp->peers; p; p = p->next) {
      if (p == except || !p->joined || p->dead)
        continue;
      if (dp->state == DP_CLIENT || peer_receives(dp, p->id, from, to))
        dp_peer_send(dp, p, w.p, w.len, rel);
    }
  }
  dp_wr_free(&w);
}

/* Sends a message of a kind (DP_KIND_) from a local player. */
HRESULT dp_route(dp_object *dp, int kind, DPID from, DPID to, DWORD flags, const void *data,
                 DWORD size) {
  int rel = kind == DP_KIND_CHAT || (flags & DPSEND_GUARANTEED);
  dp_ent *e;
  int remote = 0;
  dp_deliver(dp, kind, from, to, data, size);
  for (e = dp->ents; e && !remote; e = e->next)
    if (!e->group && e->peer != dp->my_peer && dp_receives(dp, e, from, to))
      remote = 1;
  if (remote)
    forward(dp, kind, from, to, data, size, rel, NULL);
  return DP_OK;
}

/* Accepts or refuses the join request of the peer with the
 * connection ID conn. */
DWORD dp_join_answer(dp_object *dp, DWORD conn, HRESULT hr, const void *reply, DWORD n) {
  dp_peer *p;
  dp_wr w;
  for (p = dp->peers; p; p = p->next)
    if (p->conn == conn && !p->dead && !p->joined)
      break;
  if (!p || dp->state != DP_HOST)
    return 0;
  memset(&w, 0, sizeof(w));
  if (FAILED(hr)) {
    dp_put8(&w, DP_M_JOIN_NAK);
    dp_putblob(&w, reply, n);
    dp_put32(&w, (DWORD)hr);
    send_msg(dp, p, &w, 1);
    return 0;
  }
  p->id = dp->next_peer++;
  p->joined = 1;
  dp_put8(&w, DP_M_JOIN_ACK);
  dp_putblob(&w, reply, n);
  dp_put32(&w, p->id);
  dp_desc_put(&w, &dp->desc);
  dp_state_put(&w, dp);
  if (send_msg(dp, p, &w, 1)) {
    p->dead = 1;
    return 0;
  }
  return p->id;
}

/* Handles one complete message of a peer. */
void dp_session_msg(dp_object *dp, dp_peer *p, const unsigned char *msg, DWORD len) {
  dp_rd r;
  unsigned type;
  r.p = msg;
  r.len = len;
  r.pos = 0;
  r.err = 0;
  type = dp_get8(&r);
  if (dp->state == DP_HOST) {
    if (type == DP_M_JOIN_REQ && !p->joined && !p->asked) {
      const char *pw = dp_getstr(&r);
      const unsigned char *data;
      DWORD size;
      HRESULT hr = DP_OK;
      data = dp_getblob(&r, &size);
      if (r.err)
        return;
      if (dp->desc.flags & DPSESSION_JOINDISABLED)
        hr = DPERR_NONEWPLAYERS;
      else if (dp->desc.password && (!pw || strcmp(pw, dp->desc.password) != 0))
        hr = DPERR_INVALIDPASSWORD;
      if (SUCCEEDED(hr) && dp->on_join) {
        p->asked = 1;
        dp->on_join(dp, p, data, size);
      } else {
        dp_join_answer(dp, p->conn, hr, NULL, 0);
      }
    } else if (type == DP_M_OP && p->joined) {
      DWORD opid = dp_get32(&r);
      dp_op op;
      dp_op_get(&r, &op);
      if (!r.err)
        host_op(dp, &op, p->id, opid, p);
    } else if (type >= DP_M_DATA && type <= DP_M_VOICE && p->joined) {
      DPID from = dp_get32(&r), to = dp_get32(&r);
      DWORD size;
      const unsigned char *data = dp_getblob(&r, &size);
      dp_ent *e = dp_player(dp, from);
      int kind = type - DP_M_DATA;
      if (r.err || !e || e->peer != p->id)
        return;
      dp_deliver(dp, kind, from, to, data, size);
      /* The host relays voice without acknowledgement: late speech has
       * no value. */
      forward(dp, kind, from, to, data, size, kind != DP_KIND_VOICE, p);
    }
    return;
  }
  if (dp->state != DP_CLIENT)
    return;
  if (type == DP_M_JOIN_ACK && dp->join_state == 0) {
    dp_desc d;
    const unsigned char *reply;
    DWORD n;
    reply = dp_getblob(&r, &n);
    dp->my_peer = dp_get32(&r);
    dp_desc_get(&r, &d);
    if (r.err)
      return;
    dp_desc_copy(&dp->desc, &d);
    dp_state_get(&r, dp);
    dp_putbytes(&dp->join_reply, reply, n);
    dp->join_state = r.err ? -1 : 1;
    dp->join_hr = DPERR_GENERIC;
  } else if (type == DP_M_JOIN_NAK && dp->join_state == 0) {
    const unsigned char *reply;
    DWORD n;
    reply = dp_getblob(&r, &n);
    dp->join_hr = (HRESULT)dp_get32(&r);
    dp_putbytes(&dp->join_reply, reply, n);
    dp->join_state = -1;
  } else if (type == DP_M_EVENT && dp->join_state == 1) {
    DWORD origin = dp_get32(&r), opid = dp_get32(&r);
    HRESULT hr = (HRESULT)dp_get32(&r);
    dp_op op;
    dp_op_get(&r, &op);
    if (r.err)
      return;
    if (SUCCEEDED(hr) && op.code != DP_OP_NONE)
      dp_op_apply(dp, &op, origin);
    if (origin == dp->my_peer && opid && opid == dp->op_wait) {
      dp->op_hr = hr;
      dp->op_id = op.id;
      dp->op_done = 1;
    }
  } else if (type >= DP_M_DATA && type <= DP_M_VOICE && dp->join_state == 1) {
    DPID from = dp_get32(&r), to = dp_get32(&r);
    DWORD size;
    const unsigned char *data = dp_getblob(&r, &size);
    if (!r.err)
      dp_deliver(dp, type - DP_M_DATA, from, to, data, size);
  }
}

/* GetSessionDesc. */
HRESULT dps_get_desc(dp_object *dp, int wide, LPVOID data, LPDWORD size) {
  DWORD need;
  if (dp->state == DP_CLOSED)
    return DPERR_NOCONNECTION;
  if (!size)
    return DPERR_INVALIDPARAMS;
  need = dp_desc_size(&dp->desc, 1, wide);
  if (!data || *size < need) {
    *size = need;
    return DPERR_BUFFERTOOSMALL;
  }
  dp_desc_out(&dp->desc, dp_player_count(dp), 1, wide, (DPSESSIONDESC2 *)data);
  *size = need;
  return DP_OK;
}

/* SetSessionDesc: only the host can change the description. */
HRESULT dps_set_desc(dp_object *dp, int wide, LPDPSESSIONDESC2 sd, DWORD flags) {
  dp_op op;
  HRESULT hr;
  if (flags)
    return DPERR_INVALIDFLAGS;
  if (!sd || sd->dwSize != sizeof(DPSESSIONDESC2))
    return DPERR_INVALIDPARAMS;
  if (dp->state == DP_CLOSED)
    return DPERR_NOCONNECTION;
  if (dp->state != DP_HOST)
    return DPERR_ACCESSDENIED;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_SETDESC;
  dp_desc_in(&op.desc, sd, wide);
  op.desc.instance = dp->desc.instance;
  op.desc.application = dp->desc.application;
  op.desc.flags &= ~(DWORD)DPSESSION_PASSWORDREQUIRED;
  if (op.desc.password)
    op.desc.flags |= DPSESSION_PASSWORDREQUIRED;
  hr = dp_do_op(dp, &op);
  dp_desc_free(&op.desc);
  return hr;
}

/* StartSession: the players of a staging area receive
 * DPSYS_STARTSESSION. */
HRESULT dps_start(dp_object *dp, DWORD flags, DPID group) {
  dp_ent *g;
  dp_op op;
  if (flags)
    return DPERR_INVALIDFLAGS;
  if (dp->state != DP_HOST && dp->state != DP_CLIENT)
    return DPERR_INVALIDOBJECT;
  g = dp_group(dp, group);
  if (!g)
    return DPERR_INVALIDGROUP;
  if (!(g->flags & DPGROUP_STAGINGAREA))
    return DPERR_INVALIDGROUP;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_START;
  op.id = group;
  return dp_do_op(dp, &op);
}
