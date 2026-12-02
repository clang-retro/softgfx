/* deflate.c - a decoder and a small encoder of the deflate format (RFC
 * 1951), for the compressed DirectX files.
 *
 * The decoder reads all three kinds of blocks. The encoder writes one
 * block with the fixed Huffman codes and LZ77 matches from a hash table.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* The maximum count of bits of a Huffman code. */
#define MAXBITS 15

/* The bases and the extra bits of the length codes 257 to 285. */
static const unsigned short len_base[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,
                                            15, 17, 19, 23, 27, 31, 35, 43, 51,  59,
                                            67, 83, 99, 115, 131, 163, 195, 227, 258};
static const unsigned char len_extra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                            2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

/* The bases and the extra bits of the distance codes 0 to 29. */
static const unsigned short dist_base[30] = {
    1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const unsigned char dist_extra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                             6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

/* The order of the code lengths of the code length code. */
static const unsigned char cl_order[19] = {16, 17, 18, 0, 8,  7, 9,  6, 10, 5,
                                           11, 4,  12, 3, 13, 2, 14, 1, 15};

/* A Huffman code: the count of codes of each length, and the symbols in
 * the order of their codes. */
typedef struct huff {
  unsigned short count[MAXBITS + 1];
  unsigned short sym[288];
} huff;

/* The state of the decoder. */
typedef struct inflater {
  const unsigned char *src;
  size_t n, pos;
  unsigned long bits;
  int nbits;
  rm_buf *out;
} inflater;

/* Adds bytes to a buffer. Gives 0, or -1 when no memory. */
int rm_buf_add(rm_buf *b, const void *d, size_t n) {
  if (b->n + n > b->cap) {
    size_t cap = b->cap ? b->cap : 4096;
    unsigned char *p;
    while (cap < b->n + n)
      cap *= 2;
    p = (unsigned char *)realloc(b->d, cap);
    if (!p)
      return -1;
    b->d = p;
    b->cap = cap;
  }
  memcpy(b->d + b->n, d, n);
  b->n += n;
  return 0;
}

/* Gives n bits of the input (the first bit is the low bit), or -1 at the
 * end of the input. */
static long get_bits(inflater *s, int n) {
  long v;
  while (s->nbits < n) {
    if (s->pos >= s->n)
      return -1;
    s->bits |= (unsigned long)s->src[s->pos++] << s->nbits;
    s->nbits += 8;
  }
  v = (long)(s->bits & ((1UL << n) - 1));
  s->bits >>= n;
  s->nbits -= n;
  return v;
}

/* Makes a Huffman code from the code lengths of n symbols. Gives 0, or
 * -1 when the lengths are not a correct code. */
static int build(huff *h, const unsigned char *len, int n) {
  unsigned short offs[MAXBITS + 1];
  int i, left = 1;
  memset(h->count, 0, sizeof(h->count));
  for (i = 0; i < n; i++)
    h->count[len[i]]++;
  for (i = 1; i <= MAXBITS; i++) {
    left = (left << 1) - h->count[i];
    if (left < 0)
      return -1;
  }
  offs[1] = 0;
  for (i = 1; i < MAXBITS; i++)
    offs[i + 1] = (unsigned short)(offs[i] + h->count[i]);
  for (i = 0; i < n; i++)
    if (len[i])
      h->sym[offs[len[i]]++] = (unsigned short)i;
  return 0;
}

/* Reads one symbol with a Huffman code. Gives -1 when it cannot. */
static int decode(inflater *s, const huff *h) {
  int code = 0, first = 0, index = 0, len;
  for (len = 1; len <= MAXBITS; len++) {
    long b = get_bits(s, 1);
    int c;
    if (b < 0)
      return -1;
    code |= (int)b;
    c = h->count[len];
    if (code - first < c)
      return h->sym[index + code - first];
    index += c;
    first = (first + c) << 1;
    code <<= 1;
  }
  return -1;
}

/* Reads the symbols of a block with Huffman codes until the end of the
 * block. Gives 0, or -1 when the data is not correct. */
static int codes(inflater *s, const huff *lens, const huff *dists) {
  for (;;) {
    int sym = decode(s, lens);
    if (sym < 0)
      return -1;
    if (sym < 256) {
      unsigned char c = (unsigned char)sym;
      if (rm_buf_add(s->out, &c, 1))
        return -1;
    } else if (sym == 256) {
      return 0;
    } else {
      long len, dist, e;
      size_t i;
      sym -= 257;
      if (sym >= 29)
        return -1;
      e = get_bits(s, len_extra[sym]);
      if (e < 0)
        return -1;
      len = len_base[sym] + e;
      sym = decode(s, dists);
      if (sym < 0 || sym >= 30)
        return -1;
      e = get_bits(s, dist_extra[sym]);
      if (e < 0)
        return -1;
      dist = dist_base[sym] + e;
      if ((size_t)dist > s->out->n)
        return -1;
      for (i = 0; i < (size_t)len; i++) {
        unsigned char c = s->out->d[s->out->n - (size_t)dist];
        if (rm_buf_add(s->out, &c, 1))
          return -1;
      }
    }
  }
}

/* Makes the fixed Huffman codes. */
static void fixed_codes(huff *lens, huff *dists) {
  unsigned char l[288];
  int i;
  for (i = 0; i < 144; i++)
    l[i] = 8;
  for (; i < 256; i++)
    l[i] = 9;
  for (; i < 280; i++)
    l[i] = 7;
  for (; i < 288; i++)
    l[i] = 8;
  build(lens, l, 288);
  for (i = 0; i < 30; i++)
    l[i] = 5;
  build(dists, l, 30);
}

/* Reads the codes of a block with dynamic Huffman codes. */
static int dynamic_codes(inflater *s, huff *lens, huff *dists) {
  unsigned char l[320];
  huff cl;
  long nlen = get_bits(s, 5), ndist = get_bits(s, 5), ncode = get_bits(s, 4);
  int i = 0;
  if (nlen < 0 || ndist < 0 || ncode < 0)
    return -1;
  nlen += 257;
  ndist += 1;
  ncode += 4;
  if (nlen > 286 || ndist > 30)
    return -1;
  memset(l, 0, sizeof(l));
  for (i = 0; i < ncode; i++) {
    long b = get_bits(s, 3);
    if (b < 0)
      return -1;
    l[cl_order[i]] = (unsigned char)b;
  }
  if (build(&cl, l, 19))
    return -1;
  memset(l, 0, sizeof(l));
  for (i = 0; i < nlen + ndist;) {
    int sym = decode(s, &cl), rep, val = 0;
    long b;
    if (sym < 0)
      return -1;
    if (sym < 16) {
      l[i++] = (unsigned char)sym;
      continue;
    }
    if (sym == 16) {
      if (i == 0)
        return -1;
      val = l[i - 1];
      b = get_bits(s, 2);
      rep = 3 + (int)b;
    } else if (sym == 17) {
      b = get_bits(s, 3);
      rep = 3 + (int)b;
    } else {
      b = get_bits(s, 7);
      rep = 11 + (int)b;
    }
    if (b < 0 || i + rep > nlen + ndist)
      return -1;
    while (rep--)
      l[i++] = (unsigned char)val;
  }
  if (l[256] == 0 || build(lens, l, (int)nlen) || build(dists, l + nlen, (int)ndist))
    return -1;
  return 0;
}

/* Decodes deflate data and adds the bytes to out. A match can use the
 * bytes that are already in out. Gives 0, or -1 when the data is not
 * correct or there is no memory. */
int rm_inflate(const unsigned char *src, size_t n, rm_buf *out) {
  inflater s;
  long last;
  memset(&s, 0, sizeof(s));
  s.src = src;
  s.n = n;
  s.out = out;
  do {
    long type;
    last = get_bits(&s, 1);
    type = get_bits(&s, 2);
    if (last < 0 || type < 0)
      return -1;
    if (type == 0) {
      size_t len;
      s.bits = 0;
      s.nbits = 0;
      if (s.pos + 4 > s.n)
        return -1;
      len = (size_t)s.src[s.pos] | ((size_t)s.src[s.pos + 1] << 8);
      if ((len ^ 0xFFFF) != ((size_t)s.src[s.pos + 2] | ((size_t)s.src[s.pos + 3] << 8)))
        return -1;
      s.pos += 4;
      if (s.pos + len > s.n || rm_buf_add(out, s.src + s.pos, len))
        return -1;
      s.pos += len;
    } else if (type == 1 || type == 2) {
      huff lens, dists;
      if (type == 1)
        fixed_codes(&lens, &dists);
      else if (dynamic_codes(&s, &lens, &dists))
        return -1;
      if (codes(&s, &lens, &dists))
        return -1;
    } else {
      return -1;
    }
  } while (!last);
  return 0;
}

/* ---- The encoder ---- */

/* The state of the encoder. */
typedef struct deflater {
  rm_buf *out;
  unsigned long bits;
  int nbits;
  int err;
} deflater;

/* Writes n bits (the low bit first). */
static void put_bits(deflater *s, unsigned long v, int n) {
  s->bits |= v << s->nbits;
  s->nbits += n;
  while (s->nbits >= 8) {
    unsigned char c = (unsigned char)s->bits;
    if (rm_buf_add(s->out, &c, 1))
      s->err = 1;
    s->bits >>= 8;
    s->nbits -= 8;
  }
}

/* Writes a Huffman code of n bits (the high bit first). */
static void put_code(deflater *s, unsigned code, int n) {
  unsigned r = 0;
  int i;
  for (i = 0; i < n; i++)
    r |= ((code >> i) & 1U) << (n - 1 - i);
  put_bits(s, r, n);
}

/* Writes a literal or a length symbol with the fixed code. */
static void put_fixed(deflater *s, int sym) {
  if (sym < 144)
    put_code(s, 0x30 + (unsigned)sym, 8);
  else if (sym < 256)
    put_code(s, 0x190 + (unsigned)(sym - 144), 9);
  else if (sym < 280)
    put_code(s, (unsigned)(sym - 256), 7);
  else
    put_code(s, 0xC0 + (unsigned)(sym - 280), 8);
}

/* Writes a match of a length and a distance. */
static void put_match(deflater *s, int len, int dist) {
  int i;
  for (i = 28; len_base[i] > len; i--)
    ;
  put_fixed(s, 257 + i);
  put_bits(s, (unsigned long)(len - len_base[i]), len_extra[i]);
  for (i = 29; dist_base[i] > dist; i--)
    ;
  put_code(s, (unsigned)i, 5);
  put_bits(s, (unsigned long)(dist - dist_base[i]), dist_extra[i]);
}

/* The size of the hash table of the encoder. */
#define HASH_BITS 12
/* The maximum distance of a match. */
#define WINDOW 32768

/* Gives the hash of 3 bytes. */
static unsigned hash3(const unsigned char *p) {
  return (((unsigned)p[0] << 10) ^ ((unsigned)p[1] << 5) ^ p[2]) & ((1U << HASH_BITS) - 1);
}

/* Encodes n bytes as one final deflate block with the fixed codes, and
 * adds the data to out. Gives 0, or -1 when no memory. */
int rm_deflate(const unsigned char *src, size_t n, rm_buf *out) {
  deflater s;
  long *head = (long *)malloc(sizeof(long) << HASH_BITS);
  size_t i = 0;
  if (!head)
    return -1;
  memset(&s, 0, sizeof(s));
  s.out = out;
  for (i = 0; i < (size_t)1 << HASH_BITS; i++)
    head[i] = -1;
  put_bits(&s, 1, 1); /* the last block */
  put_bits(&s, 1, 2); /* the fixed codes */
  i = 0;
  while (i < n) {
    int len = 0;
    long cand = -1;
    if (i + 3 <= n) {
      unsigned h = hash3(src + i);
      cand = head[h];
      head[h] = (long)i;
    }
    if (cand >= 0 && i - (size_t)cand <= WINDOW) {
      size_t max = n - i < 258 ? n - i : 258;
      while ((size_t)len < max && src[cand + len] == src[i + (size_t)len])
        len++;
    }
    if (len >= 3) {
      size_t k;
      put_match(&s, len, (int)(i - (size_t)cand));
      for (k = 1; k < (size_t)len && i + k + 3 <= n; k++)
        head[hash3(src + i + k)] = (long)(i + k);
      i += (size_t)len;
    } else {
      put_fixed(&s, src[i]);
      i++;
    }
  }
  put_fixed(&s, 256);
  if (s.nbits > 0)
    put_bits(&s, 0, 8 - s.nbits);
  free(head);
  return s.err ? -1 : 0;
}
