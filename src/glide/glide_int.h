/* glide_int.h - the internal interface of the Glide 2.x library of
 * softgfx.
 *
 * The library has one device. It draws with a softgl context into a
 * 32-bit color buffer, and shows the front buffer through the display
 * back end. The texture memory of the TMU is a block of bytes; a cache
 * keeps a softgl texture for each texture that the program uses.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef GLIDE_INT_H
#define GLIDE_INT_H

#include <stddef.h>
#include <stdint.h>

#include "../sgfx_int.h"
#include "../../include/glide.h"

/* softgl uses the C calling convention on all systems. windows.h sets
 * APIENTRY to __stdcall, so set it to nothing while the GL headers are
 * included. */
#pragma push_macro("APIENTRY")
#pragma push_macro("APIENTRYP")
#undef APIENTRY
#undef APIENTRYP
#define APIENTRY
#define APIENTRYP APIENTRY *
#include <GL/gl.h>
#include <GL/glext.h>
#include <softgl.h>
#undef APIENTRY
#undef APIENTRYP
#pragma pop_macro("APIENTRY")
#pragma pop_macro("APIENTRYP")

/* The texture memory of the TMU: 4 MiB. */
#define GR_TMEM_SIZE (4L * 1024L * 1024L)

/* The number of softgl textures in the cache. */
#define GR_TEX_CACHE 128

/* The state that grGlideGetState saves. It must fit in a GrState. */
typedef struct gr_state {
  int cc[5];       /* grColorCombine: function, factor, local, other, invert */
  int ac[5];       /* grAlphaCombine: function, factor, local, other, invert */
  int tc[6];       /* grTexCombine of TMU0 */
  int blend[4];    /* grAlphaBlendFunction */
  int atest_fn;    /* grAlphaTestFunction */
  int atest_ref;   /* grAlphaTestReferenceValue */
  int chroma_mode; /* grChromakeyMode */
  uint32_t chroma; /* grChromakeyValue (0xRRGGBB) */
  int clip[4];     /* grClipWindow: minx, miny, maxx, maxy */
  int mask_rgb, mask_a, depth_mask;
  int cull;
  int depth_fn, depth_mode, depth_bias;
  int dither;
  int fog_mode;
  uint32_t fog_color; /* 0xRRGGBB */
  uint32_t constant;  /* the constant color, 0xAARRGGBB */
  int origin;
  int render;         /* grRenderBuffer */
  /* The texture of TMU0 (grTexSource). */
  int tex_valid;
  uint32_t tex_start, tex_evenodd;
  int tex_small, tex_large, tex_aspect, tex_format;
  int min_filter, mag_filter, clamp_s, clamp_t, mipmap, lod_blend;
  float lod_bias;
  int ncc_select;
  int multibase;
  uint32_t mbase[4];
  uint32_t stw_hint;
  int itrgb_lighting;
  int lfb_alpha, lfb_depth;
  uint8_t fog[GR_FOG_TABLE_SIZE];
} gr_state;

/* A softgl texture in the cache. */
typedef struct gr_tex {
  int used;
  unsigned long lru;
  uint32_t start, evenodd, lo, hi; /* hi: one after the last byte */
  int small, large, aspect, format, multibase;
  uint32_t mbase[4];
  unsigned long table_serial;
  int chroma;      /* 1 for a chroma-key mask texture */
  uint32_t chroma_key;
  GLuint name;
  int min, mag, ws, wt; /* the parameters of the softgl texture */
} gr_tex;

/* A lock of the linear frame buffer. */
typedef struct gr_lfb {
  int locked;
  int buffer, mode, origin;
  int bpp;         /* 2 or 4 bytes for each pixel */
  long pitch;      /* pixels from one row to the next */
  uint8_t *data;   /* the pixels of the program */
  uint8_t *copy;   /* the pixels at the time of the lock */
} gr_lfb;

/* The device. */
typedef struct gr_device {
  int init, open;
  GrErrorCallbackFnc_t err;
  sgfx_hwnd hwnd;
  int own_window;
  int width, height;
  int color_format;
  uint32_t *buf[2]; /* buf[0]: the front buffer, buf[1]: the back buffer */
  sgl_context *gl;
  GLuint white;
  uint8_t *tmem;
  gr_state st;
  int dirty;        /* the softgl state must be set again */
  int prim;         /* the open glBegin mode, or -1 */
  uint32_t palette[256];
  GuNccTable ncc[2];
  unsigned long pal_serial, ncc_serial[2];
  gr_tex cache[GR_TEX_CACHE];
  unsigned long lru;
  gr_tex *bound;    /* the texture of TMU0 now */
  gr_tex *mask;     /* the chroma-key mask now */
  float smax, tmax; /* the texture coordinates of the long side */
  gr_lfb lfb[2];    /* [0]: the read lock, [1]: the write lock */
  float gamma;
  uint8_t gamma_lut[256];
  uint32_t *present_buf;
  FxU32 tris_in, tris_out;
} gr_device;

extern gr_device gr;

/* glide.c */
/* Reports an error to the callback of grErrorSetCallback. */
void gr_error(const char *msg, int fatal);
/* Makes the softgl context current and closes an open glBegin. Gives 0
 * when no window is open. */
int gr_begin_gl(void);
/* Gives the color buffer that the device draws into now. */
uint32_t *gr_render_buffer(void);
/* Shows the front buffer. */
void gr_present(void);
/* Changes a GrColor_t in the color format of the window to
 * 0xAARRGGBB. */
uint32_t gr_to_argb(GrColor_t c);
/* Changes 0xAARRGGBB to a GrColor_t in the color format of the window. */
GrColor_t gr_from_argb(uint32_t c);

/* state.c */
/* Sets the default state of a new window. */
void gr_default_state(void);
/* Sets the softgl state from the Glide state when it changed. */
void gr_validate(void);

/* draw.c */
/* Closes an open glBegin. */
void gr_end_prim(void);

/* texture.c */
/* Gives the bytes of the texture levels that evenodd selects. */
uint32_t gr_tex_size(int small, int large, int aspect, int format, uint32_t evenodd);
/* Gives the width and the height of a level. */
void gr_level_size(int lod, int aspect, int *w, int *h);
/* Binds the softgl texture of TMU0 and the chroma-key mask, and sets
 * gr.smax and gr.tmax. Gives 1 when TMU0 has a texture. */
int gr_bind_textures(void);
/* Deletes all the softgl textures. */
void gr_tex_reset(void);

/* lfb.c */
/* Frees the buffers of the LFB locks. */
void gr_lfb_reset(void);

#endif
