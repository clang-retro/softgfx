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

/* The size of each vertex type: 8 values of 4 bytes. */
#define VERTEX_SIZE 32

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

/* Reads the pixels of the render target into the shadow buffer. */
static void load_shadow(d3d_device *dev) {
  const sgfx_bits *b = &dev->rt->bits;
  uint32_t amask = dev->rt->amask;
  int x, y, w = dev->sw, h = dev->sh;
  for (y = 0; y < h; y++) {
    uint32_t *out = dev->shadow + (long)y * w;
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

/* Writes the shadow buffer to the pixels of the render target. */
static void store_shadow(d3d_device *dev) {
  const sgfx_bits *b = &dev->rt->bits;
  uint32_t amask = dev->rt->amask;
  int x, y, w = dev->sw, h = dev->sh;
  for (y = 0; y < h; y++) {
    const uint32_t *in = dev->shadow + (long)y * w;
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
  if (!dev->dirty || !rt)
    return;
  if (rt->bits.width == dev->sw && rt->bits.height == dev->sh && rt->bits.bits)
    store_shadow(dev);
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
  return sgl_set_buffer(dev->gl, w, h, p, w);
}

/* Makes the context of dev current and makes its shadow buffer agree
 * with the render target. */
int d3d_device_prepare(d3d_device *dev) {
  if (!dev->rt || !size_shadow(dev))
    return 0;
  sgl_make_current(dev->gl);
  if (!dev->loaded || dev->rt_serial != dev->rt->serial) {
    DD_SYNC(dev->rt);
    if (dev->rt->sync_user == dev && dev->rt->bits.bits)
      load_shadow(dev);
    dev->loaded = 1;
    dev->rt_serial = dev->rt->serial;
  }
  return 1;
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
  if (!mask)
    return D3D_OK;
  color_floats(c, color);
  glClearColor(c[0], c[1], c[2], c[3]);
  glClearDepth(1.0);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glDepthMask(GL_TRUE);
  glEnable(GL_SCISSOR_TEST);
  vx0 = (long)vp->dwX;
  vy0 = (long)vp->dwY;
  vx1 = vx0 + (long)vp->dwWidth;
  vy1 = vy0 + (long)vp->dwHeight;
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
  default:
    return GL_ONE;
  }
}

/* Gives the GL wrap mode of a D3DTEXTUREADDRESS. */
static GLenum gl_wrap(DWORD a) {
  switch (a) {
  case D3DTADDRESS_MIRROR:
    return GL_MIRRORED_REPEAT;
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

/* Sets the GL lights of the current viewport. The modelview matrix is
 * the view matrix, because D3D gives the lights in world space. */
static void set_lights(d3d_device *dev) {
  d3d_light *l;
  int n = 0, i;
  GLfloat zero[4] = {0, 0, 0, 1};
  for (l = dev->cur ? dev->cur->lights : NULL; l && n < D3D_MAX_LIGHTS; l = l->next) {
    const D3DLIGHT2 *d = &l->l;
    GLenum id = (GLenum)(GL_LIGHT0 + n);
    GLfloat col[4], pos[4];
    if (!(d->dwFlags & D3DLIGHT_ACTIVE) || !d->dltType)
      continue;
    col[0] = d->dcvColor.r;
    col[1] = d->dcvColor.g;
    col[2] = d->dcvColor.b;
    col[3] = 1.0f;
    glEnable(id);
    glLightfv(id, GL_AMBIENT, zero);
    glLightfv(id, GL_DIFFUSE, col);
    glLightfv(id, GL_SPECULAR, (d->dwFlags & D3DLIGHT_NO_SPECULAR) ? zero : col);
    if (d->dltType == D3DLIGHT_DIRECTIONAL) {
      pos[0] = -d->dvDirection.x;
      pos[1] = -d->dvDirection.y;
      pos[2] = -d->dvDirection.z;
      pos[3] = 0.0f;
    } else {
      pos[0] = d->dvPosition.x;
      pos[1] = d->dvPosition.y;
      pos[2] = d->dvPosition.z;
      pos[3] = 1.0f;
    }
    glLightfv(id, GL_POSITION, pos);
    if (d->dltType == D3DLIGHT_SPOT || d->dltType == D3DLIGHT_GLSPOT) {
      GLfloat dir[3];
      GLfloat cut = d->dvPhi * 0.5f * 57.29578f;
      dir[0] = d->dvDirection.x;
      dir[1] = d->dvDirection.y;
      dir[2] = d->dvDirection.z;
      glLightfv(id, GL_SPOT_DIRECTION, dir);
      glLightf(id, GL_SPOT_CUTOFF, cut > 90.0f ? 90.0f : (cut < 0.0f ? 0.0f : cut));
      glLightf(id, GL_SPOT_EXPONENT, d->dvFalloff > 0.0f ? 1.0f : 0.0f);
    } else {
      glLightf(id, GL_SPOT_CUTOFF, 180.0f);
    }
    if (d->dltType == D3DLIGHT_DIRECTIONAL ||
        (d->dvAttenuation0 == 0.0f && d->dvAttenuation1 == 0.0f && d->dvAttenuation2 == 0.0f)) {
      glLightf(id, GL_CONSTANT_ATTENUATION, 1.0f);
      glLightf(id, GL_LINEAR_ATTENUATION, 0.0f);
      glLightf(id, GL_QUADRATIC_ATTENUATION, 0.0f);
    } else {
      glLightf(id, GL_CONSTANT_ATTENUATION, d->dvAttenuation0);
      glLightf(id, GL_LINEAR_ATTENUATION, d->dvAttenuation1);
      glLightf(id, GL_QUADRATIC_ATTENUATION, d->dvAttenuation2);
    }
    n++;
  }
  for (i = n; i < D3D_MAX_LIGHTS; i++)
    glDisable((GLenum)(GL_LIGHT0 + i));
}

/* Sets the GL material from the material of the light state. Gives 0
 * when the device has no material. */
static int set_material(d3d_device *dev) {
  d3d_material *m = d3d_material_get(dev->ls[D3DLIGHTSTATE_MATERIAL]);
  GLfloat c[4], amb[4];
  const D3DMATERIAL *d;
  if (!m)
    return 0;
  d = &m->m;
  c[0] = d->diffuse.r;
  c[1] = d->diffuse.g;
  c[2] = d->diffuse.b;
  c[3] = d->diffuse.a;
  glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, c);
  c[0] = d->ambient.r;
  c[1] = d->ambient.g;
  c[2] = d->ambient.b;
  c[3] = d->ambient.a;
  glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, c);
  c[0] = d->emissive.r;
  c[1] = d->emissive.g;
  c[2] = d->emissive.b;
  c[3] = d->emissive.a;
  glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, c);
  if (dev->rs[D3DRENDERSTATE_SPECULARENABLE]) {
    c[0] = d->specular.r;
    c[1] = d->specular.g;
    c[2] = d->specular.b;
  } else {
    c[0] = c[1] = c[2] = 0.0f;
  }
  c[3] = 1.0f;
  glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, c);
  glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS,
              d->power < 0.0f ? 0.0f : (d->power > 128.0f ? 128.0f : d->power));
  color_floats(amb, dev->ls[D3DLIGHTSTATE_AMBIENT]);
  amb[3] = 1.0f;
  glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
  return 1;
}

/* Gives the viewport of dev for drawing: the current viewport, or the
 * full render target. */
static void draw_viewport(const d3d_device *dev, D3DVIEWPORT2 *vp) {
  if (dev->cur && dev->cur->set) {
    *vp = dev->cur->vp;
    return;
  }
  memset(vp, 0, sizeof(*vp));
  vp->dwSize = sizeof(*vp);
  vp->dwWidth = (DWORD)dev->sw;
  vp->dwHeight = (DWORD)dev->sh;
  vp->dvClipX = -1.0f;
  vp->dvClipY = 1.0f;
  vp->dvClipWidth = 2.0f;
  vp->dvClipHeight = 2.0f;
  vp->dvMinZ = 0.0f;
  vp->dvMaxZ = 1.0f;
}

/* Sets the GL state for a draw with vertices of type vt. Gives 1 when
 * the vertices are lit. */
static int setup(d3d_device *dev, D3DVERTEXTYPE vt, DWORD flags) {
  const DWORD *rs = dev->rs;
  D3DVIEWPORT2 vp;
  d3d_texture *tex;
  int lit = 0, keyed = 0;
  GLint vy;

  draw_viewport(dev, &vp);
  vy = (GLint)(dev->sh - (long)vp.dwY - (long)vp.dwHeight);
  glEnable(GL_SCISSOR_TEST);
  glScissor((GLint)vp.dwX, vy, (GLsizei)vp.dwWidth, (GLsizei)vp.dwHeight);

  if (vt == D3DVT_TLVERTEX) {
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
    if (vt == D3DVT_VERTEX && !(flags & D3DDP_DONOTLIGHT) && set_material(dev)) {
      lit = 1;
      set_lights(dev);
    }
    glMultMatrixf(&dev->world._11);
  }
  if (lit) {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, rs[D3DRENDERSTATE_SPECULARENABLE]
                                                    ? GL_SEPARATE_SPECULAR_COLOR
                                                    : GL_SINGLE_COLOR);
    glDisable(GL_COLOR_SUM);
  } else {
    glDisable(GL_LIGHTING);
    if (vt != D3DVT_VERTEX && rs[D3DRENDERSTATE_SPECULARENABLE])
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

  /* The texture. */
  tex = d3d_texture_get(rs[D3DRENDERSTATE_TEXTUREHANDLE]);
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
    DWORD s = rs[D3DRENDERSTATE_SRCBLEND], d = rs[D3DRENDERSTATE_DESTBLEND];
    glEnable(GL_BLEND);
    if (s == D3DBLEND_BOTHSRCALPHA)
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    else if (s == D3DBLEND_BOTHINVSRCALPHA)
      glBlendFunc(GL_ONE_MINUS_SRC_ALPHA, GL_SRC_ALPHA);
    else
      glBlendFunc(gl_blend(s), gl_blend(d));
  } else {
    glDisable(GL_BLEND);
  }

  /* Fog. */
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
    } else if (vt == D3DVT_VERTEX && dev->ls[D3DLIGHTSTATE_FOGMODE] != D3DFOG_NONE) {
      glFogi(GL_FOG_COORD_SRC, GL_FRAGMENT_DEPTH);
      glFogi(GL_FOG_MODE, (GLint)gl_fog(dev->ls[D3DLIGHTSTATE_FOGMODE]));
      glFogf(GL_FOG_START, dw_float(dev->ls[D3DLIGHTSTATE_FOGSTART]));
      glFogf(GL_FOG_END, dw_float(dev->ls[D3DLIGHTSTATE_FOGEND]));
      glFogf(GL_FOG_DENSITY, dw_float(dev->ls[D3DLIGHTSTATE_FOGDENSITY]));
    } else if (vt != D3DVT_VERTEX) {
      /* Vertex fog: the alpha of the specular color is the fog factor.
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
  return lit;
}

/* Sends one vertex to softgl. */
static void emit(D3DVERTEXTYPE vt, const BYTE *p, int lit) {
  float f[8];
  DWORD c, s;
  memcpy(f, p, sizeof(f));
  if (vt == D3DVT_VERTEX) {
    if (!lit)
      glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glNormal3f(f[3], f[4], f[5]);
    glTexCoord2f(f[6], f[7]);
    glVertex3f(f[0], f[1], f[2]);
    return;
  }
  memcpy(&c, p + 16, sizeof(c));
  memcpy(&s, p + 20, sizeof(s));
  glColor4ub((GLubyte)(c >> 16), (GLubyte)(c >> 8), (GLubyte)c, (GLubyte)(c >> 24));
  glSecondaryColor3ub((GLubyte)(s >> 16), (GLubyte)(s >> 8), (GLubyte)s);
  glFogCoordf((GLfloat)((s >> 24) & 0xFF) / 255.0f);
  glTexCoord2f(f[6], f[7]);
  if (vt == D3DVT_LVERTEX) {
    glVertex3f(f[0], f[1], f[2]);
  } else {
    float w = f[3] != 0.0f ? 1.0f / f[3] : 1.0f;
    glVertex4f(f[0] * w, f[1] * w, f[2] * w, w);
  }
}

/* Gives the vertex i of a draw. */
#define VTX(i) (verts + (size_t)(idx ? idx[i] : (i)) * VERTEX_SIZE)

/* Draws a primitive. idx is NULL for vertices that are not indexed. */
static HRESULT draw(d3d_device *dev, D3DPRIMITIVETYPE pt, D3DVERTEXTYPE vt, const BYTE *verts,
                    DWORD nverts, const WORD *idx, DWORD nidx, DWORD flags) {
  DWORD n = idx ? nidx : nverts, i, prims = 0;
  int lit, flat;
  if (vt < D3DVT_VERTEX || vt > D3DVT_TLVERTEX)
    return D3DERR_INVALIDVERTEXTYPE;
  if (pt < D3DPT_POINTLIST || pt > D3DPT_TRIANGLEFAN)
    return D3DERR_INVALIDPRIMITIVETYPE;
  if (!verts || (idx == NULL && nidx))
    return DDERR_INVALIDPARAMS;
  if (idx) {
    for (i = 0; i < nidx; i++)
      if (idx[i] >= nverts)
        return DDERR_INVALIDPARAMS;
  }
  if (!n)
    return D3D_OK;
  if (vt != D3DVT_TLVERTEX && !dev->cur)
    return D3DERR_NOCURRENTVIEWPORT;
  if (!d3d_device_prepare(dev))
    return D3DERR_INVALID_DEVICE;
  lit = setup(dev, vt, flags);
  flat = dev->rs[D3DRENDERSTATE_SHADEMODE] == D3DSHADE_FLAT;
  switch (pt) {
  case D3DPT_POINTLIST:
    glBegin(GL_POINTS);
    for (i = 0; i < n; i++)
      emit(vt, VTX(i), lit);
    glEnd();
    dev->stats.dwPointsDrawn += n;
    break;
  case D3DPT_LINELIST:
  case D3DPT_LINESTRIP:
    /* GL uses the last vertex of a flat line, D3D the first. */
    glBegin(GL_LINES);
    if (pt == D3DPT_LINELIST) {
      for (i = 0; i + 1 < n; i += 2) {
        emit(vt, VTX(flat ? i + 1 : i), lit);
        emit(vt, VTX(flat ? i : i + 1), lit);
        prims++;
      }
    } else {
      for (i = 0; i + 1 < n; i++) {
        emit(vt, VTX(flat ? i + 1 : i), lit);
        emit(vt, VTX(flat ? i : i + 1), lit);
        prims++;
      }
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
          emit(vt, VTX(i + 1), lit);
          emit(vt, VTX(i + 2), lit);
          emit(vt, VTX(i), lit);
          prims++;
        }
      } else if (pt == D3DPT_TRIANGLESTRIP) {
        for (i = 0; i + 2 < n; i++) {
          if (i & 1) {
            emit(vt, VTX(i + 2), lit);
            emit(vt, VTX(i + 1), lit);
          } else {
            emit(vt, VTX(i + 1), lit);
            emit(vt, VTX(i + 2), lit);
          }
          emit(vt, VTX(i), lit);
          prims++;
        }
      } else {
        for (i = 1; i + 1 < n; i++) {
          emit(vt, VTX(i + 1), lit);
          emit(vt, VTX(0), lit);
          emit(vt, VTX(i), lit);
          prims++;
        }
      }
      glEnd();
    } else {
      glBegin(pt == D3DPT_TRIANGLELIST
                  ? GL_TRIANGLES
                  : (pt == D3DPT_TRIANGLESTRIP ? GL_TRIANGLE_STRIP : GL_TRIANGLE_FAN));
      for (i = 0; i < n; i++)
        emit(vt, VTX(i), lit);
      glEnd();
      prims = pt == D3DPT_TRIANGLELIST ? n / 3 : (n >= 3 ? n - 2 : 0);
    }
    dev->stats.dwTrianglesDrawn += prims;
    break;
  }
  glDisable(GL_SCISSOR_TEST);
  dev->stats.dwVerticesProcessed += n;
  dev->dirty = 1;
  return D3D_OK;
}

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
  for (i = 0; i < D3D_NUM_LS; i++)
    dev->ls[i] = 0;
  dev->ls[D3DLIGHTSTATE_COLORMODEL] = D3DCOLOR_RGB;
  dev->ls[D3DLIGHTSTATE_FOGMODE] = D3DFOG_NONE;
  dev->ls[D3DLIGHTSTATE_FOGSTART] = float_dw(0.0f);
  dev->ls[D3DLIGHTSTATE_FOGEND] = float_dw(1.0f);
  dev->ls[D3DLIGHTSTATE_FOGDENSITY] = float_dw(1.0f);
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
  if (r)
    return r;
  while (dev->vps)
    d3d_viewport_detach(dev->vps);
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

/* Starts a primitive of vertices that Vertex gives. */
static HRESULT STDMETHODCALLTYPE dev_Begin(IDirect3DDevice2 FAR *This, D3DPRIMITIVETYPE pt,
                                           D3DVERTEXTYPE vt, DWORD flags) {
  d3d_device *dev = DEV(This);
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  dev->in_begin = 1;
  dev->begin_indexed = 0;
  dev->begin_pt = pt;
  dev->begin_vt = vt;
  dev->begin_flags = flags;
  dev->begin_nverts = 0;
  return D3D_OK;
}

/* Starts a primitive of the vertices verts and of indices that Index
 * gives. */
static HRESULT STDMETHODCALLTYPE dev_BeginIndexed(IDirect3DDevice2 FAR *This, D3DPRIMITIVETYPE pt,
                                                  D3DVERTEXTYPE vt, LPVOID verts, DWORD n,
                                                  DWORD flags) {
  d3d_device *dev = DEV(This);
  if (dev->in_begin)
    return D3DERR_INBEGIN;
  if (!verts)
    return DDERR_INVALIDPARAMS;
  dev->in_begin = 1;
  dev->begin_indexed = 1;
  dev->begin_pt = pt;
  dev->begin_vt = vt;
  dev->begin_flags = flags;
  dev->begin_ext = (const BYTE *)verts;
  dev->begin_nverts = n;
  dev->begin_nidx = 0;
  return D3D_OK;
}

/* Adds a vertex to the primitive of Begin. */
static HRESULT STDMETHODCALLTYPE dev_Vertex(IDirect3DDevice2 FAR *This, LPVOID v) {
  d3d_device *dev = DEV(This);
  if (!dev->in_begin || dev->begin_indexed)
    return D3DERR_NOTINBEGIN;
  if (!v)
    return DDERR_INVALIDPARAMS;
  if (!grow((void **)&dev->begin_verts, &dev->begin_cap, dev->begin_nverts, VERTEX_SIZE))
    return E_OUTOFMEMORY;
  memcpy(dev->begin_verts + (size_t)dev->begin_nverts * VERTEX_SIZE, v, VERTEX_SIZE);
  dev->begin_nverts++;
  return D3D_OK;
}

/* Adds an index to the primitive of BeginIndexed. */
static HRESULT STDMETHODCALLTYPE dev_Index(IDirect3DDevice2 FAR *This, WORD i) {
  d3d_device *dev = DEV(This);
  if (!dev->in_begin || !dev->begin_indexed)
    return D3DERR_NOTINBEGIN;
  if (!grow((void **)&dev->begin_idx, &dev->begin_idxcap, dev->begin_nidx, sizeof(WORD)))
    return E_OUTOFMEMORY;
  dev->begin_idx[dev->begin_nidx++] = i;
  return D3D_OK;
}

/* Draws the primitive of Begin or BeginIndexed. */
static HRESULT STDMETHODCALLTYPE dev_End(IDirect3DDevice2 FAR *This, DWORD flags) {
  d3d_device *dev = DEV(This);
  (void)flags;
  if (!dev->in_begin)
    return D3DERR_NOTINBEGIN;
  dev->in_begin = 0;
  if (dev->begin_indexed)
    return draw(dev, dev->begin_pt, dev->begin_vt, dev->begin_ext, dev->begin_nverts,
                dev->begin_idx, dev->begin_nidx, dev->begin_flags);
  return draw(dev, dev->begin_pt, dev->begin_vt, dev->begin_verts, dev->begin_nverts, NULL, 0,
              dev->begin_flags);
}

/* Gives a render state. */
static HRESULT STDMETHODCALLTYPE dev_GetRenderState(IDirect3DDevice2 FAR *This,
                                                    D3DRENDERSTATETYPE t, LPDWORD v) {
  d3d_device *dev = DEV(This);
  if (!v || t < 1 || t >= D3D_NUM_RS)
    return DDERR_INVALIDPARAMS;
  *v = dev->rs[t];
  return D3D_OK;
}

/* Changes a render state. TEXTUREADDRESS sets the U and V states. */
static HRESULT STDMETHODCALLTYPE dev_SetRenderState(IDirect3DDevice2 FAR *This,
                                                    D3DRENDERSTATETYPE t, DWORD v) {
  if (t < 1 || t >= D3D_NUM_RS)
    return DDERR_INVALIDPARAMS;
  d3d_device_set_rs(DEV(This), t, v);
  return D3D_OK;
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

/* Gives the matrix of a transform state. */
static D3DMATRIX *xform(d3d_device *dev, D3DTRANSFORMSTATETYPE t) {
  switch (t) {
  case D3DTRANSFORMSTATE_WORLD:
    return &dev->world;
  case D3DTRANSFORMSTATE_VIEW:
    return &dev->view;
  case D3DTRANSFORMSTATE_PROJECTION:
    return &dev->proj;
  default:
    return NULL;
  }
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

static const IDirect3DDevice2Vtbl dev_vtbl = {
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
  dev->iface.lpVtbl = (void *)&dev_vtbl;   /* const in some headers only */
  dev->iface1.lpVtbl = (void *)&dev1_vtbl; /* const in some headers only */
  dev->ref = 1;
  dev->d3d = d3d;
  d3d->iface.lpVtbl->AddRef(&d3d->iface);
  attach_rt(dev, rt);
  default_states(dev);
  identity(&dev->world);
  identity(&dev->view);
  identity(&dev->proj);
  if (!size_shadow(dev)) {
    dev_Release(&dev->iface);
    return E_OUTOFMEMORY;
  }
  *out = &dev->iface;
  return D3D_OK;
}
