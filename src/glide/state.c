/* state.c - the rendering state of the Glide device, and its mapping to
 * the softgl state.
 *
 * The combine units of the Voodoo map to the GL_COMBINE texture
 * environment of two softgl texture units. Unit 0 has the texture of
 * TMU0 (or a white texture). Unit 1 has a white texture, or the
 * chroma-key mask. Each unit is one stage of the color combine and of
 * the alpha combine; GL_TEXTURE0 gives the texel to both stages, and
 * GL_TEXTURE1 gives the value 1. docs/glide.md tells the limits.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "glide_int.h"

/* Sets the default state of a new window. */
void gr_default_state(void) {
  gr_state *s = &gr.st;
  memset(s, 0, sizeof(*s));
  s->cc[0] = GR_COMBINE_FUNCTION_SCALE_OTHER;
  s->cc[1] = GR_COMBINE_FACTOR_ONE;
  s->cc[2] = GR_COMBINE_LOCAL_ITERATED;
  s->cc[3] = GR_COMBINE_OTHER_ITERATED;
  memcpy(s->ac, s->cc, sizeof(s->ac));
  s->tc[0] = GR_COMBINE_FUNCTION_LOCAL;
  s->tc[1] = GR_COMBINE_FACTOR_NONE;
  s->tc[2] = GR_COMBINE_FUNCTION_LOCAL;
  s->tc[3] = GR_COMBINE_FACTOR_NONE;
  s->blend[0] = GR_BLEND_ONE;
  s->blend[1] = GR_BLEND_ZERO;
  s->blend[2] = GR_BLEND_ONE;
  s->blend[3] = GR_BLEND_ZERO;
  s->atest_fn = GR_CMP_ALWAYS;
  s->clip[2] = gr.width;
  s->clip[3] = gr.height;
  s->mask_rgb = s->mask_a = 1;
  s->depth_fn = GR_CMP_LESS;
  s->dither = GR_DITHER_4x4;
  s->constant = 0xFFFFFFFFUL;
  s->render = GR_BUFFER_BACKBUFFER;
  s->min_filter = s->mag_filter = GR_TEXTUREFILTER_BILINEAR;
  s->tex_evenodd = GR_MIPMAPLEVELMASK_BOTH;
  gr.dirty = 1;
}

/* Sets the blend factors. */
FX_ENTRY void FX_CALL grAlphaBlendFunction(GrAlphaBlendFnc_t rgb_sf, GrAlphaBlendFnc_t rgb_df,
                                           GrAlphaBlendFnc_t alpha_sf, GrAlphaBlendFnc_t alpha_df) {
  gr.st.blend[0] = rgb_sf;
  gr.st.blend[1] = rgb_df;
  gr.st.blend[2] = alpha_sf;
  gr.st.blend[3] = alpha_df;
  gr.dirty = 1;
}

/* Sets the alpha combine unit. */
FX_ENTRY void FX_CALL grAlphaCombine(GrCombineFunction_t function, GrCombineFactor_t factor,
                                     GrCombineLocal_t local, GrCombineOther_t other,
                                     FxBool invert) {
  gr.st.ac[0] = function;
  gr.st.ac[1] = factor;
  gr.st.ac[2] = local;
  gr.st.ac[3] = other;
  gr.st.ac[4] = invert != 0;
  gr.dirty = 1;
}

/* Sets the color combine unit. */
FX_ENTRY void FX_CALL grColorCombine(GrCombineFunction_t function, GrCombineFactor_t factor,
                                     GrCombineLocal_t local, GrCombineOther_t other,
                                     FxBool invert) {
  gr.st.cc[0] = function;
  gr.st.cc[1] = factor;
  gr.st.cc[2] = local;
  gr.st.cc[3] = other;
  gr.st.cc[4] = invert != 0;
  gr.dirty = 1;
}

/* Sets the texture combine unit of a TMU. softgfx has only TMU0. */
FX_ENTRY void FX_CALL grTexCombine(GrChipID_t tmu, GrCombineFunction_t rgb_function,
                                   GrCombineFactor_t rgb_factor, GrCombineFunction_t alpha_function,
                                   GrCombineFactor_t alpha_factor, FxBool rgb_invert,
                                   FxBool alpha_invert) {
  if (tmu != GR_TMU0)
    return;
  gr.st.tc[0] = rgb_function;
  gr.st.tc[1] = rgb_factor;
  gr.st.tc[2] = alpha_function;
  gr.st.tc[3] = alpha_factor;
  gr.st.tc[4] = rgb_invert != 0;
  gr.st.tc[5] = alpha_invert != 0;
  gr.dirty = 1;
}

/* Keeps the value. softgfx does not use it. */
FX_ENTRY void FX_CALL grAlphaControlsITRGBLighting(FxBool enable) {
  gr.st.itrgb_lighting = enable != 0;
}

/* Sets the function of the alpha test. */
FX_ENTRY void FX_CALL grAlphaTestFunction(GrCmpFnc_t function) {
  gr.st.atest_fn = function;
  gr.dirty = 1;
}

/* Sets the reference value of the alpha test. */
FX_ENTRY void FX_CALL grAlphaTestReferenceValue(GrAlpha_t value) {
  gr.st.atest_ref = value;
  gr.dirty = 1;
}

/* Starts or stops the chroma-key test. */
FX_ENTRY void FX_CALL grChromakeyMode(GrChromakeyMode_t mode) {
  gr.st.chroma_mode = mode == GR_CHROMAKEY_ENABLE;
  gr.dirty = 1;
}

/* Sets the chroma-key color. */
FX_ENTRY void FX_CALL grChromakeyValue(GrColor_t value) {
  gr.st.chroma = gr_to_argb(value) & 0xFFFFFFUL;
  gr.dirty = 1;
}

/* Sets the clip window. maxx and maxy are not in the window. */
FX_ENTRY void FX_CALL grClipWindow(FxU32 minx, FxU32 miny, FxU32 maxx, FxU32 maxy) {
  gr.st.clip[0] = (int)minx;
  gr.st.clip[1] = (int)miny;
  gr.st.clip[2] = (int)maxx;
  gr.st.clip[3] = (int)maxy;
  gr.dirty = 1;
}

/* Starts or stops the writes of the color and of the alpha. */
FX_ENTRY void FX_CALL grColorMask(FxBool rgb, FxBool a) {
  gr.st.mask_rgb = rgb != 0;
  gr.st.mask_a = a != 0;
  gr.dirty = 1;
}

/* Sets the triangles that are not drawn. */
FX_ENTRY void FX_CALL grCullMode(GrCullMode_t mode) {
  gr.st.cull = mode;
}

/* Sets the constant color. */
FX_ENTRY void FX_CALL grConstantColorValue(GrColor_t value) {
  gr.st.constant = gr_to_argb(value);
  gr.dirty = 1;
}

/* Gives a value 0 to 255 for a float value 0 to 255. */
static uint32_t byte_of(float v) {
  if (!(v > 0.0f))
    return 0;
  if (v >= 255.0f)
    return 255;
  return (uint32_t)(v + 0.5f);
}

/* Sets the constant color from four values 0 to 255. */
FX_ENTRY void FX_CALL grConstantColorValue4(float a, float r, float g, float b) {
  gr.st.constant = (byte_of(a) << 24) | (byte_of(r) << 16) | (byte_of(g) << 8) | byte_of(b);
  gr.dirty = 1;
}

/* Sets the depth bias, in units of the 16-bit depth buffer. */
FX_ENTRY void FX_CALL grDepthBiasLevel(FxI16 level) {
  gr.st.depth_bias = level;
}

/* Sets the function of the depth test. */
FX_ENTRY void FX_CALL grDepthBufferFunction(GrCmpFnc_t function) {
  gr.st.depth_fn = function;
  gr.dirty = 1;
}

/* Sets the depth buffer mode: off, Z buffer or W buffer. */
FX_ENTRY void FX_CALL grDepthBufferMode(GrDepthBufferMode_t mode) {
  gr.st.depth_mode = mode;
  gr.dirty = 1;
}

/* Starts or stops the writes to the depth buffer. */
FX_ENTRY void FX_CALL grDepthMask(FxBool mask) {
  gr.st.depth_mask = mask != 0;
  gr.dirty = 1;
}

/* Stops the blend, the alpha test, the chroma key, the depth buffer and
 * the fog. */
FX_ENTRY void FX_CALL grDisableAllEffects(void) {
  grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
  grAlphaTestFunction(GR_CMP_ALWAYS);
  grChromakeyMode(GR_CHROMAKEY_DISABLE);
  grDepthBufferMode(GR_DEPTHBUFFER_DISABLE);
  grFogMode(GR_FOG_DISABLE);
}

/* Keeps the dither mode. The color buffer has 8 bits for each
 * component: softgfx does not dither. */
FX_ENTRY void FX_CALL grDitherMode(GrDitherMode_t mode) {
  gr.st.dither = mode;
}

/* Sets the fog color. */
FX_ENTRY void FX_CALL grFogColorValue(GrColor_t fogcolor) {
  gr.st.fog_color = gr_to_argb(fogcolor) & 0xFFFFFFUL;
  gr.dirty = 1;
}

/* Sets the fog mode. */
FX_ENTRY void FX_CALL grFogMode(GrFogMode_t mode) {
  gr.st.fog_mode = mode;
  gr.dirty = 1;
}

/* Sets the fog table: 64 values of the fog for the w values of
 * guFogTableIndexToW. */
FX_ENTRY void FX_CALL grFogTable(const GrFog_t ft[GR_FOG_TABLE_SIZE]) {
  memcpy(gr.st.fog, ft, GR_FOG_TABLE_SIZE);
}

/* A value of a combine stage: a GL_COMBINE source and its operand. */
typedef struct cval {
  GLenum src, op;
} cval;

/* A stage of GL_COMBINE: the function and three arguments. */
typedef struct cstage {
  GLenum mode;
  cval a[3];
} cstage;

/* Gives v with the inverse operand (1 - v). */
static cval inv(cval v) {
  switch (v.op) {
  case GL_SRC_COLOR:
    v.op = GL_ONE_MINUS_SRC_COLOR;
    break;
  case GL_ONE_MINUS_SRC_COLOR:
    v.op = GL_SRC_COLOR;
    break;
  case GL_SRC_ALPHA:
    v.op = GL_ONE_MINUS_SRC_ALPHA;
    break;
  default:
    v.op = GL_SRC_ALPHA;
    break;
  }
  return v;
}

/* Gives the alpha of v as a value. */
static cval alpha_of(cval v) {
  if (v.op == GL_SRC_COLOR)
    v.op = GL_SRC_ALPHA;
  else if (v.op == GL_ONE_MINUS_SRC_COLOR)
    v.op = GL_ONE_MINUS_SRC_ALPHA;
  return v;
}

/* Gives a value from a source and an operand. */
static cval mk(GLenum src, GLenum op) {
  cval v;
  v.src = src;
  v.op = op;
  return v;
}

#define V_ONE mk(GL_TEXTURE1_ARB, GL_SRC_COLOR)
#define V_ZERO mk(GL_TEXTURE1_ARB, GL_ONE_MINUS_SRC_COLOR)
#define V_PREV mk(GL_PREVIOUS, GL_SRC_COLOR)

/* Gives the output of the texture combine unit of TMU0 (one function of
 * the rgb or the alpha part). The other TMU input is 0, thus each
 * function becomes 0, the texel, or the alpha of the texel. */
static cval tmu_out(int fn, int factor, int invert, int alpha) {
  enum { Z, L, LA } k;
  cval v;
  int f_one = factor == GR_COMBINE_FACTOR_ONE || factor == GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA;
  switch (fn) {
  case GR_COMBINE_FUNCTION_LOCAL:
  case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    k = L;
    break;
  case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
  case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
  case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
  case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
    k = LA;
    break;
  case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
  case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    k = f_one ? Z : L;
    break;
  default:
    k = Z;
    break;
  }
  if (k == Z)
    v = V_ZERO;
  else if (k == LA || alpha)
    v = mk(GL_TEXTURE0_ARB, GL_SRC_ALPHA);
  else
    v = mk(GL_TEXTURE0_ARB, GL_SRC_COLOR);
  return invert ? inv(v) : v;
}

/* The values of one combine unit (color or alpha). */
typedef struct cunit {
  cval local, alocal, other, aother, tex, atex;
} cunit;

/* Gives the value of a combine factor. *flag is 0 for a value, 1 for
 * the factor 0 and 2 for the factor 1. */
static cval factor_of(const cunit *u, int factor, int alpha, int *flag) {
  cval v = V_ONE;
  int one_minus = factor >= GR_COMBINE_FACTOR_ONE;
  int base = one_minus ? factor - GR_COMBINE_FACTOR_ONE : factor;
  *flag = 0;
  switch (base) {
  case GR_COMBINE_FACTOR_LOCAL:
    v = alpha ? u->alocal : u->local;
    break;
  case GR_COMBINE_FACTOR_OTHER_ALPHA:
    v = u->aother;
    break;
  case GR_COMBINE_FACTOR_LOCAL_ALPHA:
    v = u->alocal;
    break;
  case GR_COMBINE_FACTOR_TEXTURE_ALPHA:
    v = u->atex;
    break;
  default:
    /* 0, and the LOD fraction, which is 0 here. */
    *flag = one_minus ? 2 : 1;
    return v;
  }
  return one_minus ? inv(v) : v;
}

/* Fills st (two stages) for one combine unit. Gives the number of
 * stages that it used. */
static int build(cstage st[2], const int cfg[5], const cunit *u, int alpha) {
  int n = 0, fflag;
  cval L = alpha ? u->alocal : u->local;
  cval AL = u->alocal;
  cval O = alpha ? u->aother : u->other;
  cval F = factor_of(u, cfg[1], alpha, &fflag);
  cval X;
#define ST(m, x, y, z)                                                                             \
  do {                                                                                             \
    st[n].mode = (m);                                                                              \
    st[n].a[0] = (x);                                                                              \
    st[n].a[1] = (y);                                                                              \
    st[n].a[2] = (z);                                                                              \
    n++;                                                                                           \
  } while (0)
  switch (cfg[0]) {
  case GR_COMBINE_FUNCTION_LOCAL:
    ST(GL_REPLACE, L, L, L);
    break;
  case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
    ST(GL_REPLACE, AL, AL, AL);
    break;
  case GR_COMBINE_FUNCTION_SCALE_OTHER:
    if (fflag == 1)
      ST(GL_REPLACE, V_ZERO, V_ZERO, V_ZERO);
    else if (fflag == 2)
      ST(GL_REPLACE, O, O, O);
    else
      ST(GL_MODULATE, O, F, F);
    break;
  case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
  case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
    X = cfg[0] == GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL ? L : AL;
    if (fflag == 1)
      ST(GL_REPLACE, X, X, X);
    else if (fflag == 2)
      ST(GL_ADD, O, X, X);
    else {
      ST(GL_MODULATE, O, F, F);
      ST(GL_ADD, V_PREV, X, X);
    }
    break;
  case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
    if (fflag == 1)
      ST(GL_REPLACE, V_ZERO, V_ZERO, V_ZERO);
    else if (fflag == 2)
      ST(GL_SUBTRACT, O, L, L);
    else {
      ST(GL_SUBTRACT, O, L, L);
      ST(GL_MODULATE, V_PREV, F, F);
    }
    break;
  case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    if (fflag == 1)
      ST(GL_REPLACE, L, L, L);
    else if (fflag == 2)
      ST(GL_REPLACE, O, O, O);
    else
      ST(GL_INTERPOLATE, O, L, F);
    break;
  case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
    if (fflag == 1)
      ST(GL_REPLACE, AL, AL, AL);
    else if (fflag == 2) {
      ST(GL_SUBTRACT, O, L, L);
      ST(GL_ADD, V_PREV, AL, AL);
    } else
      ST(GL_INTERPOLATE, O, AL, F); /* near: f * other + (1 - f) * alocal */
    break;
  case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    if (fflag == 1)
      ST(GL_REPLACE, L, L, L);
    else if (fflag == 2)
      ST(GL_REPLACE, V_ZERO, V_ZERO, V_ZERO);
    else
      ST(GL_MODULATE, L, inv(F), F);
    break;
  case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
    if (fflag == 1)
      ST(GL_REPLACE, AL, AL, AL);
    else if (fflag == 2)
      ST(GL_SUBTRACT, AL, L, L);
    else {
      ST(GL_MODULATE, L, F, F);
      ST(GL_SUBTRACT, AL, V_PREV, V_PREV);
    }
    break;
  default: /* GR_COMBINE_FUNCTION_ZERO */
    ST(GL_REPLACE, V_ZERO, V_ZERO, V_ZERO);
    break;
  }
  if (cfg[4] && n == 1)
    ST(GL_REPLACE, inv(V_PREV), V_PREV, V_PREV);
#undef ST
  return n;
}

/* Gives the value of a local or other source of a combine unit. */
static cval source(int which, int is_other, cval tex) {
  if (is_other) {
    if (which == GR_COMBINE_OTHER_TEXTURE)
      return tex;
    if (which == GR_COMBINE_OTHER_CONSTANT)
      return mk(GL_CONSTANT, GL_SRC_COLOR);
    return mk(GL_PRIMARY_COLOR, GL_SRC_COLOR);
  }
  if (which == GR_COMBINE_LOCAL_CONSTANT)
    return mk(GL_CONSTANT, GL_SRC_COLOR);
  return mk(GL_PRIMARY_COLOR, GL_SRC_COLOR);
}

/* Gives the GL comparison of a GrCmpFnc_t. */
static GLenum cmp_of(int f) {
  static const GLenum t[8] = {GL_NEVER,   GL_LESS,     GL_EQUAL,  GL_LEQUAL,
                              GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS};
  return t[f & 7];
}

/* Gives the GL blend factor of a GrAlphaBlendFnc_t. dst is 1 for a
 * destination factor. */
static GLenum blend_of(int f, int dst) {
  switch (f) {
  case GR_BLEND_SRC_ALPHA:
    return GL_SRC_ALPHA;
  case GR_BLEND_SRC_COLOR:
    return dst ? GL_SRC_COLOR : GL_DST_COLOR;
  case GR_BLEND_DST_ALPHA:
    return GL_DST_ALPHA;
  case GR_BLEND_ONE:
    return GL_ONE;
  case GR_BLEND_ONE_MINUS_SRC_ALPHA:
    return GL_ONE_MINUS_SRC_ALPHA;
  case GR_BLEND_ONE_MINUS_SRC_COLOR:
    return dst ? GL_ONE_MINUS_SRC_COLOR : GL_ONE_MINUS_DST_COLOR;
  case GR_BLEND_ONE_MINUS_DST_ALPHA:
    return GL_ONE_MINUS_DST_ALPHA;
  case GR_BLEND_ALPHA_SATURATE:
    return dst ? GL_ZERO : GL_SRC_ALPHA_SATURATE;
  default:
    return GL_ZERO;
  }
}

/* Sets the GL_COMBINE environment of the current texture unit from a
 * color stage and an alpha stage. */
static void set_env(const cstage *c, const cstage *a) {
  static const GLenum src_rgb[3] = {GL_SOURCE0_RGB, GL_SOURCE1_RGB, GL_SOURCE2_RGB};
  static const GLenum op_rgb[3] = {GL_OPERAND0_RGB, GL_OPERAND1_RGB, GL_OPERAND2_RGB};
  static const GLenum src_a[3] = {GL_SOURCE0_ALPHA, GL_SOURCE1_ALPHA, GL_SOURCE2_ALPHA};
  static const GLenum op_a[3] = {GL_OPERAND0_ALPHA, GL_OPERAND1_ALPHA, GL_OPERAND2_ALPHA};
  int i;
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
  glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, (GLint)c->mode);
  glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, (GLint)a->mode);
  for (i = 0; i < 3; i++) {
    glTexEnvi(GL_TEXTURE_ENV, src_rgb[i], (GLint)c->a[i].src);
    glTexEnvi(GL_TEXTURE_ENV, op_rgb[i], (GLint)c->a[i].op);
    glTexEnvi(GL_TEXTURE_ENV, src_a[i], (GLint)a->a[i].src);
    glTexEnvi(GL_TEXTURE_ENV, op_a[i], (GLint)alpha_of(a->a[i]).op);
  }
}

/* Sets the combine stages of the two texture units. */
static void set_combine(int masked) {
  cunit cu, au;
  cstage cs[2], as[2];
  int nc, na, i;
  cval tex = tmu_out(gr.st.tc[0], gr.st.tc[1], gr.st.tc[4], 0);
  cval atex = tmu_out(gr.st.tc[2], gr.st.tc[3], gr.st.tc[5], 1);
  GLfloat env[4];
  uint32_t k = gr.st.constant;
  /* The color unit. */
  cu.local = source(gr.st.cc[2], 0, tex);
  cu.other = source(gr.st.cc[3], 1, tex);
  cu.alocal = alpha_of(source(gr.st.ac[2], 0, atex));
  cu.aother = alpha_of(source(gr.st.ac[3], 1, atex));
  cu.tex = tex;
  cu.atex = atex;
  /* The alpha unit: its values are alpha values. */
  au = cu;
  au.local = cu.alocal;
  au.other = cu.aother;
  nc = build(cs, gr.st.cc, &cu, 0);
  na = build(as, gr.st.ac, &au, 1);
  if (nc < 2) {
    cs[1].mode = GL_REPLACE;
    cs[1].a[0] = cs[1].a[1] = cs[1].a[2] = V_PREV;
  }
  if (na < 2) {
    as[1].mode = GL_REPLACE;
    as[1].a[0] = as[1].a[1] = as[1].a[2] = V_PREV;
    /* The chroma-key mask of unit 1 goes into the alpha. */
    if (masked) {
      as[1].mode = GL_MODULATE;
      as[1].a[1] = mk(GL_TEXTURE1_ARB, GL_SRC_ALPHA);
    }
  }
  env[0] = (float)((k >> 16) & 0xFF) / 255.0f;
  env[1] = (float)((k >> 8) & 0xFF) / 255.0f;
  env[2] = (float)(k & 0xFF) / 255.0f;
  env[3] = (float)((k >> 24) & 0xFF) / 255.0f;
  for (i = 0; i < 2; i++) {
    glActiveTextureARB((GLenum)(GL_TEXTURE0_ARB + i));
    glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, env);
    set_env(&cs[i], &as[i]);
  }
  glActiveTextureARB(GL_TEXTURE0_ARB);
}

/* Sets the softgl state from the Glide state when it changed. The
 * caller has called gr_begin_gl. */
void gr_validate(void) {
  const gr_state *s = &gr.st;
  int masked, i;
  if (!gr.dirty)
    return;
  gr.dirty = 0;
  /* Screen coordinates, with the centers of the pixels at integer
   * values. The z of a vertex is the depth (0 to 1). */
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  if (s->origin == GR_ORIGIN_LOWER_LEFT)
    glOrtho(-0.5, gr.width - 0.5, -0.5, gr.height - 0.5, 0.0, -1.0);
  else
    glOrtho(-0.5, gr.width - 0.5, gr.height - 0.5, -0.5, 0.0, -1.0);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glViewport(0, 0, gr.width, gr.height);
  glDisable(GL_LIGHTING);
  glDisable(GL_CULL_FACE);
  glShadeModel(GL_SMOOTH);
  /* The clip window. */
  {
    int x0 = s->clip[0], y0 = s->clip[1], x1 = s->clip[2], y1 = s->clip[3];
    if (x0 < 0)
      x0 = 0;
    if (y0 < 0)
      y0 = 0;
    if (x1 > gr.width)
      x1 = gr.width;
    if (y1 > gr.height)
      y1 = gr.height;
    if (x1 < x0)
      x1 = x0;
    if (y1 < y0)
      y1 = y0;
    glEnable(GL_SCISSOR_TEST);
    if (s->origin == GR_ORIGIN_LOWER_LEFT)
      glScissor(x0, y0, x1 - x0, y1 - y0);
    else
      glScissor(x0, gr.height - y1, x1 - x0, y1 - y0);
  }
  glColorMask((GLboolean)s->mask_rgb, (GLboolean)s->mask_rgb, (GLboolean)s->mask_rgb,
              (GLboolean)s->mask_a);
  /* The depth buffer. */
  if (s->depth_mode == GR_DEPTHBUFFER_DISABLE) {
    glDisable(GL_DEPTH_TEST);
  } else {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(cmp_of(s->depth_fn));
  }
  glDepthMask((GLboolean)s->depth_mask);
  /* The blend. */
  if (s->blend[0] == GR_BLEND_ONE && s->blend[1] == GR_BLEND_ZERO && s->blend[2] == GR_BLEND_ONE &&
      s->blend[3] == GR_BLEND_ZERO) {
    glDisable(GL_BLEND);
  } else {
    glEnable(GL_BLEND);
    glBlendFuncSeparate(blend_of(s->blend[0], 0), blend_of(s->blend[1], 1),
                        blend_of(s->blend[2], 0), blend_of(s->blend[3], 1));
  }
  /* The fog: the fog coordinate of each vertex is the fog value of
   * Glide (0 to 1). With GL_LINEAR from 0 to 1, GL gives
   * (1 - f) * color + f * fog color. */
  if ((s->fog_mode & 0xFF) == GR_FOG_DISABLE) {
    glDisable(GL_FOG);
  } else {
    GLfloat fc[4];
    uint32_t c = (s->fog_mode & GR_FOG_ADD2) ? 0 : s->fog_color;
    fc[0] = (float)((c >> 16) & 0xFF) / 255.0f;
    fc[1] = (float)((c >> 8) & 0xFF) / 255.0f;
    fc[2] = (float)(c & 0xFF) / 255.0f;
    fc[3] = 1.0f;
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 0.0f);
    glFogf(GL_FOG_END, 1.0f);
    glFogi(GL_FOG_COORD_SRC, GL_FOG_COORD);
    glFogfv(GL_FOG_COLOR, fc);
  }
  /* The textures, then the combine stages. */
  gr_bind_textures();
  masked = gr.mask != NULL;
  set_combine(masked);
  for (i = 0; i < 2; i++) {
    glActiveTextureARB((GLenum)(GL_TEXTURE0_ARB + i));
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glScalef(1.0f / gr.smax, 1.0f / gr.tmax, 1.0f);
    glTexEnvf(GL_TEXTURE_FILTER_CONTROL, GL_TEXTURE_LOD_BIAS, i == 0 ? s->lod_bias : 0.0f);
  }
  glActiveTextureARB(GL_TEXTURE0_ARB);
  glMatrixMode(GL_MODELVIEW);
  /* The alpha test. With the chroma key, the keyed texels have the
   * alpha 0. */
  if (s->atest_fn != GR_CMP_ALWAYS) {
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(cmp_of(s->atest_fn), (float)s->atest_ref / 255.0f);
  } else if (masked) {
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.0f);
  } else {
    glDisable(GL_ALPHA_TEST);
  }
}
