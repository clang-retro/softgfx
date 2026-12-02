/* lfb.c - the linear frame buffer of the Glide device.
 *
 * grLfbLock gives the program a copy of the buffer in the format of the
 * lock (16 bits for each pixel, or 32 bits), with 1024 pixels from one
 * row to the next, as on the card. grLfbUnlock of a write lock writes
 * back each pixel that the program changed. The depth buffer goes
 * through glReadPixels and glDrawPixels.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "glide_int.h"

/* Frees the buffers of the LFB locks. */
void gr_lfb_reset(void) {
  int i;
  for (i = 0; i < 2; i++) {
    free(gr.lfb[i].data);
    free(gr.lfb[i].copy);
    memset(&gr.lfb[i], 0, sizeof(gr.lfb[i]));
  }
}

/* Gives the color buffer of a GrBuffer_t, or NULL for the depth
 * buffer. */
static uint32_t *color_buffer(int buffer) {
  if (buffer == GR_BUFFER_FRONTBUFFER)
    return gr.buf[0];
  if (buffer == GR_BUFFER_BACKBUFFER || buffer == GR_BUFFER_TRIPLEBUFFER)
    return gr.buf[1];
  return NULL;
}

/* Gives the row of the buffer for the row y in an origin. */
static int buffer_row(int y, int origin) {
  return origin == GR_ORIGIN_LOWER_LEFT ? gr.height - 1 - y : y;
}

/* Changes 0xAARRGGBB to RGB 5:6:5. */
static uint16_t to565(uint32_t c) {
  return (uint16_t)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F));
}

/* Changes 0xAARRGGBB to ARGB 1:5:5:5 (or RGB 5:5:5). */
static uint16_t to1555(uint32_t c) {
  return (uint16_t)(((c >> 16) & 0x8000) | ((c >> 9) & 0x7C00) | ((c >> 6) & 0x03E0) |
                    ((c >> 3) & 0x001F));
}

/* Expands a field of 5 or 6 bits to 8 bits. */
static uint32_t x5(uint32_t v) {
  return (v << 3) | (v >> 2);
}

/* Expands a field of 6 bits to 8 bits. */
static uint32_t x6(uint32_t v) {
  return (v << 2) | (v >> 4);
}

/* Gives 0xAARRGGBB of a 16-bit pixel of a write mode. a is the alpha of
 * the formats that have no alpha. */
static uint32_t from16(unsigned v, int mode, uint32_t a) {
  switch (mode & 3) {
  case GR_LFBWRITEMODE_555:
    return (a << 24) | (x5((v >> 10) & 31) << 16) | (x5((v >> 5) & 31) << 8) | x5(v & 31);
  case GR_LFBWRITEMODE_1555:
    return ((v & 0x8000) ? 0xFF000000UL : 0) | (x5((v >> 10) & 31) << 16) |
           (x5((v >> 5) & 31) << 8) | x5(v & 31);
  default:
    return (a << 24) | (x5(v >> 11) << 16) | (x6((v >> 5) & 63) << 8) | x5(v & 31);
  }
}

/* Reads the depth buffer as 16-bit values, top row first. Gives NULL
 * when there is not sufficient memory. */
static uint16_t *read_depth(void) {
  long n = (long)gr.width * gr.height, i;
  float *f = (float *)malloc((size_t)n * sizeof(float));
  uint16_t *d = (uint16_t *)malloc((size_t)n * 2);
  int y;
  if (!f || !d) {
    free(f);
    free(d);
    return NULL;
  }
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, gr.width, gr.height, GL_DEPTH_COMPONENT, GL_FLOAT, f);
  for (y = 0; y < gr.height; y++) {
    const float *row = f + (long)(gr.height - 1 - y) * gr.width;
    for (i = 0; i < gr.width; i++) {
      float v = row[i] * 65535.0f + 0.5f;
      d[(long)y * gr.width + i] = (uint16_t)(v < 0.0f ? 0 : v > 65535.0f ? 65535 : v);
    }
  }
  free(f);
  return d;
}

/* Writes the rows of depth (16-bit values, top row first) that rows
 * marks. */
static void write_depth(const uint16_t *d, const uint8_t *rows) {
  float *f = (float *)malloc((size_t)gr.width * sizeof(float));
  int y, x;
  if (!f)
    return;
  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glDisable(GL_SCISSOR_TEST);
  glDisable(GL_ALPHA_TEST);
  glDisable(GL_BLEND);
  glDisable(GL_FOG);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_ALWAYS);
  glDepthMask(GL_TRUE);
  glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  for (y = 0; y < gr.height; y++) {
    if (!rows[y])
      continue;
    for (x = 0; x < gr.width; x++)
      f[x] = (float)d[(long)y * gr.width + x] / 65535.0f;
    glWindowPos2i(0, gr.height - 1 - y);
    glDrawPixels(gr.width, 1, GL_DEPTH_COMPONENT, GL_FLOAT, f);
  }
  glPopAttrib();
  free(f);
}

/* Locks a buffer for the program. */
FX_ENTRY FxBool FX_CALL grLfbLock(GrLock_t type, GrBuffer_t buffer, GrLfbWriteMode_t writeMode,
                                  GrOriginLocation_t origin, FxBool pixelPipeline,
                                  GrLfbInfo_t *info) {
  int write = (type & 1) != 0;
  gr_lfb *l = &gr.lfb[write];
  const uint32_t *cb;
  uint16_t *depth = NULL;
  long pitch, x, y;
  int bpp;
  size_t bytes;
  (void)pixelPipeline;
  if (!info || !gr_begin_gl() || l->locked)
    return FXFALSE;
  glFinish();
  if (origin == GR_ORIGIN_ANY)
    origin = gr.st.origin;
  cb = color_buffer(buffer);
  if (!write)
    writeMode = cb ? GR_LFBWRITEMODE_565 : GR_LFBWRITEMODE_ZA16;
  else if (writeMode == GR_LFBWRITEMODE_ANY)
    writeMode = cb ? GR_LFBWRITEMODE_565 : GR_LFBWRITEMODE_ZA16;
  switch (writeMode) {
  case GR_LFBWRITEMODE_565:
  case GR_LFBWRITEMODE_555:
  case GR_LFBWRITEMODE_1555:
  case GR_LFBWRITEMODE_ZA16:
    bpp = 2;
    break;
  case GR_LFBWRITEMODE_888:
  case GR_LFBWRITEMODE_8888:
  case GR_LFBWRITEMODE_565_DEPTH:
  case GR_LFBWRITEMODE_555_DEPTH:
  case GR_LFBWRITEMODE_1555_DEPTH:
    bpp = 4;
    break;
  default:
    return FXFALSE;
  }
  if (!cb && writeMode != GR_LFBWRITEMODE_ZA16)
    return FXFALSE;
  pitch = gr.width > 1024 ? gr.width : 1024;
  bytes = (size_t)pitch * (size_t)gr.height * (size_t)bpp;
  free(l->data);
  free(l->copy);
  l->data = (uint8_t *)malloc(bytes);
  l->copy = (uint8_t *)malloc(bytes);
  if (!l->data || !l->copy) {
    gr_lfb_reset();
    return FXFALSE;
  }
  memset(l->data, 0, bytes);
  if (writeMode == GR_LFBWRITEMODE_ZA16 || writeMode >= GR_LFBWRITEMODE_565_DEPTH) {
    depth = read_depth();
    if (!depth) {
      gr_lfb_reset();
      return FXFALSE;
    }
  }
  /* The pixels of the lock, from the buffers. */
  for (y = 0; y < gr.height; y++) {
    long r = buffer_row((int)y, origin);
    uint8_t *d = l->data + (size_t)y * pitch * bpp;
    for (x = 0; x < gr.width; x++) {
      uint32_t c = cb ? cb[r * gr.width + x] : 0;
      uint32_t z = depth ? depth[r * gr.width + x] : 0;
      uint32_t v;
      uint16_t h;
      switch (writeMode) {
      case GR_LFBWRITEMODE_555:
        h = (uint16_t)(to1555(c) & 0x7FFF);
        memcpy(d + x * 2, &h, 2);
        break;
      case GR_LFBWRITEMODE_1555:
        h = to1555(c);
        memcpy(d + x * 2, &h, 2);
        break;
      case GR_LFBWRITEMODE_ZA16:
        h = (uint16_t)z;
        memcpy(d + x * 2, &h, 2);
        break;
      case GR_LFBWRITEMODE_888:
        v = gr_from_argb(c & 0xFFFFFFUL);
        memcpy(d + x * 4, &v, 4);
        break;
      case GR_LFBWRITEMODE_8888:
        v = gr_from_argb(c);
        memcpy(d + x * 4, &v, 4);
        break;
      case GR_LFBWRITEMODE_565_DEPTH:
        v = to565(c) | (z << 16);
        memcpy(d + x * 4, &v, 4);
        break;
      case GR_LFBWRITEMODE_555_DEPTH:
        v = (to1555(c) & 0x7FFFu) | (z << 16);
        memcpy(d + x * 4, &v, 4);
        break;
      case GR_LFBWRITEMODE_1555_DEPTH:
        v = to1555(c) | (z << 16);
        memcpy(d + x * 4, &v, 4);
        break;
      default:
        h = to565(c);
        memcpy(d + x * 2, &h, 2);
        break;
      }
    }
  }
  free(depth);
  memcpy(l->copy, l->data, bytes);
  l->locked = 1;
  l->buffer = buffer;
  l->mode = writeMode;
  l->origin = origin;
  l->bpp = bpp;
  l->pitch = pitch;
  info->lfbPtr = l->data;
  info->strideInBytes = (FxU32)(pitch * bpp);
  info->writeMode = writeMode;
  info->origin = origin;
  return FXTRUE;
}

/* Unlocks a buffer. For a write lock, the pixels that the program
 * changed go to the buffer. */
FX_ENTRY FxBool FX_CALL grLfbUnlock(GrLock_t type, GrBuffer_t buffer) {
  int write = (type & 1) != 0;
  gr_lfb *l = &gr.lfb[write];
  uint32_t *cb;
  uint16_t *depth = NULL;
  uint8_t *rows = NULL;
  long x, y;
  int has_depth, changed = 0;
  if (!l->locked || l->buffer != buffer)
    return FXFALSE;
  l->locked = 0;
  if (!write || !gr_begin_gl())
    return FXTRUE;
  cb = color_buffer(l->buffer);
  has_depth = l->mode == GR_LFBWRITEMODE_ZA16 || l->mode >= GR_LFBWRITEMODE_565_DEPTH;
  if (has_depth) {
    depth = read_depth();
    rows = (uint8_t *)calloc((size_t)gr.height, 1);
    if (!depth || !rows) {
      free(depth);
      free(rows);
      return FXFALSE;
    }
  }
  for (y = 0; y < gr.height; y++) {
    long r = buffer_row((int)y, l->origin);
    const uint8_t *d = l->data + (size_t)y * l->pitch * l->bpp;
    const uint8_t *o = l->copy + (size_t)y * l->pitch * l->bpp;
    if (memcmp(d, o, (size_t)gr.width * l->bpp) == 0)
      continue;
    for (x = 0; x < gr.width; x++) {
      uint32_t v = 0, ov = 0, a = (uint32_t)gr.st.lfb_alpha;
      memcpy(&v, d + x * l->bpp, (size_t)l->bpp);
      memcpy(&ov, o + x * l->bpp, (size_t)l->bpp);
      if (v == ov)
        continue;
      changed = 1;
      switch (l->mode) {
      case GR_LFBWRITEMODE_ZA16:
        depth[r * gr.width + x] = (uint16_t)v;
        rows[r] = 1;
        break;
      case GR_LFBWRITEMODE_888:
        cb[r * gr.width + x] = (a << 24) | (gr_to_argb(v) & 0xFFFFFFUL);
        break;
      case GR_LFBWRITEMODE_8888:
        cb[r * gr.width + x] = gr_to_argb(v);
        break;
      case GR_LFBWRITEMODE_565_DEPTH:
      case GR_LFBWRITEMODE_555_DEPTH:
      case GR_LFBWRITEMODE_1555_DEPTH:
        if ((v & 0xFFFF) != (ov & 0xFFFF))
          cb[r * gr.width + x] = from16(v & 0xFFFF, l->mode, a);
        if ((v >> 16) != (ov >> 16)) {
          depth[r * gr.width + x] = (uint16_t)(v >> 16);
          rows[r] = 1;
        }
        break;
      default:
        cb[r * gr.width + x] = from16(v, l->mode, a);
        break;
      }
    }
  }
  if (has_depth)
    write_depth(depth, rows);
  free(depth);
  free(rows);
  if (changed && l->buffer == GR_BUFFER_FRONTBUFFER)
    gr_present();
  return FXTRUE;
}

/* Sets the alpha of the LFB writes without alpha. */
FX_ENTRY void FX_CALL grLfbConstantAlpha(GrAlpha_t alpha) {
  gr.st.lfb_alpha = alpha;
}

/* Sets the depth of the LFB writes without depth. softgfx keeps it. */
FX_ENTRY void FX_CALL grLfbConstantDepth(FxU16 depth) {
  gr.st.lfb_depth = depth;
}

/* Byte swaps of the LFB writes. softgfx uses the byte order of the
 * machine and ignores the values. */
FX_ENTRY void FX_CALL grLfbWriteColorSwizzle(FxBool swizzleBytes, FxBool swapWords) {
  (void)swizzleBytes;
  (void)swapWords;
}

/* The color format of the 32-bit LFB writes. softgfx uses the format of
 * grSstWinOpen and ignores the value. */
FX_ENTRY void FX_CALL grLfbWriteColorFormat(GrColorFormat_t colorFormat) {
  (void)colorFormat;
}

/* Copies a rectangle of a buffer to dst_data: RGB 5:6:5 for a color
 * buffer, 16-bit depth for the depth buffer. */
FX_ENTRY FxBool FX_CALL grLfbReadRegion(GrBuffer_t src_buffer, FxU32 src_x, FxU32 src_y,
                                        FxU32 src_width, FxU32 src_height, FxU32 dst_stride,
                                        void *dst_data) {
  const uint32_t *cb;
  uint16_t *depth = NULL;
  FxU32 x, y;
  if (!gr_begin_gl() || src_x + src_width > (FxU32)gr.width ||
      src_y + src_height > (FxU32)gr.height)
    return FXFALSE;
  glFinish();
  cb = color_buffer(src_buffer);
  if (!cb) {
    depth = read_depth();
    if (!depth)
      return FXFALSE;
  }
  for (y = 0; y < src_height; y++) {
    long r = buffer_row((int)(src_y + y), gr.st.origin);
    uint8_t *d = (uint8_t *)dst_data + (size_t)y * dst_stride;
    for (x = 0; x < src_width; x++) {
      uint16_t h = cb ? to565(cb[r * gr.width + src_x + x]) : depth[r * gr.width + src_x + x];
      memcpy(d + x * 2, &h, 2);
    }
  }
  free(depth);
  return FXTRUE;
}

/* Copies src_data (in src_format) to a rectangle of a buffer. */
FX_ENTRY FxBool FX_CALL grLfbWriteRegion(GrBuffer_t dst_buffer, FxU32 dst_x, FxU32 dst_y,
                                         GrLfbSrcFmt_t src_format, FxU32 src_width,
                                         FxU32 src_height, FxI32 src_stride, void *src_data) {
  uint32_t *cb;
  uint16_t *depth = NULL;
  uint8_t *rows = NULL;
  FxU32 x, y;
  uint32_t a = (uint32_t)gr.st.lfb_alpha;
  if (!gr_begin_gl() || dst_x + src_width > (FxU32)gr.width ||
      dst_y + src_height > (FxU32)gr.height)
    return FXFALSE;
  glFinish();
  cb = color_buffer(dst_buffer);
  if (!cb || src_format == GR_LFB_SRC_FMT_ZA16) {
    if (src_format != GR_LFB_SRC_FMT_ZA16)
      return FXFALSE;
    depth = read_depth();
    rows = (uint8_t *)calloc((size_t)gr.height, 1);
    if (!depth || !rows) {
      free(depth);
      free(rows);
      return FXFALSE;
    }
  }
  for (y = 0; y < src_height; y++) {
    long r = buffer_row((int)(dst_y + y), gr.st.origin);
    const uint8_t *s = (const uint8_t *)src_data + (long)y * src_stride;
    for (x = 0; x < src_width; x++) {
      uint16_t h;
      uint32_t v;
      long i = r * gr.width + dst_x + x;
      switch (src_format) {
      case GR_LFB_SRC_FMT_565:
      case GR_LFB_SRC_FMT_555:
      case GR_LFB_SRC_FMT_1555:
        memcpy(&h, s + x * 2, 2);
        cb[i] = from16(h, src_format, a);
        break;
      case GR_LFB_SRC_FMT_888:
        memcpy(&v, s + x * 4, 4);
        cb[i] = (a << 24) | (gr_to_argb(v) & 0xFFFFFFUL);
        break;
      case GR_LFB_SRC_FMT_8888:
        memcpy(&v, s + x * 4, 4);
        cb[i] = gr_to_argb(v);
        break;
      case GR_LFB_SRC_FMT_ZA16:
        memcpy(&h, s + x * 2, 2);
        depth[i] = h;
        rows[r] = 1;
        break;
      default:
        free(depth);
        free(rows);
        return FXFALSE;
      }
    }
  }
  if (depth)
    write_depth(depth, rows);
  free(depth);
  free(rows);
  if (dst_buffer == GR_BUFFER_FRONTBUFFER)
    gr_present();
  return FXTRUE;
}
