/* glide.c - the Glide 2.x device of softgfx: initialization, the board,
 * the window, the buffers and the state blocks.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "glide_int.h"

gr_device gr;

/* A compile-time check: gr_state must fit in a GrState. */
typedef char gr_state_fits[sizeof(gr_state) <= sizeof(GrState) ? 1 : -1];

/* Reports an error to the callback of grErrorSetCallback. */
void gr_error(const char *msg, int fatal) {
  if (gr.err)
    gr.err(msg, fatal ? FXTRUE : FXFALSE);
}

/* Makes the softgl context current and closes an open glBegin. Gives 0
 * when no window is open. */
int gr_begin_gl(void) {
  if (!gr.open)
    return 0;
  if (sgl_get_current() != gr.gl)
    sgl_make_current(gr.gl);
  gr_end_prim();
  return 1;
}

/* Gives the color buffer that the device draws into now. */
uint32_t *gr_render_buffer(void) {
  return gr.buf[gr.st.render == GR_BUFFER_FRONTBUFFER ? 0 : 1];
}

/* Changes a GrColor_t in the color format of the window to
 * 0xAARRGGBB. */
uint32_t gr_to_argb(GrColor_t c) {
  uint32_t v = (uint32_t)c;
  switch (gr.color_format) {
  case GR_COLORFORMAT_ABGR:
    return (v & 0xFF00FF00UL) | ((v >> 16) & 0xFF) | ((v & 0xFF) << 16);
  case GR_COLORFORMAT_RGBA:
    return (v >> 8) | (v << 24);
  case GR_COLORFORMAT_BGRA:
    return ((v & 0xFF) << 24) | ((v >> 24) & 0xFF) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000);
  default:
    return v;
  }
}

/* Changes 0xAARRGGBB to a GrColor_t in the color format of the window. */
GrColor_t gr_from_argb(uint32_t v) {
  switch (gr.color_format) {
  case GR_COLORFORMAT_ABGR:
    return (v & 0xFF00FF00UL) | ((v >> 16) & 0xFF) | ((v & 0xFF) << 16);
  case GR_COLORFORMAT_RGBA:
    return (v << 8) | (v >> 24);
  case GR_COLORFORMAT_BGRA:
    return ((v & 0xFF) << 24) | ((v >> 24) & 0xFF) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000);
  default:
    return v;
  }
}

/* Shows the front buffer, through the gamma table when the gamma is not
 * 1. */
void gr_present(void) {
  sgfx_bits b;
  sgfx_irect sr, dr;
  const uint32_t *src = gr.buf[0];
  int cw = 0, ch = 0;
  if (!gr.open)
    return;
  if (gr.gamma != 1.0f && gr.present_buf) {
    long i, n = (long)gr.width * gr.height;
    for (i = 0; i < n; i++) {
      uint32_t v = src[i];
      gr.present_buf[i] = ((uint32_t)gr.gamma_lut[(v >> 16) & 0xFF] << 16) |
                          ((uint32_t)gr.gamma_lut[(v >> 8) & 0xFF] << 8) | gr.gamma_lut[v & 0xFF];
    }
    src = gr.present_buf;
  }
  memset(&b, 0, sizeof(b));
  b.bits = (uint8_t *)src;
  b.pitch = (long)gr.width * 4;
  b.width = gr.width;
  b.height = gr.height;
  sgfx_format_default(&b.fmt, 32);
  sr.x = sr.y = 0;
  sr.w = gr.width;
  sr.h = gr.height;
  sgfx_plat_client_size(gr.hwnd, &cw, &ch);
  dr.x = dr.y = 0;
  dr.w = cw > 0 ? cw : gr.width;
  dr.h = ch > 0 ? ch : gr.height;
  sgfx_plat_present(gr.hwnd, &b, &sr, &dr);
}

/* Initializes Glide. */
FX_ENTRY void FX_CALL grGlideInit(void) {
  GrErrorCallbackFnc_t err = gr.err;
  if (gr.init)
    return;
  memset(&gr, 0, sizeof(gr));
  gr.err = err;
  gr.prim = -1;
  gr.gamma = 1.0f;
  gr.tmem = (uint8_t *)calloc(1, (size_t)GR_TMEM_SIZE);
  if (!gr.tmem) {
    gr_error("grGlideInit: not sufficient memory", 1);
    return;
  }
  gr.init = 1;
  gr_default_state();
}

/* Closes the window and stops Glide. */
FX_ENTRY void FX_CALL grGlideShutdown(void) {
  if (!gr.init)
    return;
  grSstWinClose();
  free(gr.tmem);
  gr.tmem = NULL;
  gr.init = 0;
}

/* Gives the version text. */
FX_ENTRY void FX_CALL grGlideGetVersion(char version[80]) {
  strcpy(version, "Glide Version 2.43 (softgfx)");
}

/* Copies the state to state. */
FX_ENTRY void FX_CALL grGlideGetState(GrState *state) {
  memset(state, 0, sizeof(*state));
  memcpy(state, &gr.st, sizeof(gr.st));
}

/* Sets the state from state. */
FX_ENTRY void FX_CALL grGlideSetState(const GrState *state) {
  gr_end_prim();
  memcpy(&gr.st, state, sizeof(gr.st));
  gr.dirty = 1;
}

/* Sets the callback for the errors. */
FX_ENTRY void FX_CALL grErrorSetCallback(GrErrorCallbackFnc_t fnc) {
  gr.err = fnc;
}

/* Sets a hint. softgfx uses GR_HINT_STWHINT only. */
FX_ENTRY void FX_CALL grHints(GrHint_t hintType, FxU32 hintMask) {
  if (hintType == GR_HINT_STWHINT) {
    gr.st.stw_hint = hintMask;
    gr.dirty = 1;
  }
}

/* The command FIFO always has room. */
FX_ENTRY void FX_CALL grCheckForRoom(FxI32 n) {
  (void)n;
}

/* Fills hwconfig with the one board of softgfx: a Voodoo Graphics
 * board with 4 MiB of frame buffer memory and one TMU with 4 MiB. */
FX_ENTRY FxBool FX_CALL grSstQueryHardware(GrHwConfiguration *hwconfig) {
  GrVoodooConfig_t *v;
  if (!hwconfig)
    return FXFALSE;
  memset(hwconfig, 0, sizeof(*hwconfig));
  hwconfig->num_sst = 1;
  hwconfig->SSTs[0].type = GR_SSTTYPE_VOODOO;
  v = &hwconfig->SSTs[0].sstBoard.VoodooConfig;
  v->fbRam = 4;
  v->fbiRev = 2;
  v->nTexelfx = 1;
  v->sliDetect = FXFALSE;
  v->tmuConfig[0].tmuRev = 1;
  v->tmuConfig[0].tmuRam = (int)(GR_TMEM_SIZE >> 20);
  return FXTRUE;
}

/* Same as grSstQueryHardware. */
FX_ENTRY FxBool FX_CALL grSstQueryBoards(GrHwConfiguration *hwconfig) {
  return grSstQueryHardware(hwconfig);
}

/* Selects a board. softgfx has only board 0. */
FX_ENTRY void FX_CALL grSstSelect(int which_sst) {
  (void)which_sst;
}

/* Gives the size in pixels of a GrScreenResolution_t, or 0. */
static int res_size(GrScreenResolution_t r, int *w, int *h) {
  static const short sizes[][2] = {{320, 200},  {320, 240},   {400, 256},   {512, 384},
                                   {640, 200},  {640, 350},   {640, 400},   {640, 480},
                                   {800, 600},  {960, 720},   {856, 480},   {512, 256},
                                   {1024, 768}, {1280, 1024}, {1600, 1200}, {400, 300}};
  if (r < 0 || r > GR_RESOLUTION_MAX)
    return 0;
  *w = sizes[r][0];
  *h = sizes[r][1];
  return 1;
}

/* Opens the screen of the device: a window of the size of the
 * resolution, or a video mode on DOS. hWnd is the window of the
 * program on Windows, or 0 for a new window. */
FX_ENTRY FxBool FX_CALL grSstWinOpen(FxU32 hWnd, GrScreenResolution_t screen_resolution,
                                     GrScreenRefresh_t refresh_rate, GrColorFormat_t color_format,
                                     GrOriginLocation_t origin_location, int nColBuffers,
                                     int nAuxBuffers) {
  int w, h, i;
  long n;
  (void)refresh_rate;
  (void)nAuxBuffers;
  if (!gr.init)
    grGlideInit();
  if (!gr.init)
    return FXFALSE;
  if (gr.open)
    grSstWinClose();
  if (!res_size(screen_resolution, &w, &h) || nColBuffers < 1 || nColBuffers > 3) {
    gr_error("grSstWinOpen: the resolution is not correct", 0);
    return FXFALSE;
  }
  n = (long)w * h;
  for (i = 0; i < 2; i++) {
    gr.buf[i] = (uint32_t *)calloc((size_t)n, 4);
    if (!gr.buf[i])
      goto fail;
  }
  gr.gl = sgl_create_context(NULL);
  if (!gr.gl || !sgl_set_buffer(gr.gl, w, h, gr.buf[1], w))
    goto fail;
#ifdef SGFX_WINDOWS
  gr.hwnd = (sgfx_hwnd)(uintptr_t)hWnd;
#else
  (void)hWnd;
  gr.hwnd = NULL;
#endif
  if (!gr.hwnd) {
    gr.hwnd = sgfx_plat_create_window("softgfx Glide", w, h);
    if (!gr.hwnd)
      goto fail;
    gr.own_window = 1;
  }
  /* A video mode of 16 bits, else 32 bits. On a window system, this
   * sets the size of the client area. */
  if (!sgfx_plat_set_mode(gr.hwnd, w, h, 16))
    sgfx_plat_set_mode(gr.hwnd, w, h, 32);
  gr.width = w;
  gr.height = h;
  gr.color_format = color_format;
  gr.open = 1;
  gr.prim = -1;
  gr_default_state();
  gr.st.origin =
      origin_location == GR_ORIGIN_LOWER_LEFT ? GR_ORIGIN_LOWER_LEFT : GR_ORIGIN_UPPER_LEFT;
  sgl_make_current(gr.gl);
  {
    static const uint8_t white[4] = {255, 255, 255, 255};
    glGenTextures(1, &gr.white);
    glBindTexture(GL_TEXTURE_2D, gr.white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
  }
  gr.dirty = 1;
  return FXTRUE;
fail:
  gr_error("grSstWinOpen: the screen does not open", 0);
  if (gr.gl)
    sgl_destroy_context(gr.gl);
  gr.gl = NULL;
  for (i = 0; i < 2; i++) {
    free(gr.buf[i]);
    gr.buf[i] = NULL;
  }
  if (gr.own_window && gr.hwnd)
    sgfx_plat_destroy_window(gr.hwnd);
  gr.hwnd = NULL;
  gr.own_window = 0;
  return FXFALSE;
}

/* Closes the screen. */
FX_ENTRY void FX_CALL grSstWinClose(void) {
  int i;
  if (!gr.open)
    return;
  gr_begin_gl();
  gr_lfb_reset();
  gr_tex_reset();
  if (sgl_get_current() == gr.gl)
    sgl_make_current(NULL);
  sgl_destroy_context(gr.gl);
  gr.gl = NULL;
  gr.white = 0;
  sgfx_plat_restore_mode(gr.hwnd);
  if (gr.own_window)
    sgfx_plat_destroy_window(gr.hwnd);
  gr.hwnd = NULL;
  gr.own_window = 0;
  for (i = 0; i < 2; i++) {
    free(gr.buf[i]);
    gr.buf[i] = NULL;
  }
  free(gr.present_buf);
  gr.present_buf = NULL;
  gr.open = 0;
}

/* Activates or deactivates the screen. softgfx keeps the screen. */
FX_ENTRY FxBool FX_CALL grSstControl(FxU32 code) {
  (void)code;
  return gr.open ? FXTRUE : FXFALSE;
}

/* Sets the origin of the y coordinates. */
FX_ENTRY void FX_CALL grSstOrigin(GrOriginLocation_t origin) {
  gr_end_prim();
  gr.st.origin = origin == GR_ORIGIN_LOWER_LEFT ? GR_ORIGIN_LOWER_LEFT : GR_ORIGIN_UPPER_LEFT;
  gr.dirty = 1;
}

/* Gives the width of the screen. */
FX_ENTRY FxU32 FX_CALL grSstScreenWidth(void) {
  return (FxU32)gr.width;
}

/* Gives the height of the screen. */
FX_ENTRY FxU32 FX_CALL grSstScreenHeight(void) {
  return (FxU32)gr.height;
}

/* Waits until the device is idle. softgl draws at once: there is
 * nothing to wait for. */
FX_ENTRY void FX_CALL grSstIdle(void) {
  if (gr_begin_gl())
    glFinish();
}

/* The device is never busy. */
FX_ENTRY FxBool FX_CALL grSstIsBusy(void) {
  return FXFALSE;
}

/* Gives the status register: idle, with a free FIFO. */
FX_ENTRY FxU32 FX_CALL grSstStatus(void) {
  return 0x0FFFF03FUL;
}

/* Gives the current video line. softgfx gives 0. */
FX_ENTRY FxU32 FX_CALL grSstVideoLine(void) {
  return 0;
}

/* Gives FXTRUE: softgfx does not know the retrace. */
FX_ENTRY FxBool FX_CALL grSstVRetraceOn(void) {
  return FXTRUE;
}

/* Fills the pixel counters. softgfx does not count pixels. */
FX_ENTRY void FX_CALL grSstPerfStats(GrSstPerfStats_t *pStats) {
  if (pStats)
    memset(pStats, 0, sizeof(*pStats));
}

/* Sets the pixel counters to 0. */
FX_ENTRY void FX_CALL grSstResetPerfStats(void) {
}

/* Sets the triangle counters to 0. */
FX_ENTRY void FX_CALL grResetTriStats(void) {
  gr.tris_in = gr.tris_out = 0;
}

/* Gives the triangles that the program sent and that were drawn (not
 * culled). */
FX_ENTRY void FX_CALL grTriStats(FxU32 *trisProcessed, FxU32 *trisDrawn) {
  if (trisProcessed)
    *trisProcessed = gr.tris_in;
  if (trisDrawn)
    *trisDrawn = gr.tris_out;
}

/* Clears the clip window of the render buffer to the color, the alpha
 * and the depth. The color mask and the depth mask apply. */
FX_ENTRY void FX_CALL grBufferClear(GrColor_t color, GrAlpha_t alpha, FxU16 depth) {
  uint32_t c;
  GLbitfield mask = GL_COLOR_BUFFER_BIT;
  if (!gr_begin_gl())
    return;
  gr_validate();
  c = gr_to_argb(color);
  glClearColor((float)((c >> 16) & 0xFF) / 255.0f, (float)((c >> 8) & 0xFF) / 255.0f,
               (float)(c & 0xFF) / 255.0f, (float)alpha / 255.0f);
  if (gr.st.depth_mask) {
    glClearDepth((double)depth / 65535.0);
    mask |= GL_DEPTH_BUFFER_BIT;
  }
  /* glClear uses the depth mask; the depth test can be off. */
  glClear(mask);
}

/* Shows the back buffer: the two buffers change places. swap_interval
 * is the number of vertical retraces to wait for. */
FX_ENTRY void FX_CALL grBufferSwap(int swap_interval) {
  uint32_t *t;
  int i;
  if (!gr_begin_gl())
    return;
  glFinish();
  t = gr.buf[0];
  gr.buf[0] = gr.buf[1];
  gr.buf[1] = t;
  sgl_set_buffer(gr.gl, gr.width, gr.height, gr_render_buffer(), gr.width);
  for (i = 0; i < swap_interval; i++)
    sgfx_plat_wait_vblank();
  gr_present();
  sgfx_plat_pump(gr.hwnd);
  sgfx_idle();
}

/* Gives the number of swaps that are not done. softgfx swaps at once. */
FX_ENTRY int FX_CALL grBufferNumPending(void) {
  return 0;
}

/* Selects the buffer that the device draws into. */
FX_ENTRY void FX_CALL grRenderBuffer(GrBuffer_t buffer) {
  if (!gr_begin_gl())
    return;
  glFinish();
  gr.st.render = buffer == GR_BUFFER_FRONTBUFFER ? GR_BUFFER_FRONTBUFFER : GR_BUFFER_BACKBUFFER;
  sgl_set_buffer(gr.gl, gr.width, gr.height, gr_render_buffer(), gr.width);
}

/* Sets the gamma of the display. */
FX_ENTRY void FX_CALL grGammaCorrectionValue(float value) {
  int i;
  if (value <= 0.0f)
    return;
  gr.gamma = value;
  if (value == 1.0f)
    return;
  for (i = 0; i < 256; i++)
    gr.gamma_lut[i] = (uint8_t)(pow((double)i / 255.0, 1.0 / value) * 255.0 + 0.5);
  if (gr.open && !gr.present_buf)
    gr.present_buf = (uint32_t *)malloc((size_t)gr.width * gr.height * 4);
}

/* Shows the logo of the board. softgfx has no logo. */
FX_ENTRY void FX_CALL grSplash(float x, float y, float width, float height, FxU32 frame) {
  (void)x;
  (void)y;
  (void)width;
  (void)height;
  (void)frame;
}
