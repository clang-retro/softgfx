/* app.c - the window and event functions of softgfx.h. They call the
 * display back end of the build.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../../include/softgfx.h"
#include "../sgfx_int.h"

#ifndef SGFX_WINDOWS
/* Set by the GDI subset when a program makes a DC (see sgfx_int.h). */
int (*sgfx_dc_info)(void *hdc, sgfx_hwnd *hwnd, sgfx_bits *bits) = 0;
#endif

/* Makes a window with a client area of width x height pixels. */
HWND SgfxCreateWindow(const char *title, int width, int height) {
  return sgfx_plat_create_window(title, width, height);
}

/* Destroys a window from SgfxCreateWindow. */
void SgfxDestroyWindow(HWND hwnd) {
  sgfx_plat_destroy_window(hwnd);
}

/* Processes the events of the window system. Gives 0 when the window is
 * closed. */
int SgfxPumpEvents(HWND hwnd) {
  sgfx_idle();
  return sgfx_plat_pump(hwnd);
}

/* Gives the next key, or 0. */
int SgfxReadKey(HWND hwnd) {
  return sgfx_plat_read_key(hwnd);
}

/* Gives a time in milliseconds. */
unsigned long SgfxTicks(void) {
  return sgfx_plat_ticks();
}

/* Gives the name of the display back end. */
const char *SgfxBackendName(void) {
  return sgfx_plat_name();
}

/* Gives the last frame of the window (memory back end only). */
int SgfxGetFrame(HWND hwnd, const uint32_t **pixels, int *width, int *height) {
  return sgfx_plat_frame(hwnd, pixels, width, height);
}
