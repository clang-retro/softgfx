/* sp_loop.c - the loopback service provider and the list of the
 * service providers.
 *
 * All the DirectPlay objects of one process that use the loopback
 * provider are on one network in memory. An endpoint has a queue of
 * datagrams. An enumeration request goes to all the host endpoints.
 * For the tests, dp_loop_loss drops a percentage of the datagrams.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dplay_int.h"

#define LOOP_MAX 32
#define LOOP_QUEUE 1024

int dp_loop_loss;

/* A datagram in the queue of an endpoint. */
typedef struct loop_dgram {
  struct loop_dgram *next;
  int from, len;
  unsigned char data[1];
} loop_dgram;

/* An endpoint of the loopback network. */
typedef struct loop_ep {
  int used, host, count;
  loop_dgram *head, *tail;
} loop_ep;

static loop_ep loop_eps[LOOP_MAX];

/* Writes the number of an endpoint into an address. */
static void loop_addr(dp_addr *a, int ep) {
  memset(a, 0, sizeof(*a));
  a->b[0] = (unsigned char)(ep + 1);
}

/* Opens an endpoint. */
static HRESULT loop_open(dp_sp *sp, int host) {
  int i;
  for (i = 0; i < LOOP_MAX; i++)
    if (!loop_eps[i].used) {
      loop_eps[i].used = 1;
      loop_eps[i].host = host;
      sp->handle = i;
      return DP_OK;
    }
  return host ? DPERR_CANNOTCREATESERVER : DPERR_NOCONNECTION;
}

/* Closes an endpoint and releases its queue. */
static void loop_close(dp_sp *sp) {
  loop_ep *e = &loop_eps[sp->handle];
  while (e->head) {
    loop_dgram *d = e->head;
    e->head = d->next;
    free(d);
  }
  memset(e, 0, sizeof(*e));
}

/* Puts a datagram into the queue of an endpoint. */
static int loop_send(dp_sp *sp, const dp_addr *to, const void *buf, int len) {
  int ep = to->b[0] - 1;
  loop_ep *e;
  loop_dgram *d;
  if (ep < 0 || ep >= LOOP_MAX || !loop_eps[ep].used)
    return -1;
  e = &loop_eps[ep];
  if (e->count >= LOOP_QUEUE)
    return -1;
  if (dp_loop_loss > 0 && (int)(dp_random() % 100) < dp_loop_loss)
    return 0;
  d = (loop_dgram *)malloc(sizeof(*d) + (size_t)len);
  if (!d)
    return -1;
  d->next = NULL;
  d->from = (int)sp->handle;
  d->len = len;
  memcpy(d->data, buf, (size_t)len);
  if (e->tail)
    e->tail->next = d;
  else
    e->head = d;
  e->tail = d;
  e->count++;
  return 0;
}

/* Takes a datagram from the queue of the endpoint. */
static int loop_recv(dp_sp *sp, dp_addr *from, void *buf, int cap) {
  loop_ep *e = &loop_eps[sp->handle];
  loop_dgram *d = e->head;
  int n;
  if (!d)
    return -1;
  e->head = d->next;
  if (!e->head)
    e->tail = NULL;
  e->count--;
  n = d->len < cap ? d->len : cap;
  memcpy(buf, d->data, (size_t)n);
  loop_addr(from, d->from);
  free(d);
  return n;
}

/* Gives all the host endpoints. */
static int loop_targets(dp_sp *sp, dp_addr *out, int max) {
  int i, n = 0;
  for (i = 0; i < LOOP_MAX && n < max; i++)
    if (loop_eps[i].used && loop_eps[i].host && i != (int)sp->handle)
      loop_addr(&out[n++], i);
  return n;
}

const dp_sp_ops dp_sp_loop = {&DPSPGUID_SGFXLOOPBACK,
                              "softgfx Loopback Connection",
                              loop_open,
                              loop_close,
                              loop_send,
                              loop_recv,
                              loop_targets};

/* The service providers, in the order of DirectPlayEnumerate. */
static const dp_sp_ops *const dp_sps[] = {
#ifdef DP_HAVE_UDP
    &dp_sp_udp,
#endif
#ifdef DP_HAVE_IPNET
    &dp_sp_ipnet,
#endif
    &dp_sp_loop, NULL};

/* Gives service provider i, or NULL after the last. */
const dp_sp_ops *dp_sp_at(int i) {
  return i >= 0 && i < (int)(sizeof(dp_sps) / sizeof(dp_sps[0])) ? dp_sps[i] : NULL;
}

/* For the tests: a provider that dp_sp_find gives first. */
/* For the tests: a provider that dp_sp_find gives first. */
const dp_sp_ops *dp_sp_test;

/* Gives the service provider of a GUID, or NULL. */
const dp_sp_ops *dp_sp_find(const GUID *guid) {
  int i;
  if (dp_sp_test && dp_guid_equal(dp_sp_test->guid, guid))
    return dp_sp_test;
  for (i = 0; dp_sps[i]; i++)
    if (dp_guid_equal(dp_sps[i]->guid, guid))
      return dp_sps[i];
  return NULL;
}
