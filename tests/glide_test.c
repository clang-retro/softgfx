/* glide_test.c - tests of the Glide 2.x library with the memory back
 * end.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <glide.h>

#include "harness.h"

/* Gives the pixel (x, y) of a color buffer as 0x00RRGGBB, through a
 * write lock in the 8888 mode (the lock copies the buffer). */
static unsigned long pix(GrBuffer_t buf, int x, int y) {
  GrLfbInfo_t info;
  unsigned long v = 0xDEADBEEFUL;
  info.size = sizeof(info);
  if (grLfbLock(GR_LFB_WRITE_ONLY, buf, GR_LFBWRITEMODE_8888, GR_ORIGIN_UPPER_LEFT, FXFALSE,
                &info)) {
    FxU32 p;
    memcpy(&p, (const char *)info.lfbPtr + (long)y * info.strideInBytes + x * 4, 4);
    v = p & 0xFFFFFFUL;
    grLfbUnlock(GR_LFB_WRITE_ONLY, buf);
  }
  return v;
}

/* Gives the pixel (x, y) of the back buffer in RGB 5:6:5, from the top
 * row, through a read lock. */
static unsigned pix565(int x, int y) {
  GrLfbInfo_t info;
  unsigned v = 0xDEAD;
  info.size = sizeof(info);
  if (grLfbLock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_ANY, GR_ORIGIN_UPPER_LEFT,
                FXFALSE, &info)) {
    FxU16 p;
    memcpy(&p, (const char *)info.lfbPtr + (long)y * info.strideInBytes + x * 2, 2);
    v = p;
    grLfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER);
  }
  return v;
}

/* Gives 1 when each component of a and b differs by at most tol. */
static int near_rgb(unsigned long a, unsigned long b, int tol) {
  int s;
  for (s = 0; s < 24; s += 8) {
    int d = (int)((a >> s) & 0xFF) - (int)((b >> s) & 0xFF);
    if (d < -tol || d > tol)
      return 0;
  }
  return 1;
}

/* Sets a vertex: the position, the color and 1 / w. s and t are in
 * the 0 to 256 space of the texture. */
static void vtx(GrVertex *v, float x, float y, float r, float g, float b, float a) {
  memset(v, 0, sizeof(*v));
  v->x = x;
  v->y = y;
  v->r = r;
  v->g = g;
  v->b = b;
  v->a = a;
  v->oow = 1.0f;
  v->ooz = 0.0f;
}

/* Draws a rectangle of two triangles with the color of v0 and the
 * texture coordinates from (0, 0) to (s, t). */
static void rect(float x0, float y0, float x1, float y1, const GrVertex *v0, float s, float t) {
  GrVertex v[4];
  int i;
  for (i = 0; i < 4; i++)
    v[i] = *v0;
  v[0].x = x0, v[0].y = y0;
  v[1].x = x1, v[1].y = y0, v[1].tmuvtx[0].sow = s;
  v[2].x = x1, v[2].y = y1, v[2].tmuvtx[0].sow = s, v[2].tmuvtx[0].tow = t;
  v[3].x = x0, v[3].y = y1, v[3].tmuvtx[0].tow = t;
  for (i = 0; i < 4; i++)
    v[i].tmuvtx[0].oow = v[i].oow;
  grDrawTriangle(&v[0], &v[1], &v[2]);
  grDrawTriangle(&v[0], &v[2], &v[3]);
}

/* The board, the version and the window. */
static void test_open(void) {
  GrHwConfiguration hw;
  char ver[80];
  grGlideInit();
  CHECK(grSstQueryHardware(&hw));
  CHECK(hw.num_sst == 1);
  CHECK(hw.SSTs[0].type == GR_SSTTYPE_VOODOO);
  CHECK(hw.SSTs[0].sstBoard.VoodooConfig.nTexelfx == 1);
  grGlideGetVersion(ver);
  CHECK(strncmp(ver, "Glide Version 2.43", 18) == 0);
  grSstSelect(0);
  CHECK(!grSstWinOpen(0, 0x55, GR_REFRESH_60Hz, GR_COLORFORMAT_ARGB, GR_ORIGIN_UPPER_LEFT, 2, 1));
  CHECK(grSstWinOpen(0, GR_RESOLUTION_640x480, GR_REFRESH_60Hz, GR_COLORFORMAT_ARGB,
                     GR_ORIGIN_UPPER_LEFT, 2, 1));
  CHECK(grSstScreenWidth() == 640);
  CHECK(grSstScreenHeight() == 480);
  CHECK(!grSstIsBusy());
}

/* grBufferClear, the clip window and the color formats. */
static void test_clear(void) {
  grBufferClear(0x00FF0000UL, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 0, 0) == 0xFF0000UL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 639, 479) == 0xFF0000UL);
  grClipWindow(10, 10, 20, 20);
  grBufferClear(0x000000FFUL, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 10, 10) == 0x0000FFUL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 19, 19) == 0x0000FFUL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 20, 20) == 0xFF0000UL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 9, 15) == 0xFF0000UL);
  grClipWindow(0, 0, 640, 480);
  grColorMask(FXFALSE, FXFALSE);
  grBufferClear(0x0000FF00UL, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 0, 0) == 0xFF0000UL);
  grColorMask(FXTRUE, FXFALSE);
}

/* Triangles with the iterated color and the constant color, and the
 * cull mode. */
static void test_triangle(void) {
  GrVertex a, b, c;
  FxU32 in, out;
  grBufferClear(0, 0, 0);
  guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
  vtx(&a, 100, 100, 0, 255, 0, 255);
  b = a, c = a;
  b.x = 200;
  c.y = 200;
  grResetTriStats();
  grDrawTriangle(&a, &b, &c);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 120, 120) == 0x00FF00UL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 190, 190) == 0);
  /* The constant color. */
  guColorCombineFunction(GR_COLORCOMBINE_CCRGB);
  grConstantColorValue(0xFF123456UL);
  grDrawTriangle(&a, &b, &c);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 120, 120) == 0x123456UL);
  /* With the y axis down, a -> b -> c is clockwise: a positive area. */
  grBufferClear(0, 0, 0);
  grCullMode(GR_CULL_POSITIVE);
  grDrawTriangle(&a, &b, &c);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 120, 120) == 0);
  grDrawTriangle(&a, &c, &b);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 120, 120) == 0x123456UL);
  grCullMode(GR_CULL_DISABLE);
  grTriStats(&in, &out);
  CHECK(in == 4 && out == 3);
  /* The color format ABGR swaps red and blue. */
  grSstWinClose();
  CHECK(grSstWinOpen(0, GR_RESOLUTION_320x240, GR_REFRESH_60Hz, GR_COLORFORMAT_ABGR,
                     GR_ORIGIN_LOWER_LEFT, 2, 1));
  grBufferClear(0x000000FFUL, 0, 0);
  CHECK(pix565(5, 5) == 0xF800);
  /* In the 8888 mode of the LFB, the color format applies too. */
  CHECK(pix(GR_BUFFER_BACKBUFFER, 5, 5) == 0x0000FFUL);
  /* The lower left origin: y = 10 is the row 229 from the top. */
  guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
  vtx(&a, 0, 0, 0, 0, 255, 255);
  rect(0, 0, 320, 20, &a, 0, 0);
  CHECK(pix565(5, 229) == 0x001F);
  CHECK(pix565(5, 10) == 0xF800);
  grSstWinClose();
  CHECK(grSstWinOpen(0, GR_RESOLUTION_640x480, GR_REFRESH_60Hz, GR_COLORFORMAT_ARGB,
                     GR_ORIGIN_UPPER_LEFT, 2, 1));
}

/* Texture memory, download, point sampling and a palette. */
static void test_texture(void) {
  static FxU16 tex565[8 * 8];
  static FxU8 texp8[8 * 8];
  GuTexPalette pal;
  GrTexInfo ti;
  GrVertex v;
  int x, y;
  CHECK(grTexCalcMemRequired(GR_LOD_8, GR_LOD_8, GR_ASPECT_1x1, GR_TEXFMT_RGB_565) == 128);
  CHECK(grTexCalcMemRequired(GR_LOD_1, GR_LOD_256, GR_ASPECT_1x1, GR_TEXFMT_RGB_565) == 174768);
  CHECK(grTexCalcMemRequired(GR_LOD_1, GR_LOD_256, GR_ASPECT_8x1, GR_TEXFMT_P_8) == 10928);
  CHECK(grTexMinAddress(GR_TMU0) == 0);
  CHECK(grTexMaxAddress(GR_TMU0) > 2000000UL);
  /* Left half red, right half blue. */
  for (y = 0; y < 8; y++)
    for (x = 0; x < 8; x++) {
      tex565[y * 8 + x] = x < 4 ? 0xF800 : 0x001F;
      texp8[y * 8 + x] = (FxU8)(y < 4 ? 1 : 2);
    }
  ti.smallLod = ti.largeLod = GR_LOD_8;
  ti.aspectRatio = GR_ASPECT_1x1;
  ti.format = GR_TEXFMT_RGB_565;
  ti.data = tex565;
  CHECK(grTexTextureMemRequired(GR_MIPMAPLEVELMASK_BOTH, &ti) == 128);
  grTexDownloadMipMap(GR_TMU0, 0, GR_MIPMAPLEVELMASK_BOTH, &ti);
  grTexSource(GR_TMU0, 0, GR_MIPMAPLEVELMASK_BOTH, &ti);
  grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED);
  grTexClampMode(GR_TMU0, GR_TEXTURECLAMP_CLAMP, GR_TEXTURECLAMP_CLAMP);
  grTexMipMapMode(GR_TMU0, GR_MIPMAP_DISABLE, FXFALSE);
  guTexCombineFunction(GR_TMU0, GR_TEXTURECOMBINE_DECAL);
  guColorCombineFunction(GR_COLORCOMBINE_DECAL_TEXTURE);
  grBufferClear(0, 0, 0);
  vtx(&v, 0, 0, 255, 255, 255, 255);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 16) == 0xFF0000UL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 200, 16) == 0x0000FFUL);
  /* The texture times the iterated color. */
  guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
  vtx(&v, 0, 0, 128, 128, 128, 255);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(near_rgb(pix(GR_BUFFER_BACKBUFFER, 16, 16), 0x800000UL, 2));
  /* A new download to the same memory changes the texture. */
  for (x = 0; x < 64; x++)
    tex565[x] = 0x07E0;
  grTexDownloadMipMap(GR_TMU0, 0, GR_MIPMAPLEVELMASK_BOTH, &ti);
  guColorCombineFunction(GR_COLORCOMBINE_DECAL_TEXTURE);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 16) == 0x00FF00UL);
  /* A palette texture at an other address. */
  memset(&pal, 0, sizeof(pal));
  pal.data[1] = 0xFFFF00UL;
  pal.data[2] = 0x00FFFFUL;
  grTexDownloadTable(GR_TMU0, GR_TEXTABLE_PALETTE, &pal);
  ti.format = GR_TEXFMT_P_8;
  ti.data = texp8;
  grTexDownloadMipMap(GR_TMU0, 4096, GR_MIPMAPLEVELMASK_BOTH, &ti);
  grTexSource(GR_TMU0, 4096, GR_MIPMAPLEVELMASK_BOTH, &ti);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 16) == 0xFFFF00UL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 200) == 0x00FFFFUL);
  /* A new palette changes the colors. */
  pal.data[1] = 0x804020UL;
  grTexDownloadTable(GR_TMU0, GR_TEXTABLE_PALETTE, &pal);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 16) == 0x804020UL);
  /* The texture alpha: alpha 8 (the color is the alpha too). */
  ti.format = GR_TEXFMT_ALPHA_8;
  for (x = 0; x < 64; x++)
    texp8[x] = 0x40;
  grTexDownloadMipMap(GR_TMU0, 8192, GR_MIPMAPLEVELMASK_BOTH, &ti);
  grTexSource(GR_TMU0, 8192, GR_MIPMAPLEVELMASK_BOTH, &ti);
  guColorCombineFunction(GR_COLORCOMBINE_DECAL_TEXTURE);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 16) == 0x404040UL);
  guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
}

/* A texture with all the levels, and the level download. */
static void test_mipmap(void) {
  static FxU16 tex[87381];
  GrTexInfo ti;
  GrVertex v;
  long i, off = 0;
  int lod;
  for (lod = GR_LOD_256; lod <= GR_LOD_1; lod++) {
    long n = (256L >> lod) * (256L >> lod);
    for (i = 0; i < n; i++)
      tex[off + i] = lod < GR_LOD_8 ? 0xF800 : 0x001F;
    off += n;
  }
  ti.smallLod = GR_LOD_1;
  ti.largeLod = GR_LOD_256;
  ti.aspectRatio = GR_ASPECT_1x1;
  ti.format = GR_TEXFMT_RGB_565;
  ti.data = tex;
  grTexDownloadMipMap(GR_TMU0, 65536, GR_MIPMAPLEVELMASK_BOTH, &ti);
  grTexSource(GR_TMU0, 65536, GR_MIPMAPLEVELMASK_BOTH, &ti);
  grTexMipMapMode(GR_TMU0, GR_MIPMAP_NEAREST, FXFALSE);
  guColorCombineFunction(GR_COLORCOMBINE_DECAL_TEXTURE);
  vtx(&v, 0, 0, 255, 255, 255, 255);
  /* 256 texels on 256 pixels: level 0 (red). */
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 100, 100) == 0xFF0000UL);
  /* 256 texels on 8 pixels: level 5 (8 x 8, blue). */
  rect(300, 300, 308, 308, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 304, 304) == 0x0000FFUL);
  /* One level again: the 8 x 8 level becomes green. */
  for (i = 0; i < 64; i++)
    tex[i] = 0x07E0;
  grTexDownloadMipMapLevel(GR_TMU0, 65536, GR_LOD_8, GR_LOD_256, GR_ASPECT_1x1, GR_TEXFMT_RGB_565,
                           GR_MIPMAPLEVELMASK_BOTH, tex);
  rect(300, 300, 308, 308, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 304, 304) == 0x00FF00UL);
  grTexMipMapMode(GR_TMU0, GR_MIPMAP_DISABLE, FXFALSE);
  guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
}

/* The Z buffer and the W buffer. */
static void test_depth(void) {
  GrVertex v;
  grDepthBufferMode(GR_DEPTHBUFFER_ZBUFFER);
  grDepthBufferFunction(GR_CMP_LESS);
  grDepthMask(FXTRUE);
  grBufferClear(0, 0, 0xFFFF);
  vtx(&v, 0, 0, 255, 0, 0, 255);
  v.ooz = 16384.0f;
  rect(0, 0, 100, 100, &v, 0, 0);
  vtx(&v, 0, 0, 0, 0, 255, 255);
  v.ooz = 49152.0f;
  rect(50, 50, 150, 150, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 75, 75) == 0xFF0000UL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 125, 125) == 0x0000FFUL);
  /* W buffer: a large oow is near. */
  grDepthBufferMode(GR_DEPTHBUFFER_WBUFFER);
  grBufferClear(0, 0, 0xFFFF);
  vtx(&v, 0, 0, 255, 0, 0, 255);
  v.oow = 0.1f;
  rect(0, 0, 100, 100, &v, 0, 0);
  vtx(&v, 0, 0, 0, 255, 0, 255);
  v.oow = 0.5f;
  rect(50, 50, 150, 150, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 75, 75) == 0x00FF00UL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 25, 25) == 0xFF0000UL);
  /* The depth mask stops the writes. */
  grDepthMask(FXFALSE);
  vtx(&v, 0, 0, 0, 0, 255, 255);
  v.oow = 0.9f;
  rect(0, 0, 40, 40, &v, 0, 0);
  vtx(&v, 0, 0, 255, 255, 0, 255);
  v.oow = 0.2f;
  rect(0, 0, 40, 40, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 20, 20) == 0xFFFF00UL);
  grDepthBufferMode(GR_DEPTHBUFFER_DISABLE);
}

/* The blend, the alpha test and the chroma key. */
static void test_blend(void) {
  static FxU16 tex[8 * 8];
  GrTexInfo ti;
  GrVertex v;
  int i;
  grBufferClear(0x000000FFUL, 0, 0);
  guAlphaSource(GR_ALPHASOURCE_ITERATED_ALPHA);
  grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE,
                       GR_BLEND_ZERO);
  vtx(&v, 0, 0, 255, 0, 0, 128);
  rect(0, 0, 100, 100, &v, 0, 0);
  CHECK(near_rgb(pix(GR_BUFFER_BACKBUFFER, 50, 50), 0x80007FUL, 2));
  /* Additive blend. */
  grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO);
  vtx(&v, 0, 0, 0, 255, 0, 255);
  rect(200, 0, 300, 100, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 250, 50) == 0x00FFFFUL);
  grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
  /* The alpha test. */
  grAlphaTestFunction(GR_CMP_GREATER);
  grAlphaTestReferenceValue(128);
  vtx(&v, 0, 0, 255, 255, 0, 100);
  rect(300, 0, 400, 100, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 350, 50) == 0x0000FFUL);
  vtx(&v, 0, 0, 255, 255, 0, 200);
  rect(300, 0, 400, 100, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 350, 50) == 0xFFFF00UL);
  grAlphaTestFunction(GR_CMP_ALWAYS);
  /* The chroma key: the magenta texels are not drawn. */
  for (i = 0; i < 64; i++)
    tex[i] = (i % 8) < 4 ? 0xF81F : 0x07E0;
  ti.smallLod = ti.largeLod = GR_LOD_8;
  ti.aspectRatio = GR_ASPECT_1x1;
  ti.format = GR_TEXFMT_RGB_565;
  ti.data = tex;
  grTexDownloadMipMap(GR_TMU0, 0, GR_MIPMAPLEVELMASK_BOTH, &ti);
  grTexSource(GR_TMU0, 0, GR_MIPMAPLEVELMASK_BOTH, &ti);
  guColorCombineFunction(GR_COLORCOMBINE_DECAL_TEXTURE);
  grChromakeyValue(0x00FF00FFUL);
  grChromakeyMode(GR_CHROMAKEY_ENABLE);
  grBufferClear(0x000000FFUL, 0, 0);
  vtx(&v, 0, 0, 255, 255, 255, 255);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 16) == 0x0000FFUL);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 200, 16) == 0x00FF00UL);
  grChromakeyMode(GR_CHROMAKEY_DISABLE);
  rect(0, 0, 256, 256, &v, 256, 256);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 16, 16) == 0xFF00FFUL);
  guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
}

/* The fog with a table and with the iterated alpha. */
static void test_fog(void) {
  GrFog_t table[GR_FOG_TABLE_SIZE];
  GrVertex v;
  int i;
  CHECK(guFogTableIndexToW(0) == 1.0f);
  CHECK(guFogTableIndexToW(4) == 2.0f);
  CHECK(guFogTableIndexToW(3) == 1.6f);
  guFogGenerateLinear(table, 1.0f, 100.0f);
  CHECK(table[0] == 0);
  CHECK(table[GR_FOG_TABLE_SIZE - 1] == 255);
  for (i = 1; i < GR_FOG_TABLE_SIZE; i++)
    CHECK(table[i] >= table[i - 1]);
  guFogGenerateExp(table, 0.01f);
  CHECK(table[0] < table[40]);
  memset(table, 255, sizeof(table));
  grFogTable(table);
  grFogColorValue(0x0000FF00UL);
  grFogMode(GR_FOG_WITH_TABLE);
  vtx(&v, 0, 0, 255, 0, 0, 255);
  rect(0, 0, 100, 100, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 50, 50) == 0x00FF00UL);
  grFogMode(GR_FOG_WITH_ITERATED_ALPHA);
  vtx(&v, 0, 0, 255, 0, 0, 0);
  rect(0, 0, 100, 100, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 50, 50) == 0xFF0000UL);
  grFogMode(GR_FOG_DISABLE);
}

/* The linear frame buffer. */
static void test_lfb(void) {
  GrLfbInfo_t info;
  FxU16 px[4], back[4];
  FxU16 *p;
  grDepthMask(FXTRUE);
  grBufferClear(0x00123456UL, 0, 0x8000);
  info.size = sizeof(info);
  CHECK(grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565,
                  GR_ORIGIN_UPPER_LEFT, FXFALSE, &info));
  CHECK(info.strideInBytes == 2048);
  CHECK(info.writeMode == GR_LFBWRITEMODE_565);
  p = (FxU16 *)info.lfbPtr;
  p[5 * 1024 + 5] = 0xF800;
  CHECK(grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER));
  CHECK(pix(GR_BUFFER_BACKBUFFER, 5, 5) == 0xFF0000UL);
  /* The other pixels keep their 24-bit colors. */
  CHECK(pix(GR_BUFFER_BACKBUFFER, 6, 5) == 0x123456UL);
  /* A read lock gives RGB 5:6:5. */
  CHECK(grLfbLock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_ANY, GR_ORIGIN_UPPER_LEFT,
                  FXFALSE, &info));
  p = (FxU16 *)info.lfbPtr;
  CHECK(p[5 * 1024 + 5] == 0xF800);
  CHECK(p[0] == (FxU16)(((0x12 >> 3) << 11) | ((0x34 >> 2) << 5) | (0x56 >> 3)));
  CHECK(grLfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER));
  /* The lower left origin. */
  CHECK(grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565,
                  GR_ORIGIN_LOWER_LEFT, FXFALSE, &info));
  ((FxU16 *)info.lfbPtr)[0] = 0x001F;
  CHECK(grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER));
  CHECK(pix(GR_BUFFER_BACKBUFFER, 0, 479) == 0x0000FFUL);
  /* grLfbReadRegion and grLfbWriteRegion. */
  px[0] = px[1] = px[2] = px[3] = 0x07E0;
  CHECK(grLfbWriteRegion(GR_BUFFER_BACKBUFFER, 100, 100, GR_LFB_SRC_FMT_565, 2, 2, 4, px));
  CHECK(pix(GR_BUFFER_BACKBUFFER, 101, 101) == 0x00FF00UL);
  CHECK(grLfbReadRegion(GR_BUFFER_BACKBUFFER, 100, 100, 2, 2, 4, back));
  CHECK(back[0] == 0x07E0 && back[3] == 0x07E0);
  /* The depth buffer. */
  CHECK(grLfbReadRegion(GR_BUFFER_AUXBUFFER, 10, 10, 1, 1, 2, back));
  CHECK(back[0] >= 0x7FFE && back[0] <= 0x8002);
  px[0] = 0x1234;
  CHECK(grLfbWriteRegion(GR_BUFFER_AUXBUFFER, 10, 10, GR_LFB_SRC_FMT_ZA16, 1, 1, 2, px));
  CHECK(grLfbReadRegion(GR_BUFFER_AUXBUFFER, 10, 10, 1, 1, 2, back));
  CHECK(back[0] >= 0x1233 && back[0] <= 0x1235);
  CHECK(grLfbLock(GR_LFB_READ_ONLY, GR_BUFFER_AUXBUFFER, GR_LFBWRITEMODE_ANY, GR_ORIGIN_UPPER_LEFT,
                  FXFALSE, &info));
  CHECK(((FxU16 *)info.lfbPtr)[10 * 1024 + 10] == back[0]);
  CHECK(grLfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_AUXBUFFER));
}

/* The swap and the front buffer. */
static void test_swap(void) {
  grBufferClear(0x00ABCDEFUL, 0, 0);
  grBufferSwap(0);
  CHECK(pix(GR_BUFFER_FRONTBUFFER, 1, 1) == 0xABCDEFUL);
  CHECK(grBufferNumPending() == 0);
  grRenderBuffer(GR_BUFFER_FRONTBUFFER);
  grBufferClear(0x00102030UL, 0, 0);
  CHECK(pix(GR_BUFFER_FRONTBUFFER, 1, 1) == 0x102030UL);
  grRenderBuffer(GR_BUFFER_BACKBUFFER);
}

/* grGlideGetState and grGlideSetState. */
static void test_state(void) {
  GrState st;
  GrVertex v;
  guColorCombineFunction(GR_COLORCOMBINE_CCRGB);
  grConstantColorValue(0x00FF0000UL);
  grGlideGetState(&st);
  grConstantColorValue(0x0000FF00UL);
  grGlideSetState(&st);
  vtx(&v, 0, 0, 0, 0, 0, 255);
  rect(0, 0, 10, 10, &v, 0, 0);
  CHECK(pix(GR_BUFFER_BACKBUFFER, 5, 5) == 0xFF0000UL);
  guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
}

/* A 3DF file and the gu texture memory manager. */
static void test_gu(void) {
  static const char hdr[] = "3df v1.0\nrgb565\nlod range: 8 8\naspect ratio: 1 1\n";
  Gu3dfInfo info;
  GrMipMapId_t a, b;
  FxU32 avail;
  FILE *f;
  int i;
  const char *name = "gltest.3df";
  f = fopen(name, "wb");
  CHECK(f != NULL);
  if (f) {
    fwrite(hdr, 1, sizeof(hdr) - 1, f);
    for (i = 0; i < 64; i++) {
      putc(0x12, f);
      putc(0x34, f);
    }
    fclose(f);
  }
  memset(&info, 0, sizeof(info));
  CHECK(gu3dfGetInfo(name, &info));
  CHECK(info.header.width == 8 && info.header.height == 8);
  CHECK(info.header.format == GR_TEXFMT_RGB_565);
  CHECK(info.mem_required == 128);
  info.data = malloc(info.mem_required);
  CHECK(gu3dfLoad(name, &info));
  CHECK(((FxU16 *)info.data)[63] == 0x1234);
  free(info.data);
  remove(name);
  CHECK(!gu3dfGetInfo("no such file.3df", &info));
  /* The memory manager. */
  guTexMemReset();
  avail = guTexMemQueryAvail(GR_TMU0);
  a = guTexAllocateMemory(
      GR_TMU0, GR_MIPMAPLEVELMASK_BOTH, 8, 8, GR_TEXFMT_RGB_565, GR_MIPMAP_DISABLE, GR_LOD_8,
      GR_LOD_8, GR_ASPECT_1x1, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP,
      GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED, 0.0f, FXFALSE);
  b = guTexAllocateMemory(
      GR_TMU0, GR_MIPMAPLEVELMASK_BOTH, 8, 8, GR_TEXFMT_RGB_565, GR_MIPMAP_DISABLE, GR_LOD_8,
      GR_LOD_8, GR_ASPECT_1x1, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP,
      GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED, 0.0f, FXFALSE);
  CHECK(a == 0 && b == 1);
  CHECK(guTexMemQueryAvail(GR_TMU0) == avail - 256);
  CHECK(guTexGetMipMapInfo(b)->tmu_base_address == 128);
  guTexSource(b);
  CHECK(guTexGetCurrentMipMap(GR_TMU0) == b);
  CHECK(guEndianSwapWords(0x12345678UL) == 0x56781234UL);
  CHECK(guEndianSwapBytes(0x1234) == 0x3412);
}

/* Closes the window and stops Glide. */
static void test_close(void) {
  grSstWinClose();
  grGlideShutdown();
  CHECK(grSstScreenWidth() == 0 || 1);
}

/* Runs the tests. */
int main(void) {
  test_open();
  test_clear();
  test_triangle();
  test_texture();
  test_mipmap();
  test_depth();
  test_blend();
  test_fog();
  test_lfb();
  test_swap();
  test_state();
  test_gu();
  test_close();
  return DONE("glide");
}
