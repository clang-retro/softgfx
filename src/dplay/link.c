/* link.c - the link layer of DirectPlay: datagrams between the peers.
 *
 * A datagram has a header of 12 bytes: "SGDP", the type, a flag byte,
 * two bytes 0 and the connection ID of the client (little endian).
 *
 * A reliable message goes in fragments of at most DP_MTU bytes. Each
 * fragment has a sequence number (seq) and a flag for "more fragments".
 * The receiver delivers the fragments in the order of seq and sends the
 * next seq that it expects (DP_T_ACK). The sender sends again each
 * fragment that has no acknowledgement after the retransmission time,
 * and doubles the time each time. A peer that does not answer for
 * DP_PEER_TIMEOUT_MS is dead.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dplay_int.h"

/* Gives 1 when seq a is before seq b (with wrap around). */
static int seq_before(DWORD a, DWORD b) {
  return (DWORD)(a - b) >= 0x80000000UL;
}

/* Writes a 32-bit value at p. */
static void put32(unsigned char *p, DWORD v) {
  p[0] = (unsigned char)v;
  p[1] = (unsigned char)(v >> 8);
  p[2] = (unsigned char)(v >> 16);
  p[3] = (unsigned char)(v >> 24);
}

/* Reads a 32-bit value at p. */
static DWORD get32(const unsigned char *p) {
  return (DWORD)p[0] | ((DWORD)p[1] << 8) | ((DWORD)p[2] << 16) | ((DWORD)p[3] << 24);
}

/* Writes the header of a datagram. */
static void put_hdr(unsigned char *p, int t, DWORD conn) {
  p[0] = 'S';
  p[1] = 'G';
  p[2] = 'D';
  p[3] = 'P';
  p[4] = (unsigned char)t;
  p[5] = p[6] = p[7] = 0;
  put32(p + 8, conn);
}

/* Sends a datagram of type t with an optional body. */
void dp_send_raw(dp_object *dp, const dp_addr *to, int t, DWORD conn, const void *body, int len) {
  unsigned char buf[DP_HDR + DP_RHDR + DP_MTU];
  if (!dp->sp.open || len < 0 || len > DP_RHDR + DP_MTU)
    return;
  put_hdr(buf, t, conn);
  if (len)
    memcpy(buf + DP_HDR, body, (size_t)len);
  dp->sp.ops->send(&dp->sp, to, buf, DP_HDR + len);
}

/* Makes a peer and puts it in the list of the object. */
dp_peer *dp_peer_new(dp_object *dp, const dp_addr *addr, DWORD conn) {
  dp_peer *p = (dp_peer *)calloc(1, sizeof(*p));
  if (!p)
    return NULL;
  p->addr = *addr;
  p->conn = conn;
  p->rto = DP_RTO_MIN;
  p->last_recv = p->last_send = dp_ticks();
  p->next = dp->peers;
  dp->peers = p;
  return p;
}

/* Releases a peer (it must not be in a list). */
void dp_peer_free(dp_peer *p) {
  int i;
  while (p->queue) {
    dp_pkt *k = p->queue;
    p->queue = k->next;
    free(k);
  }
  for (i = 0; i < DP_WINDOW; i++)
    free(p->ooo[i]);
  dp_wr_free(&p->asm_msg);
  free(p);
}

/* Sends the packets of the queue that are not sent, while the window
 * has space. */
static void flush(dp_object *dp, dp_peer *p) {
  dp_pkt *k;
  unsigned long now = dp_ticks();
  for (k = p->queue; k && p->inflight < DP_WINDOW; k = k->next) {
    if (k->sent)
      continue;
    dp->sp.ops->send(&dp->sp, &p->addr, k->buf, k->len);
    k->sent = k->first = now ? now : 1;
    p->inflight++;
    p->last_send = now;
  }
}

/* Sends a message to a peer. */
int dp_peer_send(dp_object *dp, dp_peer *p, const void *msg, DWORD len, int rel) {
  const unsigned char *m = (const unsigned char *)msg;
  dp_pkt **tail;
  DWORD off = 0;
  if (p->dead || !dp->sp.open)
    return -1;
  if (!rel && len <= DP_MTU) {
    unsigned char buf[DP_HDR + DP_MTU];
    put_hdr(buf, DP_T_UNREL, p->conn);
    memcpy(buf + DP_HDR, m, (size_t)len);
    dp->sp.ops->send(&dp->sp, &p->addr, buf, (int)(DP_HDR + len));
    p->last_send = dp_ticks();
    return 0;
  }
  for (tail = &p->queue; *tail; tail = &(*tail)->next)
    ;
  do {
    DWORD n = len - off > DP_MTU ? DP_MTU : len - off;
    dp_pkt *k = (dp_pkt *)malloc(sizeof(*k));
    if (!k)
      return -1;
    k->next = NULL;
    k->seq = p->next_seq++;
    k->sent = k->first = 0;
    put_hdr(k->buf, DP_T_REL, p->conn);
    put32(k->buf + DP_HDR, k->seq);
    k->buf[DP_HDR + 4] = (unsigned char)(off + n < len);
    if (n)
      memcpy(k->buf + DP_HDR + DP_RHDR, m + off, (size_t)n);
    k->len = (int)(DP_HDR + DP_RHDR + n);
    *tail = k;
    tail = &k->next;
    off += n;
  } while (off < len);
  flush(dp, p);
  return 0;
}

/* Adds a fragment to the message of the peer. A fragment without the
 * "more" flag ends the message. */
static void fragment(dp_object *dp, dp_peer *p, int more, const unsigned char *b, int n) {
  dp_putbytes(&p->asm_msg, b, (DWORD)n);
  if (more)
    return;
  if (!p->asm_msg.err)
    dp_session_msg(dp, p, p->asm_msg.p, p->asm_msg.len);
  p->asm_msg.len = 0;
  p->asm_msg.err = 0;
}

/* Handles a received datagram of a peer. */
void dp_peer_input(dp_object *dp, dp_peer *p, int t, const unsigned char *body, int len) {
  p->last_recv = dp_ticks();
  if (p->dead)
    return;
  if (t == DP_T_ACK && len >= 4) {
    DWORD next = get32(body);
    int moved = 0;
    while (p->queue && p->queue->sent && seq_before(p->queue->seq, next)) {
      dp_pkt *k = p->queue;
      p->queue = k->next;
      p->inflight--;
      free(k);
      moved = 1;
    }
    if (moved)
      p->rto = DP_RTO_MIN;
    flush(dp, p);
  } else if (t == DP_T_REL && len >= DP_RHDR) {
    DWORD seq = get32(body);
    p->ack_due = 1;
    if (seq == p->expect) {
      fragment(dp, p, body[4], body + DP_RHDR, len - DP_RHDR);
      p->expect++;
      for (;;) {
        dp_pkt *k = p->ooo[p->expect % DP_WINDOW];
        if (!k || k->seq != p->expect || p->dead)
          break;
        p->ooo[p->expect % DP_WINDOW] = NULL;
        fragment(dp, p, k->buf[0], k->buf + 1, k->len);
        free(k);
        p->expect++;
      }
    } else if (seq_before(p->expect, seq) && seq - p->expect < DP_WINDOW) {
      dp_pkt **slot = &p->ooo[seq % DP_WINDOW];
      if (!*slot) {
        dp_pkt *k = (dp_pkt *)malloc(sizeof(*k));
        if (k) {
          k->next = NULL;
          k->seq = seq;
          k->buf[0] = body[4];
          k->len = len - DP_RHDR;
          memcpy(k->buf + 1, body + DP_RHDR, (size_t)k->len);
          *slot = k;
        }
      }
    }
  } else if (t == DP_T_UNREL) {
    dp_session_msg(dp, p, body, (DWORD)len);
  }
}

/* Sends again the packets without acknowledgement, the
 * acknowledgements and the keepalives. */
void dp_peer_timers(dp_object *dp, dp_peer *p, unsigned long now) {
  dp_pkt *k;
  int resent = 0;
  if (p->dead)
    return;
  if (now - p->last_recv > DP_PEER_TIMEOUT_MS) {
    p->dead = 1;
    return;
  }
  for (k = p->queue; k && k->sent; k = k->next) {
    /* A time of 0 is stored as 1 (0 marks a packet not sent), so the
     * clock can be 1 ms behind a time: the differences are signed. The
     * clock of DOS starts at 0 with the program. */
    if ((long)(now - k->first) > (long)DP_PEER_TIMEOUT_MS) {
      p->dead = 1;
      return;
    }
    if ((long)(now - k->sent) >= (long)p->rto) {
      dp->sp.ops->send(&dp->sp, &p->addr, k->buf, k->len);
      k->sent = now ? now : 1;
      p->last_send = now;
      resent = 1;
    }
  }
  if (resent) {
    p->rto *= 2;
    if (p->rto > DP_RTO_MAX)
      p->rto = DP_RTO_MAX;
  }
  if (p->ack_due || now - p->last_send >= DP_KEEPALIVE_MS) {
    unsigned char b[4];
    put32(b, p->expect);
    dp_send_raw(dp, &p->addr, DP_T_ACK, p->conn, b, 4);
    p->ack_due = 0;
    p->last_send = now;
  }
}

/* Gives 1 when the peer has no packet without acknowledgement. */
int dp_peer_idle(const dp_peer *p) {
  return p->queue == NULL;
}
