/* inflate.c - a decoder of zlib streams (RFC 1950) with DEFLATE data
 * (RFC 1951), for the PNG decoder of the softgfx WIC.
 *
 * The decoder writes into a buffer of a known size: a PNG image has a
 * known size. It does not check the Adler-32 sum at the end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "wic_int.h"

#define MAXBITS 15

/* The state of the decoder. */
typedef struct inf {
  const uint8_t *in;
  size_t n, pos;
  uint32_t bits;
  int nbits;
  uint8_t *out;
  size_t cap, len;
  int error;
} inf;

/* A Huffman code: the number of codes of each length and the symbols
 * in the order of their codes. */
typedef struct huff {
  short count[MAXBITS + 1];
  short symbol[320];
} huff;

/* Reads n bits (n <= 16). */
static unsigned get(inf *s, int n) {
  unsigned v;
  while (s->nbits < n) {
    if (s->pos >= s->n) {
      s->error = 1;
      return 0;
    }
    s->bits |= (uint32_t)s->in[s->pos++] << s->nbits;
    s->nbits += 8;
  }
  v = s->bits & ((1u << n) - 1);
  s->bits >>= n;
  s->nbits -= n;
  return v;
}

/* Makes a Huffman code from the code lengths of n symbols. Gives 0
 * when the lengths are not correct. */
static int build(huff *h, const short *len, int n) {
  short offs[MAXBITS + 1];
  int sym, k, left = 1;
  memset(h->count, 0, sizeof(h->count));
  for (sym = 0; sym < n; sym++)
    h->count[len[sym]]++;
  if (h->count[0] == n)
    return 1; /* no codes: a decode of a symbol fails */
  for (k = 1; k <= MAXBITS; k++) {
    left <<= 1;
    left -= h->count[k];
    if (left < 0)
      return 0;
  }
  offs[1] = 0;
  for (k = 1; k < MAXBITS; k++)
    offs[k + 1] = (short)(offs[k] + h->count[k]);
  for (sym = 0; sym < n; sym++)
    if (len[sym])
      h->symbol[offs[len[sym]]++] = (short)sym;
  return 1;
}

/* Decodes one symbol with a Huffman code. Gives -1 for an error. */
static int decode(inf *s, const huff *h) {
  int code = 0, first = 0, index = 0, len;
  for (len = 1; len <= MAXBITS; len++) {
    int count;
    code |= (int)get(s, 1);
    if (s->error)
      return -1;
    count = h->count[len];
    if (code - count < first)
      return h->symbol[index + (code - first)];
    index += count;
    first += count;
    first <<= 1;
    code <<= 1;
  }
  return -1;
}

/* The base lengths and the extra bits of the length symbols 257..285,
 * and the base distances and the extra bits of the distance symbols. */
static const short len_base[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                   31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
static const short len_extra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                    2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const short dist_base[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,    65,    97,    129,
                                    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const short dist_extra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                     6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

/* Decodes the symbols of a block with two Huffman codes. */
static int codes(inf *s, const huff *lens, const huff *dists) {
  for (;;) {
    int sym = decode(s, lens);
    if (sym < 0)
      return 0;
    if (sym < 256) {
      if (s->len >= s->cap)
        return 0;
      s->out[s->len++] = (uint8_t)sym;
    } else if (sym == 256) {
      return 1;
    } else {
      size_t len, dist;
      sym -= 257;
      if (sym >= 29)
        return 0;
      len = (size_t)len_base[sym] + get(s, len_extra[sym]);
      sym = decode(s, dists);
      if (sym < 0 || sym >= 30)
        return 0;
      dist = (size_t)dist_base[sym] + get(s, dist_extra[sym]);
      if (s->error || dist > s->len || len > s->cap - s->len)
        return 0;
      while (len--) {
        s->out[s->len] = s->out[s->len - dist];
        s->len++;
      }
    }
  }
}

/* Decodes a stored block. */
static int stored(inf *s) {
  unsigned len, nlen;
  s->bits = 0;
  s->nbits = 0;
  if (s->pos + 4 > s->n)
    return 0;
  len = s->in[s->pos] | ((unsigned)s->in[s->pos + 1] << 8);
  nlen = s->in[s->pos + 2] | ((unsigned)s->in[s->pos + 3] << 8);
  s->pos += 4;
  if (len != (~nlen & 0xFFFFu) || s->pos + len > s->n || len > s->cap - s->len)
    return 0;
  memcpy(s->out + s->len, s->in + s->pos, len);
  s->pos += len;
  s->len += len;
  return 1;
}

/* Decodes a block with the fixed Huffman codes. */
static int fixed(inf *s) {
  huff lens, dists;
  short l[288];
  int i;
  for (i = 0; i < 144; i++)
    l[i] = 8;
  for (; i < 256; i++)
    l[i] = 9;
  for (; i < 280; i++)
    l[i] = 7;
  for (; i < 288; i++)
    l[i] = 8;
  build(&lens, l, 288);
  for (i = 0; i < 30; i++)
    l[i] = 5;
  build(&dists, l, 30);
  return codes(s, &lens, &dists);
}

/* Decodes a block with Huffman codes in the block. */
static int dynamic(inf *s) {
  static const short order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
  short lengths[320];
  huff lens, dists;
  int nlen, ndist, ncode, i;
  nlen = (int)get(s, 5) + 257;
  ndist = (int)get(s, 5) + 1;
  ncode = (int)get(s, 4) + 4;
  if (s->error || nlen > 286 || ndist > 30)
    return 0;
  for (i = 0; i < ncode; i++)
    lengths[order[i]] = (short)get(s, 3);
  for (; i < 19; i++)
    lengths[order[i]] = 0;
  if (s->error || !build(&lens, lengths, 19))
    return 0;
  i = 0;
  while (i < nlen + ndist) {
    int sym = decode(s, &lens), len = 0, rep;
    if (sym < 0)
      return 0;
    if (sym < 16) {
      lengths[i++] = (short)sym;
      continue;
    }
    if (sym == 16) {
      if (i == 0)
        return 0;
      len = lengths[i - 1];
      rep = 3 + (int)get(s, 2);
    } else if (sym == 17) {
      rep = 3 + (int)get(s, 3);
    } else {
      rep = 11 + (int)get(s, 7);
    }
    if (s->error || i + rep > nlen + ndist)
      return 0;
    while (rep--)
      lengths[i++] = (short)len;
  }
  if (lengths[256] == 0)
    return 0;
  if (!build(&lens, lengths, nlen) || !build(&dists, lengths + nlen, ndist))
    return 0;
  return codes(s, &lens, &dists);
}

/* Decodes a zlib stream into dst. */
int wic_inflate(const uint8_t *src, size_t n, uint8_t *dst, size_t cap, size_t *out) {
  inf s;
  int last;
  *out = 0;
  if (n < 2 || (src[0] & 0x0F) != 8 || ((src[0] << 8) | src[1]) % 31 != 0 || (src[1] & 0x20))
    return 0;
  memset(&s, 0, sizeof(s));
  s.in = src;
  s.n = n;
  s.pos = 2;
  s.out = dst;
  s.cap = cap;
  do {
    int type, ok;
    last = (int)get(&s, 1);
    type = (int)get(&s, 2);
    if (s.error)
      return 0;
    if (type == 0)
      ok = stored(&s);
    else if (type == 1)
      ok = fixed(&s);
    else if (type == 2)
      ok = dynamic(&s);
    else
      ok = 0;
    if (!ok || s.error)
      return 0;
  } while (!last);
  *out = s.len;
  return 1;
}
