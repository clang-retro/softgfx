/* sp_udp.c - the TCP/IP service provider: UDP datagrams on the sockets
 * of the system (BSD sockets, or Winsock on Windows).
 *
 * The host receives at the port of the session (DPAID_INetPort, or
 * DP_DEFAULT_PORT). A client uses a port that the system selects. An
 * enumeration request goes to the computer of DPAID_INet (a name or a
 * dotted address). With no DPAID_INet, it goes to the computer of the
 * environment variable SGFX_DPLAY_HOST, or else to the broadcast
 * address and to 127.0.0.1.
 *
 * On Windows 3.x, the provider uses WINSOCK.DLL (Windows Sockets 1.1)
 * of the network software.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "dplay_int.h"

#ifdef DP_HAVE_UDP

#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* The size of the socket buffers that the provider asks for. */
#if INT_MAX > 0x7FFF
#define UDP_BUF (256 * 1024)
#else
#define UDP_BUF 0x7FFF
#endif

#if defined(SGFX_WINDOWS)
#include <winsock.h>
typedef int sock_len;
#define CLOSESOCK closesocket
#if !defined(_WIN32)
/* Windows 3.x: WINSOCK.DLL comes with the network software, and many
 * computers do not have it. The provider loads the DLL when it opens,
 * thus a program starts without the DLL. The numbers are the ordinals
 * of Windows Sockets 1.1. */
static struct {
  HINSTANCE dll;
  int(WINAPI *startup)(WORD, LPWSADATA);
  SOCKET(WINAPI *socket)(int, int, int);
  int(WINAPI *setsockopt)(SOCKET, int, int, const char FAR *, int);
  int(WINAPI *bind)(SOCKET, const struct sockaddr FAR *, int);
  int(WINAPI *ioctlsocket)(SOCKET, long, u_long FAR *);
  int(WINAPI *closesocket)(SOCKET);
  int(WINAPI *sendto)(SOCKET, const char FAR *, int, int, const struct sockaddr FAR *, int);
  int(WINAPI *recvfrom)(SOCKET, char FAR *, int, int, struct sockaddr FAR *, int FAR *);
  int(WINAPI *lasterror)(void);
  unsigned long(WINAPI *inet_addr)(const char FAR *);
  struct hostent FAR *(WINAPI *gethostbyname)(const char FAR *);
} ws;

/* A function of any type. A cast from this type to an other function
 * type gives no warning. */
typedef void(WINAPI *ws_fn)(void);

/* Gives the function of WINSOCK.DLL with an ordinal. */
static ws_fn ws_proc(WORD ordinal) {
  return (ws_fn)GetProcAddress(ws.dll, MAKEINTRESOURCE(ordinal));
}

/* Loads WINSOCK.DLL one time. Gives 0 when the DLL is not available. */
static int ws_load(void) {
  UINT mode;
  if (ws.startup)
    return 1;
  if (ws.dll)
    return 0;
  /* Without this, Windows shows a dialog box when the DLL is missing. */
  mode = SetErrorMode(SEM_NOOPENFILEERRORBOX);
  ws.dll = LoadLibrary("WINSOCK.DLL");
  SetErrorMode(mode);
  if (ws.dll < HINSTANCE_ERROR) {
    ws.dll = (HINSTANCE)1; /* do not try again */
    return 0;
  }
  ws.socket = (SOCKET(WINAPI *)(int, int, int))ws_proc(23);
  ws.setsockopt = (int(WINAPI *)(SOCKET, int, int, const char FAR *, int))ws_proc(21);
  ws.bind = (int(WINAPI *)(SOCKET, const struct sockaddr FAR *, int))ws_proc(2);
  ws.ioctlsocket = (int(WINAPI *)(SOCKET, long, u_long FAR *))ws_proc(12);
  ws.closesocket = (int(WINAPI *)(SOCKET))ws_proc(3);
  ws.sendto = (int(WINAPI *)(SOCKET, const char FAR *, int, int, const struct sockaddr FAR *,
                             int))ws_proc(20);
  ws.recvfrom =
      (int(WINAPI *)(SOCKET, char FAR *, int, int, struct sockaddr FAR *, int FAR *))ws_proc(17);
  ws.lasterror = (int(WINAPI *)(void))ws_proc(111);
  ws.inet_addr = (unsigned long(WINAPI *)(const char FAR *))ws_proc(10);
  ws.gethostbyname = (struct hostent FAR * (WINAPI *)(const char FAR *)) ws_proc(52);
  if (!ws.socket || !ws.setsockopt || !ws.bind || !ws.ioctlsocket || !ws.closesocket ||
      !ws.sendto || !ws.recvfrom || !ws.lasterror || !ws.inet_addr || !ws.gethostbyname)
    return 0;
  ws.startup = (int(WINAPI *)(WORD, LPWSADATA))ws_proc(115);
  return ws.startup != NULL;
}

/* Changes the byte order of a 16-bit value (x86 is little-endian). */
static u_short ws_swap16(u_short v) {
  return (u_short)((v >> 8) | (v << 8));
}

/* Changes the byte order of a 32-bit value. */
static u_long ws_swap32(u_long v) {
  return (v >> 24) | ((v >> 8) & 0xFF00UL) | ((v << 8) & 0xFF0000UL) | (v << 24);
}

#define WSAStartup(v, d) ws.startup(v, d)
#define socket(a, b, c) ws.socket(a, b, c)
#define setsockopt(a, b, c, d, e) ws.setsockopt(a, b, c, d, e)
#define bind(a, b, c) ws.bind(a, b, c)
#define ioctlsocket(a, b, c) ws.ioctlsocket(a, b, c)
#undef CLOSESOCK
#define CLOSESOCK(a) ws.closesocket((SOCKET)(a))
#define sendto(a, b, c, d, e, f) ws.sendto(a, b, c, d, e, f)
#define recvfrom(a, b, c, d, e, f) ws.recvfrom(a, b, c, d, e, f)
#define WSAGetLastError() ws.lasterror()
#define inet_addr(a) ws.inet_addr(a)
#define gethostbyname(a) ws.gethostbyname(a)
#undef htons
#undef htonl
#define htons(v) ws_swap16(v)
#define htonl(v) ws_swap32(v)
#endif
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef socklen_t sock_len;
#define CLOSESOCK close
#endif

/* Writes a socket address into a dp_addr. */
static void to_addr(dp_addr *a, const struct sockaddr_in *sin) {
  memset(a, 0, sizeof(*a));
  memcpy(a->b, &sin->sin_addr.s_addr, 4);
  memcpy(a->b + 4, &sin->sin_port, 2);
}

/* Writes a dp_addr into a socket address. */
static void from_addr(struct sockaddr_in *sin, const dp_addr *a) {
  memset(sin, 0, sizeof(*sin));
  sin->sin_family = AF_INET;
  memcpy(&sin->sin_addr.s_addr, a->b, 4);
  memcpy(&sin->sin_port, a->b + 4, 2);
}

/* Starts Winsock one time. */
static int net_start(void) {
#if defined(SGFX_WINDOWS)
  static int started;
  if (!started) {
    WSADATA wd;
#if !defined(_WIN32)
    if (!ws_load())
      return 0;
#endif
    if (WSAStartup(MAKEWORD(1, 1), &wd) != 0)
      return 0;
    started = 1;
  }
#endif
  return 1;
}

/* Gives the port of the session. */
static unsigned short session_port(const dp_sp *sp) {
  return sp->port ? sp->port : DP_DEFAULT_PORT;
}

/* Opens a UDP socket without wait. */
static HRESULT udp_open(dp_sp *sp, int host) {
  struct sockaddr_in sin;
  int on = 1, buf = UDP_BUF;
#if defined(SGFX_WINDOWS)
  SOCKET s;
  u_long nb = 1;
#else
  int s;
#endif
  if (!net_start())
    return DPERR_NOCONNECTION;
  s = socket(AF_INET, SOCK_DGRAM, 0);
#if defined(SGFX_WINDOWS)
  if (s == INVALID_SOCKET)
    return DPERR_NOCONNECTION;
#else
  if (s < 0)
    return DPERR_NOCONNECTION;
#endif
  setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char *)&on, sizeof(on));
  /* A full window of fragments must fit in the buffers. Some systems
   * have small default buffers. */
  setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char *)&buf, sizeof(buf));
  setsockopt(s, SOL_SOCKET, SO_SNDBUF, (const char *)&buf, sizeof(buf));
  memset(&sin, 0, sizeof(sin));
  sin.sin_family = AF_INET;
  sin.sin_addr.s_addr = htonl(INADDR_ANY);
  sin.sin_port = htons(host ? session_port(sp) : 0);
  if (bind(s, (struct sockaddr *)&sin, sizeof(sin)) != 0) {
    CLOSESOCK(s);
    return host ? DPERR_CANNOTCREATESERVER : DPERR_NOCONNECTION;
  }
#if defined(SGFX_WINDOWS)
  ioctlsocket(s, FIONBIO, &nb);
#else
  fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
  sp->handle = (long)s;
  return DP_OK;
}

/* Closes the socket. */
static void udp_close(dp_sp *sp) {
  CLOSESOCK(sp->handle);
}

/* Sends a datagram. */
static int udp_send(dp_sp *sp, const dp_addr *to, const void *buf, int len) {
  struct sockaddr_in sin;
  from_addr(&sin, to);
  return sendto(sp->handle, (const char *)buf, len, 0, (struct sockaddr *)&sin, sizeof(sin)) == len
             ? 0
             : -1;
}

/* Receives a datagram without wait. */
static int udp_recv(dp_sp *sp, dp_addr *from, void *buf, int cap) {
  int i;
  /* An error of an earlier datagram (for example "port unreachable")
   * can come before the next datagram. */
  for (i = 0; i < 16; i++) {
    struct sockaddr_in sin;
    sock_len sl = sizeof(sin);
    int n = (int)recvfrom(sp->handle, (char *)buf, cap, 0, (struct sockaddr *)&sin, &sl);
    if (n >= 0) {
      to_addr(from, &sin);
      return n;
    }
#if defined(SGFX_WINDOWS)
    if (WSAGetLastError() == WSAEWOULDBLOCK)
      return -1;
#else
    if (errno == EAGAIN || errno == EWOULDBLOCK)
      return -1;
#endif
  }
  return -1;
}

/* Gives the IPv4 address of a name or of a dotted address (network
 * order). Gives 0 when the name is not known. */
static unsigned long resolve(const char *name) {
  unsigned long a = inet_addr(name);
  struct hostent *h;
  if (a != (unsigned long)INADDR_NONE)
    return a;
  h = gethostbyname(name);
  if (!h || h->h_length != 4)
    return 0;
  memcpy(&a, h->h_addr_list[0], 4);
  return a;
}

/* Gives the addresses for the enumeration requests. */
static int udp_targets(dp_sp *sp, dp_addr *out, int max) {
  struct sockaddr_in sin;
  const char *host = sp->inet;
  int n = 0;
  memset(&sin, 0, sizeof(sin));
  sin.sin_family = AF_INET;
  sin.sin_port = htons(session_port(sp));
  if (!host[0]) {
    const char *env = getenv("SGFX_DPLAY_HOST");
    if (env)
      host = env;
  }
  if (host[0]) {
    unsigned long a = resolve(host);
    if (a && max > 0) {
      sin.sin_addr.s_addr = (unsigned int)a;
      to_addr(&out[n++], &sin);
    }
    return n;
  }
  if (max > 0) {
    sin.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    to_addr(&out[n++], &sin);
  }
  if (max > 1) {
    sin.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    to_addr(&out[n++], &sin);
  }
  return n;
}

const dp_sp_ops dp_sp_udp = {
    &DPSPGUID_TCPIP, "Internet TCP/IP Connection", udp_open, udp_close, udp_send, udp_recv,
    udp_targets};

#endif
