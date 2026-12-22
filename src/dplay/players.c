/* players.c - the players and the groups of a session and their
 * methods.
 *
 * Each object holds the full state of the session: all the players,
 * the groups and the links. The host checks each operation and sends
 * it to all clients as an event; each object applies the event to its
 * state with dp_op_apply.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dplay_int.h"

/* Gives the player or the group with the ID, or NULL. */
dp_ent *dp_ent_find(dp_object *dp, DPID id) {
  dp_ent *e;
  for (e = dp->ents; e; e = e->next)
    if (e->id == id)
      return e;
  return NULL;
}

/* Gives the player with the ID, or NULL. */
dp_ent *dp_player(dp_object *dp, DPID id) {
  dp_ent *e = dp_ent_find(dp, id);
  return e && !e->group ? e : NULL;
}

/* Gives the group with the ID, or NULL. */
dp_ent *dp_group(dp_object *dp, DPID id) {
  dp_ent *e = dp_ent_find(dp, id);
  return e && e->group ? e : NULL;
}

/* Gives 1 when this object owns the player or the group. */
int dp_is_local(dp_object *dp, const dp_ent *e) {
  return e->peer == dp->my_peer;
}

/* Gives 1 when the member is in the group. */
int dp_in_group(dp_object *dp, DPID group, DPID member, int is_group) {
  dp_lnk *l;
  for (l = dp->lnks; l; l = l->next)
    if (l->group == group && l->member == member && l->is_group == is_group)
      return 1;
  return 0;
}

/* Gives the number of players in the session. */
DWORD dp_player_count(dp_object *dp) {
  dp_ent *e;
  DWORD n = 0;
  for (e = dp->ents; e; e = e->next)
    if (!e->group)
      n++;
  return n;
}

/* Releases a player or a group. */
static void ent_free(dp_ent *e) {
  free(e->sname);
  free(e->lname);
  free(e->data);
  free(e->ldata);
  free(e);
}

/* Gives a copy of a block of bytes, or NULL. */
static unsigned char *blobdup(const unsigned char *p, DWORD n) {
  unsigned char *d;
  if (!n || !p)
    return NULL;
  d = (unsigned char *)malloc((size_t)n);
  if (d)
    memcpy(d, p, (size_t)n);
  return d;
}

/* Adds a link. */
static void lnk_add(dp_object *dp, DPID group, DPID member, int is_group) {
  dp_lnk *l = (dp_lnk *)malloc(sizeof(*l));
  dp_lnk **pp;
  if (!l)
    return;
  l->group = group;
  l->member = member;
  l->is_group = is_group;
  l->next = NULL;
  /* Keep the order of the additions. */
  for (pp = &dp->lnks; *pp; pp = &(*pp)->next)
    ;
  *pp = l;
}

/* Removes a link. */
static void lnk_remove(dp_object *dp, DPID group, DPID member, int is_group) {
  dp_lnk **pp = &dp->lnks;
  while (*pp) {
    dp_lnk *l = *pp;
    if (l->group == group && l->member == member && l->is_group == is_group) {
      *pp = l->next;
      free(l);
    } else {
      pp = &l->next;
    }
  }
}

/* Removes all the players, groups and links. */
void dp_state_free(dp_object *dp) {
  while (dp->ents) {
    dp_ent *e = dp->ents;
    dp->ents = e->next;
    ent_free(e);
  }
  while (dp->lnks) {
    dp_lnk *l = dp->lnks;
    dp->lnks = l->next;
    free(l);
  }
}

/* Writes an operation. */
void dp_op_put(dp_wr *w, const dp_op *op) {
  dp_put8(w, (unsigned)op->code);
  dp_put32(w, op->id);
  dp_put32(w, op->id2);
  dp_put8(w, (unsigned)op->group);
  dp_put32(w, op->flags);
  dp_put32(w, op->parent);
  dp_putstr(w, op->sname);
  dp_putstr(w, op->lname);
  dp_putblob(w, op->data, op->size);
  if (op->code == DP_OP_SETDESC)
    dp_desc_put(w, &op->desc);
}

/* Reads an operation. The strings point into the data. */
void dp_op_get(dp_rd *r, dp_op *op) {
  memset(op, 0, sizeof(*op));
  op->code = (int)dp_get8(r);
  op->id = dp_get32(r);
  op->id2 = dp_get32(r);
  op->group = (int)dp_get8(r);
  op->flags = dp_get32(r);
  op->parent = dp_get32(r);
  op->sname = dp_getstr(r);
  op->lname = dp_getstr(r);
  op->data = dp_getblob(r, &op->size);
  if (op->code == DP_OP_SETDESC)
    dp_desc_get(r, &op->desc);
}

/* Writes all the players, groups and links. */
void dp_state_put(dp_wr *w, dp_object *dp) {
  dp_ent *e;
  dp_lnk *l;
  DWORD n = 0;
  for (e = dp->ents; e; e = e->next)
    n++;
  dp_put32(w, n);
  for (e = dp->ents; e; e = e->next) {
    dp_put32(w, e->id);
    dp_put8(w, (unsigned)e->group);
    dp_put32(w, e->flags);
    dp_put32(w, e->peer);
    dp_put32(w, e->parent);
    dp_put32(w, e->owner);
    dp_putstr(w, e->sname);
    dp_putstr(w, e->lname);
    dp_putblob(w, e->data, e->size);
  }
  n = 0;
  for (l = dp->lnks; l; l = l->next)
    n++;
  dp_put32(w, n);
  for (l = dp->lnks; l; l = l->next) {
    dp_put32(w, l->group);
    dp_put32(w, l->member);
    dp_put8(w, (unsigned)l->is_group);
  }
}

/* Reads the state of dp_state_put. */
void dp_state_get(dp_rd *r, dp_object *dp) {
  DWORD n, i;
  dp_ent **tail = &dp->ents;
  dp_state_free(dp);
  n = dp_get32(r);
  for (i = 0; i < n && !r->err; i++) {
    dp_ent *e = (dp_ent *)calloc(1, sizeof(*e));
    const unsigned char *data;
    if (!e) {
      r->err = 1;
      break;
    }
    e->id = dp_get32(r);
    e->group = (int)dp_get8(r);
    e->flags = dp_get32(r);
    e->peer = dp_get32(r);
    e->parent = dp_get32(r);
    e->owner = dp_get32(r);
    e->sname = dp_strdup(dp_getstr(r));
    e->lname = dp_strdup(dp_getstr(r));
    data = dp_getblob(r, &e->size);
    e->data = blobdup(data, e->size);
    *tail = e;
    tail = &e->next;
  }
  n = dp_get32(r);
  for (i = 0; i < n && !r->err; i++) {
    DPID g = dp_get32(r), m = dp_get32(r);
    int ig = (int)dp_get8(r);
    if (!r->err)
      lnk_add(dp, g, m, ig);
  }
}

/* Checks an operation on the host and assigns the ID of a new player
 * or group. */
HRESULT dp_op_check(dp_object *dp, dp_op *op, DWORD origin) {
  dp_ent *e = dp_ent_find(dp, op->id);
  switch (op->code) {
  case DP_OP_CREATE:
    if (op->group) {
      if (op->parent && !dp_group(dp, op->parent))
        return DPERR_INVALIDGROUP;
      op->id = dp->next_id++;
      return DP_OK;
    }
    if (dp->desc.max_players && dp_player_count(dp) >= dp->desc.max_players)
      return DPERR_CANTADDPLAYER;
    if (origin != DP_HOST_PEER && (dp->desc.flags & DPSESSION_NEWPLAYERSDISABLED))
      return DPERR_CANTADDPLAYER;
    if (op->flags & DPPLAYER_SERVERPLAYER) {
      if (origin != DP_HOST_PEER)
        return DPERR_ACCESSDENIED;
      if (dp_ent_find(dp, DPID_SERVERPLAYER))
        return DPERR_CANTCREATEPLAYER;
      op->id = DPID_SERVERPLAYER;
      return DP_OK;
    }
    op->id = dp->next_id++;
    return DP_OK;
  case DP_OP_DESTROY:
  case DP_OP_SETDATA:
  case DP_OP_SETNAME:
    if (!e || e->group != op->group)
      return op->group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
    if (e->peer != origin &&
        !((op->flags & DP_OPF_DP8) && (e->group || origin == DP_HOST_PEER)))
      return DPERR_ACCESSDENIED;
    return DP_OK;
  case DP_OP_ADDMEMBER:
  case DP_OP_DELMEMBER: {
    dp_ent *m = dp_ent_find(dp, op->id2);
    int have;
    if (!dp_group(dp, op->id))
      return DPERR_INVALIDGROUP;
    if (!m || m->group != op->group)
      return op->group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
    if (op->group && op->id == op->id2)
      return DPERR_INVALIDGROUP;
    have = dp_in_group(dp, op->id, op->id2, op->group);
    if (have == (op->code == DP_OP_ADDMEMBER))
      return op->group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
    return DP_OK;
  }
  case DP_OP_SETDESC:
    return origin == DP_HOST_PEER ? DP_OK : DPERR_ACCESSDENIED;
  case DP_OP_SETOWNER:
    if (!dp_group(dp, op->id))
      return DPERR_INVALIDGROUP;
    if (op->id2 && !dp_player(dp, op->id2))
      return DPERR_INVALIDPLAYER;
    return DP_OK;
  case DP_OP_START:
    if (!e || !e->group || !(e->flags & DPGROUP_STAGINGAREA))
      return DPERR_INVALIDGROUP;
    return DP_OK;
  default:
    return DPERR_INVALIDPARAMS;
  }
}

/* Destroys a player or a group and makes the system messages. A group
 * takes its subgroups with it. */
static void destroy(dp_object *dp, DPID id, int notify, DWORD reason) {
  dp_ent *e = dp_ent_find(dp, id), **pp;
  dp_lnk *l;
  dp_sys s;
  if (!e)
    return;
  if (e->group) {
    dp_ent *c;
    for (;;) {
      for (c = dp->ents; c; c = c->next)
        if (c->group && c->parent == id)
          break;
      if (!c)
        break;
      destroy(dp, c->id, notify, reason);
    }
  }
  /* Remove the links of the player or the group. */
  for (;;) {
    for (l = dp->lnks; l; l = l->next)
      if ((l->member == id && l->is_group == e->group) || (e->group && l->group == id))
        break;
    if (!l)
      break;
    if (notify && l->member == id && !e->group) {
      memset(&s, 0, sizeof(s));
      s.type = DPSYS_DELETEPLAYERFROMGROUP;
      s.id = l->group;
      s.id2 = id;
      dp_sys_post(dp, &s);
    }
    lnk_remove(dp, l->group, l->member, l->is_group);
  }
  if (notify) {
    memset(&s, 0, sizeof(s));
    s.type = DPSYS_DESTROYPLAYERORGROUP;
    s.ptype = e->group ? DPPLAYERTYPE_GROUP : DPPLAYERTYPE_PLAYER;
    s.id = id;
    s.data = e->ldata;
    s.size = e->lsize;
    s.data2 = e->data;
    s.size2 = e->size;
    s.sname = e->sname;
    s.lname = e->lname;
    s.parent = e->parent;
    s.flags = e->flags;
    s.value = reason;
    dp_sys_post(dp, &s);
  }
  if (!e->group) {
    dp_queue_drop(dp, id);
    /* DirectPlay 8 must know that the host destroyed its player. */
    if (notify && dp->owner && dp_is_local(dp, e))
      dp_sys_post_to(dp, &s, 0);
  }
  for (pp = &dp->ents; *pp; pp = &(*pp)->next)
    if (*pp == e) {
      *pp = e->next;
      break;
    }
  ent_free(e);
}

/* Applies an operation or an event. */
void dp_op_apply(dp_object *dp, const dp_op *op, DWORD origin) {
  int notify = origin != dp->my_peer;
  dp_ent *e;
  dp_sys s;
  memset(&s, 0, sizeof(s));
  switch (op->code) {
  case DP_OP_CREATE: {
    dp_ent **tail;
    if (dp_ent_find(dp, op->id))
      return;
    e = (dp_ent *)calloc(1, sizeof(*e));
    if (!e)
      return;
    e->id = op->id;
    e->group = op->group;
    e->flags = op->flags & (op->group ? (DWORD)(DPGROUP_STAGINGAREA | DPGROUP_HIDDEN | DP_GROUP_DP8)
                                      : (DWORD)(DPPLAYER_SERVERPLAYER | DPPLAYER_SPECTATOR));
    e->peer = origin;
    e->parent = op->group ? op->parent : 0;
    e->sname = dp_strdup(op->sname);
    e->lname = dp_strdup(op->lname);
    e->data = blobdup(op->data, op->size);
    e->size = e->data ? op->size : 0;
    for (tail = &dp->ents; *tail; tail = &(*tail)->next)
      ;
    *tail = e;
    if (notify) {
      s.type = DPSYS_CREATEPLAYERORGROUP;
      s.ptype = op->group ? DPPLAYERTYPE_GROUP : DPPLAYERTYPE_PLAYER;
      s.id = e->id;
      s.cur = dp_player_count(dp);
      s.data = e->data;
      s.size = e->size;
      s.sname = e->sname;
      s.lname = e->lname;
      s.parent = e->parent;
      s.flags = e->flags;
      dp_sys_post(dp, &s);
    }
    break;
  }
  case DP_OP_DESTROY:
    destroy(dp, op->id, notify, op->flags & DP_REASON_MASK);
    break;
  case DP_OP_ADDMEMBER:
  case DP_OP_DELMEMBER:
    if (op->code == DP_OP_ADDMEMBER) {
      if (dp_in_group(dp, op->id, op->id2, op->group))
        return;
      lnk_add(dp, op->id, op->id2, op->group);
    } else {
      lnk_remove(dp, op->id, op->id2, op->group);
    }
    if (notify) {
      if (op->group)
        s.type = op->code == DP_OP_ADDMEMBER ? DPSYS_ADDGROUPTOGROUP : DPSYS_DELETEGROUPFROMGROUP;
      else
        s.type = op->code == DP_OP_ADDMEMBER ? DPSYS_ADDPLAYERTOGROUP : DPSYS_DELETEPLAYERFROMGROUP;
      s.id = op->id;
      s.id2 = op->id2;
      dp_sys_post(dp, &s);
    }
    break;
  case DP_OP_SETDATA:
    e = dp_ent_find(dp, op->id);
    if (!e)
      return;
    free(e->data);
    e->data = blobdup(op->data, op->size);
    e->size = e->data ? op->size : 0;
    if (notify && !(dp->desc.flags & DPSESSION_NODATAMESSAGES)) {
      s.type = DPSYS_SETPLAYERORGROUPDATA;
      s.ptype = e->group ? DPPLAYERTYPE_GROUP : DPPLAYERTYPE_PLAYER;
      s.id = e->id;
      s.data = e->data;
      s.size = e->size;
      dp_sys_post(dp, &s);
    }
    break;
  case DP_OP_SETNAME:
    e = dp_ent_find(dp, op->id);
    if (!e)
      return;
    free(e->sname);
    free(e->lname);
    e->sname = dp_strdup(op->sname);
    e->lname = dp_strdup(op->lname);
    if (notify && !(dp->desc.flags & DPSESSION_NODATAMESSAGES)) {
      s.type = DPSYS_SETPLAYERORGROUPNAME;
      s.ptype = e->group ? DPPLAYERTYPE_GROUP : DPPLAYERTYPE_PLAYER;
      s.id = e->id;
      s.sname = e->sname;
      s.lname = e->lname;
      dp_sys_post(dp, &s);
    }
    break;
  case DP_OP_SETDESC: {
    dp_desc d;
    dp_desc_copy(&d, &op->desc);
    dp_desc_free(&dp->desc);
    dp->desc = d;
    if (notify) {
      s.type = DPSYS_SETSESSIONDESC;
      s.desc = dp->desc;
      s.cur = dp_player_count(dp);
      dp_sys_post(dp, &s);
    }
    break;
  }
  case DP_OP_SETOWNER:
    e = dp_group(dp, op->id);
    if (!e)
      return;
    s.type = DPSYS_SETGROUPOWNER;
    s.id = e->id;
    s.id2 = op->id2;
    s.id3 = e->owner;
    e->owner = op->id2;
    if (notify)
      dp_sys_post(dp, &s);
    break;
  case DP_OP_START: {
    dp_ent *p;
    s.type = DPSYS_STARTSESSION;
    s.desc = dp->desc;
    s.cur = dp_player_count(dp);
    for (p = dp->ents; p; p = p->next)
      if (!p->group && dp_is_local(dp, p) && dp_in_group(dp, op->id, p->id, 0))
        dp_sys_post_to(dp, &s, p->id);
    break;
  }
  default:
    break;
  }
}

/* Gives DP_OK when the object is in a session. */
static HRESULT in_session(dp_object *dp) {
  if (dp->state == DP_HOST || dp->state == DP_CLIENT)
    return DP_OK;
  return dp->state == DP_LOST ? DPERR_SESSIONLOST : DPERR_INVALIDOBJECT;
}

/* Fills the names of an operation from a DPNAME of the caller. The
 * caller releases op->sname and op->lname. */
static void op_names(dp_op *op, const DPNAME *name, int wide) {
  op->sname = op->lname = NULL;
  if (!name)
    return;
  op->sname = dp_strin(name->SGFX_U1 lpszShortNameA, wide);
  op->lname = dp_strin(name->SGFX_U2 lpszLongNameA, wide);
}

/* Releases the names of op_names. */
static void op_names_free(dp_op *op) {
  free((char *)op->sname);
  free((char *)op->lname);
}

/* CreatePlayer. */
HRESULT dpm_create_player(dp_object *dp, int wide, LPDPID id, LPDPNAME name, HANDLE event,
                          LPVOID data, DWORD size, DWORD flags) {
  HRESULT hr = in_session(dp);
  dp_op op;
  dp_ent *e;
  if (FAILED(hr))
    return hr;
  if (!id || (size && !data) || size > DP_MAX_MSG / 2)
    return DPERR_INVALIDPARAMS;
  if (flags & ~(DWORD)(DPPLAYER_SERVERPLAYER | DPPLAYER_SPECTATOR))
    return DPERR_INVALIDFLAGS;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_CREATE;
  op.flags = flags;
  op.data = (const unsigned char *)data;
  op.size = size;
  op_names(&op, name, wide);
  hr = dp_do_op(dp, &op);
  op_names_free(&op);
  if (FAILED(hr))
    return hr == DPERR_ACCESSDENIED ? DPERR_CANTCREATEPLAYER : hr;
  *id = op.id;
  e = dp_player(dp, op.id);
  if (e) {
    dp_msg *m;
    e->event = event;
    for (m = dp->queue; m && event; m = m->next)
      if (m->to == e->id) {
        dp_signal(event);
        break;
      }
  }
  return DP_OK;
}

/* CreateGroup and CreateGroupInGroup. */
HRESULT dpm_create_group(dp_object *dp, int wide, DPID parent, LPDPID id, LPDPNAME name,
                         LPVOID data, DWORD size, DWORD flags) {
  HRESULT hr = in_session(dp);
  dp_op op;
  if (FAILED(hr))
    return hr;
  if (!id || (size && !data) || size > DP_MAX_MSG / 2)
    return DPERR_INVALIDPARAMS;
  if (flags & ~(DWORD)(DPGROUP_STAGINGAREA | DPGROUP_HIDDEN))
    return DPERR_INVALIDFLAGS;
  if (parent && !dp_group(dp, parent))
    return DPERR_INVALIDGROUP;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_CREATE;
  op.group = 1;
  op.flags = flags;
  op.parent = parent;
  op.data = (const unsigned char *)data;
  op.size = size;
  op_names(&op, name, wide);
  hr = dp_do_op(dp, &op);
  op_names_free(&op);
  if (FAILED(hr))
    return hr;
  *id = op.id;
  return DP_OK;
}

/* DestroyPlayer and DestroyGroup. */
HRESULT dpm_destroy(dp_object *dp, DPID id, int group) {
  HRESULT hr = in_session(dp);
  dp_ent *e;
  dp_op op;
  if (FAILED(hr))
    return hr;
  e = dp_ent_find(dp, id);
  if (!e || e->group != group)
    return group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
  if (!dp_is_local(dp, e))
    return DPERR_ACCESSDENIED;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_DESTROY;
  op.id = id;
  op.group = group;
  return dp_do_op(dp, &op);
}

/* AddPlayerToGroup, DeletePlayerFromGroup, AddGroupToGroup and
 * DeleteGroupFromGroup. */
HRESULT dpm_member(dp_object *dp, int add, DPID group, DPID member, int is_group) {
  HRESULT hr = in_session(dp);
  dp_ent *m;
  dp_op op;
  if (FAILED(hr))
    return hr;
  if (!dp_group(dp, group))
    return DPERR_INVALIDGROUP;
  m = dp_ent_find(dp, member);
  if (!m || m->group != is_group)
    return is_group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
  memset(&op, 0, sizeof(op));
  op.code = add ? DP_OP_ADDMEMBER : DP_OP_DELMEMBER;
  op.id = group;
  op.id2 = member;
  op.group = is_group;
  return dp_do_op(dp, &op);
}

/* An entry of an enumeration. */
typedef struct enum_item {
  DPID id;
  DWORD type, flags;
} enum_item;

/* Gives the callback flags of a player or a group. */
static DWORD ent_flags(dp_object *dp, const dp_ent *e) {
  return e->flags | (dp_is_local(dp, e) ? DPENUMPLAYERS_LOCAL : DPENUMPLAYERS_REMOTE);
}

/* Gives 1 when a player or a group passes the filter flags. */
static int ent_pass(dp_object *dp, const dp_ent *e, DWORD flags) {
  int local = dp_is_local(dp, e);
  if ((flags & DPENUMPLAYERS_LOCAL) && !local)
    return 0;
  if ((flags & DPENUMPLAYERS_REMOTE) && local)
    return 0;
  if (!e->group) {
    if ((flags & DPENUMPLAYERS_SERVERPLAYER) && !(e->flags & DPPLAYER_SERVERPLAYER))
      return 0;
    if ((flags & DPENUMPLAYERS_SPECTATOR) && !(e->flags & DPPLAYER_SPECTATOR))
      return 0;
  } else {
    if ((flags & DPENUMGROUPS_STAGINGAREA) && !(e->flags & DPGROUP_STAGINGAREA))
      return 0;
    if ((flags & DPENUMGROUPS_HIDDEN) && !(e->flags & DPGROUP_HIDDEN))
      return 0;
  }
  return 1;
}

/* Calls an enumeration callback with a DPNAME made from sname and
 * lname. */
BOOL dp_enum_call(LPDPENUMPLAYERSCALLBACK2 cb, DPID id, DWORD type, const char *sname,
                  const char *lname, DWORD flags, int wide, LPVOID ctx) {
  unsigned char *buf, *p;
  DPNAME *dpn;
  BOOL go;
  buf = (unsigned char *)malloc(sizeof(DPNAME) + (size_t)dp_strsize(sname, wide) +
                                (size_t)dp_strsize(lname, wide));
  if (!buf)
    return FALSE;
  dpn = (DPNAME *)buf;
  memset(dpn, 0, sizeof(*dpn));
  dpn->dwSize = sizeof(*dpn);
  p = buf + sizeof(DPNAME);
  if (sname) {
    dpn->SGFX_U1 lpszShortNameA = (LPSTR)p;
    p = dp_strout(p, sname, wide);
  }
  if (lname) {
    dpn->SGFX_U2 lpszLongNameA = (LPSTR)p;
    p = dp_strout(p, lname, wide);
  }
  go = cb(id, type, dpn, flags, ctx);
  free(buf);
  return go;
}

/* Gives 1 when an entry of a remote list passes the filter flags. All
 * entries of a remote list are remote. */
static int ritem_pass(const dp_ritem *it, int group, DWORD flags) {
  if (flags & DPENUMPLAYERS_LOCAL)
    return 0;
  if (!group) {
    if ((flags & DPENUMPLAYERS_SERVERPLAYER) && !(it->flags & DPPLAYER_SERVERPLAYER))
      return 0;
    if ((flags & DPENUMPLAYERS_SPECTATOR) && !(it->flags & DPPLAYER_SPECTATOR))
      return 0;
  } else if ((flags & DPENUMGROUPS_STAGINGAREA) && !(it->flags & DPGROUP_STAGINGAREA)) {
    return 0;
  }
  return 1;
}

/* Gives the entry of the player or group id in a remote list of n
 * entries, or NULL. */
static const dp_ritem *ritem_find_in(const dp_ritem *list, DWORD n, DPID id, int group) {
  DWORD i;
  for (i = 0; i < n; i++)
    if (list[i].kind == (group ? DP_R_GROUP : DP_R_PLAYER) && list[i].id == id)
      return &list[i];
  return NULL;
}

/* The enumerations of a remote session (DPENUMPLAYERS_SESSION). what is
 * as for dpm_enum. The callbacks get a copy of the list, because they
 * can call other methods. */
static HRESULT enum_remote(dp_object *dp, int wide, int what, DPID group, LPGUID instance,
                           LPDPENUMPLAYERSCALLBACK2 cb, LPVOID ctx, DWORD flags) {
  const DWORD rflags = DPENUMPLAYERS_REMOTE;
  dp_ritem *list;
  DWORD n, i;
  HRESULT hr;
  if (!cb || !instance)
    return DPERR_INVALIDPARAMS;
  hr = dp_list_fetch(dp, instance);
  if (FAILED(hr))
    return hr;
  /* Take the list from the object. */
  list = dp->list;
  n = dp->list_n;
  dp->list = NULL;
  dp->list_n = dp->list_total = 0;
  if ((what == 2 || what == 3) && !ritem_find_in(list, n, group, 1))
    hr = DPERR_INVALIDGROUP;
  flags &= ~(DWORD)DPENUMPLAYERS_SESSION;
  for (i = 0; i < n && SUCCEEDED(hr); i++) {
    const dp_ritem *it = &list[i], *m;
    BOOL go = TRUE;
    switch (what) {
    case 0: /* players, and top-level groups with DPENUMPLAYERS_GROUP */
      if (it->kind == DP_R_PLAYER && ritem_pass(it, 0, flags))
        go = dp_enum_call(cb, it->id, DPPLAYERTYPE_PLAYER, it->sname, it->lname,
                          it->flags | rflags, wide, ctx);
      else if (it->kind == DP_R_GROUP && !it->parent && (flags & DPENUMPLAYERS_GROUP) &&
               ritem_pass(it, 1, flags))
        go = dp_enum_call(cb, it->id, DPPLAYERTYPE_GROUP, it->sname, it->lname,
                          it->flags | rflags, wide, ctx);
      break;
    case 1: /* top-level groups */
      if (it->kind == DP_R_GROUP && !it->parent && ritem_pass(it, 1, flags))
        go = dp_enum_call(cb, it->id, DPPLAYERTYPE_GROUP, it->sname, it->lname,
                          it->flags | rflags, wide, ctx);
      break;
    case 2: /* the players of a group */
      if (it->kind == DP_R_LINK && it->id == group && !it->flags &&
          (m = ritem_find_in(list, n, it->id2, 0)) != NULL && ritem_pass(m, 0, flags))
        go = dp_enum_call(cb, m->id, DPPLAYERTYPE_PLAYER, m->sname, m->lname, m->flags | rflags,
                          wide, ctx);
      break;
    default: /* the groups in a group, then the shortcuts */
      if (it->kind == DP_R_GROUP && it->parent == group && !(flags & DPENUMGROUPS_SHORTCUT) &&
          ritem_pass(it, 1, flags))
        go = dp_enum_call(cb, it->id, DPPLAYERTYPE_GROUP, it->sname, it->lname,
                          it->flags | rflags, wide, ctx);
      else if (it->kind == DP_R_LINK && it->id == group && it->flags &&
               (m = ritem_find_in(list, n, it->id2, 1)) != NULL && ritem_pass(m, 1, flags))
        go = dp_enum_call(cb, m->id, DPPLAYERTYPE_GROUP, m->sname, m->lname,
                          m->flags | rflags | DPENUMGROUPS_SHORTCUT, wide, ctx);
      break;
    }
    if (!go)
      break;
  }
  dp->list = list;
  dp->list_n = n;
  dp_list_free(dp);
  return hr;
}

/* The enumerations: what is 0 for EnumPlayers, 1 for EnumGroups, 2 for
 * EnumGroupPlayers and 3 for EnumGroupsInGroup. */
HRESULT dpm_enum(dp_object *dp, int wide, int what, DPID group, LPGUID instance,
                 LPDPENUMPLAYERSCALLBACK2 cb, LPVOID ctx, DWORD flags) {
  HRESULT hr;
  enum_item *items;
  dp_ent *e;
  dp_lnk *l;
  int n = 0, cap = 1, i;
  if (flags & DPENUMPLAYERS_SESSION)
    return enum_remote(dp, wide, what, group, instance, cb, ctx, flags);
  hr = in_session(dp);
  if (FAILED(hr))
    return hr;
  if (!cb)
    return DPERR_INVALIDPARAMS;
  if ((what == 2 || what == 3) && !dp_group(dp, group))
    return DPERR_INVALIDGROUP;
  for (e = dp->ents; e; e = e->next)
    cap++;
  for (l = dp->lnks; l; l = l->next)
    cap++;
  items = (enum_item *)malloc(sizeof(*items) * (size_t)cap);
  if (!items)
    return DPERR_OUTOFMEMORY;
  /* The callback can change the state: keep only the IDs. */
  if (what == 0 || what == 1) {
    for (e = dp->ents; e; e = e->next) {
      if (e->group) {
        if (what == 0 && !(flags & DPENUMPLAYERS_GROUP))
          continue;
        if (e->parent)
          continue;
      } else if (what == 1) {
        continue;
      }
      if (!ent_pass(dp, e, flags & ~(DWORD)DPENUMPLAYERS_GROUP))
        continue;
      items[n].id = e->id;
      items[n].type = e->group ? DPPLAYERTYPE_GROUP : DPPLAYERTYPE_PLAYER;
      items[n].flags = ent_flags(dp, e);
      n++;
    }
  } else if (what == 2) {
    for (l = dp->lnks; l; l = l->next) {
      if (l->group != group || l->is_group)
        continue;
      e = dp_player(dp, l->member);
      if (!e || !ent_pass(dp, e, flags))
        continue;
      items[n].id = e->id;
      items[n].type = DPPLAYERTYPE_PLAYER;
      items[n].flags = ent_flags(dp, e);
      n++;
    }
  } else {
    if (!(flags & DPENUMGROUPS_SHORTCUT)) {
      for (e = dp->ents; e; e = e->next) {
        if (!e->group || e->parent != group || !ent_pass(dp, e, flags))
          continue;
        items[n].id = e->id;
        items[n].type = DPPLAYERTYPE_GROUP;
        items[n].flags = ent_flags(dp, e);
        n++;
      }
    }
    for (l = dp->lnks; l; l = l->next) {
      if (l->group != group || !l->is_group)
        continue;
      e = dp_group(dp, l->member);
      if (!e || !ent_pass(dp, e, flags & ~(DWORD)DPENUMGROUPS_SHORTCUT))
        continue;
      items[n].id = e->id;
      items[n].type = DPPLAYERTYPE_GROUP;
      items[n].flags = ent_flags(dp, e) | DPENUMGROUPS_SHORTCUT;
      n++;
    }
  }
  for (i = 0; i < n; i++) {
    e = dp_ent_find(dp, items[i].id);
    if (!e)
      continue;
    if (!dp_enum_call(cb, items[i].id, items[i].type, e->sname, e->lname, items[i].flags, wide,
                      ctx))
      break;
  }
  free(items);
  return DP_OK;
}

/* GetPlayerData and GetGroupData. */
HRESULT dpm_get_data(dp_object *dp, DPID id, int group, LPVOID data, LPDWORD size, DWORD flags) {
  HRESULT hr = in_session(dp);
  dp_ent *e;
  const unsigned char *src;
  DWORD n;
  if (FAILED(hr))
    return hr;
  e = dp_ent_find(dp, id);
  if (!e || e->group != group)
    return group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
  if (!size)
    return DPERR_INVALIDPARAMS;
  if (flags & ~(DWORD)DPGET_LOCAL)
    return DPERR_INVALIDFLAGS;
  src = (flags & DPGET_LOCAL) ? e->ldata : e->data;
  n = (flags & DPGET_LOCAL) ? e->lsize : e->size;
  if (n && (!data || *size < n)) {
    *size = n;
    return DPERR_BUFFERTOOSMALL;
  }
  if (n)
    memcpy(data, src, (size_t)n);
  *size = n;
  return DP_OK;
}

/* SetPlayerData and SetGroupData. Local data stays in this object;
 * remote data goes to all the objects of the session. */
HRESULT dpm_set_data(dp_object *dp, DPID id, int group, LPVOID data, DWORD size, DWORD flags) {
  HRESULT hr = in_session(dp);
  dp_ent *e;
  dp_op op;
  if (FAILED(hr))
    return hr;
  e = dp_ent_find(dp, id);
  if (!e || e->group != group)
    return group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
  if ((size && !data) || size > DP_MAX_MSG / 2)
    return DPERR_INVALIDPARAMS;
  if (flags & ~(DWORD)(DPSET_LOCAL | DPSET_GUARANTEED))
    return DPERR_INVALIDFLAGS;
  if (flags & DPSET_LOCAL) {
    unsigned char *d = blobdup((const unsigned char *)data, size);
    if (size && !d)
      return DPERR_OUTOFMEMORY;
    free(e->ldata);
    e->ldata = d;
    e->lsize = size;
    return DP_OK;
  }
  if (!dp_is_local(dp, e))
    return DPERR_ACCESSDENIED;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_SETDATA;
  op.id = id;
  op.group = group;
  op.data = (const unsigned char *)data;
  op.size = size;
  return dp_do_op(dp, &op);
}

/* GetPlayerName and GetGroupName: a DPNAME and its strings. */
HRESULT dpm_get_name(dp_object *dp, int wide, DPID id, int group, LPVOID data, LPDWORD size) {
  HRESULT hr = in_session(dp);
  dp_ent *e;
  DWORD need;
  DPNAME *dpn;
  unsigned char *p;
  if (FAILED(hr))
    return hr;
  e = dp_ent_find(dp, id);
  if (!e || e->group != group)
    return group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
  if (!size)
    return DPERR_INVALIDPARAMS;
  need = (DWORD)sizeof(DPNAME) + dp_strsize(e->sname, wide) + dp_strsize(e->lname, wide);
  if (!data || *size < need) {
    *size = need;
    return DPERR_BUFFERTOOSMALL;
  }
  dpn = (DPNAME *)data;
  memset(dpn, 0, sizeof(*dpn));
  dpn->dwSize = sizeof(*dpn);
  p = (unsigned char *)(dpn + 1);
  if (e->sname) {
    dpn->SGFX_U1 lpszShortNameA = (LPSTR)p;
    p = dp_strout(p, e->sname, wide);
  }
  if (e->lname) {
    dpn->SGFX_U2 lpszLongNameA = (LPSTR)p;
    p = dp_strout(p, e->lname, wide);
  }
  *size = need;
  return DP_OK;
}

/* SetPlayerName and SetGroupName. */
HRESULT dpm_set_name(dp_object *dp, int wide, DPID id, int group, LPDPNAME name, DWORD flags) {
  HRESULT hr = in_session(dp);
  dp_ent *e;
  dp_op op;
  if (FAILED(hr))
    return hr;
  e = dp_ent_find(dp, id);
  if (!e || e->group != group)
    return group ? DPERR_INVALIDGROUP : DPERR_INVALIDPLAYER;
  if (flags & ~(DWORD)DPSET_GUARANTEED)
    return DPERR_INVALIDFLAGS;
  if (!dp_is_local(dp, e))
    return DPERR_ACCESSDENIED;
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_SETNAME;
  op.id = id;
  op.group = group;
  op_names(&op, name, wide);
  hr = dp_do_op(dp, &op);
  op_names_free(&op);
  return hr;
}

/* GetCaps (player 0) and GetPlayerCaps. */
HRESULT dpm_caps(dp_object *dp, DPID player, LPDPCAPS caps, DWORD flags) {
  dp_ent *e = NULL;
  int loop;
  if (!caps || caps->dwSize != sizeof(DPCAPS))
    return DPERR_INVALIDPARAMS;
  if (flags & ~(DWORD)DPGETCAPS_GUARANTEED)
    return DPERR_INVALIDFLAGS;
  if (dp->state == DP_CLOSED && !dp->sp.ops)
    return DPERR_UNINITIALIZED;
  if (player) {
    if (dp->state == DP_CLOSED)
      return DPERR_INVALIDOBJECT;
    e = dp_player(dp, player);
    if (!e)
      return DPERR_INVALIDPLAYER;
  }
  loop = dp->sp.ops == &dp_sp_loop;
  memset(caps, 0, sizeof(*caps));
  caps->dwSize = sizeof(*caps);
  caps->dwFlags = DPCAPS_GUARANTEEDSUPPORTED | DPCAPS_GUARANTEEDOPTIMIZED |
                  DPCAPS_SENDPRIORITYSUPPORTED | DPCAPS_SENDTIMEOUTSUPPORTED |
                  DPCAPS_ASYNCSUPPORTED;
  if (e) {
    if (dp_is_local(dp, e))
      caps->dwFlags |= DPPLAYERCAPS_LOCAL;
    if (e->peer == DP_HOST_PEER)
      caps->dwFlags |= DPCAPS_ISHOST;
  } else if (dp->state == DP_HOST) {
    caps->dwFlags |= DPCAPS_ISHOST;
  }
  caps->dwMaxBufferSize = DP_MAX_MSG;
  caps->dwMaxQueueSize = 0;
  caps->dwMaxPlayers = 65536;
  caps->dwHundredBaud = loop ? 0 : 100000;
  caps->dwLatency = loop ? 1 : 50;
  caps->dwMaxLocalPlayers = 65536;
  caps->dwHeaderLength = DP_HDR + DP_RHDR + 13;
  caps->dwTimeout = loop ? 100 : 500;
  return DP_OK;
}
