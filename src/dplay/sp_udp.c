/* sp_udp.c - the TCP/IP service provider: UDP datagrams on the sockets
 * of the system (BSD sockets, or Winsock on Win32).
 *
 * The host receives at the port of the session (DPAID_INetPort, or
 * DP_DEFAULT_PORT). A client uses a port that the system selects. An
 * enumeration request goes to the computer of DPAID_INet (a name or a
 * dotted address). With no DPAID_INet, it goes to the computer of the
 * environment variable SGFX_DPLAY_HOST, or else to the broadcast
 * address and to 127.0.0.1.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "dplay_int.h"

#ifdef DP_HAVE_UDP

#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <winsock.h>
typedef int sock_len;
#define CLOSESOCK closesocket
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
#if defined(_WIN32)
  static int started;
  if (!started) {
    WSADATA wd;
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
  int on = 1, buf = 256 * 1024;
#if defined(_WIN32)
  SOCKET s;
  u_long nb = 1;
#else
  int s;
#endif
  if (!net_start())
    return DPERR_NOCONNECTION;
  s = socket(AF_INET, SOCK_DGRAM, 0);
#if defined(_WIN32)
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
#if defined(_WIN32)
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
#if defined(_WIN32)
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
