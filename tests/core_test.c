/* core_test.c - tests of the core blits, formats and palettes.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "harness.h"
#include "sgfx_int.h"

/* Makes a bitmap view of buf with format bpp. */
static sgfx_bits make_bits(void *buf, int w, int h, int bpp) {
  sgfx_bits b;
  b.bits = (uint8_t *)buf;
  sgfx_format_default(&b.fmt, bpp);
  b.pitch = ((long)w * sgfx_bytes_pp(&b.fmt) + 3) & ~3L;
  b.width = w;
  b.height = h;
  b.pal = NULL;
  return b;
}

/* Tests the conversions between pixels and RGB. */
static void test_formats(void) {
  sgfx_format f;
  sgfx_rgb pal[256];
  sgfx_format_default(&f, 16);
  CHECK(sgfx_rgb_to_pixel(&f, NULL, 0xFF0000) == 0xF800);
  CHECK(sgfx_rgb_to_pixel(&f, NULL, 0x00FF00) == 0x07E0);
  CHECK(sgfx_pixel_to_rgb(&f, NULL, 0xF800) == 0xFF0000);
  CHECK(sgfx_pixel_to_rgb(&f, NULL, 0xFFFF) == 0xFFFFFF);
  f.rmask = 0x7C00;
  f.gmask = 0x03E0;
  f.bmask = 0x001F;
  CHECK(sgfx_pixel_to_rgb(&f, NULL, 0x7C00) == 0xFF0000);
  sgfx_format_default(&f, 32);
  CHECK(sgfx_rgb_to_pixel(&f, NULL, 0x123456) == 0x123456);
  sgfx_halftone_palette(pal);
  CHECK(pal[0].r == 0 && pal[255].r == 255 && pal[255].b == 255);
  CHECK(pal[10].r == 0 && pal[225].r == 255 && pal[225].g == 255 && pal[225].b == 255);
  sgfx_format_default(&f, 8);
  CHECK(sgfx_rgb_to_pixel(&f, pal, 0xFF0000) == 249 || sgfx_rgb_to_pixel(&f, pal, 0xFF0000) == 190);
  CHECK(sgfx_halftone_index(255, 0, 0, 32) == 10 + 5 * 36);
}

/* Tests fill, copy with overlap, color keys and stretch. */
static void test_blits(void) {
  static uint8_t a[16 * 16], c[16 * 16];
  static uint32_t d[8 * 8];
  sgfx_bits ba = make_bits(a, 16, 16, 8), bc = make_bits(c, 16, 16, 8), bd = make_bits(d, 8, 8, 32);
  sgfx_irect r = {2, 2, 4, 4};
  int x, y, ok;
  sgfx_fill(&ba, &r, 7);
  CHECK(a[2 * 16 + 2] == 7 && a[5 * 16 + 5] == 7 && a[6 * 16 + 6] == 0 && a[1 * 16 + 1] == 0);
  /* A rectangle that is partly outside is clipped. */
  r.x = 14;
  r.y = 14;
  sgfx_fill(&ba, &r, 9);
  CHECK(a[15 * 16 + 15] == 9);
  /* Overlapped copy down and right. */
  for (x = 0; x < 16; x++)
    a[x] = (uint8_t)x;
  r.x = 0;
  r.y = 0;
  r.w = 8;
  r.h = 1;
  sgfx_copy(&ba, 2, 0, &ba, &r, 0, 0, 0);
  CHECK(a[2] == 0 && a[9] == 7);
  /* Color key: 0 is not copied. */
  memset(c, 5, sizeof(c));
  r.x = 0;
  r.y = 0;
  r.w = 16;
  r.h = 1;
  memset(a, 0, 16);
  a[3] = 1;
  sgfx_copy(&bc, 0, 0, &ba, &r, 1, 0, 0);
  CHECK(c[0] == 5 && c[3] == 1);
  /* Stretch 2 x 2 to 8 x 8 in 32 bits. */
  {
    static uint32_t s[2 * 2] = {1, 2, 3, 4};
    sgfx_bits bs = make_bits(s, 2, 2, 32);
    sgfx_irect sr = {0, 0, 2, 2}, dr = {0, 0, 8, 8};
    sgfx_stretch(&bd, &dr, &bs, &sr, 0, 0, 0, 0);
    CHECK(d[0] == 1 && d[7] == 2 && d[7 * 8] == 3 && d[63] == 4);
    sgfx_stretch(&bd, &dr, &bs, &sr, 1, 0, 0, 0);
    CHECK(d[0] == 2 && d[7] == 1);
  }
  /* Scale an 8-bit bitmap to RGB. */
  {
    sgfx_rgb pal[256];
    uint32_t out[4];
    sgfx_bits b8 = make_bits(a, 16, 16, 8);
    sgfx_irect sr = {0, 0, 2, 2};
    memset(pal, 0, sizeof(pal));
    pal[1].r = 255;
    b8.pal = pal;
    a[0] = 1;
    a[1] = 0;
    a[16] = 0;
    a[17] = 1;
    sgfx_scale_to_rgb(out, 2, 2, 2, &b8, &sr);
    ok = out[0] == 0xFF0000 && out[1] == 0 && out[2] == 0 && out[3] == 0xFF0000;
    CHECK(ok);
  }
  /* A bottom-up view (negative pitch). */
  {
    sgfx_bits bu = make_bits(a, 16, 16, 8);
    memset(a, 0, sizeof(a));
    bu.bits = a + 15 * 16;
    bu.pitch = -16;
    sgfx_put_pixel(&bu, 0, 0, 42);
    CHECK(a[15 * 16] == 42);
    y = (int)sgfx_get_pixel(&bu, 0, 0);
    CHECK(y == 42);
  }
}

/* Runs the tests. */
int main(void) {
  test_formats();
  test_blits();
  return DONE("core");
}
