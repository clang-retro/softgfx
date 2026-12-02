/* dpchat.c - a DirectPlay chat for clang-retro softgfx.
 *
 *   dpchat [N]              a host and a guest in this process, on the
 *                           loopback provider. The guest sends N chat
 *                           messages (default 5); the host sends each
 *                           one back. All systems.
 *   dpchat host [PORT]      a host on TCP/IP. It sends each chat
 *                           message back and stops when the guest
 *                           leaves (at most 60 seconds).
 *   dpchat join HOST [PORT] a guest on TCP/IP. It sends 5 chat
 *                           messages to the host at HOST.
 *
 * Each program writes "dpchat: ..." lines. The last line is
 * "dpchat: done" on success.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dplobby.h>
#include <softgfx.h>

/* Win16 has no events: the programs poll there. */
#if defined(SGFX_WINDOWS) && !defined(_WIN32)
#define HAVE_EVENTS 0
#else
#define HAVE_EVENTS 1
#endif

/* The application GUID of dpchat. */
static const GUID dpchat_guid = {
    0x6E1F0C2A, 0x31B4, 0x4C55, {0x9D, 0x2E, 0x44, 0x50, 0x43, 0x48, 0x41, 0x54}};

/* Writes a failure and gives 1. */
static int fail(const char *what, HRESULT hr) {
  printf("dpchat: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Gives a DirectPlay object with IDirectPlay4A for a connection
 * address, or for a service provider when addr is NULL. */
static LPDIRECTPLAY4A make_dp(const GUID *sp, LPVOID addr) {
  LPDIRECTPLAY dp1 = NULL;
  LPDIRECTPLAY4A dp = NULL;
  HRESULT hr = DirectPlayCreate(addr ? NULL : (LPGUID)sp, &dp1, NULL);
  if (FAILED(hr)) {
    fail("DirectPlayCreate", hr);
    return NULL;
  }
  hr = IDirectPlay_QueryInterface(dp1, &IID_IDirectPlay4A, (LPVOID *)&dp);
  IDirectPlay_Release(dp1);
  if (FAILED(hr)) {
    fail("QueryInterface", hr);
    return NULL;
  }
  if (addr) {
    hr = IDirectPlay4_InitializeConnection(dp, addr, 0);
    if (FAILED(hr)) {
      fail("InitializeConnection", hr);
      IDirectPlay4_Release(dp);
      return NULL;
    }
  }
  return dp;
}

/* Makes a TCP/IP address for a host name (or NULL) and a port. */
static int tcp_address(const char *host, WORD port, unsigned char *addr, DWORD *size) {
  LPDIRECTPLAYLOBBYA lob = NULL;
  DPCOMPOUNDADDRESSELEMENT el[3];
  DWORD n = 0;
  HRESULT hr;
  if (FAILED(DirectPlayLobbyCreateA(NULL, &lob, NULL, NULL, 0)))
    return 0;
  el[n].guidDataType = DPAID_ServiceProvider;
  el[n].dwDataSize = sizeof(GUID);
  el[n].lpData = (LPVOID)&DPSPGUID_TCPIP;
  n++;
  if (host) {
    el[n].guidDataType = DPAID_INet;
    el[n].dwDataSize = (DWORD)strlen(host) + 1;
    el[n].lpData = (LPVOID)host;
    n++;
  }
  if (port) {
    el[n].guidDataType = DPAID_INetPort;
    el[n].dwDataSize = sizeof(WORD);
    el[n].lpData = &port;
    n++;
  }
  hr = IDirectPlayLobby_CreateCompoundAddress(lob, el, n, addr, size);
  IDirectPlayLobby_Release(lob);
  return SUCCEEDED(hr);
}

/* The event of the local players: signaled when a message arrives. */
static HANDLE msg_event;

/* Waits at most 20 ms for a message. */
static void nap(void) {
#if HAVE_EVENTS
  if (!msg_event)
    msg_event = CreateEvent(NULL, FALSE, FALSE, NULL);
  if (msg_event)
    WaitForSingleObject(msg_event, 20);
#endif
}

/* Makes a player with a name. */
static HRESULT make_player(LPDIRECTPLAY4A dp, const char *name, DPID *id) {
  DPNAME n;
  memset(&n, 0, sizeof(n));
  n.dwSize = sizeof(n);
  n.lpszShortNameA = (LPSTR)name;
#if HAVE_EVENTS
  if (!msg_event)
    msg_event = CreateEvent(NULL, FALSE, FALSE, NULL);
#endif
  return IDirectPlay4_CreatePlayer(dp, id, &n, msg_event, NULL, 0, 0);
}

/* Sends a chat string. */
static HRESULT say(LPDIRECTPLAY4A dp, DPID from, DPID to, const char *text) {
  DPCHAT c;
  memset(&c, 0, sizeof(c));
  c.dwSize = sizeof(c);
  c.lpszMessageA = (LPSTR)text;
  return IDirectPlay4_SendChatMessage(dp, from, to, 0, &c);
}

/* Receives one message. Gives 1 for a chat message (text in out), 2
 * when a player left, 3 when the session is lost, 0 for others or
 * none. */
static int poll(LPDIRECTPLAY4A dp, DPID *from, char *out, size_t cap) {
  static unsigned char buf[1024];
  DWORD size = sizeof(buf);
  DPID f = 0, t = 0;
  DPMSG_GENERIC *g = (DPMSG_GENERIC *)buf;
  if (IDirectPlay4_Receive(dp, &f, &t, DPRECEIVE_ALL, buf, &size) != DP_OK)
    return 0;
  if (f != DPID_SYSMSG)
    return 0;
  if (g->dwType == DPSYS_CHAT) {
    DPMSG_CHAT *c = (DPMSG_CHAT *)buf;
    *from = c->idFromPlayer;
    strncpy(out, c->lpChat->lpszMessageA, cap - 1);
    out[cap - 1] = 0;
    return 1;
  }
  if (g->dwType == DPSYS_CREATEPLAYERORGROUP) {
    DPMSG_CREATEPLAYERORGROUP *c = (DPMSG_CREATEPLAYERORGROUP *)buf;
    printf("dpchat: player \"%s\" joined\n",
           c->dpnName.lpszShortNameA ? c->dpnName.lpszShortNameA : "");
  }
  if (g->dwType == DPSYS_DESTROYPLAYERORGROUP)
    return 2;
  if (g->dwType == DPSYS_SESSIONLOST)
    return 3;
  return 0;
}

/* The host: answers each chat message. */
static int host_step(LPDIRECTPLAY4A dp, DPID me) {
  char text[200], reply[240];
  DPID from = 0;
  int r = poll(dp, &from, text, sizeof(text));
  if (r == 1) {
    printf("dpchat: host got \"%s\"\n", text);
    sprintf(reply, "echo: %s", text);
    say(dp, me, from, reply);
  }
  return r;
}

/* The callback of EnumSessions: keeps the first dpchat session. */
static BOOL FAR PASCAL on_session(LPCDPSESSIONDESC2 sd, LPDWORD timeout, DWORD flags, LPVOID ctx) {
  GUID *g = (GUID *)ctx;
  (void)timeout;
  if (flags & DPESC_TIMEDOUT)
    return FALSE;
  printf("dpchat: found session \"%s\"\n", sd->lpszSessionNameA ? sd->lpszSessionNameA : "");
  *g = sd->guidInstance;
  return FALSE;
}

/* The guest: finds the session, joins it and sends n messages. host is
 * NULL when the host is in this process (it must answer too). */
static int guest(LPDIRECTPLAY4A dp, int n, LPDIRECTPLAY4A host, DPID hostme) {
  DPSESSIONDESC2 sd;
  GUID inst;
  DPID me;
  HRESULT hr;
  int i, got = 0, tries;
  unsigned long start;
  memset(&sd, 0, sizeof(sd));
  sd.dwSize = sizeof(sd);
  sd.guidApplication = dpchat_guid;
  memset(&inst, 0, sizeof(inst));
  for (tries = 0; tries < 10; tries++) {
    hr = IDirectPlay4_EnumSessions(dp, &sd, 500, on_session, &inst, 0);
    if (FAILED(hr))
      return fail("EnumSessions", hr);
    if (inst.Data1 || inst.Data2 || inst.Data3)
      break;
  }
  if (tries == 10) {
    printf("dpchat: no session\n");
    return 1;
  }
  sd.guidInstance = inst;
  hr = IDirectPlay4_Open(dp, &sd, DPOPEN_JOIN);
  if (FAILED(hr))
    return fail("Open (join)", hr);
  hr = make_player(dp, "guest", &me);
  if (FAILED(hr))
    return fail("CreatePlayer", hr);
  for (i = 1; i <= n; i++) {
    char text[64];
    sprintf(text, "message %d", i);
    say(dp, me, DPID_ALLPLAYERS, text);
  }
  start = SgfxTicks();
  while (got < n && SgfxTicks() - start < 10000) {
    char text[200];
    DPID from;
    int r, h = 0;
    if (host)
      h = host_step(host, hostme);
    r = poll(dp, &from, text, sizeof(text));
    if (r == 1) {
      printf("dpchat: guest got \"%s\"\n", text);
      got++;
    } else if (r == 3) {
      printf("dpchat: session lost\n");
      return 1;
    } else if (r == 0 && h == 0) {
      nap();
    }
  }
  printf("dpchat: %d messages\n", got);
  IDirectPlay4_Close(dp);
  return got == n ? 0 : 1;
}

/* Opens a session on dp as the host and makes its player. */
static int open_host(LPDIRECTPLAY4A dp, DPID *me) {
  DPSESSIONDESC2 sd;
  HRESULT hr;
  memset(&sd, 0, sizeof(sd));
  sd.dwSize = sizeof(sd);
  sd.dwFlags = DPSESSION_KEEPALIVE;
  sd.guidApplication = dpchat_guid;
  sd.dwMaxPlayers = 8;
  sd.lpszSessionNameA = (LPSTR) "dpchat";
  hr = IDirectPlay4_Open(dp, &sd, DPOPEN_CREATE);
  if (FAILED(hr))
    return fail("Open (create)", hr);
  hr = make_player(dp, "host", me);
  if (FAILED(hr))
    return fail("CreatePlayer", hr);
  printf("dpchat: hosting\n");
  return 0;
}

/* Runs dpchat. */
int main(int argc, char **argv) {
  int r = 1;
  if (argc >= 2 && strcmp(argv[1], "host") == 0) {
    unsigned char addr[128];
    DWORD size = sizeof(addr);
    LPDIRECTPLAY4A dp;
    DPID me;
    unsigned long start;
    if (!tcp_address(NULL, (WORD)(argc >= 3 ? atoi(argv[2]) : 0), addr, &size)) {
      printf("dpchat: no TCP/IP\n");
      return 1;
    }
    dp = make_dp(NULL, addr);
    if (!dp)
      return 1;
    if (open_host(dp, &me) == 0) {
      start = SgfxTicks();
      while (SgfxTicks() - start < 60000) {
        int s = host_step(dp, me);
        if (s == 2) {
          printf("dpchat: guest left\n");
          r = 0;
          break;
        }
        if (s == 0)
          nap();
      }
    }
    IDirectPlay4_Release(dp);
  } else if (argc >= 3 && strcmp(argv[1], "join") == 0) {
    unsigned char addr[256];
    DWORD size = sizeof(addr);
    LPDIRECTPLAY4A dp;
    if (!tcp_address(argv[2], (WORD)(argc >= 4 ? atoi(argv[3]) : 0), addr, &size)) {
      printf("dpchat: no TCP/IP\n");
      return 1;
    }
    dp = make_dp(NULL, addr);
    if (!dp)
      return 1;
    r = guest(dp, 5, NULL, 0);
    IDirectPlay4_Release(dp);
  } else {
    int n = argc >= 2 ? atoi(argv[1]) : 5;
    LPDIRECTPLAY4A host = make_dp(&DPSPGUID_SGFXLOOPBACK, NULL);
    LPDIRECTPLAY4A dp = make_dp(&DPSPGUID_SGFXLOOPBACK, NULL);
    DPID me;
    if (n < 1)
      n = 5;
    if (host && dp && open_host(host, &me) == 0)
      r = guest(dp, n, host, me);
    if (dp)
      IDirectPlay4_Release(dp);
    if (host)
      IDirectPlay4_Release(host);
  }
#if HAVE_EVENTS
  if (msg_event)
    CloseHandle(msg_event);
#endif
  if (r == 0)
    printf("dpchat: done\n");
  return r;
}
