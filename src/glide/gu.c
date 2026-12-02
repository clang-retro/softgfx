/* gu.c - the gu utility functions of Glide 2.x: the combine shortcuts,
 * the fog tables, the 3DF texture files, the gu texture memory manager
 * and the clipped drawing functions.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "glide_int.h"

/* Draws a triangle. The clip window of the device clips it. */
FX_ENTRY void FX_CALL guDrawTriangleWithClip(const GrVertex *a, const GrVertex *b,
                                             const GrVertex *c) {
  grDrawTriangle(a, b, c);
}

/* Draws a triangle. The clip window of the device clips it. */
FX_ENTRY void FX_CALL guAADrawTriangleWithClip(const GrVertex *a, const GrVertex *b,
                                               const GrVertex *c) {
  grDrawTriangle(a, b, c);
}

/* Draws a polygon. The clip window of the device clips it. */
FX_ENTRY void FX_CALL guDrawPolygonVertexListWithClip(int nverts, const GrVertex vlist[]) {
  grDrawPolygonVertexList(nverts, vlist);
}

/* Sets the alpha combine unit for a source of the alpha. */
FX_ENTRY void FX_CALL guAlphaSource(GrAlphaSource_t mode) {
  switch (mode) {
  case GR_ALPHASOURCE_CC_ALPHA:
    grAlphaCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, GR_COMBINE_LOCAL_CONSTANT,
                   GR_COMBINE_OTHER_NONE, FXFALSE);
    break;
  case GR_ALPHASOURCE_ITERATED_ALPHA:
    grAlphaCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, GR_COMBINE_LOCAL_ITERATED,
                   GR_COMBINE_OTHER_NONE, FXFALSE);
    break;
  case GR_ALPHASOURCE_TEXTURE_ALPHA:
    grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_NONE,
                   GR_COMBINE_OTHER_TEXTURE, FXFALSE);
    break;
  case GR_ALPHASOURCE_TEXTURE_ALPHA_TIMES_ITERATED_ALPHA:
    grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL,
                   GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
    break;
  default:
    break;
  }
}

/* Sets the color combine unit for a common function. */
FX_ENTRY void FX_CALL guColorCombineFunction(GrColorCombineFnc_t fnc) {
  /* function, factor, local, other, invert */
  static const signed char t[17][5] = {
      {GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_NONE, GR_COMBINE_LOCAL_NONE,
       GR_COMBINE_OTHER_NONE, 0},
      {GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, GR_COMBINE_LOCAL_CONSTANT,
       GR_COMBINE_OTHER_NONE, 0},
      {GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, GR_COMBINE_LOCAL_ITERATED,
       GR_COMBINE_OTHER_NONE, 0},
      {GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, GR_COMBINE_LOCAL_ITERATED,
       GR_COMBINE_OTHER_NONE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_NONE,
       GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_CONSTANT,
       GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED,
       GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED,
       GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA, GR_COMBINE_FACTOR_LOCAL,
       GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL_ALPHA, GR_COMBINE_LOCAL_NONE,
       GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_LOCAL_ALPHA,
       GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED,
       GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL, GR_COMBINE_FACTOR_ONE,
       GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL, GR_COMBINE_FACTOR_TEXTURE_ALPHA,
       GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA, GR_COMBINE_FACTOR_LOCAL,
       GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_LOCAL_ALPHA,
       GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, 0},
      {GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_NONE, GR_COMBINE_LOCAL_NONE,
       GR_COMBINE_OTHER_NONE, 1},
  };
  if (fnc < 0 || fnc > GR_COLORCOMBINE_ONE)
    return;
  grColorCombine(t[fnc][0], t[fnc][1], t[fnc][2], t[fnc][3], t[fnc][4]);
}

/* Sets the texture combine unit of a TMU for a common function. */
FX_ENTRY void FX_CALL guTexCombineFunction(GrChipID_t tmu, GrTextureCombineFnc_t fnc) {
  /* function, factor; the alpha part is the same. */
  static const signed char t[11][3] = {
      {GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_NONE, 0},
      {GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_ONE, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, 0},
      {GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL, GR_COMBINE_FACTOR_ONE, 0},
      {GR_COMBINE_FUNCTION_BLEND, GR_COMBINE_FACTOR_ONE_MINUS_DETAIL_FACTOR, 0},
      {GR_COMBINE_FUNCTION_BLEND, GR_COMBINE_FACTOR_DETAIL_FACTOR, 0},
      {GR_COMBINE_FUNCTION_BLEND, GR_COMBINE_FACTOR_ONE_MINUS_LOD_FRACTION, 0},
      {GR_COMBINE_FUNCTION_BLEND, GR_COMBINE_FACTOR_LOD_FRACTION, 0},
      {GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_NONE, 1},
  };
  if (fnc < 0 || fnc > GR_TEXTURECOMBINE_ONE)
    return;
  grTexCombine(tmu, t[fnc][0], t[fnc][1], t[fnc][0], t[fnc][1], t[fnc][2], t[fnc][2]);
}

/* Gives the w of the entry i of a fog table: 4 bits of exponent and 2
 * bits of mantissa. */
FX_ENTRY float FX_CALL guFogTableIndexToW(int i) {
  return (float)(ldexp(1.0, 3 + (i >> 2)) / (double)(8 - (i & 3)));
}

/* Fills a fog table with 1 - e^(-density * w). */
FX_ENTRY void FX_CALL guFogGenerateExp(GrFog_t fogtable[GR_FOG_TABLE_SIZE], float density) {
  int i;
  for (i = 0; i < GR_FOG_TABLE_SIZE; i++) {
    double f = 1.0 - exp(-(double)density * guFogTableIndexToW(i));
    fogtable[i] = (GrFog_t)(f * 255.0 + 0.5);
  }
}

/* Fills a fog table with 1 - e^(-(density * w)^2). */
FX_ENTRY void FX_CALL guFogGenerateExp2(GrFog_t fogtable[GR_FOG_TABLE_SIZE], float density) {
  int i;
  for (i = 0; i < GR_FOG_TABLE_SIZE; i++) {
    double d = (double)density * guFogTableIndexToW(i);
    double f = 1.0 - exp(-d * d);
    fogtable[i] = (GrFog_t)(f * 255.0 + 0.5);
  }
}

/* Fills a fog table with a linear fog from nearZ to farZ. */
FX_ENTRY void FX_CALL guFogGenerateLinear(GrFog_t fogtable[GR_FOG_TABLE_SIZE], float nearZ,
                                          float farZ) {
  int i;
  for (i = 0; i < GR_FOG_TABLE_SIZE; i++) {
    double w = guFogTableIndexToW(i), f;
    f = farZ > nearZ ? (w - nearZ) / (farZ - nearZ) : (w >= farZ ? 1.0 : 0.0);
    if (f < 0.0)
      f = 0.0;
    if (f > 1.0)
      f = 1.0;
    fogtable[i] = (GrFog_t)(f * 255.0 + 0.5);
  }
}

/* Swaps the two 16-bit halves of value. */
FX_ENTRY FxU32 FX_CALL guEndianSwapWords(FxU32 value) {
  return (value << 16) | (value >> 16);
}

/* Swaps the two bytes of value. */
FX_ENTRY FxU16 FX_CALL guEndianSwapBytes(FxU16 value) {
  return (FxU16)((value << 8) | (value >> 8));
}

/* ------------------------------------------------------------------ */
/* 3DF texture files                                                   */
/* ------------------------------------------------------------------ */

/* The names of the formats in a 3DF header. */
static const struct {
  const char *name;
  int format;
} fmt_names[] = {
    {"rgb332", GR_TEXFMT_RGB_332},
    {"yiq", GR_TEXFMT_YIQ_422},
    {"a8", GR_TEXFMT_ALPHA_8},
    {"i8", GR_TEXFMT_INTENSITY_8},
    {"ai44", GR_TEXFMT_ALPHA_INTENSITY_44},
    {"p8", GR_TEXFMT_P_8},
    {"argb8332", GR_TEXFMT_ARGB_8332},
    {"ayiq8422", GR_TEXFMT_AYIQ_8422},
    {"rgb565", GR_TEXFMT_RGB_565},
    {"argb1555", GR_TEXFMT_ARGB_1555},
    {"argb4444", GR_TEXFMT_ARGB_4444},
    {"ai88", GR_TEXFMT_ALPHA_INTENSITY_88},
    {"ap88", GR_TEXFMT_AP_88},
};

/* Reads a line of at most n - 1 characters (without the line feed).
 * Gives 0 at the end of the file. */
static int read_line(FILE *f, char *buf, int n) {
  int c, i = 0;
  while ((c = getc(f)) != EOF && c != '\n')
    if (i < n - 1)
      buf[i++] = (char)c;
  buf[i] = 0;
  if (i > 0 && buf[i - 1] == '\r')
    buf[--i] = 0;
  return c != EOF || i > 0;
}

/* Gives the GrLOD_t of a size (1 to 256), or -1. */
static int lod_of(long size) {
  int lod;
  for (lod = GR_LOD_256; lod <= GR_LOD_1; lod++)
    if ((256L >> lod) == size)
      return lod;
  return -1;
}

/* Gives the GrAspectRatio_t of a width and a height ratio, or -1. */
static int aspect_of(long w, long h) {
  static const short r[7][2] = {{8, 1}, {4, 1}, {2, 1}, {1, 1}, {1, 2}, {1, 4}, {1, 8}};
  int i;
  for (i = 0; i < 7; i++)
    if (r[i][0] == w && r[i][1] == h)
      return i;
  return -1;
}

/* Reads the header of a 3DF file from f. Gives 1 on success. */
static int read_header(FILE *f, Gu3dfInfo *info) {
  char line[128];
  long a, b;
  int i, large, small, aspect, format = -1, w, h;
  if (!read_line(f, line, sizeof(line)) || strncmp(line, "3df v", 5) != 0)
    return 0;
  if (!read_line(f, line, sizeof(line)))
    return 0;
  for (i = 0; i < (int)(sizeof(fmt_names) / sizeof(fmt_names[0])); i++)
    if (strcmp(line, fmt_names[i].name) == 0)
      format = fmt_names[i].format;
  if (format < 0)
    return 0;
  if (!read_line(f, line, sizeof(line)) || sscanf(line, "lod range: %ld %ld", &a, &b) != 2)
    return 0;
  small = lod_of(a);
  large = lod_of(b);
  if (!read_line(f, line, sizeof(line)) || sscanf(line, "aspect ratio: %ld %ld", &a, &b) != 2)
    return 0;
  aspect = aspect_of(a, b);
  if (small < 0 || large < 0 || aspect < 0 || large > small)
    return 0;
  gr_level_size(large, aspect, &w, &h);
  info->header.width = (FxU32)w;
  info->header.height = (FxU32)h;
  info->header.small_lod = small;
  info->header.large_lod = large;
  info->header.aspect_ratio = aspect;
  info->header.format = format;
  info->mem_required = grTexCalcMemRequired(small, large, aspect, format);
  return 1;
}

/* Fills the header and mem_required of info from a 3DF file. */
FX_ENTRY FxBool FX_CALL gu3dfGetInfo(const char *filename, Gu3dfInfo *info) {
  FILE *f = fopen(filename, "rb");
  int ok;
  if (!f)
    return FXFALSE;
  ok = read_header(f, info);
  fclose(f);
  return ok ? FXTRUE : FXFALSE;
}

/* Reads a big-endian 16-bit value. Gives -1 at the end of the file. */
static long read_be16(FILE *f) {
  int hi = getc(f), lo;
  if (hi == EOF)
    return -1;
  lo = getc(f);
  if (lo == EOF)
    return -1;
  return ((long)hi << 8) | lo;
}

/* Makes the packed form of an NCC table from yRGB, iRGB and qRGB. */
static void pack_ncc(GuNccTable *t) {
  int i;
  for (i = 0; i < 4; i++)
    t->packed_data[i] = (FxU32)t->yRGB[i * 4] | ((FxU32)t->yRGB[i * 4 + 1] << 8) |
                        ((FxU32)t->yRGB[i * 4 + 2] << 16) | ((FxU32)t->yRGB[i * 4 + 3] << 24);
  for (i = 0; i < 4; i++) {
    t->packed_data[4 + i] = (((FxU32)t->iRGB[i][0] & 0x1FF) << 18) |
                            (((FxU32)t->iRGB[i][1] & 0x1FF) << 9) | ((FxU32)t->iRGB[i][2] & 0x1FF);
    t->packed_data[8 + i] = (((FxU32)t->qRGB[i][0] & 0x1FF) << 18) |
                            (((FxU32)t->qRGB[i][1] & 0x1FF) << 9) | ((FxU32)t->qRGB[i][2] & 0x1FF);
  }
}

/* Reads a 3DF file into info: the table (palette or NCC table) and the
 * texels in info->data (mem_required bytes). The 16-bit values of the
 * file are big-endian; info->data gets the byte order of the machine. */
FX_ENTRY FxBool FX_CALL gu3dfLoad(const char *filename, Gu3dfInfo *info) {
  FILE *f = fopen(filename, "rb");
  int fmt, i, j, lod;
  long n, k, v;
  uint8_t *d;
  if (!f)
    return FXFALSE;
  if (!read_header(f, info) || !info->data)
    goto fail;
  fmt = info->header.format;
  if (fmt == GR_TEXFMT_YIQ_422 || fmt == GR_TEXFMT_AYIQ_8422) {
    GuNccTable *t = &info->table.nccTable;
    for (i = 0; i < 16; i++) {
      if ((v = read_be16(f)) < 0)
        goto fail;
      t->yRGB[i] = (FxU8)v;
    }
    for (i = 0; i < 4; i++)
      for (j = 0; j < 3; j++) {
        if ((v = read_be16(f)) < 0)
          goto fail;
        t->iRGB[i][j] = (FxI16)(v >= 0x8000 ? v - 0x10000 : v);
      }
    for (i = 0; i < 4; i++)
      for (j = 0; j < 3; j++) {
        if ((v = read_be16(f)) < 0)
          goto fail;
        t->qRGB[i][j] = (FxI16)(v >= 0x8000 ? v - 0x10000 : v);
      }
    pack_ncc(t);
  } else if (fmt == GR_TEXFMT_P_8 || fmt == GR_TEXFMT_AP_88) {
    for (i = 0; i < 256; i++) {
      long hi = read_be16(f), lo = read_be16(f);
      if (hi < 0 || lo < 0)
        goto fail;
      info->table.palette.data[i] = (FxU32)((hi << 16) | lo);
    }
  }
  /* The texels of all the levels. */
  n = 0;
  for (lod = info->header.large_lod; lod <= info->header.small_lod; lod++) {
    int w, h;
    gr_level_size(lod, info->header.aspect_ratio, &w, &h);
    n += (long)w * h;
  }
  d = (uint8_t *)info->data;
  for (k = 0; k < n; k++) {
    if (fmt >= GR_TEXFMT_16BIT) {
      uint16_t w16;
      if ((v = read_be16(f)) < 0)
        goto fail;
      w16 = (uint16_t)v;
      memcpy(d + k * 2, &w16, 2);
    } else {
      int c = getc(f);
      if (c == EOF)
        goto fail;
      d[k] = (uint8_t)c;
    }
  }
  fclose(f);
  return FXTRUE;
fail:
  fclose(f);
  return FXFALSE;
}

/* ------------------------------------------------------------------ */
/* The gu texture memory manager                                        */
/* ------------------------------------------------------------------ */

#define GU_MAX_MIPMAPS 256

static GrMipMapInfo gu_mm[GU_MAX_MIPMAPS];
static int gu_count;
static FxU32 gu_next;
static GrMipMapId_t gu_current = GR_NULL_MIPMAP_HANDLE;

/* Allocates texture memory for a texture and gives its id, or
 * GR_NULL_MIPMAP_HANDLE when the memory is full. */
FX_ENTRY GrMipMapId_t FX_CALL
guTexAllocateMemory(GrChipID_t tmu, FxU8 odd_even_mask, int width, int height,
                    GrTextureFormat_t fmt, GrMipMapMode_t mm_mode, GrLOD_t smallest_lod,
                    GrLOD_t largest_lod, GrAspectRatio_t aspect, GrTextureClampMode_t s_clamp_mode,
                    GrTextureClampMode_t t_clamp_mode, GrTextureFilterMode_t minfilter_mode,
                    GrTextureFilterMode_t magfilter_mode, float lod_bias, FxBool trilinear) {
  GrMipMapInfo *m;
  FxU32 size;
  if (tmu != GR_TMU0 || gu_count >= GU_MAX_MIPMAPS)
    return GR_NULL_MIPMAP_HANDLE;
  if (mm_mode == GR_MIPMAP_DISABLE)
    smallest_lod = largest_lod;
  size = gr_tex_size(smallest_lod, largest_lod, aspect, fmt, odd_even_mask);
  if (!size || gu_next + size > grTexMaxAddress(tmu))
    return GR_NULL_MIPMAP_HANDLE;
  m = &gu_mm[gu_count];
  memset(m, 0, sizeof(*m));
  m->valid = FXTRUE;
  m->width = width;
  m->height = height;
  m->aspect_ratio = aspect;
  m->format = fmt;
  m->mipmap_mode = mm_mode;
  m->magfilter_mode = magfilter_mode;
  m->minfilter_mode = minfilter_mode;
  m->s_clamp_mode = s_clamp_mode;
  m->t_clamp_mode = t_clamp_mode;
  m->lod_bias = (FxU32)(int)(lod_bias * 4.0f);
  m->lod_min = smallest_lod;
  m->lod_max = largest_lod;
  m->tmu = tmu;
  m->odd_even_mask = odd_even_mask;
  m->tmu_base_address = gu_next;
  m->trilinear = trilinear;
  gu_next += size;
  return (GrMipMapId_t)gu_count++;
}

/* Changes the attributes of a texture of the manager. The memory of the
 * texture must be sufficient. */
FX_ENTRY FxBool FX_CALL guTexChangeAttributes(
    GrMipMapId_t mmid, int width, int height, GrTextureFormat_t fmt, GrMipMapMode_t mm_mode,
    GrLOD_t smallest_lod, GrLOD_t largest_lod, GrAspectRatio_t aspect,
    GrTextureClampMode_t s_clamp_mode, GrTextureClampMode_t t_clamp_mode,
    GrTextureFilterMode_t minFilterMode, GrTextureFilterMode_t magFilterMode) {
  GrMipMapInfo *m = guTexGetMipMapInfo(mmid);
  if (!m)
    return FXFALSE;
  if (width != -1)
    m->width = width;
  if (height != -1)
    m->height = height;
  if (fmt != -1)
    m->format = fmt;
  if (mm_mode != -1)
    m->mipmap_mode = mm_mode;
  if (smallest_lod != -1)
    m->lod_min = smallest_lod;
  if (largest_lod != -1)
    m->lod_max = largest_lod;
  if (aspect != -1)
    m->aspect_ratio = aspect;
  if (s_clamp_mode != -1)
    m->s_clamp_mode = s_clamp_mode;
  if (t_clamp_mode != -1)
    m->t_clamp_mode = t_clamp_mode;
  if (minFilterMode != -1)
    m->minfilter_mode = minFilterMode;
  if (magFilterMode != -1)
    m->magfilter_mode = magFilterMode;
  return FXTRUE;
}

/* Gives the texture info of a texture of the manager. */
static void mm_texinfo(const GrMipMapInfo *m, GrTexInfo *ti, void *data) {
  ti->smallLod = m->mipmap_mode == GR_MIPMAP_DISABLE ? m->lod_max : m->lod_min;
  ti->largeLod = m->lod_max;
  ti->aspectRatio = m->aspect_ratio;
  ti->format = m->format;
  ti->data = data;
}

/* Downloads all the levels of a texture of the manager. table is the
 * NCC table of a YIQ texture, or NULL. */
FX_ENTRY void FX_CALL guTexDownloadMipMap(GrMipMapId_t mmid, const void *src,
                                          const GuNccTable *table) {
  GrMipMapInfo *m = guTexGetMipMapInfo(mmid);
  GrTexInfo ti;
  if (!m)
    return;
  m->data = (void *)src;
  if (table)
    m->ncc_table = *table;
  mm_texinfo(m, &ti, (void *)src);
  grTexDownloadMipMap(m->tmu, m->tmu_base_address, m->odd_even_mask, &ti);
}

/* Downloads one level of a texture of the manager. *src moves to the
 * next level. */
FX_ENTRY void FX_CALL guTexDownloadMipMapLevel(GrMipMapId_t mmid, GrLOD_t lod, const void **src) {
  GrMipMapInfo *m = guTexGetMipMapInfo(mmid);
  int w, h;
  if (!m || !src)
    return;
  grTexDownloadMipMapLevel(m->tmu, m->tmu_base_address, lod, m->lod_max, m->aspect_ratio, m->format,
                           m->odd_even_mask, (void *)*src);
  gr_level_size(lod, m->aspect_ratio, &w, &h);
  *src = (const uint8_t *)*src + (long)w * h * (m->format >= GR_TEXFMT_16BIT ? 2 : 1);
}

/* Gives the id of the texture that guTexSource selected last. */
FX_ENTRY GrMipMapId_t FX_CALL guTexGetCurrentMipMap(GrChipID_t tmu) {
  (void)tmu;
  return gu_current;
}

/* Gives the info of a texture of the manager, or NULL. */
FX_ENTRY GrMipMapInfo *FX_CALL guTexGetMipMapInfo(GrMipMapId_t mmid) {
  if (mmid >= (GrMipMapId_t)gu_count)
    return NULL;
  return &gu_mm[mmid];
}

/* Gives the free texture memory of the manager. */
FX_ENTRY FxU32 FX_CALL guTexMemQueryAvail(GrChipID_t tmu) {
  return grTexMaxAddress(tmu) - gu_next;
}

/* Frees all the textures of the manager. */
FX_ENTRY void FX_CALL guTexMemReset(void) {
  gu_count = 0;
  gu_next = 0;
  gu_current = GR_NULL_MIPMAP_HANDLE;
}

/* Selects a texture of the manager, with its filters, clamp modes, mipmap
 * mode and NCC table. */
FX_ENTRY void FX_CALL guTexSource(GrMipMapId_t mmid) {
  GrMipMapInfo *m = guTexGetMipMapInfo(mmid);
  GrTexInfo ti;
  if (!m)
    return;
  gu_current = mmid;
  mm_texinfo(m, &ti, m->data);
  grTexSource(m->tmu, m->tmu_base_address, m->odd_even_mask, &ti);
  grTexFilterMode(m->tmu, m->minfilter_mode, m->magfilter_mode);
  grTexClampMode(m->tmu, m->s_clamp_mode, m->t_clamp_mode);
  grTexMipMapMode(m->tmu, m->mipmap_mode, m->trilinear);
  grTexLodBiasValue(m->tmu, (float)(FxI32)m->lod_bias / 4.0f);
  if (m->format == GR_TEXFMT_YIQ_422 || m->format == GR_TEXFMT_AYIQ_8422) {
    grTexDownloadTable(m->tmu, GR_TEXTABLE_NCC0, &m->ncc_table);
    grTexNCCTable(m->tmu, GR_NCCTABLE_NCC0);
  }
}
