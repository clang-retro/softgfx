/* coreres.c - the resources and the formats of the core of Direct3D 8
 * and 9.
 *
 * A texture keeps its texels in system memory, in the format of the
 * program. softgfx converts them to 32-bit ARGB (or sends the DXT blocks)
 * and sends them to softgl when a stage uses the texture and the texels
 * changed. A render target or a depth stencil surface has a DirectDraw
 * surface, which the DirectX 7 device draws to.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>
#include "core_int.h"

/* ---- Formats ---- */

/* The kinds of formats. */
enum { K_RGB, K_LUM, K_PAL, K_DXT, K_DEPTH };

/* The uses of a format (bits of core_fmt.uses). */
#define U_TEX (1 << D3DC_USE_TEXTURE)
#define U_CUBE (1 << D3DC_USE_CUBE)
#define U_VOL (1 << D3DC_USE_VOLUME)
#define U_RT (1 << D3DC_USE_RENDERTARGET)
#define U_DEPTH (1 << D3DC_USE_DEPTH)
#define U_BACK (1 << D3DC_USE_BACKBUFFER)
#define U_DISP (1 << D3DC_USE_DISPLAY)
#define U_ALLTEX (U_TEX | U_CUBE | U_VOL)

/* A format: its D3DFORMAT number, its bits for each pixel, its kind,
 * its uses and its masks. A K_RGB format has the red, green, blue and
 * alpha masks; K_LUM has the luminance mask and the alpha mask; K_PAL
 * has the index mask and the alpha mask. */
typedef struct core_fmt {
  uint32_t fmt;
  uint8_t bits, kind;
  uint16_t uses;
  uint32_t m[4];
} core_fmt;

static const core_fmt formats[] = {
    {21, 32, K_RGB, U_ALLTEX | U_RT | U_BACK, {0xFF0000, 0xFF00, 0xFF, 0xFF000000UL}}, /* A8R8G8B8 */
    {22, 32, K_RGB, U_ALLTEX | U_RT | U_BACK | U_DISP, {0xFF0000, 0xFF00, 0xFF, 0}}, /* X8R8G8B8 */
    {20, 24, K_RGB, U_ALLTEX, {0xFF0000, 0xFF00, 0xFF, 0}},                         /* R8G8B8 */
    {23, 16, K_RGB, U_ALLTEX | U_RT | U_BACK | U_DISP, {0xF800, 0x7E0, 0x1F, 0}},   /* R5G6B5 */
    {24, 16, K_RGB, U_ALLTEX | U_RT | U_BACK | U_DISP, {0x7C00, 0x3E0, 0x1F, 0}},   /* X1R5G5B5 */
    {25, 16, K_RGB, U_ALLTEX | U_RT | U_BACK, {0x7C00, 0x3E0, 0x1F, 0x8000}},       /* A1R5G5B5 */
    {26, 16, K_RGB, U_ALLTEX, {0xF00, 0xF0, 0xF, 0xF000}},                          /* A4R4G4B4 */
    {27, 8, K_RGB, U_ALLTEX, {0xE0, 0x1C, 0x3, 0}},                                 /* R3G3B2 */
    {28, 8, K_RGB, U_ALLTEX, {0, 0, 0, 0xFF}},                                      /* A8 */
    {29, 16, K_RGB, U_ALLTEX, {0xE0, 0x1C, 0x3, 0xFF00}},                           /* A8R3G3B2 */
    {30, 16, K_RGB, U_ALLTEX, {0xF00, 0xF0, 0xF, 0}},                               /* X4R4G4B4 */
    {31, 32, K_RGB, U_ALLTEX, {0x3FF, 0xFFC00, 0x3FF00000, 0xC0000000UL}},          /* A2B10G10R10 */
    {32, 32, K_RGB, U_ALLTEX, {0xFF, 0xFF00, 0xFF0000, 0xFF000000UL}},              /* A8B8G8R8 */
    {33, 32, K_RGB, U_ALLTEX, {0xFF, 0xFF00, 0xFF0000, 0}},                         /* X8B8G8R8 */
    {34, 32, K_RGB, U_ALLTEX, {0xFFFF, 0xFFFF0000UL, 0, 0}},                        /* G16R16 */
    {35, 32, K_RGB, U_ALLTEX, {0x3FF00000, 0xFFC00, 0x3FF, 0xC0000000UL}},          /* A2R10G10B10 */
    {40, 16, K_PAL, U_ALLTEX, {0xFF, 0, 0, 0xFF00}},                                /* A8P8 */
    {41, 8, K_PAL, U_ALLTEX, {0xFF, 0, 0, 0}},                                      /* P8 */
    {50, 8, K_LUM, U_ALLTEX, {0xFF, 0, 0, 0}},                                      /* L8 */
    {51, 16, K_LUM, U_ALLTEX, {0xFF, 0, 0, 0xFF00}},                                /* A8L8 */
    {52, 8, K_LUM, U_ALLTEX, {0xF, 0, 0, 0xF0}},                                    /* A4L4 */
    {81, 16, K_LUM, U_ALLTEX, {0xFFFF, 0, 0, 0}},                                   /* L16 */
    {0x31545844UL, 4, K_DXT, U_TEX | U_CUBE, {0, 0, 0, 0}},                         /* DXT1 */
    {0x32545844UL, 8, K_DXT, U_TEX | U_CUBE, {0, 0, 0, 0}},                         /* DXT2 */
    {0x33545844UL, 8, K_DXT, U_TEX | U_CUBE, {0, 0, 0, 0}},                         /* DXT3 */
    {0x34545844UL, 8, K_DXT, U_TEX | U_CUBE, {0, 0, 0, 0}},                         /* DXT4 */
    {0x35545844UL, 8, K_DXT, U_TEX | U_CUBE, {0, 0, 0, 0}},                         /* DXT5 */
    {70, 16, K_DEPTH, U_DEPTH, {0, 0, 0, 0}},                                       /* D16_LOCKABLE */
    {71, 32, K_DEPTH, U_DEPTH, {0, 0, 0, 0}},                                       /* D32 */
    {73, 16, K_DEPTH, U_DEPTH, {0, 0, 0, 0}},                                       /* D15S1 */
    {75, 32, K_DEPTH, U_DEPTH, {0, 0, 0, 0}},                                       /* D24S8 */
    {77, 32, K_DEPTH, U_DEPTH, {0, 0, 0, 0}},                                       /* D24X8 */
    {79, 32, K_DEPTH, U_DEPTH, {0, 0, 0, 0}},                                       /* D24X4S4 */
    {80, 16, K_DEPTH, U_DEPTH, {0, 0, 0, 0}},                                       /* D16 */
};

/* Gives the format entry of fmt, or NULL. */
static const core_fmt *find_fmt(uint32_t fmt) {
  size_t i;
  for (i = 0; i < sizeof(formats) / sizeof(formats[0]); i++)
    if (formats[i].fmt == fmt)
      return &formats[i];
  return NULL;
}

/* Gives 1 when softgfx can use the format for the use. */
int d3dc_format_ok(uint32_t format, int use) {
  const core_fmt *f = find_fmt(format);
  return f && (f->uses & (1 << use)) != 0;
}

/* Gives the bits of a pixel of the format, or 0. */
int d3dc_format_bits(uint32_t format) {
  const core_fmt *f = find_fmt(format);
  return f ? f->bits : 0;
}

/* Gives 1 for a DXT format. */
int d3dc_format_dxt(uint32_t format) {
  const core_fmt *f = find_fmt(format);
  return f && f->kind == K_DXT;
}

/* The shift and the largest value of each channel of a format, for the
 * conversions. */
typedef struct core_chans {
  const core_fmt *f;
  int bytes;
  int shift[4];
  uint32_t max[4];
} core_chans;

/* Fills c for the format f. */
static void chans_of(core_chans *c, const core_fmt *f) {
  int i;
  c->f = f;
  c->bytes = f->bits / 8;
  for (i = 0; i < 4; i++) {
    uint32_t m = f->m[i];
    c->shift[i] = 0;
    while (m && !(m & 1)) {
      m >>= 1;
      c->shift[i]++;
    }
    c->max[i] = m;
  }
}

/* Gives the 8-bit value of the channel i of the pixel v. */
static uint32_t chan8(const core_chans *c, int i, uint32_t v) {
  uint32_t x = (v & c->f->m[i]) >> c->shift[i];
  return c->max[i] == 255 ? x : (x * 255 + c->max[i] / 2) / c->max[i];
}

/* Gives the value of the channel i for the 8-bit value x. */
static uint32_t chan_to(const core_chans *c, int i, uint32_t x) {
  if (!c->f->m[i])
    return 0;
  return ((x * c->max[i] + 127) / 255) << c->shift[i];
}

/* Reads the pixel at p (bytes bytes, little endian). */
static uint32_t read_px(const uint8_t *p, int bytes) {
  switch (bytes) {
  case 1:
    return p[0];
  case 2:
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
  case 3:
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
  default:
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
  }
}

/* Writes the pixel v at p. */
static void write_px(uint8_t *p, int bytes, uint32_t v) {
  int i;
  for (i = 0; i < bytes; i++)
    p[i] = (uint8_t)(v >> (8 * i));
}

/* Converts n pixels at src to 0xAARRGGBB at dst. pal is the palette of
 * a paletted format, or NULL. */
static void decode_row(const core_chans *c, const uint8_t *src, uint32_t *dst, int n,
                       const core_pal *pal) {
  const core_fmt *f = c->f;
  int x;
  if (f->fmt == 21 || f->fmt == 22) {
    /* A8R8G8B8 and X8R8G8B8: the bytes are the ARGB value. */
    memcpy(dst, src, (size_t)n * 4);
    if (f->fmt == 22)
      for (x = 0; x < n; x++)
        dst[x] |= 0xFF000000UL;
    return;
  }
  for (x = 0; x < n; x++, src += c->bytes) {
    uint32_t v = read_px(src, c->bytes), r, g, b, a = f->m[3] ? chan8(c, 3, v) : 255;
    if (f->kind == K_LUM) {
      r = g = b = chan8(c, 0, v);
    } else if (f->kind == K_PAL) {
      const BYTE *e = pal ? pal->e[v & 0xFF] : NULL;
      r = e ? e[0] : 0;
      g = e ? e[1] : 0;
      b = e ? e[2] : 0;
      if (!f->m[3])
        a = e ? e[3] : 255;
    } else if (!f->m[0] && !f->m[1] && !f->m[2]) {
      r = g = b = 0; /* an alpha format */
    } else {
      r = f->m[0] ? chan8(c, 0, v) : 255;
      g = f->m[1] ? chan8(c, 1, v) : 255;
      b = f->m[2] ? chan8(c, 2, v) : 255;
    }
    dst[x] = (a << 24) | (r << 16) | (g << 8) | b;
  }
}

/* Converts the 0xAARRGGBB value v to a pixel of the format of c. */
static uint32_t encode_px(const core_chans *c, uint32_t v) {
  uint32_t r = (v >> 16) & 0xFF, g = (v >> 8) & 0xFF, b = v & 0xFF, a = v >> 24;
  if (c->f->kind == K_LUM)
    return chan_to(c, 0, (r * 77 + g * 150 + b * 29) >> 8) | chan_to(c, 3, a);
  return chan_to(c, 0, r) | chan_to(c, 1, g) | chan_to(c, 2, b) | chan_to(c, 3, a);
}

/* ---- Surfaces ---- */

/* Gives the bytes of a row of the format (a row of 4 x 4 blocks for
 * DXT) for a width of w pixels, and the number of rows for a height of h
 * pixels. */
static void row_bytes(uint32_t format, UINT w, UINT h, long *pitch, UINT *rows) {
  const core_fmt *f = find_fmt(format);
  if (f && f->kind == K_DXT) {
    *pitch = (long)((w + 3) / 4) * (f->bits == 4 ? 8 : 16);
    *rows = (h + 3) / 4;
  } else {
    *pitch = (long)w * (f ? f->bits / 8 : 4);
    *rows = h;
  }
}

/* Gives the bytes of the surface. */
UINT d3dc_surf_size(const d3dc_surf *s) {
  return (UINT)(s->slice * (long)(s->depth ? s->depth : 1));
}

/* Makes a surface object of the size and the format, with memory for its
 * pixels when mem is 1. */
static d3dc_surf *surf_new(d3dc_device *d, int kind, UINT w, UINT h, UINT depth,
                           uint32_t format, int mem) {
  d3dc_surf *s = (d3dc_surf *)calloc(1, sizeof(*s));
  UINT rows;
  if (!s)
    return NULL;
  s->lpVtbl = kind == D3DC_VOLUME ? d->vt.volume : d->vt.surface;
  s->ref = 1;
  s->dev = d;
  s->kind = kind;
  s->format = format;
  s->width = w;
  s->height = h;
  s->depth = depth ? depth : 1;
  s->lockable = TRUE;
  row_bytes(format, w, h, &s->pitch, &rows);
  s->slice = s->pitch * (long)rows;
  if (mem) {
    s->mem = calloc((size_t)s->slice * s->depth, 1);
    if (!s->mem) {
      free(s);
      return NULL;
    }
    s->bits = (uint8_t *)s->mem;
  }
  return s;
}

/* Frees a surface object and its memory or its DirectDraw surface. */
static void surf_free(d3dc_surf *s) {
  sgfx_bits_dc_close((sgfx_bits_dc *)s->dc, NULL);
  dd_surface *dds = CORE_DDS(s);
  d3dc_priv_free_all(&s->priv);
  if (dds)
    dds->iface3.lpVtbl->Release(&dds->iface3);
  free(s->mem);
  free(s);
}

/* Makes a render target or a depth stencil surface with a DirectDraw
 * surface. */
HRESULT core_surf_dds(d3dc_device *d, UINT w, UINT h, uint32_t format, DWORD usage, int owned,
                      d3dc_surf **out) {
  const core_fmt *f = find_fmt(format);
  int depth = (usage & D3DC_USAGE_DEPTHSTENCIL) != 0;
  DDSURFACEDESC desc;
  LPDIRECTDRAWSURFACE s1 = NULL;
  d3dc_surf *s;
  dd_surface *dds;
  HRESULT hr;
  *out = NULL;
  if (!f || (depth ? f->kind != K_DEPTH : !(f->uses & U_RT)) || !w || !h || w > 32767 ||
      h > 32767)
    return D3DC_INVALIDCALL;
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  desc.dwWidth = w;
  desc.dwHeight = h;
  if (depth) {
    desc.dwFlags |= DDSD_ZBUFFERBITDEPTH;
    desc.dwZBufferBitDepth = f->bits;
    desc.ddsCaps.dwCaps = DDSCAPS_ZBUFFER | DDSCAPS_SYSTEMMEMORY;
  } else {
    desc.dwFlags |= DDSD_PIXELFORMAT;
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_SYSTEMMEMORY;
    desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
    desc.ddpfPixelFormat.dwFlags = DDPF_RGB | (f->m[3] ? DDPF_ALPHAPIXELS : 0);
    desc.ddpfPixelFormat.dwRGBBitCount = f->bits;
    desc.ddpfPixelFormat.dwRBitMask = f->m[0];
    desc.ddpfPixelFormat.dwGBitMask = f->m[1];
    desc.ddpfPixelFormat.dwBBitMask = f->m[2];
    desc.ddpfPixelFormat.dwRGBAlphaBitMask = f->m[3];
  }
  hr = dd_surface_create(d->dd, &desc, &s1);
  if (FAILED(hr))
    return hr == DDERR_OUTOFMEMORY ? E_OUTOFMEMORY : D3DC_INVALIDCALL;
  dds = dd_surf(s1);
  s = surf_new(d, D3DC_SURFACE, w, h, 1, format, 0);
  if (!s) {
    s1->lpVtbl->Release(s1);
    return E_OUTOFMEMORY;
  }
  s->dds = dds;
  s->bits = dds->bits.bits;
  s->pitch = dds->bits.pitch;
  s->slice = s->pitch * (long)h;
  s->usage = usage;
  s->pool = D3DC_POOL_DEFAULT;
  s->lockable = !depth || format == 70; /* D3DFMT_D16_LOCKABLE */
  if (!owned)
    d3dc_device_addref(d);
  *out = s;
  return D3D_OK;
}

/* Makes a standalone surface. */
HRESULT d3dc_surf_create(d3dc_device *d, UINT w, UINT h, uint32_t format, DWORD usage,
                         uint32_t pool, BOOL lockable, d3dc_surf **out) {
  d3dc_surf *s;
  HRESULT hr;
  if (!out)
    return D3DC_INVALIDCALL;
  *out = NULL;
  if (usage & (D3DC_USAGE_RENDERTARGET | D3DC_USAGE_DEPTHSTENCIL)) {
    hr = core_surf_dds(d, w, h, format, usage, 0, &s);
    if (FAILED(hr))
      return hr;
    if (usage & D3DC_USAGE_RENDERTARGET)
      s->lockable = lockable;
    *out = s;
    return D3D_OK;
  }
  if (!find_fmt(format) || !w || !h || find_fmt(format)->kind == K_DEPTH)
    return D3DC_INVALIDCALL;
  s = surf_new(d, D3DC_SURFACE, w, h, 1, format, 1);
  if (!s)
    return E_OUTOFMEMORY;
  s->pool = pool;
  d3dc_device_addref(d);
  *out = s;
  return D3D_OK;
}

/* Frees a surface that the core owns. */
void core_surf_destroy(d3dc_surf *s) {
  if (s)
    surf_free(s);
}

/* Adds or removes a reference of the core. */
void core_hold(d3dc_surf *s, int add) {
  if (!s || s->implicit)
    return;
  if (add)
    d3dc_surf_addref(s);
  else
    d3dc_surf_release(s);
}

/* Adds a reference. A level gives its references to its texture, and an
 * implicit surface to its swap chain or its device. */
ULONG d3dc_surf_addref(d3dc_surf *s) {
  if (s->owner)
    return d3dc_res_addref(s->owner);
  if (s->implicit == D3DC_IMPLICIT_SWAP)
    return d3dc_swap_addref((d3dc_swap *)s->container);
  if (s->implicit == D3DC_IMPLICIT_DEVICE)
    return d3dc_device_addref(s->dev);
  return ++s->ref;
}

/* Removes a reference and frees a standalone surface after the last
 * one. */
ULONG d3dc_surf_release(d3dc_surf *s) {
  d3dc_device *d = s->dev;
  if (s->owner)
    return d3dc_res_release(s->owner);
  if (s->implicit == D3DC_IMPLICIT_SWAP)
    return d3dc_swap_release((d3dc_swap *)s->container);
  if (s->implicit == D3DC_IMPLICIT_DEVICE)
    return d3dc_device_release(d);
  if (--s->ref)
    return s->ref;
  surf_free(s);
  d3dc_device_release(d);
  return 0;
}

/* Gives the pixels of s after the device wrote what it drew. */
static uint8_t *surf_bits(d3dc_surf *s) {
  dd_surface *dds = CORE_DDS(s);
  if (dds)
    DD_SYNC(dds);
  return s->bits;
}

/* Tells that the pixels of s changed. */
static void surf_changed(d3dc_surf *s) {
  dd_surface *dds = CORE_DDS(s);
  if (dds)
    dds->serial++;
  if (s->owner)
    s->owner->serial++;
}

/* Locks a rectangle or a box of s. */
HRESULT d3dc_surf_lock(d3dc_surf *s, const RECT *r, const UINT *box, DWORD flags, void **bits,
                       INT *pitch, INT *slice) {
  const core_fmt *f = find_fmt(s->format);
  long x = 0, y = 0, z = 0;
  uint8_t *p;
  if (!bits || s->locked || !s->lockable || !f)
    return D3DC_INVALIDCALL;
  *bits = NULL;
  if (r) {
    if (r->left < 0 || r->top < 0 || r->right > (LONG)s->width || r->bottom > (LONG)s->height ||
        r->left >= r->right || r->top >= r->bottom)
      return D3DC_INVALIDCALL;
    x = r->left;
    y = r->top;
  } else if (box) {
    if (box[3] > s->width || box[4] > s->height || box[5] > s->depth || box[0] >= box[3] ||
        box[1] >= box[4] || box[2] >= box[5])
      return D3DC_INVALIDCALL;
    x = (long)box[0];
    y = (long)box[1];
    z = (long)box[2];
  }
  p = surf_bits(s);
  if (!p)
    return D3DC_INVALIDCALL;
  if (f->kind == K_DXT) {
    if ((x & 3) || (y & 3))
      return D3DC_INVALIDCALL;
    p += (y / 4) * s->pitch + (x / 4) * (f->bits == 4 ? 8 : 16);
  } else {
    p += y * s->pitch + x * (f->bits / 8);
  }
  p += z * s->slice;
  *bits = p;
  if (pitch)
    *pitch = (INT)s->pitch;
  if (slice)
    *slice = (INT)s->slice;
  s->locked = 1;
  s->lock_flags = flags;
  return D3D_OK;
}

/* Unlocks s. */
HRESULT d3dc_surf_unlock(d3dc_surf *s) {
  if (!s->locked)
    return D3DC_INVALIDCALL;
  s->locked = 0;
  if (!(s->lock_flags & D3DC_LOCK_READONLY))
    surf_changed(s);
  return D3D_OK;
}

/* Gives the format of the pixels of a surface of the Direct3D format
 * format for a GDI DC, or 0 when GDI cannot show it. */
static int dc_format(uint32_t format, sgfx_format *f) {
  switch (format) {
  case 20: /* D3DFMT_R8G8B8 */
  case 22: /* D3DFMT_X8R8G8B8 */
    f->bpp = format == 20 ? 24 : 32;
    f->rmask = 0xFF0000;
    f->gmask = 0xFF00;
    f->bmask = 0xFF;
    return 1;
  case 23: /* D3DFMT_R5G6B5 */
  case 24: /* D3DFMT_X1R5G5B5 */
    f->bpp = 16;
    f->rmask = format == 23 ? 0xF800 : 0x7C00;
    f->gmask = format == 23 ? 0x7E0 : 0x3E0;
    f->bmask = 0x1F;
    return 1;
  default:
    return 0;
  }
}

/* Fills b with the pixels of the 2D surface s, in the format f. */
static void dc_bits(d3dc_surf *s, const sgfx_format *f, sgfx_bits *b) {
  memset(b, 0, sizeof(*b));
  b->bits = surf_bits(s);
  b->pitch = s->pitch;
  b->width = (int)s->width;
  b->height = (int)s->height;
  b->fmt = *f;
}

HRESULT d3dc_surf_get_dc(d3dc_surf *s, HDC *hdc) {
  sgfx_format f;
  sgfx_bits b;
  void *h = NULL;
  if (!hdc)
    return D3DC_INVALIDCALL;
  *hdc = NULL;
  if (s->kind != D3DC_SURFACE || s->locked || !dc_format(s->format, &f))
    return D3DC_INVALIDCALL;
  dc_bits(s, &f, &b);
  if (!b.bits)
    return D3DC_INVALIDCALL;
  s->dc = sgfx_bits_dc_open(&b, &h);
  if (!s->dc)
    return D3DC_INVALIDCALL;
  s->locked = 1;
  s->lock_flags = 0;
  *hdc = (HDC)(uintptr_t)h;
  return D3D_OK;
}

HRESULT d3dc_surf_release_dc(d3dc_surf *s) {
  sgfx_format f;
  sgfx_bits b;
  if (!s->dc || !dc_format(s->format, &f))
    return D3DC_INVALIDCALL;
  dc_bits(s, &f, &b);
  sgfx_bits_dc_close((sgfx_bits_dc *)s->dc, &b);
  s->dc = NULL;
  return d3dc_surf_unlock(s);
}

/* Copies rectangles of src to dst. The formats must be the same. */
HRESULT d3dc_copy_rects(d3dc_surf *src, const RECT *r, UINT n, d3dc_surf *dst, const POINT *p) {
  const core_fmt *f = find_fmt(src->format);
  RECT full;
  UINT i;
  uint8_t *sb, *db;
  if (!dst || src == dst || !f || src->format != dst->format || f->kind == K_DEPTH)
    return D3DC_INVALIDCALL;
  if (!r) {
    full.left = full.top = 0;
    full.right = (LONG)src->width;
    full.bottom = (LONG)src->height;
    r = &full;
    n = 1;
    p = NULL;
  }
  sb = surf_bits(src);
  db = surf_bits(dst);
  for (i = 0; i < n; i++) {
    long x = r[i].left, y = r[i].top, w = r[i].right - r[i].left, h = r[i].bottom - r[i].top;
    long dx = p ? p[i].x : x, dy = p ? p[i].y : y, row, bpr;
    int bh = 1, bw = f->bits / 8;
    if (w <= 0 || h <= 0 || x < 0 || y < 0 || r[i].right > (LONG)src->width ||
        r[i].bottom > (LONG)src->height || dx < 0 || dy < 0 || dx + w > (long)dst->width ||
        dy + h > (long)dst->height)
      return D3DC_INVALIDCALL;
    if (f->kind == K_DXT) {
      /* Copy whole 4 x 4 blocks. */
      if ((x | y | dx | dy) & 3)
        return D3DC_INVALIDCALL;
      bw = f->bits == 4 ? 8 : 16;
      bh = 4;
      x /= 4;
      dx /= 4;
      w = (w + 3) / 4;
      h = (h + 3) / 4;
      y /= 4;
      dy /= 4;
    }
    bpr = w * bw;
    for (row = 0; row < h; row++)
      memcpy(db + (dy + row) * dst->pitch + dx * bw, sb + (y + row) * src->pitch + x * bw,
             (size_t)bpr);
    (void)bh;
  }
  surf_changed(dst);
  return D3D_OK;
}

/* Copies the rectangle sr of src to the rectangle dr of dst with
 * conversion and stretching. */
HRESULT core_blit(d3dc_surf *src, const sgfx_irect *sr, d3dc_surf *dst, const sgfx_irect *dr,
                  int linear) {
  const core_fmt *sf = find_fmt(src->format), *df = find_fmt(dst->format);
  core_chans sc, dc;
  uint32_t *row0, *row1;
  uint8_t *sb, *db;
  const core_pal *pal = NULL;
  int x, y;
  if (!sf || !df || sf->kind == K_DXT || df->kind == K_DXT || sf->kind == K_DEPTH ||
      df->kind == K_DEPTH || df->kind == K_PAL)
    return D3DC_INVALIDCALL;
  if (sr->w <= 0 || sr->h <= 0 || dr->w <= 0 || dr->h <= 0)
    return D3D_OK;
  chans_of(&sc, sf);
  chans_of(&dc, df);
  if (sf->kind == K_PAL && src->dev->cur_pal < src->dev->npals)
    pal = &src->dev->pals[src->dev->cur_pal];
  row0 = (uint32_t *)malloc((size_t)sr->w * 8);
  if (!row0)
    return E_OUTOFMEMORY;
  row1 = row0 + sr->w;
  sb = surf_bits(src);
  db = surf_bits(dst);
  for (y = 0; y < dr->h; y++) {
    uint8_t *out = db + (long)(dr->y + y) * dst->pitch + (long)dr->x * dc.bytes;
    /* The source row in 16.16 fixed point, at the centers of the
     * pixels. */
    long fy = ((2L * y + 1) * sr->h * 32768L) / dr->h - 32768L, sy, wy;
    if (fy < 0)
      fy = 0;
    sy = fy >> 16;
    wy = linear ? (fy & 0xFFFF) >> 8 : 0;
    if (!linear)
      sy = ((long)y * sr->h) / dr->h;
    decode_row(&sc, sb + (long)(sr->y + sy) * src->pitch + (long)sr->x * sc.bytes, row0, sr->w,
               pal);
    if (wy && sy + 1 < sr->h)
      decode_row(&sc, sb + (long)(sr->y + sy + 1) * src->pitch + (long)sr->x * sc.bytes, row1,
                 sr->w, pal);
    else
      wy = 0;
    for (x = 0; x < dr->w; x++) {
      uint32_t v;
      if (linear) {
        long fx = ((2L * x + 1) * sr->w * 32768L) / dr->w - 32768L, sx, wx, k;
        uint32_t a, b, c, e;
        if (fx < 0)
          fx = 0;
        sx = fx >> 16;
        wx = (fx & 0xFFFF) >> 8;
        if (sx + 1 >= sr->w)
          wx = 0;
        a = row0[sx];
        b = wx ? row0[sx + 1] : a;
        c = wy ? row1[sx] : a;
        e = wy ? (wx ? row1[sx + 1] : c) : b;
        v = 0;
        for (k = 0; k < 32; k += 8) {
          uint32_t top = (((a >> k) & 0xFF) * (256 - wx) + ((b >> k) & 0xFF) * wx) >> 8;
          uint32_t bot = (((c >> k) & 0xFF) * (256 - wx) + ((e >> k) & 0xFF) * wx) >> 8;
          v |= ((top * (256 - wy) + bot * wy) >> 8) << k;
        }
      } else {
        v = row0[((long)x * sr->w) / dr->w];
      }
      write_px(out + (long)x * dc.bytes, dc.bytes, encode_px(&dc, v));
    }
  }
  free(row0);
  surf_changed(dst);
  return D3D_OK;
}

/* Clips the rectangle rc (NULL: all) to the surface s. Gives 0 when the
 * rectangle is not in the surface. */
static int surf_rect(const d3dc_surf *s, const RECT *rc, sgfx_irect *r) {
  if (!rc) {
    r->x = r->y = 0;
    r->w = (int)s->width;
    r->h = (int)s->height;
    return 1;
  }
  if (rc->left < 0 || rc->top < 0 || rc->right > (LONG)s->width ||
      rc->bottom > (LONG)s->height || rc->left >= rc->right || rc->top >= rc->bottom)
    return 0;
  r->x = rc->left;
  r->y = rc->top;
  r->w = rc->right - rc->left;
  r->h = rc->bottom - rc->top;
  return 1;
}

/* Copies a rectangle with conversion and stretching (StretchRect). */
HRESULT d3dc_stretch_rect(d3dc_surf *src, const RECT *sr, d3dc_surf *dst, const RECT *dr,
                          int linear) {
  sgfx_irect a, b;
  if (!src || !dst || src == dst || !surf_rect(src, sr, &a) || !surf_rect(dst, dr, &b))
    return D3DC_INVALIDCALL;
  return core_blit(src, &a, dst, &b, linear);
}

/* Fills a rectangle with a color (ColorFill). */
HRESULT d3dc_color_fill(d3dc_surf *s, const RECT *rc, DWORD c) {
  const core_fmt *f = find_fmt(s->format);
  core_chans ch;
  sgfx_irect r;
  uint8_t *b;
  uint32_t v;
  int x, y;
  if (!f || f->kind == K_DXT || f->kind == K_DEPTH || f->kind == K_PAL || !surf_rect(s, rc, &r))
    return D3DC_INVALIDCALL;
  chans_of(&ch, f);
  v = encode_px(&ch, c);
  b = surf_bits(s);
  for (y = 0; y < r.h; y++) {
    uint8_t *p = b + (long)(r.y + y) * s->pitch + (long)r.x * ch.bytes;
    for (x = 0; x < r.w; x++)
      write_px(p + (long)x * ch.bytes, ch.bytes, v);
  }
  surf_changed(s);
  return D3D_OK;
}

/* ---- Textures ---- */

/* Gives the number of levels of a full mipmap chain for the largest
 * size n. */
static UINT full_levels(UINT n) {
  UINT l = 1;
  while (n > 1) {
    n >>= 1;
    l++;
  }
  return l;
}

/* Makes a texture. */
HRESULT d3dc_tex_create(d3dc_device *d, int kind, UINT w, UINT h, UINT depth, UINT levels,
                        DWORD usage, uint32_t format, uint32_t pool, d3dc_res **out) {
  const core_fmt *f = find_fmt(format);
  int use = kind == D3DC_CUBETEXTURE ? D3DC_USE_CUBE
                                     : (kind == D3DC_VOLUMETEXTURE ? D3DC_USE_VOLUME
                                                                    : D3DC_USE_TEXTURE);
  UINT max = kind == D3DC_CUBETEXTURE ? D3DC_MAX_CUBE
                                      : (kind == D3DC_VOLUMETEXTURE ? D3DC_MAX_VOLUME
                                                                     : D3DC_MAX_TEXTURE);
  UINT big, faces = kind == D3DC_CUBETEXTURE ? 6 : 1, i, fc;
  d3dc_res *t;
  if (!out)
    return D3DC_INVALIDCALL;
  *out = NULL;
  if (kind == D3DC_CUBETEXTURE)
    h = w;
  if (kind != D3DC_VOLUMETEXTURE)
    depth = 1;
  if (!f || !(f->uses & (1 << use)) || !w || !h || !depth || w > max || h > max || depth > max)
    return D3DC_INVALIDCALL;
  if ((usage & D3DC_USAGE_RENDERTARGET) &&
      (kind == D3DC_VOLUMETEXTURE || !(f->uses & U_RT) || pool != D3DC_POOL_DEFAULT))
    return D3DC_INVALIDCALL;
  if (usage & D3DC_USAGE_DEPTHSTENCIL)
    return D3DC_INVALIDCALL;
  big = w > h ? w : h;
  if (depth > big)
    big = depth;
  if (!levels || levels > full_levels(big))
    levels = full_levels(big);
  t = (d3dc_res *)calloc(1, sizeof(*t));
  if (!t)
    return E_OUTOFMEMORY;
  t->lpVtbl = kind == D3DC_CUBETEXTURE
                  ? d->vt.cube
                  : (kind == D3DC_VOLUMETEXTURE ? d->vt.volume_texture : d->vt.texture);
  t->ref = 1;
  t->dev = d;
  t->kind = kind;
  t->format = format;
  t->usage = usage;
  t->pool = pool;
  t->width = w;
  t->height = h;
  t->depth = depth;
  t->levels = levels;
  t->faces = faces;
  t->sub = (d3dc_surf **)calloc((size_t)faces * levels, sizeof(*t->sub));
  if (!t->sub) {
    free(t);
    return E_OUTOFMEMORY;
  }
  d3dc_device_addref(d);
  *out = t; /* d3dc_res_release frees what follows on failure */
  for (fc = 0; fc < faces; fc++) {
    for (i = 0; i < levels; i++) {
      UINT lw = w >> i, lh = h >> i, ld = depth >> i;
      d3dc_surf *s = NULL;
      if (!lw)
        lw = 1;
      if (!lh)
        lh = 1;
      if (!ld)
        ld = 1;
      if ((usage & D3DC_USAGE_RENDERTARGET) && i == 0) {
        if (FAILED(core_surf_dds(d, lw, lh, format, D3DC_USAGE_RENDERTARGET, 1, &s)))
          s = NULL;
      } else {
        s = surf_new(d, kind == D3DC_VOLUMETEXTURE ? D3DC_VOLUME : D3DC_SURFACE, lw, lh, ld,
                     format, 1);
      }
      if (!s) {
        d3dc_res_release(t);
        *out = NULL;
        return E_OUTOFMEMORY;
      }
      s->owner = t;
      s->level = i;
      s->face = fc;
      s->usage = usage;
      s->pool = pool;
      t->sub[fc * levels + i] = s;
    }
  }
  return D3D_OK;
}

/* Gives a level surface of a texture. */
d3dc_surf *d3dc_tex_level(d3dc_res *t, UINT face, UINT level) {
  if (!t->sub || face >= t->faces || level >= t->levels)
    return NULL;
  return t->sub[face * t->levels + level];
}

/* Tells that the texels of t changed. */
void d3dc_tex_dirty(d3dc_res *t) {
  t->serial++;
}

/* Copies the levels of src to dst. dst can have fewer levels: they are
 * the last levels of src. */
HRESULT d3dc_update_texture(d3dc_res *src, d3dc_res *dst) {
  UINT fc, i, skip;
  if (!src || !dst || src->kind != dst->kind || src->format != dst->format ||
      dst->levels > src->levels || !src->sub || !dst->sub)
    return D3DC_INVALIDCALL;
  skip = src->levels - dst->levels;
  if ((src->width >> skip) != dst->width || (src->height >> skip) != dst->height)
    return D3DC_INVALIDCALL;
  for (fc = 0; fc < src->faces; fc++) {
    for (i = 0; i < dst->levels; i++) {
      d3dc_surf *a = src->sub[fc * src->levels + i + skip], *b = dst->sub[fc * dst->levels + i];
      uint8_t *sb = surf_bits(a), *db = surf_bits(b);
      long row;
      UINT rows, z;
      long pitch;
      row_bytes(a->format, a->width, a->height, &pitch, &rows);
      for (z = 0; z < a->depth; z++)
        for (row = 0; row < (long)rows; row++)
          memcpy(db + z * b->slice + row * b->pitch, sb + z * a->slice + row * a->pitch,
                 (size_t)pitch);
      surf_changed(b);
    }
  }
  return D3D_OK;
}

/* The GL target of each face of a cube texture (in the order of
 * D3DCUBEMAP_FACES, which is the order of GL). */
static GLenum face_target(const d3dc_res *t, UINT face) {
  if (t->kind == D3DC_CUBETEXTURE)
    return (GLenum)(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face);
  return t->kind == D3DC_VOLUMETEXTURE ? GL_TEXTURE_3D : GL_TEXTURE_2D;
}

/* Gives the serial of the texels of t now: the serial of t, the serials
 * of its render target levels and the palette of a paletted format. */
static unsigned long tex_serial(d3dc_res *t) {
  unsigned long s = t->serial;
  UINT i;
  for (i = 0; i < t->faces * t->levels; i++) {
    dd_surface *dds = CORE_DDS(t->sub[i]);
    if (dds) {
      DD_SYNC(dds);
      s += dds->serial * 31UL;
    }
  }
  if (t->format == 40 || t->format == 41) /* A8P8 and P8 */
    s += t->dev->pal_serial * 7919UL;
  return s;
}

/* Sends the texels of all the levels of t to the bound texture. With
 * srgb, the texture has the sRGB formats: softgl changes the texels to
 * linear values before it filters them. */
static void upload(d3dc_res *t, int srgb) {
  const core_fmt *f = find_fmt(t->format);
  core_chans c;
  const core_pal *pal = NULL;
  uint32_t *buf = NULL;
  UINT fc, i;
  chans_of(&c, f);
  if (f->kind == K_PAL && t->dev->cur_pal < t->dev->npals)
    pal = &t->dev->pals[t->dev->cur_pal];
  GLint ifmt = srgb ? GL_SRGB8_ALPHA8_EXT : GL_RGBA;
  if (f->kind != K_DXT) {
    buf = (uint32_t *)malloc((size_t)t->width * t->height * t->depth * 4);
    if (!buf)
      return;
  }
  for (fc = 0; fc < t->faces; fc++) {
    for (i = 0; i < t->levels; i++) {
      d3dc_surf *s = t->sub[fc * t->levels + i];
      const uint8_t *b = surf_bits(s);
      GLenum target = face_target(t, fc);
      if (f->kind == K_DXT) {
        int dxt = f->bits == 4 ? 0
                  : (t->format == 0x32545844UL || t->format == 0x33545844UL) ? 1
                                                                               : 2;
        static const GLenum lin[3] = {GL_COMPRESSED_RGBA_S3TC_DXT1_EXT,
                                      GL_COMPRESSED_RGBA_S3TC_DXT3_EXT,
                                      GL_COMPRESSED_RGBA_S3TC_DXT5_EXT};
        static const GLenum srgbf[3] = {GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT,
                                        GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT,
                                        GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT};
        GLenum gf = srgb ? srgbf[dxt] : lin[dxt];
        glCompressedTexImage2D(target, (GLint)i, gf, (GLsizei)s->width, (GLsizei)s->height, 0,
                               (GLsizei)s->slice, b);
      } else {
        UINT y, z;
        for (z = 0; z < s->depth; z++)
          for (y = 0; y < s->height; y++)
            decode_row(&c, b + z * s->slice + (long)y * s->pitch,
                       buf + ((size_t)z * s->height + y) * s->width, (int)s->width, pal);
        if (t->kind == D3DC_VOLUMETEXTURE)
          glTexImage3D(GL_TEXTURE_3D, (GLint)i, ifmt, (GLsizei)s->width, (GLsizei)s->height,
                       (GLsizei)s->depth, 0, GL_BGRA, d3d_gl_argb_type(), buf);
        else
          glTexImage2D(target, (GLint)i, ifmt, (GLsizei)s->width, (GLsizei)s->height, 0,
                       GL_BGRA, d3d_gl_argb_type(), buf);
      }
    }
  }
  free(buf);
}

/* Binds the texture t in the current texture unit, with the sRGB
 * formats when srgb is 1. */
GLenum d3dc_res_bind(d3dc_res *t, int srgb, int *levels) {
  GLenum target = t->kind == D3DC_CUBETEXTURE
                      ? GL_TEXTURE_CUBE_MAP
                      : (t->kind == D3DC_VOLUMETEXTURE ? GL_TEXTURE_3D : GL_TEXTURE_2D);
  unsigned long s = tex_serial(t);
  if (!t->gl)
    glGenTextures(1, &t->gl);
  glBindTexture(target, t->gl);
  srgb = srgb ? 1 : 0;
  if (!t->gl_valid || t->gl_serial != s || t->gl_srgb != srgb) {
    upload(t, srgb);
    t->gl_srgb = srgb;
    glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, (GLint)t->levels - 1);
    t->gl_valid = 1;
    t->gl_serial = s;
  }
  *levels = (int)t->levels;
  return target;
}

/* ---- Buffers ---- */

/* Makes a vertex buffer or an index buffer. */
HRESULT d3dc_buf_create(d3dc_device *d, int kind, UINT size, DWORD usage, DWORD fvf,
                        uint32_t format, uint32_t pool, d3dc_res **out) {
  d3dc_res *b;
  if (!out)
    return D3DC_INVALIDCALL;
  *out = NULL;
  if (!size || (kind == D3DC_INDEXBUFFER && format != D3DC_FMT_INDEX16 &&
                format != D3DC_FMT_INDEX32))
    return D3DC_INVALIDCALL;
  if (kind == D3DC_VERTEXBUFFER && fvf && !d3dc_fvf_size(fvf))
    return D3DC_INVALIDCALL;
  b = (d3dc_res *)calloc(1, sizeof(*b));
  if (!b)
    return E_OUTOFMEMORY;
  b->data = (uint8_t *)calloc(size, 1);
  if (!b->data) {
    free(b);
    return E_OUTOFMEMORY;
  }
  b->lpVtbl = kind == D3DC_VERTEXBUFFER ? d->vt.vertex_buffer : d->vt.index_buffer;
  b->ref = 1;
  b->dev = d;
  b->kind = kind;
  b->size = size;
  b->usage = usage;
  b->fvf = kind == D3DC_VERTEXBUFFER ? fvf : 0;
  b->format = kind == D3DC_VERTEXBUFFER ? 100 /* D3DFMT_VERTEXDATA */ : format;
  b->pool = pool;
  d3dc_device_addref(d);
  *out = b;
  return D3D_OK;
}

/* Locks size bytes (0: to the end) of a buffer from the byte off. */
HRESULT d3dc_buf_lock(d3dc_res *b, UINT off, UINT size, void **data) {
  if (!data || off > b->size || (size && size > b->size - off))
    return D3DC_INVALIDCALL;
  *data = b->data + off;
  b->locked++;
  return D3D_OK;
}

/* Unlocks a buffer. */
HRESULT d3dc_buf_unlock(d3dc_res *b) {
  if (!b->locked)
    return D3DC_INVALIDCALL;
  b->locked--;
  return D3D_OK;
}

/* ---- References ---- */

/* Adds a reference. */
ULONG d3dc_res_addref(d3dc_res *r) {
  return ++r->ref;
}

/* Frees the resource r. */
static void res_free(d3dc_res *r) {
  UINT i;
  if (r->sub) {
    for (i = 0; i < r->faces * r->levels; i++)
      if (r->sub[i])
        surf_free(r->sub[i]);
    free(r->sub);
  }
  if (r->gl) {
    /* The textures are shared with the root context. */
    sgl_context *cur = sgl_get_current();
    sgl_make_current(d3d_gl_root());
    glDeleteTextures(1, &r->gl);
    sgl_make_current(cur);
  }
  d3dc_priv_free_all(&r->priv);
  free(r->data);
  free(r);
}

/* Removes a reference and frees the resource after the last one. */
ULONG d3dc_res_release(d3dc_res *r) {
  d3dc_device *d = r->dev;
  if (--r->ref)
    return r->ref;
  res_free(r);
  d3dc_device_release(d);
  return 0;
}

/* Adds or removes a reference of a texture of a stage or of a state
 * block. */
void d3dc_res_ref(d3dc_res *t, int add) {
  if (!t)
    return;
  if (add)
    d3dc_res_addref(t);
  else
    d3dc_res_release(t);
}

/* ---- Private data ---- */

/* An item of private data. */
struct d3dc_priv {
  GUID tag;
  DWORD flags; /* 1: data is an IUnknown pointer with a reference */
  DWORD size;
  void *data;
  d3dc_priv *next;
};

/* Gives the address of the link to the item with the tag, or NULL. */
static d3dc_priv **priv_find(d3dc_priv **list, const GUID *tag) {
  for (; *list; list = &(*list)->next)
    if (dd_guid_equal(&(*list)->tag, tag))
      return list;
  return NULL;
}

/* Frees an item. */
static void priv_del(d3dc_priv *p) {
  if (p->flags & 1) {
    IUnknown *u = (IUnknown *)p->data;
    u->lpVtbl->Release(u);
  } else {
    free(p->data);
  }
  free(p);
}

/* Sets an item of private data. */
HRESULT d3dc_priv_set(d3dc_priv **list, const GUID *tag, const void *data, DWORD size,
                      DWORD flags) {
  d3dc_priv *p;
  if (!tag || !data)
    return D3DC_INVALIDCALL;
  if ((flags & 1) && size != sizeof(IUnknown *))
    return D3DC_INVALIDCALL;
  p = (d3dc_priv *)calloc(1, sizeof(*p));
  if (!p)
    return E_OUTOFMEMORY;
  p->tag = *tag;
  p->flags = flags & 1;
  p->size = size;
  if (flags & 1) {
    IUnknown *u = (IUnknown *)data;
    u->lpVtbl->AddRef(u);
    p->data = u;
  } else {
    p->data = malloc(size ? size : 1);
    if (!p->data) {
      free(p);
      return E_OUTOFMEMORY;
    }
    memcpy(p->data, data, size);
  }
  d3dc_priv_free(list, tag);
  p->next = *list;
  *list = p;
  return D3D_OK;
}

/* Gives an item of private data. With data NULL, gives its size. */
HRESULT d3dc_priv_get(d3dc_priv **list, const GUID *tag, void *data, DWORD *size) {
  d3dc_priv **pp;
  d3dc_priv *p;
  if (!tag || !size)
    return D3DC_INVALIDCALL;
  pp = priv_find(list, tag);
  if (!pp)
    return D3DC_NOTFOUND;
  p = *pp;
  if (!data) {
    *size = p->size;
    return D3D_OK;
  }
  if (*size < p->size) {
    *size = p->size;
    return D3DC_MOREDATA;
  }
  *size = p->size;
  if (p->flags & 1) {
    IUnknown *u = (IUnknown *)p->data;
    u->lpVtbl->AddRef(u);
    memcpy(data, &u, sizeof(u));
  } else {
    memcpy(data, p->data, p->size);
  }
  return D3D_OK;
}

/* Frees an item of private data. */
HRESULT d3dc_priv_free(d3dc_priv **list, const GUID *tag) {
  d3dc_priv **pp = priv_find(list, tag), *p;
  if (!pp)
    return D3DC_NOTFOUND;
  p = *pp;
  *pp = p->next;
  priv_del(p);
  return D3D_OK;
}

/* Frees all the items. */
void d3dc_priv_free_all(d3dc_priv **list) {
  while (*list) {
    d3dc_priv *p = *list;
    *list = p->next;
    priv_del(p);
  }
}

/* ---- Display modes ---- */

/* The context of the mode enumeration. */
typedef struct mode_ctx {
  int bits;   /* the bits of the format */
  UINT want;  /* the index of the mode to find */
  UINT n;     /* the number of modes found */
  UINT w, h;  /* the size of mode want */
} mode_ctx;

/* Counts the modes of the bits of the context and keeps the size of the
 * mode with the index want. */
static int mode_cb(void *ctx, int w, int h, int bpp) {
  mode_ctx *m = (mode_ctx *)ctx;
  int b = bpp == 24 ? 32 : bpp;
  if (b != m->bits)
    return 1;
  if (m->n == m->want) {
    m->w = (UINT)w;
    m->h = (UINT)h;
  }
  m->n++;
  return 1;
}

/* Gives the number of display modes of the format. */
UINT d3dc_mode_count(uint32_t format) {
  mode_ctx m;
  if (!d3dc_format_ok(format, D3DC_USE_DISPLAY))
    return 0;
  memset(&m, 0, sizeof(m));
  m.bits = d3dc_format_bits(format);
  m.want = (UINT)-1;
  sgfx_plat_enum_modes(mode_cb, &m);
  if (!m.n)
    return 1; /* the current mode */
  return m.n;
}

/* Gives the display mode i of the format. */
int d3dc_mode(uint32_t format, UINT i, UINT *w, UINT *h, UINT *rate) {
  mode_ctx m;
  if (!d3dc_format_ok(format, D3DC_USE_DISPLAY))
    return 0;
  memset(&m, 0, sizeof(m));
  m.bits = d3dc_format_bits(format);
  m.want = i;
  sgfx_plat_enum_modes(mode_cb, &m);
  if (!m.n && i == 0) {
    int cw, ch, bpp;
    sgfx_plat_display_mode(&cw, &ch, &bpp);
    m.w = (UINT)cw;
    m.h = (UINT)ch;
    m.n = 1;
  }
  if (i >= m.n)
    return 0;
  *w = m.w;
  *h = m.h;
  *rate = 60;
  return 1;
}

/* Gives the current display mode. */
void d3dc_display_mode(UINT *w, UINT *h, UINT *rate, uint32_t *format) {
  int cw, ch, bpp;
  sgfx_plat_display_mode(&cw, &ch, &bpp);
  *w = (UINT)cw;
  *h = (UINT)ch;
  *rate = 60;
  *format = bpp == 16 ? 23 : 22; /* R5G6B5 or X8R8G8B8 */
}
