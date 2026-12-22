/* device.c - the IDirect3DDevice2 interface of softgfx.
 *
 * A device draws with a softgl context to a 32-bit shadow buffer. The
 * shadow buffer agrees with the render target:
 *   - Before the device draws, it reads the render target when the
 *     pixels of the render target changed (the serial of the surface).
 *   - At EndScene, and before DirectDraw uses the pixels of the render
 *     target (the sync function of the surface), the device writes the
 *     shadow buffer to the render target.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d3d_int.h"

/* The IID of IUnknown. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives the object of an IDirect3DDevice2 pointer. */
#define DEV(p) ((d3d_device *)(void *)(p))

/* Gives the float of a DWORD render state. */
static float dw_float(DWORD v) {
  float f;
  uint32_t u = (uint32_t)v;
  memcpy(&f, &u, sizeof(f));
  return f;
}

/* Gives the DWORD of a float. */
static DWORD float_dw(float f) {
  uint32_t u;
  memcpy(&u, &f, sizeof(u));
  return (DWORD)u;
}

/* Sets m to the identity matrix. */
static void identity(D3DMATRIX *m) {
  memset(m, 0, sizeof(*m));
  m->_11 = m->_22 = m->_33 = m->_44 = 1.0f;
}

/* Sets out to a * b (row vectors: v * a * b). out can be a or b. */
void d3d_mat_mul(D3DMATRIX *out, const D3DMATRIX *a, const D3DMATRIX *b) {
  const float *pa = &a->_11, *pb = &b->_11;
  float r[16];
  int i, j, k;
  for (i = 0; i < 4; i++)
    for (j = 0; j < 4; j++) {
      float s = 0.0f;
      for (k = 0; k < 4; k++)
        s += pa[i * 4 + k] * pb[k * 4 + j];
      r[i * 4 + j] = s;
    }
  memcpy(&out->_11, r, sizeof(r));
}

/* Writes the color 0xAARRGGBB to c as 4 floats (red, green, blue,
 * alpha). */
static void color_floats(GLfloat *c, DWORD v) {
  c[0] = (GLfloat)((v >> 16) & 0xFF) / 255.0f;
  c[1] = (GLfloat)((v >> 8) & 0xFF) / 255.0f;
  c[2] = (GLfloat)(v & 0xFF) / 255.0f;
  c[3] = (GLfloat)((v >> 24) & 0xFF) / 255.0f;
}

/* Gives the alpha bits of the value v of a pixel with the alpha mask
 * mask, as 0 to 255. */
static uint32_t alpha_of(uint32_t v, uint32_t mask) {
  uint32_t a, max;
  int shift = 0;
  if (!mask)
    return 255;
  while (!((mask >> shift) & 1))
    shift++;
  max = mask >> shift;
  a = (v & mask) >> shift;
  return (a * 255 + max / 2) / max;
}

/* Gives the alpha 0 to 255 as bits of the alpha mask mask. */
static uint32_t alpha_to(uint32_t a, uint32_t mask) {
  uint32_t max;
  int shift = 0;
  if (!mask)
    return 0;
  while (!((mask >> shift) & 1))
    shift++;
  max = mask >> shift;
  return ((a * max + 127) / 255) << shift;
}

/* Gives 1 when f is 5-6-5 RGB. */
static int is_565(const sgfx_format *f) {
  return f->bpp == 16 && f->rmask == 0xF800 && f->gmask == 0x07E0 && f->bmask == 0x001F;
}

/* Gives 1 when f is 8-8-8 RGB in 32 bits. */
static int is_888_32(const sgfx_format *f) {
  return f->bpp == 32 && f->rmask == 0xFF0000 && f->gmask == 0xFF00 && f->bmask == 0xFF;
}

/* Reads the pixels of the surface rt into the shadow buffer shadow of
 * w x h pixels. */
static void load_pixels(const dd_surface *rt, uint32_t *shadow, int w, int h) {
  const sgfx_bits *b = &rt->bits;
  uint32_t amask = rt->amask;
  int x, y;
  for (y = 0; y < h; y++) {
    uint32_t *out = shadow + (long)y * w;
    const uint8_t *row = b->bits + (long)y * b->pitch;
    if (is_888_32(&b->fmt)) {
      const uint32_t *in = (const uint32_t *)(const void *)row;
      for (x = 0; x < w; x++)
        out[x] = amask == 0xFF000000UL ? in[x] : (in[x] | 0xFF000000UL);
    } else if (is_565(&b->fmt) && !amask) {
      const uint16_t *in = (const uint16_t *)(const void *)row;
      for (x = 0; x < w; x++) {
        uint32_t v = in[x];
        uint32_t r = (v >> 11) & 31, g = (v >> 5) & 63, bl = v & 31;
        out[x] = 0xFF000000UL | (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) |
                 ((bl << 3) | (bl >> 2));
      }
    } else {
      for (x = 0; x < w; x++) {
        uint32_t v = sgfx_get_pixel(b, x, y);
        out[x] = sgfx_pixel_to_rgb(&b->fmt, b->pal, v) | (alpha_of(v, amask) << 24);
      }
    }
  }
}

/* Writes the shadow buffer shadow of w x h pixels to the pixels of the
 * surface rt. */
static void store_pixels(dd_surface *rt, const uint32_t *shadow, int w, int h) {
  const sgfx_bits *b = &rt->bits;
  uint32_t amask = rt->amask;
  int x, y;
  for (y = 0; y < h; y++) {
    const uint32_t *in = shadow + (long)y * w;
    uint8_t *row = b->bits + (long)y * b->pitch;
    if (is_888_32(&b->fmt)) {
      uint32_t *out = (uint32_t *)(void *)row;
      for (x = 0; x < w; x++)
        out[x] = amask == 0xFF000000UL ? in[x] : (in[x] & 0x00FFFFFFUL);
    } else if (is_565(&b->fmt) && !amask) {
      uint16_t *out = (uint16_t *)(void *)row;
      for (x = 0; x < w; x++) {
        uint32_t v = in[x];
        out[x] = (uint16_t)(((v >> 8) & 0xF800) | ((v >> 5) & 0x07E0) | ((v >> 3) & 0x001F));
      }
    } else {
      for (x = 0; x < w; x++) {
        uint32_t v = in[x];
        uint32_t p = sgfx_rgb_to_pixel(&b->fmt, b->pal, v & 0x00FFFFFFUL);
        sgfx_put_pixel(b, x, y, p | alpha_to(v >> 24, amask));
      }
    }
  }
}

/* Writes the shadow buffer of dev to its render target, when the shadow
 * has new pixels. */
void d3d_device_flush(d3d_device *dev, int present) {
  dd_surface *rt = dev->rt;
  int i;
  if (!dev->dirty || !rt)
    return;
  if (rt->bits.width == dev->sw && rt->bits.height == dev->sh && rt->bits.bits)
    store_pixels(rt, dev->shadow, dev->sw, dev->sh);
  for (i = 0; i < D3D_EXTRA_RTS; i++) {
    d3d_extra_rt *e = &dev->mrt[i];
    if (e->s && e->in_gl) {
      store_pixels(e->s, e->shadow, dev->sw, dev->sh);
      e->s->serial++;
      e->serial = e->s->serial;
    }
  }
  dev->dirty = 0;
  rt->serial++;
  dev->rt_serial = rt->serial;
  if (present && rt->dd && rt->dd->primary == rt)
    dd_present(rt->dd);
}

/* The sync function of the render target: DirectDraw will use its
 * pixels. */
static void rt_sync(dd_surface *s) {
  d3d_device *dev = (d3d_device *)s->sync_user;
  if (dev)
    d3d_device_flush(dev, 0);
}

/* Makes the shadow buffer of dev the size of the render target. Gives
 * 0 on failure. */
static int size_shadow(d3d_device *dev) {
  int w = dev->rt->bits.width, h = dev->rt->bits.height;
  uint32_t *p;
  if (dev->shadow && w == dev->sw && h == dev->sh)
    return 1;
  if (w <= 0 || h <= 0 || w > 32767 || h > 32767)
    return 0;
  p = (uint32_t *)malloc((size_t)w * (size_t)h * 4);
  if (!p)
    return 0;
  free(dev->shadow);
  dev->shadow = p;
  dev->sw = w;
  dev->sh = h;
  dev->loaded = 0;
  dev->dirty = 0;
  dev->gl_depth = NULL; /* a new size gives the depth buffer back to softgl */
  return sgl_set_buffer(dev->gl, w, h, p, w);
}

/* Gives the depth and stencil memory of the Z-buffer z for a render
 * target of w x h pixels: the depth values (sgl_depth_bits bits each),
 * then one stencil byte for each pixel. Makes it, with the far depth and
 * stencil 0, when z has none of that size. Gives NULL on failure. */
static void *z_memory(dd_surface *z, int w, int h) {
  size_t n = (size_t)w * (size_t)h, i;
  int bits = sgl_depth_bits();
  uint8_t *m;
  if (z->depth_mem && z->depth_w == w && z->depth_h == h)
    return z->depth_mem;
  m = (uint8_t *)sgfx_big_alloc(n * (size_t)(bits / 8 + 1));
  if (!m)
    return NULL;
  if (bits == 16) {
    for (i = 0; i < n; i++)
      ((uint16_t *)(void *)m)[i] = 0xFFFF;
  } else {
    for (i = 0; i < n; i++)
      ((uint32_t *)(void *)m)[i] = 0x7FFFFFFF;
  }
  memset(m + n * (size_t)(bits / 8), 0, n);
  sgfx_big_free(z->depth_mem);
  z->depth_mem = m;
  z->depth_w = w;
  z->depth_h = h;
  return m;
}

/* Points the depth and stencil buffers of softgl at the memory of the
 * Z-buffer of the render target, so that each Z-buffer keeps its values
 * after a change of the render target. Without a Z-buffer, softgl uses
 * its own buffers. */
static void bind_depth(d3d_device *dev) {
  dd_surface *z = dev->rt->zbuffer;
  uint8_t *m = z ? (uint8_t *)z_memory(z, dev->sw, dev->sh) : NULL;
  if (m == dev->gl_depth)
    return;
  if (m)
    sgl_set_depth_buffer(dev->gl, m,
                         m + (size_t)dev->sw * (size_t)dev->sh * (size_t)(sgl_depth_bits() / 8));
  else
    sgl_set_depth_buffer(dev->gl, NULL, NULL);
  dev->gl_depth = m;
}

static void prepare_extra_rts(d3d_device *dev);

/* Makes the context of dev current and makes its shadow buffer agree
 * with the render target and the extra render targets. */
int d3d_device_prepare(d3d_device *dev) {
  if (!dev->rt || !size_shadow(dev))
    return 0;
  sgl_make_current(dev->gl);
  bind_depth(dev);
  if (!dev->loaded || dev->rt_serial != dev->rt->serial) {
    DD_SYNC(dev->rt);
    if (dev->rt->sync_user == dev && dev->rt->bits.bits)
      load_pixels(dev->rt, dev->shadow, dev->sw, dev->sh);
    dev->loaded = 1;
    dev->rt_serial = dev->rt->serial;
  }
  prepare_extra_rts(dev);
  return 1;
}

/* Gives softgl the shadow buffers of the extra render targets of dev
 * (Direct3D 9 multiple render targets) that have the size of the
 * render target. Reads their pixels when they changed. */
static void prepare_extra_rts(d3d_device *dev) {
  void *bufs[D3D_EXTRA_RTS];
  long rows[D3D_EXTRA_RTS];
  int i, n = 0;
  size_t size = (size_t)dev->sw * (size_t)dev->sh;
  for (i = 0; i < D3D_EXTRA_RTS; i++) {
    d3d_extra_rt *e = &dev->mrt[i];
    e->in_gl = 0;
    if (!e->s || e->s->bits.width != dev->sw || e->s->bits.height != dev->sh || !e->s->bits.bits)
      break; /* the targets after a missing one are not used */
    if (e->size != size) {
      uint32_t *p = (uint32_t *)realloc(e->shadow, size * 4);
      if (!p)
        break;
      e->shadow = p;
      e->size = size;
      e->loaded = 0;
    }
    if (!e->loaded || e->serial != e->s->serial) {
      DD_SYNC(e->s);
      load_pixels(e->s, e->shadow, dev->sw, dev->sh);
      e->loaded = 1;
      e->serial = e->s->serial;
    }
    e->in_gl = 1;
    bufs[n] = e->shadow;
    rows[n++] = dev->sw;
  }
  sgl_set_color_buffers(dev->gl, n, bufs, rows);
}

/* Sets the extra render target i (0 to D3D_EXTRA_RTS - 1) of dev to the
 * surface s, or removes it (NULL). */
void d3d_device_set_extra_rt(d3d_device *dev, int i, dd_surface *s) {
  d3d_extra_rt *e = &dev->mrt[i];
  if (e->s == s)
    return;
  d3d_device_flush(dev, 0);
  if (e->s) {
    if (e->s->sync_user == dev) {
      e->s->sync = NULL;
      e->s->sync_user = NULL;
    }
    e->s->iface1.lpVtbl->Release(&e->s->iface1);
  }
  e->s = s;
  e->loaded = 0;
  e->in_gl = 0;
  if (s) {
    s->iface1.lpVtbl->AddRef(&s->iface1);
    DD_SYNC(s); /* the pixels of an other device */
    s->sync = rt_sync;
    s->sync_user = dev;
  }
}

/* Connects dev to the render target s. */
static void attach_rt(d3d_device *dev, dd_surface *s) {
  s->iface1.lpVtbl->AddRef(&s->iface1);
  if (s->sync_user) {
    /* An other device drew to s: get its pixels first. */
    DD_SYNC(s);
  }
  dev->rt = s;
  s->sync = rt_sync;
  s->sync_user = dev;
  dev->loaded = 0;
  dev->dirty = 0;
}

/* Disconnects dev from its render target. */
static void detach_rt(d3d_device *dev) {
  dd_surface *s = dev->rt;
  if (!s)
    return;
  d3d_device_flush(dev, 0);
  if (s->sync_user == dev) {
    s->sync = NULL;
    s->sync_user = NULL;
  }
  dev->rt = NULL;
  s->iface1.lpVtbl->Release(&s->iface1);
}

/* Clears count rectangles of the viewport vp of dev. */
HRESULT d3d_device_clear(d3d_device *dev, const D3DVIEWPORT2 *vp, DWORD count, const D3DRECT *rects,
                         DWORD flags, D3DCOLOR color) {
  return d3d_device_clear2(dev, vp, count, rects, flags, color, 1.0f, 0);
}

/* Makes the rectangle (x0, y0) to (x1, y1) smaller to the scissor
 * rectangle of Direct3D 9 when the scissor test is on. */
static void apply_scissor(const d3d_device *dev, long *x0, long *y0, long *x1, long *y1) {
  const long *s = dev->scissor;
  if (!dev->rs[SGFX_RS_SCISSORTESTENABLE])
    return;
  if (*x0 < s[0])
    *x0 = s[0];
  if (*y0 < s[1])
    *y0 = s[1];
  if (*x1 > s[2])
    *x1 = s[2];
  if (*y1 > s[3])
    *y1 = s[3];
}

/* Clears count rectangles of the viewport vp of dev, with the depth z
 * and the stencil value stencil. */
HRESULT d3d_device_clear2(d3d_device *dev, const D3DVIEWPORT2 *vp, DWORD count,
                          const D3DRECT *rects, DWORD flags, D3DCOLOR color, D3DVALUE z,
                          DWORD stencil) {
  GLbitfield mask = 0;
  GLfloat c[4];
  DWORD i;
  long vx0, vy0, vx1, vy1;
  if (!rects && count)
    return DDERR_INVALIDPARAMS;
  if (!d3d_device_prepare(dev))
    return D3DERR_INVALID_DEVICE;
  if (flags & D3DCLEAR_TARGET)
    mask |= GL_COLOR_BUFFER_BIT;
  if (flags & D3DCLEAR_ZBUFFER)
    mask |= GL_DEPTH_BUFFER_BIT;
  if (flags & D3DCLEAR_STENCIL)
    mask |= GL_STENCIL_BUFFER_BIT;
  if (!mask)
    return D3D_OK;
  color_floats(c, color);
  glClearColor(c[0], c[1], c[2], c[3]);
  glClearDepth(z < 0.0f ? 0.0 : (z > 1.0f ? 1.0 : (double)z));
  glClearStencil((GLint)stencil);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glDepthMask(GL_TRUE);
  glStencilMask(0xFFFFFFFFUL);
  glEnable(GL_SCISSOR_TEST);
  vx0 = (long)vp->dwX;
  vy0 = (long)vp->dwY;
  vx1 = vx0 + (long)vp->dwWidth;
  vy1 = vy0 + (long)vp->dwHeight;
  apply_scissor(dev, &vx0, &vy0, &vx1, &vy1);
  for (i = 0; i < count; i++) {
    long x0 = rects[i].x1, y0 = rects[i].y1, x1 = rects[i].x2, y1 = rects[i].y2;
    if (x0 < vx0)
      x0 = vx0;
    if (y0 < vy0)
      y0 = vy0;
    if (x1 > vx1)
      x1 = vx1;
    if (y1 > vy1)
      y1 = vy1;
    if (x0 >= x1 || y0 >= y1)
      continue;
    glScissor((GLint)x0, (GLint)(dev->sh - y1), (GLsizei)(x1 - x0), (GLsizei)(y1 - y0));
    glClear(mask);
  }
  glDisable(GL_SCISSOR_TEST);
  if (mask & GL_COLOR_BUFFER_BIT)
    dev->dirty = 1;
  return D3D_OK;
}

/* Gives the GL comparison of a D3DCMPFUNC. */
static GLenum gl_cmp(DWORD f) {
  switch (f) {
  case D3DCMP_NEVER:
    return GL_NEVER;
  case D3DCMP_LESS:
    return GL_LESS;
  case D3DCMP_EQUAL:
    return GL_EQUAL;
  case D3DCMP_LESSEQUAL:
    return GL_LEQUAL;
  case D3DCMP_GREATER:
    return GL_GREATER;
  case D3DCMP_NOTEQUAL:
    return GL_NOTEQUAL;
  case D3DCMP_GREATEREQUAL:
    return GL_GEQUAL;
  default:
    return GL_ALWAYS;
  }
}

/* Gives the GL blend factor of a D3DBLEND. */
static GLenum gl_blend(DWORD b) {
  switch (b) {
  case D3DBLEND_ZERO:
    return GL_ZERO;
  case D3DBLEND_SRCCOLOR:
    return GL_SRC_COLOR;
  case D3DBLEND_INVSRCCOLOR:
    return GL_ONE_MINUS_SRC_COLOR;
  case D3DBLEND_SRCALPHA:
    return GL_SRC_ALPHA;
  case D3DBLEND_INVSRCALPHA:
    return GL_ONE_MINUS_SRC_ALPHA;
  case D3DBLEND_DESTALPHA:
    return GL_DST_ALPHA;
  case D3DBLEND_INVDESTALPHA:
    return GL_ONE_MINUS_DST_ALPHA;
  case D3DBLEND_DESTCOLOR:
    return GL_DST_COLOR;
  case D3DBLEND_INVDESTCOLOR:
    return GL_ONE_MINUS_DST_COLOR;
  case D3DBLEND_SRCALPHASAT:
    return GL_SRC_ALPHA_SATURATE;
  case SGFX_BLEND_BLENDFACTOR:
    return GL_CONSTANT_COLOR;
  case SGFX_BLEND_INVBLENDFACTOR:
    return GL_ONE_MINUS_CONSTANT_COLOR;
  default:
    return GL_ONE;
  }
}

/* Gives the GL source and destination factors of the D3DBLEND values s
 * and d. D3DBLEND_BOTHSRCALPHA and D3DBLEND_BOTHINVSRCALPHA set the two
 * factors. */
static void blend_pair(DWORD s, DWORD d, GLenum *gs, GLenum *gd) {
  if (s == D3DBLEND_BOTHSRCALPHA) {
    *gs = GL_SRC_ALPHA;
    *gd = GL_ONE_MINUS_SRC_ALPHA;
  } else if (s == D3DBLEND_BOTHINVSRCALPHA) {
    *gs = GL_ONE_MINUS_SRC_ALPHA;
    *gd = GL_SRC_ALPHA;
  } else {
    *gs = gl_blend(s);
    *gd = gl_blend(d);
  }
}

/* Gives the GL blend equation of a D3DBLENDOP value (0 in DirectX 7 is
 * add). */
static GLenum gl_blendop(DWORD op) {
  switch (op) {
  case SGFX_BLENDOP_SUBTRACT:
    return GL_FUNC_SUBTRACT;
  case SGFX_BLENDOP_REVSUBTRACT:
    return GL_FUNC_REVERSE_SUBTRACT;
  case SGFX_BLENDOP_MIN:
    return GL_MIN;
  case SGFX_BLENDOP_MAX:
    return GL_MAX;
  default:
    return GL_FUNC_ADD;
  }
}

/* Gives the GL wrap mode of a D3DTEXTUREADDRESS. */
static GLenum gl_wrap(DWORD a) {
  switch (a) {
  case D3DTADDRESS_MIRROR:
    return GL_MIRRORED_REPEAT;
  case SGFX_TADDRESS_MIRRORONCE:
    return GL_MIRROR_CLAMP_TO_EDGE_EXT;
  case D3DTADDRESS_CLAMP:
    return GL_CLAMP_TO_EDGE;
  case D3DTADDRESS_BORDER:
    return GL_CLAMP_TO_BORDER;
  default:
    return GL_REPEAT;
  }
}

/* Gives the GL filter of a D3DTEXTUREFILTER. softgfx makes no mipmaps,
 * so the mipmap filters use the base level. */
static GLenum gl_filter(DWORD f) {
  switch (f) {
  case D3DFILTER_LINEAR:
  case D3DFILTER_MIPLINEAR:
  case D3DFILTER_LINEARMIPNEAREST:
  case D3DFILTER_LINEARMIPLINEAR:
    return GL_LINEAR;
  default:
    return GL_NEAREST;
  }
}

/* Gives the GL fog mode of a D3DFOGMODE. */
static GLenum gl_fog(DWORD m) {
  switch (m) {
  case D3DFOG_EXP:
    return GL_EXP;
  case D3DFOG_EXP2:
    return GL_EXP2;
  default:
    return GL_LINEAR;
  }
}

/* Copies the color c to f (3 values). */
static void rgb_of(float *f, const D3DCOLORVALUE *c) {
  f[0] = c->r;
  f[1] = c->g;
  f[2] = c->b;
}

/* Copies the vector v to f. */
static void vec_of(float *f, const D3DVECTOR *v) {
  f[0] = v->x;
  f[1] = v->y;
  f[2] = v->z;
}

/* Fills out with the lights that are on (at most D3D_MAX_LIGHTS): the
 * lights of the device in DirectX 7, else the active lights of the
 * current viewport. Gives their number. */
int d3d_device_lights(const d3d_device *dev, d3d_lightinfo *out) {
  int n = 0;
  if (dev->dx7) {
    DWORD i;
    for (i = 0; i < dev->nlights7 && n < D3D_MAX_LIGHTS; i++) {
      const d3d_light7 *e = &dev->lights7[i];
      d3d_lightinfo *o = &out[n];
      if (!e->set || !e->on)
        continue;
      o->type = e->l.dltType == D3DLIGHT_PARALLELPOINT ? D3DLIGHT_POINT : (DWORD)e->l.dltType;
      if (o->type != D3DLIGHT_POINT && o->type != D3DLIGHT_SPOT &&
          o->type != D3DLIGHT_DIRECTIONAL)
        continue;
      rgb_of(o->diffuse, &e->l.dcvDiffuse);
      rgb_of(o->specular, &e->l.dcvSpecular);
      rgb_of(o->ambient, &e->l.dcvAmbient);
      vec_of(o->pos, &e->l.dvPosition);
      vec_of(o->dir, &e->l.dvDirection);
      o->range = e->l.dvRange;
      o->falloff = e->l.dvFalloff;
      o->att[0] = e->l.dvAttenuation0;
      o->att[1] = e->l.dvAttenuation1;
      o->att[2] = e->l.dvAttenuation2;
      o->theta = e->l.dvTheta;
      o->phi = e->l.dvPhi;
      n++;
    }
  } else {
    const d3d_light *l;
    for (l = dev->cur ? dev->cur->lights : NULL; l && n < D3D_MAX_LIGHTS; l = l->next) {
      const D3DLIGHT2 *d = &l->l;
      d3d_lightinfo *o = &out[n];
      if (!(d->dwFlags & D3DLIGHT_ACTIVE) || !d->dltType)
        continue;
      o->type = (d->dltType == D3DLIGHT_PARALLELPOINT) ? D3DLIGHT_POINT
                : (d->dltType == D3DLIGHT_GLSPOT)      ? D3DLIGHT_SPOT
                                                       : (DWORD)d->dltType;
      rgb_of(o->diffuse, &d->dcvColor);
      if (d->dwFlags & D3DLIGHT_NO_SPECULAR)
        o->specular[0] = o->specular[1] = o->specular[2] = 0.0f;
      else
        rgb_of(o->specular, &d->dcvColor);
      o->ambient[0] = o->ambient[1] = o->ambient[2] = 0.0f;
      vec_of(o->pos, &d->dvPosition);
      vec_of(o->dir, &d->dvDirection);
      o->range = d->dvRange;
      o->falloff = d->dvFalloff;
      o->att[0] = d->dvAttenuation0;
      o->att[1] = d->dvAttenuation1;
      o->att[2] = d->dvAttenuation2;
      o->theta = d->dvTheta;
      o->phi = d->dvPhi;
      n++;
    }
  }
  return n;
}

/* Fills m with the material of the lights: the material of the device
 * in DirectX 7, else the material of the light state. Gives 0 when the
 * device has no material. */
int d3d_device_material(const d3d_device *dev, D3DMATERIAL7 *m) {
  const d3d_material *mat;
  if (dev->dx7) {
    *m = dev->mat7;
    return 1;
  }
  mat = d3d_material_get(dev->ls[D3DLIGHTSTATE_MATERIAL]);
  if (!mat)
    return 0;
  m->diffuse = mat->m.diffuse;
  m->ambient = mat->m.ambient;
  m->specular = mat->m.specular;
  m->emissive = mat->m.emissive;
  m->power = mat->m.power;
  return 1;
}

/* Gives the ambient light: the render state in DirectX 7, else the
 * light state. */
DWORD d3d_device_ambient(const d3d_device *dev) {
  return dev->dx7 ? dev->rs[D3DRENDERSTATE_AMBIENT] : dev->ls[D3DLIGHTSTATE_AMBIENT];
}

/* Sets the GL lights. The modelview matrix is the view matrix, because
 * D3D gives the lights in world space. */
static void set_lights(d3d_device *dev) {
  d3d_lightinfo li[D3D_MAX_LIGHTS];
  int n = d3d_device_lights(dev, li), i;
  for (i = 0; i < n; i++) {
    const d3d_lightinfo *d = &li[i];
    GLenum id = (GLenum)(GL_LIGHT0 + i);
    GLfloat col[4], pos[4];
    col[3] = 1.0f;
    glEnable(id);
    memcpy(col, d->ambient, sizeof(d->ambient));
    glLightfv(id, GL_AMBIENT, col);
    memcpy(col, d->diffuse, sizeof(d->diffuse));
    glLightfv(id, GL_DIFFUSE, col);
    memcpy(col, d->specular, sizeof(d->specular));
    glLightfv(id, GL_SPECULAR, col);
    if (d->type == D3DLIGHT_DIRECTIONAL) {
      pos[0] = -d->dir[0];
      pos[1] = -d->dir[1];
      pos[2] = -d->dir[2];
      pos[3] = 0.0f;
    } else {
      memcpy(pos, d->pos, sizeof(d->pos));
      pos[3] = 1.0f;
    }
    glLightfv(id, GL_POSITION, pos);
    if (d->type == D3DLIGHT_SPOT) {
      GLfloat cut = d->phi * 0.5f * 57.29578f;
      glLightfv(id, GL_SPOT_DIRECTION, d->dir);
      glLightf(id, GL_SPOT_CUTOFF, cut > 90.0f ? 90.0f : (cut < 0.0f ? 0.0f : cut));
      glLightf(id, GL_SPOT_EXPONENT, d->falloff > 0.0f ? 1.0f : 0.0f);
    } else {
      glLightf(id, GL_SPOT_CUTOFF, 180.0f);
    }
    if (d->type == D3DLIGHT_DIRECTIONAL ||
        (d->att[0] == 0.0f && d->att[1] == 0.0f && d->att[2] == 0.0f)) {
      glLightf(id, GL_CONSTANT_ATTENUATION, 1.0f);
      glLightf(id, GL_LINEAR_ATTENUATION, 0.0f);
      glLightf(id, GL_QUADRATIC_ATTENUATION, 0.0f);
    } else {
      glLightf(id, GL_CONSTANT_ATTENUATION, d->att[0]);
      glLightf(id, GL_LINEAR_ATTENUATION, d->att[1]);
      glLightf(id, GL_QUADRATIC_ATTENUATION, d->att[2]);
    }
  }
  for (i = n; i < D3D_MAX_LIGHTS; i++)
    glDisable((GLenum)(GL_LIGHT0 + i));
}

/* Copies the color c to the 4 floats f. */
static void rgba_of(GLfloat *f, const D3DCOLORVALUE *c) {
  f[0] = c->r;
  f[1] = c->g;
  f[2] = c->b;
  f[3] = c->a;
}

/* Sets the GL material. Gives 0 when the device has no material. */
static int set_material(d3d_device *dev) {
  D3DMATERIAL7 d;
  GLfloat c[4], amb[4];
  if (!d3d_device_material(dev, &d))
    return 0;
  rgba_of(c, &d.diffuse);
  glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, c);
  rgba_of(c, &d.ambient);
  glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, c);
  rgba_of(c, &d.emissive);
  glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, c);
  if (dev->rs[D3DRENDERSTATE_SPECULARENABLE]) {
    c[0] = d.specular.r;
    c[1] = d.specular.g;
    c[2] = d.specular.b;
  } else {
    c[0] = c[1] = c[2] = 0.0f;
  }
  c[3] = 1.0f;
  glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, c);
  glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS,
              d.power < 0.0f ? 0.0f : (d.power > 128.0f ? 128.0f : d.power));
  color_floats(amb, d3d_device_ambient(dev));
  amb[3] = 1.0f;
  glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
  return 1;
}

/* Gives the viewport of dev for drawing: the viewport of DirectX 7, the
 * current viewport, or the full render target. Gives 0 when the device
 * has no viewport for 3D vertices. */
int d3d_device_viewport(const d3d_device *dev, D3DVIEWPORT2 *vp) {
  int ok = 1;
  memset(vp, 0, sizeof(*vp));
  vp->dwSize = sizeof(*vp);
  if (dev->dx7) {
    vp->dwX = dev->vp7.dwX;
    vp->dwY = dev->vp7.dwY;
    vp->dwWidth = dev->vp7.dwWidth;
    vp->dwHeight = dev->vp7.dwHeight;
    vp->dvMinZ = dev->vp7.dvMinZ;
    vp->dvMaxZ = dev->vp7.dvMaxZ;
  } else if (dev->cur && dev->cur->set) {
    *vp = dev->cur->vp;
    return 1;
  } else {
    ok = dev->cur != NULL;
    vp->dwWidth = (DWORD)dev->sw;
    vp->dwHeight = (DWORD)dev->sh;
    vp->dvMinZ = 0.0f;
    vp->dvMaxZ = 1.0f;
  }
  vp->dvClipX = -1.0f;
  vp->dvClipY = 1.0f;
  vp->dvClipWidth = 2.0f;
  vp->dvClipHeight = 2.0f;
  return ok;
}

/* ---- Vertex formats ---- */

/* The offsets of the values of a vertex format. An offset of -1 tells
 * that the vertex does not have the value. */
typedef struct fvf_layout {
  long pos, normal, diffuse, specular;
  long tex[D3DDP_MAXTEXCOORD];
  int tex_dim[D3DDP_MAXTEXCOORD];
  int ntex;
  int nblend; /* the number of blend weights after the position */
  DWORD size;
} fvf_layout;

/* Fills the layout of the vertex format fvf. Gives 0 when the format
 * is not correct. */
static int layout_of(DWORD fvf, fvf_layout *l) {
  DWORD pos = fvf & D3DFVF_POSITION_MASK;
  long off = 0;
  int i;
  if (!pos)
    return 0;
  l->ntex = (int)((fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT);
  if (l->ntex > D3DDP_MAXTEXCOORD)
    return 0;
  l->pos = 0;
  l->nblend = 0;
  if (pos == D3DFVF_XYZ) {
    off = 12;
  } else if (pos == D3DFVF_XYZRHW) {
    off = 16;
  } else {
    l->nblend = (int)((pos - D3DFVF_XYZB1) / 2 + 1); /* the blend weights */
    off = 12 + 4 * (long)l->nblend;
  }
  l->normal = -1;
  if (fvf & D3DFVF_NORMAL) {
    l->normal = off;
    off += 12;
  }
  if (fvf & D3DFVF_RESERVED1)
    off += 4;
  l->diffuse = -1;
  if (fvf & D3DFVF_DIFFUSE) {
    l->diffuse = off;
    off += 4;
  }
  l->specular = -1;
  if (fvf & D3DFVF_SPECULAR) {
    l->specular = off;
    off += 4;
  }
  for (i = 0; i < D3DDP_MAXTEXCOORD; i++) {
    static const int dims[4] = {2, 3, 4, 1};
    l->tex[i] = -1;
    l->tex_dim[i] = 0;
    if (i >= l->ntex)
      continue;
    l->tex_dim[i] = dims[(fvf >> (16 + 2 * i)) & 3];
    l->tex[i] = off;
    off += 4 * l->tex_dim[i];
  }
  l->size = (DWORD)off;
  return 1;
}

/* Gives the size of one vertex of the format fvf, or 0. */
DWORD d3d_fvf_size(DWORD fvf) {
  fvf_layout l;
  return layout_of(fvf, &l) ? l.size : 0;
}

/* Gives the FVF code of a vertex type of DirectX 5, or 0. */
DWORD d3d_fvf_of_type(D3DVERTEXTYPE vt) {
  switch (vt) {
  case D3DVT_VERTEX:
    return D3DFVF_VERTEX;
  case D3DVT_LVERTEX:
    return D3DFVF_LVERTEX;
  case D3DVT_TLVERTEX:
    return D3DFVF_TLVERTEX;
  default:
    return 0;
  }
}

/* Gives the address at the offset off of base, or NULL when off is
 * -1. */
static const BYTE *at(const BYTE *base, long off) {
  return off < 0 ? NULL : base + off;
}

/* Fills src for count vertices of the format fvf at data. */
HRESULT d3d_vsrc_fvf(d3d_vsrc *src, DWORD fvf, const void *data, DWORD count) {
  const BYTE *b = (const BYTE *)data;
  fvf_layout l;
  int i;
  if (!layout_of(fvf, &l))
    return D3DERR_INVALIDVERTEXFORMAT;
  if (!data)
    return DDERR_INVALIDPARAMS;
  memset(src, 0, sizeof(*src));
  src->fvf = fvf;
  src->count = count;
  src->rhw = (fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW;
  src->ntex = l.ntex;
  src->pos = at(b, l.pos);
  src->normal = at(b, l.normal);
  src->diffuse = at(b, l.diffuse);
  src->specular = at(b, l.specular);
  src->pos_stride = src->normal_stride = src->diffuse_stride = src->specular_stride = l.size;
  src->nblend = l.nblend;
  src->blend = l.nblend ? b + 12 : NULL;
  src->blend_stride = l.size;
  for (i = 0; i < l.ntex; i++) {
    src->tex[i] = at(b, l.tex[i]);
    src->tex_stride[i] = l.size;
    src->tex_dim[i] = l.tex_dim[i];
  }
  return D3D_OK;
}

/* Fills src for count vertices of the format fvf in the arrays of
 * DrawPrimitiveStrided. The blend weights follow the position. */
HRESULT d3d_vsrc_strided(d3d_vsrc *src, DWORD fvf, const D3DDRAWPRIMITIVESTRIDEDDATA *d,
                         DWORD count) {
  fvf_layout l;
  int i;
  if (!layout_of(fvf, &l))
    return D3DERR_INVALIDVERTEXFORMAT;
  if (!d || !d->position.lpvData)
    return DDERR_INVALIDPARAMS;
  memset(src, 0, sizeof(*src));
  src->fvf = fvf;
  src->count = count;
  src->rhw = (fvf & D3DFVF_POSITION_MASK) == D3DFVF_XYZRHW;
  src->ntex = l.ntex;
  src->pos = (const BYTE *)d->position.lpvData;
  src->pos_stride = d->position.dwStride;
  src->nblend = l.nblend;
  src->blend = l.nblend ? src->pos + 12 : NULL;
  src->blend_stride = src->pos_stride;
  if (fvf & D3DFVF_NORMAL) {
    src->normal = (const BYTE *)d->normal.lpvData;
    src->normal_stride = d->normal.dwStride;
  }
  if (fvf & D3DFVF_DIFFUSE) {
    src->diffuse = (const BYTE *)d->diffuse.lpvData;
    src->diffuse_stride = d->diffuse.dwStride;
  }
  if (fvf & D3DFVF_SPECULAR) {
    src->specular = (const BYTE *)d->specular.lpvData;
    src->specular_stride = d->specular.dwStride;
  }
  for (i = 0; i < l.ntex; i++) {
    src->tex[i] = (const BYTE *)d->textureCoords[i].lpvData;
    src->tex_stride[i] = d->textureCoords[i].dwStride;
    src->tex_dim[i] = l.tex_dim[i];
    if (!src->tex[i])
      return DDERR_INVALIDPARAMS;
  }
  if (((fvf & D3DFVF_NORMAL) && !src->normal) || ((fvf & D3DFVF_DIFFUSE) && !src->diffuse) ||
      ((fvf & D3DFVF_SPECULAR) && !src->specular))
    return DDERR_INVALIDPARAMS;
  return D3D_OK;
}

/* ---- Texture stages ---- */

/* The state of one draw. */
typedef struct draw_ctx {
  const d3d_vsrc *src;
  int lit;          /* softgl lights the vertices */
  int color_vertex; /* lit, and the diffuse color of the vertex is the
                       diffuse color of the material */
  int nunits;       /* the texture units that are on */
  int unit_set[D3D_GL_STAGES]; /* the texture coordinates of each unit */
  int unit_all[D3D_GL_STAGES]; /* send all the values of the coordinates (a
                                  texture transform uses them) */
  int unit_dim[D3D_GL_STAGES]; /* the coordinates that the texture of the unit
                                  uses: 2, or 3 for a cube or volume texture */
  int unit_kind[D3D_GL_STAGES]; /* the target of the unit: D3DC_SH_2D,
                                   D3DC_SH_CUBE or D3DC_SH_3D */
  int blend;        /* the number of blend weights that the draw uses */
  const D3DMATRIX *bm[4]; /* the matrices of vertex blending */
} draw_ctx;

/* The softgl texture that is white: the texture of a stage that has no
 * texture. */
static GLuint white_tex;

/* Binds the white texture in the current texture unit. */
static void bind_white(void) {
  if (!white_tex) {
    static const GLubyte px[4] = {255, 255, 255, 255};
    glGenTextures(1, &white_tex);
    glBindTexture(GL_TEXTURE_2D, white_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  } else {
    glBindTexture(GL_TEXTURE_2D, white_tex);
  }
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
}

/* Gives the GL source of a texture stage argument of the stage u. */
static GLenum stage_source(DWORD arg, int u) {
  switch (arg & D3DTA_SELECTMASK) {
  case D3DTA_CURRENT:
    return u ? GL_PREVIOUS : GL_PRIMARY_COLOR;
  case D3DTA_TEXTURE:
    return GL_TEXTURE;
  case D3DTA_TFACTOR:
  case SGFX_TA_CONSTANT: /* the constant of the stage (Direct3D 9) */
    return GL_CONSTANT;
  default: /* D3DTA_DIFFUSE, and D3DTA_SPECULAR, which softgl cannot
              give to a texture stage */
    return GL_PRIMARY_COLOR;
  }
}

/* Gives 1 when an argument of the stage states t is D3DTA_CONSTANT. A
 * stage has one constant color in GL, so such a stage cannot also use
 * D3DTA_TFACTOR. */
static int uses_constant(const DWORD *t) {
  static const int args[6] = {D3DTSS_COLORARG1, D3DTSS_COLORARG2, SGFX_TSS_COLORARG0,
                              D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2, SGFX_TSS_ALPHAARG0};
  int i;
  for (i = 0; i < 6; i++)
    if ((t[args[i]] & D3DTA_SELECTMASK) == SGFX_TA_CONSTANT)
      return 1;
  return 0;
}

/* Gives the GL operand of a texture stage argument. alpha is 1 for the
 * alpha operation. */
static GLenum stage_operand(DWORD arg, int alpha) {
  int comp = (arg & D3DTA_COMPLEMENT) != 0;
  if (alpha || (arg & D3DTA_ALPHAREPLICATE))
    return comp ? GL_ONE_MINUS_SRC_ALPHA : GL_SRC_ALPHA;
  return comp ? GL_ONE_MINUS_SRC_COLOR : GL_SRC_COLOR;
}

/* Sets the color or the alpha operation (alpha is 1) of the current
 * texture unit u from the operation op with the arguments a1 and a2. */
static void stage_combine(int u, int alpha, DWORD op, DWORD a0, DWORD a1, DWORD a2) {
  GLenum func, s2 = 0, scale_name = alpha ? GL_ALPHA_SCALE : GL_RGB_SCALE;
  GLenum comb = alpha ? GL_COMBINE_ALPHA : GL_COMBINE_RGB;
  GLenum src0 = alpha ? GL_SOURCE0_ALPHA : GL_SOURCE0_RGB;
  GLenum src1 = alpha ? GL_SOURCE1_ALPHA : GL_SOURCE1_RGB;
  GLenum src2 = alpha ? GL_SOURCE2_ALPHA : GL_SOURCE2_RGB;
  GLenum opd0 = alpha ? GL_OPERAND0_ALPHA : GL_OPERAND0_RGB;
  GLenum opd1 = alpha ? GL_OPERAND1_ALPHA : GL_OPERAND1_RGB;
  GLenum opd2 = alpha ? GL_OPERAND2_ALPHA : GL_OPERAND2_RGB;
  GLfloat scale = 1.0f;
  GLenum o2 = GL_SRC_ALPHA;
  switch (op) {
  case D3DTOP_SELECTARG2:
  case D3DTOP_BUMPENVMAP:
  case D3DTOP_BUMPENVMAPLUMINANCE:
    func = GL_REPLACE;
    a1 = op == D3DTOP_SELECTARG2 ? a2 : D3DTA_CURRENT;
    break;
  case D3DTOP_SELECTARG1:
    func = GL_REPLACE;
    break;
  case D3DTOP_MODULATE2X:
    func = GL_MODULATE;
    scale = 2.0f;
    break;
  case D3DTOP_MODULATE4X:
    func = GL_MODULATE;
    scale = 4.0f;
    break;
  case D3DTOP_ADD:
  case D3DTOP_ADDSMOOTH:
  case D3DTOP_MODULATEALPHA_ADDCOLOR:
  case D3DTOP_MODULATEINVALPHA_ADDCOLOR:
    func = GL_ADD;
    break;
  case D3DTOP_ADDSIGNED:
    func = GL_ADD_SIGNED;
    break;
  case D3DTOP_ADDSIGNED2X:
    func = GL_ADD_SIGNED;
    scale = 2.0f;
    break;
  case D3DTOP_SUBTRACT:
    func = GL_SUBTRACT;
    break;
  case D3DTOP_BLENDDIFFUSEALPHA:
    func = GL_INTERPOLATE;
    s2 = GL_PRIMARY_COLOR;
    break;
  case D3DTOP_BLENDTEXTUREALPHA:
  case D3DTOP_BLENDTEXTUREALPHAPM:
    func = GL_INTERPOLATE;
    s2 = GL_TEXTURE;
    break;
  case D3DTOP_BLENDFACTORALPHA:
    func = GL_INTERPOLATE;
    s2 = GL_CONSTANT;
    break;
  case D3DTOP_BLENDCURRENTALPHA:
    func = GL_INTERPOLATE;
    s2 = u ? GL_PREVIOUS : GL_PRIMARY_COLOR;
    break;
  case D3DTOP_DOTPRODUCT3:
    func = alpha ? GL_MODULATE : GL_DOT3_RGBA;
    break;
  case SGFX_TOP_LERP:
    /* a0 * a1 + (1 - a0) * a2: GL interpolates source 0 and source 1
     * with source 2. */
    func = GL_INTERPOLATE;
    s2 = stage_source(a0, u);
    o2 = stage_operand(a0, alpha);
    break;
  case SGFX_TOP_MULTIPLYADD: {
    /* a1 + a2 * a0. GL_MODULATE_ADD_ATI gives source 0 * source 2 +
     * source 1: source 0 is a2, source 1 is a1 and source 2 is a0. */
    DWORD t = a1;
    a1 = a2;
    a2 = t;
    func = GL_MODULATE_ADD_ATI;
    s2 = stage_source(a0, u);
    o2 = stage_operand(a0, alpha);
    break;
  }
  default: /* MODULATE, PREMODULATE and the other modulate operations */
    func = GL_MODULATE;
    break;
  }
  glTexEnvi(GL_TEXTURE_ENV, comb, (GLint)func);
  glTexEnvi(GL_TEXTURE_ENV, src0, (GLint)stage_source(a1, u));
  glTexEnvi(GL_TEXTURE_ENV, opd0, (GLint)stage_operand(a1, alpha));
  glTexEnvi(GL_TEXTURE_ENV, src1, (GLint)stage_source(a2, u));
  glTexEnvi(GL_TEXTURE_ENV, opd1, (GLint)stage_operand(a2, alpha));
  if (s2) {
    glTexEnvi(GL_TEXTURE_ENV, src2, (GLint)s2);
    glTexEnvi(GL_TEXTURE_ENV, opd2, (GLint)o2);
  }
  glTexEnvf(GL_TEXTURE_ENV, scale_name, scale);
}

/* Gives the GL filter of a D3DTFG or D3DTFN value. */
static GLenum stage_filter(DWORD f) {
  return f == D3DTFG_POINT || f == 0 ? GL_NEAREST : GL_LINEAR;
}

/* Turns off the texture coordinate generation and the texture matrix
 * of all the softgl texture units. */
static void reset_texcoords(void) {
  static const GLenum gen[3] = {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R};
  int u, i;
  for (u = 0; u < D3D_GL_STAGES; u++) {
    glActiveTextureARB((GLenum)(GL_TEXTURE0_ARB + u));
    for (i = 0; i < 3; i++)
      glDisable(gen[i]);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
  }
  glMatrixMode(GL_MODELVIEW);
  glActiveTextureARB(GL_TEXTURE0_ARB);
}

/* Sets the texture coordinate generation (D3DTSS_TCI_ values of
 * D3DTSS_TEXCOORDINDEX) and the texture transform of the texture unit
 * u (the current unit), which is the stage u. set is the coordinate set
 * of the stage. Gives 1 when the transform uses all the values of the
 * coordinates of the vertices. */
static int setup_texcoords(d3d_device *dev, int u, const d3d_vsrc *src, int set) {
  static const GLenum coord[3] = {GL_S, GL_T, GL_R};
  static const GLenum gen[3] = {GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_TEXTURE_GEN_R};
  const DWORD *t = dev->tss[u];
  DWORD tci = t[D3DTSS_TEXCOORDINDEX] & 0xFFFF0000UL;
  DWORD ttf = t[D3DTSS_TEXTURETRANSFORMFLAGS];
  int count = (int)(ttf & 0xFF), dim, i, j;
  GLfloat a[16];
  const float *m;
  if (tci == D3DTSS_TCI_CAMERASPACENORMAL || tci == D3DTSS_TCI_CAMERASPACEPOSITION ||
      tci == D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR) {
    GLint mode = tci == D3DTSS_TCI_CAMERASPACENORMAL     ? GL_NORMAL_MAP
                 : tci == D3DTSS_TCI_CAMERASPACEPOSITION ? GL_EYE_LINEAR
                                                         : GL_REFLECTION_MAP;
    if (mode == GL_EYE_LINEAR) {
      /* The eye planes are the axes of camera space: the modelview
       * matrix must be the identity when they are set. */
      glMatrixMode(GL_MODELVIEW);
      glPushMatrix();
      glLoadIdentity();
    }
    for (i = 0; i < 3; i++) {
      glTexGeni(coord[i], GL_TEXTURE_GEN_MODE, mode);
      if (mode == GL_EYE_LINEAR) {
        GLfloat pl[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        pl[i] = 1.0f;
        glTexGenfv(coord[i], GL_EYE_PLANE, pl);
      }
      glEnable(gen[i]);
    }
    if (mode == GL_EYE_LINEAR)
      glPopMatrix();
    dim = 3;
  } else {
    dim = set < src->ntex ? src->tex_dim[set] : 2;
  }
  if (count < 1 || count > 4 || src->rhw)
    return 0;
  /* D3D multiplies the row vector (c0 .. c(dim-1), 1, 0 ..) by the
   * matrix. softgl gets (s, t, r, q) with q = 1 after the coordinates.
   * Move the rows so that the 1 of q meets the row of the 1 of D3D. */
  m = &dev->texm[u]._11;
  memset(a, 0, sizeof(a));
  if (dim >= 3) {
    memcpy(a, m, sizeof(a));
  } else {
    for (j = 0; j < dim; j++)
      memcpy(a + 4 * j, m + 4 * j, 4 * sizeof(float));
    memcpy(a + 12, m + 4 * dim, 4 * sizeof(float));
  }
  /* q: the last value with D3DTTFF_PROJECTED, else 1. */
  for (i = 0; i < 4; i++)
    a[4 * i + 3] = (ttf & D3DTTFF_PROJECTED) ? a[4 * i + count - 1] : (i == 3 ? 1.0f : 0.0f);
  glMatrixMode(GL_TEXTURE);
  glLoadMatrixf(a);
  glMatrixMode(GL_MODELVIEW);
  return !tci;
}

/* Gives the number of texture stages that are on: the stages before
 * the first stage with D3DTOP_DISABLE. */
static int stage_count(const d3d_device *dev) {
  int n = 0;
  while (n < D3D_NUM_STAGES && dev->tss[n][D3DTSS_COLOROP] != D3DTOP_DISABLE)
    n++;
  return n;
}

/* Turns on the texture target target (0 for none) of the current
 * texture unit, and turns off the other targets. */
static void enable_target(GLenum target) {
  static const GLenum all[3] = {GL_TEXTURE_2D, GL_TEXTURE_CUBE_MAP, GL_TEXTURE_3D};
  int i;
  for (i = 0; i < 3; i++) {
    if (all[i] == target)
      glEnable(all[i]);
    else
      glDisable(all[i]);
  }
}

/* Gives the GL minification filter of the D3DTFN value min and the
 * D3DTFP value mip, for a texture of levels mipmap levels. */
static GLenum min_filter(DWORD min, DWORD mip, int levels) {
  int lin = min != D3DTFN_POINT && min != 0;
  if (levels <= 1 || mip == D3DTFP_NONE || mip == 0)
    return lin ? GL_LINEAR : GL_NEAREST;
  if (mip == D3DTFP_POINT)
    return lin ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST;
  return lin ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
}

/* Binds the texture of Direct3D 8 or 9 x in the current texture unit,
 * with the states t of its stage. Gives the number of texture
 * coordinates that the texture uses. */
static int bind_xtex(d3dc_res *x, const DWORD *t) {
  int levels;
  GLenum target = d3dc_res_bind(x, (int)t[SGFX_TSS_SRGB], &levels);
  GLfloat border[4];
  DWORD maxlevel = t[D3DTSS_MAXMIPLEVEL];
  enable_target(target);
  glTexParameteri(target, GL_TEXTURE_MAG_FILTER, (GLint)stage_filter(t[D3DTSS_MAGFILTER]));
  glTexParameteri(target, GL_TEXTURE_MIN_FILTER,
                  (GLint)min_filter(t[D3DTSS_MINFILTER], t[D3DTSS_MIPFILTER], levels));
  glTexParameteri(target, GL_TEXTURE_WRAP_S, (GLint)gl_wrap(t[D3DTSS_ADDRESSU]));
  glTexParameteri(target, GL_TEXTURE_WRAP_T, (GLint)gl_wrap(t[D3DTSS_ADDRESSV]));
  glTexParameteri(target, GL_TEXTURE_WRAP_R, (GLint)gl_wrap(t[SGFX_TSS_ADDRESSW]));
  glTexParameteri(target, GL_TEXTURE_BASE_LEVEL,
                  (GLint)(maxlevel < (DWORD)levels ? maxlevel : (DWORD)levels - 1));
  glTexParameterf(target, GL_TEXTURE_LOD_BIAS, dw_float(t[D3DTSS_MIPMAPLODBIAS]));
  color_floats(border, t[D3DTSS_BORDERCOLOR]);
  glTexParameterfv(target, GL_TEXTURE_BORDER_COLOR, border);
  return target == GL_TEXTURE_2D ? 2 : 3;
}

/* Sets the softgl texture units from the texture stages. Gives 1 when
 * the color key of the texture of stage 0 is transparent. */
static int setup_stages(d3d_device *dev, const d3d_vsrc *src, draw_ctx *dc) {
  /* A pixel shader can sample all the stages. */
  int n = dev->ps ? D3D_GL_STAGES : stage_count(dev), u, keyed = 0;
  GLfloat factor[4];
  color_floats(factor, dev->rs[D3DRENDERSTATE_TEXTUREFACTOR]);
  if (n > D3D_GL_STAGES)
    n = D3D_GL_STAGES;
  for (u = 0; u < D3D_GL_STAGES; u++) {
    int over = (dev->unit_over >> u) & 1;
    const DWORD *t = over ? dev->unit_tss[u] : dev->tss[u];
    d3dc_res *x = over ? dev->unit_x[u] : dev->stage_x[u];
    d3d_texture *tex = dev->stage_tex[u];
    glActiveTextureARB((GLenum)(GL_TEXTURE0_ARB + u));
    dc->unit_dim[u] = 2;
    dc->unit_kind[u] = D3DC_SH_2D;
    if (u >= n) {
      enable_target(0);
      continue;
    }
    if (x) {
      int kind = x->kind;
      dc->unit_dim[u] = bind_xtex(x, t);
      dc->unit_kind[u] = kind == D3DC_CUBETEXTURE    ? D3DC_SH_CUBE
                         : kind == D3DC_VOLUMETEXTURE ? D3DC_SH_3D
                                                      : D3DC_SH_2D;
    } else if (dev->ps) {
      /* A pixel shader samples (0, 0, 0, 1) at a stage without a
       * texture. */
      enable_target(0);
      glBindTexture(GL_TEXTURE_2D, 0);
    } else if (tex) {
      enable_target(GL_TEXTURE_2D);
      GLfloat border[4];
      int k = u == 0 && dev->rs[D3DRENDERSTATE_COLORKEYENABLE] &&
              (tex->surf->ck_flags & DDCKEY_SRCBLT);
      keyed |= k;
      d3d_texture_bind(tex, k);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                      (GLint)stage_filter(t[D3DTSS_MAGFILTER]));
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                      (GLint)stage_filter(t[D3DTSS_MINFILTER]));
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLint)gl_wrap(t[D3DTSS_ADDRESSU]));
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLint)gl_wrap(t[D3DTSS_ADDRESSV]));
      color_floats(border, t[D3DTSS_BORDERCOLOR]);
      glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    } else {
      enable_target(GL_TEXTURE_2D);
      bind_white();
    }
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_POINT_SPRITE, GL_COORD_REPLACE, dev->rs[SGFX_RS_POINTSPRITEENABLE] ? GL_TRUE : GL_FALSE);
    if (uses_constant(t)) {
      GLfloat k[4];
      color_floats(k, t[SGFX_TSS_CONSTANT]);
      glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, k);
    } else {
      glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, factor);
    }
    stage_combine(u, 0, t[D3DTSS_COLOROP], t[SGFX_TSS_COLORARG0], t[D3DTSS_COLORARG1],
                  t[D3DTSS_COLORARG2]);
    stage_combine(u, 1,
                  t[D3DTSS_ALPHAOP] == D3DTOP_DISABLE ? D3DTOP_SELECTARG2 : t[D3DTSS_ALPHAOP],
                  t[SGFX_TSS_ALPHAARG0], t[D3DTSS_ALPHAARG1], t[D3DTSS_ALPHAARG2]);
    dc->unit_set[u] = (int)(t[D3DTSS_TEXCOORDINDEX] & 0xFFFF);
    dc->unit_all[u] = setup_texcoords(dev, u, src, dc->unit_set[u]);
  }
  glActiveTextureARB(GL_TEXTURE0_ARB);
  dc->nunits = n;
  return keyed;
}

/* Gives the GL operation of a D3DSTENCILOP. */
static GLenum gl_stencil_op(DWORD op) {
  switch (op) {
  case D3DSTENCILOP_ZERO:
    return GL_ZERO;
  case D3DSTENCILOP_REPLACE:
    return GL_REPLACE;
  case D3DSTENCILOP_INCRSAT:
    return GL_INCR;
  case D3DSTENCILOP_DECRSAT:
    return GL_DECR;
  case D3DSTENCILOP_INVERT:
    return GL_INVERT;
  case D3DSTENCILOP_INCR:
    return GL_INCR_WRAP;
  case D3DSTENCILOP_DECR:
    return GL_DECR_WRAP;
  default:
    return GL_KEEP;
  }
}

/* ---- Drawing ---- */

/* Sets the user clip planes of DirectX 7 (on is 1), or turns them off.
 * The modelview matrix must be the view matrix, because the planes are
 * in world space. */
static void set_clip_planes(d3d_device *dev, int on) {
  int i;
  for (i = 0; i < D3D_MAX_CLIP; i++) {
    GLenum id = (GLenum)(GL_CLIP_PLANE0 + i);
    if (on && dev->dx7 && (dev->rs[D3DRENDERSTATE_CLIPPLANEENABLE] & (1UL << i))) {
      GLdouble eq[4];
      int k;
      for (k = 0; k < 4; k++)
        eq[k] = dev->clip_plane[i][k];
      glClipPlane(id, eq);
      glEnable(id);
    } else {
      glDisable(id);
    }
  }
}

/* Gives the number of blend weights that a draw of src uses
 * (D3DRENDERSTATE_VERTEXBLEND), or 0. */
static int blend_count(const d3d_device *dev, const d3d_vsrc *src) {
  int n = (int)dev->rs[D3DRENDERSTATE_VERTEXBLEND];
  if (n < 1 || n > 3 || src->rhw)
    return 0;
  return n < src->nblend ? n : src->nblend;
}

/* Gives the GL material color that the color of the vertices replaces
 * (the material source render states of DirectX 7), or 0. */
static GLenum color_material(const d3d_device *dev) {
  const DWORD *rs = dev->rs;
  int d, a, e;
  if (!rs[D3DRENDERSTATE_COLORVERTEX])
    return 0;
  d = rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE] == D3DMCS_COLOR1;
  a = rs[D3DRENDERSTATE_AMBIENTMATERIALSOURCE] == D3DMCS_COLOR1;
  e = rs[D3DRENDERSTATE_EMISSIVEMATERIALSOURCE] == D3DMCS_COLOR1;
  if (d && a)
    return GL_AMBIENT_AND_DIFFUSE;
  if (d)
    return GL_DIFFUSE;
  if (a)
    return GL_AMBIENT;
  if (e)
    return GL_EMISSION;
  return 0;
}


/* Sets the GL state for a draw of the vertices of dc. Fills the other
 * fields of dc. */
static void setup(d3d_device *dev, draw_ctx *dc, DWORD flags) {
  const DWORD *rs = dev->rs;
  const d3d_vsrc *src = dc->src;
  D3DVIEWPORT2 vp;
  int lit = 0, keyed = 0;
  GLenum cm;
  GLint vy;
  DWORD vfog;
  float vfog_start, vfog_end, vfog_density;

  d3d_device_viewport(dev, &vp);
  vy = (GLint)(dev->sh - (long)vp.dwY - (long)vp.dwHeight);
  glEnable(GL_SCISSOR_TEST);
  {
    long x0 = (long)vp.dwX, y0 = (long)vp.dwY, x1 = x0 + (long)vp.dwWidth,
         y1 = y0 + (long)vp.dwHeight;
    apply_scissor(dev, &x0, &y0, &x1, &y1);
    glScissor((GLint)x0, (GLint)(dev->sh - y1), (GLsizei)(x1 > x0 ? x1 - x0 : 0),
              (GLsizei)(y1 > y0 ? y1 - y0 : 0));
  }

  if (dev->vs) {
    /* The vertex shader gives positions in clip space (shader.c changes
     * the z of Direct3D to the z of GL). */
    glViewport((GLint)vp.dwX, vy, (GLsizei)vp.dwWidth, (GLsizei)vp.dwHeight);
    glDepthRange(vp.dvMinZ, vp.dvMaxZ);
    set_clip_planes(dev, 0);
  } else if (src->rhw) {
    /* Screen coordinates: the center of the top-left pixel is (0, 0),
     * and z is 0 to 1. */
    glViewport(0, 0, dev->sw, dev->sh);
    glDepthRange(0.0, 1.0);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-0.5, dev->sw - 0.5, dev->sh - 0.5, -0.5, 0.0, -1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
  } else {
    /* D3D: z is 0 to w in clip space, and the clip rectangle of the
     * viewport is the full viewport. GL: z is -w to w. */
    GLfloat clip[16], zfix[16];
    float cw = vp.dvClipWidth != 0.0f ? vp.dvClipWidth : 2.0f;
    float ch = vp.dvClipHeight != 0.0f ? vp.dvClipHeight : 2.0f;
    memset(clip, 0, sizeof(clip));
    clip[0] = 2.0f / cw;
    clip[5] = 2.0f / ch;
    clip[10] = 1.0f;
    clip[12] = -(2.0f * vp.dvClipX / cw + 1.0f);
    clip[13] = 1.0f - 2.0f * vp.dvClipY / ch;
    clip[15] = 1.0f;
    memset(zfix, 0, sizeof(zfix));
    zfix[0] = zfix[5] = zfix[15] = 1.0f;
    zfix[10] = 2.0f;
    zfix[14] = -1.0f;
    glViewport((GLint)vp.dwX, vy, (GLsizei)vp.dwWidth, (GLsizei)vp.dwHeight);
    glDepthRange(vp.dvMinZ, vp.dvMaxZ);
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(clip);
    glMultMatrixf(zfix);
    glMultMatrixf(&dev->proj._11);
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(&dev->view._11);
    set_clip_planes(dev, 1);
    if ((dev->dx7 ? dev->rs[D3DRENDERSTATE_LIGHTING] != 0
                  : (src->normal && !(flags & D3DDP_DONOTLIGHT))) &&
        set_material(dev)) {
      lit = 1;
      set_lights(dev);
    }
    dc->blend = blend_count(dev, src);
    if (dc->blend) {
      /* emit transforms the vertices to world space. */
      dc->bm[0] = &dev->world;
      dc->bm[1] = &dev->worldn[0];
      dc->bm[2] = &dev->worldn[1];
      dc->bm[3] = &dev->worldn[2];
    } else {
      glMultMatrixf(&dev->world._11);
    }
  }
  if (src->rhw)
    set_clip_planes(dev, 0);
  dc->lit = lit;
  cm = 0;
  if (lit && src->diffuse) {
    if (dev->dx7)
      cm = color_material(dev);
    else if (dev->ls[D3DLIGHTSTATE_COLORVERTEX])
      cm = GL_DIFFUSE;
  }
  dc->color_vertex = cm != 0;
  if (lit) {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    if (!src->normal)
      glNormal3f(0.0f, 0.0f, 0.0f);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,
                  !dev->dx7 || rs[D3DRENDERSTATE_LOCALVIEWER] ? GL_TRUE : GL_FALSE);
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, rs[D3DRENDERSTATE_SPECULARENABLE]
                                                    ? GL_SEPARATE_SPECULAR_COLOR
                                                    : GL_SINGLE_COLOR);
    glDisable(GL_COLOR_SUM);
    if (dc->color_vertex) {
      glColorMaterial(GL_FRONT_AND_BACK, cm);
      glEnable(GL_COLOR_MATERIAL);
    } else {
      glDisable(GL_COLOR_MATERIAL);
    }
  } else {
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);
    if ((src->specular || dev->vs) && rs[D3DRENDERSTATE_SPECULARENABLE])
      glEnable(GL_COLOR_SUM);
    else
      glDisable(GL_COLOR_SUM);
  }

  /* The depth buffer. */
  if (rs[D3DRENDERSTATE_ZENABLE] && dev->rt->zbuffer) {
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(gl_cmp(rs[D3DRENDERSTATE_ZFUNC]));
    glDepthMask(rs[D3DRENDERSTATE_ZWRITEENABLE] ? GL_TRUE : GL_FALSE);
  } else {
    glDisable(GL_DEPTH_TEST);
  }

  /* The stencil buffer. */
  if (rs[D3DRENDERSTATE_STENCILENABLE]) {
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(gl_cmp(rs[D3DRENDERSTATE_STENCILFUNC]), (GLint)rs[D3DRENDERSTATE_STENCILREF],
                  (GLuint)rs[D3DRENDERSTATE_STENCILMASK]);
    glStencilOp(gl_stencil_op(rs[D3DRENDERSTATE_STENCILFAIL]),
                gl_stencil_op(rs[D3DRENDERSTATE_STENCILZFAIL]),
                gl_stencil_op(rs[D3DRENDERSTATE_STENCILPASS]));
    if (rs[SGFX_RS_TWOSIDEDSTENCILMODE]) {
      /* Direct3D 9: the counterclockwise faces, which are the front
       * faces of GL (see the cull mode), use the CCW states. */
      glStencilFuncSeparate(GL_FRONT, gl_cmp(rs[SGFX_RS_CCW_STENCILFUNC]),
                            (GLint)rs[D3DRENDERSTATE_STENCILREF],
                            (GLuint)rs[D3DRENDERSTATE_STENCILMASK]);
      glStencilOpSeparate(GL_FRONT, gl_stencil_op(rs[SGFX_RS_CCW_STENCILFAIL]),
                          gl_stencil_op(rs[SGFX_RS_CCW_STENCILZFAIL]),
                          gl_stencil_op(rs[SGFX_RS_CCW_STENCILPASS]));
    }
    glStencilMask((GLuint)rs[D3DRENDERSTATE_STENCILWRITEMASK]);
  } else {
    glDisable(GL_STENCIL_TEST);
  }

  /* Cull. The vertices of a front face are clockwise on the screen in
   * D3D; the image of softgl has the same orientation. */
  switch (rs[D3DRENDERSTATE_CULLMODE]) {
  case D3DCULL_CW:
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);
    break;
  case D3DCULL_CCW:
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    glCullFace(GL_FRONT);
    break;
  default:
    glDisable(GL_CULL_FACE);
    break;
  }

  glShadeModel(rs[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT ? GL_FLAT : GL_SMOOTH);
  switch (rs[D3DRENDERSTATE_FILLMODE]) {
  case D3DFILL_POINT:
    glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
    break;
  case D3DFILL_WIREFRAME:
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    break;
  default:
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    break;
  }

  /* The textures. */
  dc->nunits = 1;
  dc->unit_set[0] = 0;
  dc->unit_dim[0] = 2;
  reset_texcoords();
  if (dev->stage_mode) {
    keyed = setup_stages(dev, src, dc);
  } else {
    d3d_texture *tex = d3d_texture_get(rs[D3DRENDERSTATE_TEXTUREHANDLE]);
    if (tex) {
      GLenum env;
      GLfloat border[4];
      keyed = rs[D3DRENDERSTATE_COLORKEYENABLE] && (tex->surf->ck_flags & DDCKEY_SRCBLT);
      glEnable(GL_TEXTURE_2D);
      d3d_texture_bind(tex, keyed);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                      (GLint)gl_filter(rs[D3DRENDERSTATE_TEXTUREMAG]));
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                      (GLint)gl_filter(rs[D3DRENDERSTATE_TEXTUREMIN]));
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,
                      (GLint)gl_wrap(rs[D3DRENDERSTATE_TEXTUREADDRESSU]));
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,
                      (GLint)gl_wrap(rs[D3DRENDERSTATE_TEXTUREADDRESSV]));
      color_floats(border, rs[D3DRENDERSTATE_BORDERCOLOR]);
      glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
      switch (rs[D3DRENDERSTATE_TEXTUREMAPBLEND]) {
      case D3DTBLEND_DECAL:
      case D3DTBLEND_COPY:
        env = GL_REPLACE;
        break;
      case D3DTBLEND_DECALALPHA:
        env = GL_DECAL;
        break;
      case D3DTBLEND_ADD:
        env = GL_ADD;
        break;
      default:
        env = GL_MODULATE;
        break;
      }
      glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, (GLint)env);
    } else {
      glDisable(GL_TEXTURE_2D);
    }
  }

  /* The alpha test. The color key uses alpha 0 in the texture. */
  if (rs[D3DRENDERSTATE_ALPHATESTENABLE]) {
    DWORD ref = rs[D3DRENDERSTATE_ALPHAREF];
    /* DirectX 5 gives a 16.16 fixed point value; later programs give 0
     * to 255. */
    GLfloat r = ref > 255 ? (GLfloat)ref / 65536.0f : (GLfloat)ref / 255.0f;
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(gl_cmp(rs[D3DRENDERSTATE_ALPHAFUNC]), r > 1.0f ? 1.0f : r);
  } else if (keyed) {
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.0f);
  } else {
    glDisable(GL_ALPHA_TEST);
  }

  /* Blending. */
  if (rs[D3DRENDERSTATE_ALPHABLENDENABLE]) {
    GLenum s, d, sa, da, op = gl_blendop(rs[SGFX_RS_BLENDOP]), opa = op;
    GLfloat bf[4];
    blend_pair(rs[D3DRENDERSTATE_SRCBLEND], rs[D3DRENDERSTATE_DESTBLEND], &s, &d);
    sa = s;
    da = d;
    if (rs[SGFX_RS_SEPARATEALPHABLENDENABLE]) {
      blend_pair(rs[SGFX_RS_SRCBLENDALPHA], rs[SGFX_RS_DESTBLENDALPHA], &sa, &da);
      opa = gl_blendop(rs[SGFX_RS_BLENDOPALPHA]);
    }
    glEnable(GL_BLEND);
    glBlendFuncSeparate(s, d, sa, da);
    glBlendEquationSeparate(op, opa);
    color_floats(bf, rs[SGFX_RS_BLENDFACTOR]);
    glBlendColor(bf[0], bf[1], bf[2], bf[3]);
  } else {
    glDisable(GL_BLEND);
  }

  /* The color write mask, the points and the depth bias. */
  {
    DWORD m = rs[SGFX_RS_COLORWRITEENABLE];
    float ps = dw_float(rs[SGFX_RS_POINTSIZE]), pmin = dw_float(rs[SGFX_RS_POINTSIZE_MIN]),
          pmax = dw_float(rs[SGFX_RS_POINTSIZE_MAX]);
    glColorMask((m & 1) ? GL_TRUE : GL_FALSE, (m & 2) ? GL_TRUE : GL_FALSE,
                (m & 4) ? GL_TRUE : GL_FALSE, (m & 8) ? GL_TRUE : GL_FALSE);
    /* Direct3D 9: the draw writes sRGB values. */
    if (rs[SGFX_RS_SRGBWRITEENABLE])
      glEnable(GL_FRAMEBUFFER_SRGB_EXT);
    else
      glDisable(GL_FRAMEBUFFER_SRGB_EXT);
    if (ps < pmin)
      ps = pmin;
    if (ps > pmax)
      ps = pmax;
    glPointSize(ps > 0.0f ? ps : 1.0f);
    if (rs[SGFX_RS_POINTSPRITEENABLE])
      glEnable(GL_POINT_SPRITE);
    else
      glDisable(GL_POINT_SPRITE);
    if (rs[D3DRENDERSTATE_ZBIAS] || rs[SGFX_RS_DEPTHBIAS] || rs[SGFX_RS_SLOPESCALEDEPTHBIAS]) {
      /* Z bias 0 to 16 (DirectX 5 to 8): a larger bias is nearer. The
       * depth bias of Direct3D 9 is a part of the depth range: GL counts
       * it in steps of the depth buffer. */
      int bits = sgl_depth_bits();
      float step = (float)(1UL << (bits > 24 ? 24 : bits));
      glEnable(GL_POLYGON_OFFSET_FILL);
      glEnable(GL_POLYGON_OFFSET_LINE);
      glEnable(GL_POLYGON_OFFSET_POINT);
      glPolygonOffset(dw_float(rs[SGFX_RS_SLOPESCALEDEPTHBIAS]),
                      dw_float(rs[SGFX_RS_DEPTHBIAS]) * step - (GLfloat)rs[D3DRENDERSTATE_ZBIAS]);
    } else {
      glDisable(GL_POLYGON_OFFSET_FILL);
      glDisable(GL_POLYGON_OFFSET_LINE);
      glDisable(GL_POLYGON_OFFSET_POINT);
    }
  }

  /* Fog. DirectX 7 keeps the vertex fog in the render states, DirectX 5
   * in the light states. */
  if (dev->dx7) {
    vfog = rs[D3DRENDERSTATE_FOGVERTEXMODE];
    vfog_start = dw_float(rs[D3DRENDERSTATE_FOGSTART]);
    vfog_end = dw_float(rs[D3DRENDERSTATE_FOGEND]);
    vfog_density = dw_float(rs[D3DRENDERSTATE_FOGDENSITY]);
  } else {
    vfog = dev->ls[D3DLIGHTSTATE_FOGMODE];
    vfog_start = dw_float(dev->ls[D3DLIGHTSTATE_FOGSTART]);
    vfog_end = dw_float(dev->ls[D3DLIGHTSTATE_FOGEND]);
    vfog_density = dw_float(dev->ls[D3DLIGHTSTATE_FOGDENSITY]);
  }
  if (rs[D3DRENDERSTATE_FOGENABLE]) {
    GLfloat c[4];
    DWORD table = rs[D3DRENDERSTATE_FOGTABLEMODE];
    color_floats(c, rs[D3DRENDERSTATE_FOGCOLOR]);
    glEnable(GL_FOG);
    glFogfv(GL_FOG_COLOR, c);
    if (table != D3DFOG_NONE) {
      glFogi(GL_FOG_COORD_SRC, GL_FRAGMENT_DEPTH);
      glFogi(GL_FOG_MODE, (GLint)gl_fog(table));
      glFogf(GL_FOG_START, dw_float(rs[D3DRENDERSTATE_FOGTABLESTART]));
      glFogf(GL_FOG_END, dw_float(rs[D3DRENDERSTATE_FOGTABLEEND]));
      glFogf(GL_FOG_DENSITY, dw_float(rs[D3DRENDERSTATE_FOGTABLEDENSITY]));
    } else if (!src->rhw && !dev->vs && vfog != D3DFOG_NONE &&
               (dev->dx7 || lit || !src->specular)) {
      /* Vertex fog: Direct3D calculates it when it transforms (and
       * lights) the vertices. */
      glFogi(GL_FOG_COORD_SRC, GL_FRAGMENT_DEPTH);
      glFogi(GL_FOG_MODE, (GLint)gl_fog(vfog));
      glFogf(GL_FOG_START, vfog_start);
      glFogf(GL_FOG_END, vfog_end);
      glFogf(GL_FOG_DENSITY, vfog_density);
    } else if (src->specular || dev->vs) {
      /* Vertex fog: the alpha of the specular color (or the oFog of the
       * vertex shader) is the fog factor.
       * With start 1 and end 0, the linear fog factor is the fog
       * coordinate. */
      glFogi(GL_FOG_COORD_SRC, GL_FOG_COORD);
      glFogi(GL_FOG_MODE, GL_LINEAR);
      glFogf(GL_FOG_START, 1.0f);
      glFogf(GL_FOG_END, 0.0f);
    } else {
      glDisable(GL_FOG);
    }
  } else {
    glDisable(GL_FOG);
  }
}

/* Transforms the point p (w = 1) by m: the first 3 values. */
static void mul_point(float *out, const D3DMATRIX *m, const float *p) {
  const float *a = &m->_11;
  int j;
  for (j = 0; j < 3; j++)
    out[j] = p[0] * a[j] + p[1] * a[4 + j] + p[2] * a[8 + j] + a[12 + j];
}

/* Transforms the direction d (w = 0) by m. */
static void mul_dir(float *out, const D3DMATRIX *m, const float *d) {
  const float *a = &m->_11;
  int j;
  for (j = 0; j < 3; j++)
    out[j] = d[0] * a[j] + d[1] * a[4 + j] + d[2] * a[8 + j];
}

/* Blends the position p and the normal n (NULL when the vertex has no
 * normal) of the vertex i with the world matrices of dc. */
static void blend_vertex(const draw_ctx *dc, DWORD i, float *p, float *n) {
  const d3d_vsrc *s = dc->src;
  float w[4], sum = 0.0f, op[3] = {0, 0, 0}, on[3] = {0, 0, 0}, t[3];
  int j, k;
  memcpy(w, s->blend + (size_t)i * s->blend_stride, (size_t)dc->blend * 4);
  for (j = 0; j < dc->blend; j++)
    sum += w[j];
  w[dc->blend] = 1.0f - sum; /* the weight of the last matrix */
  for (j = 0; j <= dc->blend; j++) {
    mul_point(t, dc->bm[j], p);
    for (k = 0; k < 3; k++)
      op[k] += w[j] * t[k];
    if (n) {
      mul_dir(t, dc->bm[j], n);
      for (k = 0; k < 3; k++)
        on[k] += w[j] * t[k];
    }
  }
  memcpy(p, op, sizeof(op));
  if (n)
    memcpy(n, on, sizeof(on));
}

/* Reads the value of the vertex input e at p into v (4 floats). The
 * missing values are (0, 0, 0, 1). */
/* Gives the value of a 16-bit float (1 sign bit, 5 exponent bits and 10
 * fraction bits). */
static float half_float(uint16_t h) {
  int e = (h >> 10) & 0x1F;
  float m = (float)(h & 0x3FF), v;
  if (e == 0)
    v = ldexpf(m, -24); /* a denormal */
  else if (e == 31)
    v = m ? NAN : INFINITY;
  else
    v = ldexpf(m + 1024.0f, e - 25);
  return (h & 0x8000) ? -v : v;
}

static void read_input(const d3dc_elem *e, const BYTE *p, float *v) {
  int j;
  v[0] = v[1] = v[2] = 0.0f;
  v[3] = 1.0f;
  switch (e->type) {
  case 0:
  case 1:
  case 2:
  case 3: /* 1 to 4 floats */
    memcpy(v, p, (size_t)(e->type + 1) * 4);
    break;
  case 4: /* D3DCOLOR: blue, green, red, alpha in memory */
    v[0] = p[2] / 255.0f;
    v[1] = p[1] / 255.0f;
    v[2] = p[0] / 255.0f;
    v[3] = p[3] / 255.0f;
    break;
  case 5: /* UBYTE4 */
  case 8: /* UBYTE4N (Direct3D 9) */
    for (j = 0; j < 4; j++)
      v[j] = e->type == 5 ? (float)p[j] : p[j] / 255.0f;
    break;
  case 13: /* UDEC3: 3 x 10 bits, unsigned */
  case 14: { /* DEC3N: 3 x 10 bits, signed and normalized */
    uint32_t w;
    memcpy(&w, p, 4);
    for (j = 0; j < 3; j++) {
      uint32_t b = (w >> (10 * j)) & 0x3FF;
      v[j] = e->type == 13 ? (float)b : (float)((int32_t)(b << 22) >> 22) / 511.0f;
    }
    v[3] = 1.0f;
    break;
  }
  case 15: /* FLOAT16_2 */
  case 16: /* FLOAT16_4 */
    for (j = 0; j < (e->type == 15 ? 2 : 4); j++) {
      uint16_t h;
      memcpy(&h, p + 2 * j, 2);
      v[j] = half_float(h);
    }
    break;
  default: { /* SHORT2, SHORT4, and the normalized shorts of Direct3D 9 */
    int t = e->type, n = (t == 6 || t == 9 || t == 11) ? 2 : 4;
    for (j = 0; j < n && t <= 12; j++) {
      int16_t a;
      uint16_t b;
      memcpy(&a, p + 2 * j, 2);
      memcpy(&b, p + 2 * j, 2);
      if (t <= 7)
        v[j] = (float)a;
      else if (t <= 10)
        v[j] = a / 32767.0f;
      else
        v[j] = b / 65535.0f;
    }
    break;
  }
  }
}

/* Sends the vertex i of a draw with a vertex shader: the values of the
 * input registers. The attribute 0 goes last, because it makes the
 * vertex. */
static void emit_in(const d3d_vsrc *s, DWORD i) {
  float v[4], v0[4] = {0.0f, 0.0f, 0.0f, 1.0f};
  int k;
  for (k = 0; k < s->nin; k++) {
    const d3dc_elem *e = &s->in[k];
    read_input(e, e->data + (size_t)i * e->stride, e->index ? v : v0);
    if (e->index)
      glVertexAttrib4fvARB((GLuint)e->index, v);
  }
  glVertexAttrib4fvARB(0, v0);
}

/* Sends the vertex i of the draw dc to softgl. */
static void emit(const draw_ctx *dc, DWORD i) {
  const d3d_vsrc *s = dc->src;
  float p[4], n[3];
  int u;
  if (s->in) {
    emit_in(s, i);
    return;
  }
  memcpy(p, s->pos + (size_t)i * s->pos_stride, s->rhw ? 16 : 12);
  if (s->normal)
    memcpy(n, s->normal + (size_t)i * s->normal_stride, sizeof(n));
  if (dc->blend)
    blend_vertex(dc, i, p, s->normal ? n : NULL);
  if (s->normal)
    glNormal3f(n[0], n[1], n[2]);
  if (s->diffuse) {
    DWORD c;
    memcpy(&c, s->diffuse + (size_t)i * s->diffuse_stride, sizeof(c));
    if (!dc->lit || dc->color_vertex)
      glColor4ub((GLubyte)(c >> 16), (GLubyte)(c >> 8), (GLubyte)c, (GLubyte)(c >> 24));
  } else if (!dc->lit) {
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
  }
  if (s->specular) {
    DWORD c;
    memcpy(&c, s->specular + (size_t)i * s->specular_stride, sizeof(c));
    glSecondaryColor3ub((GLubyte)(c >> 16), (GLubyte)(c >> 8), (GLubyte)c);
    glFogCoordf((GLfloat)((c >> 24) & 0xFF) / 255.0f);
  }
  for (u = 0; u < dc->nunits; u++) {
    int set = dc->unit_set[u];
    float t[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    if (set < s->ntex) {
      int dim = s->tex_dim[set];
      if (!dc->unit_all[u] && dim > dc->unit_dim[u])
        dim = dc->unit_dim[u];
      memcpy(t, s->tex[set] + (size_t)i * s->tex_stride[set], (size_t)dim * 4);
    }
    if (u == 0)
      glTexCoord4f(t[0], t[1], t[2], t[3]);
    else
      glMultiTexCoord4fARB((GLenum)(GL_TEXTURE0_ARB + u), t[0], t[1], t[2], t[3]);
  }
  if (s->rhw) {
    float w = p[3] != 0.0f ? 1.0f / p[3] : 1.0f;
    glVertex4f(p[0] * w, p[1] * w, p[2] * w, w);
  } else {
    glVertex3f(p[0], p[1], p[2]);
  }
}

/* Gives the key of the program of the vertex shader of a draw. */
static uint32_t vs_key(const d3d_device *dev) {
  if (glIsEnabled(GL_FOG) && dev->rs[D3DRENDERSTATE_FOGTABLEMODE] != D3DFOG_NONE)
    return D3DC_SH_FOGW;
  return 0;
}

/* Gives the key of the program of the pixel shader of a draw: the
 * texture targets (shader model 1) and the fog. */
static uint32_t ps_key(const d3d_device *dev, const draw_ctx *dc) {
  uint32_t key = 0;
  int u;
  if (!d3dc_shader_glsl(dev->ps))
    for (u = 0; u < D3D_GL_STAGES; u++) {
      key |= (uint32_t)dc->unit_kind[u] << (3 * u);
      if (dev->tss[u][D3DTSS_TEXTURETRANSFORMFLAGS] & D3DTTFF_PROJECTED)
        key |= (uint32_t)D3DC_SH_PROJ << (3 * u);
    }
  if (glIsEnabled(GL_FOG)) {
    GLint mode = GL_LINEAR;
    glGetIntegerv(GL_FOG_MODE, &mode);
    key |= (uint32_t)(mode == GL_LINEAR ? 1 : mode == GL_EXP ? 2 : 3) << D3DC_SH_FOG_SHIFT;
  }
  return key;
}

/* Sends the constants of a stage to the uniforms of a GLSL program:
 * n float constants c, the integer constants i and the boolean
 * constants b (NULL gives zeros). */
static void glsl_consts(int lc, int li, int lb, int n, const float *c, UINT nc, const int *i,
                        const int *b) {
  static const GLint zero[64];
  if (lc >= 0 && n > 0) {
    if (c && nc)
      glUniform4fv(lc, (GLsizei)(n < (int)nc ? n : (int)nc), c);
  }
  if (li >= 0)
    glUniform4iv(li, 16, i ? (const GLint *)i : zero);
  if (lb >= 0)
    glUniform1iv(lb, 16, b ? (const GLint *)b : zero);
}

/* Turns on the GLSL program of the shaders of shader model 2 and 3 of
 * a draw, with its uniforms. Gives 0 when softgl does not accept it. */
static int setup_glsl(d3d_device *dev, uint32_t vkey, uint32_t pkey) {
  const d3dc_glsl_link *l = d3dc_glsl_program(dev->vs, vkey, dev->ps, pkey);
  if (!l)
    return 0;
  glUseProgram(l->prog);
  dev->glsl_on = 1;
  glsl_consts(l->vc, l->vi, l->vb, l->nvc, dev->vsc, dev->nvsc, dev->vsi, dev->vsb);
  glsl_consts(l->pc, l->pi, l->pb, l->npc, dev->psc, dev->npsc, dev->psi, dev->psb);
  if (l->rth >= 0)
    glUniform1f(l->rth, (GLfloat)dev->sh);
  return 1;
}

/* Turns on the programs of the shaders of Direct3D 8 and 9 for a draw
 * (after setup): ARB programs for shader model 1, a GLSL program for
 * shader model 2 and 3. Gives 0 when softgl does not accept a
 * program. */
static int setup_progs(d3d_device *dev, const draw_ctx *dc) {
  int gv = d3dc_shader_glsl(dev->vs), gp = d3dc_shader_glsl(dev->ps);
  uint32_t vkey = vs_key(dev), pkey = dev->ps ? ps_key(dev, dc) : 0;
  GLuint prog;
  UINT i;
  int u;
  if (dev->vs) {
    if (!gv) {
      prog = d3dc_shader_program(dev->vs, vkey);
      if (!prog)
        return 0;
      glBindProgramARB(GL_VERTEX_PROGRAM_ARB, prog);
      for (i = 0; i < dev->nvsc; i++)
        glProgramEnvParameter4fvARB(GL_VERTEX_PROGRAM_ARB, i, dev->vsc + 4 * i);
      glEnable(GL_VERTEX_PROGRAM_ARB);
    }
    if (d3dc_shader_flags(dev->vs) & D3DC_SH_PSIZE)
      glEnable(GL_VERTEX_PROGRAM_POINT_SIZE_ARB);
    else
      glDisable(GL_VERTEX_PROGRAM_POINT_SIZE_ARB);
  }
  if (dev->ps && !gp) {
    prog = d3dc_shader_program(dev->ps, pkey);
    if (!prog) {
      glDisable(GL_VERTEX_PROGRAM_ARB);
      return 0;
    }
    glBindProgramARB(GL_FRAGMENT_PROGRAM_ARB, prog);
    for (i = 0; i < dev->npsc; i++)
      glProgramEnvParameter4fvARB(GL_FRAGMENT_PROGRAM_ARB, i, dev->psc + 4 * i);
    /* The bump matrices (8 + n) and the luminance values (16 + n). */
    for (u = 0; u < D3D_GL_STAGES; u++) {
      const DWORD *t = dev->tss[u];
      GLfloat m[4], l[4] = {0.0f, 0.0f, 0.0f, 0.0f};
      for (i = 0; i < 4; i++)
        m[i] = dw_float(t[D3DTSS_BUMPENVMAT00 + i]);
      l[0] = dw_float(t[D3DTSS_BUMPENVLSCALE]);
      l[1] = dw_float(t[D3DTSS_BUMPENVLOFFSET]);
      glProgramEnvParameter4fvARB(GL_FRAGMENT_PROGRAM_ARB, 8 + (GLuint)u, m);
      glProgramEnvParameter4fvARB(GL_FRAGMENT_PROGRAM_ARB, 16 + (GLuint)u, l);
    }
    glEnable(GL_FRAGMENT_PROGRAM_ARB);
  }
  if ((gv || gp) && !setup_glsl(dev, vkey, pkey)) {
    glDisable(GL_VERTEX_PROGRAM_ARB);
    glDisable(GL_FRAGMENT_PROGRAM_ARB);
    return 0;
  }
  return 1;
}

/* Gives the index i of the indices idx of isize bytes (2 or 4). */
static DWORD idx_at(const void *idx, int isize, DWORD i) {
  return isize == 4 ? ((const uint32_t *)idx)[i] : (DWORD)((const WORD *)idx)[i];
}

/* Gives the vertex i of a draw. */
#define VTX(i) (idx ? idx_at(idx, isize, i) : (DWORD)(i))

/* Draws a primitive of the vertices src. idx is NULL for vertices that
 * are not indexed. */
HRESULT d3d_device_draw_src(d3d_device *dev, D3DPRIMITIVETYPE pt, const d3d_vsrc *src,
                            const WORD *idx, DWORD nidx, DWORD flags) {
  return d3d_device_draw_ix(dev, pt, src, idx, 2, nidx, flags);
}

/* Draws a primitive of the vertices src with indices of isize bytes (2
 * or 4). idx is NULL for vertices that are not indexed. */
HRESULT d3d_device_draw_ix(d3d_device *dev, D3DPRIMITIVETYPE pt, const d3d_vsrc *src,
                           const void *idx, int isize, DWORD nidx, DWORD flags) {
  DWORD n = idx ? nidx : src->count, i, prims = 0;
  draw_ctx dc;
  int flat;
  if (pt < D3DPT_POINTLIST || pt > D3DPT_TRIANGLEFAN)
    return D3DERR_INVALIDPRIMITIVETYPE;
  if (idx) {
    for (i = 0; i < nidx; i++)
      if (idx_at(idx, isize, i) >= src->count)
        return DDERR_INVALIDPARAMS;
  }
  if (!n)
    return D3D_OK;
  if (!src->rhw && !dev->dx7 && !dev->cur)
    return D3DERR_NOCURRENTVIEWPORT;
  if (!d3d_device_prepare(dev))
    return D3DERR_INVALID_DEVICE;
  memset(&dc, 0, sizeof(dc));
  dc.src = src;
  setup(dev, &dc, flags);
  if ((dev->vs || dev->ps) && !setup_progs(dev, &dc)) {
    glDisable(GL_SCISSOR_TEST);
    return DDERR_INVALIDPARAMS;
  }
  flat = dev->rs[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT;
  switch (pt) {
  case D3DPT_POINTLIST:
    glBegin(GL_POINTS);
    for (i = 0; i < n; i++)
      emit(&dc, VTX(i));
    glEnd();
    dev->stats.dwPointsDrawn += n;
    break;
  case D3DPT_LINELIST:
  case D3DPT_LINESTRIP:
    /* GL uses the last vertex of a flat line, D3D the first. */
    glBegin(GL_LINES);
    for (i = 0; i + 1 < n; i += pt == D3DPT_LINELIST ? 2 : 1) {
      emit(&dc, VTX(flat ? i + 1 : i));
      emit(&dc, VTX(flat ? i : i + 1));
      prims++;
    }
    glEnd();
    dev->stats.dwLinesDrawn += prims;
    break;
  default:
    if (flat) {
      /* GL uses the last vertex of a flat triangle, D3D the first. Turn
       * each triangle so that its first vertex is last, which keeps the
       * order of the vertices around the triangle. */
      glBegin(GL_TRIANGLES);
      if (pt == D3DPT_TRIANGLELIST) {
        for (i = 0; i + 2 < n; i += 3) {
          emit(&dc, VTX(i + 1));
          emit(&dc, VTX(i + 2));
          emit(&dc, VTX(i));
          prims++;
        }
      } else if (pt == D3DPT_TRIANGLESTRIP) {
        for (i = 0; i + 2 < n; i++) {
          if (i & 1) {
            emit(&dc, VTX(i + 2));
            emit(&dc, VTX(i + 1));
          } else {
            emit(&dc, VTX(i + 1));
            emit(&dc, VTX(i + 2));
          }
          emit(&dc, VTX(i));
          prims++;
        }
      } else {
        for (i = 1; i + 1 < n; i++) {
          emit(&dc, VTX(i + 1));
          emit(&dc, VTX(0));
          emit(&dc, VTX(i));
          prims++;
        }
      }
      glEnd();
    } else {
      glBegin(pt == D3DPT_TRIANGLELIST
                  ? GL_TRIANGLES
                  : (pt == D3DPT_TRIANGLESTRIP ? GL_TRIANGLE_STRIP : GL_TRIANGLE_FAN));
      for (i = 0; i < n; i++)
        emit(&dc, VTX(i));
      glEnd();
      prims = pt == D3DPT_TRIANGLELIST ? n / 3 : (n >= 3 ? n - 2 : 0);
    }
    dev->stats.dwTrianglesDrawn += prims;
    break;
  }
  if (dev->vs || dev->ps) {
    glDisable(GL_VERTEX_PROGRAM_ARB);
    glDisable(GL_FRAGMENT_PROGRAM_ARB);
    if (dev->glsl_on) {
      glUseProgram(0);
      dev->glsl_on = 0;
    }
  }
  glDisable(GL_FRAMEBUFFER_SRGB_EXT);
  glDisable(GL_SCISSOR_TEST);
  dev->stats.dwVerticesProcessed += n;
  dev->dirty = 1;
  return D3D_OK;
}

/* Draws a primitive of vertices of a type of DirectX 5. idx is NULL
 * for vertices that are not indexed. */
static HRESULT draw(d3d_device *dev, D3DPRIMITIVETYPE pt, D3DVERTEXTYPE vt, const BYTE *verts,
                    DWORD nverts, const WORD *idx, DWORD nidx, DWORD flags) {
  d3d_vsrc src;
  DWORD fvf = d3d_fvf_of_type(vt);
  if (!fvf)
    return D3DERR_INVALIDVERTEXTYPE;
  if (pt < D3DPT_POINTLIST || pt > D3DPT_TRIANGLEFAN)
    return D3DERR_INVALIDPRIMITIVETYPE;
  if (!verts || (idx == NULL && nidx))
    return DDERR_INVALIDPARAMS;
  d3d_vsrc_fvf(&src, fvf, verts, nverts);
  return d3d_device_draw_src(dev, pt, &src, idx, nidx, flags);
}

static void default_stages(d3d_device *dev);

/* Sets the default render states and light states of DirectX 5. */
static void default_states(d3d_device *dev) {
  DWORD *rs = dev->rs;
  int i;
  memset(rs, 0, sizeof(dev->rs));
  rs[D3DRENDERSTATE_TEXTUREADDRESS] = D3DTADDRESS_WRAP;
  rs[D3DRENDERSTATE_TEXTUREADDRESSU] = D3DTADDRESS_WRAP;
  rs[D3DRENDERSTATE_TEXTUREADDRESSV] = D3DTADDRESS_WRAP;
  rs[D3DRENDERSTATE_TEXTUREPERSPECTIVE] = TRUE;
  rs[D3DRENDERSTATE_ZENABLE] = dev->rt->zbuffer ? TRUE : FALSE;
  rs[D3DRENDERSTATE_FILLMODE] = D3DFILL_SOLID;
  rs[D3DRENDERSTATE_SHADEMODE] = D3DSHADE_GOURAUD;
  rs[D3DRENDERSTATE_ROP2] = 13; /* R2_COPYPEN */
  rs[D3DRENDERSTATE_PLANEMASK] = 0xFFFFFFFFUL;
  rs[D3DRENDERSTATE_ZWRITEENABLE] = TRUE;
  rs[D3DRENDERSTATE_LASTPIXEL] = TRUE;
  rs[D3DRENDERSTATE_TEXTUREMAG] = D3DFILTER_NEAREST;
  rs[D3DRENDERSTATE_TEXTUREMIN] = D3DFILTER_NEAREST;
  rs[D3DRENDERSTATE_SRCBLEND] = D3DBLEND_ONE;
  rs[D3DRENDERSTATE_DESTBLEND] = D3DBLEND_ZERO;
  rs[D3DRENDERSTATE_TEXTUREMAPBLEND] = D3DTBLEND_MODULATE;
  rs[D3DRENDERSTATE_CULLMODE] = D3DCULL_CCW;
  rs[D3DRENDERSTATE_ZFUNC] = D3DCMP_LESSEQUAL;
  rs[D3DRENDERSTATE_ALPHAFUNC] = D3DCMP_ALWAYS;
  rs[D3DRENDERSTATE_SPECULARENABLE] = TRUE;
  rs[D3DRENDERSTATE_FOGTABLEMODE] = D3DFOG_NONE;
  rs[D3DRENDERSTATE_FOGTABLESTART] = float_dw(0.0f);
  rs[D3DRENDERSTATE_FOGTABLEEND] = float_dw(1.0f);
  rs[D3DRENDERSTATE_FOGTABLEDENSITY] = float_dw(1.0f);
  rs[D3DRENDERSTATE_STENCILFAIL] = D3DSTENCILOP_KEEP;
  rs[D3DRENDERSTATE_STENCILZFAIL] = D3DSTENCILOP_KEEP;
  rs[D3DRENDERSTATE_STENCILPASS] = D3DSTENCILOP_KEEP;
  rs[D3DRENDERSTATE_STENCILFUNC] = D3DCMP_ALWAYS;
  rs[D3DRENDERSTATE_STENCILMASK] = 0xFFFFFFFFUL;
  rs[D3DRENDERSTATE_STENCILWRITEMASK] = 0xFFFFFFFFUL;
  rs[D3DRENDERSTATE_TEXTUREFACTOR] = 0xFFFFFFFFUL;
  /* DirectX 7. */
  rs[D3DRENDERSTATE_CLIPPING] = TRUE;
  rs[D3DRENDERSTATE_LIGHTING] = TRUE;
  rs[D3DRENDERSTATE_COLORVERTEX] = TRUE;
  rs[D3DRENDERSTATE_LOCALVIEWER] = TRUE;
  rs[D3DRENDERSTATE_FOGVERTEXMODE] = D3DFOG_NONE;
  rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE] = D3DMCS_COLOR1;
  rs[D3DRENDERSTATE_SPECULARMATERIALSOURCE] = D3DMCS_COLOR2;
  rs[D3DRENDERSTATE_AMBIENTMATERIALSOURCE] = D3DMCS_MATERIAL;
  rs[D3DRENDERSTATE_EMISSIVEMATERIALSOURCE] = D3DMCS_MATERIAL;
  /* Direct3D 8 and 9. */
  rs[SGFX_RS_POINTSIZE] = float_dw(1.0f);
  rs[SGFX_RS_POINTSIZE_MIN] = float_dw(1.0f);
  rs[SGFX_RS_POINTSCALE_A] = float_dw(1.0f);
  rs[SGFX_RS_MULTISAMPLEANTIALIAS] = TRUE;
  rs[SGFX_RS_MULTISAMPLEMASK] = 0xFFFFFFFFUL;
  rs[SGFX_RS_PATCHSEGMENTS] = float_dw(1.0f);
  rs[SGFX_RS_POINTSIZE_MAX] = float_dw(64.0f);
  rs[SGFX_RS_COLORWRITEENABLE] = 0xF;
  rs[SGFX_RS_BLENDOP] = SGFX_BLENDOP_ADD;
  rs[SGFX_RS_POSITIONORDER] = 3; /* D3DORDER_CUBIC */
  rs[SGFX_RS_NORMALORDER] = 1;   /* D3DORDER_LINEAR */
  rs[SGFX_RS_MINTESSELLATIONLEVEL] = float_dw(1.0f);
  rs[SGFX_RS_MAXTESSELLATIONLEVEL] = float_dw(1.0f);
  rs[SGFX_RS_CCW_STENCILFAIL] = D3DSTENCILOP_KEEP;
  rs[SGFX_RS_CCW_STENCILZFAIL] = D3DSTENCILOP_KEEP;
  rs[SGFX_RS_CCW_STENCILPASS] = D3DSTENCILOP_KEEP;
  rs[SGFX_RS_CCW_STENCILFUNC] = D3DCMP_ALWAYS;
  rs[SGFX_RS_COLORWRITEENABLE1] = 0xF;
  rs[SGFX_RS_COLORWRITEENABLE1 + 1] = 0xF;
  rs[SGFX_RS_COLORWRITEENABLE1 + 2] = 0xF;
  rs[SGFX_RS_BLENDFACTOR] = 0xFFFFFFFFUL;
  rs[SGFX_RS_SRCBLENDALPHA] = D3DBLEND_ONE;
  rs[SGFX_RS_DESTBLENDALPHA] = D3DBLEND_ZERO;
  rs[SGFX_RS_BLENDOPALPHA] = SGFX_BLENDOP_ADD;
  for (i = 0; i < D3D_NUM_LS; i++)
    dev->ls[i] = 0;
  dev->ls[D3DLIGHTSTATE_COLORMODEL] = D3DCOLOR_RGB;
  dev->ls[D3DLIGHTSTATE_FOGMODE] = D3DFOG_NONE;
  dev->ls[D3DLIGHTSTATE_FOGSTART] = float_dw(0.0f);
  dev->ls[D3DLIGHTSTATE_FOGEND] = float_dw(1.0f);
  dev->ls[D3DLIGHTSTATE_FOGDENSITY] = float_dw(1.0f);
  dev->ls[D3DLIGHTSTATE_COLORVERTEX] = TRUE;
  default_stages(dev);
}

/* The methods of IDirect3DDevice2. */

static HRESULT STDMETHODCALLTYPE dev_QueryInterface(IDirect3DDevice2 FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  d3d_device *dev = DEV(This);
  const GUID *g = (const GUID *)riid;
  if (!ppv)
    return E_POINTER;
  if (d3d_guid_equal(g, &iid_unknown) || d3d_guid_equal(g, &IID_IDirect3DDevice2)) {
    dev->ref++;
    *ppv = &dev->iface;
    return D3D_OK;
  }
  if (d3d_guid_equal(g, &IID_IDirect3DDevice)) {
    dev->ref++;
    *ppv = &dev->iface1;
    return D3D_OK;
  }
  if (d3d_guid_equal(g, &IID_IDirect3DDevice3)) {
    dev->ref++;
    *ppv = &dev->iface3;
    return D3D_OK;
  }
  if (dev->dx7 && d3d_guid_equal(g, &IID_IDirect3DDevice7)) {
    dev->ref++;
    *ppv = &dev->iface7;
    return D3D_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference to the object. */
static ULONG STDMETHODCALLTYPE dev_AddRef(IDirect3DDevice2 FAR *This) {
  return ++DEV(This)->ref;
}

/* Removes a reference. After the last one, writes the pixels to the
 * render target and frees the device. */
static ULONG STDMETHODCALLTYPE dev_Release(IDirect3DDevice2 FAR *This) {
  d3d_device *dev = DEV(This);
  ULONG r = --dev->ref;
  int i;
  if (r)
    return r;
  for (i = 0; i < D3D_NUM_STAGES; i++) {
    d3d_device_set_texture(dev, (DWORD)i, NULL);
    d3dc_res_ref(dev->stage_x[i], 0);
    dev->stage_x[i] = NULL;
  }
  while (dev->vps)
    d3d_viewport_detach(dev->vps);
  for (i = 0; i < D3D_EXTRA_RTS; i++) {
    d3d_device_set_extra_rt(dev, i, NULL);
    free(dev->mrt[i].shadow);
  }
  detach_rt(dev);
  if (sgl_get_current() == dev->gl)
    sgl_make_current(NULL);
  sgl_destroy_context(dev->gl);
  free(dev->shadow);
  free(dev->begin_verts);
  free(dev->begin_idx);
  free(dev->mats);
  free(dev->mat_used);
  free(dev->tlv);
  d3d_sblock_free_all(dev);
  free(dev->lights7);
  dev->d3d->iface.lpVtbl->Release(&dev->d3d->iface);
  free(dev);
  return 0;
}

/* Gives the HAL and the software descriptions of the device. */
static HRESULT STDMETHODCALLTYPE dev_GetCaps(IDirect3DDevice2 FAR *This, LPD3DDEVICEDESC hw,
                                             LPD3DDEVICEDESC hel) {
  D3DDEVICEDESC d;
  DWORD size;
  (void)This;
  if (!hw || !hel)
    return DDERR_INVALIDPARAMS;
  d3d_device_desc(&d, 1);
  size = hw->dwSize < sizeof(d) ? hw->dwSize : (DWORD)sizeof(d);
  if (size < sizeof(DWORD))
    return DDERR_INVALIDPARAMS;
  memcpy((BYTE *)hw + sizeof(DWORD), (BYTE *)&d + sizeof(DWORD), size - sizeof(DWORD));
  size = hel->dwSize < sizeof(d) ? hel->dwSize : (DWORD)sizeof(d);
  if (size < sizeof(DWORD))
    return DDERR_INVALIDPARAMS;
  memcpy((BYTE *)hel + sizeof(DWORD), (BYTE *)&d + sizeof(DWORD), size - sizeof(DWORD));
  return D3D_OK;
}

/* Changes the handles of two textures. */
static HRESULT STDMETHODCALLTYPE dev_SwapTextureHandles(IDirect3DDevice2 FAR *This,
                                                        LPDIRECT3DTEXTURE2 a, LPDIRECT3DTEXTURE2 b) {
  d3d_texture *ta = d3d_texture_from(a), *tb = d3d_texture_from(b);
  D3DTEXTUREHANDLE h;
  (void)This;
  if (!ta || !tb)
    return DDERR_INVALIDPARAMS;
  h = ta->handle;
  ta->handle = tb->handle;
  tb->handle = h;
  d3d_texture_rehandle(ta);
  d3d_texture_rehandle(tb);
  return D3D_OK;
}

/* Gives the statistics of the device. */
static HRESULT STDMETHODCALLTYPE dev_GetStats(IDirect3DDevice2 FAR *This, LPD3DSTATS s) {
  d3d_device *dev = DEV(This);
  DWORD size;
  if (!s || s->dwSize < sizeof(DWORD))
    return DDERR_INVALIDPARAMS;
  size = s->dwSize < sizeof(*s) ? s->dwSize : (DWORD)sizeof(*s);
  dev->stats.dwSize = sizeof(dev->stats);
  memcpy((BYTE *)s + sizeof(DWORD), (BYTE *)&dev->stats + sizeof(DWORD), size - sizeof(DWORD));
  return D3D_OK;
}

/* Adds a viewport to the device. */
static HRESULT STDMETHODCALLTYPE dev_AddViewport(IDirect3DDevice2 FAR *This,
                                                 LPDIRECT3DVIEWPORT2 v) {
  d3d_device *dev = DEV(This);
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp)
    return DDERR_INVALIDPARAMS;
  if (vp->dev == dev)
    return D3D_OK;
  if (vp->dev)
    d3d_viewport_detach(vp);
  vp->iface.lpVtbl->AddRef(&vp->iface);
  vp->dev = dev;
  vp->next = dev->vps;
  dev->vps = vp;
  return D3D_OK;
}

/* Removes a viewport from the device. */
static HRESULT STDMETHODCALLTYPE dev_DeleteViewport(IDirect3DDevice2 FAR *This,
                                                    LPDIRECT3DVIEWPORT2 v) {
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp || vp->dev != DEV(This))
    return DDERR_INVALIDPARAMS;
  d3d_viewport_detach(vp);
  return D3D_OK;
}

/* Gives a viewport of the list of the device. */
static HRESULT STDMETHODCALLTYPE dev_NextViewport(IDirect3DDevice2 FAR *This,
                                                  LPDIRECT3DVIEWPORT2 ref,
                                                  LPDIRECT3DVIEWPORT2 FAR *out, DWORD flags) {
  d3d_device *dev = DEV(This);
  d3d_viewport *vp = NULL, *r;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (flags & D3DNEXT_HEAD) {
    vp = dev->vps;
  } else if (flags & D3DNEXT_TAIL) {
    for (vp = dev->vps; vp && vp->next; vp = vp->next)
      ;
  } else {
    r = d3d_viewport_from(ref);
    if (!r || r->dev != dev)
      return DDERR_INVALIDPARAMS;
    vp = r->next;
  }
  if (!vp)
    return D3DERR_NOVIEWPORTS;
  vp->iface.lpVtbl->AddRef(&vp->iface);
  *out = &vp->iface;
  return D3D_OK;
}

/* Calls cb for each texture format: 5-6-5, 5-5-5, 1-5-5-5, 4-4-4-4,
 * 8-8-8-8, 8-8-8 and 8-bit indexed. */
static HRESULT STDMETHODCALLTYPE dev_EnumTextureFormats(IDirect3DDevice2 FAR *This,
                                                       LPD3DENUMTEXTUREFORMATSCALLBACK cb,
                                                       LPVOID ctx) {
  static const DWORD fmts[7][5] = {
      /* bits, red, green, blue, alpha */
      {16, 0xF800, 0x07E0, 0x001F, 0},
      {16, 0x7C00, 0x03E0, 0x001F, 0},
      {16, 0x7C00, 0x03E0, 0x001F, 0x8000},
      {16, 0x0F00, 0x00F0, 0x000F, 0xF000},
      {32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000UL},
      {32, 0xFF0000, 0xFF00, 0xFF, 0},
      {8, 0, 0, 0, 0},
  };
  DDSURFACEDESC d;
  int i;
  (void)This;
  if (!cb)
    return DDERR_INVALIDPARAMS;
  for (i = 0; i < 7; i++) {
    memset(&d, 0, sizeof(d));
    d.dwSize = sizeof(d);
    d.dwFlags = DDSD_CAPS | DDSD_PIXELFORMAT;
    d.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    d.ddpfPixelFormat.dwSize = sizeof(d.ddpfPixelFormat);
    d.ddpfPixelFormat.dwRGBBitCount = fmts[i][0];
    if (fmts[i][0] == 8) {
      d.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
    } else {
      d.ddpfPixelFormat.dwFlags = DDPF_RGB | (fmts[i][4] ? DDPF_ALPHAPIXELS : 0);
      d.ddpfPixelFormat.dwRBitMask = fmts[i][1];
      d.ddpfPixelFormat.dwGBitMask = fmts[i][2];
      d.ddpfPixelFormat.dwBBitMask = fmts[i][3];
      d.ddpfPixelFormat.dwRGBAlphaBitMask = fmts[i][4];
    }
    if (cb(&d, ctx) == DDENUMRET_CANCEL)
      break;
  }
  return D3D_OK;
}

/* Starts a scene. */
static HRESULT STDMETHODCALLTYPE dev_BeginScene(IDirect3DDevice2 FAR *This) {
  d3d_device *dev = DEV(This);
  if (dev->in_scene)
    return D3DERR_SCENE_IN_SCENE;
  dev->in_scene = 1;
  return D3D_OK;
}

/* Ends a scene: writes the pixels to the render target. */
static HRESULT STDMETHODCALLTYPE dev_EndScene(IDirect3DDevice2 FAR *This) {
  d3d_device *dev = DEV(This);
  if (!dev->in_scene)
    return D3DERR_SCENE_NOT_IN_SCENE;
  dev->in_scene = 0;
  d3d_device_flush(dev, 1);
  return D3D_OK;
}

/* Gives the IDirect3D2 object of the device. */
static HRESULT STDMETHODCALLTYPE dev_GetDirect3D(IDirect3DDevice2 FAR *This,
                                                 LPDIRECT3D2 FAR *out) {
  d3d_device *dev = DEV(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  dev->d3d->iface.lpVtbl->AddRef(&dev->d3d->iface);
  *out = &dev->d3d->iface;
  return D3D_OK;
}

/* Sets the current viewport. The viewport must be in the list of the
 * device. */
static HRESULT STDMETHODCALLTYPE dev_SetCurrentViewport(IDirect3DDevice2 FAR *This,
                                                        LPDIRECT3DVIEWPORT2 v) {
  d3d_device *dev = DEV(This);
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp || vp->dev != dev)
    return DDERR_INVALIDPARAMS;
  dev->cur = vp;
  return D3D_OK;
}

/* Gives the current viewport. */
static HRESULT STDMETHODCALLTYPE dev_GetCurrentViewport(IDirect3DDevice2 FAR *This,
                                                        LPDIRECT3DVIEWPORT2 FAR *out) {
  d3d_device *dev = DEV(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (!dev->cur)
    return D3DERR_NOCURRENTVIEWPORT;
  dev->cur->iface.lpVtbl->AddRef(&dev->cur->iface);
  *out = &dev->cur->iface;
  return D3D_OK;
}

/* Changes the render target. */
static HRESULT STDMETHODCALLTYPE dev_SetRenderTarget(IDirect3DDevice2 FAR *This,
                                                     LPDIRECTDRAWSURFACE surf, DWORD flags) {
  d3d_device *dev = DEV(This);
  dd_surface *s = DD_SURF(surf);
  (void)flags;
  if (!s)
    return DDERR_INVALIDPARAMS;
  if (s->bits.fmt.bpp < 16)
    return DDERR_INVALIDPIXELFORMAT;
  if (s == dev->rt)
    return D3D_OK;
  detach_rt(dev);
  attach_rt(dev, s);
  return D3D_OK;
}

/* Gives the render target. */
static HRESULT STDMETHODCALLTYPE dev_GetRenderTarget(IDirect3DDevice2 FAR *This,
                                                     LPDIRECTDRAWSURFACE FAR *out) {
  d3d_device *dev = DEV(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = dd_surface_iface(dev->rt);
  return D3D_OK;
}

/* Gives 1 when the buffer of n items of size bytes at *p has space for
 * one more item. Makes the buffer larger when necessary. */
static int grow(void **p, DWORD *cap, DWORD n, size_t size) {
  void *np;
  DWORD nc;
  if (n < *cap)
    return 1;
  nc = *cap ? *cap * 2 : 64;
  np = realloc(*p, (size_t)nc * size);
  if (!np)
    return 0;
  *p = np;
  *cap = nc;
  return 1;
}

/* Begin and BeginIndexed (verts is NULL for Begin) with a vertex
 * format. */
HRESULT d3d_device_begin(d3d_device *dev, D3DPRIMITIVETYPE pt, DWORD fvf, const void *verts,
                         DWORD n, DWORD flags) {
  DWORD stride = d3d_fvf_size(fvf);
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  if (!stride)
    return D3DERR_INVALIDVERTEXFORMAT;
  dev->in_begin = 1;
  dev->begin_indexed = verts != NULL;
  dev->begin_pt = pt;
  dev->begin_fvf = fvf;
  dev->begin_stride = stride;
  dev->begin_flags = flags;
  dev->begin_ext = (const BYTE *)verts;
  dev->begin_nverts = verts ? n : 0;
  dev->begin_nidx = 0;
  return D3D_OK;
}

/* Adds a vertex to the primitive of Begin. */
HRESULT d3d_device_vertex(d3d_device *dev, const void *v) {
  if (!dev->in_begin || dev->begin_indexed)
    return D3DERR_NOTINBEGIN;
  if (!v)
    return DDERR_INVALIDPARAMS;
  if (!grow((void **)&dev->begin_verts, &dev->begin_cap, dev->begin_nverts, dev->begin_stride))
    return E_OUTOFMEMORY;
  memcpy(dev->begin_verts + (size_t)dev->begin_nverts * dev->begin_stride, v, dev->begin_stride);
  dev->begin_nverts++;
  return D3D_OK;
}

/* Adds an index to the primitive of BeginIndexed. */
HRESULT d3d_device_index(d3d_device *dev, WORD i) {
  if (!dev->in_begin || !dev->begin_indexed)
    return D3DERR_NOTINBEGIN;
  if (!grow((void **)&dev->begin_idx, &dev->begin_idxcap, dev->begin_nidx, sizeof(WORD)))
    return E_OUTOFMEMORY;
  dev->begin_idx[dev->begin_nidx++] = i;
  return D3D_OK;
}

/* Draws the primitive of Begin or BeginIndexed. */
HRESULT d3d_device_end(d3d_device *dev) {
  d3d_vsrc src;
  const BYTE *v;
  if (!dev->in_begin)
    return D3DERR_NOTINBEGIN;
  dev->in_begin = 0;
  v = dev->begin_indexed ? dev->begin_ext : dev->begin_verts;
  if (!v)
    return D3D_OK; /* Begin without vertices */
  d3d_vsrc_fvf(&src, dev->begin_fvf, v, dev->begin_nverts);
  if (dev->begin_indexed)
    return d3d_device_draw_src(dev, dev->begin_pt, &src, dev->begin_idx, dev->begin_nidx,
                               dev->begin_flags);
  return d3d_device_draw_src(dev, dev->begin_pt, &src, NULL, 0, dev->begin_flags);
}

/* Starts a primitive of vertices that Vertex gives. */
static HRESULT STDMETHODCALLTYPE dev_Begin(IDirect3DDevice2 FAR *This, D3DPRIMITIVETYPE pt,
                                           D3DVERTEXTYPE vt, DWORD flags) {
  DWORD fvf = d3d_fvf_of_type(vt);
  if (DEV(This)->in_begin)
    return D3DERR_INBEGIN;
  if (!fvf)
    return D3DERR_INVALIDVERTEXTYPE;
  return d3d_device_begin(DEV(This), pt, fvf, NULL, 0, flags);
}

/* Starts a primitive of the vertices verts and of indices that Index
 * gives. */
static HRESULT STDMETHODCALLTYPE dev_BeginIndexed(IDirect3DDevice2 FAR *This, D3DPRIMITIVETYPE pt,
                                                  D3DVERTEXTYPE vt, LPVOID verts, DWORD n,
                                                  DWORD flags) {
  DWORD fvf = d3d_fvf_of_type(vt);
  if (DEV(This)->in_begin)
    return D3DERR_INBEGIN;
  if (!verts)
    return DDERR_INVALIDPARAMS;
  if (!fvf)
    return D3DERR_INVALIDVERTEXTYPE;
  return d3d_device_begin(DEV(This), pt, fvf, verts, n, flags);
}

/* Adds a vertex to the primitive of Begin. */
static HRESULT STDMETHODCALLTYPE dev_Vertex(IDirect3DDevice2 FAR *This, LPVOID v) {
  return d3d_device_vertex(DEV(This), v);
}

/* Adds an index to the primitive of BeginIndexed. */
static HRESULT STDMETHODCALLTYPE dev_Index(IDirect3DDevice2 FAR *This, WORD i) {
  return d3d_device_index(DEV(This), i);
}

/* Draws the primitive of Begin or BeginIndexed. */
static HRESULT STDMETHODCALLTYPE dev_End(IDirect3DDevice2 FAR *This, DWORD flags) {
  (void)flags;
  return d3d_device_end(DEV(This));
}

/* Gives a render state. */
static HRESULT STDMETHODCALLTYPE dev_GetRenderState(IDirect3DDevice2 FAR *This,
                                                    D3DRENDERSTATETYPE t, LPDWORD v) {
  d3d_device *dev = DEV(This);
  if (!v || t < 1 || t >= D3D_NUM_RS7)
    return DDERR_INVALIDPARAMS;
  *v = dev->rs[t];
  return D3D_OK;
}

/* Changes a render state. TEXTUREADDRESS sets the U and V states. */
static HRESULT STDMETHODCALLTYPE dev_SetRenderState(IDirect3DDevice2 FAR *This,
                                                    D3DRENDERSTATETYPE t, DWORD v) {
  if (t < 1 || t >= D3D_NUM_RS7)
    return DDERR_INVALIDPARAMS;
  d3d_device_set_rs(DEV(This), t, v);
  return D3D_OK;
}

/* Sets the operations of stage 0 for a D3DTBLEND value. */
static void blend_to_stage(d3d_device *dev, DWORD blend) {
  DWORD *t = dev->tss[0];
  t[D3DTSS_COLORARG1] = D3DTA_TEXTURE;
  t[D3DTSS_COLORARG2] = D3DTA_CURRENT;
  t[D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
  t[D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
  switch (blend) {
  case D3DTBLEND_DECAL:
  case D3DTBLEND_DECALMASK:
  case D3DTBLEND_COPY:
    t[D3DTSS_COLOROP] = D3DTOP_SELECTARG1;
    t[D3DTSS_ALPHAOP] = D3DTOP_SELECTARG1;
    break;
  case D3DTBLEND_DECALALPHA:
    t[D3DTSS_COLOROP] = D3DTOP_BLENDTEXTUREALPHA;
    t[D3DTSS_ALPHAOP] = D3DTOP_SELECTARG2;
    break;
  case D3DTBLEND_ADD:
    t[D3DTSS_COLOROP] = D3DTOP_ADD;
    t[D3DTSS_ALPHAOP] = D3DTOP_SELECTARG2;
    break;
  default: /* MODULATE, MODULATEALPHA and MODULATEMASK */
    t[D3DTSS_COLOROP] = D3DTOP_MODULATE;
    t[D3DTSS_ALPHAOP] = D3DTOP_MODULATE;
    break;
  }
}

/* Gives the D3DTFG or D3DTFN value of a D3DFILTER value. */
static DWORD filter_to_stage(DWORD f) {
  return f == D3DFILTER_NEAREST || f == D3DFILTER_MIPNEAREST ? D3DTFG_POINT : D3DTFG_LINEAR;
}

/* Copies the texture render state t of DirectX 5 to stage 0. */
static void rs_to_stage(d3d_device *dev, DWORD t, DWORD v) {
  DWORD *s = dev->tss[0];
  switch (t) {
  case D3DRENDERSTATE_TEXTUREHANDLE:
    d3d_device_set_texture(dev, 0, d3d_texture_get(v));
    break;
  case D3DRENDERSTATE_TEXTUREMAPBLEND:
    blend_to_stage(dev, v);
    break;
  case D3DRENDERSTATE_TEXTUREADDRESS:
    s[D3DTSS_ADDRESS] = s[D3DTSS_ADDRESSU] = s[D3DTSS_ADDRESSV] = v;
    break;
  case D3DRENDERSTATE_TEXTUREADDRESSU:
    s[D3DTSS_ADDRESSU] = v;
    break;
  case D3DRENDERSTATE_TEXTUREADDRESSV:
    s[D3DTSS_ADDRESSV] = v;
    break;
  case D3DRENDERSTATE_TEXTUREMAG:
    s[D3DTSS_MAGFILTER] = filter_to_stage(v);
    break;
  case D3DRENDERSTATE_TEXTUREMIN:
    s[D3DTSS_MINFILTER] = filter_to_stage(v);
    break;
  case D3DRENDERSTATE_BORDERCOLOR:
    s[D3DTSS_BORDERCOLOR] = v;
    break;
  default:
    break;
  }
}

/* Changes a render state of dev. */
void d3d_device_set_rs(d3d_device *dev, DWORD t, DWORD v) {
  if (t < 1 || t >= D3D_NUM_RS)
    return;
  dev->rs[t] = v;
  if (t == D3DRENDERSTATE_TEXTUREADDRESS) {
    dev->rs[D3DRENDERSTATE_TEXTUREADDRESSU] = v;
    dev->rs[D3DRENDERSTATE_TEXTUREADDRESSV] = v;
  }
  if (dev->stage_mode)
    rs_to_stage(dev, t, v);
}

/* Sets the default states of the texture stages. */
static void default_stages(d3d_device *dev) {
  int i;
  memset(dev->tss, 0, sizeof(dev->tss));
  for (i = 0; i < D3D_NUM_STAGES; i++) {
    DWORD *t = dev->tss[i];
    t[D3DTSS_COLOROP] = i ? D3DTOP_DISABLE : D3DTOP_MODULATE;
    t[D3DTSS_ALPHAOP] = i ? D3DTOP_DISABLE : D3DTOP_SELECTARG1;
    t[D3DTSS_COLORARG1] = t[D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
    t[D3DTSS_COLORARG2] = t[D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
    t[D3DTSS_TEXCOORDINDEX] = (DWORD)i;
    t[D3DTSS_ADDRESS] = t[D3DTSS_ADDRESSU] = t[D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    t[D3DTSS_MAGFILTER] = D3DTFG_POINT;
    t[D3DTSS_MINFILTER] = D3DTFN_POINT;
    t[D3DTSS_MIPFILTER] = D3DTFP_NONE;
    t[D3DTSS_MAXANISOTROPY] = 1;
  }
}

/* Starts to use the texture stages of DirectX 6. Copies the texture
 * render states to stage 0. */
void d3d_device_use_stages(d3d_device *dev) {
  static const DWORD states[] = {
      D3DRENDERSTATE_TEXTUREHANDLE,   D3DRENDERSTATE_TEXTUREADDRESSU,
      D3DRENDERSTATE_TEXTUREADDRESSV, D3DRENDERSTATE_TEXTUREMAG,
      D3DRENDERSTATE_TEXTUREMIN,      D3DRENDERSTATE_BORDERCOLOR};
  size_t i;
  if (dev->stage_mode)
    return;
  dev->stage_mode = 1;
  for (i = 0; i < sizeof(states) / sizeof(states[0]); i++)
    rs_to_stage(dev, states[i], dev->rs[states[i]]);
  /* The default blend of DirectX 5 is the default operation of stage
   * 0; a program that changed it gets its operations. */
  if (dev->rs[D3DRENDERSTATE_TEXTUREMAPBLEND] != D3DTBLEND_MODULATE)
    blend_to_stage(dev, dev->rs[D3DRENDERSTATE_TEXTUREMAPBLEND]);
}

/* Sets the texture of a stage. t can be NULL. */
HRESULT d3d_device_set_texture(d3d_device *dev, DWORD stage, d3d_texture *t) {
  d3d_texture *old;
  if (stage >= D3D_NUM_STAGES)
    return DDERR_INVALIDPARAMS;
  old = dev->stage_tex[stage];
  if (old == t)
    return D3D_OK;
  if (t)
    t->iface.lpVtbl->AddRef(&t->iface);
  dev->stage_tex[stage] = t;
  if (old)
    old->iface.lpVtbl->Release(&old->iface);
  return D3D_OK;
}

/* Changes a state of a texture stage. */
HRESULT d3d_device_set_tss(d3d_device *dev, DWORD stage, DWORD t, DWORD v) {
  if (stage >= D3D_NUM_STAGES || t < 1 || t >= D3D_NUM_TSS)
    return DDERR_INVALIDPARAMS;
  dev->tss[stage][t] = v;
  if (t == D3DTSS_ADDRESS)
    dev->tss[stage][D3DTSS_ADDRESSU] = dev->tss[stage][D3DTSS_ADDRESSV] = v;
  return D3D_OK;
}

/* Gives D3DERR_UNSUPPORTEDCOLORARG (or the alpha error, when alpha is
 * 1) when softgfx cannot give the argument a to a stage. */
static HRESULT check_arg(DWORD a, int alpha) {
  if (((a & D3DTA_SELECTMASK) > D3DTA_TFACTOR && (a & D3DTA_SELECTMASK) != SGFX_TA_CONSTANT) ||
      (a & ~(DWORD)(D3DTA_SELECTMASK | D3DTA_COMPLEMENT | D3DTA_ALPHAREPLICATE)))
    return alpha ? D3DERR_UNSUPPORTEDALPHAARG : D3DERR_UNSUPPORTEDCOLORARG;
  return D3D_OK;
}

/* Gives 1 when the texture operation op uses the argument 0. */
static int uses_arg0(DWORD op) {
  return op == SGFX_TOP_LERP || op == SGFX_TOP_MULTIPLYADD;
}

/* Gives 1 when softgfx can do the texture operation op: the operations
 * of DirectX 6, and MULTIPLYADD and LERP of Direct3D 8, but not the bump
 * map operations. */
static int op_ok(DWORD op) {
  if (uses_arg0(op))
    return 1;
  return op >= D3DTOP_DISABLE && op <= D3DTOP_DOTPRODUCT3 && op != D3DTOP_BUMPENVMAP &&
         op != D3DTOP_BUMPENVMAPLUMINANCE;
}

/* Gives D3D_OK when softgfx can draw with the texture stages of dev. */
HRESULT d3d_device_validate(d3d_device *dev) {
  int n, u;
  if (!dev->stage_mode)
    return D3D_OK;
  n = stage_count(dev);
  if (n > D3D_GL_STAGES)
    return D3DERR_TOOMANYOPERATIONS;
  for (u = 0; u < n; u++) {
    const DWORD *t = dev->tss[u];
    HRESULT hr;
    if (!op_ok(t[D3DTSS_COLOROP]))
      return D3DERR_UNSUPPORTEDCOLOROPERATION;
    if (!op_ok(t[D3DTSS_ALPHAOP]))
      return D3DERR_UNSUPPORTEDALPHAOPERATION;
    if (uses_arg0(t[D3DTSS_COLOROP]) &&
        (hr = check_arg(t[SGFX_TSS_COLORARG0], 0)) != D3D_OK)
      return hr;
    if (uses_arg0(t[D3DTSS_ALPHAOP]) &&
        (hr = check_arg(t[SGFX_TSS_ALPHAARG0], 1)) != D3D_OK)
      return hr;
    if ((hr = check_arg(t[D3DTSS_COLORARG1], 0)) != D3D_OK ||
        (hr = check_arg(t[D3DTSS_COLORARG2], 0)) != D3D_OK ||
        (hr = check_arg(t[D3DTSS_ALPHAARG1], 1)) != D3D_OK ||
        (hr = check_arg(t[D3DTSS_ALPHAARG2], 1)) != D3D_OK)
      return hr;
  }
  return D3D_OK;
}

/* Gives a light state. */
static HRESULT STDMETHODCALLTYPE dev_GetLightState(IDirect3DDevice2 FAR *This,
                                                   D3DLIGHTSTATETYPE t, LPDWORD v) {
  d3d_device *dev = DEV(This);
  if (!v || t < 1 || t >= D3D_NUM_LS)
    return DDERR_INVALIDPARAMS;
  *v = dev->ls[t];
  return D3D_OK;
}

/* Changes a light state. */
static HRESULT STDMETHODCALLTYPE dev_SetLightState(IDirect3DDevice2 FAR *This,
                                                   D3DLIGHTSTATETYPE t, DWORD v) {
  d3d_device *dev = DEV(This);
  if (t < 1 || t >= D3D_NUM_LS)
    return DDERR_INVALIDPARAMS;
  dev->ls[t] = v;
  return D3D_OK;
}

/* Gives the matrix of a transform state, or NULL. */
D3DMATRIX *d3d_device_xform(d3d_device *dev, DWORD t) {
  switch (t) {
  case D3DTRANSFORMSTATE_WORLD:
    return &dev->world;
  case D3DTRANSFORMSTATE_VIEW:
    return &dev->view;
  case D3DTRANSFORMSTATE_PROJECTION:
    return &dev->proj;
  case D3DTRANSFORMSTATE_WORLD1:
  case D3DTRANSFORMSTATE_WORLD2:
  case D3DTRANSFORMSTATE_WORLD3:
    return &dev->worldn[t - D3DTRANSFORMSTATE_WORLD1];
  default:
    if (t >= D3DTRANSFORMSTATE_TEXTURE0 && t <= D3DTRANSFORMSTATE_TEXTURE7)
      return &dev->texm[t - D3DTRANSFORMSTATE_TEXTURE0];
    return NULL;
  }
}

/* Gives the matrix of a transform state. */
static D3DMATRIX *xform(d3d_device *dev, D3DTRANSFORMSTATETYPE t) {
  return d3d_device_xform(dev, (DWORD)t);
}

/* Changes a transform. */
static HRESULT STDMETHODCALLTYPE dev_SetTransform(IDirect3DDevice2 FAR *This,
                                                  D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  D3DMATRIX *x = xform(DEV(This), t);
  if (!x || !m)
    return DDERR_INVALIDPARAMS;
  *x = *m;
  return D3D_OK;
}

/* Gives a transform. */
static HRESULT STDMETHODCALLTYPE dev_GetTransform(IDirect3DDevice2 FAR *This,
                                                  D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  D3DMATRIX *x = xform(DEV(This), t);
  if (!x || !m)
    return DDERR_INVALIDPARAMS;
  *m = *x;
  return D3D_OK;
}

/* Multiplies a transform: T = M * T. */
static HRESULT STDMETHODCALLTYPE dev_MultiplyTransform(IDirect3DDevice2 FAR *This,
                                                       D3DTRANSFORMSTATETYPE t, LPD3DMATRIX m) {
  D3DMATRIX *x = xform(DEV(This), t);
  if (!x || !m)
    return DDERR_INVALIDPARAMS;
  d3d_mat_mul(x, m, x);
  return D3D_OK;
}

/* Draws a primitive. */
static HRESULT STDMETHODCALLTYPE dev_DrawPrimitive(IDirect3DDevice2 FAR *This, D3DPRIMITIVETYPE pt,
                                                   D3DVERTEXTYPE vt, LPVOID v, DWORD n,
                                                   DWORD flags) {
  d3d_device *dev = DEV(This);
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  return draw(dev, pt, vt, (const BYTE *)v, n, NULL, 0, flags);
}

/* Draws an indexed primitive. */
static HRESULT STDMETHODCALLTYPE dev_DrawIndexedPrimitive(IDirect3DDevice2 FAR *This,
                                                          D3DPRIMITIVETYPE pt, D3DVERTEXTYPE vt,
                                                          LPVOID v, DWORD nv, LPWORD idx,
                                                          DWORD ni, DWORD flags) {
  d3d_device *dev = DEV(This);
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  if (!idx)
    return DDERR_INVALIDPARAMS;
  return draw(dev, pt, vt, (const BYTE *)v, nv, idx, ni, flags);
}

/* Keeps the clip status. */
static HRESULT STDMETHODCALLTYPE dev_SetClipStatus(IDirect3DDevice2 FAR *This, LPD3DCLIPSTATUS c) {
  if (!c)
    return DDERR_INVALIDPARAMS;
  DEV(This)->clip = *c;
  return D3D_OK;
}

/* Gives the clip status. */
static HRESULT STDMETHODCALLTYPE dev_GetClipStatus(IDirect3DDevice2 FAR *This, LPD3DCLIPSTATUS c) {
  if (!c)
    return DDERR_INVALIDPARAMS;
  *c = DEV(This)->clip;
  return D3D_OK;
}

const IDirect3DDevice2Vtbl d3d_dev2_vtbl = {
    dev_QueryInterface,     dev_AddRef,           dev_Release,
    dev_GetCaps,            dev_SwapTextureHandles, dev_GetStats,
    dev_AddViewport,        dev_DeleteViewport,   dev_NextViewport,
    dev_EnumTextureFormats, dev_BeginScene,       dev_EndScene,
    dev_GetDirect3D,        dev_SetCurrentViewport, dev_GetCurrentViewport,
    dev_SetRenderTarget,    dev_GetRenderTarget,  dev_Begin,
    dev_BeginIndexed,       dev_Vertex,           dev_Index,
    dev_End,                dev_GetRenderState,   dev_SetRenderState,
    dev_GetLightState,      dev_SetLightState,    dev_SetTransform,
    dev_GetTransform,       dev_MultiplyTransform, dev_DrawPrimitive,
    dev_DrawIndexedPrimitive, dev_SetClipStatus,  dev_GetClipStatus};

/* Draws a primitive with the device. */
HRESULT d3d_device_draw(d3d_device *dev, D3DPRIMITIVETYPE pt, D3DVERTEXTYPE vt, const BYTE *verts,
                        DWORD nverts, const WORD *idx, DWORD nidx, DWORD flags) {
  return draw(dev, pt, vt, verts, nverts, idx, nidx, flags);
}

/* ---- The matrix handles of DirectX 3 ---- */

/* Gives the matrix of a matrix handle of dev, or NULL. */
D3DMATRIX *d3d_device_matrix(d3d_device *dev, D3DMATRIXHANDLE h) {
  if (!h || h > dev->nmats || !dev->mat_used[h - 1])
    return NULL;
  return &dev->mats[h - 1];
}

/* Copies the matrix h to the transform states that use h. */
void d3d_device_matrix_changed(d3d_device *dev, D3DMATRIXHANDLE h) {
  D3DMATRIX *m = d3d_device_matrix(dev, h);
  int t;
  if (!m)
    return;
  for (t = D3DTRANSFORMSTATE_WORLD; t <= D3DTRANSFORMSTATE_PROJECTION; t++)
    if (dev->xform_handle[t] == h)
      *xform(dev, (D3DTRANSFORMSTATETYPE)t) = *m;
}

/* ---- IDirect3DDevice (DirectX 3) ---- */

/* Gives the device of an IDirect3DDevice pointer. */
#define DEV1(p) ((d3d_device *)(void *)((char *)(p)-offsetof(d3d_device, iface1)))
/* Gives the IDirect3DDevice2 pointer of an IDirect3DDevice pointer. */
#define D2(p) (&DEV1(p)->iface)

/* Gives an interface of the object (the version 1 interface). */
static HRESULT STDMETHODCALLTYPE dev1_QueryInterface(IDirect3DDevice FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  return dev_QueryInterface(D2(This), riid, ppv);
}

/* Adds a reference to the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE dev1_AddRef(IDirect3DDevice FAR *This) {
  return dev_AddRef(D2(This));
}

/* Removes a reference from the object (the version 1 interface). */
static ULONG STDMETHODCALLTYPE dev1_Release(IDirect3DDevice FAR *This) {
  return dev_Release(D2(This));
}

/* The device is ready when it is made. */
static HRESULT STDMETHODCALLTYPE dev1_Initialize(IDirect3DDevice FAR *This, LPDIRECT3D d3d,
                                                 LPGUID guid, LPD3DDEVICEDESC desc) {
  (void)This;
  (void)d3d;
  (void)guid;
  (void)desc;
  return DDERR_ALREADYINITIALIZED;
}

/* IDirect3DDevice::GetCaps. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_GetCaps(IDirect3DDevice FAR *This, LPD3DDEVICEDESC hw,
                                              LPD3DDEVICEDESC hel) {
  return dev_GetCaps(D2(This), hw, hel);
}

/* IDirect3DDevice::SwapTextureHandles. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_SwapTextureHandles(IDirect3DDevice FAR *This,
                                                         LPDIRECT3DTEXTURE a, LPDIRECT3DTEXTURE b) {
  d3d_texture *ta = d3d_texture_from(a), *tb = d3d_texture_from(b);
  if (!ta || !tb)
    return DDERR_INVALIDPARAMS;
  return dev_SwapTextureHandles(D2(This), &ta->iface, &tb->iface);
}

/* Makes an execute buffer. */
static HRESULT STDMETHODCALLTYPE dev1_CreateExecuteBuffer(IDirect3DDevice FAR *This,
                                                          LPD3DEXECUTEBUFFERDESC desc,
                                                          LPDIRECT3DEXECUTEBUFFER FAR *out,
                                                          IUnknown FAR *outer) {
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return d3d_exec_create(DEV1(This), desc, out);
}

/* IDirect3DDevice::GetStats. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_GetStats(IDirect3DDevice FAR *This, LPD3DSTATS s) {
  return dev_GetStats(D2(This), s);
}

/* Runs an execute buffer with a viewport of the device. */
static HRESULT STDMETHODCALLTYPE dev1_Execute(IDirect3DDevice FAR *This, LPDIRECT3DEXECUTEBUFFER b,
                                              LPDIRECT3DVIEWPORT v, DWORD flags) {
  d3d_device *dev = DEV1(This);
  d3d_exec *eb = d3d_exec_from(b);
  d3d_viewport *vp = d3d_viewport_from(v);
  (void)flags;
  if (!eb || !vp || eb->dev != dev)
    return DDERR_INVALIDPARAMS;
  if (vp->dev != dev)
    return D3DERR_VIEWPORTHASNODEVICE;
  return d3d_exec_run(dev, eb, vp);
}

/* IDirect3DDevice::AddViewport. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_AddViewport(IDirect3DDevice FAR *This, LPDIRECT3DVIEWPORT v) {
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp)
    return DDERR_INVALIDPARAMS;
  return dev_AddViewport(D2(This), &vp->iface);
}

/* IDirect3DDevice::DeleteViewport. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_DeleteViewport(IDirect3DDevice FAR *This,
                                                     LPDIRECT3DVIEWPORT v) {
  d3d_viewport *vp = d3d_viewport_from(v);
  if (!vp)
    return DDERR_INVALIDPARAMS;
  return dev_DeleteViewport(D2(This), &vp->iface);
}

/* Gives a viewport of the list of the device, as IDirect3DViewport. */
static HRESULT STDMETHODCALLTYPE dev1_NextViewport(IDirect3DDevice FAR *This, LPDIRECT3DVIEWPORT ref,
                                                   LPDIRECT3DVIEWPORT FAR *out, DWORD flags) {
  d3d_viewport *r = d3d_viewport_from(ref);
  LPDIRECT3DVIEWPORT2 v2 = NULL;
  HRESULT hr;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  hr = dev_NextViewport(D2(This), r ? &r->iface : NULL, &v2, flags);
  if (SUCCEEDED(hr) && v2)
    *out = &d3d_viewport_from(v2)->iface1;
  return hr;
}

/* softgfx does not support picking: it finds no primitives. */
static HRESULT STDMETHODCALLTYPE dev1_Pick(IDirect3DDevice FAR *This, LPDIRECT3DEXECUTEBUFFER b,
                                           LPDIRECT3DVIEWPORT v, DWORD flags, LPD3DRECT r) {
  (void)This;
  (void)b;
  (void)v;
  (void)flags;
  (void)r;
  return D3D_OK;
}

/* Gives no pick records. */
static HRESULT STDMETHODCALLTYPE dev1_GetPickRecords(IDirect3DDevice FAR *This, LPDWORD count,
                                                     LPD3DPICKRECORD recs) {
  (void)This;
  (void)recs;
  if (!count)
    return DDERR_INVALIDPARAMS;
  *count = 0;
  return D3D_OK;
}

/* IDirect3DDevice::EnumTextureFormats. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_EnumTextureFormats(IDirect3DDevice FAR *This,
                                                        LPD3DENUMTEXTUREFORMATSCALLBACK cb,
                                                        LPVOID ctx) {
  return dev_EnumTextureFormats(D2(This), cb, ctx);
}

/* Makes a matrix (the identity matrix) and gives its handle. */
static HRESULT STDMETHODCALLTYPE dev1_CreateMatrix(IDirect3DDevice FAR *This,
                                                   LPD3DMATRIXHANDLE h) {
  d3d_device *dev = DEV1(This);
  DWORD i;
  if (!h)
    return DDERR_INVALIDPARAMS;
  for (i = 0; i < dev->nmats && dev->mat_used[i]; i++)
    ;
  if (i == dev->nmats) {
    DWORD n = dev->nmats + 16;
    D3DMATRIX *m = (D3DMATRIX *)realloc(dev->mats, (size_t)n * sizeof(*m));
    BYTE *u;
    if (!m)
      return E_OUTOFMEMORY;
    dev->mats = m;
    u = (BYTE *)realloc(dev->mat_used, n);
    if (!u)
      return E_OUTOFMEMORY;
    memset(u + dev->nmats, 0, 16);
    dev->mat_used = u;
    dev->nmats = n;
  }
  dev->mat_used[i] = 1;
  identity(&dev->mats[i]);
  *h = i + 1;
  return D3D_OK;
}

/* Changes a matrix. */
static HRESULT STDMETHODCALLTYPE dev1_SetMatrix(IDirect3DDevice FAR *This, D3DMATRIXHANDLE h,
                                                LPD3DMATRIX m) {
  d3d_device *dev = DEV1(This);
  D3DMATRIX *d = d3d_device_matrix(dev, h);
  if (!d || !m)
    return DDERR_INVALIDPARAMS;
  *d = *m;
  d3d_device_matrix_changed(dev, h);
  return D3D_OK;
}

/* Gives a matrix. */
static HRESULT STDMETHODCALLTYPE dev1_GetMatrix(IDirect3DDevice FAR *This, D3DMATRIXHANDLE h,
                                                LPD3DMATRIX m) {
  D3DMATRIX *d = d3d_device_matrix(DEV1(This), h);
  if (!d || !m)
    return DDERR_INVALIDPARAMS;
  *m = *d;
  return D3D_OK;
}

/* Frees a matrix handle. */
static HRESULT STDMETHODCALLTYPE dev1_DeleteMatrix(IDirect3DDevice FAR *This, D3DMATRIXHANDLE h) {
  d3d_device *dev = DEV1(This);
  int t;
  if (!d3d_device_matrix(dev, h))
    return DDERR_INVALIDPARAMS;
  dev->mat_used[h - 1] = 0;
  for (t = 0; t < 4; t++)
    if (dev->xform_handle[t] == h)
      dev->xform_handle[t] = 0;
  return D3D_OK;
}

/* IDirect3DDevice::BeginScene. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_BeginScene(IDirect3DDevice FAR *This) {
  return dev_BeginScene(D2(This));
}

/* IDirect3DDevice::EndScene. Calls the method of the newer interface. */
static HRESULT STDMETHODCALLTYPE dev1_EndScene(IDirect3DDevice FAR *This) {
  return dev_EndScene(D2(This));
}

/* Gives the IDirect3D interface of the Direct3D object. */
static HRESULT STDMETHODCALLTYPE dev1_GetDirect3D(IDirect3DDevice FAR *This, LPDIRECT3D FAR *out) {
  d3d_device *dev = DEV1(This);
  if (!out)
    return DDERR_INVALIDPARAMS;
  dev->d3d->iface.lpVtbl->AddRef(&dev->d3d->iface);
  *out = &dev->d3d->iface1;
  return D3D_OK;
}

static const IDirect3DDeviceVtbl dev1_vtbl = {
    dev1_QueryInterface,    dev1_AddRef,           dev1_Release,
    dev1_Initialize,        dev1_GetCaps,          dev1_SwapTextureHandles,
    dev1_CreateExecuteBuffer, dev1_GetStats,       dev1_Execute,
    dev1_AddViewport,       dev1_DeleteViewport,   dev1_NextViewport,
    dev1_Pick,              dev1_GetPickRecords,   dev1_EnumTextureFormats,
    dev1_CreateMatrix,      dev1_SetMatrix,        dev1_GetMatrix,
    dev1_DeleteMatrix,      dev1_BeginScene,       dev1_EndScene,
    dev1_GetDirect3D};

/* Makes a device that draws to the surface rt. */
HRESULT d3d_device_create(d3d_object *d3d, const GUID *guid, dd_surface *rt,
                          LPDIRECT3DDEVICE2 FAR *out) {
  d3d_device *dev;
  sgl_context *root;
  int i;
  if (!guid || !d3d_is_device_guid(guid))
    return D3DERR_INVALID_DEVICE;
  if (rt->bits.fmt.bpp < 16)
    return DDERR_INVALIDPIXELFORMAT;
  root = d3d_gl_root();
  if (!root)
    return E_OUTOFMEMORY;
  dev = (d3d_device *)calloc(1, sizeof(*dev));
  if (!dev)
    return E_OUTOFMEMORY;
  dev->gl = sgl_create_context(root);
  if (!dev->gl) {
    free(dev);
    return E_OUTOFMEMORY;
  }
  dev->iface.lpVtbl = (void *)&d3d_dev2_vtbl; /* const in some headers only */
  dev->iface3.lpVtbl = (void *)&d3d_dev3_vtbl;
  dev->iface7.lpVtbl = (void *)&d3d_dev7_vtbl;
  dev->iface1.lpVtbl = (void *)&dev1_vtbl; /* const in some headers only */
  dev->ref = 1;
  dev->d3d = d3d;
  d3d->iface.lpVtbl->AddRef(&d3d->iface);
  attach_rt(dev, rt);
  default_states(dev);
  identity(&dev->world);
  identity(&dev->view);
  identity(&dev->proj);
  for (i = 0; i < 3; i++)
    identity(&dev->worldn[i]);
  for (i = 0; i < D3D_NUM_STAGES; i++)
    identity(&dev->texm[i]);
  dev->vp7.dwWidth = (DWORD)rt->bits.width;
  dev->vp7.dwHeight = (DWORD)rt->bits.height;
  dev->vp7.dvMaxZ = 1.0f;
  if (!size_shadow(dev)) {
    dev_Release(&dev->iface);
    return E_OUTOFMEMORY;
  }
  *out = &dev->iface;
  return D3D_OK;
}
