/* grdemo.c - a Glide 2.x example for the platforms of softgfx.
 *
 * It opens the screen with grSstWinOpen and draws, in each frame:
 * - a floor with a palette texture and table fog,
 * - a turning cube with a mipmapped texture, lit by the iterated color,
 *   in the W buffer,
 * - a sprite with a chroma key that goes around the cube,
 * - a band with alpha blending at the bottom,
 * - a bar that it writes through the linear frame buffer (LFB).
 *
 *   grdemo [frames]
 *
 * It stops after frames frames (3000 without the argument). With the
 * argument, it writes
 * "grdemo: N frames" (for the tests). It also writes "grdemo: lfb ok"
 * when it reads back the pixels of the LFB bar, and "grdemo: drawn"
 * when the cube is on the screen.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <glide.h>

/* On DOS, a small screen is faster. */
#if defined(__MSDOS__)
#define RES GR_RESOLUTION_320x200
#define SW 320
#define SH 200
#else
#define RES GR_RESOLUTION_640x480
#define SW 640
#define SH 480
#endif

#define FOCAL (SW * 0.8f)
#define CLEAR_COLOR 0x00102040UL

/* Texture memory addresses. */
#define ADDR_CUBE 0UL
#define ADDR_FLOOR 65536UL
#define ADDR_SPRITE 131072UL

/* Makes the cube texture: 64 x 64 RGB 5:6:5 with all the levels. Each
 * level has a checker pattern and a border. */
static FxU16 *make_cube_texture(GrTexInfo *ti) {
  long n = grTexCalcMemRequired(GR_LOD_1, GR_LOD_64, GR_ASPECT_1x1, GR_TEXFMT_RGB_565) / 2;
  FxU16 *t = (FxU16 *)malloc((size_t)n * 2), *p = t;
  int lod, x, y;
  if (!t)
    return NULL;
  for (lod = GR_LOD_64; lod <= GR_LOD_1; lod++) {
    int s = 256 >> lod;
    for (y = 0; y < s; y++)
      for (x = 0; x < s; x++) {
        int border = x == 0 || y == 0 || x == s - 1 || y == s - 1;
        int check = ((x * 8 / s) ^ (y * 8 / s)) & 1;
        *p++ = border ? 0xFFFF : check ? 0xFC00 : 0x2A9F;
      }
  }
  ti->smallLod = GR_LOD_1;
  ti->largeLod = GR_LOD_64;
  ti->aspectRatio = GR_ASPECT_1x1;
  ti->format = GR_TEXFMT_RGB_565;
  ti->data = t;
  return t;
}

/* Makes the floor texture: 32 x 32 P_8 tiles, and its palette. */
static FxU8 *make_floor_texture(GrTexInfo *ti, GuTexPalette *pal) {
  FxU8 *t = (FxU8 *)malloc(32 * 32);
  int x, y, i;
  if (!t)
    return NULL;
  for (y = 0; y < 32; y++)
    for (x = 0; x < 32; x++)
      t[y * 32 + x] = (FxU8)((((x >> 4) ^ (y >> 4)) & 1) ? 64 + ((x + y) & 15) : 200 + (x & 7));
  for (i = 0; i < 256; i++)
    pal->data[i] = i < 128 ? (FxU32)(0x204020UL + (FxU32)(i & 15) * 0x040804UL)
                           : (FxU32)(0x606060UL + (FxU32)(i & 7) * 0x080808UL);
  ti->smallLod = ti->largeLod = GR_LOD_32;
  ti->aspectRatio = GR_ASPECT_1x1;
  ti->format = GR_TEXFMT_P_8;
  ti->data = t;
  return t;
}

/* Makes the sprite texture: 32 x 32 RGB 5:6:5, a yellow ring on
 * magenta (the chroma key). */
static FxU16 *make_sprite_texture(GrTexInfo *ti) {
  FxU16 *t = (FxU16 *)malloc(32 * 32 * 2);
  int x, y;
  if (!t)
    return NULL;
  for (y = 0; y < 32; y++)
    for (x = 0; x < 32; x++) {
      int dx = x - 16, dy = y - 16, d = dx * dx + dy * dy;
      t[y * 32 + x] = d < 64 ? 0xFFE0 : d < 196 ? 0xFC00 : 0xF81F;
    }
  ti->smallLod = ti->largeLod = GR_LOD_32;
  ti->aspectRatio = GR_ASPECT_1x1;
  ti->format = GR_TEXFMT_RGB_565;
  ti->data = t;
  return t;
}

/* Projects a point of the camera space to a vertex. s and t are the
 * texture coordinates (0 to 256). */
static void project(GrVertex *v, float x, float y, float z, float s, float t) {
  float oow = 1.0f / z;
  memset(v, 0, sizeof(*v));
  v->x = SW / 2 + FOCAL * x * oow;
  v->y = SH / 2 - FOCAL * y * oow;
  v->oow = oow;
  v->tmuvtx[0].sow = s * oow;
  v->tmuvtx[0].tow = t * oow;
  v->tmuvtx[0].oow = oow;
  v->r = v->g = v->b = v->a = 255.0f;
}

/* Draws the floor: a grid of quads on the plane y = -1.5. */
static void draw_floor(const GrTexInfo *ti, float scroll) {
  int i, j;
  grTexSource(GR_TMU0, ADDR_FLOOR, GR_MIPMAPLEVELMASK_BOTH, (GrTexInfo *)ti);
  grTexClampMode(GR_TMU0, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP);
  grTexMipMapMode(GR_TMU0, GR_MIPMAP_DISABLE, FXFALSE);
  guColorCombineFunction(GR_COLORCOMBINE_DECAL_TEXTURE);
  grFogMode(GR_FOG_WITH_TABLE);
  for (j = 0; j < 8; j++)
    for (i = -4; i < 4; i++) {
      GrVertex v[4];
      float x0 = (float)i * 2.0f, z0 = 1.0f + (float)j * 2.5f;
      float s0 = (float)(i + 4) * 128.0f, t0 = (float)j * 128.0f + scroll;
      project(&v[0], x0, -1.5f, z0, s0, t0);
      project(&v[1], x0 + 2.0f, -1.5f, z0, s0 + 128.0f, t0);
      project(&v[2], x0 + 2.0f, -1.5f, z0 + 2.5f, s0 + 128.0f, t0 + 128.0f);
      project(&v[3], x0, -1.5f, z0 + 2.5f, s0, t0 + 128.0f);
      grDrawTriangle(&v[0], &v[1], &v[2]);
      grDrawTriangle(&v[0], &v[2], &v[3]);
    }
  grFogMode(GR_FOG_DISABLE);
}

/* Draws the cube, turned by the angle a, at the distance 5. */
static void draw_cube(const GrTexInfo *ti, float a) {
  static const float corner[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                                     {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
  static const int face[6][4] = {{0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 3, 7},
                                 {1, 5, 6, 2}, {3, 2, 6, 7}, {4, 5, 1, 0}};
  static const float st[4][2] = {{0, 256}, {256, 256}, {256, 0}, {0, 0}};
  float p[8][3], ca = cosf(a), sa = sinf(a), cb = cosf(a * 0.7f), sb = sinf(a * 0.7f);
  int i, f;
  for (i = 0; i < 8; i++) {
    float x = corner[i][0], y = corner[i][1], z = corner[i][2];
    float x1 = x * ca + z * sa, z1 = -x * sa + z * ca;
    float y1 = y * cb - z1 * sb, z2 = y * sb + z1 * cb;
    p[i][0] = x1;
    p[i][1] = y1 + 0.3f;
    p[i][2] = z2 + 5.0f;
  }
  grTexSource(GR_TMU0, ADDR_CUBE, GR_MIPMAPLEVELMASK_BOTH, (GrTexInfo *)ti);
  grTexClampMode(GR_TMU0, GR_TEXTURECLAMP_CLAMP, GR_TEXTURECLAMP_CLAMP);
  grTexMipMapMode(GR_TMU0, GR_MIPMAP_NEAREST, FXFALSE);
  guColorCombineFunction(GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB);
  /* The back faces have a positive area (clockwise on the screen). */
  grCullMode(GR_CULL_POSITIVE);
  for (f = 0; f < 6; f++) {
    GrVertex v[4];
    float ux = p[face[f][1]][0] - p[face[f][0]][0], uy = p[face[f][1]][1] - p[face[f][0]][1];
    float uz = p[face[f][1]][2] - p[face[f][0]][2];
    float wx = p[face[f][3]][0] - p[face[f][0]][0], wy = p[face[f][3]][1] - p[face[f][0]][1];
    float wz = p[face[f][3]][2] - p[face[f][0]][2];
    /* The normal, and a light from the top left at the front. */
    float nx = uy * wz - uz * wy, ny = uz * wx - ux * wz, nz = ux * wy - uy * wx;
    float len = sqrtf(nx * nx + ny * ny + nz * nz);
    float l = len > 0.0f ? (-nx * 0.4f + ny * 0.5f - nz * 0.77f) / len : 0.0f;
    float c = 60.0f + 195.0f * (l > 0.0f ? l : 0.0f);
    for (i = 0; i < 4; i++) {
      const float *q = p[face[f][i]];
      project(&v[i], q[0], q[1], q[2], st[i][0], st[i][1]);
      v[i].r = v[i].g = v[i].b = c;
    }
    grDrawTriangle(&v[0], &v[1], &v[2]);
    grDrawTriangle(&v[0], &v[2], &v[3]);
  }
  grCullMode(GR_CULL_DISABLE);
}

/* Draws the sprite at the angle a around the cube, with the chroma
 * key. */
static void draw_sprite(const GrTexInfo *ti, float a) {
  GrVertex v[4];
  float x = 2.6f * cosf(a), z = 5.0f + 2.6f * sinf(a), y = 0.3f, r = 0.5f;
  grTexSource(GR_TMU0, ADDR_SPRITE, GR_MIPMAPLEVELMASK_BOTH, (GrTexInfo *)ti);
  grTexMipMapMode(GR_TMU0, GR_MIPMAP_DISABLE, FXFALSE);
  grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED);
  guColorCombineFunction(GR_COLORCOMBINE_DECAL_TEXTURE);
  grChromakeyValue(0x00FF00FFUL);
  grChromakeyMode(GR_CHROMAKEY_ENABLE);
  project(&v[0], x - r, y + r, z, 0, 0);
  project(&v[1], x + r, y + r, z, 256, 0);
  project(&v[2], x + r, y - r, z, 256, 256);
  project(&v[3], x - r, y - r, z, 0, 256);
  grDrawTriangle(&v[0], &v[1], &v[2]);
  grDrawTriangle(&v[0], &v[2], &v[3]);
  grChromakeyMode(GR_CHROMAKEY_DISABLE);
  grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
}

/* Draws a band with alpha blending at the bottom of the screen. The
 * iterated color changes from left to right. */
static void draw_band(void) {
  GrVertex v[4];
  int i;
  for (i = 0; i < 4; i++) {
    memset(&v[i], 0, sizeof(v[i]));
    v[i].oow = 1.0f;
    v[i].a = 128.0f;
  }
  v[0].x = 0, v[0].y = SH - SH / 8;
  v[1].x = SW, v[1].y = SH - SH / 8;
  v[2].x = SW, v[2].y = SH;
  v[3].x = 0, v[3].y = SH;
  v[0].r = v[3].r = 255.0f;
  v[1].b = v[2].b = 255.0f;
  v[0].g = v[1].g = 128.0f;
  guColorCombineFunction(GR_COLORCOMBINE_ITRGB);
  guAlphaSource(GR_ALPHASOURCE_ITERATED_ALPHA);
  grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE,
                       GR_BLEND_ZERO);
  grDepthBufferFunction(GR_CMP_ALWAYS);
  grDrawTriangle(&v[0], &v[1], &v[2]);
  grDrawTriangle(&v[0], &v[2], &v[3]);
  grDepthBufferFunction(GR_CMP_LESS);
  grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
}

/* Writes a bar through the LFB: its length shows the frame number. */
static void draw_lfb_bar(int t) {
  GrLfbInfo_t info;
  int x, y, len = 8 + (t % 64) * (SW / 2 - 8) / 64;
  info.size = sizeof(info);
  if (!grLfbLock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER, GR_LFBWRITEMODE_565, GR_ORIGIN_UPPER_LEFT,
                 FXFALSE, &info))
    return;
  for (y = 4; y < 10; y++) {
    FxU16 *row = (FxU16 *)((char *)info.lfbPtr + (long)y * info.strideInBytes);
    for (x = 4; x < 4 + len; x++)
      row[x] = (y == 4 || y == 9) ? 0xFFFF : 0x07E0;
  }
  grLfbUnlock(GR_LFB_WRITE_ONLY, GR_BUFFER_BACKBUFFER);
}

/* Runs the example. */
int main(int argc, char **argv) {
  int report = argc > 1, frames = report ? atoi(argv[1]) : 3000, t, lfb_ok = 0, drawn = 0;
  GrHwConfiguration hw;
  GrTexInfo cube, floor_ti, sprite;
  GuTexPalette pal;
  GrFog_t fog[GR_FOG_TABLE_SIZE];
  FxU16 *cube_tex, *sprite_tex;
  FxU8 *floor_tex;
  char version[80];

  grGlideInit();
  if (!grSstQueryHardware(&hw) || hw.num_sst < 1) {
    printf("grdemo: no board\n");
    return 1;
  }
  grGlideGetVersion(version);
  printf("grdemo: %s, %d TMU\n", version, hw.SSTs[0].sstBoard.VoodooConfig.nTexelfx);
  grSstSelect(0);
  if (!grSstWinOpen(0, RES, GR_REFRESH_60Hz, GR_COLORFORMAT_ARGB, GR_ORIGIN_UPPER_LEFT, 2, 1)) {
    printf("grdemo: grSstWinOpen failed\n");
    grGlideShutdown();
    return 1;
  }
  cube_tex = make_cube_texture(&cube);
  floor_tex = make_floor_texture(&floor_ti, &pal);
  sprite_tex = make_sprite_texture(&sprite);
  if (!cube_tex || !floor_tex || !sprite_tex) {
    printf("grdemo: not sufficient memory\n");
    return 1;
  }
  grTexDownloadMipMap(GR_TMU0, ADDR_CUBE, GR_MIPMAPLEVELMASK_BOTH, &cube);
  grTexDownloadMipMap(GR_TMU0, ADDR_FLOOR, GR_MIPMAPLEVELMASK_BOTH, &floor_ti);
  grTexDownloadMipMap(GR_TMU0, ADDR_SPRITE, GR_MIPMAPLEVELMASK_BOTH, &sprite);
  grTexDownloadTable(GR_TMU0, GR_TEXTABLE_PALETTE, &pal);
  guTexCombineFunction(GR_TMU0, GR_TEXTURECOMBINE_DECAL);
  grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
  guFogGenerateExp(fog, 0.09f);
  grFogTable(fog);
  grFogColorValue(CLEAR_COLOR);
  grDepthBufferMode(GR_DEPTHBUFFER_WBUFFER);
  grDepthBufferFunction(GR_CMP_LESS);
  grDepthMask(FXTRUE);

  if (frames < 1)
    frames = 1;
  for (t = 0; t < frames; t++) {
    float a = (float)t * 0.03f;
    grBufferClear(CLEAR_COLOR, 0, GR_WDEPTHVALUE_FARTHEST);
    draw_floor(&floor_ti, (float)t * 2.0f);
    draw_cube(&cube, a);
    draw_sprite(&sprite, -a * 1.7f);
    draw_band();
    draw_lfb_bar(t);
    if (t == frames - 1) {
      /* Checks before the swap: the LFB bar and the cube. */
      FxU16 px[2];
      if (grLfbReadRegion(GR_BUFFER_BACKBUFFER, 6, 6, 2, 1, 4, px) && px[0] == 0x07E0 &&
          px[1] == 0x07E0)
        lfb_ok = 1;
      if (grLfbReadRegion(GR_BUFFER_BACKBUFFER, SW / 2, SH / 2 - SH / 20, 1, 1, 2, px) &&
          px[0] != (FxU16)(((CLEAR_COLOR >> 8) & 0xF800) | ((CLEAR_COLOR >> 5) & 0x07E0) |
                           ((CLEAR_COLOR >> 3) & 0x1F)))
        drawn = 1;
    }
    grBufferSwap(1);
  }
  grSstWinClose();
  grGlideShutdown();
  free(cube_tex);
  free(floor_tex);
  free(sprite_tex);
  if (report) {
    if (lfb_ok)
      printf("grdemo: lfb ok\n");
    if (drawn)
      printf("grdemo: drawn\n");
    printf("grdemo: %d frames\n", t);
  }
  return 0;
}
