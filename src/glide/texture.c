/* texture.c - the texture memory of TMU0 and the texture cache.
 *
 * grTexDownloadMipMap and the other download functions write the texels
 * into a block of bytes, as on the card. The levels of a texture are
 * one after the other, from the largest to the smallest. grTexSource
 * selects a texture by its start address and its format; the cache
 * then gives a softgl texture with the same texels in RGBA. A download
 * to the memory of a texture, or a new palette or NCC table, makes the
 * cache convert the texture again.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "glide_int.h"

/* Gives the width and the height of a level. */
void gr_level_size(int lod, int aspect, int *w, int *h) {
  int s = 256 >> lod;
  int a = aspect - GR_ASPECT_1x1;
  int r;
  if (a <= 0) {
    r = s >> -a;
    *w = s;
    *h = r < 1 ? 1 : r;
  } else {
    r = s >> a;
    *h = s;
    *w = r < 1 ? 1 : r;
  }
}

/* Gives the bytes of a texel of a format. */
static int texel_bytes(int format) {
  return format >= GR_TEXFMT_16BIT ? 2 : 1;
}

/* Gives 1 when evenodd selects the level lod. */
static int level_in(int lod, uint32_t evenodd) {
  return (evenodd & ((lod & 1) ? GR_MIPMAPLEVELMASK_ODD : GR_MIPMAPLEVELMASK_EVEN)) != 0;
}

/* Gives the bytes of a level. */
static uint32_t level_bytes(int lod, int aspect, int format) {
  int w, h;
  gr_level_size(lod, aspect, &w, &h);
  return (uint32_t)w * (uint32_t)h * (uint32_t)texel_bytes(format);
}

/* Gives the bytes of the texture levels that evenodd selects, from large
 * to small, rounded up to 8 bytes. */
uint32_t gr_tex_size(int small, int large, int aspect, int format, uint32_t evenodd) {
  uint32_t n = 0;
  int lod;
  if (large < GR_LOD_256 || small > GR_LOD_1 || large > small)
    return 0;
  for (lod = large; lod <= small; lod++)
    if (level_in(lod, evenodd))
      n += level_bytes(lod, aspect, format);
  return (n + 7) & ~(uint32_t)7;
}

/* Gives the offset of the level lod from the start of a texture whose
 * largest level is large. */
static uint32_t level_offset(int lod, int large, int aspect, int format, uint32_t evenodd) {
  uint32_t n = 0;
  int l;
  for (l = large; l < lod; l++)
    if (level_in(l, evenodd))
      n += level_bytes(l, aspect, format);
  return n;
}

/* Gives the memory that a texture needs (all the levels). */
FX_ENTRY FxU32 FX_CALL grTexCalcMemRequired(GrLOD_t lodmin, GrLOD_t lodmax, GrAspectRatio_t aspect,
                                            GrTextureFormat_t fmt) {
  return gr_tex_size(lodmin, lodmax, aspect, fmt, GR_MIPMAPLEVELMASK_BOTH);
}

/* Gives the memory that the levels of info that evenOdd selects need. */
FX_ENTRY FxU32 FX_CALL grTexTextureMemRequired(FxU32 evenOdd, GrTexInfo *info) {
  return gr_tex_size(info->smallLod, info->largeLod, info->aspectRatio, info->format, evenOdd);
}

/* Gives the first address of the texture memory. */
FX_ENTRY FxU32 FX_CALL grTexMinAddress(GrChipID_t tmu) {
  (void)tmu;
  return 0;
}

/* Gives the last address of the texture memory. */
FX_ENTRY FxU32 FX_CALL grTexMaxAddress(GrChipID_t tmu) {
  (void)tmu;
  return (FxU32)(GR_TMEM_SIZE - 8);
}

/* Makes the cache convert again each texture in the bytes [lo, hi). */
static void invalidate(uint32_t lo, uint32_t hi) {
  int i;
  for (i = 0; i < GR_TEX_CACHE; i++) {
    gr_tex *t = &gr.cache[i];
    if (t->used && t->lo < hi && lo < t->hi) {
      t->used = 0;
      if (t == gr.bound || t == gr.mask)
        gr.dirty = 1;
    }
  }
}

/* Copies bytes into the texture memory. */
static void tmem_write(uint32_t addr, const void *src, uint32_t n) {
  if (!gr.tmem || addr >= (uint32_t)GR_TMEM_SIZE)
    return;
  if (n > (uint32_t)GR_TMEM_SIZE - addr)
    n = (uint32_t)GR_TMEM_SIZE - addr;
  memcpy(gr.tmem + addr, src, n);
  invalidate(addr, addr + n);
}

/* Writes the levels of info that evenOdd selects to the memory at
 * startAddress. info->data has all the levels. */
FX_ENTRY void FX_CALL grTexDownloadMipMap(GrChipID_t tmu, FxU32 startAddress, FxU32 evenOdd,
                                          GrTexInfo *info) {
  const uint8_t *src = (const uint8_t *)info->data;
  uint32_t addr = startAddress;
  int lod;
  if (tmu != GR_TMU0 || info->largeLod > info->smallLod)
    return;
  for (lod = info->largeLod; lod <= info->smallLod; lod++) {
    uint32_t n = level_bytes(lod, info->aspectRatio, info->format);
    if (level_in(lod, evenOdd)) {
      tmem_write(addr, src, n);
      addr += n;
    }
    src += n;
  }
}

/* Writes one level. largeLod is the largest level of the texture at
 * startAddress. */
FX_ENTRY void FX_CALL grTexDownloadMipMapLevel(GrChipID_t tmu, FxU32 startAddress, GrLOD_t thisLod,
                                               GrLOD_t largeLod, GrAspectRatio_t aspectRatio,
                                               GrTextureFormat_t format, FxU32 evenOdd,
                                               void *data) {
  int w, h;
  gr_level_size(thisLod, aspectRatio, &w, &h);
  grTexDownloadMipMapLevelPartial(tmu, startAddress, thisLod, largeLod, aspectRatio, format,
                                  evenOdd, data, 0, h - 1);
}

/* Writes the rows start to end of one level. data has the rows from
 * start. */
FX_ENTRY void FX_CALL grTexDownloadMipMapLevelPartial(GrChipID_t tmu, FxU32 startAddress,
                                                      GrLOD_t thisLod, GrLOD_t largeLod,
                                                      GrAspectRatio_t aspectRatio,
                                                      GrTextureFormat_t format, FxU32 evenOdd,
                                                      void *data, int start, int end) {
  int w, h;
  uint32_t row, off;
  if (tmu != GR_TMU0 || thisLod < largeLod || !level_in(thisLod, evenOdd))
    return;
  gr_level_size(thisLod, aspectRatio, &w, &h);
  if (start < 0)
    start = 0;
  if (end >= h)
    end = h - 1;
  if (end < start)
    return;
  row = (uint32_t)w * (uint32_t)texel_bytes(format);
  off = level_offset(thisLod, largeLod, aspectRatio, format, evenOdd);
  tmem_write(startAddress + off + row * (uint32_t)start, data, row * (uint32_t)(end - start + 1));
}

/* Writes a palette or an NCC table. */
FX_ENTRY void FX_CALL grTexDownloadTable(GrChipID_t tmu, GrTexTable_t type, void *data) {
  grTexDownloadTablePartial(tmu, type, data, 0, 255);
}

/* Writes the entries start to end of a palette, or a full NCC table. */
FX_ENTRY void FX_CALL grTexDownloadTablePartial(GrChipID_t tmu, GrTexTable_t type, void *data,
                                                int start, int end) {
  int i;
  if (tmu != GR_TMU0 || !data)
    return;
  if (type == GR_TEXTABLE_PALETTE) {
    const GuTexPalette *p = (const GuTexPalette *)data;
    if (start < 0)
      start = 0;
    if (end > 255)
      end = 255;
    int same = 1;
    for (i = start; i <= end; i++) {
      if (gr.palette[i] != (p->data[i] & 0xFFFFFFUL))
        same = 0;
      gr.palette[i] = p->data[i] & 0xFFFFFFUL;
    }
    if (same)
      return;
    gr.pal_serial++;
  } else if (type == GR_TEXTABLE_NCC0 || type == GR_TEXTABLE_NCC1) {
    if (memcmp(&gr.ncc[type], data, sizeof(GuNccTable)) == 0)
      return;
    memcpy(&gr.ncc[type], data, sizeof(GuNccTable));
    gr.ncc_serial[type]++;
  } else {
    return;
  }
  /* The textures of the cache that use the table are not correct now. */
  for (i = 0; i < GR_TEX_CACHE; i++) {
    gr_tex *t = &gr.cache[i];
    int f = t->format;
    int pal = f == GR_TEXFMT_P_8 || f == GR_TEXFMT_AP_88;
    int ncc = f == GR_TEXFMT_YIQ_422 || f == GR_TEXFMT_AYIQ_8422;
    if (t->used && ((type == GR_TEXTABLE_PALETTE && pal) || (type != GR_TEXTABLE_PALETTE && ncc)))
      if (t == gr.bound)
        gr.dirty = 1;
  }
}

/* Selects the NCC table of the YIQ formats. */
FX_ENTRY void FX_CALL grTexNCCTable(GrChipID_t tmu, GrNCCTable_t table) {
  if (tmu != GR_TMU0)
    return;
  gr.st.ncc_select = table == GR_NCCTABLE_NCC1;
  gr.dirty = 1;
}

/* Selects the texture of a TMU. */
FX_ENTRY void FX_CALL grTexSource(GrChipID_t tmu, FxU32 startAddress, FxU32 evenOdd,
                                  GrTexInfo *info) {
  if (tmu != GR_TMU0)
    return;
  gr.st.tex_valid = 1;
  gr.st.tex_start = startAddress;
  gr.st.tex_evenodd = evenOdd;
  gr.st.tex_small = info->smallLod;
  gr.st.tex_large = info->largeLod;
  gr.st.tex_aspect = info->aspectRatio;
  gr.st.tex_format = info->format;
  gr.dirty = 1;
}

/* Sets the clamp or wrap of the texture coordinates. */
FX_ENTRY void FX_CALL grTexClampMode(GrChipID_t tmu, GrTextureClampMode_t s_clampmode,
                                     GrTextureClampMode_t t_clampmode) {
  if (tmu != GR_TMU0)
    return;
  gr.st.clamp_s = s_clampmode;
  gr.st.clamp_t = t_clampmode;
  gr.dirty = 1;
}

/* Sets the filters. */
FX_ENTRY void FX_CALL grTexFilterMode(GrChipID_t tmu, GrTextureFilterMode_t minfilter_mode,
                                      GrTextureFilterMode_t magfilter_mode) {
  if (tmu != GR_TMU0)
    return;
  gr.st.min_filter = minfilter_mode;
  gr.st.mag_filter = magfilter_mode;
  gr.dirty = 1;
}

/* Sets the LOD bias. */
FX_ENTRY void FX_CALL grTexLodBiasValue(GrChipID_t tmu, float bias) {
  if (tmu != GR_TMU0)
    return;
  gr.st.lod_bias = bias;
  gr.dirty = 1;
}

/* Sets the mipmap mode. lodBlend gives trilinear filtering. */
FX_ENTRY void FX_CALL grTexMipMapMode(GrChipID_t tmu, GrMipMapMode_t mode, FxBool lodBlend) {
  if (tmu != GR_TMU0)
    return;
  gr.st.mipmap = mode;
  gr.st.lod_blend = lodBlend != 0;
  gr.dirty = 1;
}

/* Keeps the detail texture values. softgfx has one TMU and does not use
 * them. */
FX_ENTRY void FX_CALL grTexDetailControl(GrChipID_t tmu, int lod_bias, FxU8 detail_scale,
                                         float detail_max) {
  (void)tmu;
  (void)lod_bias;
  (void)detail_scale;
  (void)detail_max;
}

/* Starts or stops the use of more than one base address. */
FX_ENTRY void FX_CALL grTexMultibase(GrChipID_t tmu, FxBool enable) {
  if (tmu != GR_TMU0)
    return;
  gr.st.multibase = enable != 0;
  gr.dirty = 1;
}

/* Sets the base address of a range of levels. */
FX_ENTRY void FX_CALL grTexMultibaseAddress(GrChipID_t tmu, GrTexBaseRange_t range,
                                            FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info) {
  (void)evenOdd;
  (void)info;
  if (tmu != GR_TMU0 || range > GR_TEXBASE_256)
    return;
  gr.st.mbase[range] = startAddress;
  gr.dirty = 1;
}

/* Sets the texture of the TMU with one of the gu shortcuts. */
FX_ENTRY void FX_CALL grTexCombineFunction(GrChipID_t tmu, GrTextureCombineFnc_t fnc) {
  guTexCombineFunction(tmu, fnc);
}

/* Gives the range (GrTexBaseRange_t) of the base address of a level. */
static int base_range(int lod) {
  return lod >= GR_LOD_32 ? GR_TEXBASE_32_TO_1 : GR_TEXBASE_256 - lod;
}

/* Gives the address of the level lod of the texture of TMU0. */
static uint32_t level_addr(const gr_state *s, int lod) {
  if (s->multibase) {
    int r = base_range(lod);
    int first = r == GR_TEXBASE_32_TO_1 ? GR_LOD_32 : GR_TEXBASE_256 - r;
    if (first < s->tex_large)
      first = s->tex_large;
    return s->mbase[r] + level_offset(lod, first, s->tex_aspect, s->tex_format, s->tex_evenodd);
  }
  return s->tex_start +
         level_offset(lod, s->tex_large, s->tex_aspect, s->tex_format, s->tex_evenodd);
}

/* Gives a color of an NCC table for the texel v (YIQ 4:2:2) as
 * 0x00RRGGBB. */
static uint32_t ncc_color(const GuNccTable *t, unsigned v) {
  int y = t->yRGB[(v >> 4) & 15];
  const FxI16 *i = t->iRGB[(v >> 2) & 3];
  const FxI16 *q = t->qRGB[v & 3];
  int c[3], k;
  for (k = 0; k < 3; k++) {
    c[k] = y + i[k] + q[k];
    c[k] = c[k] < 0 ? 0 : c[k] > 255 ? 255 : c[k];
  }
  return ((uint32_t)c[0] << 16) | ((uint32_t)c[1] << 8) | (uint32_t)c[2];
}

/* Writes a color and an alpha as RGBA bytes. */
static void put(uint8_t *d, uint32_t rgb, unsigned a) {
  d[0] = (uint8_t)(rgb >> 16);
  d[1] = (uint8_t)(rgb >> 8);
  d[2] = (uint8_t)rgb;
  d[3] = (uint8_t)a;
}

/* Expands a field of n bits to 8 bits. */
static unsigned expand(unsigned v, int n) {
  switch (n) {
  case 1:
    return v ? 255 : 0;
  case 2:
    return v * 85;
  case 3:
    return (v << 5) | (v << 2) | (v >> 1);
  case 4:
    return v * 17;
  case 5:
    return (v << 3) | (v >> 2);
  case 6:
    return (v << 2) | (v >> 4);
  default:
    return v;
  }
}

/* Gives the color of a texel of RGB 3:3:2 as 0x00RRGGBB. */
static uint32_t rgb332(unsigned v) {
  return (expand((v >> 5) & 7, 3) << 16) | (expand((v >> 2) & 7, 3) << 8) | expand(v & 3, 2);
}

/* Converts n texels of a format to RGBA bytes. */
static void decode(uint8_t *d, const uint8_t *src, long n, int format) {
  const GuNccTable *ncc = &gr.ncc[gr.st.ncc_select];
  long i;
  for (i = 0; i < n; i++, d += 4) {
    unsigned v, lo;
    if (format < GR_TEXFMT_16BIT) {
      v = src[i];
    } else {
      uint16_t w;
      memcpy(&w, src + 2 * i, 2);
      v = w;
    }
    lo = v & 0xFF;
    switch (format) {
    case GR_TEXFMT_RGB_332:
      put(d, rgb332(v), 255);
      break;
    case GR_TEXFMT_YIQ_422:
      put(d, ncc_color(ncc, v), 255);
      break;
    case GR_TEXFMT_ALPHA_8:
      put(d, v * 0x010101UL, v);
      break;
    case GR_TEXFMT_INTENSITY_8:
      put(d, v * 0x010101UL, 255);
      break;
    case GR_TEXFMT_ALPHA_INTENSITY_44:
      put(d, expand(v & 15, 4) * 0x010101UL, expand(v >> 4, 4));
      break;
    case GR_TEXFMT_P_8:
      put(d, gr.palette[v], 255);
      break;
    case GR_TEXFMT_ARGB_8332:
      put(d, rgb332(lo), v >> 8);
      break;
    case GR_TEXFMT_AYIQ_8422:
      put(d, ncc_color(ncc, lo), v >> 8);
      break;
    case GR_TEXFMT_RGB_565:
      put(d, (expand(v >> 11, 5) << 16) | (expand((v >> 5) & 63, 6) << 8) | expand(v & 31, 5), 255);
      break;
    case GR_TEXFMT_ARGB_1555:
      put(d,
          (expand((v >> 10) & 31, 5) << 16) | (expand((v >> 5) & 31, 5) << 8) | expand(v & 31, 5),
          expand(v >> 15, 1));
      break;
    case GR_TEXFMT_ARGB_4444:
      put(d, (expand((v >> 8) & 15, 4) << 16) | (expand((v >> 4) & 15, 4) << 8) | expand(v & 15, 4),
          expand(v >> 12, 4));
      break;
    case GR_TEXFMT_ALPHA_INTENSITY_88:
      put(d, lo * 0x010101UL, v >> 8);
      break;
    case GR_TEXFMT_AP_88:
      put(d, gr.palette[lo], v >> 8);
      break;
    default:
      put(d, 0xFFFFFFUL, 255);
      break;
    }
  }
}

/* Makes the RGBA level of half the size from src (w x h). */
static void halve(uint8_t *dst, const uint8_t *src, int w, int h) {
  int nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
  int x, y, k;
  for (y = 0; y < nh; y++)
    for (x = 0; x < nw; x++)
      for (k = 0; k < 4; k++) {
        int x0 = x * 2 < w ? x * 2 : w - 1, x1 = x * 2 + 1 < w ? x * 2 + 1 : w - 1;
        int y0 = y * 2 < h ? y * 2 : h - 1, y1 = y * 2 + 1 < h ? y * 2 + 1 : h - 1;
        unsigned s = src[((long)y0 * w + x0) * 4 + k] + src[((long)y0 * w + x1) * 4 + k] +
                     src[((long)y1 * w + x0) * 4 + k] + src[((long)y1 * w + x1) * 4 + k];
        dst[((long)y * nw + x) * 4 + k] = (uint8_t)((s + 2) / 4);
      }
}

/* Gives the serial of the table that a format uses. */
static unsigned long table_serial(int format) {
  if (format == GR_TEXFMT_P_8 || format == GR_TEXFMT_AP_88)
    return gr.pal_serial;
  if (format == GR_TEXFMT_YIQ_422 || format == GR_TEXFMT_AYIQ_8422)
    return gr.ncc_serial[gr.st.ncc_select] * 2 + (unsigned long)gr.st.ncc_select;
  return 0;
}

/* Gives the cache entry of the texture of TMU0 (or of its chroma-key
 * mask), and converts the texture when necessary. Gives NULL when there
 * is not sufficient memory. */
static gr_tex *find(int chroma) {
  const gr_state *s = &gr.st;
  unsigned long serial = table_serial(s->tex_format);
  gr_tex *t, *victim = NULL;
  int i, lod, level, w, h;
  uint8_t *rgba, *prev = NULL;
  uint32_t lo = 0xFFFFFFFFUL, hi = 0;
  for (i = 0; i < GR_TEX_CACHE; i++) {
    t = &gr.cache[i];
    if (t->used && t->start == s->tex_start && t->evenodd == s->tex_evenodd &&
        t->small == s->tex_small && t->large == s->tex_large && t->aspect == s->tex_aspect &&
        t->format == s->tex_format && t->multibase == s->multibase &&
        (!s->multibase || memcmp(t->mbase, s->mbase, sizeof(t->mbase)) == 0) &&
        t->table_serial == serial && t->chroma == chroma &&
        (!chroma || t->chroma_key == s->chroma)) {
      t->lru = ++gr.lru;
      return t;
    }
    if (!victim || !t->used || (victim->used && t->lru < victim->lru))
      victim = &gr.cache[i];
  }
  t = victim;
  if (!t->name)
    glGenTextures(1, &t->name);
  gr_level_size(s->tex_large, s->tex_aspect, &w, &h);
  rgba = (uint8_t *)malloc((size_t)w * (size_t)h * 4);
  if (!rgba)
    return NULL;
  glBindTexture(GL_TEXTURE_2D, t->name);
  /* The levels of Glide, then smaller levels down to 1 x 1 so that the
   * mipmap of softgl is complete. */
  for (lod = s->tex_large, level = 0;; lod++, level++) {
    gr_level_size(lod <= GR_LOD_1 ? lod : GR_LOD_1, s->tex_aspect, &w, &h);
    if (lod > GR_LOD_1) {
      /* Smaller than 1 x 1 on the long side: stop. */
      break;
    }
    if (lod <= s->tex_small && level_in(lod, s->tex_evenodd)) {
      uint32_t addr = level_addr(s, lod);
      uint32_t n = level_bytes(lod, s->tex_aspect, s->tex_format);
      if (addr < (uint32_t)GR_TMEM_SIZE && n <= (uint32_t)GR_TMEM_SIZE - addr) {
        decode(rgba, gr.tmem + addr, (long)w * h, s->tex_format);
        if (addr < lo)
          lo = addr;
        if (addr + n > hi)
          hi = addr + n;
      } else {
        memset(rgba, 255, (size_t)w * h * 4);
      }
    } else if (prev) {
      int pw, ph;
      gr_level_size(lod - 1, s->tex_aspect, &pw, &ph);
      halve(rgba, prev, pw, ph);
    } else {
      memset(rgba, 255, (size_t)w * h * 4);
    }
    /* prev keeps the texels of this level for the next level. */
    if (!prev)
      prev = (uint8_t *)malloc((size_t)w * (size_t)h * 4);
    if (prev)
      memcpy(prev, rgba, (size_t)w * h * 4);
    if (chroma) {
      /* The mask: white, with the alpha 0 for the keyed texels. */
      long k;
      for (k = 0; k < (long)w * h; k++) {
        uint32_t c =
            ((uint32_t)rgba[k * 4] << 16) | ((uint32_t)rgba[k * 4 + 1] << 8) | rgba[k * 4 + 2];
        rgba[k * 4 + 3] = c == s->chroma ? 0 : 255;
        rgba[k * 4] = rgba[k * 4 + 1] = rgba[k * 4 + 2] = 255;
      }
    }
    glTexImage2D(GL_TEXTURE_2D, level, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  }
  free(prev);
  free(rgba);
  t->used = 1;
  t->lru = ++gr.lru;
  t->start = s->tex_start;
  t->evenodd = s->tex_evenodd;
  t->small = s->tex_small;
  t->large = s->tex_large;
  t->aspect = s->tex_aspect;
  t->format = s->tex_format;
  t->multibase = s->multibase;
  memcpy(t->mbase, s->mbase, sizeof(t->mbase));
  t->table_serial = serial;
  t->chroma = chroma;
  t->chroma_key = s->chroma;
  t->lo = lo <= hi ? lo : 0;
  t->hi = hi;
  t->min = t->mag = t->ws = t->wt = -1;
  return t;
}

/* Sets the filters and the wrap of the bound texture t. */
static void set_params(gr_tex *t, int nearest_only) {
  const gr_state *s = &gr.st;
  int mag = s->mag_filter == GR_TEXTUREFILTER_BILINEAR && !nearest_only ? GL_LINEAR : GL_NEAREST;
  int lin = s->min_filter == GR_TEXTUREFILTER_BILINEAR && !nearest_only;
  int min;
  int ws = s->clamp_s == GR_TEXTURECLAMP_CLAMP ? GL_CLAMP_TO_EDGE : GL_REPEAT;
  int wt = s->clamp_t == GR_TEXTURECLAMP_CLAMP ? GL_CLAMP_TO_EDGE : GL_REPEAT;
  if (s->mipmap == GR_MIPMAP_DISABLE)
    min = lin ? GL_LINEAR : GL_NEAREST;
  else if (s->lod_blend)
    min = lin ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
  else
    min = lin ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST;
  if (t->min != min)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
  if (t->mag != mag)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag);
  if (t->ws != ws)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, ws);
  if (t->wt != wt)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wt);
  t->min = min;
  t->mag = mag;
  t->ws = ws;
  t->wt = wt;
}

/* Binds the softgl texture of TMU0 and the chroma-key mask, and sets
 * gr.smax and gr.tmax. Gives 1 when TMU0 has a texture. */
int gr_bind_textures(void) {
  const gr_state *s = &gr.st;
  int i;
  gr.bound = gr.mask = NULL;
  gr.smax = gr.tmax = 256.0f;
  if (s->tex_valid && s->tex_large >= GR_LOD_256 && s->tex_small <= GR_LOD_1 &&
      s->tex_large <= s->tex_small && s->tex_aspect >= GR_ASPECT_8x1 &&
      s->tex_aspect <= GR_ASPECT_1x8) {
    int a = s->tex_aspect - GR_ASPECT_1x1;
    if (a < 0)
      gr.tmax = (float)(256 >> -a);
    else if (a > 0)
      gr.smax = (float)(256 >> a);
    gr.bound = find(0);
    if (s->chroma_mode && s->cc[3] == GR_COMBINE_OTHER_TEXTURE)
      gr.mask = find(1);
  }
  for (i = 0; i < 2; i++) {
    gr_tex *t = i == 0 ? gr.bound : gr.mask;
    glActiveTextureARB((GLenum)(GL_TEXTURE0_ARB + i));
    glEnable(GL_TEXTURE_2D);
    if (t) {
      glBindTexture(GL_TEXTURE_2D, t->name);
      set_params(t, i == 1);
    } else {
      glBindTexture(GL_TEXTURE_2D, gr.white);
    }
  }
  glActiveTextureARB(GL_TEXTURE0_ARB);
  return gr.bound != NULL;
}

/* Deletes all the softgl textures. */
void gr_tex_reset(void) {
  int i;
  for (i = 0; i < GR_TEX_CACHE; i++) {
    if (gr.cache[i].name && gr.gl)
      glDeleteTextures(1, &gr.cache[i].name);
    memset(&gr.cache[i], 0, sizeof(gr.cache[i]));
  }
  gr.bound = gr.mask = NULL;
}
