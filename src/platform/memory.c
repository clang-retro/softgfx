/* memory.c - the memory display back end. A window is a frame in memory
 * with pixels 0x00RRGGBB. The tests read the frame with SgfxGetFrame.
 * It also lets a program operate on a system without a display.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"

struct sgfx_window {
  int width, height;
  uint32_t *frame;
  sgfx_keyq keys;
};

/* Changes the size of the frame of w. Gives 1 on success. */
static int mem_resize(struct sgfx_window *w, int width, int height) {
  uint32_t *f = (uint32_t *)calloc((size_t)width * (size_t)height, sizeof(uint32_t));
  if (!f)
    return 0;
  free(w->frame);
  w->frame = f;
  w->width = width;
  w->height = height;
  return 1;
}

/* Makes a memory window of width x height pixels. */
sgfx_hwnd sgfx_plat_create_window(const char *title, int width, int height) {
  struct sgfx_window *w = (struct sgfx_window *)calloc(1, sizeof(*w));
  (void)title;
  if (!w)
    return NULL;
  if (!mem_resize(w, width, height)) {
    free(w);
    return NULL;
  }
  return w;
}

/* Destroys a memory window. */
void sgfx_plat_destroy_window(sgfx_hwnd w) {
  if (!w)
    return;
  free(w->frame);
  free(w);
}

/* A memory window has no events. Gives 1. */
int sgfx_plat_pump(sgfx_hwnd w) {
  (void)w;
  return 1;
}

/* Gives the next key of the queue of the window, or 0. */
int sgfx_plat_read_key(sgfx_hwnd w) {
  return sgfx_keyq_pop(&w->keys);
}

/* Gives the size of the frame. */
void sgfx_plat_client_size(sgfx_hwnd w, int *width, int *height) {
  *width = w->width;
  *height = w->height;
}

/* Scales the rectangle sr of src into the rectangle dr of the frame. */
int sgfx_plat_present(sgfx_hwnd w, const sgfx_bits *src, const sgfx_irect *sr,
                      const sgfx_irect *dr) {
  sgfx_irect d = *dr;
  if (d.x < 0 || d.y < 0 || d.x + d.w > w->width || d.y + d.h > w->height) {
    /* Scale into a temporary frame, then copy the visible part. */
    uint32_t *tmp = (uint32_t *)malloc((size_t)d.w * (size_t)d.h * sizeof(uint32_t));
    int y, x0, x1, y0, y1;
    if (!tmp)
      return 0;
    sgfx_scale_to_rgb(tmp, d.w, d.w, d.h, src, sr);
    x0 = d.x < 0 ? -d.x : 0;
    y0 = d.y < 0 ? -d.y : 0;
    x1 = d.x + d.w > w->width ? w->width - d.x : d.w;
    y1 = d.y + d.h > w->height ? w->height - d.y : d.h;
    for (y = y0; y < y1; y++)
      if (x1 > x0)
        memcpy(w->frame + (long)(d.y + y) * w->width + d.x + x0, tmp + (long)y * d.w + x0,
               (size_t)(x1 - x0) * sizeof(uint32_t));
    free(tmp);
    return 1;
  }
  sgfx_scale_to_rgb(w->frame + (long)d.y * w->width + d.x, w->width, d.w, d.h, src, sr);
  return 1;
}

/* Changes the size of the frame to the mode. */
int sgfx_plat_set_mode(sgfx_hwnd w, int width, int height, int bpp) {
  (void)bpp;
  return mem_resize(w, width, height);
}

/* Does nothing: the frame keeps its size. */
void sgfx_plat_restore_mode(sgfx_hwnd w) {
  (void)w;
}

/* Gives the window display modes. */
void sgfx_plat_enum_modes(int (*cb)(void *ctx, int width, int height, int bpp), void *ctx) {
  sgfx_enum_window_modes(cb, ctx, 32);
}

/* Gives 640 x 480 with 32 bits as the display mode. */
void sgfx_plat_display_mode(int *width, int *height, int *bpp) {
  *width = 640;
  *height = 480;
  *bpp = 32;
}

/* Does not wait: the memory back end has no display. */
void sgfx_plat_wait_vblank(void) {
}

/* Gives the processor time in milliseconds. */
unsigned long sgfx_plat_ticks(void) {
  return (unsigned long)((double)clock() * 1000.0 / CLOCKS_PER_SEC);
}

/* Gives "memory". */
const char *sgfx_plat_name(void) {
  return "memory";
}

/* Gives the frame of the window. */
int sgfx_plat_frame(sgfx_hwnd w, const uint32_t **pixels, int *width, int *height) {
  *pixels = w->frame;
  *width = w->width;
  *height = w->height;
  return 1;
}

/* The memory back end has no input devices. The tests send input
 * through the input core. */
void sgfx_plat_input_open(void) {
}

/* Stops the input devices. */
void sgfx_plat_input_close(void) {
}

/* Reads the input devices: there are none. */
void sgfx_plat_input_poll(sgfx_hwnd w) {
  (void)w;
}
