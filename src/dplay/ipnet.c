/* ipnet.c - a small IPv4 stack (Ethernet, ARP, IPv4, UDP, ICMP echo,
 * DHCP client) and the TCP/IP service provider on it.
 *
 * DOS has no sockets. The TCP/IP provider of DOS uses this stack on a
 * packet driver (pktdrv.c). The tests use it on a hub in memory on all
 * systems.
 *
 * The stack does not fragment and does not reassemble IP packets. A
 * datagram of DirectPlay is at most DP_HDR + DP_RHDR + DP_MTU bytes,
 * thus it fits in one Ethernet frame.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "ipnet.h"

#include <stdlib.h>
#include <string.h>

#define ETH_HDR 14
#define IP_HDR 20
#define UDP_HDR 8
#define ETH_IP 0x0800
#define ETH_ARP 0x0806
#define PROTO_ICMP 1
#define PROTO_UDP 17
#define ARP_RESEND_MS 1000UL
#define ARP_TRIES 5
#define DHCP_RESEND_MS 2000UL
#define DHCP_CLIENT 68
#define DHCP_SERVER 67
#define IP_BROADCAST 0xFFFFFFFFUL

static const unsigned char mac_bcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

/* Reads a 16-bit value in network order. */
static uint16_t get16(const unsigned char *p) {
  return (uint16_t)((p[0] << 8) | p[1]);
}

/* Reads a 32-bit value in network order. */
static uint32_t get32n(const unsigned char *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* Writes a 16-bit value in network order. */
static void put16(unsigned char *p, uint16_t v) {
  p[0] = (unsigned char)(v >> 8);
  p[1] = (unsigned char)v;
}

/* Writes a 32-bit value in network order. */
static void put32n(unsigned char *p, uint32_t v) {
  p[0] = (unsigned char)(v >> 24);
  p[1] = (unsigned char)(v >> 16);
  p[2] = (unsigned char)(v >> 8);
  p[3] = (unsigned char)v;
}

/* Adds bytes to a one's complement sum of 16-bit words. */
static uint32_t csum_add(uint32_t sum, const unsigned char *p, int len) {
  while (len > 1) {
    sum += get16(p);
    p += 2;
    len -= 2;
  }
  if (len)
    sum += (uint32_t)p[0] << 8;
  return sum;
}

/* Gives the one's complement of a folded sum. */
static uint16_t csum_end(uint32_t sum) {
  while (sum >> 16)
    sum = (sum & 0xFFFF) + (sum >> 16);
  return (uint16_t)~sum;
}

/* Gives the UDP checksum of a segment (pseudo header too). */
static uint16_t udp_csum(uint32_t src, uint32_t dst, const unsigned char *udp, int len) {
  unsigned char ph[12];
  uint16_t c;
  put32n(ph, src);
  put32n(ph + 4, dst);
  ph[8] = 0;
  ph[9] = PROTO_UDP;
  put16(ph + 10, (uint16_t)len);
  c = csum_end(csum_add(csum_add(0, ph, 12), udp, len));
  return c ? c : 0xFFFF;
}

uint32_t ipn_parse(const char *s) {
  uint32_t a = 0;
  int i;
  for (i = 0; i < 4; i++) {
    unsigned v = 0;
    int n = 0;
    while (*s >= '0' && *s <= '9' && n < 4) {
      v = v * 10 + (unsigned)(*s++ - '0');
      n++;
    }
    if (!n || v > 255)
      return 0;
    a = (a << 8) | v;
    if (i < 3 && *s++ != '.')
      return 0;
  }
  return *s == 0 || *s == '/' ? a : 0;
}

void ipn_init(ipn_if *nif, ipn_ether *eth) {
  memset(nif, 0, sizeof(*nif));
  nif->eth = eth;
  nif->ip_id = (uint16_t)dp_random();
  nif->next_port = (uint16_t)(49152U + dp_random() % 16000U);
}

/* Releases the datagrams in the queue of a socket. */
static void sock_flush(ipn_sock *k) {
  while (k->head) {
    ipn_dgram *d = k->head;
    k->head = d->next;
    free(d);
  }
  k->tail = NULL;
  k->count = 0;
}

void ipn_free(ipn_if *nif) {
  int i;
  for (i = 0; i < IPN_SOCKS; i++)
    sock_flush(&nif->socks[i]);
  for (i = 0; i < IPN_ARP; i++) {
    free(nif->arp[i].pending);
    nif->arp[i].pending = NULL;
  }
}

void ipn_set_address(ipn_if *nif, uint32_t ip, uint32_t mask, uint32_t gw) {
  nif->ip = ip;
  nif->mask = mask;
  nif->gw = gw;
}

/* Gives 1 when ip is a broadcast address for the interface. */
static int is_bcast(const ipn_if *nif, uint32_t ip) {
  return ip == IP_BROADCAST || (nif->mask && nif->mask != IP_BROADCAST &&
                                (ip & ~nif->mask) == ~nif->mask && (ip & nif->mask) ==
                                (nif->ip & nif->mask));
}

/* Gives 1 when ip is an address of this computer. */
static int is_local(const ipn_if *nif, uint32_t ip) {
  return (ip >> 24) == 127 || (nif->ip && ip == nif->ip);
}

/* Sends a frame of the interface: the destination, the type and len
 * bytes of payload at nif->frame + ETH_HDR. */
static int eth_send(ipn_if *nif, const unsigned char *dst, uint16_t type, int len) {
  unsigned char *f = nif->frame;
  memcpy(f, dst, 6);
  memcpy(f + 6, nif->eth->mac, 6);
  put16(f + 12, type);
  len += ETH_HDR;
  if (len < 60) {
    memset(f + len, 0, (size_t)(60 - len));
    len = 60;
  }
  return nif->eth->send(nif->eth, f, len);
}

/* Sends an ARP packet. */
static void arp_send(ipn_if *nif, uint16_t op, const unsigned char *tmac, uint32_t tip,
                     const unsigned char *dst) {
  unsigned char *a = nif->frame + ETH_HDR;
  put16(a, 1);
  put16(a + 2, ETH_IP);
  a[4] = 6;
  a[5] = 4;
  put16(a + 6, op);
  memcpy(a + 8, nif->eth->mac, 6);
  put32n(a + 14, nif->ip);
  memcpy(a + 18, tmac, 6);
  put32n(a + 24, tip);
  eth_send(nif, dst, ETH_ARP, 28);
}

/* Gives the ARP entry of an address, or NULL. */
static ipn_arp *arp_find(ipn_if *nif, uint32_t ip) {
  int i;
  for (i = 0; i < IPN_ARP; i++)
    if (nif->arp[i].state && nif->arp[i].ip == ip)
      return &nif->arp[i];
  return NULL;
}

/* Gives a free ARP entry, or the oldest entry. */
static ipn_arp *arp_new(ipn_if *nif) {
  ipn_arp *e = &nif->arp[0];
  int i;
  for (i = 0; i < IPN_ARP; i++) {
    if (!nif->arp[i].state)
      return &nif->arp[i];
    if ((long)(nif->arp[i].time - e->time) < 0)
      e = &nif->arp[i];
  }
  free(e->pending);
  memset(e, 0, sizeof(*e));
  return e;
}

/* Sends an IP packet (header and payload in pkt) to an Ethernet
 * address. */
static int ip_frame(ipn_if *nif, const unsigned char *mac, const unsigned char *pkt, int len) {
  memcpy(nif->frame + ETH_HDR, pkt, (size_t)len);
  return eth_send(nif, mac, ETH_IP, len);
}

static void ip_input(ipn_if *nif, const unsigned char *p, int len);

/* Sends an IP packet to the next hop of its destination. When the
 * Ethernet address is not known, the packet waits for the ARP reply.
 * Gives 0 or -1. */
static int ip_route(ipn_if *nif, unsigned char *pkt, int len) {
  uint32_t dst = get32n(pkt + 16), hop;
  ipn_arp *e;
  if (is_local(nif, dst)) {
    ip_input(nif, pkt, len);
    return 0;
  }
  if (is_bcast(nif, dst)) {
    /* A broadcast also comes to the sockets of this computer. */
    int r = ip_frame(nif, mac_bcast, pkt, len);
    if (nif->ip)
      ip_input(nif, pkt, len);
    return r;
  }
  if (!nif->ip)
    return -1;
  hop = (dst & nif->mask) == (nif->ip & nif->mask) ? dst : nif->gw;
  if (!hop)
    return -1;
  e = arp_find(nif, hop);
  if (e && e->state == 2) {
    e->time = dp_ticks();
    return ip_frame(nif, e->mac, pkt, len);
  }
  if (!e) {
    e = arp_new(nif);
    e->state = 1;
    e->ip = hop;
    e->tries = 0;
    e->time = dp_ticks() - ARP_RESEND_MS;
  }
  /* The newest packet waits; an older packet is lost, as on a real
   * network. */
  free(e->pending);
  e->pending = (unsigned char *)malloc((size_t)len);
  e->plen = len;
  if (e->pending)
    memcpy(e->pending, pkt, (size_t)len);
  if (dp_ticks() - e->time >= ARP_RESEND_MS) {
    static const unsigned char zero[6] = {0, 0, 0, 0, 0, 0};
    e->time = dp_ticks();
    e->tries++;
    arp_send(nif, 1, zero, hop, mac_bcast);
  }
  return 0;
}

/* Writes an IP header at pkt for len bytes of payload. */
static void ip_header(ipn_if *nif, unsigned char *pkt, uint8_t proto, uint32_t src, uint32_t dst,
                      int len) {
  pkt[0] = 0x45;
  pkt[1] = 0;
  put16(pkt + 2, (uint16_t)(IP_HDR + len));
  put16(pkt + 4, nif->ip_id++);
  put16(pkt + 6, 0x4000); /* do not fragment */
  pkt[8] = 64;
  pkt[9] = proto;
  put16(pkt + 10, 0);
  put32n(pkt + 12, src);
  put32n(pkt + 16, dst);
  put16(pkt + 10, csum_end(csum_add(0, pkt, IP_HDR)));
}

/* Puts a datagram into the queue of the socket at a port. */
static void udp_deliver(ipn_if *nif, uint32_t ip, uint16_t sport, uint16_t dport,
                        const unsigned char *data, int len) {
  int i;
  for (i = 0; i < IPN_SOCKS; i++) {
    ipn_sock *k = &nif->socks[i];
    ipn_dgram *d;
    if (!k->used || k->port != dport)
      continue;
    if (k->count >= IPN_QUEUE)
      return;
    d = (ipn_dgram *)malloc(sizeof(*d) + (size_t)len);
    if (!d)
      return;
    d->next = NULL;
    d->ip = ip;
    d->port = sport;
    d->len = len;
    memcpy(d->data, data, (size_t)len);
    if (k->tail)
      k->tail->next = d;
    else
      k->head = d;
    k->tail = d;
    k->count++;
    return;
  }
}

/* Answers an ICMP echo request. */
static void icmp_input(ipn_if *nif, uint32_t src, const unsigned char *p, int len) {
  unsigned char *pkt;
  if (len < 8 || p[0] != 8 || csum_end(csum_add(0, p, len)) != 0)
    return;
  pkt = (unsigned char *)malloc((size_t)(IP_HDR + len));
  if (!pkt)
    return;
  memcpy(pkt + IP_HDR, p, (size_t)len);
  pkt[IP_HDR] = 0; /* echo reply */
  put16(pkt + IP_HDR + 2, 0);
  put16(pkt + IP_HDR + 2, csum_end(csum_add(0, pkt + IP_HDR, len)));
  ip_header(nif, pkt, PROTO_ICMP, nif->ip, src, len);
  ip_route(nif, pkt, IP_HDR + len);
  free(pkt);
}

/* Processes a received IP packet. */
static void ip_input(ipn_if *nif, const unsigned char *p, int len) {
  int hl, tot;
  uint32_t src, dst;
  if (len < IP_HDR || (p[0] >> 4) != 4)
    return;
  hl = (p[0] & 15) * 4;
  tot = get16(p + 2);
  if (hl < IP_HDR || tot < hl || tot > len || csum_end(csum_add(0, p, hl)) != 0)
    return;
  if (get16(p + 6) & 0x3FFF)
    return; /* a fragment */
  src = get32n(p + 12);
  dst = get32n(p + 16);
  if (p[9] == PROTO_UDP && tot - hl >= UDP_HDR) {
    const unsigned char *u = p + hl;
    int ulen = get16(u + 4);
    uint16_t dport = get16(u + 2);
    if (ulen < UDP_HDR || ulen > tot - hl)
      return;
    /* Without an address, the interface accepts only DHCP. */
    if (!nif->ip ? dport != DHCP_CLIENT : !is_local(nif, dst) && !is_bcast(nif, dst))
      return;
    /* For a correct segment, the complement of the sum is 0, and
     * udp_csum gives 0xFFFF for 0. A checksum of 0 means "no checksum". */
    if (get16(u + 6) && udp_csum(src, dst, u, ulen) != 0xFFFF)
      return;
    udp_deliver(nif, src, get16(u), dport, u + UDP_HDR, ulen - UDP_HDR);
  } else if (p[9] == PROTO_ICMP && nif->ip && dst == nif->ip) {
    icmp_input(nif, src, p + hl, tot - hl);
  }
}

/* Processes a received ARP packet. */
static void arp_input(ipn_if *nif, const unsigned char *a, int len) {
  uint32_t sip, tip;
  ipn_arp *e;
  if (len < 28 || get16(a) != 1 || get16(a + 2) != ETH_IP || a[4] != 6 || a[5] != 4)
    return;
  sip = get32n(a + 14);
  tip = get32n(a + 24);
  if (!nif->ip || !sip)
    return;
  e = arp_find(nif, sip);
  if (!e && tip == nif->ip) {
    e = arp_new(nif);
    e->ip = sip;
  }
  if (e) {
    memcpy(e->mac, a + 8, 6);
    e->state = 2;
    e->time = dp_ticks();
    if (e->pending) {
      unsigned char *pkt = e->pending;
      e->pending = NULL;
      ip_frame(nif, e->mac, pkt, e->plen);
      free(pkt);
    }
  }
  if (get16(a + 6) == 1 && tip == nif->ip)
    arp_send(nif, 2, a + 8, sip, a + 8);
}

void ipn_poll(ipn_if *nif) {
  int i, n;
  unsigned long now = dp_ticks();
  while ((n = nif->eth->recv(nif->eth, nif->in, IPN_FRAME)) >= 0) {
    const unsigned char *f = nif->in;
    if (n < ETH_HDR)
      continue;
    if (memcmp(f, nif->eth->mac, 6) != 0 && memcmp(f, mac_bcast, 6) != 0)
      continue;
    if (get16(f + 12) == ETH_IP)
      ip_input(nif, f + ETH_HDR, n - ETH_HDR);
    else if (get16(f + 12) == ETH_ARP)
      arp_input(nif, f + ETH_HDR, n - ETH_HDR);
  }
  for (i = 0; i < IPN_ARP; i++) {
    ipn_arp *e = &nif->arp[i];
    if (e->state != 1 || now - e->time < ARP_RESEND_MS)
      continue;
    if (e->tries >= ARP_TRIES) {
      free(e->pending);
      memset(e, 0, sizeof(*e));
    } else {
      static const unsigned char zero[6] = {0, 0, 0, 0, 0, 0};
      e->time = now;
      e->tries++;
      arp_send(nif, 1, zero, e->ip, mac_bcast);
    }
  }
}

int ipn_open(ipn_if *nif, uint16_t port) {
  int i, free_s = -1;
  if (!port) {
    int tries;
    for (tries = 0; tries < 16384 && !port; tries++) {
      uint16_t p = nif->next_port++;
      if (nif->next_port < 49152U)
        nif->next_port = 49152U;
      port = p;
      for (i = 0; i < IPN_SOCKS; i++)
        if (nif->socks[i].used && nif->socks[i].port == p)
          port = 0;
    }
  }
  for (i = 0; i < IPN_SOCKS; i++) {
    if (nif->socks[i].used && nif->socks[i].port == port)
      return -1;
    if (!nif->socks[i].used && free_s < 0)
      free_s = i;
  }
  if (free_s < 0 || !port)
    return -1;
  memset(&nif->socks[free_s], 0, sizeof(ipn_sock));
  nif->socks[free_s].used = 1;
  nif->socks[free_s].port = port;
  return free_s;
}

void ipn_close(ipn_if *nif, int s) {
  sock_flush(&nif->socks[s]);
  memset(&nif->socks[s], 0, sizeof(ipn_sock));
}

uint16_t ipn_port(const ipn_if *nif, int s) {
  return nif->socks[s].port;
}

int ipn_sendto(ipn_if *nif, int s, uint32_t ip, uint16_t port, const void *buf, int len) {
  unsigned char *pkt;
  int r;
  if (len < 0 || len > IPN_FRAME - ETH_HDR - IP_HDR - UDP_HDR)
    return -1;
  pkt = (unsigned char *)malloc((size_t)(IP_HDR + UDP_HDR + len));
  if (!pkt)
    return -1;
  {
    unsigned char *u = pkt + IP_HDR;
    uint32_t src = is_local(nif, ip) && !nif->ip ? 0x7F000001UL : nif->ip;
    put16(u, nif->socks[s].port);
    put16(u + 2, port);
    put16(u + 4, (uint16_t)(UDP_HDR + len));
    put16(u + 6, 0);
    memcpy(u + UDP_HDR, buf, (size_t)len);
    put16(u + 6, udp_csum(src, ip, u, UDP_HDR + len));
    ip_header(nif, pkt, PROTO_UDP, src, ip, UDP_HDR + len);
  }
  r = ip_route(nif, pkt, IP_HDR + UDP_HDR + len);
  free(pkt);
  return r;
}

int ipn_recvfrom(ipn_if *nif, int s, uint32_t *ip, uint16_t *port, void *buf, int cap) {
  ipn_sock *k = &nif->socks[s];
  ipn_dgram *d = k->head;
  int n;
  if (!d)
    return -1;
  k->head = d->next;
  if (!k->head)
    k->tail = NULL;
  k->count--;
  n = d->len < cap ? d->len : cap;
  memcpy(buf, d->data, (size_t)n);
  *ip = d->ip;
  *port = d->port;
  free(d);
  return n;
}

/* ---- DHCP ---- */

/* Sends a DHCP message of a type (1 discover, 3 request). */
static void dhcp_send(ipn_if *nif, int s, uint32_t xid, int type, uint32_t req, uint32_t server) {
  unsigned char m[300], *o;
  memset(m, 0, sizeof(m));
  m[0] = 1; /* request */
  m[1] = 1; /* Ethernet */
  m[2] = 6;
  put32n(m + 4, xid);
  put16(m + 10, 0x8000); /* the server broadcasts its reply */
  memcpy(m + 28, nif->eth->mac, 6);
  put32n(m + 236, 0x63825363UL); /* the magic cookie */
  o = m + 240;
  *o++ = 53;
  *o++ = 1;
  *o++ = (unsigned char)type;
  if (req) {
    *o++ = 50;
    *o++ = 4;
    put32n(o, req);
    o += 4;
  }
  if (server) {
    *o++ = 54;
    *o++ = 4;
    put32n(o, server);
    o += 4;
  }
  *o++ = 55; /* the parameters: mask and router */
  *o++ = 2;
  *o++ = 1;
  *o++ = 3;
  *o = 255;
  ipn_sendto(nif, s, IP_BROADCAST, DHCP_SERVER, m, (int)sizeof(m));
}

/* The fields of a DHCP reply. */
typedef struct dhcp_reply {
  int type;
  uint32_t yiaddr, mask, router, server;
} dhcp_reply;

/* Reads a DHCP reply for xid. Gives 1 when it is a reply to this
 * interface. */
static int dhcp_parse(const ipn_if *nif, uint32_t xid, const unsigned char *m, int len,
                      dhcp_reply *r) {
  int i = 240;
  memset(r, 0, sizeof(*r));
  if (len < 240 || m[0] != 2 || get32n(m + 4) != xid || memcmp(m + 28, nif->eth->mac, 6) != 0 ||
      get32n(m + 236) != 0x63825363UL)
    return 0;
  r->yiaddr = get32n(m + 16);
  while (i < len && m[i] != 255) {
    int code = m[i], olen;
    if (code == 0) {
      i++;
      continue;
    }
    if (i + 1 >= len)
      break;
    olen = m[i + 1];
    if (i + 2 + olen > len)
      break;
    if (code == 53 && olen >= 1)
      r->type = m[i + 2];
    else if (code == 1 && olen >= 4)
      r->mask = get32n(m + i + 2);
    else if (code == 3 && olen >= 4)
      r->router = get32n(m + i + 2);
    else if (code == 54 && olen >= 4)
      r->server = get32n(m + i + 2);
    i += 2 + olen;
  }
  return r->type != 0;
}

int ipn_dhcp(ipn_if *nif, unsigned long timeout_ms) {
  unsigned char m[576];
  unsigned long start = dp_ticks(), sent;
  uint32_t xid = dp_random() ^ ((uint32_t)nif->eth->mac[5] << 24), offer = 0, server = 0;
  int s, ok = -1;
  ipn_set_address(nif, 0, 0, 0);
  s = ipn_open(nif, DHCP_CLIENT);
  if (s < 0)
    return -1;
  dhcp_send(nif, s, xid, 1, 0, 0);
  sent = dp_ticks();
  while (ok != 0 && dp_ticks() - start < timeout_ms) {
    uint32_t ip;
    uint16_t port;
    int n;
    ipn_poll(nif);
    while (ok != 0 && (n = ipn_recvfrom(nif, s, &ip, &port, m, (int)sizeof(m))) >= 0) {
      dhcp_reply r;
      if (port != DHCP_SERVER || !dhcp_parse(nif, xid, m, n, &r))
        continue;
      if (r.type == 2 && !offer && r.yiaddr) { /* offer */
        offer = r.yiaddr;
        server = r.server;
        dhcp_send(nif, s, xid, 3, offer, server);
        sent = dp_ticks();
      } else if (r.type == 5 && offer && r.yiaddr == offer) { /* ack */
        uint32_t mask = r.mask ? r.mask : 0xFFFFFF00UL;
        ipn_set_address(nif, offer, mask, r.router);
        ok = 0;
      } else if (r.type == 6 && offer) { /* nak: start again */
        offer = 0;
        server = 0;
        xid++;
        dhcp_send(nif, s, xid, 1, 0, 0);
        sent = dp_ticks();
      }
    }
    if (ok != 0 && dp_ticks() - sent >= DHCP_RESEND_MS) {
      dhcp_send(nif, s, xid, offer ? 3 : 1, offer, server);
      sent = dp_ticks();
    }
    if (ok != 0)
      dp_sleep();
  }
  ipn_close(nif, s);
  return ok;
}

int ipn_configure(ipn_if *nif) {
  const char *env = getenv("SGFX_DPLAY_IP");
  if (env && env[0]) {
    uint32_t ip = ipn_parse(env), mask = 0xFFFFFF00UL, gw = 0;
    const char *slash = strchr(env, '/');
    const char *g = getenv("SGFX_DPLAY_GATEWAY");
    if (!ip)
      return -1;
    if (slash) {
      int bits = atoi(slash + 1);
      if (bits < 1 || bits > 32)
        return -1;
      mask = bits == 32 ? IP_BROADCAST : ~(IP_BROADCAST >> bits);
    }
    if (g && g[0])
      gw = ipn_parse(g);
    ipn_set_address(nif, ip, mask, gw);
    return 0;
  }
  return ipn_dhcp(nif, 8000);
}

/* ---- The service provider ---- */

ipn_if *(*dp_ipnet_select)(int host);

/* An endpoint of the provider: the interface and the socket. */
typedef struct ipn_ep {
  ipn_if *nif;
  int sock;
} ipn_ep;

static ipn_ep ipn_eps[IPN_SOCKS];

/* Gives the port of the session. */
static uint16_t ipn_session_port(const dp_sp *sp) {
  return sp->port ? sp->port : DP_DEFAULT_PORT;
}

/* Writes an address and a port into a dp_addr (network order). */
static void ipn_to_addr(dp_addr *a, uint32_t ip, uint16_t port) {
  memset(a, 0, sizeof(*a));
  put32n(a->b, ip);
  put16(a->b + 4, port);
}

/* Opens a socket of the provider. */
static HRESULT ipn_sp_open(dp_sp *sp, int host) {
  ipn_if *nif = dp_ipnet_select ? dp_ipnet_select(host) : dp_ipnet_default();
  int i, s;
  if (!nif)
    return host ? DPERR_CANNOTCREATESERVER : DPERR_NOCONNECTION;
  if (!nif->ip && ipn_configure(nif) != 0)
    return host ? DPERR_CANNOTCREATESERVER : DPERR_NOCONNECTION;
  for (i = 0; i < IPN_SOCKS && ipn_eps[i].nif; i++)
    ;
  if (i == IPN_SOCKS)
    return host ? DPERR_CANNOTCREATESERVER : DPERR_NOCONNECTION;
  s = ipn_open(nif, host ? ipn_session_port(sp) : 0);
  if (s < 0)
    return host ? DPERR_CANNOTCREATESERVER : DPERR_NOCONNECTION;
  ipn_eps[i].nif = nif;
  ipn_eps[i].sock = s;
  sp->handle = i;
  return DP_OK;
}

/* Closes the socket of the provider. */
static void ipn_sp_close(dp_sp *sp) {
  ipn_ep *e = &ipn_eps[sp->handle];
  ipn_close(e->nif, e->sock);
  e->nif = NULL;
}

/* Sends a datagram. */
static int ipn_sp_send(dp_sp *sp, const dp_addr *to, const void *buf, int len) {
  ipn_ep *e = &ipn_eps[sp->handle];
  return ipn_sendto(e->nif, e->sock, get32n(to->b), get16(to->b + 4), buf, len);
}

/* Receives a datagram without wait. */
static int ipn_sp_recv(dp_sp *sp, dp_addr *from, void *buf, int cap) {
  ipn_ep *e = &ipn_eps[sp->handle];
  uint32_t ip;
  uint16_t port;
  int n;
  ipn_poll(e->nif);
  n = ipn_recvfrom(e->nif, e->sock, &ip, &port, buf, cap);
  if (n >= 0)
    ipn_to_addr(from, ip, port);
  return n;
}

/* Gives the addresses for the enumeration requests: the computer of
 * DPAID_INet or SGFX_DPLAY_HOST (a dotted address), or else the
 * broadcast address. */
static int ipn_sp_targets(dp_sp *sp, dp_addr *out, int max) {
  const char *host = sp->inet;
  if (max < 1)
    return 0;
  if (!host[0]) {
    const char *env = getenv("SGFX_DPLAY_HOST");
    if (env)
      host = env;
  }
  if (host[0]) {
    uint32_t a = ipn_parse(host);
    if (!a)
      return 0;
    ipn_to_addr(&out[0], a, ipn_session_port(sp));
    return 1;
  }
  ipn_to_addr(&out[0], IP_BROADCAST, ipn_session_port(sp));
  return 1;
}

const dp_sp_ops dp_sp_ipnet = {&DPSPGUID_TCPIP, "Internet TCP/IP Connection", ipn_sp_open,
                               ipn_sp_close,    ipn_sp_send,                  ipn_sp_recv,
                               ipn_sp_targets};

#if !defined(__MSDOS__) || defined(SGFX_WINDOWS)
/* Only DOS has a packet driver. */
ipn_if *dp_ipnet_default(void) {
  return NULL;
}
#endif
