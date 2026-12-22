/* dplay.c - the DirectPlay object, its interfaces, the lock and the
 * helper functions.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dplay_int.h"

#include <time.h>
#if !defined(SGFX_WINDOWS) && !defined(__MSDOS__)
#include <sys/time.h>
#endif

dp_object *dp_objects;

const GUID dp_guid_null = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};
/* IUnknown. */
const GUID dp_iid_unknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives 1 when the two GUIDs are equal. */
int dp_guid_equal(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Gives a time in milliseconds. The memory back end gives processor
 * time, so DirectPlay reads the clock of the system itself. */
unsigned long dp_ticks(void) {
#if defined(SGFX_WINDOWS)
  return (unsigned long)GetTickCount();
#elif defined(__MSDOS__)
  return sgfx_plat_ticks();
#else
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (unsigned long)tv.tv_sec * 1000UL + (unsigned long)tv.tv_usec / 1000UL;
#endif
}

/* Waits about one millisecond, so that a wait loop does not use all
 * the processor time. */
void dp_sleep(void) {
#if defined(_WIN32)
  Sleep(1);
#elif defined(SGFX_WINDOWS)
  Yield();
#elif defined(__MSDOS__)
  /* DOS has no other tasks. */
#else
  struct timespec ts;
  ts.tv_sec = 0;
  ts.tv_nsec = 1000000L;
  nanosleep(&ts, NULL);
#endif
}

/* Gives a random 32-bit value (xorshift). The seed comes from the
 * clocks. */
DWORD dp_random(void) {
  static DWORD s;
  if (!s) {
    s = (DWORD)dp_ticks() * 2654435761UL ^ (DWORD)time(NULL) ^ 0x9E3779B9UL;
    if (!s)
      s = 1;
  }
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}

/* The writer and the reader. All the values are little endian. */

/* Makes space for n more bytes. Gives 0 when memory is short. */
static int wr_room(dp_wr *w, DWORD n) {
  DWORD need = w->len + n, cap;
  unsigned char *p;
  if (w->err)
    return 0;
  if (need <= w->cap)
    return 1;
  cap = w->cap ? w->cap : 64;
  while (cap < need)
    cap *= 2;
  if (cap > (DWORD)((size_t)-1 - 16) || need > DP_MAX_MSG + 4096) {
    w->err = 1;
    return 0;
  }
  p = (unsigned char *)realloc(w->p, (size_t)cap);
  if (!p) {
    w->err = 1;
    return 0;
  }
  w->p = p;
  w->cap = cap;
  return 1;
}

/* Writes one byte. */
void dp_put8(dp_wr *w, unsigned v) {
  if (wr_room(w, 1))
    w->p[w->len++] = (unsigned char)v;
}

/* Writes a 16-bit value. */
void dp_put16(dp_wr *w, unsigned v) {
  dp_put8(w, v & 0xFF);
  dp_put8(w, (v >> 8) & 0xFF);
}

/* Writes a 32-bit value. */
void dp_put32(dp_wr *w, DWORD v) {
  dp_put16(w, (unsigned)(v & 0xFFFF));
  dp_put16(w, (unsigned)(v >> 16));
}

/* Writes bytes. */
void dp_putbytes(dp_wr *w, const void *p, DWORD n) {
  if (n && wr_room(w, n)) {
    memcpy(w->p + w->len, p, (size_t)n);
    w->len += n;
  }
}

/* Writes a GUID. */
void dp_putguid(dp_wr *w, const GUID *g) {
  int i;
  dp_put32(w, g->Data1);
  dp_put16(w, g->Data2);
  dp_put16(w, g->Data3);
  for (i = 0; i < 8; i++)
    dp_put8(w, g->Data4[i]);
}

/* Writes a string: its length (0xFFFF for NULL), its bytes and a 0. */
void dp_putstr(dp_wr *w, const char *s) {
  size_t n;
  if (!s) {
    dp_put16(w, 0xFFFF);
    return;
  }
  n = strlen(s);
  if (n > 4096)
    n = 4096;
  dp_put16(w, (unsigned)n);
  dp_putbytes(w, s, (DWORD)n);
  dp_put8(w, 0);
}

/* Writes a block of bytes with its size. */
void dp_putblob(dp_wr *w, const void *p, DWORD n) {
  dp_put32(w, n);
  dp_putbytes(w, p, n);
}

/* Releases the memory of a writer. */
void dp_wr_free(dp_wr *w) {
  free(w->p);
  w->p = NULL;
  w->len = w->cap = 0;
  w->err = 0;
}

/* Reads one byte (0 after the end). */
unsigned dp_get8(dp_rd *r) {
  if (r->pos >= r->len) {
    r->err = 1;
    return 0;
  }
  return r->p[r->pos++];
}

/* Reads a 16-bit value. */
unsigned dp_get16(dp_rd *r) {
  unsigned lo = dp_get8(r);
  return lo | (dp_get8(r) << 8);
}

/* Reads a 32-bit value. */
DWORD dp_get32(dp_rd *r) {
  DWORD lo = dp_get16(r);
  return lo | ((DWORD)dp_get16(r) << 16);
}

/* Reads a GUID. */
void dp_getguid(dp_rd *r, GUID *g) {
  int i;
  g->Data1 = dp_get32(r);
  g->Data2 = (WORD)dp_get16(r);
  g->Data3 = (WORD)dp_get16(r);
  for (i = 0; i < 8; i++)
    g->Data4[i] = (BYTE)dp_get8(r);
}

/* Reads a string of dp_putstr. */
const char *dp_getstr(dp_rd *r) {
  unsigned n = dp_get16(r);
  const char *s;
  if (n == 0xFFFF || r->err)
    return NULL;
  if (r->len - r->pos < (DWORD)n + 1 || r->p[r->pos + n] != 0) {
    r->err = 1;
    r->pos = r->len;
    return NULL;
  }
  s = (const char *)r->p + r->pos;
  r->pos += (DWORD)n + 1;
  return s;
}

/* Reads a block of dp_putblob. */
const unsigned char *dp_getblob(dp_rd *r, DWORD *n) {
  DWORD len = dp_get32(r);
  const unsigned char *p;
  *n = 0;
  if (r->err)
    return NULL;
  if (r->len - r->pos < len) {
    r->err = 1;
    r->pos = r->len;
    return NULL;
  }
  p = r->p + r->pos;
  r->pos += len;
  *n = len;
  return len ? p : NULL;
}

/* Strings. Inside softgfx, strings are 8-bit. A Unicode string of the
 * caller becomes 8-bit: a character above 255 becomes '?'. */

/* Gives a copy of s, or NULL. */
char *dp_strdup(const char *s) {
  char *d;
  size_t n;
  if (!s)
    return NULL;
  n = strlen(s) + 1;
  d = (char *)malloc(n);
  if (d)
    memcpy(d, s, n);
  return d;
}

/* Gives a copy of a string of the caller (ANSI, or Unicode when wide). */
char *dp_strin(const void *s, int wide) {
  const WCHAR *ws = (const WCHAR *)s;
  size_t n = 0, i;
  char *d;
  if (!s)
    return NULL;
  if (!wide)
    return dp_strdup((const char *)s);
  while (ws[n])
    n++;
  d = (char *)malloc(n + 1);
  if (!d)
    return NULL;
  for (i = 0; i < n; i++)
    d[i] = (char)(ws[i] < 256 ? ws[i] : '?');
  d[n] = 0;
  return d;
}

/* Gives the bytes of s in the form of the caller, with the 0. */
DWORD dp_strsize(const char *s, int wide) {
  if (!s)
    return 0;
  return (DWORD)(strlen(s) + 1) * (wide ? (DWORD)sizeof(WCHAR) : 1);
}

/* Writes s in the form of the caller at p. Gives the next byte. */
unsigned char *dp_strout(unsigned char *p, const char *s, int wide) {
  size_t i, n;
  if (!s)
    return p;
  n = strlen(s) + 1;
  if (!wide) {
    memcpy(p, s, n);
    return p + n;
  }
  for (i = 0; i < n; i++) {
    WCHAR c = (WCHAR)(unsigned char)s[i];
    memcpy(p + i * sizeof(WCHAR), &c, sizeof(WCHAR));
  }
  return p + n * sizeof(WCHAR);
}

/* Releases the strings of a session description. */
void dp_desc_free(dp_desc *d) {
  free(d->name);
  free(d->password);
  free(d->appdata);
  d->name = d->password = NULL;
  d->appdata = NULL;
  d->appsize = 0;
}

/* Copies a session description of the caller (the strings too). */
void dp_desc_in(dp_desc *d, const DPSESSIONDESC2 *sd, int wide) {
  int i;
  d->flags = sd->dwFlags;
  d->instance = sd->guidInstance;
  d->application = sd->guidApplication;
  d->max_players = sd->dwMaxPlayers;
  for (i = 0; i < 4; i++)
    d->user[i] = (&sd->dwUser1)[i];
  d->name = dp_strin(sd->SGFX_U1 lpszSessionNameA, wide);
  d->password = dp_strin(sd->SGFX_U2 lpszPasswordA, wide);
  d->appdata = NULL;
  d->appsize = 0;
  if (d->password && !d->password[0]) {
    free(d->password);
    d->password = NULL;
  }
}

/* Copies a dp_desc with strings of its own. */
void dp_desc_copy(dp_desc *to, const dp_desc *from) {
  *to = *from;
  to->name = dp_strdup(from->name);
  to->password = dp_strdup(from->password);
  to->appdata = NULL;
  to->appsize = 0;
  if (from->appsize) {
    to->appdata = (unsigned char *)malloc(from->appsize);
    if (to->appdata) {
      memcpy(to->appdata, from->appdata, from->appsize);
      to->appsize = from->appsize;
    }
  }
}

/* Gives the bytes of a DPSESSIONDESC2 with its strings. */
DWORD dp_desc_size(const dp_desc *d, int password, int wide) {
  return (DWORD)sizeof(DPSESSIONDESC2) + dp_strsize(d->name, wide) +
         (password ? dp_strsize(d->password, wide) : 0);
}

/* Writes a DPSESSIONDESC2 at out and its strings after it. */
void dp_desc_out(const dp_desc *d, DWORD current, int password, int wide, DPSESSIONDESC2 *out) {
  unsigned char *p = (unsigned char *)(out + 1);
  int i;
  memset(out, 0, sizeof(*out));
  out->dwSize = sizeof(*out);
  out->dwFlags = d->flags;
  out->guidInstance = d->instance;
  out->guidApplication = d->application;
  out->dwMaxPlayers = d->max_players;
  out->dwCurrentPlayers = current;
  for (i = 0; i < 4; i++)
    (&out->dwUser1)[i] = d->user[i];
  if (d->name) {
    out->SGFX_U1 lpszSessionNameA = (LPSTR)p;
    p = dp_strout(p, d->name, wide);
  }
  if (password && d->password) {
    out->SGFX_U2 lpszPasswordA = (LPSTR)p;
    p = dp_strout(p, d->password, wide);
  }
}

/* Writes a session description for the network. */
void dp_desc_put(dp_wr *w, const dp_desc *d) {
  int i;
  dp_put32(w, d->flags);
  dp_putguid(w, &d->instance);
  dp_putguid(w, &d->application);
  dp_put32(w, d->max_players);
  for (i = 0; i < 4; i++)
    dp_put32(w, d->user[i]);
  dp_putstr(w, d->name);
  dp_putstr(w, d->password);
  dp_putblob(w, d->appdata, d->appsize);
}

/* Reads a session description of dp_desc_put. The strings point into
 * the data. */
void dp_desc_get(dp_rd *r, dp_desc *d) {
  int i;
  d->flags = dp_get32(r);
  dp_getguid(r, &d->instance);
  dp_getguid(r, &d->application);
  d->max_players = dp_get32(r);
  for (i = 0; i < 4; i++)
    d->user[i] = dp_get32(r);
  d->name = (char *)dp_getstr(r);
  d->password = (char *)dp_getstr(r);
  d->appdata = (unsigned char *)dp_getblob(r, &d->appsize);
  if (!d->appsize)
    d->appdata = NULL;
}

/* The lock. */

#if defined(_WIN32)
/* On Win32, a thread receives the datagrams and signals the events
 * while the program waits in Win32 functions. The critical section
 * protects the state. */
static CRITICAL_SECTION dp_lock;
static int dp_lock_init, dp_thread_on;

/* The network thread. It stops when no DirectPlay object is left. */
static DWORD WINAPI dp_thread(LPVOID arg) {
  (void)arg;
  for (;;) {
    EnterCriticalSection(&dp_lock);
    if (!dp_objects) {
      dp_thread_on = 0;
      LeaveCriticalSection(&dp_lock);
      return 0;
    }
    dp_pump_all();
    LeaveCriticalSection(&dp_lock);
    Sleep(5);
  }
}
#endif

static int dp_in_pump;
void (*dp_after_pump)(void);

/* Receives and sends for all the objects. */
void dp_pump_all(void) {
  dp_object *dp;
  if (dp_in_pump)
    return;
  dp_in_pump = 1;
  for (dp = dp_objects; dp; dp = dp->next)
    dp_pump(dp);
  dp_in_pump = 0;
  if (dp_after_pump)
    dp_after_pump();
}

/* Locks the state and receives the waiting datagrams. */
void dp_enter(void) {
#if defined(_WIN32)
  if (!dp_lock_init) {
    InitializeCriticalSection(&dp_lock);
    dp_lock_init = 1;
  }
  EnterCriticalSection(&dp_lock);
#endif
  dp_pump_all();
}

/* Unlocks the state and gives hr. */
HRESULT dp_leave(HRESULT hr) {
#if defined(_WIN32)
  LeaveCriticalSection(&dp_lock);
#endif
  return hr;
}

/* The idle function of softgfx: receives the datagrams while the
 * program waits in softgfx. */
static void dp_idle(void) {
  dp_enter();
  dp_leave(DP_OK);
}

/* Gives the object of an interface pointer. */
static dp_object *dp_of(void *iface) {
  return ((dp_if *)iface)->dp;
}

/* Gives 1 for a Unicode interface. */
static int dp_wide_of(void *iface) {
  return ((dp_if *)iface)->wide;
}

/* Destroys an object. */
void dp_object_free(dp_object *dp) {
  dp_object **pp;
  dp_close(dp);
  dp_sp_close(dp);
  dp_found_free(dp);
  dp_list_free(dp);
  free(dp->v1_sessions);
  free(dp->enum_password);
  dp_wr_free(&dp->join_data);
  dp_wr_free(&dp->join_reply);
  dp_wr_free(&dp->enum_data);
  for (pp = &dp_objects; *pp; pp = &(*pp)->next)
    if (*pp == dp) {
      *pp = dp->next;
      break;
    }
  if (!dp_objects)
    sgfx_idle_remove(dp_idle);
  free(dp);
}

/* The interface IDs of the ANSI and of the Unicode interfaces. */
static int dp_iid_ansi(REFIID riid) {
  return dp_guid_equal(riid, &IID_IDirectPlay2A) || dp_guid_equal(riid, &IID_IDirectPlay3A) ||
         dp_guid_equal(riid, &IID_IDirectPlay4A);
}

/* Gives 1 for the IDs of the Unicode interfaces. */
static int dp_iid_wide(REFIID riid) {
  return dp_guid_equal(riid, &IID_IDirectPlay2) || dp_guid_equal(riid, &IID_IDirectPlay3) ||
         dp_guid_equal(riid, &IID_IDirectPlay4);
}

/* QueryInterface of all the interfaces. */
static HRESULT dp_query(dp_object *dp, REFIID riid, LPVOID FAR *out) {
  if (!out)
    return DPERR_INVALIDPARAMS;
  *out = NULL;
  if (dp_guid_equal(riid, &dp_iid_unknown) || dp_guid_equal(riid, &IID_IDirectPlay))
    *out = &dp->i1;
  else if (dp_iid_ansi(riid))
    *out = &dp->ia;
  else if (dp_iid_wide(riid))
    *out = &dp->iw;
  else
    return E_NOINTERFACE;
  dp->ref++;
  return DP_OK;
}

/* Releases one reference. */
static ULONG dp_release(dp_object *dp) {
  ULONG r;
  dp_enter();
  r = --dp->ref;
  if (!r)
    dp_object_free(dp);
  dp_leave(DP_OK);
  return r;
}

/* The methods of IDirectPlay (DirectPlay 1). */

/* IDirectPlay::QueryInterface. */
static HRESULT STDMETHODCALLTYPE dp1_QueryInterface(IDirectPlay *This, REFIID riid,
                                                    LPVOID FAR *out) {
  dp_object *dp = ((dp_if1 *)This)->dp;
  dp_enter();
  return dp_leave(dp_query(dp, riid, out));
}

/* IDirectPlay::AddRef. */
static ULONG STDMETHODCALLTYPE dp1_AddRef(IDirectPlay *This) {
  dp_object *dp = ((dp_if1 *)This)->dp;
  ULONG r;
  dp_enter();
  r = ++dp->ref;
  dp_leave(DP_OK);
  return r;
}

/* IDirectPlay::Release. */
static ULONG STDMETHODCALLTYPE dp1_Release(IDirectPlay *This) {
  return dp_release(((dp_if1 *)This)->dp);
}

/* The methods of IDirectPlay below call the methods of the ANSI
 * interface. */

/* Gives the ANSI interface of the object of an IDirectPlay pointer. */
static IDirectPlay4 *dp1_ansi(IDirectPlay *This) {
  return &((dp_if1 *)This)->dp->ia.iface;
}

/* Gives the dwSession of an instance GUID. It adds the GUID to the list
 * of the object when it is new. Gives 0 when memory is short. */
static DWORD dp1_session_id(dp_object *dp, const GUID *instance) {
  GUID *grown;
  DWORD i;
  for (i = 0; i < dp->v1_n; i++)
    if (dp_guid_equal(&dp->v1_sessions[i], instance))
      return i + 1;
  grown = (GUID *)realloc(dp->v1_sessions, sizeof(GUID) * (size_t)(dp->v1_n + 1));
  if (!grown)
    return 0;
  dp->v1_sessions = grown;
  grown[dp->v1_n++] = *instance;
  return dp->v1_n;
}

/* Gives the instance GUID of a dwSession, or NULL. */
static GUID *dp1_session_guid(dp_object *dp, DWORD id) {
  return id && id <= dp->v1_n ? &dp->v1_sessions[id - 1] : NULL;
}

/* Copies the string s to a field of n bytes, cut and with a 0. */
static void dp1_strfield(char *out, const char *s, size_t n) {
  size_t i = 0;
  if (s)
    for (; i + 1 < n && s[i]; i++)
      out[i] = s[i];
  memset(out + i, 0, n - i);
}

/* Fills a DPNAME with the friendly (short) name and the formal (long)
 * name of DirectPlay 1. */
static void dp1_name(DPNAME *n, LPSTR friendly, LPSTR formal) {
  memset(n, 0, sizeof(*n));
  n->dwSize = sizeof(*n);
  n->SGFX_U1 lpszShortNameA = friendly;
  n->SGFX_U2 lpszLongNameA = formal;
}

/* IDirectPlay::AddPlayerToGroup. */
static HRESULT STDMETHODCALLTYPE dp1_AddPlayerToGroup(IDirectPlay *This, DPID group, DPID player) {
  IDirectPlay4 *a = dp1_ansi(This);
  return a->lpVtbl->AddPlayerToGroup(a, group, player);
}

/* IDirectPlay::Close. */
static HRESULT STDMETHODCALLTYPE dp1_Close(IDirectPlay *This) {
  IDirectPlay4 *a = dp1_ansi(This);
  return a->lpVtbl->Close(a);
}

/* IDirectPlay::CreatePlayer. event points to the event of the player
 * (it can be NULL). */
static HRESULT STDMETHODCALLTYPE dp1_CreatePlayer(IDirectPlay *This, LPDPID id, LPSTR friendly,
                                                  LPSTR formal, HANDLE FAR *event) {
  IDirectPlay4 *a = dp1_ansi(This);
  DPNAME n;
  dp1_name(&n, friendly, formal);
  return a->lpVtbl->CreatePlayer(a, id, &n, event ? *event : 0, NULL, 0, 0);
}

/* IDirectPlay::CreateGroup. */
static HRESULT STDMETHODCALLTYPE dp1_CreateGroup(IDirectPlay *This, LPDPID id, LPSTR friendly,
                                                 LPSTR formal) {
  IDirectPlay4 *a = dp1_ansi(This);
  DPNAME n;
  dp1_name(&n, friendly, formal);
  return a->lpVtbl->CreateGroup(a, id, &n, NULL, 0, 0);
}

/* IDirectPlay::DeletePlayerFromGroup. */
static HRESULT STDMETHODCALLTYPE dp1_DeletePlayerFromGroup(IDirectPlay *This, DPID group,
                                                           DPID player) {
  IDirectPlay4 *a = dp1_ansi(This);
  return a->lpVtbl->DeletePlayerFromGroup(a, group, player);
}

/* IDirectPlay::DestroyPlayer. */
static HRESULT STDMETHODCALLTYPE dp1_DestroyPlayer(IDirectPlay *This, DPID id) {
  IDirectPlay4 *a = dp1_ansi(This);
  return a->lpVtbl->DestroyPlayer(a, id);
}

/* IDirectPlay::DestroyGroup. */
static HRESULT STDMETHODCALLTYPE dp1_DestroyGroup(IDirectPlay *This, DPID id) {
  IDirectPlay4 *a = dp1_ansi(This);
  return a->lpVtbl->DestroyGroup(a, id);
}

/* IDirectPlay::EnableNewPlayers: the host sets or clears
 * DPSESSION_NEWPLAYERSDISABLED in the session description. */
static HRESULT STDMETHODCALLTYPE dp1_EnableNewPlayers(IDirectPlay *This, BOOL enable) {
  IDirectPlay4 *a = dp1_ansi(This);
  DPSESSIONDESC2 *sd;
  DWORD size = 0;
  HRESULT hr = a->lpVtbl->GetSessionDesc(a, NULL, &size);
  if (hr != DPERR_BUFFERTOOSMALL)
    return hr;
  sd = (DPSESSIONDESC2 *)malloc((size_t)size);
  if (!sd)
    return DPERR_OUTOFMEMORY;
  hr = a->lpVtbl->GetSessionDesc(a, sd, &size);
  if (SUCCEEDED(hr)) {
    if (enable)
      sd->dwFlags &= ~(DWORD)DPSESSION_NEWPLAYERSDISABLED;
    else
      sd->dwFlags |= DPSESSION_NEWPLAYERSDISABLED;
    hr = a->lpVtbl->SetSessionDesc(a, sd, 0);
  }
  free(sd);
  return hr;
}

/* The callback of DirectPlay 1 for the enumerations of players. */
typedef struct dp1_enum_ctx {
  LPDPENUMPLAYERSCALLBACK cb;
  LPVOID ctx;
} dp1_enum_ctx;

/* Calls the callback of DirectPlay 1 for one player or group. */
static BOOL FAR PASCAL dp1_enum_one(DPID id, DWORD type, LPCDPNAME name, DWORD flags,
                                    LPVOID ctx) {
  dp1_enum_ctx *e = (dp1_enum_ctx *)ctx;
  (void)type;
  return e->cb(id, name ? name->SGFX_U1 lpszShortNameA : NULL, name ? name->SGFX_U2 lpszLongNameA : NULL, flags,
               e->ctx);
}

/* EnumGroupPlayers, EnumGroups and EnumPlayers of DirectPlay 1. what is
 * 2, 1 or 0. For EnumGroups and EnumPlayers, the first argument is the
 * dwSession of a session of EnumSessions, used with
 * DPENUMPLAYERS_SESSION or DPENUMPLAYERS_PREVIOUS. */
static HRESULT dp1_enum(IDirectPlay *This, int what, DWORD arg, LPVOID cb, LPVOID ctx,
                        DWORD flags) {
  dp_object *dp = ((dp_if1 *)This)->dp;
  IDirectPlay4 *a = dp1_ansi(This);
  dp1_enum_ctx e;
  GUID *inst = NULL;
  if (!cb)
    return DPERR_INVALIDPARAMS;
  e.cb = (LPDPENUMPLAYERSCALLBACK)cb;
  e.ctx = ctx;
  if (flags & (DPENUMPLAYERS_SESSION | DPENUMPLAYERS_PREVIOUS)) {
    flags = (flags & ~(DWORD)DPENUMPLAYERS_PREVIOUS) | DPENUMPLAYERS_SESSION;
    if (what != 2) {
      inst = dp1_session_guid(dp, arg);
      if (!inst)
        return DPERR_INVALIDPARAMS;
    }
  }
  switch (what) {
  case 0:
    return a->lpVtbl->EnumPlayers(a, inst, dp1_enum_one, &e, flags);
  case 1:
    return a->lpVtbl->EnumGroups(a, inst, dp1_enum_one, &e, flags);
  default:
    return a->lpVtbl->EnumGroupPlayers(a, (DPID)arg, inst, dp1_enum_one, &e, flags);
  }
}

/* IDirectPlay::EnumGroupPlayers. */
static HRESULT STDMETHODCALLTYPE dp1_EnumGroupPlayers(IDirectPlay *This, DPID group, LPVOID cb,
                                                      LPVOID ctx, DWORD flags) {
  return dp1_enum(This, 2, group, cb, ctx, flags);
}

/* IDirectPlay::EnumGroups. */
static HRESULT STDMETHODCALLTYPE dp1_EnumGroups(IDirectPlay *This, DWORD session, LPVOID cb,
                                                LPVOID ctx, DWORD flags) {
  return dp1_enum(This, 1, session, cb, ctx, flags);
}

/* IDirectPlay::EnumPlayers. */
static HRESULT STDMETHODCALLTYPE dp1_EnumPlayers(IDirectPlay *This, DWORD session, LPVOID cb,
                                                 LPVOID ctx, DWORD flags) {
  return dp1_enum(This, 0, session, cb, ctx, flags);
}

/* The callback of DirectPlay 1 for EnumSessions. */
typedef struct dp1_sess_ctx {
  dp_object *dp;
  LPDPENUMSESSIONSCALLBACK cb;
  LPVOID ctx;
} dp1_sess_ctx;

/* Calls the callback of DirectPlay 1 with a DPSESSIONDESC. */
static BOOL FAR PASCAL dp1_sess_one(LPCDPSESSIONDESC2 sd, LPDWORD timeout, DWORD flags,
                                    LPVOID ctx) {
  dp1_sess_ctx *e = (dp1_sess_ctx *)ctx;
  DPSESSIONDESC d;
  if (!sd)
    return e->cb(NULL, e->ctx, timeout, flags);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.guidSession = sd->guidApplication;
  d.dwSession = dp1_session_id(e->dp, &sd->guidInstance);
  d.dwMaxPlayers = sd->dwMaxPlayers;
  d.dwCurrentPlayers = sd->dwCurrentPlayers;
  d.dwFlags = sd->dwFlags;
  dp1_strfield(d.szSessionName, sd->SGFX_U1 lpszSessionNameA, sizeof(d.szSessionName));
  d.dwUser1 = sd->dwUser1;
  d.dwUser2 = sd->dwUser2;
  d.dwUser3 = sd->dwUser3;
  d.dwUser4 = sd->dwUser4;
  return e->cb(&d, e->ctx, timeout, flags);
}

/* IDirectPlay::EnumSessions. desc gives the application GUID
 * (guidSession) and the password. */
static HRESULT STDMETHODCALLTYPE dp1_EnumSessions(IDirectPlay *This, LPVOID desc, DWORD timeout,
                                                  LPVOID cb, LPVOID ctx, DWORD flags) {
  IDirectPlay4 *a = dp1_ansi(This);
  LPDPSESSIONDESC d = (LPDPSESSIONDESC)desc;
  DPSESSIONDESC2 sd;
  dp1_sess_ctx e;
  char pw[DPPASSWORDLEN + 1];
  if (!d || d->dwSize != sizeof(DPSESSIONDESC) || !cb)
    return DPERR_INVALIDPARAMS;
  memset(&sd, 0, sizeof(sd));
  sd.dwSize = sizeof(sd);
  sd.guidApplication = d->guidSession;
  memcpy(pw, d->szPassword, DPPASSWORDLEN);
  pw[DPPASSWORDLEN] = 0;
  sd.SGFX_U2 lpszPasswordA = pw[0] ? pw : NULL;
  e.dp = ((dp_if1 *)This)->dp;
  e.cb = (LPDPENUMSESSIONSCALLBACK)cb;
  e.ctx = ctx;
  /* PREVIOUS is the list of the last enumeration: a time of 1 ms only
   * reports the sessions that are known. */
  flags &= ~(DWORD)DPENUMSESSIONS_PREVIOUS;
  if (pw[0])
    flags |= DPENUMSESSIONS_PASSWORDREQUIRED;
  return a->lpVtbl->EnumSessions(a, &sd, timeout, dp1_sess_one, &e, flags);
}

/* IDirectPlay::GetCaps. A DPCAPS of DirectPlay 1 can be shorter. */
static HRESULT dp1_caps(IDirectPlay *This, DPID player, LPDPCAPS caps) {
  IDirectPlay4 *a = dp1_ansi(This);
  DPCAPS c;
  HRESULT hr;
  if (!caps || caps->dwSize < 7 * sizeof(DWORD) || caps->dwSize > sizeof(DPCAPS))
    return DPERR_INVALIDPARAMS;
  memset(&c, 0, sizeof(c));
  c.dwSize = sizeof(c);
  hr = player ? a->lpVtbl->GetPlayerCaps(a, player, &c, 0) : a->lpVtbl->GetCaps(a, &c, 0);
  if (SUCCEEDED(hr)) {
    DWORD n = caps->dwSize;
    memcpy(caps, &c, (size_t)n);
    caps->dwSize = n;
  }
  return hr;
}

/* IDirectPlay::GetCaps. */
static HRESULT STDMETHODCALLTYPE dp1_GetCaps(IDirectPlay *This, LPDPCAPS caps) {
  return dp1_caps(This, 0, caps);
}

/* IDirectPlay::GetMessageCount. */
static HRESULT STDMETHODCALLTYPE dp1_GetMessageCount(IDirectPlay *This, DPID player,
                                                     LPDWORD count) {
  IDirectPlay4 *a = dp1_ansi(This);
  return a->lpVtbl->GetMessageCount(a, player, count);
}

/* IDirectPlay::GetPlayerCaps. */
static HRESULT STDMETHODCALLTYPE dp1_GetPlayerCaps(IDirectPlay *This, DPID player, LPDPCAPS caps) {
  if (!player)
    return DPERR_INVALIDPLAYER;
  return dp1_caps(This, player, caps);
}

/* Copies a name to a buffer of DirectPlay 1. *len is the size of the
 * buffer, and then the size of the name with its 0. Gives 1 when the
 * buffer is too small. */
static int dp1_copy_name(const char *s, LPSTR out, LPDWORD len) {
  DWORD need = (DWORD)(s ? strlen(s) : 0) + 1;
  int small = !out || *len < need;
  if (!small) {
    if (s)
      memcpy(out, s, (size_t)need);
    else
      out[0] = 0;
  }
  *len = need;
  return small;
}

/* IDirectPlay::GetPlayerName. */
static HRESULT STDMETHODCALLTYPE dp1_GetPlayerName(IDirectPlay *This, DPID player, LPSTR friendly,
                                                   LPDWORD flen, LPSTR formal, LPDWORD forlen) {
  IDirectPlay4 *a = dp1_ansi(This);
  DPNAME *n;
  DWORD size = 0;
  HRESULT hr;
  int small;
  if (!flen || !forlen)
    return DPERR_INVALIDPARAMS;
  hr = a->lpVtbl->GetPlayerName(a, player, NULL, &size);
  if (hr != DPERR_BUFFERTOOSMALL)
    return hr;
  n = (DPNAME *)malloc((size_t)size);
  if (!n)
    return DPERR_OUTOFMEMORY;
  hr = a->lpVtbl->GetPlayerName(a, player, n, &size);
  if (SUCCEEDED(hr)) {
    small = dp1_copy_name(n->SGFX_U1 lpszShortNameA, friendly, flen);
    small |= dp1_copy_name(n->SGFX_U2 lpszLongNameA, formal, forlen);
    if (small)
      hr = DPERR_BUFFERTOOSMALL;
  }
  free(n);
  return hr;
}

/* IDirectPlay::Initialize. */
static HRESULT STDMETHODCALLTYPE dp1_Initialize(IDirectPlay *This, LPGUID a) {
  (void)This, (void)a;
  return DPERR_ALREADYINITIALIZED;
}

/* IDirectPlay::Open. DPOPEN_OPENSESSION joins the session dwSession of
 * EnumSessions. DPOPEN_CREATESESSION makes a session for the
 * application guidSession. */
static HRESULT STDMETHODCALLTYPE dp1_Open(IDirectPlay *This, LPVOID desc) {
  dp_object *dp = ((dp_if1 *)This)->dp;
  IDirectPlay4 *a = dp1_ansi(This);
  LPDPSESSIONDESC d = (LPDPSESSIONDESC)desc;
  DPSESSIONDESC2 sd;
  char name[DPSESSIONNAMELEN + 1], pw[DPPASSWORDLEN + 1];
  DWORD mode;
  if (!d || d->dwSize != sizeof(DPSESSIONDESC))
    return DPERR_INVALIDPARAMS;
  mode = d->dwFlags & (DPOPEN_OPENSESSION | DPOPEN_CREATESESSION);
  if (mode != DPOPEN_OPENSESSION && mode != DPOPEN_CREATESESSION)
    return DPERR_INVALIDFLAGS;
  memcpy(name, d->szSessionName, DPSESSIONNAMELEN);
  name[DPSESSIONNAMELEN] = 0;
  memcpy(pw, d->szPassword, DPPASSWORDLEN);
  pw[DPPASSWORDLEN] = 0;
  memset(&sd, 0, sizeof(sd));
  sd.dwSize = sizeof(sd);
  sd.guidApplication = d->guidSession;
  sd.SGFX_U2 lpszPasswordA = pw[0] ? pw : NULL;
  if (mode == DPOPEN_OPENSESSION) {
    GUID *inst = dp1_session_guid(dp, d->dwSession);
    if (!inst)
      return DPERR_INVALIDPARAMS;
    sd.guidInstance = *inst;
    return a->lpVtbl->Open(a, &sd, DPOPEN_JOIN);
  }
  sd.dwMaxPlayers = d->dwMaxPlayers;
  sd.SGFX_U1 lpszSessionNameA = name;
  sd.dwUser1 = d->dwUser1;
  sd.dwUser2 = d->dwUser2;
  sd.dwUser3 = d->dwUser3;
  sd.dwUser4 = d->dwUser4;
  return a->lpVtbl->Open(a, &sd, DPOPEN_CREATE);
}

/* IDirectPlay::Receive. */
static HRESULT STDMETHODCALLTYPE dp1_Receive(IDirectPlay *This, LPDPID from, LPDPID to,
                                             DWORD flags, LPVOID data, LPDWORD size) {
  dp_enter();
  return dp_leave(dpm_receive1(((dp_if1 *)This)->dp, from, to, flags, data, size));
}

/* IDirectPlay::SaveSession: the original does not implement it too. */
static HRESULT STDMETHODCALLTYPE dp1_SaveSession(IDirectPlay *This, LPSTR a) {
  (void)This, (void)a;
  return DPERR_UNSUPPORTED;
}

/* IDirectPlay::Send. */
static HRESULT STDMETHODCALLTYPE dp1_Send(IDirectPlay *This, DPID from, DPID to, DWORD flags,
                                          LPVOID data, DWORD size) {
  IDirectPlay4 *a = dp1_ansi(This);
  return a->lpVtbl->Send(a, from, to, flags, data, size);
}

/* IDirectPlay::SetPlayerName. */
static HRESULT STDMETHODCALLTYPE dp1_SetPlayerName(IDirectPlay *This, DPID player, LPSTR friendly,
                                                   LPSTR formal) {
  IDirectPlay4 *a = dp1_ansi(This);
  DPNAME n;
  dp1_name(&n, friendly, formal);
  return a->lpVtbl->SetPlayerName(a, player, &n, DPSET_REMOTE);
}

const IDirectPlayVtbl dp_vtbl1 = {
    dp1_QueryInterface,  dp1_AddRef,          dp1_Release,          dp1_AddPlayerToGroup,
    dp1_Close,           dp1_CreatePlayer,    dp1_CreateGroup,      dp1_DeletePlayerFromGroup,
    dp1_DestroyPlayer,   dp1_DestroyGroup,    dp1_EnableNewPlayers, dp1_EnumGroupPlayers,
    dp1_EnumGroups,      dp1_EnumPlayers,     dp1_EnumSessions,     dp1_GetCaps,
    dp1_GetMessageCount, dp1_GetPlayerCaps,   dp1_GetPlayerName,    dp1_Initialize,
    dp1_Open,            dp1_Receive,         dp1_SaveSession,      dp1_Send,
    dp1_SetPlayerName};

/* The methods of IDirectPlay2, IDirectPlay3 and IDirectPlay4. */

/* QueryInterface. */
static HRESULT STDMETHODCALLTYPE dp_QueryInterface(IDirectPlay4 *This, REFIID riid,
                                                   LPVOID FAR *out) {
  dp_enter();
  return dp_leave(dp_query(dp_of(This), riid, out));
}

/* AddRef. */
static ULONG STDMETHODCALLTYPE dp_AddRef(IDirectPlay4 *This) {
  ULONG r;
  dp_enter();
  r = ++dp_of(This)->ref;
  dp_leave(DP_OK);
  return r;
}

/* Release. */
static ULONG STDMETHODCALLTYPE dp_Release(IDirectPlay4 *This) {
  return dp_release(dp_of(This));
}

/* AddPlayerToGroup: adds a player to a group. */
static HRESULT STDMETHODCALLTYPE dp_AddPlayerToGroup(IDirectPlay4 *This, DPID group, DPID player) {
  dp_enter();
  return dp_leave(dpm_member(dp_of(This), 1, group, player, 0));
}

/* Close: leaves the session. */
static HRESULT STDMETHODCALLTYPE dp_Close(IDirectPlay4 *This) {
  dp_object *dp = dp_of(This);
  HRESULT hr = DP_OK;
  dp_enter();
  if (dp->state == DP_CLOSED)
    hr = DPERR_INVALIDOBJECT;
  else
    dp_close(dp);
  return dp_leave(hr);
}

/* CreateGroup: makes a group at the top level. */
static HRESULT STDMETHODCALLTYPE dp_CreateGroup(IDirectPlay4 *This, LPDPID id, LPDPNAME name,
                                                LPVOID data, DWORD size, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_create_group(dp_of(This), dp_wide_of(This), 0, id, name, data, size, flags));
}

/* CreatePlayer: makes a local player. */
static HRESULT STDMETHODCALLTYPE dp_CreatePlayer(IDirectPlay4 *This, LPDPID id, LPDPNAME name,
                                                 HANDLE event, LPVOID data, DWORD size,
                                                 DWORD flags) {
  dp_enter();
  return dp_leave(
      dpm_create_player(dp_of(This), dp_wide_of(This), id, name, event, data, size, flags));
}

/* DeletePlayerFromGroup: removes a player from a group. */
static HRESULT STDMETHODCALLTYPE dp_DeletePlayerFromGroup(IDirectPlay4 *This, DPID group,
                                                          DPID player) {
  dp_enter();
  return dp_leave(dpm_member(dp_of(This), 0, group, player, 0));
}

/* DestroyGroup. */
static HRESULT STDMETHODCALLTYPE dp_DestroyGroup(IDirectPlay4 *This, DPID group) {
  dp_enter();
  return dp_leave(dpm_destroy(dp_of(This), group, 1));
}

/* DestroyPlayer. */
static HRESULT STDMETHODCALLTYPE dp_DestroyPlayer(IDirectPlay4 *This, DPID player) {
  dp_enter();
  return dp_leave(dpm_destroy(dp_of(This), player, 0));
}

/* EnumGroupPlayers: the players in a group. */
static HRESULT STDMETHODCALLTYPE dp_EnumGroupPlayers(IDirectPlay4 *This, DPID group,
                                                     LPGUID instance, LPDPENUMPLAYERSCALLBACK2 cb,
                                                     LPVOID ctx, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_enum(dp_of(This), dp_wide_of(This), 2, group, instance, cb, ctx, flags));
}

/* EnumGroups: the groups at the top level. */
static HRESULT STDMETHODCALLTYPE dp_EnumGroups(IDirectPlay4 *This, LPGUID instance,
                                               LPDPENUMPLAYERSCALLBACK2 cb, LPVOID ctx,
                                               DWORD flags) {
  dp_enter();
  return dp_leave(dpm_enum(dp_of(This), dp_wide_of(This), 1, 0, instance, cb, ctx, flags));
}

/* EnumPlayers: all the players. */
static HRESULT STDMETHODCALLTYPE dp_EnumPlayers(IDirectPlay4 *This, LPGUID instance,
                                                LPDPENUMPLAYERSCALLBACK2 cb, LPVOID ctx,
                                                DWORD flags) {
  dp_enter();
  return dp_leave(dpm_enum(dp_of(This), dp_wide_of(This), 0, 0, instance, cb, ctx, flags));
}


/* EnumSessions: finds the sessions of the service provider. */
static HRESULT STDMETHODCALLTYPE dp_EnumSessions(IDirectPlay4 *This, LPDPSESSIONDESC2 sd,
                                                 DWORD timeout, LPDPENUMSESSIONSCALLBACK2 cb,
                                                 LPVOID ctx, DWORD flags) {
  dp_enter();
  return dp_leave(dps_enum_sessions(dp_of(This), dp_wide_of(This), sd, timeout, cb, ctx, flags));
}

/* GetCaps: the capabilities of the session. */
static HRESULT STDMETHODCALLTYPE dp_GetCaps(IDirectPlay4 *This, LPDPCAPS caps, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_caps(dp_of(This), 0, caps, flags));
}

/* GetGroupData. */
static HRESULT STDMETHODCALLTYPE dp_GetGroupData(IDirectPlay4 *This, DPID group, LPVOID data,
                                                 LPDWORD size, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_get_data(dp_of(This), group, 1, data, size, flags));
}

/* GetGroupName. */
static HRESULT STDMETHODCALLTYPE dp_GetGroupName(IDirectPlay4 *This, DPID group, LPVOID data,
                                                 LPDWORD size) {
  dp_enter();
  return dp_leave(dpm_get_name(dp_of(This), dp_wide_of(This), group, 1, data, size));
}

/* GetMessageCount: the messages in the receive queue of a player (0 for
 * all). */
static HRESULT STDMETHODCALLTYPE dp_GetMessageCount(IDirectPlay4 *This, DPID player,
                                                    LPDWORD count) {
  dp_enter();
  return dp_leave(dpm_count(dp_of(This), 0, player, player ? DPRECEIVE_TOPLAYER : 0, count, NULL));
}

/* GetPlayerAddress: a DirectPlay address with the service provider. */
static HRESULT STDMETHODCALLTYPE dp_GetPlayerAddress(IDirectPlay4 *This, DPID player, LPVOID data,
                                                     LPDWORD size) {
  dp_object *dp = dp_of(This);
  HRESULT hr;
  dp_enter();
  if (dp->state == DP_CLOSED)
    hr = DPERR_INVALIDOBJECT;
  else if (!dp_player(dp, player))
    hr = DPERR_INVALIDPLAYER;
  else if (!size)
    hr = DPERR_INVALIDPARAMS;
  else
    hr = dp_address_make(dp->sp.ops->guid, NULL, 0, data, size);
  return dp_leave(hr);
}

/* GetPlayerCaps: the capabilities of the connection to a player. */
static HRESULT STDMETHODCALLTYPE dp_GetPlayerCaps(IDirectPlay4 *This, DPID player, LPDPCAPS caps,
                                                  DWORD flags) {
  dp_enter();
  return dp_leave(player ? dpm_caps(dp_of(This), player, caps, flags) : DPERR_INVALIDPLAYER);
}

/* GetPlayerData. */
static HRESULT STDMETHODCALLTYPE dp_GetPlayerData(IDirectPlay4 *This, DPID player, LPVOID data,
                                                  LPDWORD size, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_get_data(dp_of(This), player, 0, data, size, flags));
}

/* GetPlayerName. */
static HRESULT STDMETHODCALLTYPE dp_GetPlayerName(IDirectPlay4 *This, DPID player, LPVOID data,
                                                  LPDWORD size) {
  dp_enter();
  return dp_leave(dpm_get_name(dp_of(This), dp_wide_of(This), player, 0, data, size));
}

/* GetSessionDesc. */
static HRESULT STDMETHODCALLTYPE dp_GetSessionDesc(IDirectPlay4 *This, LPVOID data, LPDWORD size) {
  dp_enter();
  return dp_leave(dps_get_desc(dp_of(This), dp_wide_of(This), data, size));
}

/* Initialize: the object is initialized by DirectPlayCreate. */
static HRESULT STDMETHODCALLTYPE dp_Initialize(IDirectPlay4 *This, LPGUID guid) {
  (void)This, (void)guid;
  return DPERR_ALREADYINITIALIZED;
}

/* Open: makes or joins a session. */
static HRESULT STDMETHODCALLTYPE dp_Open(IDirectPlay4 *This, LPDPSESSIONDESC2 sd, DWORD flags) {
  dp_enter();
  return dp_leave(dps_open(dp_of(This), dp_wide_of(This), sd, flags));
}

/* Receive: takes a message from the receive queue. */
static HRESULT STDMETHODCALLTYPE dp_Receive(IDirectPlay4 *This, LPDPID from, LPDPID to, DWORD flags,
                                            LPVOID data, LPDWORD size) {
  dp_enter();
  return dp_leave(dpm_receive(dp_of(This), dp_wide_of(This), from, to, flags, data, size));
}

/* Send: sends a message to a player, a group or all players. */
static HRESULT STDMETHODCALLTYPE dp_Send(IDirectPlay4 *This, DPID from, DPID to, DWORD flags,
                                         LPVOID data, DWORD size) {
  dp_enter();
  return dp_leave(dpm_send(dp_of(This), from, to, flags, data, size));
}

/* SetGroupData. */
static HRESULT STDMETHODCALLTYPE dp_SetGroupData(IDirectPlay4 *This, DPID group, LPVOID data,
                                                 DWORD size, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_set_data(dp_of(This), group, 1, data, size, flags));
}

/* SetGroupName. */
static HRESULT STDMETHODCALLTYPE dp_SetGroupName(IDirectPlay4 *This, DPID group, LPDPNAME name,
                                                 DWORD flags) {
  dp_enter();
  return dp_leave(dpm_set_name(dp_of(This), dp_wide_of(This), group, 1, name, flags));
}

/* SetPlayerData. */
static HRESULT STDMETHODCALLTYPE dp_SetPlayerData(IDirectPlay4 *This, DPID player, LPVOID data,
                                                  DWORD size, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_set_data(dp_of(This), player, 0, data, size, flags));
}

/* SetPlayerName. */
static HRESULT STDMETHODCALLTYPE dp_SetPlayerName(IDirectPlay4 *This, DPID player, LPDPNAME name,
                                                  DWORD flags) {
  dp_enter();
  return dp_leave(dpm_set_name(dp_of(This), dp_wide_of(This), player, 0, name, flags));
}

/* SetSessionDesc: the host changes the session description. */
static HRESULT STDMETHODCALLTYPE dp_SetSessionDesc(IDirectPlay4 *This, LPDPSESSIONDESC2 sd,
                                                   DWORD flags) {
  dp_enter();
  return dp_leave(dps_set_desc(dp_of(This), dp_wide_of(This), sd, flags));
}

/* AddGroupToGroup: adds a shortcut to a group in a group. */
static HRESULT STDMETHODCALLTYPE dp_AddGroupToGroup(IDirectPlay4 *This, DPID parent, DPID group) {
  dp_enter();
  return dp_leave(dpm_member(dp_of(This), 1, parent, group, 1));
}

/* CreateGroupInGroup: makes a group in a group. */
static HRESULT STDMETHODCALLTYPE dp_CreateGroupInGroup(IDirectPlay4 *This, DPID parent, LPDPID id,
                                                       LPDPNAME name, LPVOID data, DWORD size,
                                                       DWORD flags) {
  dp_enter();
  if (!parent)
    return dp_leave(DPERR_INVALIDGROUP);
  return dp_leave(
      dpm_create_group(dp_of(This), dp_wide_of(This), parent, id, name, data, size, flags));
}

/* DeleteGroupFromGroup: removes a shortcut. */
static HRESULT STDMETHODCALLTYPE dp_DeleteGroupFromGroup(IDirectPlay4 *This, DPID parent,
                                                         DPID group) {
  dp_enter();
  return dp_leave(dpm_member(dp_of(This), 0, parent, group, 1));
}

/* EnumConnections: one connection for each service provider. */
static HRESULT STDMETHODCALLTYPE dp_EnumConnections(IDirectPlay4 *This, LPCGUID app,
                                                    LPDPENUMCONNECTIONSCALLBACK cb, LPVOID ctx,
                                                    DWORD flags) {
  int wide = dp_wide_of(This), i;
  const dp_sp_ops *sp;
  (void)app;
  if (!cb)
    return DPERR_INVALIDPARAMS;
  if (flags & ~(DWORD)(DPCONNECTION_DIRECTPLAY | DPCONNECTION_DIRECTPLAYLOBBY))
    return DPERR_INVALIDFLAGS;
  if (flags && !(flags & DPCONNECTION_DIRECTPLAY))
    return DP_OK;
  for (i = 0; (sp = dp_sp_at(i)) != NULL; i++) {
    unsigned char addr[80], name[160];
    DWORD size = sizeof(addr);
    DPNAME dpn;
    memset(&dpn, 0, sizeof(dpn));
    dpn.dwSize = sizeof(dpn);
    dpn.SGFX_U1 lpszShortNameA = (LPSTR)name;
    dp_strout(name, sp->name, wide);
    if (FAILED(dp_address_make(sp->guid, NULL, 0, addr, &size)))
      continue;
    if (!cb(sp->guid, addr, size, &dpn, DPCONNECTION_DIRECTPLAY, ctx))
      break;
  }
  return DP_OK;
}

/* EnumGroupsInGroup: the groups and the shortcuts in a group. */
static HRESULT STDMETHODCALLTYPE dp_EnumGroupsInGroup(IDirectPlay4 *This, DPID group,
                                                      LPGUID instance, LPDPENUMPLAYERSCALLBACK2 cb,
                                                      LPVOID ctx, DWORD flags) {
  dp_enter();
  return dp_leave(dpm_enum(dp_of(This), dp_wide_of(This), 3, group, instance, cb, ctx, flags));
}

/* GetGroupConnectionSettings: softgfx has no lobby. */
static HRESULT STDMETHODCALLTYPE dp_GetGroupConnectionSettings(IDirectPlay4 *This, DWORD flags,
                                                               DPID group, LPVOID data,
                                                               LPDWORD size) {
  (void)This, (void)flags, (void)group, (void)data, (void)size;
  return DPERR_UNSUPPORTED;
}

/* The callback of InitializeConnection: reads the elements of the
 * address. */
static BOOL FAR PASCAL dp_conn_elem(REFGUID type, DWORD size, LPCVOID data, LPVOID ctx) {
  dp_object *dp = (dp_object *)ctx;
  const unsigned char *b = (const unsigned char *)data;
  DWORD i;
  if (dp_guid_equal(type, &DPAID_ServiceProvider) && size == sizeof(GUID)) {
    const dp_sp_ops *ops = dp_sp_find((const GUID *)data);
    dp->sp.ops = ops;
    if (!ops)
      return FALSE;
  } else if (dp_guid_equal(type, &DPAID_INet)) {
    for (i = 0; i < size && i < sizeof(dp->sp.inet) - 1 && b[i]; i++)
      dp->sp.inet[i] = (char)b[i];
    dp->sp.inet[i] = 0;
  } else if (dp_guid_equal(type, &DPAID_INetW)) {
    for (i = 0; i + 1 < size && i / 2 < sizeof(dp->sp.inet) - 1; i += 2) {
      WCHAR c;
      memcpy(&c, b + i, sizeof(c));
      if (!c)
        break;
      dp->sp.inet[i / 2] = (char)(c < 256 ? c : '?');
    }
    dp->sp.inet[i / 2] = 0;
  } else if (dp_guid_equal(type, &DPAID_INetPort) && size >= 2) {
    memcpy(&dp->sp.port, b, sizeof(WORD));
  }
  return TRUE;
}

/* InitializeConnection: selects the service provider of a DirectPlay
 * address (from EnumConnections or CreateAddress). */
static HRESULT STDMETHODCALLTYPE dp_InitializeConnection(IDirectPlay4 *This, LPVOID conn,
                                                         DWORD flags) {
  dp_object *dp = dp_of(This);
  HRESULT hr;
  DWORD total;
  dp_enter();
  if (flags)
    return dp_leave(DPERR_INVALIDFLAGS);
  if (!conn)
    return dp_leave(DPERR_INVALIDPARAMS);
  if (dp->initialized)
    return dp_leave(DPERR_ALREADYINITIALIZED);
  /* The address has no size argument: its first element must be
   * DPAID_TotalSize. */
  if (!dp_guid_equal((const GUID *)conn, &DPAID_TotalSize))
    return dp_leave(DPERR_INVALIDPARAMS);
  memcpy(&total, (const unsigned char *)conn + sizeof(DPADDRESS), sizeof(total));
  dp->sp.ops = NULL;
  dp->sp.inet[0] = 0;
  dp->sp.port = 0;
  hr = dpl_enum_address(dp_conn_elem, conn, total, dp);
  if (FAILED(hr))
    return dp_leave(hr);
  if (!dp->sp.ops)
    return dp_leave(DPERR_UNAVAILABLE);
  dp->initialized = 1;
  return dp_leave(DP_OK);
}

/* SecureOpen: softgfx has no secure sessions. Without security and
 * credentials it is Open. */
static HRESULT STDMETHODCALLTYPE dp_SecureOpen(IDirectPlay4 *This, LPCDPSESSIONDESC2 sd,
                                               DWORD flags, LPCDPSECURITYDESC sec,
                                               LPCDPCREDENTIALS cred) {
  if (sec || cred)
    return DPERR_UNSUPPORTED;
  dp_enter();
  return dp_leave(dps_open(dp_of(This), dp_wide_of(This), sd, flags));
}

/* SendChatMessage: sends a chat string. */
static HRESULT STDMETHODCALLTYPE dp_SendChatMessage(IDirectPlay4 *This, DPID from, DPID to,
                                                    DWORD flags, LPDPCHAT chat) {
  (void)flags;
  dp_enter();
  return dp_leave(dpm_chat(dp_of(This), dp_wide_of(This), from, to, chat));
}

/* SetGroupConnectionSettings: softgfx has no lobby. */
static HRESULT STDMETHODCALLTYPE dp_SetGroupConnectionSettings(IDirectPlay4 *This, DWORD flags,
                                                               DPID group, LPDPLCONNECTION conn) {
  (void)This, (void)flags, (void)group, (void)conn;
  return DPERR_UNSUPPORTED;
}

/* StartSession: sends DPSYS_STARTSESSION to the players of a staging
 * area. */
static HRESULT STDMETHODCALLTYPE dp_StartSession(IDirectPlay4 *This, DWORD flags, DPID group) {
  dp_enter();
  return dp_leave(dps_start(dp_of(This), flags, group));
}

/* GetGroupFlags. */
static HRESULT STDMETHODCALLTYPE dp_GetGroupFlags(IDirectPlay4 *This, DPID group, LPDWORD out) {
  dp_object *dp = dp_of(This);
  dp_ent *g;
  dp_enter();
  g = dp_group(dp, group);
  if (!g)
    return dp_leave(DPERR_INVALIDGROUP);
  if (!out)
    return dp_leave(DPERR_INVALIDPARAMS);
  *out = g->flags | (dp_is_local(dp, g) ? DPGROUP_LOCAL : 0);
  return dp_leave(DP_OK);
}

/* GetGroupParent. */
static HRESULT STDMETHODCALLTYPE dp_GetGroupParent(IDirectPlay4 *This, DPID group, LPDPID out) {
  dp_ent *g;
  dp_enter();
  g = dp_group(dp_of(This), group);
  if (!g)
    return dp_leave(DPERR_INVALIDGROUP);
  if (!out)
    return dp_leave(DPERR_INVALIDPARAMS);
  *out = g->parent;
  return dp_leave(DP_OK);
}

/* GetPlayerAccount: softgfx has no secure sessions. */
static HRESULT STDMETHODCALLTYPE dp_GetPlayerAccount(IDirectPlay4 *This, DPID player, DWORD flags,
                                                     LPVOID data, LPDWORD size) {
  (void)This, (void)player, (void)flags, (void)data, (void)size;
  return DPERR_UNSUPPORTED;
}

/* GetPlayerFlags. */
static HRESULT STDMETHODCALLTYPE dp_GetPlayerFlags(IDirectPlay4 *This, DPID player, LPDWORD out) {
  dp_object *dp = dp_of(This);
  dp_ent *p;
  dp_enter();
  p = dp_player(dp, player);
  if (!p)
    return dp_leave(DPERR_INVALIDPLAYER);
  if (!out)
    return dp_leave(DPERR_INVALIDPARAMS);
  *out = p->flags | (dp_is_local(dp, p) ? DPPLAYER_LOCAL : 0);
  return dp_leave(DP_OK);
}

/* GetGroupOwner. */
static HRESULT STDMETHODCALLTYPE dp_GetGroupOwner(IDirectPlay4 *This, DPID group, LPDPID out) {
  dp_ent *g;
  dp_enter();
  g = dp_group(dp_of(This), group);
  if (!g)
    return dp_leave(DPERR_INVALIDGROUP);
  if (!out)
    return dp_leave(DPERR_INVALIDPARAMS);
  *out = g->owner;
  return dp_leave(DP_OK);
}

/* SetGroupOwner. */
static HRESULT STDMETHODCALLTYPE dp_SetGroupOwner(IDirectPlay4 *This, DPID group, DPID owner) {
  dp_object *dp = dp_of(This);
  dp_op op;
  dp_enter();
  if (dp->state != DP_HOST && dp->state != DP_CLIENT)
    return dp_leave(DPERR_INVALIDOBJECT);
  if (!dp_group(dp, group))
    return dp_leave(DPERR_INVALIDGROUP);
  if (owner && !dp_player(dp, owner))
    return dp_leave(DPERR_INVALIDPLAYER);
  memset(&op, 0, sizeof(op));
  op.code = DP_OP_SETOWNER;
  op.id = group;
  op.id2 = owner;
  return dp_leave(dp_do_op(dp, &op));
}

/* SendEx: Send with a priority, a time limit and an asynchronous mode.
 * softgfx sends at once: the priority and the time limit have no
 * effect. */
static HRESULT STDMETHODCALLTYPE dp_SendEx(IDirectPlay4 *This, DPID from, DPID to, DWORD flags,
                                           LPVOID data, DWORD size, DWORD priority, DWORD timeout,
                                           LPVOID context, LPDWORD msgid) {
  dp_object *dp = dp_of(This);
  HRESULT hr;
  dp_enter();
  if (priority > DPSEND_MAX_PRIORITY)
    return dp_leave(DPERR_INVALIDPRIORITY);
  hr = dpm_send(dp, from, to, flags, data, size);
  if (SUCCEEDED(hr) && (flags & DPSEND_ASYNC)) {
    DWORD id = ++dp->msg_id;
    if (msgid)
      *msgid = id;
    if (!(flags & DPSEND_NOSENDCOMPLETEMSG)) {
      dp_sys s;
      memset(&s, 0, sizeof(s));
      s.type = DPSYS_SENDCOMPLETE;
      s.id = from;
      s.id2 = to;
      s.flags = flags;
      s.value = priority;
      s.cur = timeout;
      s.context = context;
      s.id3 = id;
      s.hr = DP_OK;
      dp_sys_post_to(dp, &s, from);
    }
    hr = DPERR_PENDING;
  }
  return dp_leave(hr);
}

/* GetMessageQueue: the messages and bytes in the receive queue. The
 * send queue is always empty. */
static HRESULT STDMETHODCALLTYPE dp_GetMessageQueue(IDirectPlay4 *This, DPID from, DPID to,
                                                    DWORD flags, LPDWORD nmsgs, LPDWORD nbytes) {
  dp_object *dp = dp_of(This);
  HRESULT hr;
  dp_enter();
  if (flags == DPMESSAGEQUEUE_SEND) {
    if (dp->state == DP_CLOSED)
      return dp_leave(DPERR_INVALIDOBJECT);
    if (nmsgs)
      *nmsgs = 0;
    if (nbytes)
      *nbytes = 0;
    return dp_leave(DP_OK);
  }
  if (flags != 0 && flags != DPMESSAGEQUEUE_RECEIVE)
    return dp_leave(DPERR_INVALIDFLAGS);
  hr = dpm_count(dp, from, to, (from ? DPRECEIVE_FROMPLAYER : 0) | (to ? DPRECEIVE_TOPLAYER : 0),
                 nmsgs, nbytes);
  return dp_leave(hr);
}

/* CancelMessage: all messages are sent at once, so no message is left
 * to cancel. */
static HRESULT STDMETHODCALLTYPE dp_CancelMessage(IDirectPlay4 *This, DWORD msgid, DWORD flags) {
  (void)This;
  if (flags & ~(DWORD)DPCANCELSEND_ALL)
    return DPERR_INVALIDFLAGS;
  return msgid || flags ? DP_OK : DPERR_UNKNOWNMESSAGE;
}

/* CancelPriority: no message is left to cancel. */
static HRESULT STDMETHODCALLTYPE dp_CancelPriority(IDirectPlay4 *This, DWORD lo, DWORD hi,
                                                   DWORD flags) {
  (void)This, (void)flags;
  if (lo > hi || hi > DPSEND_MAX_PRIORITY)
    return DPERR_INVALIDPARAMS;
  return DP_OK;
}

const IDirectPlay4Vtbl dp_vtbl = {
    dp_QueryInterface,
    dp_AddRef,
    dp_Release,
    dp_AddPlayerToGroup,
    dp_Close,
    dp_CreateGroup,
    dp_CreatePlayer,
    dp_DeletePlayerFromGroup,
    dp_DestroyGroup,
    dp_DestroyPlayer,
    dp_EnumGroupPlayers,
    dp_EnumGroups,
    dp_EnumPlayers,
    dp_EnumSessions,
    dp_GetCaps,
    dp_GetGroupData,
    dp_GetGroupName,
    dp_GetMessageCount,
    dp_GetPlayerAddress,
    dp_GetPlayerCaps,
    dp_GetPlayerData,
    dp_GetPlayerName,
    dp_GetSessionDesc,
    dp_Initialize,
    dp_Open,
    dp_Receive,
    dp_Send,
    dp_SetGroupData,
    dp_SetGroupName,
    dp_SetPlayerData,
    dp_SetPlayerName,
    dp_SetSessionDesc,
    dp_AddGroupToGroup,
    dp_CreateGroupInGroup,
    dp_DeleteGroupFromGroup,
    dp_EnumConnections,
    dp_EnumGroupsInGroup,
    dp_GetGroupConnectionSettings,
    dp_InitializeConnection,
    dp_SecureOpen,
    dp_SendChatMessage,
    dp_SetGroupConnectionSettings,
    dp_StartSession,
    dp_GetGroupFlags,
    dp_GetGroupParent,
    dp_GetPlayerAccount,
    dp_GetPlayerFlags,
    dp_GetGroupOwner,
    dp_SetGroupOwner,
    dp_SendEx,
    dp_GetMessageQueue,
    dp_CancelMessage,
    dp_CancelPriority,
};

/* Makes a session object with one reference and the provider ops. */
dp_object *dp_object_new(const dp_sp_ops *ops) {
  dp_object *dp = (dp_object *)calloc(1, sizeof(*dp));
  if (!dp)
    return NULL;
  dp->i1.iface.lpVtbl = (void *)&dp_vtbl1; /* const in some headers only */
  dp->i1.dp = dp;
  dp->ia.iface.lpVtbl = (void *)&dp_vtbl; /* const in some headers only */
  dp->ia.dp = dp;
  dp->iw.iface.lpVtbl = (void *)&dp_vtbl; /* const in some headers only */
  dp->iw.dp = dp;
  dp->iw.wide = 1;
  dp->ref = 1;
  dp->sp.ops = ops;
  dp->initialized = ops != NULL;
  dp_enter();
  dp->next = dp_objects;
  dp_objects = dp;
  sgfx_idle_add(dp_idle);
#if defined(_WIN32)
  if (!dp_thread_on) {
    DWORD tid;
    HANDLE th = CreateThread(NULL, 0, dp_thread, NULL, 0, &tid);
    if (th) {
      dp_thread_on = 1;
      CloseHandle(th);
    }
  }
#endif
  dp_leave(DP_OK);
  return dp;
}

/* Makes a DirectPlay object. */
HRESULT WINAPI DirectPlayCreate(LPGUID sp, LPDIRECTPLAY FAR *out, IUnknown FAR *outer) {
  dp_object *dp;
  const dp_sp_ops *ops = NULL;
  if (!out)
    return DPERR_INVALIDPARAMS;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (sp && !dp_guid_equal(sp, &dp_guid_null)) {
    ops = dp_sp_find(sp);
    if (!ops)
      return DPERR_UNAVAILABLE;
  }
  dp = dp_object_new(ops);
  if (!dp)
    return DPERR_OUTOFMEMORY;
  *out = &dp->i1.iface;
  return DP_OK;
}

/* Calls cb for each service provider (ANSI). */
HRESULT WINAPI DirectPlayEnumerateA(LPDPENUMDPCALLBACKA cb, LPVOID ctx) {
  const dp_sp_ops *sp;
  int i;
  if (!cb)
    return DPERR_INVALIDPARAMS;
  for (i = 0; (sp = dp_sp_at(i)) != NULL; i++) {
    char name[128];
    GUID g = *sp->guid;
    strncpy(name, sp->name, sizeof(name) - 1);
    name[sizeof(name) - 1] = 0;
    if (!cb(&g, name, 6, 0, ctx))
      break;
  }
  return DP_OK;
}

/* Calls cb for each service provider (Unicode). */
HRESULT WINAPI DirectPlayEnumerateW(LPDPENUMDPCALLBACK cb, LPVOID ctx) {
  const dp_sp_ops *sp;
  int i;
  if (!cb)
    return DPERR_INVALIDPARAMS;
  for (i = 0; (sp = dp_sp_at(i)) != NULL; i++) {
    WCHAR name[128];
    GUID g = *sp->guid;
    size_t j;
    for (j = 0; sp->name[j] && j < 127; j++)
      name[j] = (WCHAR)(unsigned char)sp->name[j];
    name[j] = 0;
    if (!cb(&g, name, 6, 0, ctx))
      break;
  }
  return DP_OK;
}
