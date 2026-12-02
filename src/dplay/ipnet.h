/* ipnet.h - a small IPv4 stack for the TCP/IP service provider of DOS.
 *
 * The stack has Ethernet II frames, ARP, IPv4 without fragments, UDP,
 * the ICMP echo reply and a DHCP client. A frame driver sends and
 * receives the Ethernet frames: on DOS, the packet driver (pktdrv.c);
 * in the tests, a hub in memory.
 *
 * The addresses are in host order in uint32_t values (a.b.c.d is
 * a << 24 | b << 16 | c << 8 | d). The ports are in host order.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DPLAY_IPNET_H
#define SGFX_DPLAY_IPNET_H

#include "dplay_int.h"

/* The largest Ethernet frame without the frame check sequence. */
#define IPN_FRAME 1514
/* The entries of the ARP cache, the sockets of an interface and the
 * datagrams in the queue of a socket. */
#define IPN_ARP 16
#define IPN_SOCKS 32
#define IPN_QUEUE 128

typedef struct ipn_ether ipn_ether;

/* A frame driver. */
struct ipn_ether {
  /* Sends one frame. Gives 0 on success. */
  int (*send)(ipn_ether *e, const void *frame, int len);
  /* Receives one frame. Gives its length, or -1 when none is waiting. */
  int (*recv)(ipn_ether *e, void *frame, int cap);
  unsigned char mac[6]; /* the Ethernet address of the interface */
};

/* A received datagram in the queue of a socket. */
typedef struct ipn_dgram {
  struct ipn_dgram *next;
  uint32_t ip;
  uint16_t port;
  int len;
  unsigned char data[1];
} ipn_dgram;

/* A UDP socket. */
typedef struct ipn_sock {
  int used;
  uint16_t port;
  int count;
  ipn_dgram *head, *tail;
} ipn_sock;

/* An entry of the ARP cache. State 0 is free, 1 is waiting for the
 * reply, 2 is known. One IP packet can wait for the reply. */
typedef struct ipn_arp {
  int state, tries;
  uint32_t ip;
  unsigned char mac[6];
  unsigned long time;
  unsigned char *pending; /* an IP packet, or NULL */
  int plen;
} ipn_arp;

/* A network interface. */
typedef struct ipn_if {
  ipn_ether *eth;
  uint32_t ip, mask, gw; /* 0 when the interface has no address */
  uint16_t ip_id, next_port;
  ipn_arp arp[IPN_ARP];
  ipn_sock socks[IPN_SOCKS];
  unsigned char frame[IPN_FRAME]; /* the frame that the stack makes */
  unsigned char in[IPN_FRAME];    /* the frame that the stack receives */
} ipn_if;

/* Prepares an interface on a frame driver. The interface has no
 * address. */
void ipn_init(ipn_if *nif, ipn_ether *eth);
/* Releases the sockets and the ARP cache of an interface. */
void ipn_free(ipn_if *nif);
/* Sets the address, the network mask and the gateway (0 for none). */
void ipn_set_address(ipn_if *nif, uint32_t ip, uint32_t mask, uint32_t gw);
/* Gets an address from a DHCP server. Waits at most timeout_ms. Gives
 * 0 on success. */
int ipn_dhcp(ipn_if *nif, unsigned long timeout_ms);
/* Sets the address from the environment variables SGFX_DPLAY_IP
 * (a.b.c.d or a.b.c.d/bits) and SGFX_DPLAY_GATEWAY, or else with DHCP.
 * Gives 0 on success. */
int ipn_configure(ipn_if *nif);
/* Receives the waiting frames and puts the datagrams into the queues
 * of the sockets. Also sends the ARP requests again. */
void ipn_poll(ipn_if *nif);
/* Opens a UDP socket at a port (0: the stack selects a port). Gives
 * the number of the socket, or -1. */
int ipn_open(ipn_if *nif, uint16_t port);
/* Closes a socket and releases its queue. */
void ipn_close(ipn_if *nif, int s);
/* Gives the port of a socket. */
uint16_t ipn_port(const ipn_if *nif, int s);
/* Sends a UDP datagram. Gives 0 when the datagram is sent or waits
 * for an ARP reply, -1 on error. */
int ipn_sendto(ipn_if *nif, int s, uint32_t ip, uint16_t port, const void *buf, int len);
/* Takes a datagram from the queue of a socket without wait. Gives its
 * length, or -1 when none is waiting. */
int ipn_recvfrom(ipn_if *nif, int s, uint32_t *ip, uint16_t *port, void *buf, int cap);
/* Gives the address of a dotted string a.b.c.d, or 0 when the string
 * is not an address. */
uint32_t ipn_parse(const char *s);

/* The interface of the TCP/IP provider on DOS: the packet driver, or
 * NULL when the computer has no packet driver. */
ipn_if *dp_ipnet_default(void);
/* For the tests: when set, gives the interface for each endpoint that
 * opens (host is 1 for a session host). */
extern ipn_if *(*dp_ipnet_select)(int host);
/* The TCP/IP provider on the stack. */
extern const dp_sp_ops dp_sp_ipnet;

#endif
