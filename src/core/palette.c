/* palette.c - the halftone palette and the ordered dither of softgfx.
 *
 * The halftone palette has the 20 static colors of the Windows display
 * at 0 to 9 and 246 to 255, a 6 x 6 x 6 color cube at 10 to 225 and a
 * ramp of 20 grays at 226 to 245.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../sgfx_int.h"

/* The static colors: 10 at the start and 10 at the end. */
static const uint8_t static_lo[10][3] = {
    {0, 0, 0},     {128, 0, 0},     {0, 128, 0},     {128, 128, 0},   {0, 0, 128},
    {128, 0, 128}, {0, 128, 128},   {192, 192, 192}, {192, 220, 192}, {166, 202, 240},
};
static const uint8_t static_hi[10][3] = {
    {255, 251, 240}, {160, 160, 164}, {128, 128, 128}, {255, 0, 0},     {0, 255, 0},
    {255, 255, 0},   {0, 0, 255},     {255, 0, 255},   {0, 255, 255},   {255, 255, 255},
};

/* The 4 x 4 and 8 x 8 Bayer matrices and a 4 x 4 clustered dot matrix. */
static const uint8_t bayer4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
static const uint8_t bayer8[8][8] = {
    {0, 32, 8, 40, 2, 34, 10, 42},  {48, 16, 56, 24, 50, 18, 58, 26},
    {12, 44, 4, 36, 14, 46, 6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
    {3, 35, 11, 43, 1, 33, 9, 41},  {51, 19, 59, 27, 49, 17, 57, 25},
    {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21},
};
static const uint8_t cluster4[4][4] = {{12, 5, 6, 13}, {4, 0, 1, 7}, {11, 3, 2, 8}, {15, 10, 9, 14}};

/* Writes the halftone palette to pal (256 entries). */
void sgfx_halftone_palette(sgfx_rgb *pal) {
  int i, r, g, b;
  for (i = 0; i < 10; i++) {
    pal[i].r = static_lo[i][0];
    pal[i].g = static_lo[i][1];
    pal[i].b = static_lo[i][2];
    pal[i].flags = 0;
    pal[246 + i].r = static_hi[i][0];
    pal[246 + i].g = static_hi[i][1];
    pal[246 + i].b = static_hi[i][2];
    pal[246 + i].flags = 0;
  }
  i = 10;
  for (r = 0; r < 6; r++)
    for (g = 0; g < 6; g++)
      for (b = 0; b < 6; b++, i++) {
        pal[i].r = (uint8_t)(r * 51);
        pal[i].g = (uint8_t)(g * 51);
        pal[i].b = (uint8_t)(b * 51);
        pal[i].flags = 0;
      }
  for (i = 0; i < 20; i++) {
    uint8_t v = (uint8_t)((i + 1) * 255 / 21);
    pal[226 + i].r = pal[226 + i].g = pal[226 + i].b = v;
    pal[226 + i].flags = 0;
  }
}

/* Gives the cube level (0 to 5) of the 8-bit value c with the dither
 * level (0 to 63). */
static int cube_level(int c, int level) {
  long c5 = (long)c * 5;
  int base = (int)(c5 / 255);
  long frac = c5 % 255; /* 0 to 254 */
  if (base < 5 && frac * 64 / 255 > level)
    base++;
  return base;
}

/* Gives the index of the cube color nearest to (r, g, b) with an
 * ordered dither level of 0 to 63. */
int sgfx_halftone_index(int r, int g, int b, int level) {
  return 10 + cube_level(r, level) * 36 + cube_level(g, level) * 6 + cube_level(b, level);
}

/* Gives the dither level (0 to 63) of the pixel (x, y) for the pattern
 * type. */
int sgfx_dither_level(int type, int x, int y) {
  switch (type) {
  case 1:
    return bayer8[y & 7][x & 7];
  case 2:
    return cluster4[y & 3][x & 3] * 4 + 2;
  default:
    return bayer4[y & 3][x & 3] * 4 + 2;
  }
}
