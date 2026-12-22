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
#include "dplay/ipnet.h"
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
  DWORD size, count, bytes, i;
  DWORD bigsize = DP_MAX_MSG < 20000 ? 15000 : 20000; /* Windows 3.x: at most 16384 */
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
    /* Wait for the message itself, because it can arrive late. */
    size = sizeof(buf);
    CHECK(recv_wait(host, hp, &from, buf, &size) == DP_OK);
    CHECK(size == 2 && buf[0] == 'x');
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

/* Makes a TCP/IP address with DPAID_INet and DPAID_INetPort. Gives 1
 * on success. */
static int make_tcp_addr(unsigned char *addr, DWORD cap, const char *inet, WORD port) {
  LPDIRECTPLAYLOBBYA lob = NULL;
  LPDIRECTPLAYLOBBY2A lob2 = NULL;
  DPCOMPOUNDADDRESSELEMENT el[3];
  DWORD size = cap;
  int ok = 0;
  static WORD port_v;
  port_v = port;
  el[0].guidDataType = DPAID_ServiceProvider;
  el[0].dwDataSize = sizeof(GUID);
  el[0].lpData = (LPVOID)&DPSPGUID_TCPIP;
  el[1].guidDataType = DPAID_INet;
  el[1].dwDataSize = (DWORD)strlen(inet) + 1;
  el[1].lpData = (LPVOID)inet;
  el[2].guidDataType = DPAID_INetPort;
  el[2].dwDataSize = 2;
  el[2].lpData = &port_v;
  CHECK(DirectPlayLobbyCreateA(NULL, &lob, NULL, NULL, 0) == DP_OK);
  if (!lob)
    return 0;
  CHECK(IDirectPlayLobby_QueryInterface(lob, &IID_IDirectPlayLobby2A, (LPVOID *)&lob2) == DP_OK);
  if (lob2) {
    ok = IDirectPlayLobby_CreateCompoundAddress(lob2, el, 3, addr, &size) == DP_OK;
    CHECK(ok);
    IDirectPlayLobby_Release(lob2);
  }
  IDirectPlayLobby_Release(lob);
  return ok;
}

/* ---- A hub in memory for the IP stack ---- */

#define HUB_PORTS 3

/* A frame in the queue of a hub port. */
typedef struct hub_frame {
  struct hub_frame *next;
  int len;
  unsigned char data[1];
} hub_frame;

/* A port of the hub: a frame driver and its queue. */
typedef struct hub_port {
  ipn_ether eth; /* first: the stack gives this pointer */
  int id;
  hub_frame *head, *tail;
} hub_port;

static hub_port hub[HUB_PORTS];
static ipn_if nifs[HUB_PORTS]; /* 0: host, 1: client (DHCP), 2: server and gateway */
static int dhcp_sock = -1, dhcp_offers, dhcp_acks;

/* Sends a frame to all the other ports. dp_loop_loss drops frames. */
static int hub_send(ipn_ether *e, const void *frame, int len) {
  int i, from = ((hub_port *)e)->id;
  for (i = 0; i < HUB_PORTS; i++) {
    hub_frame *f;
    if (i == from || (dp_loop_loss > 0 && (int)(dp_random() % 100) < dp_loop_loss))
      continue;
    f = (hub_frame *)malloc(sizeof(*f) + (size_t)len);
    if (!f)
      return -1;
    f->next = NULL;
    f->len = len;
    memcpy(f->data, frame, (size_t)len);
    if (hub[i].tail)
      hub[i].tail->next = f;
    else
      hub[i].head = f;
    hub[i].tail = f;
  }
  return 0;
}

/* Writes a DHCP reply of a type for the client at m (a request). */
static int dhcp_reply_make(unsigned char *m, int type) {
  unsigned char *o = m + 240;
  static const unsigned char opts[] = {54, 4, 10, 0, 0, 254, 1, 4, 255, 255, 255, 0,
                                       3,  4, 10, 0, 0, 254, 51, 4, 0, 1, 0, 0, 255};
  m[0] = 2;
  m[16] = 10; /* yiaddr 10.0.0.2 */
  m[17] = 0;
  m[18] = 0;
  m[19] = 2;
  *o++ = 53;
  *o++ = 1;
  *o++ = (unsigned char)type;
  memcpy(o, opts, sizeof(opts));
  return 300;
}

/* The DHCP server on port 2: answers a discover with an offer and a
 * request with an ack. */
static void dhcp_server(void) {
  unsigned char m[600];
  uint32_t ip;
  uint16_t port;
  int n;
  if (dhcp_sock < 0)
    return;
  ipn_poll(&nifs[2]);
  while ((n = ipn_recvfrom(&nifs[2], dhcp_sock, &ip, &port, m, (int)sizeof(m))) >= 0) {
    int type = 0;
    if (n < 243 || m[0] != 1 || m[240] != 53)
      continue;
    if (m[242] == 1)
      type = 2, dhcp_offers++;
    else if (m[242] == 3)
      type = 5, dhcp_acks++;
    if (type)
      ipn_sendto(&nifs[2], dhcp_sock, 0xFFFFFFFFUL, 68, m, dhcp_reply_make(m, type));
  }
}

/* Takes a frame from the queue of a port. The server and gateway on
 * port 2 operates first, thus one thread is sufficient. */
static int hub_recv(ipn_ether *e, void *frame, int cap) {
  static int busy;
  hub_port *p = (hub_port *)e;
  hub_frame *f;
  int n;
  if (!busy && p->id != 2) {
    busy = 1;
    dhcp_server();
    busy = 0;
  }
  f = p->head;
  if (!f)
    return -1;
  p->head = f->next;
  if (!p->head)
    p->tail = NULL;
  n = f->len < cap ? f->len : cap;
  memcpy(frame, f->data, (size_t)n);
  free(f);
  return n;
}

/* Releases the frames and the interfaces of the hub. */
static void hub_free(void) {
  int i;
  for (i = 0; i < HUB_PORTS; i++) {
    while (hub[i].head) {
      hub_frame *f = hub[i].head;
      hub[i].head = f->next;
      free(f);
    }
    hub[i].tail = NULL;
    ipn_free(&nifs[i]);
  }
}

/* Gives the interface of an endpoint: the host on port 0, the client
 * on port 1. */
static ipn_if *select_if(int host) {
  return host ? &nifs[0] : &nifs[1];
}

/* Polls all the interfaces until socket s of interface i has a
 * datagram, or 2 seconds pass. Gives the length or -1. */
static int hub_wait(int i, int s, uint32_t *ip, uint16_t *port, void *buf, int cap) {
  unsigned long start = dp_ticks();
  do {
    int j, n;
    for (j = 0; j < HUB_PORTS; j++)
      ipn_poll(&nifs[j]);
    n = ipn_recvfrom(&nifs[i], s, ip, port, buf, cap);
    if (n >= 0)
      return n;
    dp_sleep();
  } while (dp_ticks() - start < 2000);
  return -1;
}

/* Tests the IP stack: addresses, DHCP, ARP, UDP, broadcasts and the
 * gateway. */
static void test_ipnet(void) {
  int i, s0, s1, s2;
  uint32_t ip;
  uint16_t port;
  char buf[64];
  CHECK(ipn_parse("10.0.0.1") == 0x0A000001UL);
  CHECK(ipn_parse("192.168.1.20/24") == 0xC0A80114UL);
  CHECK(ipn_parse("1.2.3") == 0 && ipn_parse("256.1.1.1") == 0 && ipn_parse("1.2.3.4x") == 0);
  for (i = 0; i < HUB_PORTS; i++) {
    hub[i].id = i;
    hub[i].eth.send = hub_send;
    hub[i].eth.recv = hub_recv;
    hub[i].eth.mac[0] = 2;
    hub[i].eth.mac[5] = (unsigned char)(i + 1);
    ipn_init(&nifs[i], &hub[i].eth);
  }
  ipn_set_address(&nifs[0], 0x0A000001UL, 0xFFFFFF00UL, 0);
  ipn_set_address(&nifs[2], 0x0A0000FEUL, 0xFFFFFF00UL, 0);
  dhcp_sock = ipn_open(&nifs[2], 67);
  CHECK(dhcp_sock >= 0);
  CHECK(ipn_open(&nifs[2], 67) == -1);
  /* DHCP gives the client its address, its mask and its gateway. */
  CHECK(ipn_dhcp(&nifs[1], 5000) == 0);
  CHECK(nifs[1].ip == 0x0A000002UL && nifs[1].mask == 0xFFFFFF00UL);
  CHECK(nifs[1].gw == 0x0A0000FEUL);
  CHECK(dhcp_offers >= 1 && dhcp_acks >= 1);
  /* UDP after ARP, in the two directions. */
  s0 = ipn_open(&nifs[0], 5000);
  s1 = ipn_open(&nifs[1], 0);
  CHECK(s0 >= 0 && s1 >= 0 && ipn_port(&nifs[1], s1) >= 49152U);
  CHECK(ipn_sendto(&nifs[1], s1, 0x0A000001UL, 5000, "ping", 5) == 0);
  CHECK(hub_wait(0, s0, &ip, &port, buf, sizeof(buf)) == 5);
  CHECK(ip == 0x0A000002UL && port == ipn_port(&nifs[1], s1) && strcmp(buf, "ping") == 0);
  CHECK(ipn_sendto(&nifs[0], s0, ip, port, "pong", 5) == 0);
  CHECK(hub_wait(1, s1, &ip, &port, buf, sizeof(buf)) == 5);
  CHECK(ip == 0x0A000001UL && port == 5000 && strcmp(buf, "pong") == 0);
  /* A broadcast comes to the other computers and to this computer. */
  s2 = ipn_open(&nifs[0], ipn_port(&nifs[1], s1));
  CHECK(s2 >= 0);
  CHECK(ipn_sendto(&nifs[0], s0, 0xFFFFFFFFUL, ipn_port(&nifs[1], s1), "all", 4) == 0);
  CHECK(hub_wait(1, s1, &ip, &port, buf, sizeof(buf)) == 4 && strcmp(buf, "all") == 0);
  CHECK(hub_wait(0, s2, &ip, &port, buf, sizeof(buf)) == 4 && ip == 0x0A000001UL);
  /* A datagram to this computer does not go on the network. */
  CHECK(ipn_sendto(&nifs[0], s0, 0x0A000001UL, 5000, "self", 5) == 0);
  CHECK(ipn_recvfrom(&nifs[0], s0, &ip, &port, buf, sizeof(buf)) == 5 && port == 5000);
  /* An address on an other network goes to the gateway. */
  CHECK(ipn_sendto(&nifs[1], s1, 0xC0A80505UL, 1, "far", 4) == 0);
  CHECK(hub_wait(1, s1, &ip, &port, buf, sizeof(buf)) == -1);
  for (i = 0; i < IPN_ARP && nifs[1].arp[i].ip != 0x0A0000FEUL; i++)
    ;
  CHECK(i < IPN_ARP && nifs[1].arp[i].state == 2);
  ipn_close(&nifs[0], s0);
  ipn_close(&nifs[0], s2);
  ipn_close(&nifs[1], s1);
}

#if defined(__MSDOS__) && !defined(SGFX_WINDOWS)
#include <dpmi.h>

/* A packet driver for the test, in real mode: it gives each frame that
 * the program sends back to the receiver of the program. Its Ethernet
 * address is 02:00:00:00:00:42.
 *
 *   start:   jmp handler ; nop ; "PKT DRVR",0
 *   roff, rseg: the receiver ; hcount: the next handle (1)
 *   handler: ah=2: access_type: save ES:DI, give a handle
 *            ah=3: release_type ; ah=6: get_address
 *            ah=4: send_pkt: call the receiver with AX=0, copy the
 *            frame to ES:DI, call the receiver with AX=1
 *            other: DH=11 (bad command), carry set
 *   All the functions return with retf 2 (the carry flag is the result). */
static const unsigned char fake_driver[] = {
    0xEB, 0x10, 0x90, 0x50, 0x4B, 0x54, 0x20, 0x44, 0x52, 0x56, 0x52, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x00, 0x80, 0xFC, 0x02, 0x74, 0x15, 0x80, 0xFC, 0x03, 0x74, 0x23,
    0x80, 0xFC, 0x04, 0x74, 0x3B, 0x80, 0xFC, 0x06, 0x74, 0x1D, 0xB6, 0x0B, 0xF9, 0xCA,
    0x02, 0x00, 0x2E, 0x89, 0x3E, 0x0C, 0x00, 0x2E, 0x8C, 0x06, 0x0E, 0x00, 0x2E, 0xA1,
    0x10, 0x00, 0x2E, 0xFF, 0x06, 0x10, 0x00, 0xF8, 0xCA, 0x02, 0x00, 0x26, 0xC6, 0x05,
    0x02, 0x26, 0xC7, 0x45, 0x01, 0x00, 0x00, 0x26, 0xC7, 0x45, 0x03, 0x00, 0x00, 0x26,
    0xC6, 0x45, 0x05, 0x42, 0xF8, 0xCA, 0x02, 0x00, 0x50, 0x53, 0x51, 0x56, 0x57, 0x1E,
    0x06, 0x1E, 0x56, 0x51, 0x31, 0xC0, 0xBB, 0x01, 0x00, 0x2E, 0xFF, 0x1E, 0x0C, 0x00,
    0x59, 0x5E, 0x1F, 0x8C, 0xC0, 0x09, 0xF8, 0x74, 0x12, 0x57, 0x06, 0xFC, 0xF3, 0xA4,
    0x1F, 0x5E, 0xB8, 0x01, 0x00, 0xBB, 0x01, 0x00, 0x2E, 0xFF, 0x1E, 0x0C, 0x00, 0x07,
    0x1F, 0x5F, 0x5E, 0x59, 0x5B, 0x58, 0xF8, 0xCA, 0x02, 0x00};

static __dpmi_paddr fake_old;

/* Puts the old vector of interrupt 0x60 back. softgfx releases its
 * access types before (atexit runs in the opposite order). */
static void fake_remove(void) {
  __dpmi_set_real_mode_interrupt_vector(0x60, &fake_old);
}

/* Tests the frame driver of the packet driver with the packet driver
 * of the test. Then the TCP/IP provider has an interface, and the
 * TCP/IP test operates in this computer. */
static void test_pktdrv(void) {
  unsigned char out[600], in[700];
  __dpmi_paddr p;
  ipn_if *nif;
  int v, sel, seg, i, j;
  for (v = 0x60; v <= 0x80; v++) {
    volatile unsigned short *ivt = (volatile unsigned short *)(uintptr_t)(v * 4);
    unsigned long lin = ((unsigned long)ivt[1] << 4) + ivt[0];
    if (lin && memcmp((const void *)(uintptr_t)(lin + 3), "PKT DRVR", 8) == 0) {
      printf("dplay: this computer has a packet driver, test skipped\n");
      return;
    }
  }
  seg = __dpmi_allocate_dos_memory((int)(sizeof(fake_driver) + 15) / 16, &sel);
  CHECK(seg > 0);
  if (seg <= 0)
    return;
  memcpy((void *)(uintptr_t)((unsigned long)seg << 4), fake_driver, sizeof(fake_driver));
  CHECK(__dpmi_get_real_mode_interrupt_vector(0x60, &fake_old) == 0);
  atexit(fake_remove);
  p.offset32 = 0;
  p.selector = (unsigned short)seg;
  CHECK(__dpmi_set_real_mode_interrupt_vector(0x60, &p) == 0);
  nif = dp_ipnet_default();
  CHECK(nif != NULL);
  if (!nif)
    return;
  CHECK(nif->eth->mac[0] == 2 && nif->eth->mac[5] == 0x42);
  /* More frames than the ring has slots. */
  for (i = 0; i < 40; i++) {
    int len = 60 + i * 13;
    for (j = 0; j < len; j++)
      out[j] = (unsigned char)(i + j * 3);
    CHECK(nif->eth->send(nif->eth, out, len) == 0);
    CHECK(nif->eth->recv(nif->eth, in, (int)sizeof(in)) == len);
    CHECK(memcmp(in, out, (size_t)len) == 0);
  }
  CHECK(nif->eth->recv(nif->eth, in, (int)sizeof(in)) == -1);
  /* Two frames wait in the ring. */
  CHECK(nif->eth->send(nif->eth, out, 70) == 0 && nif->eth->send(nif->eth, out, 80) == 0);
  CHECK(nif->eth->recv(nif->eth, in, (int)sizeof(in)) == 70);
  CHECK(nif->eth->recv(nif->eth, in, (int)sizeof(in)) == 80);
  ipn_set_address(nif, 0x0A090909UL, 0xFFFFFF00UL, 0);
}
#else
/* Only DOS has packet drivers. */
static void test_pktdrv(void) {
}
#endif

/* The players of an enumeration callback. */
typedef struct seen {
  int n, groups;
  DWORD flags;
  char names[128];
} seen;

/* Records one player or group of an enumeration of IDirectPlay4. */
static BOOL FAR PASCAL on_player(DPID id, DWORD type, LPCDPNAME name, DWORD flags, LPVOID ctx) {
  seen *s = (seen *)ctx;
  (void)id;
  if (type == DPPLAYERTYPE_GROUP)
    s->groups++;
  else
    s->n++;
  s->flags |= flags;
  if (name && name->lpszShortNameA && strlen(s->names) + strlen(name->lpszShortNameA) + 2 <
                                          sizeof(s->names)) {
    strcat(s->names, name->lpszShortNameA);
    strcat(s->names, ",");
  }
  return TRUE;
}

/* Records one player of an enumeration of IDirectPlay. */
static BOOL FAR PASCAL on_player1(DPID id, LPSTR friendly, LPSTR formal, DWORD flags, LPVOID ctx) {
  seen *s = (seen *)ctx;
  (void)id;
  (void)formal;
  s->n++;
  s->flags |= flags;
  if (friendly && strlen(s->names) + strlen(friendly) + 2 < sizeof(s->names)) {
    strcat(s->names, friendly);
    strcat(s->names, ",");
  }
  return TRUE;
}

/* The results of EnumSessions of IDirectPlay. */
typedef struct found1 {
  int n, timeouts;
  DWORD session, current;
  char name[DPSESSIONNAMELEN];
} found1;

/* Records the sessions of EnumSessions of IDirectPlay. */
static BOOL FAR PASCAL on_session1(LPDPSESSIONDESC sd, LPVOID ctx, LPDWORD timeout, DWORD flags) {
  found1 *f = (found1 *)ctx;
  (void)timeout;
  if (flags & DPESC_TIMEDOUT) {
    f->timeouts++;
    return FALSE;
  }
  CHECK(sd->dwSize == sizeof(DPSESSIONDESC) && same_guid(&sd->guidSession, &app_guid));
  f->n++;
  f->session = sd->dwSession;
  f->current = sd->dwCurrentPlayers;
  memcpy(f->name, sd->szSessionName, sizeof(f->name));
  return TRUE;
}

/* Tests the players of a remote session (DPENUMPLAYERS_SESSION) and the
 * interface of DirectPlay 1. */
static void test_v1(const GUID *sp) {
  LPDIRECTPLAY4A host = make_dp(sp), look = make_dp(sp);
  LPDIRECTPLAY cli = NULL;
  DPSESSIONDESC2 sd;
  DPSESSIONDESC d1;
  DPNAME gn;
  found f;
  found1 f1;
  seen s;
  DPID hp, hp2, grp, cp = 0, from, to;
  unsigned char buf[256];
  char fr[32], fo[32];
  DWORD size, flen, forlen, count;
  DPCAPS caps;
  HANDLE noev = 0;
  int i;
  if (!host || !look)
    return;
  CHECK(DirectPlayCreate((LPGUID)sp, &cli, NULL) == DP_OK);
  if (!cli)
    return;
  /* The host has two players and a group with one of them. */
  make_desc(&sd, "remote list", NULL, 64);
  CHECK(IDirectPlay4_Open(host, &sd, DPOPEN_CREATE) == DP_OK);
  hp = make_player(host, "alpha", 0, 0);
  hp2 = make_player(host, "beta", 0, DPPLAYER_SPECTATOR);
  memset(&gn, 0, sizeof(gn));
  gn.dwSize = sizeof(gn);
  gn.lpszShortNameA = (LPSTR) "team";
  CHECK(IDirectPlay4_CreateGroup(host, &grp, &gn, NULL, 0, 0) == DP_OK);
  CHECK(IDirectPlay4_AddPlayerToGroup(host, grp, hp2) == DP_OK);

  /* An object out of the session lists the players of the session. */
  f = find_sessions(look, NULL, 0);
  CHECK(f.n == 1);
  memset(&s, 0, sizeof(s));
  CHECK(IDirectPlay4_EnumPlayers(look, &f.instance, on_player, &s, DPENUMPLAYERS_SESSION) ==
        DP_OK);
  CHECK(s.n == 2 && s.groups == 0 && strcmp(s.names, "alpha,beta,") == 0);
  CHECK((s.flags & DPENUMPLAYERS_REMOTE) && !(s.flags & DPENUMPLAYERS_LOCAL));
  memset(&s, 0, sizeof(s));
  CHECK(IDirectPlay4_EnumPlayers(look, &f.instance, on_player, &s,
                                 DPENUMPLAYERS_SESSION | DPENUMPLAYERS_SPECTATOR) == DP_OK);
  CHECK(s.n == 1 && strcmp(s.names, "beta,") == 0);
  memset(&s, 0, sizeof(s));
  CHECK(IDirectPlay4_EnumGroups(look, &f.instance, on_player, &s, DPENUMGROUPS_SESSION) == DP_OK);
  CHECK(s.groups == 1 && strcmp(s.names, "team,") == 0);
  memset(&s, 0, sizeof(s));
  CHECK(IDirectPlay4_EnumGroupPlayers(look, grp, &f.instance, on_player, &s,
                                      DPENUMPLAYERS_SESSION) == DP_OK);
  CHECK(s.n == 1 && strcmp(s.names, "beta,") == 0);
  CHECK(IDirectPlay4_EnumGroupPlayers(look, 12345, &f.instance, on_player, &s,
                                      DPENUMPLAYERS_SESSION) == DPERR_INVALIDGROUP);
  {
    GUID other = app_guid;
    other.Data1++;
    CHECK(IDirectPlay4_EnumPlayers(look, &other, on_player, &s, DPENUMPLAYERS_SESSION) ==
          DPERR_NOSESSIONS);
  }

  /* DirectPlay 1: find the session, join it, make a player. */
  memset(&d1, 0, sizeof(d1));
  d1.dwSize = sizeof(d1);
  d1.guidSession = app_guid;
  memset(&f1, 0, sizeof(f1));
  CHECK(IDirectPlay_EnumSessions(cli, &d1, 250, (LPVOID)on_session1, &f1, 0) == DP_OK);
  CHECK(f1.n == 1 && f1.timeouts == 1 && f1.session != 0 && f1.current == 2);
  CHECK(strcmp(f1.name, "remote list") == 0);
  memset(&s, 0, sizeof(s));
  CHECK(IDirectPlay_EnumPlayers(cli, f1.session, (LPVOID)on_player1, &s, DPENUMPLAYERS_PREVIOUS) ==
        DP_OK);
  CHECK(s.n == 2);
  d1.dwFlags = DPOPEN_OPENSESSION;
  d1.dwSession = f1.session;
  CHECK(IDirectPlay_Open(cli, &d1) == DP_OK);
  CHECK(IDirectPlay_CreatePlayer(cli, &cp, (LPSTR) "gamma", (LPSTR) "Gamma Player", &noev) ==
        DP_OK);
  CHECK(cp != 0);
  memset(&s, 0, sizeof(s));
  CHECK(IDirectPlay_EnumPlayers(cli, 0, (LPVOID)on_player1, &s, 0) == DP_OK);
  CHECK(s.n == 3);
  flen = 2;
  forlen = sizeof(fo);
  CHECK(IDirectPlay_GetPlayerName(cli, hp, fr, &flen, fo, &forlen) == DPERR_BUFFERTOOSMALL);
  CHECK(flen == 6);
  flen = sizeof(fr);
  CHECK(IDirectPlay_GetPlayerName(cli, hp, fr, &flen, fo, &forlen) == DP_OK);
  CHECK(strcmp(fr, "alpha") == 0 && strcmp(fo, "long name") == 0);
  memset(&caps, 0, sizeof(caps));
  caps.dwSize = 7 * sizeof(DWORD); /* the DPCAPS of DirectPlay 1 */
  CHECK(IDirectPlay_GetCaps(cli, &caps) == DP_OK);
  CHECK(caps.dwSize == 7 * sizeof(DWORD) && caps.dwMaxBufferSize != 0);

  /* The host gets the new player as a CREATEPLAYERORGROUP message. The
   * DirectPlay 1 client gets the old forms of the messages. */
  CHECK(recv_sys(host, hp, buf, sizeof(buf)) == DPSYS_CREATEPLAYERORGROUP);
  CHECK(IDirectPlay4_AddPlayerToGroup(host, grp, hp) == DP_OK);
  {
    int got_add = 0;
    for (i = 0; i < 2000 && !got_add; i++) {
      size = sizeof(buf);
      from = 0;
      to = cp;
      if (IDirectPlay_Receive(cli, &from, &to, DPRECEIVE_TOPLAYER, buf, &size) == DP_OK &&
          from == DPID_SYSMSG && ((DPMSG_GENERIC *)buf)->dwType == DPSYS_ADDPLAYERTOGROUP) {
        DPMSG_GROUPADD *m = (DPMSG_GROUPADD *)buf;
        CHECK(size == sizeof(DPMSG_GROUPADD) && m->dpIdGroup == grp && m->dpIdPlayer == hp);
        got_add = 1;
      }
      pump();
      dp_sleep();
    }
    CHECK(got_add);
  }
  /* Data in the two directions. */
  CHECK(IDirectPlay_Send(cli, cp, hp, DPSEND_GUARANTEED, (LPVOID) "v1", 3) == DP_OK);
  size = sizeof(buf);
  CHECK(recv_wait(host, hp, &from, buf, &size) == DP_OK);
  CHECK(from == cp && size == 3 && strcmp((char *)buf, "v1") == 0);
  CHECK(IDirectPlay4_Send(host, hp, cp, DPSEND_GUARANTEED, (LPVOID) "back", 5) == DP_OK);
  WAIT_FOR(IDirectPlay_GetMessageCount(cli, cp, &count) == DP_OK && count >= 1);
  size = sizeof(buf);
  from = 0;
  to = cp;
  CHECK(IDirectPlay_Receive(cli, &from, &to, DPRECEIVE_TOPLAYER | DPRECEIVE_FROMPLAYER, buf,
                            &size) != DPERR_INVALIDPARAMS);
  /* A new player of the host comes as DPMSG_ADDPLAYER. */
  drain(host);
  {
    DPID late = make_player(host, "delta", 0, 0);
    int got = 0;
    for (i = 0; i < 2000 && !got; i++) {
      size = sizeof(buf);
      to = cp;
      if (IDirectPlay_Receive(cli, &from, &to, DPRECEIVE_TOPLAYER, buf, &size) == DP_OK &&
          from == DPID_SYSMSG && ((DPMSG_GENERIC *)buf)->dwType == DPSYS_ADDPLAYER) {
        DPMSG_ADDPLAYER *m = (DPMSG_ADDPLAYER *)buf;
        CHECK(size == sizeof(DPMSG_ADDPLAYER) && m->dpId == late);
        CHECK(strcmp(m->szShortName, "delta") == 0 && strcmp(m->szLongName, "long name") == 0);
        CHECK(m->dwPlayerType == DPPLAYERTYPE_PLAYER && m->dwCurrentPlayers == 4);
        got = 1;
      }
      pump();
      dp_sleep();
    }
    CHECK(got);
  }
  /* EnableNewPlayers on the host changes the session flags. */
  {
    LPDIRECTPLAY h1 = NULL;
    CHECK(IDirectPlay4_QueryInterface(host, &IID_IDirectPlay, (LPVOID *)&h1) == DP_OK);
    if (h1) {
      DPSESSIONDESC2 *cur = (DPSESSIONDESC2 *)buf;
      CHECK(IDirectPlay_EnableNewPlayers(h1, FALSE) == DP_OK);
      size = sizeof(buf);
      CHECK(IDirectPlay4_GetSessionDesc(host, cur, &size) == DP_OK);
      CHECK(cur->dwFlags & DPSESSION_NEWPLAYERSDISABLED);
      CHECK(IDirectPlay_EnableNewPlayers(h1, TRUE) == DP_OK);
      IDirectPlay_Release(h1);
    }
  }
  /* A list longer than one datagram comes in parts. */
  for (i = 0; i < 40; i++) {
    DPNAME n;
    DPID id;
    char nm[48];
    strcpy(nm, "a player with a long name for the list  ");
    nm[38] = (char)('0' + i / 10);
    nm[39] = (char)('0' + i % 10);
    memset(&n, 0, sizeof(n));
    n.dwSize = sizeof(n);
    n.lpszShortNameA = nm;
    n.lpszLongNameA = nm;
    CHECK(IDirectPlay4_CreatePlayer(host, &id, &n, 0, NULL, 0, 0) == DP_OK);
  }
  memset(&s, 0, sizeof(s));
  CHECK(IDirectPlay4_EnumPlayers(look, &f.instance, on_player, &s, DPENUMPLAYERS_SESSION) ==
        DP_OK);
  CHECK(s.n == 44);
  CHECK(IDirectPlay_SetPlayerName(cli, cp, (LPSTR) "gamma2", NULL) == DP_OK);
  CHECK(IDirectPlay_DestroyPlayer(cli, cp) == DP_OK);
  CHECK(IDirectPlay_Close(cli) == DP_OK);
  (void)hp2;
  IDirectPlay_Release(cli);
  IDirectPlay4_Close(host);
  IDirectPlay4_Release(look);
  IDirectPlay4_Release(host);
}

int main(void) {
  unsigned char addr[128];
  test_lobby();
  test_create();
  test_session(&DPSPGUID_SGFXLOOPBACK, NULL, 0);
  test_session(&DPSPGUID_SGFXLOOPBACK, NULL, 20);
  test_rules(&DPSPGUID_SGFXLOOPBACK);
  test_v1(&DPSPGUID_SGFXLOOPBACK);
  test_pktdrv();
  /* TCP/IP on 127.0.0.1 with a port of the test. */
  if (tcpip_available() && make_tcp_addr(addr, sizeof(addr), "127.0.0.1", 47700))
    test_session(&DPSPGUID_TCPIP, addr, 0);
  /* The IP stack of DOS on a hub in memory, also with lost frames. */
  test_ipnet();
  dp_sp_test = &dp_sp_ipnet;
  dp_ipnet_select = select_if;
  if (make_tcp_addr(addr, sizeof(addr), "10.0.0.1", 47701)) {
    test_session(&DPSPGUID_TCPIP, addr, 0);
    test_session(&DPSPGUID_TCPIP, addr, 10);
  }
  dp_sp_test = NULL;
  dp_ipnet_select = NULL;
  hub_free();
  CHECK(dp_objects == NULL);
  return DONE("dplay");
}
