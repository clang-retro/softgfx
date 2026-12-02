/* dplay_test.c - tests of DirectPlay and of the DirectPlay lobby.
 *
 * The objects of the test are in one process. They use the loopback
 * service provider (all systems) and the TCP/IP service provider on
 * 127.0.0.1 (when the system has sockets). Each method call receives
 * the waiting datagrams of all the objects, so one thread is
 * sufficient.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include <dplobby.h>

#include "dplay/dplay_int.h"
#include "harness.h"

/* 1 when the system has event objects (Windows 3.x has none). */
#if defined(_WIN32) || !defined(SGFX_WINDOWS)
#define DP_HAVE_EVENTS 1
#else
#define DP_HAVE_EVENTS 0
#endif

/* The application GUID of the test sessions. */
static const GUID app_guid = {0x1A2B3C4D, 0x5E6F, 0x4711, {1, 2, 3, 4, 5, 6, 7, 8}};

/* Gives 1 when the two GUIDs are equal. */
static int same_guid(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Receives the waiting datagrams with the lock, as a method does. */
static void pump(void) {
  dp_enter();
  dp_leave(DP_OK);
}

/* Receives datagrams until cond is true or 10 seconds pass, then checks
 * cond. A change of an other computer comes to this computer after a
 * short time on a real network. */
#define WAIT_FOR(cond)                                                                             \
  do {                                                                                             \
    unsigned long wait_start_ = dp_ticks();                                                        \
    while (!(cond) && dp_ticks() - wait_start_ < 10000) {                                          \
      pump();                                                                                      \
      dp_sleep();                                                                                  \
    }                                                                                              \
    CHECK(cond);                                                                                   \
  } while (0)

/* Makes a DirectPlay object and gives its IDirectPlay4A interface. */
static LPDIRECTPLAY4A make_dp(const GUID *sp) {
  LPDIRECTPLAY dp1 = NULL;
  LPDIRECTPLAY4A dp = NULL;
  CHECK(DirectPlayCreate((LPGUID)sp, &dp1, NULL) == DP_OK);
  if (!dp1)
    return NULL;
  CHECK(IDirectPlay_QueryInterface(dp1, &IID_IDirectPlay4A, (LPVOID *)&dp) == DP_OK);
  IDirectPlay_Release(dp1);
  return dp;
}

/* Fills a session description. */
static void make_desc(DPSESSIONDESC2 *sd, const char *name, const char *password, DWORD max) {
  memset(sd, 0, sizeof(*sd));
  sd->dwSize = sizeof(*sd);
  sd->dwFlags = DPSESSION_KEEPALIVE;
  sd->guidApplication = app_guid;
  sd->dwMaxPlayers = max;
  sd->lpszSessionNameA = (LPSTR)name;
  sd->lpszPasswordA = (LPSTR)password;
}

/* The results of EnumSessions. */
typedef struct found {
  int n, timeouts;
  GUID instance;
  char name[64];
  DWORD flags, current;
} found;

/* Records the sessions of EnumSessions. */
static BOOL FAR PASCAL on_session(LPCDPSESSIONDESC2 sd, LPDWORD timeout, DWORD flags, LPVOID ctx) {
  found *f = (found *)ctx;
  (void)timeout;
  if (flags & DPESC_TIMEDOUT) {
    f->timeouts++;
    return FALSE;
  }
  f->n++;
  f->instance = sd->guidInstance;
  f->flags = sd->dwFlags;
  f->current = sd->dwCurrentPlayers;
  strncpy(f->name, sd->lpszSessionNameA ? sd->lpszSessionNameA : "", sizeof(f->name) - 1);
  return TRUE;
}

/* Finds the sessions of the application. */
static found find_sessions(LPDIRECTPLAY4A dp, const char *password, DWORD flags) {
  DPSESSIONDESC2 sd;
  found f;
  memset(&f, 0, sizeof(f));
  make_desc(&sd, NULL, password, 0);
  CHECK(IDirectPlay4_EnumSessions(dp, &sd, 250, on_session, &f, flags) == DP_OK);
  CHECK(f.timeouts == 1);
  return f;
}

/* Joins the session of instance. */
static HRESULT join(LPDIRECTPLAY4A dp, const GUID *instance, const char *password) {
  DPSESSIONDESC2 sd;
  make_desc(&sd, NULL, password, 0);
  sd.guidInstance = *instance;
  return IDirectPlay4_Open(dp, &sd, DPOPEN_JOIN);
}

/* Makes a player with a short name. */
static DPID make_player(LPDIRECTPLAY4A dp, const char *name, HANDLE event, DWORD flags) {
  DPNAME n;
  DPID id = 0;
  memset(&n, 0, sizeof(n));
  n.dwSize = sizeof(n);
  n.lpszShortNameA = (LPSTR)name;
  n.lpszLongNameA = (LPSTR) "long name";
  CHECK(IDirectPlay4_CreatePlayer(dp, &id, &n, event, (LPVOID) "pdata", 6, flags) == DP_OK);
  return id;
}

/* Receives the next message to player "to" (or any message when to is
 * 0). Waits at most 10 seconds. Gives the result of Receive. */
static HRESULT recv_wait(LPDIRECTPLAY4A dp, DPID to, DPID *from, void *buf, DWORD *size) {
  unsigned long start = dp_ticks();
  DWORD cap = *size;
  HRESULT hr;
  do {
    DPID f = 0, t = to;
    *size = cap;
    hr = IDirectPlay4_Receive(dp, &f, &t, to ? DPRECEIVE_TOPLAYER : DPRECEIVE_ALL, buf, size);
    if (hr != DPERR_NOMESSAGES) {
      if (from)
        *from = f;
      return hr;
    }
    dp_sleep();
  } while (dp_ticks() - start < 10000);
  return hr;
}

/* Receives the next system message to "to" and gives its type (0 when
 * none). */
static DWORD recv_sys(LPDIRECTPLAY4A dp, DPID to, unsigned char *buf, DWORD cap) {
  DPID from = 99;
  DWORD size = cap;
  if (recv_wait(dp, to, &from, buf, &size) != DP_OK || from != DPID_SYSMSG)
    return 0;
  return ((DPMSG_GENERIC *)buf)->dwType;
}

/* Removes all the messages of an object. */
static void drain(LPDIRECTPLAY4A dp) {
  unsigned char buf[256];
  DWORD size = sizeof(buf);
  DPID f, t;
  int i;
  for (i = 0; i < 4; i++) {
    pump();
    dp_sleep();
  }
  while (IDirectPlay4_Receive(dp, &f, &t, DPRECEIVE_ALL, buf, &size) != DPERR_NOMESSAGES)
    size = sizeof(buf);
}

/* Counts the service providers of DirectPlayEnumerate. */
static BOOL FAR PASCAL count_sp(LPGUID guid, LPSTR name, DWORD major, DWORD minor, LPVOID ctx) {
  int *n = (int *)ctx;
  (void)major;
  (void)minor;
  CHECK(name && name[0]);
  if (same_guid(guid, &DPSPGUID_SGFXLOOPBACK))
    n[0]++;
  if (same_guid(guid, &DPSPGUID_TCPIP))
    n[1]++;
  return TRUE;
}

/* Records the connection of the loopback provider. */
static BOOL FAR PASCAL on_conn(LPCGUID sp, LPVOID conn, DWORD size, LPCDPNAME name, DWORD flags,
                               LPVOID ctx) {
  unsigned char *out = (unsigned char *)ctx;
  CHECK(flags == DPCONNECTION_DIRECTPLAY);
  CHECK(name && name->lpszShortNameA);
  if (same_guid(sp, &DPSPGUID_SGFXLOOPBACK) && size <= 128)
    memcpy(out, conn, size);
  return TRUE;
}

/* The elements of EnumAddress. */
typedef struct elems {
  int n, total, sp, inet, port;
  char host[32];
  WORD portv;
} elems;

/* Records the elements of an address. */
static BOOL FAR PASCAL on_elem(REFGUID type, DWORD size, LPCVOID data, LPVOID ctx) {
  elems *e = (elems *)ctx;
  e->n++;
  if (same_guid(type, &DPAID_TotalSize))
    e->total = (int)*(const DWORD *)data;
  else if (same_guid(type, &DPAID_ServiceProvider))
    e->sp = same_guid((const GUID *)data, &DPSPGUID_TCPIP);
  else if (same_guid(type, &DPAID_INet) && size < sizeof(e->host)) {
    e->inet = 1;
    memcpy(e->host, data, size);
  } else if (same_guid(type, &DPAID_INetPort)) {
    e->port = 1;
    memcpy(&e->portv, data, 2);
  }
  return TRUE;
}

/* Counts the address types of a provider. */
static BOOL FAR PASCAL on_type(REFGUID type, LPVOID ctx, DWORD flags) {
  (void)type;
  (void)flags;
  (*(int *)ctx)++;
  return TRUE;
}

/* Tests the lobby: addresses and the methods without a lobby. */
static void test_lobby(void) {
  LPDIRECTPLAYLOBBYA lob = NULL;
  LPDIRECTPLAYLOBBY3A lob3 = NULL;
  unsigned char addr[256];
  DWORD size = 0;
  elems e;
  int types = 0;
  WORD port = 2300;
  DPCOMPOUNDADDRESSELEMENT el[3];
  CHECK(DirectPlayLobbyCreateA(NULL, &lob, NULL, NULL, 0) == DP_OK);
  if (!lob)
    return;
  CHECK(IDirectPlayLobby_QueryInterface(lob, &IID_IDirectPlayLobby3A, (LPVOID *)&lob3) == DP_OK);
  CHECK(IDirectPlayLobby_CreateAddress(lob3, &DPSPGUID_TCPIP, &DPAID_INet, "10.0.0.7", 9, NULL,
                                       &size) == DPERR_BUFFERTOOSMALL);
  CHECK(size == 20 + 4 + 20 + 16 + 20 + 9);
  CHECK(IDirectPlayLobby_CreateAddress(lob3, &DPSPGUID_TCPIP, &DPAID_INet, "10.0.0.7", 9, addr,
                                       &size) == DP_OK);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectPlayLobby_EnumAddress(lob3, on_elem, addr, size, &e) == DP_OK);
  CHECK(e.n == 3 && e.total == (int)size && e.sp == 1 && e.inet == 1);
  CHECK(strcmp(e.host, "10.0.0.7") == 0);
  el[0].guidDataType = DPAID_ServiceProvider;
  el[0].dwDataSize = sizeof(GUID);
  el[0].lpData = (LPVOID)&DPSPGUID_TCPIP;
  el[1].guidDataType = DPAID_INet;
  el[1].dwDataSize = 10;
  el[1].lpData = (LPVOID) "127.0.0.1";
  el[2].guidDataType = DPAID_INetPort;
  el[2].dwDataSize = 2;
  el[2].lpData = &port;
  size = sizeof(addr);
  CHECK(IDirectPlayLobby_CreateCompoundAddress(lob3, el, 3, addr, &size) == DP_OK);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectPlayLobby_EnumAddress(lob3, on_elem, addr, size, &e) == DP_OK);
  CHECK(e.n == 4 && e.sp && e.inet && e.port && e.portv == 2300);
  if (dp_sp_find(&DPSPGUID_TCPIP)) {
    CHECK(IDirectPlayLobby_EnumAddressTypes(lob3, on_type, &DPSPGUID_TCPIP, &types, 0) == DP_OK);
    CHECK(types == 2);
  }
  CHECK(IDirectPlayLobby_GetConnectionSettings(lob3, 0, addr, &size) == DPERR_NOTLOBBIED);
  IDirectPlayLobby_Release(lob3);
  CHECK(IDirectPlayLobby_Release(lob) == 0);
}

/* Tests the creation of the objects and the interfaces. */
static void test_create(void) {
  int n[2] = {0, 0};
  LPDIRECTPLAY dp1 = NULL;
  LPDIRECTPLAY2A dp2 = NULL;
  LPDIRECTPLAY3A dp3 = NULL;
  LPDIRECTPLAY4 dpw = NULL;
  unsigned char conn[128];
  DPCAPS caps;
  CHECK(DirectPlayEnumerateA(count_sp, n) == DP_OK);
  CHECK(n[0] == 1);
  CHECK(n[1] == (dp_sp_find(&DPSPGUID_TCPIP) ? 1 : 0));
  CHECK(DirectPlayCreate((LPGUID)&DPSPGUID_IPX, &dp1, NULL) == DPERR_UNAVAILABLE);
  CHECK(DirectPlayCreate(NULL, &dp1, NULL) == DP_OK);
  if (!dp1)
    return;
  CHECK(IDirectPlay_QueryInterface(dp1, &IID_IDirectPlay2A, (LPVOID *)&dp2) == DP_OK);
  CHECK(IDirectPlay_QueryInterface(dp1, &IID_IDirectPlay3A, (LPVOID *)&dp3) == DP_OK);
  CHECK(IDirectPlay_QueryInterface(dp1, &IID_IDirectPlay4, (LPVOID *)&dpw) == DP_OK);
  CHECK((void *)dp2 == (void *)dp3 && (void *)dpw != (void *)dp3);
  memset(&caps, 0, sizeof(caps));
  caps.dwSize = sizeof(caps);
  CHECK(IDirectPlay3_GetCaps(dp3, &caps, 0) == DPERR_UNINITIALIZED);
  memset(conn, 0, sizeof(conn));
  CHECK(IDirectPlay3_EnumConnections(dp3, &app_guid, on_conn, conn, 0) == DP_OK);
  CHECK(same_guid((GUID *)conn, &DPAID_TotalSize));
  CHECK(IDirectPlay3_InitializeConnection(dp3, conn, 0) == DP_OK);
  CHECK(IDirectPlay3_InitializeConnection(dp3, conn, 0) == DPERR_ALREADYINITIALIZED);
  CHECK(IDirectPlay3_GetCaps(dp3, &caps, 0) == DP_OK);
  CHECK(caps.dwFlags & DPCAPS_GUARANTEEDSUPPORTED);
  CHECK(caps.dwMaxBufferSize >= 16384);
  IDirectPlay2_Release(dp2);
  IDirectPlay3_Release(dp3);
  IDirectPlay4_Release(dpw);
  CHECK(IDirectPlay_Release(dp1) == 0);
}

/* Tests a session of two objects on one service provider. big is the
 * size of the large message. */
static void test_session(const GUID *sp, LPVOID conn, int loss) {
  LPDIRECTPLAY4A host = make_dp(conn ? NULL : sp), cli = make_dp(conn ? NULL : sp);
  LPDIRECTPLAY4 cliw = NULL;
  DPSESSIONDESC2 sd;
  found f;
  DPID hp, cp, cp2, grp, sub, from;
  unsigned char buf[2048];
  unsigned char *big;
  DWORD size, count, bytes, i, bigsize = 20000;
  HANDLE ev;
  DPCHAT chat;
  DPMSG_CREATEPLAYERORGROUP *cm;
  if (!host || !cli)
    return;
  if (conn) {
    CHECK(IDirectPlay4_InitializeConnection(host, conn, 0) == DP_OK);
    CHECK(IDirectPlay4_InitializeConnection(cli, conn, 0) == DP_OK);
  }
  /* The host makes the session and its player. */
  make_desc(&sd, "test session", NULL, 3);
  CHECK(IDirectPlay4_Open(host, &sd, DPOPEN_CREATE) == DP_OK);
  CHECK(IDirectPlay4_Open(host, &sd, DPOPEN_CREATE) == DPERR_ALREADYINITIALIZED);
  hp = make_player(host, "host", 0, 0);
  /* The client finds the session and joins it. */
  f = find_sessions(cli, NULL, 0);
  CHECK(f.n == 1);
  CHECK(strcmp(f.name, "test session") == 0);
  CHECK(f.current == 1);
  CHECK(join(cli, &f.instance, NULL) == DP_OK);
#if DP_HAVE_EVENTS
  ev = CreateEvent(NULL, FALSE, FALSE, NULL);
#else
  ev = 0;
#endif
  cp = make_player(cli, "client", ev, 0);
  CHECK(cp != hp && cp != 0);
  /* The host receives the new player. */
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_CREATEPLAYERORGROUP);
  cm = (DPMSG_CREATEPLAYERORGROUP *)buf;
  CHECK(cm->dpId == cp && cm->dwPlayerType == DPPLAYERTYPE_PLAYER);
  CHECK(cm->dpnName.lpszShortNameA && strcmp(cm->dpnName.lpszShortNameA, "client") == 0);
  CHECK(cm->dwDataSize == 6 && memcmp(cm->lpData, "pdata", 6) == 0);
  CHECK(cm->dwCurrentPlayers == 2);
  /* The client knows the player of the host. */
  size = sizeof(buf);
  CHECK(IDirectPlay4_GetPlayerName(cli, hp, buf, &size) == DP_OK);
  CHECK(strcmp(((DPNAME *)buf)->lpszShortNameA, "host") == 0);
  CHECK(strcmp(((DPNAME *)buf)->lpszLongNameA, "long name") == 0);
  size = 2;
  CHECK(IDirectPlay4_GetPlayerName(cli, hp, buf, &size) == DPERR_BUFFERTOOSMALL);
  CHECK(size == sizeof(DPNAME) + 5 + 10);
  /* The Unicode interface gives Unicode names. */
  CHECK(IDirectPlay4_QueryInterface(cli, &IID_IDirectPlay4, (LPVOID *)&cliw) == DP_OK);
  size = sizeof(buf);
  CHECK(IDirectPlay4_GetPlayerName(cliw, hp, buf, &size) == DP_OK);
  CHECK(size == sizeof(DPNAME) + 5 * sizeof(WCHAR) + 10 * sizeof(WCHAR));
  CHECK(((DPNAME *)buf)->lpszShortName[0] == 'h' && ((DPNAME *)buf)->lpszShortName[4] == 0);
  IDirectPlay4_Release(cliw);
  /* Data from the client to the host. */
  CHECK(IDirectPlay4_Send(cli, cp, hp, DPSEND_GUARANTEED, (LPVOID) "hello", 6) == DP_OK);
  size = sizeof(buf);
  CHECK(recv_wait(host, hp, &from, buf, &size) == DP_OK);
  CHECK(from == cp && size == 6 && memcmp(buf, "hello", 6) == 0);
  /* Data from the host to the client: the event of the player. */
  CHECK(IDirectPlay4_Send(host, hp, cp, 0, (LPVOID) "world", 6) == DP_OK);
#if DP_HAVE_EVENTS
  for (i = 0; i < 100 && WaitForSingleObject(ev, 0) != WAIT_OBJECT_0; i++) {
    pump();
    dp_sleep();
  }
  CHECK(i < 100);
#else
  for (i = 0; i < 100 && IDirectPlay4_GetMessageCount(cli, cp, &count) == DP_OK && count == 0; i++)
    dp_sleep();
#endif
  CHECK(IDirectPlay4_GetMessageCount(cli, cp, &count) == DP_OK);
  CHECK(count == 1);
  size = 1;
  CHECK(IDirectPlay4_Receive(cli, &from, &cp, DPRECEIVE_TOPLAYER, buf, &size) ==
        DPERR_BUFFERTOOSMALL);
  CHECK(size == 6);
  size = sizeof(buf);
  CHECK(IDirectPlay4_Receive(cli, &from, &cp, DPRECEIVE_TOPLAYER | DPRECEIVE_PEEK, buf, &size) ==
        DP_OK);
  CHECK(IDirectPlay4_GetMessageQueue(cli, 0, 0, DPMESSAGEQUEUE_RECEIVE, &count, &bytes) == DP_OK);
  CHECK(count == 1 && bytes == 6);
  size = sizeof(buf);
  CHECK(IDirectPlay4_Receive(cli, &from, &cp, DPRECEIVE_TOPLAYER, buf, &size) == DP_OK);
  CHECK(from == hp && memcmp(buf, "world", 6) == 0);
  size = sizeof(buf);
  CHECK(IDirectPlay4_Receive(cli, &from, &cp, DPRECEIVE_TOPLAYER, buf, &size) == DPERR_NOMESSAGES);
  /* A group with both players. */
  {
    DPNAME n;
    memset(&n, 0, sizeof(n));
    n.dwSize = sizeof(n);
    n.lpszShortNameA = (LPSTR) "group";
    CHECK(IDirectPlay4_CreateGroup(host, &grp, &n, NULL, 0, DPGROUP_STAGINGAREA) == DP_OK);
  }
  CHECK(recv_sys(cli, cp, buf, sizeof(buf)) == DPSYS_CREATEPLAYERORGROUP);
  CHECK(((DPMSG_CREATEPLAYERORGROUP *)buf)->dwPlayerType == DPPLAYERTYPE_GROUP);
  CHECK(IDirectPlay4_AddPlayerToGroup(host, grp, hp) == DP_OK);
  CHECK(IDirectPlay4_AddPlayerToGroup(cli, grp, cp) == DP_OK);
  CHECK(IDirectPlay4_AddPlayerToGroup(cli, grp, cp) == DPERR_INVALIDPLAYER);
  CHECK(recv_sys(cli, cp, buf, sizeof(buf)) == DPSYS_ADDPLAYERTOGROUP);
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_ADDPLAYERTOGROUP);
  CHECK(((DPMSG_ADDPLAYERTOGROUP *)buf)->dpIdPlayer == cp);
  CHECK(IDirectPlay4_Send(host, hp, grp, DPSEND_GUARANTEED, (LPVOID) "to group", 9) == DP_OK);
  size = sizeof(buf);
  CHECK(recv_wait(cli, cp, &from, buf, &size) == DP_OK);
  CHECK(from == hp && strcmp((char *)buf, "to group") == 0);
  CHECK(IDirectPlay4_GetMessageCount(host, hp, &count) == DP_OK && count == 0);
  /* A subgroup, a shortcut and the owner of a group. */
  CHECK(IDirectPlay4_CreateGroupInGroup(cli, grp, &sub, NULL, NULL, 0, 0) == DP_OK);
  CHECK(IDirectPlay4_GetGroupParent(host, sub, &from) == DP_OK && from == grp);
  CHECK(IDirectPlay4_SetGroupOwner(host, grp, cp) == DP_OK);
  WAIT_FOR(IDirectPlay4_GetGroupOwner(cli, grp, &from) == DP_OK && from == cp);
  drain(cli);
  drain(host);
  /* StartSession: the players of the staging area. */
  CHECK(IDirectPlay4_StartSession(host, 0, grp) == DP_OK);
  CHECK(recv_sys(cli, cp, buf, sizeof(buf)) == DPSYS_STARTSESSION);
  CHECK(((DPMSG_STARTSESSION *)buf)->lpConn->lpSessionDesc->dwMaxPlayers == 3);
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_STARTSESSION);
  /* Destroying a group destroys its subgroups. */
  CHECK(IDirectPlay4_DestroyGroup(host, grp) == DP_OK);
  WAIT_FOR(IDirectPlay4_GetGroupParent(cli, sub, &from) == DPERR_INVALIDGROUP);
  drain(cli);
  /* Player data and names. */
  CHECK(IDirectPlay4_SetPlayerData(cli, cp, (LPVOID) "new", 4, 0) == DP_OK);
  CHECK(IDirectPlay4_SetPlayerData(host, cp, (LPVOID) "loc", 4, DPSET_LOCAL) == DP_OK);
  CHECK(IDirectPlay4_SetPlayerData(host, cp, (LPVOID) "no", 3, 0) == DPERR_ACCESSDENIED);
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_SETPLAYERORGROUPDATA);
  size = sizeof(buf);
  CHECK(IDirectPlay4_GetPlayerData(host, cp, buf, &size, DPGET_REMOTE) == DP_OK);
  CHECK(size == 4 && strcmp((char *)buf, "new") == 0);
  size = sizeof(buf);
  CHECK(IDirectPlay4_GetPlayerData(host, cp, buf, &size, DPGET_LOCAL) == DP_OK);
  CHECK(size == 4 && strcmp((char *)buf, "loc") == 0);
  {
    DPNAME n;
    memset(&n, 0, sizeof(n));
    n.dwSize = sizeof(n);
    n.lpszShortNameA = (LPSTR) "renamed";
    CHECK(IDirectPlay4_SetPlayerName(cli, cp, &n, 0) == DP_OK);
  }
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_SETPLAYERORGROUPNAME);
  CHECK(strcmp(((DPMSG_SETPLAYERORGROUPNAME *)buf)->dpnName.lpszShortNameA, "renamed") == 0);
  /* Chat. */
  memset(&chat, 0, sizeof(chat));
  chat.dwSize = sizeof(chat);
  chat.lpszMessageA = (LPSTR) "good game";
  CHECK(IDirectPlay4_SendChatMessage(cli, cp, DPID_ALLPLAYERS, 0, &chat) == DP_OK);
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_CHAT);
  CHECK(((DPMSG_CHAT *)buf)->idFromPlayer == cp);
  CHECK(strcmp(((DPMSG_CHAT *)buf)->lpChat->lpszMessageA, "good game") == 0);
  /* The session description. */
  make_desc(&sd, "renamed session", NULL, 3);
  CHECK(IDirectPlay4_SetSessionDesc(cli, &sd, 0) == DPERR_ACCESSDENIED);
  CHECK(IDirectPlay4_SetSessionDesc(host, &sd, 0) == DP_OK);
  CHECK(recv_sys(cli, cp, buf, sizeof(buf)) == DPSYS_SETSESSIONDESC);
  size = sizeof(buf);
  CHECK(IDirectPlay4_GetSessionDesc(cli, buf, &size) == DP_OK);
  CHECK(strcmp(((DPSESSIONDESC2 *)buf)->lpszSessionNameA, "renamed session") == 0);
  CHECK(((DPSESSIONDESC2 *)buf)->dwCurrentPlayers == 2);
  /* A large guaranteed message, with lost datagrams. */
  big = (unsigned char *)malloc(bigsize);
  for (i = 0; big && i < bigsize; i++)
    big[i] = (unsigned char)(i * 7 + (i >> 8));
  dp_loop_loss = loss;
  if (big) {
    unsigned char *in = (unsigned char *)malloc(bigsize);
    CHECK(IDirectPlay4_Send(host, hp, cp, DPSEND_GUARANTEED, big, bigsize) == DP_OK);
    size = bigsize;
    CHECK(in && recv_wait(cli, cp, &from, in, &size) == DP_OK);
    CHECK(size == bigsize && in && memcmp(in, big, bigsize) == 0);
    free(in);
    free(big);
  }
  /* Many guaranteed messages arrive in order. */
  for (i = 0; i < 100; i++)
    CHECK(IDirectPlay4_Send(cli, cp, hp, DPSEND_GUARANTEED, &i, sizeof(i)) == DP_OK);
  for (i = 0; i < 100; i++) {
    DWORD v = 0xFFFF;
    size = sizeof(v);
    CHECK(recv_wait(host, hp, &from, &v, &size) == DP_OK);
    CHECK(v == i);
  }
  dp_loop_loss = 0;
  /* SendEx with DPSEND_ASYNC gives a DPSYS_SENDCOMPLETE message. */
  {
    DWORD id = 0;
    CHECK(IDirectPlay4_SendEx(cli, cp, hp, DPSEND_ASYNC | DPSEND_GUARANTEED, (LPVOID) "x", 2, 0, 0,
                              (LPVOID)&id, &id) == DPERR_PENDING);
    CHECK(id != 0);
    CHECK(recv_sys(cli, cp, buf, sizeof(buf)) == DPSYS_SENDCOMPLETE);
    CHECK(((DPMSG_SENDCOMPLETE *)buf)->dwMsgID == id);
    drain(host);
  }
  /* The session is full at 3 players. */
  cp2 = make_player(cli, "second", 0, 0);
  {
    DPID x = 0;
    CHECK(IDirectPlay4_CreatePlayer(cli, &x, NULL, 0, NULL, 0, 0) == DPERR_CANTADDPLAYER);
  }
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_CREATEPLAYERORGROUP);
  /* The client destroys a player. */
  CHECK(IDirectPlay4_DestroyPlayer(cli, cp) == DP_OK);
  CHECK(IDirectPlay4_DestroyPlayer(host, cp2) == DPERR_ACCESSDENIED);
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_DESTROYPLAYERORGROUP);
  CHECK(((DPMSG_DESTROYPLAYERORGROUP *)buf)->dpId == cp);
  CHECK(((DPMSG_DESTROYPLAYERORGROUP *)buf)->dwLocalDataSize == 4);
  /* The client leaves: the host receives the end of its last player. */
  CHECK(IDirectPlay4_Release(cli) == 0);
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_DESTROYPLAYERORGROUP);
  CHECK(((DPMSG_DESTROYPLAYERORGROUP *)buf)->dpId == cp2);
#if DP_HAVE_EVENTS
  CloseHandle(ev);
#endif
  CHECK(IDirectPlay4_Close(host) == DP_OK);
  CHECK(IDirectPlay4_Release(host) == 0);
}

/* Tests passwords, the end of a host, and EnumSessions without wait. */
static void test_rules(const GUID *sp) {
  LPDIRECTPLAY4A host = make_dp(sp), cli = make_dp(sp);
  DPSESSIONDESC2 sd;
  found f;
  DPID cp;
  unsigned char buf[256];
  unsigned long start;
  if (!host || !cli)
    return;
  make_desc(&sd, "secret", "pw", 0);
  CHECK(IDirectPlay4_Open(host, &sd, DPOPEN_CREATE) == DP_OK);
  f = find_sessions(cli, NULL, 0);
  CHECK(f.n == 0);
  f = find_sessions(cli, NULL, DPENUMSESSIONS_PASSWORDREQUIRED);
  CHECK(f.n == 1 && (f.flags & DPSESSION_PASSWORDREQUIRED));
  CHECK(join(cli, &f.instance, "bad") == DPERR_INVALIDPASSWORD);
  CHECK(join(cli, &f.instance, "pw") == DP_OK);
  cp = make_player(cli, "c", 0, 0);
  /* The host closes: the client loses the session. */
  CHECK(IDirectPlay4_Close(host) == DP_OK);
  CHECK(recv_sys(cli, cp, buf, sizeof(buf)) == DPSYS_SESSIONLOST);
  CHECK(IDirectPlay4_Send(cli, cp, 0, 0, buf, 1) == DPERR_SESSIONLOST);
  CHECK(IDirectPlay4_Close(cli) == DP_OK);
  /* EnumSessions without wait. */
  make_desc(&sd, "async", NULL, 0);
  CHECK(IDirectPlay4_Open(host, &sd, DPOPEN_CREATE) == DP_OK);
  memset(&f, 0, sizeof(f));
  make_desc(&sd, NULL, NULL, 0);
  start = dp_ticks();
  while (f.n == 0 && dp_ticks() - start < 2000) {
    f.timeouts = 0;
    CHECK(IDirectPlay4_EnumSessions(cli, &sd, 0, on_session, &f, DPENUMSESSIONS_ASYNC) == DP_OK);
    CHECK(f.timeouts == 1);
    dp_sleep();
  }
  CHECK(f.n == 1 && strcmp(f.name, "async") == 0);
  CHECK(IDirectPlay4_EnumSessions(cli, &sd, 0, on_session, &f, DPENUMSESSIONS_STOPASYNC) == DP_OK);
  CHECK(IDirectPlay4_Release(cli) == 0);
  CHECK(IDirectPlay4_Release(host) == 0);
}

/* Runs the tests. */
/* Gives 1 when the TCP/IP provider can open a socket. On Windows 3.x,
 * the provider requires WINSOCK.DLL of the network software. */
static int tcpip_available(void) {
  dp_sp sp;
  memset(&sp, 0, sizeof(sp));
  sp.ops = dp_sp_find(&DPSPGUID_TCPIP);
  if (!sp.ops || sp.ops->open(&sp, 0) != DP_OK) {
    printf("dplay: TCP/IP is not available, test skipped\n");
    return 0;
  }
  sp.ops->close(&sp);
  return 1;
}

int main(void) {
  test_lobby();
  test_create();
  test_session(&DPSPGUID_SGFXLOOPBACK, NULL, 0);
  test_session(&DPSPGUID_SGFXLOOPBACK, NULL, 20);
  test_rules(&DPSPGUID_SGFXLOOPBACK);
  if (tcpip_available()) {
    /* TCP/IP on 127.0.0.1 with a port of the test. */
    LPDIRECTPLAYLOBBYA lob = NULL;
    unsigned char addr[128];
    DWORD size = sizeof(addr);
    WORD port = 47700;
    DPCOMPOUNDADDRESSELEMENT el[3];
    el[0].guidDataType = DPAID_ServiceProvider;
    el[0].dwDataSize = sizeof(GUID);
    el[0].lpData = (LPVOID)&DPSPGUID_TCPIP;
    el[1].guidDataType = DPAID_INet;
    el[1].dwDataSize = 10;
    el[1].lpData = (LPVOID) "127.0.0.1";
    el[2].guidDataType = DPAID_INetPort;
    el[2].dwDataSize = 2;
    el[2].lpData = &port;
    LPDIRECTPLAYLOBBY2A lob2 = NULL;
    CHECK(DirectPlayLobbyCreateA(NULL, &lob, NULL, NULL, 0) == DP_OK);
    if (lob) {
      CHECK(IDirectPlayLobby_QueryInterface(lob, &IID_IDirectPlayLobby2A, (LPVOID *)&lob2) ==
            DP_OK);
      CHECK(IDirectPlayLobby_CreateCompoundAddress(lob2, el, 3, addr, &size) == DP_OK);
      IDirectPlayLobby_Release(lob2);
      IDirectPlayLobby_Release(lob);
      test_session(&DPSPGUID_TCPIP, addr, 0);
    }
  }
  CHECK(dp_objects == NULL);
  return DONE("dplay");
}
