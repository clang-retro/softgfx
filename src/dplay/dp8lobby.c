/* dp8lobby.c - the lobby of DirectPlay 8: IDirectPlay8LobbyClient and
 * IDirectPlay8LobbiedApplication, and DirectPlay8LobbyCreate.
 *
 * A lobby client connects to a lobbied application that is available
 * (SetAppAvailable) in the same process. softgfx does not start
 * programs, and the list of the registered programs is in the memory
 * of the process. A message goes to the handler of the other object
 * during the call that makes it.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "../../include/dplobby8.h"
#include "dp8_int.h"

/* The kinds of lobby objects. */
#define L_CLIENT 0
#define L_APP 1

/* A lobby object. The interface is the first member. */
typedef struct dpl_obj {
  union {
    IDirectPlay8LobbyClient client;
    IDirectPlay8LobbiedApplication app;
  } iface;
  int kind;
  ULONG ref;
  int initialized;
  PVOID user;
  PFNDPNMESSAGEHANDLER handler;
  struct dpl_obj *next;
  int available, multiple; /* a lobbied application: SetAppAvailable */
  int has_guid;            /* a lobbied application: it registered a program */
  GUID guid;
} dpl_obj;

/* A connection between a lobby client and a lobbied application. Both
 * use the same handle. */
typedef struct dpl_conn {
  struct dpl_conn *next;
  DPNHANDLE handle;
  dpl_obj *side[2]; /* by kind */
  PVOID ctx[2];     /* the context of each side */
  DPL_CONNECTION_SETTINGS *settings;
} dpl_conn;

/* A registered program. */
typedef struct dpl_prog {
  struct dpl_prog *next;
  GUID guid;
  WCHAR *name;
} dpl_prog;

static dpl_obj *dpl_objects;
static dpl_conn *dpl_conns;
static dpl_prog *dpl_progs;
static DPNHANDLE dpl_next_handle;

#define LOBJ(p) ((dpl_obj *)(void *)(p))

/* ---- Strings and settings ---- */

/* Gives a new copy of a WCHAR string, or NULL. */
static WCHAR *wdup(const WCHAR *s) {
  DWORD n;
  WCHAR *d;
  if (!s)
    return NULL;
  n = (dp8_wlen(s) + 1) * (DWORD)sizeof(WCHAR);
  d = (WCHAR *)malloc(n);
  if (d)
    memcpy(d, s, n);
  return d;
}

/* A writer into the block of a settings structure. With no base, it
 * only counts the bytes. */
typedef struct pk {
  BYTE *base;
  DWORD pos;
} pk;

/* Reserves n bytes, aligned to 8. Gives NULL when counting. */
static void *pk_take(pk *k, DWORD n) {
  void *p;
  k->pos = (k->pos + 7) & ~7UL;
  p = k->base ? k->base + k->pos : NULL;
  k->pos += n;
  return p;
}

/* Copies a string or a block into the writer. */
static void *pk_copy(pk *k, const void *src, DWORD n) {
  void *p;
  if (!src)
    return NULL;
  p = pk_take(k, n);
  if (p)
    memcpy(p, src, n);
  return p;
}

static WCHAR *pk_wstr(pk *k, const WCHAR *s) {
  return s ? (WCHAR *)pk_copy(k, s, (dp8_wlen(s) + 1) * (DWORD)sizeof(WCHAR)) : NULL;
}

/* Gives a copy of an address that the caller releases, or NULL. */
static IDirectPlay8Address *addr_dup(IDirectPlay8Address *a) {
  IDirectPlay8Address *d = NULL;
  if (a && IDirectPlay8Address_Duplicate(a, &d) != DPN_OK)
    d = NULL;
  return d;
}

/* Writes a copy of the settings src at k (or counts its bytes). The
 * copy has its own addresses, which settings_free releases. */
static void settings_pack(pk *k, const DPL_CONNECTION_SETTINGS *src) {
  DPL_CONNECTION_SETTINGS *d = (DPL_CONNECTION_SETTINGS *)pk_take(k, sizeof(*d));
  const DPN_APPLICATION_DESC *a = &src->dpnAppDesc;
  WCHAR *name = pk_wstr(k, a->pwszSessionName), *pw = pk_wstr(k, a->pwszPassword);
  WCHAR *player = pk_wstr(k, src->pwszPlayerName);
  void *res = pk_copy(k, a->pvReservedData, a->dwReservedDataSize);
  void *app = pk_copy(k, a->pvApplicationReservedData, a->dwApplicationReservedDataSize);
  IDirectPlay8Address **devs =
      src->cNumDeviceAddresses
          ? (IDirectPlay8Address **)pk_take(k, src->cNumDeviceAddresses * (DWORD)sizeof(void *))
          : NULL;
  DWORD i;
  if (!d)
    return;
  *d = *src;
  d->dpnAppDesc.pwszSessionName = name;
  d->dpnAppDesc.pwszPassword = pw;
  d->dpnAppDesc.pvReservedData = res;
  d->dpnAppDesc.pvApplicationReservedData = app;
  d->pwszPlayerName = player;
  d->pdp8HostAddress = addr_dup(src->pdp8HostAddress);
  d->ppdp8DeviceAddresses = devs;
  for (i = 0; i < src->cNumDeviceAddresses; i++)
    devs[i] = addr_dup(src->ppdp8DeviceAddresses ? src->ppdp8DeviceAddresses[i] : NULL);
}

/* Releases the addresses of a copy of settings. */
static void settings_release(DPL_CONNECTION_SETTINGS *s) {
  DWORD i;
  if (s->pdp8HostAddress)
    IDirectPlay8Address_Release(s->pdp8HostAddress);
  for (i = 0; i < s->cNumDeviceAddresses; i++)
    if (s->ppdp8DeviceAddresses[i])
      IDirectPlay8Address_Release(s->ppdp8DeviceAddresses[i]);
}

/* Gives a new copy of settings in one block, or NULL. */
static DPL_CONNECTION_SETTINGS *settings_new(const DPL_CONNECTION_SETTINGS *src) {
  pk k = {NULL, 0};
  if (!src)
    return NULL;
  settings_pack(&k, src);
  k.base = (BYTE *)malloc(k.pos);
  if (!k.base)
    return NULL;
  k.pos = 0;
  settings_pack(&k, src);
  return (DPL_CONNECTION_SETTINGS *)(void *)k.base;
}

static void settings_free(DPL_CONNECTION_SETTINGS *s) {
  if (s) {
    settings_release(s);
    free(s);
  }
}

/* Gives 1 when the settings of the caller are valid. */
static int settings_ok(const DPL_CONNECTION_SETTINGS *s) {
  return s->dwSize == sizeof(*s) && s->dpnAppDesc.dwSize == sizeof(s->dpnAppDesc) &&
         (!s->cNumDeviceAddresses || s->ppdp8DeviceAddresses);
}

/* ---- Connections ---- */

static dpl_conn *conn_find(dpl_obj *o, DPNHANDLE h) {
  dpl_conn *c;
  for (c = dpl_conns; c; c = c->next)
    if (c->handle == h && c->side[o->kind] == o)
      return c;
  return NULL;
}

/* Calls the handler of the other side of a connection. */
static HRESULT notify(dpl_conn *c, int to, DWORD id, void *msg) {
  dpl_obj *o = c->side[to];
  if (!o || !o->handler)
    return DPN_OK;
  return o->handler(o->user, id, msg);
}

/* Ends a connection. The other side of from receives
 * DPL_MSGID_DISCONNECT. */
static void conn_end(dpl_conn *c, int from) {
  dpl_conn **pp;
  DPL_MESSAGE_DISCONNECT m;
  for (pp = &dpl_conns; *pp; pp = &(*pp)->next)
    if (*pp == c) {
      *pp = c->next;
      break;
    }
  m.dwSize = sizeof(m);
  m.hDisconnectId = c->handle;
  m.hrReason = DPN_OK;
  m.pvConnectionContext = c->ctx[!from];
  notify(c, !from, DPL_MSGID_DISCONNECT, &m);
  if (c->side[L_APP] && c->side[L_APP]->multiple)
    c->side[L_APP]->available = 1;
  settings_free(c->settings);
  free(c);
}

/* Calls fn for the connection h of o, or for all its connections when h
 * is DPLHANDLE_ALLCONNECTIONS. Gives DPNERR_INVALIDHANDLE when there is
 * none. */
static HRESULT each_conn(dpl_obj *o, DPNHANDLE h, void (*fn)(dpl_conn *, dpl_obj *, void *),
                         void *arg) {
  dpl_conn *c, *next;
  int n = 0;
  for (c = dpl_conns; c; c = next) {
    next = c->next;
    if (c->side[o->kind] == o && (h == DPLHANDLE_ALLCONNECTIONS || c->handle == h)) {
      fn(c, o, arg);
      n++;
    }
  }
  return n ? DPN_OK : DPNERR_INVALIDHANDLE;
}

/* ---- The shared methods ---- */

static HRESULT l_qi(dpl_obj *o, REFIID iid, LPVOID FAR *out) {
  const GUID *own =
      o->kind == L_CLIENT ? &IID_IDirectPlay8LobbyClient : &IID_IDirectPlay8LobbiedApplication;
  if (!out)
    return DPNERR_INVALIDPOINTER;
  if (!dp_guid_equal(iid, &dp_iid_unknown) && !dp_guid_equal(iid, own)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  o->ref++;
  *out = o;
  return S_OK;
}

static HRESULT l_close(dpl_obj *o) {
  dpl_conn *c, *next;
  if (!o->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  for (c = dpl_conns; c; c = next) {
    next = c->next;
    if (c->side[o->kind] == o)
      conn_end(c, o->kind);
  }
  o->initialized = 0;
  o->available = 0;
  o->handler = NULL;
  return dp_leave(DPN_OK);
}

static ULONG l_release(dpl_obj *o) {
  dpl_obj **pp;
  ULONG n = --o->ref;
  if (n)
    return n;
  if (o->initialized)
    l_close(o);
  dp_enter();
  for (pp = &dpl_objects; *pp; pp = &(*pp)->next)
    if (*pp == o) {
      *pp = o->next;
      break;
    }
  dp_leave(DPN_OK);
  free(o);
  return 0;
}

static HRESULT l_initialize(dpl_obj *o, PVOID ctx, PFNDPNMESSAGEHANDLER handler) {
  if (!handler)
    return DPNERR_INVALIDPOINTER;
  if (o->initialized)
    return DPNERR_ALREADYINITIALIZED;
  o->user = ctx;
  o->handler = handler;
  o->initialized = 1;
  return DPN_OK;
}

/* Sends a block to the other side of a connection. */
static void send_one(dpl_conn *c, dpl_obj *o, void *arg) {
  const DPN_BUFFER_DESC *b = (const DPN_BUFFER_DESC *)arg;
  DPL_MESSAGE_RECEIVE m;
  m.dwSize = sizeof(m);
  m.hSender = c->handle;
  m.pBuffer = b->pBufferData;
  m.dwBufferSize = b->dwBufferSize;
  m.pvConnectionContext = c->ctx[!o->kind];
  notify(c, !o->kind, DPL_MSGID_RECEIVE, &m);
}

static HRESULT l_send(dpl_obj *o, DPNHANDLE h, BYTE *data, DWORD size) {
  DPN_BUFFER_DESC b;
  if (!data || !size)
    return DPNERR_INVALIDPARAM;
  if (!o->initialized)
    return DPNERR_UNINITIALIZED;
  b.pBufferData = data;
  b.dwBufferSize = size;
  dp_enter();
  return dp_leave(each_conn(o, h, send_one, &b));
}

static HRESULT l_get_settings(dpl_obj *o, DPNHANDLE h, DPL_CONNECTION_SETTINGS *s, LPDWORD size) {
  dpl_conn *c;
  pk k = {NULL, 0};
  if (!size)
    return DPNERR_INVALIDPOINTER;
  if (!o->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  c = conn_find(o, h);
  if (!c)
    return dp_leave(DPNERR_INVALIDHANDLE);
  if (!c->settings)
    return dp_leave(DPNERR_DOESNOTEXIST);
  settings_pack(&k, c->settings);
  if (!s || *size < k.pos) {
    *size = k.pos;
    return dp_leave(DPNERR_BUFFERTOOSMALL);
  }
  /* The addresses of the copy are the caller's to release. */
  k.base = (BYTE *)s;
  k.pos = 0;
  settings_pack(&k, c->settings);
  *size = k.pos;
  return dp_leave(DPN_OK);
}

/* Replaces the settings of a connection and tells the other side. */
static void set_one(dpl_conn *c, dpl_obj *o, void *arg) {
  DPL_MESSAGE_CONNECTION_SETTINGS m;
  DPL_CONNECTION_SETTINGS *s = settings_new((const DPL_CONNECTION_SETTINGS *)arg);
  if (!s)
    return;
  settings_free(c->settings);
  c->settings = s;
  m.dwSize = sizeof(m);
  m.hSender = c->handle;
  m.pdplConnectionSettings = s;
  m.pvConnectionContext = c->ctx[!o->kind];
  notify(c, !o->kind, DPL_MSGID_CONNECTION_SETTINGS, &m);
}

static HRESULT l_set_settings(dpl_obj *o, DPNHANDLE h, const DPL_CONNECTION_SETTINGS *s) {
  if (!s)
    return DPNERR_INVALIDPOINTER;
  if (!settings_ok(s))
    return DPNERR_INVALIDPARAM;
  if (!o->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  return dp_leave(each_conn(o, h, set_one, (void *)s));
}

/* ---- IDirectPlay8LobbyClient ---- */

#define M(ret, P, name) static ret STDMETHODCALLTYPE P##_##name
#define LOBBY_COMMON(I, P)                                                                         \
  M(HRESULT, P, QueryInterface)(I FAR * This, REFIID iid, LPVOID FAR * out) {                      \
    return l_qi(LOBJ(This), iid, out);                                                             \
  }                                                                                                \
  M(ULONG, P, AddRef)(I FAR * This) { return ++LOBJ(This)->ref; }                                  \
  M(ULONG, P, Release)(I FAR * This) { return l_release(LOBJ(This)); }                             \
  M(HRESULT, P, Send)(I FAR * This, DPNHANDLE h, BYTE FAR * data, DWORD size, DWORD flags) {       \
    (void)flags;                                                                                   \
    return l_send(LOBJ(This), h, data, size);                                                      \
  }                                                                                                \
  M(HRESULT, P, Close)(I FAR * This, DWORD flags) {                                                \
    (void)flags;                                                                                   \
    return l_close(LOBJ(This));                                                                    \
  }                                                                                                \
  M(HRESULT, P, GetConnectionSettings)                                                             \
  (I FAR * This, DPNHANDLE h, DPL_CONNECTION_SETTINGS FAR * s, LPDWORD size, DWORD flags) {        \
    (void)flags;                                                                                   \
    return l_get_settings(LOBJ(This), h, s, size);                                                 \
  }                                                                                                \
  M(HRESULT, P, SetConnectionSettings)                                                             \
  (I FAR * This, DPNHANDLE h, const DPL_CONNECTION_SETTINGS FAR *s, DWORD flags) {                 \
    (void)flags;                                                                                   \
    return l_set_settings(LOBJ(This), h, s);                                                       \
  }

LOBBY_COMMON(IDirectPlay8LobbyClient, lc)
LOBBY_COMMON(IDirectPlay8LobbiedApplication, la)

M(HRESULT, lc, Initialize)
(IDirectPlay8LobbyClient FAR *This, PVOID ctx, PFNDPNMESSAGEHANDLER h, DWORD flags) {
  (void)flags;
  return l_initialize(LOBJ(This), ctx, h);
}

/* Counts the lobbied applications of a program: running (initialized)
 * and waiting (available). */
static void count_apps(const GUID *g, DWORD *running, DWORD *waiting) {
  dpl_obj *a;
  *running = *waiting = 0;
  for (a = dpl_objects; a; a = a->next)
    if (a->kind == L_APP && a->initialized && a->has_guid && dp_guid_equal(&a->guid, g)) {
      (*running)++;
      if (a->available)
        (*waiting)++;
    }
}

/* EnumLocalPrograms: the DPL_APPLICATION_INFO structures, then their
 * names. */
M(HRESULT, lc, EnumLocalPrograms)
(IDirectPlay8LobbyClient FAR *This, GUID FAR *app, BYTE FAR *data, LPDWORD size, LPDWORD count,
 DWORD flags) {
  dpl_prog *p;
  DWORD n = 0, need = 0;
  (void)flags;
  if (!size || !count)
    return DPNERR_INVALIDPOINTER;
  if (!LOBJ(This)->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  for (p = dpl_progs; p; p = p->next)
    if (!app || dp_guid_equal(app, &p->guid)) {
      n++;
      need += (DWORD)sizeof(DPL_APPLICATION_INFO) + (dp8_wlen(p->name) + 1) * (DWORD)sizeof(WCHAR);
    }
  if (app && !n)
    return dp_leave(DPNERR_DOESNOTEXIST);
  if (!data || *size < need) {
    *size = need;
    *count = n;
    return dp_leave(DPNERR_BUFFERTOOSMALL);
  }
  {
    DPL_APPLICATION_INFO *info = (DPL_APPLICATION_INFO *)(void *)data;
    WCHAR *names = (WCHAR *)(void *)(info + n);
    DWORD i = 0;
    for (p = dpl_progs; p; p = p->next) {
      DWORD len;
      if (app && !dp_guid_equal(app, &p->guid))
        continue;
      memset(&info[i], 0, sizeof(info[i]));
      info[i].guidApplication = p->guid;
      info[i].pwszApplicationName = names;
      count_apps(&p->guid, &info[i].dwNumRunning, &info[i].dwNumWaiting);
      len = dp8_wlen(p->name) + 1;
      memcpy(names, p->name, len * sizeof(WCHAR));
      names += len;
      i++;
    }
  }
  *size = need;
  *count = n;
  return dp_leave(DPN_OK);
}

M(HRESULT, lc, ConnectApplication)
(IDirectPlay8LobbyClient FAR *This, DPL_CONNECT_INFO FAR *info, PVOID ctx, DPNHANDLE FAR *h,
 DWORD timeout, DWORD flags) {
  dpl_obj *o = LOBJ(This), *a;
  dpl_conn *c;
  dpl_prog *p;
  DPL_MESSAGE_CONNECT m;
  (void)timeout, (void)flags;
  if (!info || !h)
    return DPNERR_INVALIDPOINTER;
  if (info->dwSize != sizeof(*info) ||
      (info->pdplConnectionSettings && !settings_ok(info->pdplConnectionSettings)))
    return DPNERR_INVALIDPARAM;
  if (!o->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  for (a = dpl_objects; a; a = a->next)
    if (a->kind == L_APP && a->initialized && a->available &&
        dp_guid_equal(&a->guid, &info->guidApplication))
      break;
  if (!a || (info->dwFlags & DPLCONNECT_LAUNCHNEW)) {
    /* softgfx does not start programs. */
    for (p = dpl_progs; p; p = p->next)
      if (dp_guid_equal(&p->guid, &info->guidApplication))
        break;
    return dp_leave(p ? DPNERR_CANTLAUNCHAPPLICATION : DPNERR_INVALIDAPPLICATION);
  }
  c = (dpl_conn *)calloc(1, sizeof(*c));
  if (!c)
    return dp_leave(DPNERR_OUTOFMEMORY);
  if (!++dpl_next_handle)
    ++dpl_next_handle;
  c->handle = dpl_next_handle;
  c->side[L_CLIENT] = o;
  c->side[L_APP] = a;
  c->ctx[L_CLIENT] = ctx;
  c->settings = settings_new(info->pdplConnectionSettings);
  c->next = dpl_conns;
  dpl_conns = c;
  a->available = 0;
  m.dwSize = sizeof(m);
  m.hConnectId = c->handle;
  m.pdplConnectionSettings = c->settings;
  m.pvLobbyConnectData = info->pvLobbyConnectData;
  m.dwLobbyConnectDataSize = info->dwLobbyConnectDataSize;
  m.pvConnectionContext = NULL;
  notify(c, L_APP, DPL_MSGID_CONNECT, &m);
  c->ctx[L_APP] = m.pvConnectionContext;
  *h = c->handle;
  return dp_leave(DPN_OK);
}

/* Ends a connection from the side of o. */
static void end_one(dpl_conn *c, dpl_obj *o, void *arg) {
  (void)arg;
  conn_end(c, o->kind);
}

M(HRESULT, lc, ReleaseApplication)(IDirectPlay8LobbyClient FAR *This, DPNHANDLE h, DWORD flags) {
  (void)flags;
  if (!LOBJ(This)->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  return dp_leave(each_conn(LOBJ(This), h, end_one, NULL));
}

static const IDirectPlay8LobbyClientVtbl client_vtbl = {
    lc_QueryInterface,
    lc_AddRef,
    lc_Release,
    lc_Initialize,
    lc_EnumLocalPrograms,
    lc_ConnectApplication,
    lc_Send,
    lc_ReleaseApplication,
    lc_Close,
    lc_GetConnectionSettings,
    lc_SetConnectionSettings,
};

/* ---- IDirectPlay8LobbiedApplication ---- */

M(HRESULT, la, Initialize)
(IDirectPlay8LobbiedApplication FAR *This, PVOID ctx, PFNDPNMESSAGEHANDLER h, DPNHANDLE FAR *conn,
 DWORD flags) {
  HRESULT hr;
  (void)flags;
  hr = l_initialize(LOBJ(This), ctx, h);
  /* No lobby started this program. */
  if (SUCCEEDED(hr) && conn)
    *conn = 0;
  return hr;
}

M(HRESULT, la, RegisterProgram)
(IDirectPlay8LobbiedApplication FAR *This, PDPL_PROGRAM_DESC desc, DWORD flags) {
  dpl_obj *o = LOBJ(This);
  dpl_prog *p;
  WCHAR *name;
  (void)flags;
  if (!desc)
    return DPNERR_INVALIDPOINTER;
  if (desc->dwSize != sizeof(*desc) || !desc->pwszApplicationName || !desc->pwszExecutableFilename)
    return DPNERR_INVALIDPARAM;
  if (!o->initialized)
    return DPNERR_UNINITIALIZED;
  name = wdup(desc->pwszApplicationName);
  if (!name)
    return DPNERR_OUTOFMEMORY;
  dp_enter();
  for (p = dpl_progs; p; p = p->next)
    if (dp_guid_equal(&p->guid, &desc->guidApplication))
      break;
  if (!p) {
    p = (dpl_prog *)calloc(1, sizeof(*p));
    if (!p) {
      free(name);
      return dp_leave(DPNERR_OUTOFMEMORY);
    }
    p->guid = desc->guidApplication;
    p->next = dpl_progs;
    dpl_progs = p;
  }
  free(p->name);
  p->name = name;
  /* The program of this process is the last one that it registered. */
  o->guid = desc->guidApplication;
  o->has_guid = 1;
  return dp_leave(DPN_OK);
}

M(HRESULT, la, UnRegisterProgram)
(IDirectPlay8LobbiedApplication FAR *This, GUID FAR *app, DWORD flags) {
  dpl_prog **pp;
  (void)flags;
  if (!app)
    return DPNERR_INVALIDPOINTER;
  if (!LOBJ(This)->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  for (pp = &dpl_progs; *pp; pp = &(*pp)->next)
    if (dp_guid_equal(&(*pp)->guid, app)) {
      dpl_prog *p = *pp;
      *pp = p->next;
      free(p->name);
      free(p);
      return dp_leave(DPN_OK);
    }
  return dp_leave(DPNERR_DOESNOTEXIST);
}

M(HRESULT, la, SetAppAvailable)
(IDirectPlay8LobbiedApplication FAR *This, BOOL available, DWORD flags) {
  dpl_obj *o = LOBJ(This);
  if (!o->initialized)
    return DPNERR_UNINITIALIZED;
  if (!o->has_guid)
    return DPNERR_INVALIDAPPLICATION;
  dp_enter();
  o->available = available != 0;
  o->multiple = available && (flags & DPLAVAILABLE_ALLOWMULTIPLECONNECT);
  return dp_leave(DPN_OK);
}

/* Sends a status to the lobby client of a connection. */
static void status_one(dpl_conn *c, dpl_obj *o, void *arg) {
  DPL_MESSAGE_SESSION_STATUS m;
  (void)o;
  m.dwSize = sizeof(m);
  m.hSender = c->handle;
  m.dwStatus = *(const DWORD *)arg;
  m.pvConnectionContext = c->ctx[L_CLIENT];
  notify(c, L_CLIENT, DPL_MSGID_SESSION_STATUS, &m);
}

M(HRESULT, la, UpdateStatus)
(IDirectPlay8LobbiedApplication FAR *This, DPNHANDLE h, DWORD status, DWORD flags) {
  (void)flags;
  if (status < DPLSESSION_CONNECTED || status > DPLSESSION_HOSTMIGRATEDHERE)
    return DPNERR_INVALIDPARAM;
  if (!LOBJ(This)->initialized)
    return DPNERR_UNINITIALIZED;
  dp_enter();
  return dp_leave(each_conn(LOBJ(This), h, status_one, &status));
}

static const IDirectPlay8LobbiedApplicationVtbl app_vtbl = {
    la_QueryInterface,
    la_AddRef,
    la_Release,
    la_Initialize,
    la_RegisterProgram,
    la_UnRegisterProgram,
    la_Send,
    la_SetAppAvailable,
    la_UpdateStatus,
    la_Close,
    la_GetConnectionSettings,
    la_SetConnectionSettings,
};

/* ---- DirectPlay8LobbyCreate ---- */

HRESULT WINAPI DirectPlay8LobbyCreate(const GUID FAR *iid, LPVOID FAR *out, LPUNKNOWN outer) {
  dpl_obj *o;
  int kind;
  if (!iid || !out)
    return DPNERR_INVALIDPOINTER;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (dp_guid_equal(iid, &IID_IDirectPlay8LobbyClient))
    kind = L_CLIENT;
  else if (dp_guid_equal(iid, &IID_IDirectPlay8LobbiedApplication))
    kind = L_APP;
  else
    return DPNERR_NOINTERFACE;
  o = (dpl_obj *)calloc(1, sizeof(*o));
  if (!o)
    return DPNERR_OUTOFMEMORY;
  o->kind = kind;
  o->ref = 1;
  if (kind == L_CLIENT)
    o->iface.client.lpVtbl = (void *)&client_vtbl; /* const in some headers only */
  else
    o->iface.app.lpVtbl = (void *)&app_vtbl; /* const in some headers only */
  dp_enter();
  o->next = dpl_objects;
  dpl_objects = o;
  dp_leave(DPN_OK);
  *out = o;
  return DPN_OK;
}
