/* blit.c - pixel formats, fills, copies, stretches and conversions.
 *
 * These functions operate on bitmaps in memory (sgfx_bits). They do not
 * know a window system. They are written for 16-bit int (Win16) too:
 * sizes and offsets are long.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "../sgfx_int.h"

/* Gives the number of bytes of a pixel of format f. */
int sgfx_bytes_pp(const sgfx_format *f) {
  return (f->bpp + 7) / 8;
}

/* Sets f to the format of bpp bits for each pixel: 8 indexed, 16 as
 * 5-6-5, 24 and 32 as 8-8-8. */
void sgfx_format_default(sgfx_format *f, int bpp) {
  f->bpp = bpp;
  switch (bpp) {
  case 16:
    f->rmask = 0xF800;
    f->gmask = 0x07E0;
    f->bmask = 0x001F;
    break;
  case 24:
  case 32:
    f->rmask = 0xFF0000UL;
    f->gmask = 0x00FF00UL;
    f->bmask = 0x0000FFUL;
    break;
  default:
    f->rmask = f->gmask = f->bmask = 0;
    break;
  }
}

/* Gives 1 when a and b are the same format. */
int sgfx_format_equal(const sgfx_format *a, const sgfx_format *b) {
  if (a->bpp != b->bpp)
    return 0;
  if (a->bpp == 8)
    return 1;
  return a->rmask == b->rmask && a->gmask == b->gmask && a->bmask == b->bmask;
}

/* Gives the address of the pixel (x, y) of b. */
static uint8_t *pixel_addr(const sgfx_bits *b, int x, int y) {
  return b->bits + (long)y * b->pitch + (long)x * sgfx_bytes_pp(&b->fmt);
}

/* Reads a pixel of n bytes at p. */
static uint32_t read_px(const uint8_t *p, int n) {
  switch (n) {
  case 1:
    return p[0];
  case 2:
    return *(const uint16_t *)p;
  case 3:
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
  default:
    return *(const uint32_t *)p;
  }
}

/* Writes a pixel of n bytes at p. */
static void write_px(uint8_t *p, int n, uint32_t v) {
  switch (n) {
  case 1:
    p[0] = (uint8_t)v;
    break;
  case 2:
    *(uint16_t *)p = (uint16_t)v;
    break;
  case 3:
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    break;
  default:
    *(uint32_t *)p = v;
    break;
  }
}

/* Gives the pixel at (x, y) of b. */
uint32_t sgfx_get_pixel(const sgfx_bits *b, int x, int y) {
  return read_px(pixel_addr(b, x, y), sgfx_bytes_pp(&b->fmt));
}

/* Changes the pixel at (x, y) of b to v. */
void sgfx_put_pixel(const sgfx_bits *b, int x, int y, uint32_t v) {
  write_px(pixel_addr(b, x, y), sgfx_bytes_pp(&b->fmt), v);
}

/* Gives the position of the lowest set bit of mask, and the number of
 * set bits in *bits. */
static int mask_shift(uint32_t mask, int *bits) {
  int shift = 0, n = 0;
  if (!mask) {
    *bits = 0;
    return 0;
  }
  while (!(mask & 1)) {
    mask >>= 1;
    shift++;
  }
  while (mask & 1) {
    mask >>= 1;
    n++;
  }
  *bits = n;
  return shift;
}

/* Expands the channel value v of bits bits to 8 bits. */
static uint32_t expand8(uint32_t v, int bits) {
  if (bits >= 8)
    return v >> (bits - 8);
  if (bits <= 0)
    return 0;
  v <<= 8 - bits;
  return (v | (v >> bits)) & 0xFF;
}

/* Gives the 8-bit value of the channel mask of v. */
static uint32_t channel_get(uint32_t v, uint32_t mask) {
  int bits, shift = mask_shift(mask, &bits);
  return expand8((v & mask) >> shift, bits);
}

/* Gives the 8-bit value c as the bits of mask. */
static uint32_t channel_put(uint32_t c, uint32_t mask) {
  int bits, shift = mask_shift(mask, &bits);
  if (!bits)
    return 0;
  if (bits >= 8)
    c <<= bits - 8;
  else
    c >>= 8 - bits;
  return (c << shift) & mask;
}

/* Gives the color of a pixel value of format f as 0x00RRGGBB. */
uint32_t sgfx_pixel_to_rgb(const sgfx_format *f, const sgfx_rgb *pal, uint32_t v) {
  if (f->bpp == 8) {
    const sgfx_rgb *e;
    if (!pal)
      return 0;
    e = &pal[v & 0xFF];
    return ((uint32_t)e->r << 16) | ((uint32_t)e->g << 8) | e->b;
  }
  return (channel_get(v, f->rmask) << 16) | (channel_get(v, f->gmask) << 8) |
         channel_get(v, f->bmask);
}

/* Gives the pixel value of format f for the color 0x00RRGGBB. */
uint32_t sgfx_rgb_to_pixel(const sgfx_format *f, const sgfx_rgb *pal, uint32_t rgb) {
  int r = (int)((rgb >> 16) & 0xFF), g = (int)((rgb >> 8) & 0xFF), b = (int)(rgb & 0xFF);
  if (f->bpp == 8) {
    int i, best = 0;
    long bestd = 0x7FFFFFFFL;
    if (!pal)
      return (uint32_t)sgfx_halftone_index(r, g, b, 32);
    for (i = 0; i < 256; i++) {
      long dr = (long)pal[i].r - r, dg = (long)pal[i].g - g, db = (long)pal[i].b - b;
      long d = dr * dr + dg * dg + db * db;
      if (d < bestd) {
        bestd = d;
        best = i;
      }
    }
    return (uint32_t)best;
  }
  return channel_put((uint32_t)r, f->rmask) | channel_put((uint32_t)g, f->gmask) |
         channel_put((uint32_t)b, f->bmask);
}

/* Clips the rectangle r to the bitmap b. Gives 0 when nothing is left. */
int sgfx_clip_rect(const sgfx_bits *b, sgfx_irect *r) {
  if (r->x < 0) {
    r->w += r->x;
    r->x = 0;
  }
  if (r->y < 0) {
    r->h += r->y;
    r->y = 0;
  }
  if (r->x + r->w > b->width)
    r->w = b->width - r->x;
  if (r->y + r->h > b->height)
    r->h = b->height - r->y;
  return r->w > 0 && r->h > 0;
}

/* Clips a copy of the rectangle sr of src to (dx, dy) of dst. Gives 0
 * when nothing is left. */
int sgfx_clip_copy(const sgfx_bits *dst, int *dx, int *dy, const sgfx_bits *src, sgfx_irect *sr) {
  int d;
  /* Clip to the source. */
  if (sr->x < 0) {
    *dx -= sr->x;
    sr->w += sr->x;
    sr->x = 0;
  }
  if (sr->y < 0) {
    *dy -= sr->y;
    sr->h += sr->y;
    sr->y = 0;
  }
  if (sr->x + sr->w > src->width)
    sr->w = src->width - sr->x;
  if (sr->y + sr->h > src->height)
    sr->h = src->height - sr->y;
  /* Clip to the destination. */
  if (*dx < 0) {
    d = -*dx;
    sr->x += d;
    sr->w -= d;
    *dx = 0;
  }
  if (*dy < 0) {
    d = -*dy;
    sr->y += d;
    sr->h -= d;
    *dy = 0;
  }
  if (*dx + sr->w > dst->width)
    sr->w = dst->width - *dx;
  if (*dy + sr->h > dst->height)
    sr->h = dst->height - *dy;
  return sr->w > 0 && sr->h > 0;
}

/* Sets each pixel of the rectangle r of b to v. */
void sgfx_fill(const sgfx_bits *b, const sgfx_irect *r, uint32_t v) {
  sgfx_irect c = *r;
  int n = sgfx_bytes_pp(&b->fmt), x, y;
  if (!sgfx_clip_rect(b, &c))
    return;
  for (y = 0; y < c.h; y++) {
    uint8_t *p = pixel_addr(b, c.x, c.y + y);
    switch (n) {
    case 1:
      memset(p, (int)(v & 0xFF), (size_t)c.w);
      break;
    case 2: {
      uint16_t *q = (uint16_t *)p;
      for (x = 0; x < c.w; x++)
        q[x] = (uint16_t)v;
      break;
    }
    case 4: {
      uint32_t *q = (uint32_t *)p;
      for (x = 0; x < c.w; x++)
        q[x] = v;
      break;
    }
    default:
      for (x = 0; x < c.w; x++, p += n)
        write_px(p, n, v);
      break;
    }
  }
}

/* Copies the rectangle sr of src to (dx, dy) of dst, with an optional
 * source color key. The rectangles can overlap. */
void sgfx_copy(const sgfx_bits *dst, int dx, int dy, const sgfx_bits *src, const sgfx_irect *sr,
               int keyed, uint32_t key_lo, uint32_t key_hi) {
  sgfx_irect s = *sr;
  int n = sgfx_bytes_pp(&dst->fmt), x, y, y0, y1, step;
  size_t row;
  if (!sgfx_clip_copy(dst, &dx, &dy, src, &s))
    return;
  row = (size_t)s.w * (size_t)n;
  /* Go up when the destination is below the source in one buffer. */
  if (dst->bits == src->bits && dy > s.y) {
    y0 = s.h - 1;
    y1 = -1;
    step = -1;
  } else {
    y0 = 0;
    y1 = s.h;
    step = 1;
  }
  for (y = y0; y != y1; y += step) {
    const uint8_t *sp = pixel_addr(src, s.x, s.y + y);
    uint8_t *dp = pixel_addr(dst, dx, dy + y);
    if (!keyed) {
      memmove(dp, sp, row);
      continue;
    }
    if (dst->bits == src->bits && dy == s.y && dx > s.x) {
      /* Go from right to left in one row. */
      for (x = s.w - 1; x >= 0; x--) {
        uint32_t v = read_px(sp + (long)x * n, n);
        if (v < key_lo || v > key_hi)
          write_px(dp + (long)x * n, n, v);
      }
    } else {
      for (x = 0; x < s.w; x++) {
        uint32_t v = read_px(sp + (long)x * n, n);
        if (v < key_lo || v > key_hi)
          write_px(dp + (long)x * n, n, v);
      }
    }
  }
}

/* Copies the rectangle sr of src to the rectangle dr of dst with a
 * change of size, by the nearest pixel. */
void sgfx_stretch(const sgfx_bits *dst, const sgfx_irect *dr, const sgfx_bits *src,
                  const sgfx_irect *sr, int mirror, int keyed, uint32_t key_lo, uint32_t key_hi) {
  sgfx_irect d = *dr;
  int n = sgfx_bytes_pp(&dst->fmt), x, y;
  long fx, fy; /* 16.16 steps */
  if (dr->w <= 0 || dr->h <= 0 || sr->w <= 0 || sr->h <= 0)
    return;
  if (!sgfx_clip_rect(dst, &d))
    return;
  fx = ((long)sr->w << 16) / dr->w;
  fy = ((long)sr->h << 16) / dr->h;
  for (y = 0; y < d.h; y++) {
    long ry = (long)(d.y - dr->y + y);
    int sy = (int)((ry * fy + fy / 2) >> 16);
    const uint8_t *sp;
    uint8_t *dp = pixel_addr(dst, d.x, d.y + y);
    if (sy >= sr->h)
      sy = sr->h - 1;
    if (mirror & 2)
      sy = sr->h - 1 - sy;
    sp = pixel_addr(src, sr->x, sr->y + sy);
    for (x = 0; x < d.w; x++, dp += n) {
      long rx = (long)(d.x - dr->x + x);
      int sx = (int)((rx * fx + fx / 2) >> 16);
      uint32_t v;
      if (sx >= sr->w)
        sx = sr->w - 1;
      if (mirror & 1)
        sx = sr->w - 1 - sx;
      v = read_px(sp + (long)sx * n, n);
      if (keyed && v >= key_lo && v <= key_hi)
        continue;
      write_px(dp, n, v);
    }
  }
}

/* The shifts of a format with masks, to change its pixels to 0x00RRGGBB
 * quickly. */
typedef struct rgb_conv {
  uint32_t rmask, gmask, bmask;
  int rs, rb, gs, gb, bs, bb;
} rgb_conv;

/* Fills c for the format f. */
static void conv_init(rgb_conv *c, const sgfx_format *f) {
  c->rmask = f->rmask;
  c->gmask = f->gmask;
  c->bmask = f->bmask;
  c->rs = mask_shift(f->rmask, &c->rb);
  c->gs = mask_shift(f->gmask, &c->gb);
  c->bs = mask_shift(f->bmask, &c->bb);
}

/* Changes the pixel v to 0x00RRGGBB with the shifts of c. */
static uint32_t conv_px(const rgb_conv *c, uint32_t v) {
  return (expand8((v & c->rmask) >> c->rs, c->rb) << 16) |
         (expand8((v & c->gmask) >> c->gs, c->gb) << 8) | expand8((v & c->bmask) >> c->bs, c->bb);
}

/* Writes the rectangle sr of src, scaled to dw x dh pixels, to out as
 * pixels 0x00RRGGBB. */
void sgfx_scale_to_rgb(uint32_t *out, long dpitch, int dw, int dh, const sgfx_bits *src,
                       const sgfx_irect *sr) {
  int n = sgfx_bytes_pp(&src->fmt), x, y;
  long fx, fy;
  uint32_t lut[256];
  rgb_conv cv;
  int is8 = src->fmt.bpp == 8;
  if (dw <= 0 || dh <= 0 || sr->w <= 0 || sr->h <= 0)
    return;
  if (is8) {
    for (x = 0; x < 256; x++)
      lut[x] = sgfx_pixel_to_rgb(&src->fmt, src->pal, (uint32_t)x);
  } else {
    conv_init(&cv, &src->fmt);
  }
  fx = ((long)sr->w << 16) / dw;
  fy = ((long)sr->h << 16) / dh;
  for (y = 0; y < dh; y++) {
    int sy = (int)(((long)y * fy + fy / 2) >> 16);
    const uint8_t *sp;
    uint32_t *o = out + (long)y * dpitch;
    if (sy >= sr->h)
      sy = sr->h - 1;
    sp = pixel_addr(src, sr->x, sr->y + sy);
    if (dw == sr->w) {
      for (x = 0; x < dw; x++) {
        uint32_t v = read_px(sp + (long)x * n, n);
        o[x] = is8 ? lut[v & 0xFF] : conv_px(&cv, v);
      }
    } else {
      for (x = 0; x < dw; x++) {
        int sx = (int)(((long)x * fx + fx / 2) >> 16);
        uint32_t v;
        if (sx >= sr->w)
          sx = sr->w - 1;
        v = read_px(sp + (long)sx * n, n);
        o[x] = is8 ? lut[v & 0xFF] : conv_px(&cv, v);
      }
    }
  }
}

/* One color channel of a format: its mask, the position of its lowest
 * bit and its number of bits. */
typedef struct chan {
  uint32_t mask;
  int shift, bits;
} chan;

/* Fills c for the mask. */
static void chan_init(chan *c, uint32_t mask) {
  c->mask = mask;
  c->shift = mask_shift(mask, &c->bits);
}

/* Gives the 8-bit value v as the bits of the channel c. */
static uint32_t chan_put(const chan *c, uint32_t v) {
  if (!c->bits)
    return 0;
  v = c->bits >= 8 ? v << (c->bits - 8) : v >> (8 - c->bits);
  return (v << c->shift) & c->mask;
}

/* The number of entries of the cache of nearest palette entries. */
#define NEAR_CACHE 1024

/* Changes pixels from the format of one bitmap to the format of an
 * other bitmap. */
typedef struct px_conv {
  const sgfx_bits *src, *dst;
  int same;           /* the two formats are the same: no change */
  chan sc[4], dc[4];  /* red, green, blue and alpha of the source and the destination */
  int sdrop[4];       /* the low bits of a source channel of more than 8 bits */
  uint8_t sget[4][256];  /* the 8-bit value of each source channel value */
  uint32_t dput[4][256]; /* the destination bits of each 8-bit channel value */
  uint32_t lut[256];  /* the destination values of an 8-bit source */
  /* The nearest palette entries of an 8-bit destination, by color.
   * near_key holds the color + 1, or 0 for an empty entry. */
  uint32_t near_key[NEAR_CACHE];
  uint8_t near_val[NEAR_CACHE];
} px_conv;

/* Gives the destination value of the color rgb (0x00RRGGBB) and the
 * 8-bit alpha a. */
static uint32_t conv_rgb(px_conv *c, uint32_t rgb, uint32_t a) {
  if (c->dst->fmt.bpp == 8) {
    unsigned h = (unsigned)((uint32_t)(rgb * 2654435761UL) >> 22) & (NEAR_CACHE - 1);
    if (c->near_key[h] != rgb + 1) {
      c->near_key[h] = rgb + 1;
      c->near_val[h] = (uint8_t)sgfx_rgb_to_pixel(&c->dst->fmt, c->dst->pal, rgb);
    }
    return c->near_val[h];
  }
  return c->dput[0][(rgb >> 16) & 0xFF] | c->dput[1][(rgb >> 8) & 0xFF] | c->dput[2][rgb & 0xFF] |
         c->dput[3][a & 0xFF];
}

/* Gives the 8-bit value of channel i of the source value v. */
static uint32_t conv_get(const px_conv *c, int i, uint32_t v) {
  return c->sget[i][((v & c->sc[i].mask) >> c->sc[i].shift) >> c->sdrop[i]];
}

/* Gives the destination value of the source value v. */
static uint32_t conv_one(px_conv *c, uint32_t v) {
  if (c->same)
    return v;
  if (c->src->fmt.bpp == 8)
    return c->lut[v & 0xFF];
  return conv_rgb(c, (conv_get(c, 0, v) << 16) | (conv_get(c, 1, v) << 8) | conv_get(c, 2, v),
                  c->sc[3].bits ? conv_get(c, 3, v) : 0xFF);
}

/* Prepares c to change the pixels of src to the format of dst. The
 * alpha bits of a source without alpha become 1. */
static void conv_prepare(px_conv *c, const sgfx_bits *dst, const sgfx_bits *src,
                         uint32_t src_amask, uint32_t dst_amask) {
  int i, j;
  c->src = src;
  c->dst = dst;
  c->same = sgfx_format_equal(&dst->fmt, &src->fmt) && src_amask == dst_amask;
  if (c->same)
    return;
  chan_init(&c->sc[0], src->fmt.rmask);
  chan_init(&c->sc[1], src->fmt.gmask);
  chan_init(&c->sc[2], src->fmt.bmask);
  chan_init(&c->sc[3], src_amask);
  chan_init(&c->dc[0], dst->fmt.rmask);
  chan_init(&c->dc[1], dst->fmt.gmask);
  chan_init(&c->dc[2], dst->fmt.bmask);
  chan_init(&c->dc[3], dst_amask);
  /* Tables for each channel, so that a pixel needs no shifts that
   * depend on the format. */
  for (i = 0; i < 4; i++) {
    c->sdrop[i] = c->sc[i].bits > 8 ? c->sc[i].bits - 8 : 0;
    for (j = 0; j < 256; j++) {
      c->sget[i][j] = (uint8_t)(c->sdrop[i] ? (uint32_t)j : expand8((uint32_t)j, c->sc[i].bits));
      c->dput[i][j] = chan_put(&c->dc[i], (uint32_t)j);
    }
  }
  memset(c->near_key, 0, sizeof(c->near_key));
  if (src->fmt.bpp == 8)
    for (i = 0; i < 256; i++)
      c->lut[i] = conv_rgb(c, sgfx_pixel_to_rgb(&src->fmt, src->pal, (uint32_t)i), 0xFF);
}

/* Copies with a change of format, a destination color key, or both. */
void sgfx_blit(const sgfx_bits *dst, const sgfx_irect *dr, const sgfx_bits *src,
               const sgfx_irect *sr, const sgfx_blit_fx *fx) {
  static const sgfx_blit_fx none;
  sgfx_irect d = *dr, s = *sr;
  sgfx_bits tmp;
  px_conv *cv;
  int sn = sgfx_bytes_pp(&src->fmt), dn = sgfx_bytes_pp(&dst->fmt), x, y;
  long fx16, fy16; /* 16.16 steps */
  if (!fx)
    fx = &none;
  /* The two fast paths: the same format and no destination key. */
  if (!fx->dst_key && sgfx_format_equal(&dst->fmt, &src->fmt)) {
    if (dr->w == sr->w && dr->h == sr->h && !fx->mirror)
      sgfx_copy(dst, dr->x, dr->y, src, sr, fx->src_key, fx->src_lo, fx->src_hi);
    else
      sgfx_stretch(dst, dr, src, sr, fx->mirror, fx->src_key, fx->src_lo, fx->src_hi);
    return;
  }
  if (dr->w <= 0 || dr->h <= 0 || sr->w <= 0 || sr->h <= 0 || !sgfx_clip_rect(dst, &d))
    return;
  cv = (px_conv *)malloc(sizeof(*cv));
  if (!cv)
    return;
  /* A blit in one bitmap reads a copy of the source rectangle. */
  tmp.bits = NULL;
  if (dst->bits == src->bits) {
    tmp = *src;
    tmp.pitch = (long)s.w * sn;
    tmp.width = s.w;
    tmp.height = s.h;
    tmp.bits = (uint8_t *)sgfx_big_alloc(tmp.pitch * s.h);
    if (!tmp.bits) {
      free(cv);
      return;
    }
    for (y = 0; y < s.h; y++)
      memcpy(tmp.bits + (long)y * tmp.pitch, pixel_addr(src, s.x, s.y + y), (size_t)tmp.pitch);
    src = &tmp;
    s.x = s.y = 0;
  }
  conv_prepare(cv, dst, src, fx->src_amask, fx->dst_amask);
  fx16 = ((long)s.w << 16) / dr->w;
  fy16 = ((long)s.h << 16) / dr->h;
  for (y = 0; y < d.h; y++) {
    int sy = (int)(((long)(d.y - dr->y + y) * fy16 + fy16 / 2) >> 16);
    const uint8_t *sp;
    uint8_t *dp = pixel_addr(dst, d.x, d.y + y);
    if (sy >= s.h)
      sy = s.h - 1;
    if (fx->mirror & 2)
      sy = s.h - 1 - sy;
    sp = pixel_addr(src, s.x, s.y + sy);
    for (x = 0; x < d.w; x++, dp += dn) {
      int sx = (int)(((long)(d.x - dr->x + x) * fx16 + fx16 / 2) >> 16);
      uint32_t v;
      if (sx >= s.w)
        sx = s.w - 1;
      if (fx->mirror & 1)
        sx = s.w - 1 - sx;
      v = read_px(sp + (long)sx * sn, sn);
      if (fx->src_key && v >= fx->src_lo && v <= fx->src_hi)
        continue;
      if (fx->dst_key) {
        uint32_t dv = read_px(dp, dn);
        if (dv < fx->dst_lo || dv > fx->dst_hi)
          continue;
      }
      write_px(dp, dn, conv_one(cv, v));
    }
  }
  if (tmp.bits)
    sgfx_big_free(tmp.bits);
  free(cv);
}
