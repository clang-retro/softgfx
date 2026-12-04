/* ttf.c - the TrueType font engine of softgfx DirectWrite.
 *
 * The format is in the OpenType specification. All values in a font
 * file are big-endian. The engine checks each offset before it reads,
 * so that a damaged file cannot make it read outside the data.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "ttf.h"

/* The tags of the tables, in the order of the TTF_ values. */
static const char tags[TTF_NTABLES][5] = {"head", "hhea", "hmtx", "maxp", "cmap", "loca", "glyf",
                                          "name", "OS/2", "post", "CFF ", "vhea", "vmtx"};

/* Gives the tag of a table as DWRITE_MAKE_OPENTYPE_TAG makes it. */
uint32_t ttf_tag_of(int table) {
  const char *t = tags[table];
  return (uint32_t)(uint8_t)t[0] | ((uint32_t)(uint8_t)t[1] << 8) | ((uint32_t)(uint8_t)t[2] << 16) |
         ((uint32_t)(uint8_t)t[3] << 24);
}

/* Gives the signed big-endian value at p. */
static int16_t s16(const uint8_t *p) {
  return (int16_t)ttf_u16(p);
}

/* Tells if a font file starts with the version of a TrueType font. */
static int sfnt_version(uint32_t v) {
  return v == 0x00010000u || v == 0x74727565u /* true */ || v == 0x4F54544Fu /* OTTO */;
}

/* Gives the number of faces in a font file. */
uint32_t ttf_face_count(const uint8_t *data, size_t size) {
  uint32_t v, n;
  if (size < 12)
    return 0;
  v = ttf_u32(data);
  if (sfnt_version(v))
    return 1;
  if (v != 0x74746366u /* ttcf */)
    return 0;
  n = ttf_u32(data + 8);
  if (n == 0 || n > 4096 || 12 + (size_t)n * 4 > size)
    return 0;
  return n;
}

/* Gives the offset of the table directory of a face. */
int ttf_dir_offset(const uint8_t *data, size_t size, uint32_t index, uint32_t *offset) {
  uint32_t n = ttf_face_count(data, size);
  if (index >= n)
    return 0;
  if (sfnt_version(ttf_u32(data))) {
    *offset = 0;
    return 1;
  }
  *offset = ttf_u32(data + 12 + (size_t)index * 4);
  return 1;
}

/* Gives the number of bytes of a table directory. */
size_t ttf_dir_size(const uint8_t *data) {
  return 12 + (size_t)ttf_u16(data + 4) * 16;
}

/* Reads the table records of a table directory. */
int ttf_read_dir(const uint8_t *data, size_t avail, size_t size, ttf_dir *dir) {
  unsigned n, i, t;
  memset(dir, 0, sizeof(*dir));
  if (avail < 12 || !sfnt_version(ttf_u32(data)))
    return 0;
  n = ttf_u16(data + 4);
  if (ttf_dir_size(data) > avail)
    return 0;
  for (i = 0; i < n; i++) {
    const uint8_t *r = data + 12 + i * 16;
    uint32_t off = ttf_u32(r + 8), len = ttf_u32(r + 12);
    if (off > size || len > size - off)
      continue;
    for (t = 0; t < TTF_NTABLES; t++)
      if (!memcmp(r, tags[t], 4)) {
        dir->off[t] = off;
        dir->len[t] = len;
      }
  }
  return 1;
}

/* Gives 1 when a cmap subtable of a format can be used. */
static int cmap_format_ok(unsigned fmt) {
  return fmt == 0 || fmt == 4 || fmt == 6 || fmt == 12 || fmt == 13;
}

/* Selects the character map of a face. */
static void select_cmap(ttf_face *f) {
  const uint8_t *c = f->tab[TTF_CMAP];
  uint32_t len = f->len[TTF_CMAP];
  unsigned n, i;
  int best = 0;
  f->cmap = NULL;
  f->cmap_len = 0;
  f->cmap_symbol = 0;
  if (!c || len < 4)
    return;
  n = ttf_u16(c + 2);
  if (4 + n * 8 > len)
    return;
  for (i = 0; i < n; i++) {
    unsigned plat = ttf_u16(c + 4 + i * 8), enc = ttf_u16(c + 6 + i * 8);
    uint32_t off = ttf_u32(c + 8 + i * 8);
    unsigned fmt;
    int score = 0;
    if (off + 4 > len)
      continue;
    fmt = ttf_u16(c + off);
    if (!cmap_format_ok(fmt))
      continue;
    /* The full Unicode maps first, then the BMP maps, then the others. */
    if ((plat == 3 && enc == 10) || (plat == 0 && (enc == 4 || enc == 6)))
      score = 6;
    else if (plat == 3 && enc == 1)
      score = 5;
    else if (plat == 0)
      score = 4;
    else if (plat == 3 && enc == 0)
      score = 3;
    else if (plat == 1 && enc == 0)
      score = 1;
    if (fmt == 12 || fmt == 13)
      score += 1;
    if (score > best) {
      best = score;
      f->cmap = c + off;
      f->cmap_len = len - off;
      f->cmap_symbol = plat == 3 && enc == 0;
    }
  }
}

/* Opens a face from its tables. */
int ttf_open(ttf_face *f) {
  const uint8_t *h = f->tab[TTF_HEAD], *hh = f->tab[TTF_HHEA], *mp = f->tab[TTF_MAXP];
  if (!h || f->len[TTF_HEAD] < 54 || !hh || f->len[TTF_HHEA] < 36 || !mp || f->len[TTF_MAXP] < 6)
    return 0;
  f->units_per_em = ttf_u16(h + 18);
  if (f->units_per_em < 16 || f->units_per_em > 16384)
    return 0;
  f->loca_long = s16(h + 50);
  f->num_glyphs = ttf_u16(mp + 4);
  f->num_hmetrics = ttf_u16(hh + 34);
  f->hhea_ascender = s16(hh + 4);
  f->hhea_descender = s16(hh + 6);
  f->hhea_line_gap = s16(hh + 8);
  if (!f->tab[TTF_HMTX] || (size_t)f->num_hmetrics * 4 > f->len[TTF_HMTX])
    f->num_hmetrics = 0;
  if (!f->tab[TTF_GLYF] && !f->tab[TTF_CFF])
    return 0;
  select_cmap(f);
  return 1;
}

/* Opens a face of a font file in memory. */
int ttf_open_memory(ttf_face *f, const uint8_t *data, size_t size, uint32_t index) {
  uint32_t off;
  ttf_dir d;
  int t;
  memset(f, 0, sizeof(*f));
  if (!ttf_dir_offset(data, size, index, &off) || off > size || size - off < 12)
    return 0;
  if (!ttf_read_dir(data + off, size - off, size, &d))
    return 0;
  for (t = 0; t < TTF_NTABLES; t++)
    if (d.len[t]) {
      f->tab[t] = data + d.off[t];
      f->len[t] = d.len[t];
    }
  return ttf_open(f);
}

/* Looks up a code point in a format 4 subtable. */
static uint16_t cmap4(const uint8_t *c, uint32_t len, uint32_t cp) {
  unsigned segx2, lo, hi;
  const uint8_t *ends, *starts, *deltas, *ranges;
  if (cp > 0xFFFF || len < 14)
    return 0;
  segx2 = ttf_u16(c + 6);
  if (14 + (size_t)segx2 * 4 + 2 > len)
    return 0;
  ends = c + 14;
  starts = ends + segx2 + 2;
  deltas = starts + segx2;
  ranges = deltas + segx2;
  /* Binary search of the first segment with end >= cp. */
  lo = 0;
  hi = segx2 / 2;
  while (lo < hi) {
    unsigned mid = (lo + hi) / 2;
    if (ttf_u16(ends + mid * 2) < cp)
      lo = mid + 1;
    else
      hi = mid;
  }
  if (lo >= segx2 / 2)
    return 0;
  {
    unsigned start = ttf_u16(starts + lo * 2), ro = ttf_u16(ranges + lo * 2);
    unsigned delta = ttf_u16(deltas + lo * 2);
    if (cp < start)
      return 0;
    if (ro == 0)
      return (uint16_t)(cp + delta);
    {
      size_t at = (size_t)(ranges + lo * 2 - c) + ro + (cp - start) * 2;
      unsigned g;
      if (at + 2 > len)
        return 0;
      g = ttf_u16(c + at);
      return g ? (uint16_t)(g + delta) : 0;
    }
  }
}

/* Looks up a code point in a format 12 or 13 subtable. */
static uint16_t cmap12(const uint8_t *c, uint32_t len, uint32_t cp, int many_to_one) {
  uint32_t n, lo = 0, hi;
  if (len < 16)
    return 0;
  n = ttf_u32(c + 12);
  if (n > (len - 16) / 12)
    return 0;
  hi = n;
  while (lo < hi) {
    uint32_t mid = (lo + hi) / 2;
    const uint8_t *g = c + 16 + mid * 12;
    uint32_t s = ttf_u32(g), e = ttf_u32(g + 4);
    if (cp < s)
      hi = mid;
    else if (cp > e)
      lo = mid + 1;
    else {
      uint32_t id = ttf_u32(g + 8) + (many_to_one ? 0 : cp - s);
      return id > 0xFFFF ? 0 : (uint16_t)id;
    }
  }
  return 0;
}

/* Looks up a code point in the selected subtable. */
static uint16_t cmap_lookup(const ttf_face *f, uint32_t cp) {
  const uint8_t *c = f->cmap;
  uint32_t len = f->cmap_len;
  switch (ttf_u16(c)) {
  case 0:
    return cp < 256 && len >= 6 + 256 ? c[6 + cp] : 0;
  case 4:
    return cmap4(c, len, cp);
  case 6: {
    unsigned first, count;
    if (len < 10)
      return 0;
    first = ttf_u16(c + 6);
    count = ttf_u16(c + 8);
    if (cp < first || cp - first >= count || 10 + (size_t)(cp - first) * 2 + 2 > len)
      return 0;
    return ttf_u16(c + 10 + (cp - first) * 2);
  }
  case 12:
    return cmap12(c, len, cp, 0);
  case 13:
    return cmap12(c, len, cp, 1);
  }
  return 0;
}

/* Gives the glyph of a code point. */
uint16_t ttf_glyph(const ttf_face *f, uint32_t cp) {
  uint16_t g;
  if (!f->cmap)
    return 0;
  g = cmap_lookup(f, cp);
  /* A symbol font maps the characters 0x20 to 0xFF at 0xF020 to 0xF0FF. */
  if (!g && f->cmap_symbol && cp < 0x100)
    g = cmap_lookup(f, 0xF000 + cp);
  return g < f->num_glyphs ? g : 0;
}

/* Gives the horizontal metrics of a glyph. */
void ttf_hmetrics(const ttf_face *f, uint16_t glyph, uint16_t *advance, int16_t *lsb) {
  const uint8_t *m = f->tab[TTF_HMTX];
  uint32_t len = f->len[TTF_HMTX];
  *advance = 0;
  *lsb = 0;
  if (!m || !f->num_hmetrics)
    return;
  if (glyph < f->num_hmetrics) {
    *advance = ttf_u16(m + glyph * 4);
    *lsb = s16(m + glyph * 4 + 2);
  } else {
    size_t at = (size_t)f->num_hmetrics * 4 + (size_t)(glyph - f->num_hmetrics) * 2;
    *advance = ttf_u16(m + (f->num_hmetrics - 1) * 4);
    if (at + 2 <= len)
      *lsb = s16(m + at);
  }
}

/* Gives the vertical metrics of a glyph. */
void ttf_vmetrics(const ttf_face *f, uint16_t glyph, uint16_t *advance, int16_t *tsb) {
  const uint8_t *vh = f->tab[TTF_VHEA], *vm = f->tab[TTF_VMTX];
  int16_t box[4];
  if (vh && f->len[TTF_VHEA] >= 36 && vm) {
    unsigned n = ttf_u16(vh + 34);
    if (n && (size_t)n * 4 <= f->len[TTF_VMTX]) {
      unsigned i = glyph < n ? glyph : n - 1;
      *advance = ttf_u16(vm + i * 4);
      if (glyph < n)
        *tsb = s16(vm + i * 4 + 2);
      else {
        size_t at = (size_t)n * 4 + (size_t)(glyph - n) * 2;
        *tsb = at + 2 <= f->len[TTF_VMTX] ? s16(vm + at) : 0;
      }
      return;
    }
  }
  *advance = (uint16_t)(f->hhea_ascender - f->hhea_descender);
  *tsb = ttf_glyph_box(f, glyph, box) ? (int16_t)(f->hhea_ascender - box[3]) : 0;
}

/* Gives the data of a glyph in the glyf table, or NULL when it is
 * empty or not valid. */
static const uint8_t *glyph_data(const ttf_face *f, uint16_t glyph, uint32_t *len) {
  const uint8_t *loca = f->tab[TTF_LOCA];
  uint32_t a, b;
  if (!loca || !f->tab[TTF_GLYF] || glyph >= f->num_glyphs)
    return NULL;
  if (f->loca_long) {
    if ((size_t)glyph * 4 + 8 > f->len[TTF_LOCA])
      return NULL;
    a = ttf_u32(loca + glyph * 4);
    b = ttf_u32(loca + glyph * 4 + 4);
  } else {
    if ((size_t)glyph * 2 + 4 > f->len[TTF_LOCA])
      return NULL;
    a = (uint32_t)ttf_u16(loca + glyph * 2) * 2;
    b = (uint32_t)ttf_u16(loca + glyph * 2 + 2) * 2;
  }
  if (b <= a || b > f->len[TTF_GLYF] || b - a < 10)
    return NULL;
  *len = b - a;
  return f->tab[TTF_GLYF] + a;
}

/* Gives the bounding box of a glyph. */
int ttf_glyph_box(const ttf_face *f, uint16_t glyph, int16_t box[4]) {
  uint32_t len;
  const uint8_t *g = glyph_data(f, glyph, &len);
  if (!g)
    return 0;
  box[0] = s16(g + 2);
  box[1] = s16(g + 4);
  box[2] = s16(g + 6);
  box[3] = s16(g + 8);
  return 1;
}

/* A 2x3 matrix for the components of a composite glyph. */
typedef struct xform {
  float a, b, c, d, e, f; /* x' = a x + c y + e, y' = b x + d y + f */
} xform;

/* Applies a matrix to a point. */
static void apply(const xform *m, float *x, float *y) {
  float nx = m->a * *x + m->c * *y + m->e, ny = m->b * *x + m->d * *y + m->f;
  *x = nx;
  *y = ny;
}

static int simple_points(const uint8_t *g, const uint8_t *p, const uint8_t *end, int ncont, unsigned npts,
                         uint8_t *flags, int16_t *xs, int16_t *ys, const xform *m, const ttf_sink *s);

/* Sends the contours of a simple glyph to a sink. */
static int simple_outline(const uint8_t *g, uint32_t len, int ncont, const xform *m, const ttf_sink *s) {
  const uint8_t *p = g + 10, *end = g + len;
  unsigned npts, ninstr;
  uint8_t *flags;
  int16_t *xs, *ys;
  uint8_t fbuf[256];
  int16_t xbuf[256], ybuf[256];
  void *heap = NULL;
  int ok;
  if (p + ncont * 2 + 2 > end)
    return 0;
  npts = ncont ? ttf_u16(p + (ncont - 1) * 2) + 1u : 0;
  ninstr = ttf_u16(p + ncont * 2);
  p += ncont * 2 + 2 + ninstr;
  if (p > end)
    return 0;
  if (npts <= 256) {
    flags = fbuf;
    xs = xbuf;
    ys = ybuf;
  } else {
    /* A large glyph: the arrays come from the heap. */
    heap = malloc((size_t)npts * 5);
    if (!heap)
      return 0;
    xs = (int16_t *)heap;
    ys = xs + npts;
    flags = (uint8_t *)(ys + npts);
  }
  ok = simple_points(g, p, end, ncont, npts, flags, xs, ys, m, s);
  free(heap);
  return ok;
}

/* Reads the points of a simple glyph from p and sends its contours to
 * a sink. The arrays have npts entries. */
static int simple_points(const uint8_t *g, const uint8_t *p, const uint8_t *end, int ncont, unsigned npts,
                         uint8_t *flags, int16_t *xs, int16_t *ys, const xform *m, const ttf_sink *s) {
  unsigned i;
  int c, ok = 0;
  long x = 0, y = 0;
  /* The flags, with repeats. */
  for (i = 0; i < npts;) {
    uint8_t fl;
    if (p >= end)
      return 0;
    fl = *p++;
    flags[i++] = fl;
    if (fl & 8) {
      unsigned r;
      if (p >= end)
        return 0;
      r = *p++;
      while (r-- && i < npts)
        flags[i++] = fl;
    }
  }
  /* The x coordinates. */
  for (i = 0; i < npts; i++) {
    uint8_t fl = flags[i];
    if (fl & 2) {
      if (p >= end)
        return 0;
      x += (fl & 16) ? *p : -(long)*p;
      p++;
    } else if (!(fl & 16)) {
      if (p + 2 > end)
        return 0;
      x += s16(p);
      p += 2;
    }
    xs[i] = (int16_t)x;
  }
  /* The y coordinates. */
  for (i = 0; i < npts; i++) {
    uint8_t fl = flags[i];
    if (fl & 4) {
      if (p >= end)
        return 0;
      y += (fl & 32) ? *p : -(long)*p;
      p++;
    } else if (!(fl & 32)) {
      if (p + 2 > end)
        return 0;
      y += s16(p);
      p += 2;
    }
    ys[i] = (int16_t)y;
  }
  /* The contours. */
  {
    unsigned first = 0;
    for (c = 0; c < ncont; c++) {
      unsigned last = ttf_u16(g + 10 + c * 2), n, k, st;
      float sx, sy, px, py;
      int have_ctrl = 0;
      float cx = 0, cy = 0;
      if (last < first || last >= npts)
        return 0;
      n = last - first + 1;
      if (n < 2) {
        first = last + 1;
        continue;
      }
      /* The start point: an on-curve point, or the middle of two
       * off-curve points. */
      if (flags[first] & 1) {
        sx = xs[first];
        sy = ys[first];
        st = 1;
      } else if (flags[last] & 1) {
        sx = xs[last];
        sy = ys[last];
        st = 0;
        n--; /* the last point is the start */
      } else {
        sx = (xs[first] + xs[last]) * 0.5f;
        sy = (ys[first] + ys[last]) * 0.5f;
        st = 0;
      }
      px = sx;
      py = sy;
      apply(m, &px, &py);
      s->move(s->ctx, px, py);
      for (k = st; k < n; k++) {
        unsigned idx = first + k;
        float qx = xs[idx], qy = ys[idx];
        if (flags[idx] & 1) {
          float tx = qx, ty = qy;
          apply(m, &tx, &ty);
          if (have_ctrl) {
            float ux = cx, uy = cy;
            apply(m, &ux, &uy);
            s->quad(s->ctx, ux, uy, tx, ty);
            have_ctrl = 0;
          } else
            s->line(s->ctx, tx, ty);
        } else {
          if (have_ctrl) {
            float mx = (cx + qx) * 0.5f, my = (cy + qy) * 0.5f, ux = cx, uy = cy;
            apply(m, &mx, &my);
            apply(m, &ux, &uy);
            s->quad(s->ctx, ux, uy, mx, my);
          }
          cx = qx;
          cy = qy;
          have_ctrl = 1;
        }
      }
      /* Back to the start point. */
      {
        float tx = sx, ty = sy;
        apply(m, &tx, &ty);
        if (have_ctrl) {
          float ux = cx, uy = cy;
          apply(m, &ux, &uy);
          s->quad(s->ctx, ux, uy, tx, ty);
        } else
          s->line(s->ctx, tx, ty);
      }
      s->close(s->ctx);
      first = last + 1;
    }
    ok = 1;
  }
  return ok;
}

/* Sends the outline of a glyph (simple or composite) to a sink. */
static int outline(const ttf_face *f, uint16_t glyph, const xform *m, const ttf_sink *s, int depth) {
  uint32_t len;
  const uint8_t *g = glyph_data(f, glyph, &len), *p, *end;
  int ncont;
  if (!g)
    return glyph < f->num_glyphs; /* an empty glyph (a space) is valid */
  ncont = s16(g);
  if (ncont >= 0)
    return simple_outline(g, len, ncont, m, s);
  if (depth > 8)
    return 0;
  p = g + 10;
  end = g + len;
  for (;;) {
    unsigned fl, sub;
    float dx, dy;
    xform cm, t;
    if (p + 4 > end)
      return 0;
    fl = ttf_u16(p);
    sub = ttf_u16(p + 2);
    p += 4;
    if (fl & 1) { /* ARG_1_AND_2_ARE_WORDS */
      if (p + 4 > end)
        return 0;
      dx = s16(p);
      dy = s16(p + 2);
      p += 4;
    } else {
      if (p + 2 > end)
        return 0;
      dx = (int8_t)p[0];
      dy = (int8_t)p[1];
      p += 2;
    }
    if (!(fl & 2)) /* point numbers: not supported, no offset */
      dx = dy = 0;
    cm.a = cm.d = 1;
    cm.b = cm.c = 0;
    if (fl & 8) { /* WE_HAVE_A_SCALE */
      if (p + 2 > end)
        return 0;
      cm.a = cm.d = s16(p) / 16384.0f;
      p += 2;
    } else if (fl & 0x40) { /* WE_HAVE_AN_X_AND_Y_SCALE */
      if (p + 4 > end)
        return 0;
      cm.a = s16(p) / 16384.0f;
      cm.d = s16(p + 2) / 16384.0f;
      p += 4;
    } else if (fl & 0x80) { /* WE_HAVE_A_TWO_BY_TWO */
      if (p + 8 > end)
        return 0;
      cm.a = s16(p) / 16384.0f;
      cm.b = s16(p + 2) / 16384.0f;
      cm.c = s16(p + 4) / 16384.0f;
      cm.d = s16(p + 6) / 16384.0f;
      p += 8;
    }
    cm.e = dx;
    cm.f = dy;
    /* t = cm then m. */
    t.a = m->a * cm.a + m->c * cm.b;
    t.b = m->b * cm.a + m->d * cm.b;
    t.c = m->a * cm.c + m->c * cm.d;
    t.d = m->b * cm.c + m->d * cm.d;
    t.e = m->a * cm.e + m->c * cm.f + m->e;
    t.f = m->b * cm.e + m->d * cm.f + m->f;
    if (!outline(f, (uint16_t)sub, &t, s, depth + 1))
      return 0;
    if (!(fl & 0x20)) /* MORE_COMPONENTS */
      break;
  }
  return 1;
}

/* Sends the outline of a glyph to a sink. */
int ttf_outline(const ttf_face *f, uint16_t glyph, const ttf_sink *sink) {
  xform m = {1, 0, 0, 1, 0, 0};
  return outline(f, glyph, &m, sink, 0);
}

/* Gives the weight, the stretch and the style of a face. */
void ttf_get_style(const ttf_face *f, ttf_style *s) {
  const uint8_t *o = f->tab[TTF_OS2], *h = f->tab[TTF_HEAD];
  s->weight = 400;
  s->stretch = 5;
  s->style = 0;
  s->symbol = f->cmap_symbol;
  if (o && f->len[TTF_OS2] >= 64) {
    unsigned w = ttf_u16(o + 4), wd = ttf_u16(o + 6), sel = ttf_u16(o + 62);
    if (w >= 1 && w <= 9)
      w *= 100;
    if (w >= 1 && w <= 1000)
      s->weight = (int)w;
    if (wd >= 1 && wd <= 9)
      s->stretch = (int)wd;
    if (sel & 1)
      s->style = 2;
    else if (sel & 0x200)
      s->style = 1;
    if (f->len[TTF_OS2] >= 82 && (ttf_u32(o + 78) & 0x80000000u))
      s->symbol = 1;
  } else if (h) {
    unsigned mac = ttf_u16(h + 44);
    if (mac & 1)
      s->weight = 700;
    if (mac & 2)
      s->style = 2;
  }
}

/* Gives the metrics of a face. */
void ttf_get_metrics(const ttf_face *f, ttf_metrics *m) {
  const uint8_t *o = f->tab[TTF_OS2], *p = f->tab[TTF_POST];
  int hh_total = f->hhea_ascender - f->hhea_descender + f->hhea_line_gap;
  int16_t box[4];
  memset(m, 0, sizeof(*m));
  m->units_per_em = f->units_per_em;
  m->ascent = f->hhea_ascender;
  m->descent = -f->hhea_descender;
  m->line_gap = f->hhea_line_gap;
  if (o && f->len[TTF_OS2] >= 78) {
    int wa = ttf_u16(o + 74), wd = ttf_u16(o + 76);
    if (wa + wd > 0) {
      m->ascent = wa;
      m->descent = wd;
      m->line_gap = hh_total - wa - wd;
      if (m->line_gap < 0)
        m->line_gap = 0;
    }
    m->strike_size = s16(o + 26);
    m->strike_pos = s16(o + 28);
  }
  if (o && f->len[TTF_OS2] >= 90 && ttf_u16(o) >= 2) {
    m->x_height = s16(o + 86);
    m->cap_height = s16(o + 88);
  }
  if (!m->cap_height)
    m->cap_height = ttf_glyph_box(f, ttf_glyph(f, 'H'), box) ? box[3] : m->ascent * 7 / 10;
  if (!m->x_height)
    m->x_height = ttf_glyph_box(f, ttf_glyph(f, 'x'), box) ? box[3] : m->ascent / 2;
  if (p && f->len[TTF_POST] >= 12) {
    m->underline_pos = s16(p + 8);
    m->underline_size = s16(p + 10);
  }
  if (m->underline_size <= 0) {
    m->underline_size = f->units_per_em / 14;
    m->underline_pos = -f->units_per_em / 10;
  }
  if (m->strike_size <= 0) {
    m->strike_size = m->underline_size;
    m->strike_pos = m->x_height / 2;
  }
}

/* Visits the records of a name: calls fn for each one with the name
 * ID. Gives the first record that fn accepts (fn gives 1), or NULL. */
static const uint8_t *name_record(const ttf_face *f, int id, int (*fn)(const uint8_t *rec, void *ctx), void *ctx) {
  const uint8_t *t = f->tab[TTF_NAME];
  uint32_t len = f->len[TTF_NAME];
  unsigned n, i;
  if (!t || len < 6)
    return NULL;
  n = ttf_u16(t + 2);
  if (6 + (size_t)n * 12 > len)
    return NULL;
  for (i = 0; i < n; i++) {
    const uint8_t *r = t + 6 + i * 12;
    if (ttf_u16(r + 6) == id && fn(r, ctx))
      return r;
  }
  return NULL;
}

/* The search for a name record. */
typedef struct name_query {
  int lang;
  int pass; /* 0: Windows with lang, 1: Windows any, 2: Unicode, 3: Macintosh Roman */
} name_query;

/* Tells if a name record fits a query. */
static int name_fits(const uint8_t *r, void *ctx) {
  name_query *q = (name_query *)ctx;
  unsigned plat = ttf_u16(r), enc = ttf_u16(r + 2), lang = ttf_u16(r + 4);
  switch (q->pass) {
  case 0:
    return plat == 3 && (enc == 1 || enc == 0 || enc == 10) && (int)lang == q->lang;
  case 1:
    return plat == 3 && (enc == 1 || enc == 0 || enc == 10);
  case 2:
    return plat == 0;
  default:
    return plat == 1 && enc == 0;
  }
}

/* Copies the string of a name record in UTF-16. */
static int name_string(const ttf_face *f, const uint8_t *r, uint16_t *out, int cap) {
  const uint8_t *t = f->tab[TTF_NAME];
  uint32_t len = f->len[TTF_NAME], so = ttf_u16(t + 4), off = ttf_u16(r + 10), n = ttf_u16(r + 8), i;
  int wide = ttf_u16(r) != 1, k = 0;
  if (so + off + n > len)
    return -1;
  t += so + off;
  if (wide) {
    for (i = 0; i + 1 < n && k < cap - 1; i += 2)
      out[k++] = ttf_u16(t + i);
  } else {
    for (i = 0; i < n && k < cap - 1; i++)
      out[k++] = t[i]; /* Macintosh Roman: the ASCII part is the same */
  }
  if (cap > 0)
    out[k] = 0;
  return k;
}

/* Gives a name of a face. */
int ttf_name(const ttf_face *f, int id, int lang, uint16_t *out, int cap) {
  name_query q;
  const uint8_t *r = NULL;
  q.lang = lang ? lang : 0x409;
  for (q.pass = 0; q.pass < 4 && !r; q.pass++)
    r = name_record(f, id, name_fits, &q);
  if (!r)
    return -1;
  return name_string(f, r, out, cap);
}

/* The collection of the languages of a name. */
typedef struct lang_list {
  uint16_t *langs;
  int n, cap;
} lang_list;

/* Adds the language of a Windows name record to a list. */
static int add_lang(const uint8_t *r, void *ctx) {
  lang_list *l = (lang_list *)ctx;
  unsigned lang = ttf_u16(r + 4);
  int i;
  if (ttf_u16(r) != 3)
    return 0;
  for (i = 0; i < l->n; i++)
    if (l->langs[i] == lang)
      return 0;
  if (l->n < l->cap)
    l->langs[l->n++] = (uint16_t)lang;
  return 0;
}

/* Gives the Windows language IDs of a name. */
int ttf_name_langs(const ttf_face *f, int id, uint16_t *langs, int cap) {
  lang_list l;
  uint16_t tmp[2];
  l.langs = langs;
  l.n = 0;
  l.cap = cap;
  name_record(f, id, add_lang, &l);
  if (!l.n && cap > 0 && ttf_name(f, id, 0, tmp, 2) >= 0)
    langs[l.n++] = 0x409;
  return l.n;
}
