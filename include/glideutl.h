/* glideutl.h - the gu utility functions of Glide 2.x, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Glide 2.x reference. glide.h
 * includes this file. It has the 3DF texture files, the fog tables, the
 * combine shortcuts, the clipped drawing functions and the texture
 * memory manager of gu.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __GLIDEUTL_H__
#define __GLIDEUTL_H__

#include "glide.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The header of a 3DF texture file. width and height are the size of
 * the largest level. small_lod and large_lod are GrLOD_t values. */
typedef struct {
  FxU32 width, height;
  int small_lod, large_lod;
  GrAspectRatio_t aspect_ratio;
  GrTextureFormat_t format;
} Gu3dfHeader;

/* A 3DF texture file: gu3dfGetInfo fills header and mem_required. The
 * program then sets data to mem_required bytes and calls gu3dfLoad. */
typedef struct {
  Gu3dfHeader header;
  GuTexTable table;
  void *data;
  FxU32 mem_required;
} Gu3dfInfo;

/* A texture of the gu texture memory manager. */
typedef struct {
  int sst;
  FxBool valid;
  int width, height;
  GrAspectRatio_t aspect_ratio;
  void *data;
  GrTextureFormat_t format;
  GrMipMapMode_t mipmap_mode;
  GrTextureFilterMode_t magfilter_mode;
  GrTextureFilterMode_t minfilter_mode;
  GrTextureClampMode_t s_clamp_mode;
  GrTextureClampMode_t t_clamp_mode;
  FxU32 tLOD;
  FxU32 tTextureMode;
  FxU32 lod_bias;
  GrLOD_t lod_min, lod_max;
  int tmu;
  FxU32 odd_even_mask;
  FxU32 tmu_base_address;
  FxBool trilinear;
  GuNccTable ncc_table;
} GrMipMapInfo;

/* Drawing with clipping to the clip window. */
FX_ENTRY void FX_CALL guAADrawTriangleWithClip(const GrVertex *a, const GrVertex *b,
                                               const GrVertex *c);
FX_ENTRY void FX_CALL guDrawTriangleWithClip(const GrVertex *a, const GrVertex *b,
                                             const GrVertex *c);
FX_ENTRY void FX_CALL guDrawPolygonVertexListWithClip(int nverts, const GrVertex vlist[]);

/* Shortcuts for grAlphaCombine, grColorCombine and grTexCombine. */
FX_ENTRY void FX_CALL guAlphaSource(GrAlphaSource_t mode);
FX_ENTRY void FX_CALL guColorCombineFunction(GrColorCombineFnc_t fnc);
FX_ENTRY void FX_CALL guTexCombineFunction(GrChipID_t tmu, GrTextureCombineFnc_t fnc);

/* The gu texture memory manager. */
FX_ENTRY GrMipMapId_t FX_CALL guTexAllocateMemory(
    GrChipID_t tmu, FxU8 odd_even_mask, int width, int height, GrTextureFormat_t fmt,
    GrMipMapMode_t mm_mode, GrLOD_t smallest_lod, GrLOD_t largest_lod, GrAspectRatio_t aspect,
    GrTextureClampMode_t s_clamp_mode, GrTextureClampMode_t t_clamp_mode,
    GrTextureFilterMode_t minfilter_mode, GrTextureFilterMode_t magfilter_mode, float lod_bias,
    FxBool trilinear);
FX_ENTRY FxBool FX_CALL guTexChangeAttributes(GrMipMapId_t mmid, int width, int height,
                                              GrTextureFormat_t fmt, GrMipMapMode_t mm_mode,
                                              GrLOD_t smallest_lod, GrLOD_t largest_lod,
                                              GrAspectRatio_t aspect,
                                              GrTextureClampMode_t s_clamp_mode,
                                              GrTextureClampMode_t t_clamp_mode,
                                              GrTextureFilterMode_t minFilterMode,
                                              GrTextureFilterMode_t magFilterMode);
FX_ENTRY void FX_CALL guTexDownloadMipMap(GrMipMapId_t mmid, const void *src,
                                          const GuNccTable *table);
FX_ENTRY void FX_CALL guTexDownloadMipMapLevel(GrMipMapId_t mmid, GrLOD_t lod, const void **src);
FX_ENTRY GrMipMapId_t FX_CALL guTexGetCurrentMipMap(GrChipID_t tmu);
FX_ENTRY GrMipMapInfo *FX_CALL guTexGetMipMapInfo(GrMipMapId_t mmid);
FX_ENTRY FxU32 FX_CALL guTexMemQueryAvail(GrChipID_t tmu);
FX_ENTRY void FX_CALL guTexMemReset(void);
FX_ENTRY void FX_CALL guTexSource(GrMipMapId_t mmid);

/* 3DF texture files. */
FX_ENTRY FxBool FX_CALL gu3dfGetInfo(const char *filename, Gu3dfInfo *info);
FX_ENTRY FxBool FX_CALL gu3dfLoad(const char *filename, Gu3dfInfo *info);

/* Fog tables. */
FX_ENTRY float FX_CALL guFogTableIndexToW(int i);
FX_ENTRY void FX_CALL guFogGenerateExp(GrFog_t fogtable[GR_FOG_TABLE_SIZE], float density);
FX_ENTRY void FX_CALL guFogGenerateExp2(GrFog_t fogtable[GR_FOG_TABLE_SIZE], float density);
FX_ENTRY void FX_CALL guFogGenerateLinear(GrFog_t fogtable[GR_FOG_TABLE_SIZE], float nearZ,
                                          float farZ);

/* Byte order. */
FX_ENTRY FxU32 FX_CALL guEndianSwapWords(FxU32 value);
FX_ENTRY FxU16 FX_CALL guEndianSwapBytes(FxU16 value);

#ifdef __cplusplus
}
#endif

#endif
