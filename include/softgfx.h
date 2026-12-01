/* softgfx.h - the window and event functions of softgfx.
 *
 * A program that must operate on all the platforms of softgfx uses these
 * functions to make its window and to read the keyboard. On Windows, a
 * program can use CreateWindow and a message loop in their place.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SOFTGFX_H
#define SOFTGFX_H

#include <stdint.h>

#include "sgfx_win.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The keys that SgfxReadKey gives, in addition to the ASCII characters. */
#define SGFX_KEY_ESCAPE 27
#define SGFX_KEY_ENTER 13
#define SGFX_KEY_LEFT 0x101
#define SGFX_KEY_RIGHT 0x102
#define SGFX_KEY_UP 0x103
#define SGFX_KEY_DOWN 0x104

/* Makes a window with a client area of width x height pixels and shows
 * it. On DOS, the window is the full screen: this function sets the
 * video mode that is nearest to the size. Gives NULL on failure. */
HWND SgfxCreateWindow(const char *title, int width, int height);

/* Destroys a window from SgfxCreateWindow. On DOS, it sets the text
 * mode again. */
void SgfxDestroyWindow(HWND hwnd);

/* Processes the events of the window system. Call it one time for each
 * frame. Gives 0 when the user closed the window, and 1 otherwise. */
int SgfxPumpEvents(HWND hwnd);

/* Gives the next key that the user pushed, or 0 when there is no key. */
int SgfxReadKey(HWND hwnd);

/* Gives a time in milliseconds. Use it to measure the time between two
 * frames. */
unsigned long SgfxTicks(void);

/* Gives the name of the display back end, such as "x11" or "vga". */
const char *SgfxBackendName(void);

/* Gives the last frame that the window showed, as pixels 0x00RRGGBB.
 * The top row is first. Only the memory back end ("memory") keeps the
 * frame: the tests use it. Gives 0 when there is no frame. */
int SgfxGetFrame(HWND hwnd, const uint32_t **pixels, int *width, int *height);

#ifdef __cplusplus
}
#endif

#endif /* SOFTGFX_H */
