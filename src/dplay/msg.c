/* msg.c - the receive queue: Send, Receive, the chat messages and the
 * system messages.
 *
 * Each message in the queue has one recipient: a local player (or 0
 * for a system message when no player is local). A message to a group
 * or to all players goes into the queue one time for each local
 * recipient. A system message is in an internal form (dp_sys) until
 * Receive writes the DPMSG_ structure of its type.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dplay_int.h"

/* Signals an event. Win16 has no events. */
void dp_signal(HANDLE event) {
#if defined(_WIN32) || !defined(SGFX_WINDOWS)
  if (event)
    SetEvent(event);
#else
  (void)event;
#endif
}

/* Gives 1 when the player receives a message to "to" from "from". */
int dp_receives(dp_object *dp, const dp_ent *player, DPID from, DPID to) {
  if (player->id == from)
    return 0;
  if (to == DPID_ALLPLAYERS || to == player->id)
    return 1;
  return dp_group(dp, to) && dp_in_group(dp, to, player->id, 0);
}

/* Puts a message at the end of the queue and signals the event of its
 * recipient. */
static void enqueue(dp_object *dp, dp_msg *m) {
  dp_ent *e;
  m->next = NULL;
  if (dp->queue_tail)
    dp->queue_tail->next = m;
  else
    dp->queue = m;
  dp->queue_tail = m;
  e = m->to ? dp_player(dp, m->to) : NULL;
  if (e)
    dp_signal(e->event);
}

/* Gives the bytes of a string with its 0, or 0 for NULL. */
static size_t slen(const char *s) {
  return s ? strlen(s) + 1 : 0;
}

/* Copies a string into p. Gives the copy and moves p. */
static char *scopy(unsigned char **p, const char *s) {
  char *d;
  size_t n = slen(s);
  if (!n)
    return NULL;
  d = (char *)*p;
  memcpy(d, s, n);
  *p += n;
  return d;
}

/* Copies bytes into p. Gives the copy and moves p. */
static unsigned char *bcopy_(unsigned char **p, const unsigned char *b, DWORD n) {
  unsigned char *d;
  if (!n || !b)
    return NULL;
  d = *p;
  memcpy(d, b, (size_t)n);
  *p += n;
  return d;
}

/* Makes a system message for one recipient (0 for none). */
void dp_sys_post_to(dp_object *dp, const dp_sys *s, DPID player) {
  size_t n = sizeof(dp_msg) + sizeof(dp_sys) + slen(s->sname) + slen(s->lname) + slen(s->text) +
             (size_t)s->size + (size_t)s->size2 + slen(s->desc.name) + slen(s->desc.password);
  dp_msg *m = (dp_msg *)malloc(n);
  dp_sys *c;
  unsigned char *p;
  if (!m)
    return;
  c = (dp_sys *)(void *)(m + 1);
  *c = *s;
  p = (unsigned char *)(c + 1);
  c->sname = scopy(&p, s->sname);
  c->lname = scopy(&p, s->lname);
  c->text = scopy(&p, s->text);
  c->desc.name = scopy(&p, s->desc.name);
  c->desc.password = scopy(&p, s->desc.password);
  c->desc.appdata = NULL; /* DirectPlay 8 reads it from the session */
  c->desc.appsize = 0;
  c->data = bcopy_(&p, s->data, s->size);
  c->size = c->data ? s->size : 0;
  c->data2 = bcopy_(&p, s->data2, s->size2);
  c->size2 = c->data2 ? s->size2 : 0;
  m->from = DPID_SYSMSG;
  m->to = player;
  m->sys = 1;
  m->size = 0;
  m->data = (unsigned char *)c;
  enqueue(dp, m);
}

/* Makes a system message for each local player, or one message with
 * recipient 0 when no player is local. */
void dp_sys_post(dp_object *dp, const dp_sys *s) {
  dp_ent *e;
  int n = 0;
  for (e = dp->ents; e; e = e->next)
    if (!e->group && dp_is_local(dp, e)) {
      dp_sys_post_to(dp, s, e->id);
      n++;
    }
  if (!n)
    dp_sys_post_to(dp, s, 0);
}

/* Puts a message of a kind (DP_KIND_) into the queue for each local
 * recipient. */
void dp_deliver(dp_object *dp, int kind, DPID from, DPID to, const void *data, DWORD size) {
  dp_ent *e;
  /* A voice message from a player to itself: the voice client and the
   * voice server of a host use the same player. */
  int self = kind == DP_KIND_VOICE && from == to;
  if (kind == DP_KIND_VOICE && !dp->voice)
    return;
  for (e = dp->ents; e; e = e->next) {
    if (e->group || !dp_is_local(dp, e) || !(self ? e->id == to : dp_receives(dp, e, from, to)))
      continue;
    if (kind == DP_KIND_CHAT) {
      dp_sys s;
      memset(&s, 0, sizeof(s));
      s.type = DPSYS_CHAT;
      s.id = from;
      s.id2 = dp_group(dp, to) ? 0 : e->id;
      s.id3 = dp_group(dp, to) ? to : 0;
      s.text = (char *)data;
      if (!size || ((const char *)data)[size - 1] != 0)
        continue;
      dp_sys_post_to(dp, &s, e->id);
    } else {
      dp_msg *m = (dp_msg *)malloc(sizeof(dp_msg) + (size_t)size);
      if (!m)
        continue;
      m->from = from;
      m->to = e->id;
      m->sys = kind == DP_KIND_VOICE ? 2 : 0;
      m->size = size;
      m->data = (unsigned char *)(m + 1);
      if (size)
        memcpy(m->data, data, (size_t)size);
      enqueue(dp, m);
    }
  }
}

/* Removes a message from the queue and releases it. */
static void unqueue(dp_object *dp, dp_msg *m) {
  dp_msg **pp, *prev = NULL;
  for (pp = &dp->queue; *pp; prev = *pp, pp = &(*pp)->next)
    if (*pp == m) {
      *pp = m->next;
      if (dp->queue_tail == m)
        dp->queue_tail = prev;
      free(m);
      return;
    }
}

/* Releases all the messages. */
void dp_queue_free(dp_object *dp) {
  while (dp->queue) {
    dp_msg *m = dp->queue;
    dp->queue = m->next;
    free(m);
  }
  dp->queue_tail = NULL;
}

/* Removes the messages to a player. */
void dp_queue_drop(dp_object *dp, DPID player) {
  dp_msg *m = dp->queue;
  while (m) {
    dp_msg *n = m->next;
    if (m->to == player)
      unqueue(dp, m);
    m = n;
  }
}

/* A writer for the DPMSG_ structures. With no base, it only counts the
 * bytes. */
typedef struct pk {
  unsigned char *base;
  DWORD pos;
} pk;

/* Gives n bytes at the next position aligned to 8 (NULL when counting). */
static void *pk_struct(pk *k, DWORD n) {
  void *p;
  k->pos = (k->pos + 7) & ~(DWORD)7;
  p = k->base ? k->base + k->pos : NULL;
  if (p)
    memset(p, 0, (size_t)n);
  k->pos += n;
  return p;
}

/* Writes a string in the form of the caller. */
static LPSTR pk_str(pk *k, const char *s, int wide) {
  unsigned char *p;
  if (!s)
    return NULL;
  k->pos = (k->pos + 1) & ~(DWORD)1;
  p = k->base ? k->base + k->pos : NULL;
  if (p)
    dp_strout(p, s, wide);
  k->pos += dp_strsize(s, wide);
  return (LPSTR)p;
}

/* Writes a block of bytes. */
static LPVOID pk_blob(pk *k, const unsigned char *b, DWORD n) {
  unsigned char *p;
  if (!n)
    return NULL;
  p = k->base ? k->base + k->pos : NULL;
  if (p)
    memcpy(p, b, (size_t)n);
  k->pos += n;
  return p;
}

/* Writes a DPNAME. */
static void pk_name(pk *k, DPNAME *n, const char *s, const char *l, int wide) {
  LPSTR ps = pk_str(k, s, wide), pl = pk_str(k, l, wide);
  if (!n)
    return;
  n->dwSize = sizeof(DPNAME);
  n->SGFX_U1 lpszShortNameA = ps;
  n->SGFX_U2 lpszLongNameA = pl;
}

/* Writes the DPMSG_ structure of a system message at base (or counts
 * its bytes when base is NULL). Gives the bytes. */
static DWORD sys_pack(dp_object *dp, const dp_sys *s, int wide, unsigned char *base) {
  pk k;
  k.base = base;
  k.pos = 0;
  switch (s->type) {
  case DPSYS_CREATEPLAYERORGROUP: {
    DPMSG_CREATEPLAYERORGROUP *m = (DPMSG_CREATEPLAYERORGROUP *)pk_struct(&k, sizeof(*m));
    pk_name(&k, m ? &m->dpnName : NULL, s->sname, s->lname, wide);
    {
      LPVOID d = pk_blob(&k, s->data, s->size);
      if (m) {
        m->dwType = s->type;
        m->dwPlayerType = s->ptype;
        m->dpId = s->id;
        m->dwCurrentPlayers = s->cur;
        m->lpData = d;
        m->dwDataSize = s->size;
        m->dpIdParent = s->parent;
        m->dwFlags = s->flags;
      }
    }
    break;
  }
  case DPSYS_DESTROYPLAYERORGROUP: {
    DPMSG_DESTROYPLAYERORGROUP *m = (DPMSG_DESTROYPLAYERORGROUP *)pk_struct(&k, sizeof(*m));
    LPVOID d1, d2;
    pk_name(&k, m ? &m->dpnName : NULL, s->sname, s->lname, wide);
    d1 = pk_blob(&k, s->data, s->size);
    d2 = pk_blob(&k, s->data2, s->size2);
    if (m) {
      m->dwType = s->type;
      m->dwPlayerType = s->ptype;
      m->dpId = s->id;
      m->lpLocalData = d1;
      m->dwLocalDataSize = s->size;
      m->lpRemoteData = d2;
      m->dwRemoteDataSize = s->size2;
      m->dpIdParent = s->parent;
      m->dwFlags = s->flags;
    }
    break;
  }
  case DPSYS_ADDPLAYERTOGROUP:
  case DPSYS_DELETEPLAYERFROMGROUP:
  case DPSYS_ADDGROUPTOGROUP:
  case DPSYS_DELETEGROUPFROMGROUP: {
    DPMSG_ADDPLAYERTOGROUP *m = (DPMSG_ADDPLAYERTOGROUP *)pk_struct(&k, sizeof(*m));
    if (m) {
      m->dwType = s->type;
      m->dpIdGroup = s->id;
      m->dpIdPlayer = s->id2;
    }
    break;
  }
  case DPSYS_SETPLAYERORGROUPDATA: {
    DPMSG_SETPLAYERORGROUPDATA *m = (DPMSG_SETPLAYERORGROUPDATA *)pk_struct(&k, sizeof(*m));
    LPVOID d = pk_blob(&k, s->data, s->size);
    if (m) {
      m->dwType = s->type;
      m->dwPlayerType = s->ptype;
      m->dpId = s->id;
      m->lpData = d;
      m->dwDataSize = s->size;
    }
    break;
  }
  case DPSYS_SETPLAYERORGROUPNAME: {
    DPMSG_SETPLAYERORGROUPNAME *m = (DPMSG_SETPLAYERORGROUPNAME *)pk_struct(&k, sizeof(*m));
    pk_name(&k, m ? &m->dpnName : NULL, s->sname, s->lname, wide);
    if (m) {
      m->dwType = s->type;
      m->dwPlayerType = s->ptype;
      m->dpId = s->id;
    }
    break;
  }
  case DPSYS_SETSESSIONDESC: {
    DPMSG_SETSESSIONDESC *m = (DPMSG_SETSESSIONDESC *)pk_struct(&k, sizeof(*m));
    LPSTR n = pk_str(&k, s->desc.name, wide), pw = pk_str(&k, s->desc.password, wide);
    if (m) {
      dp_desc d = s->desc;
      d.name = d.password = NULL;
      m->dwType = s->type;
      dp_desc_out(&d, s->cur, 0, wide, &m->dpDesc);
      m->dpDesc.SGFX_U1 lpszSessionNameA = n;
      m->dpDesc.SGFX_U2 lpszPasswordA = pw;
    }
    break;
  }
  case DPSYS_STARTSESSION: {
    DPMSG_STARTSESSION *m = (DPMSG_STARTSESSION *)pk_struct(&k, sizeof(*m));
    DPLCONNECTION *c = (DPLCONNECTION *)pk_struct(&k, sizeof(*c));
    DPSESSIONDESC2 *sd = (DPSESSIONDESC2 *)pk_struct(&k, sizeof(*sd));
    LPSTR n = pk_str(&k, s->desc.name, wide);
    if (m) {
      dp_desc d = s->desc;
      d.name = d.password = NULL;
      m->dwType = s->type;
      m->lpConn = c;
      c->dwSize = sizeof(*c);
      c->dwFlags = DPLCONNECTION_JOINSESSION;
      c->lpSessionDesc = sd;
      if (dp->sp.ops)
        c->guidSP = *dp->sp.ops->guid;
      dp_desc_out(&d, s->cur, 0, wide, sd);
      sd->SGFX_U1 lpszSessionNameA = n;
    }
    break;
  }
  case DPSYS_CHAT: {
    DPMSG_CHAT *m = (DPMSG_CHAT *)pk_struct(&k, sizeof(*m));
    DPCHAT *c = (DPCHAT *)pk_struct(&k, sizeof(*c));
    LPSTR t = pk_str(&k, s->text, wide);
    if (m) {
      m->dwType = s->type;
      m->idFromPlayer = s->id;
      m->idToPlayer = s->id2;
      m->idToGroup = s->id3;
      m->lpChat = c;
      c->dwSize = sizeof(*c);
      c->SGFX_U1 lpszMessageA = t;
    }
    break;
  }
  case DPSYS_SETGROUPOWNER: {
    DPMSG_SETGROUPOWNER *m = (DPMSG_SETGROUPOWNER *)pk_struct(&k, sizeof(*m));
    if (m) {
      m->dwType = s->type;
      m->idGroup = s->id;
      m->idNewOwner = s->id2;
      m->idOldOwner = s->id3;
    }
    break;
  }
  case DPSYS_SENDCOMPLETE: {
    DPMSG_SENDCOMPLETE *m = (DPMSG_SENDCOMPLETE *)pk_struct(&k, sizeof(*m));
    if (m) {
      m->dwType = s->type;
      m->idFrom = s->id;
      m->idTo = s->id2;
      m->dwFlags = s->flags;
      m->dwPriority = s->value;
      m->dwTimeout = s->cur;
      m->lpvContext = s->context;
      m->dwMsgID = s->id3;
      m->hr = s->hr;
    }
    break;
  }
  default: {
    DPMSG_GENERIC *m = (DPMSG_GENERIC *)pk_struct(&k, sizeof(*m));
    if (m)
      m->dwType = s->type;
    break;
  }
  }
  return k.pos;
}

/* Gives the bytes that Receive writes for a message. */
static DWORD msg_size(dp_object *dp, const dp_msg *m, int wide) {
  return m->sys ? sys_pack(dp, (const dp_sys *)(void *)m->data, wide, NULL) : m->size;
}

/* Gives 1 when the message passes the filter of Receive. */
static int msg_pass(const dp_msg *m, DPID from, DPID to, DWORD flags) {
  if ((flags & DPRECEIVE_TOPLAYER) && m->to != to)
    return 0;
  if ((flags & DPRECEIVE_FROMPLAYER) && m->from != from)
    return 0;
  return 1;
}

/* Receive. */
HRESULT dpm_receive(dp_object *dp, int wide, LPDPID from, LPDPID to, DWORD flags, LPVOID data,
                    LPDWORD size) {
  DWORD f = flags & (DPRECEIVE_TOPLAYER | DPRECEIVE_FROMPLAYER), need;
  dp_msg *m;
  if (dp->state == DP_CLOSED)
    return DPERR_INVALIDOBJECT;
  if (flags & ~(DWORD)(DPRECEIVE_ALL | DPRECEIVE_TOPLAYER | DPRECEIVE_FROMPLAYER | DPRECEIVE_PEEK))
    return DPERR_INVALIDFLAGS;
  if (!size || (f & DPRECEIVE_TOPLAYER && !to) || (f & DPRECEIVE_FROMPLAYER && !from))
    return DPERR_INVALIDPARAMS;
  if (flags & DPRECEIVE_ALL)
    f = 0;
  for (m = dp->queue; m; m = m->next)
    if (msg_pass(m, from ? *from : 0, to ? *to : 0, f))
      break;
  if (!m)
    return DPERR_NOMESSAGES;
  need = msg_size(dp, m, wide);
  if (!data || *size < need) {
    *size = need;
    return DPERR_BUFFERTOOSMALL;
  }
  if (m->sys)
    sys_pack(dp, (const dp_sys *)(void *)m->data, wide, (unsigned char *)data);
  else if (m->size)
    memcpy(data, m->data, (size_t)m->size);
  *size = need;
  if (from)
    *from = m->from;
  if (to)
    *to = m->to;
  if (!(flags & DPRECEIVE_PEEK))
    unqueue(dp, m);
  return DP_OK;
}

/* GetMessageCount and GetMessageQueue: the messages and the bytes in
 * the queue that pass the filter. */
HRESULT dpm_count(dp_object *dp, DPID from, DPID to, DWORD flags, LPDWORD count, LPDWORD bytes) {
  dp_msg *m;
  DWORD n = 0, b = 0;
  if (dp->state == DP_CLOSED)
    return DPERR_INVALIDOBJECT;
  if (!count && !bytes)
    return DPERR_INVALIDPARAMS;
  if (to) {
    dp_ent *e = dp_player(dp, to);
    if (!e || !dp_is_local(dp, e))
      return DPERR_INVALIDPLAYER;
  }
  for (m = dp->queue; m; m = m->next)
    if (msg_pass(m, from, to, flags)) {
      n++;
      b += msg_size(dp, m, 0);
    }
  if (count)
    *count = n;
  if (bytes)
    *bytes = b;
  return DP_OK;
}

/* Checks the sender and the recipient of a message. */
static HRESULT check_route(dp_object *dp, DPID from, DPID to) {
  dp_ent *e;
  if (dp->state == DP_LOST)
    return DPERR_SESSIONLOST;
  if (dp->state != DP_HOST && dp->state != DP_CLIENT)
    return DPERR_INVALIDOBJECT;
  e = dp_player(dp, from);
  if (!e)
    return DPERR_INVALIDPLAYER;
  if (!dp_is_local(dp, e))
    return DPERR_ACCESSDENIED;
  if (to != DPID_ALLPLAYERS && !dp_ent_find(dp, to))
    return DPERR_INVALIDPLAYER;
  return DP_OK;
}

/* Send. */
HRESULT dpm_send(dp_object *dp, DPID from, DPID to, DWORD flags, LPVOID data, DWORD size) {
  HRESULT hr;
  if (flags & ~(DWORD)(DPSEND_GUARANTEED | DPSEND_HIGHPRIORITY | DPSEND_CLOSESTREAM |
                       DPSEND_SIGNED | DPSEND_ENCRYPTED | DPSEND_ASYNC | DPSEND_NOSENDCOMPLETEMSG))
    return DPERR_INVALIDFLAGS;
  if (flags & (DPSEND_SIGNED | DPSEND_ENCRYPTED))
    return DPERR_UNSUPPORTED;
  if (!data || !size)
    return DPERR_INVALIDPARAMS;
  if (size > DP_MAX_MSG)
    return DPERR_SENDTOOBIG;
  hr = check_route(dp, from, to);
  if (FAILED(hr))
    return hr;
  return dp_route(dp, DP_KIND_DATA, from, to, flags, data, size);
}

/* SendChatMessage. */
HRESULT dpm_chat(dp_object *dp, int wide, DPID from, DPID to, LPDPCHAT chat) {
  HRESULT hr;
  char *text;
  if (!chat || chat->dwSize != sizeof(DPCHAT) || !chat->SGFX_U1 lpszMessageA)
    return DPERR_INVALIDPARAMS;
  hr = check_route(dp, from, to);
  if (FAILED(hr))
    return hr;
  text = dp_strin(chat->SGFX_U1 lpszMessageA, wide);
  if (!text)
    return DPERR_OUTOFMEMORY;
  hr = dp_route(dp, DP_KIND_CHAT, from, to, DPSEND_GUARANTEED, text, (DWORD)strlen(text) + 1);
  free(text);
  return hr;
}

/* Gives the size of the DirectPlay 1 form of a system message, or 0
 * when DirectPlay 1 has no form for its type. */
static DWORD sys1_size(const dp_sys *s) {
  switch (s->type) {
  case DPSYS_CREATEPLAYERORGROUP:
    return sizeof(DPMSG_ADDPLAYER);
  case DPSYS_DESTROYPLAYERORGROUP:
    return sizeof(DPMSG_DELETEPLAYER);
  case DPSYS_ADDPLAYERTOGROUP:
  case DPSYS_DELETEPLAYERFROMGROUP:
    return sizeof(DPMSG_GROUPADD);
  case DPSYS_SESSIONLOST:
    return sizeof(DPMSG_GENERIC);
  default:
    return 0;
  }
}

/* Copies the string s to a field of n bytes, cut and with a 0. */
static void str1(char *out, const char *s, size_t n) {
  size_t i = 0;
  if (s)
    for (; i + 1 < n && s[i]; i++)
      out[i] = s[i];
  memset(out + i, 0, n - i);
}

/* Writes the DirectPlay 1 form of a system message at out. */
static void sys1_pack(const dp_sys *s, unsigned char *out) {
  memset(out, 0, (size_t)sys1_size(s));
  ((DPMSG_GENERIC *)(void *)out)->dwType = s->type;
  switch (s->type) {
  case DPSYS_CREATEPLAYERORGROUP: {
    DPMSG_ADDPLAYER *m = (DPMSG_ADDPLAYER *)(void *)out;
    m->dwPlayerType = s->ptype;
    m->dpId = s->id;
    str1(m->szLongName, s->lname, sizeof(m->szLongName));
    str1(m->szShortName, s->sname, sizeof(m->szShortName));
    m->dwCurrentPlayers = s->cur;
    break;
  }
  case DPSYS_DESTROYPLAYERORGROUP:
    ((DPMSG_DELETEPLAYER *)(void *)out)->dpId = s->id;
    break;
  case DPSYS_ADDPLAYERTOGROUP:
  case DPSYS_DELETEPLAYERFROMGROUP:
    ((DPMSG_GROUPADD *)(void *)out)->dpIdGroup = s->id;
    ((DPMSG_GROUPADD *)(void *)out)->dpIdPlayer = s->id2;
    break;
  default:
    break;
  }
}

/* IDirectPlay::Receive. It is Receive of the ANSI interface, but a
 * system message has its DirectPlay 1 form. The system messages that
 * DirectPlay 1 does not have are removed from the queue. */
HRESULT dpm_receive1(dp_object *dp, LPDPID from, LPDPID to, DWORD flags, LPVOID data,
                     LPDWORD size) {
  DWORD f = flags & (DPRECEIVE_TOPLAYER | DPRECEIVE_FROMPLAYER), need;
  dp_msg *m, *next;
  if (dp->state == DP_CLOSED)
    return DPERR_INVALIDOBJECT;
  if (flags & ~(DWORD)(DPRECEIVE_ALL | DPRECEIVE_TOPLAYER | DPRECEIVE_FROMPLAYER | DPRECEIVE_PEEK))
    return DPERR_INVALIDFLAGS;
  if (!size || (f & DPRECEIVE_TOPLAYER && !to) || (f & DPRECEIVE_FROMPLAYER && !from))
    return DPERR_INVALIDPARAMS;
  if (flags & DPRECEIVE_ALL)
    f = 0;
  for (m = dp->queue; m; m = next) {
    next = m->next;
    if (!msg_pass(m, from ? *from : 0, to ? *to : 0, f))
      continue;
    if (m->sys && !sys1_size((const dp_sys *)(void *)m->data)) {
      unqueue(dp, m);
      continue;
    }
    break;
  }
  if (!m)
    return DPERR_NOMESSAGES;
  need = m->sys ? sys1_size((const dp_sys *)(void *)m->data) : m->size;
  if (!data || *size < need) {
    *size = need;
    return DPERR_BUFFERTOOSMALL;
  }
  if (m->sys)
    sys1_pack((const dp_sys *)(void *)m->data, (unsigned char *)data);
  else if (m->size)
    memcpy(data, m->data, (size_t)m->size);
  *size = need;
  if (from)
    *from = m->from;
  if (to)
    *to = m->to;
  if (!(flags & DPRECEIVE_PEEK))
    unqueue(dp, m);
  return DP_OK;
}
