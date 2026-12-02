/* texture.c - the textures of retained mode.
 *
 * A texture keeps its image in 32-bit ARGB. For each device that draws
 * it, the texture has a copy in a DirectDraw texture surface. When the
 * image changes (Changed), the next draw writes the copies again.
 *
 * InitFromFile reads Windows bitmaps (.bmp: 1, 4, 8, 24 and 32 bits
 * for each pixel, not compressed) and binary portable pixmaps (.ppm).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>

#include "d3drm_int.h"

/* Releases the copies of a texture for a device (all devices: NULL). */
void rm_tex_drop(rm_tex *t, rm_dev *dev) {
  rm_texdev **p = &t->copies;
  while (*p) {
    rm_texdev *c = *p;
    if (dev && c->dev != dev) {
      p = &c->next;
      continue;
    }
    *p = c->next;
    if (c->tex)
      c->tex->lpVtbl->Release(c->tex);
    if (c->surf)
      c->surf->lpVtbl->Release(c->surf);
    free(c);
  }
}

/* Releases the pixels of a texture. */
static void tex_clear(rm_tex *t) {
  if (t->own_image) {
    free(t->image.buffer1);
    free(t->image.palette);
  }
  memset(&t->image, 0, sizeof(t->image));
  t->own_image = 0;
  free(t->argb);
  t->argb = NULL;
  t->w = t->h = 0;
  if (t->src_surf) {
    t->src_surf->lpVtbl->Release(t->src_surf);
    t->src_surf = NULL;
  }
}

/* Releases the contents of a texture. */
static void tex_free(rm_obj *o) {
  rm_tex *t = (rm_tex *)o;
  rm_tex_drop(t, NULL);
  tex_clear(t);
}

/* Makes a texture without an image. */
rm_tex *rm_tex_new(rm_d3drm *rm) {
  rm_tex *t = (rm_tex *)rm_obj_new(rm, RM_KIND_TEX, sizeof(rm_tex), offsetof(rm_tex, if1),
                                   "Texture", tex_free);
  if (!t)
    return NULL;
  t->colors = rm ? rm->tex_colors : 256;
  t->shades = rm ? rm->tex_shades : 16;
  t->decal_scale = TRUE;
  t->decal_w = t->decal_h = 1.0f;
  return t;
}

/* Gives the 8-bit value of the bits of a mask in a pixel. */
static unsigned channel(unsigned long px, unsigned long mask) {
  unsigned bits = 0;
  unsigned long v;
  if (!mask)
    return 255;
  while (!(mask & 1)) {
    mask >>= 1;
    px >>= 1;
  }
  while (mask >> bits)
    bits++;
  v = px & mask;
  if (bits >= 8)
    return (unsigned)(v >> (bits - 8));
  return (unsigned)(v * 255 / ((1UL << bits) - 1));
}

/* Converts the image of a texture to ARGB. */
static HRESULT convert(rm_tex *t) {
  const D3DRMIMAGE *im = &t->image;
  uint32_t *argb;
  int x, y;
  if (im->width <= 0 || im->height <= 0 || !im->buffer1 || im->width > 4096 ||
      im->height > 4096)
    return D3DRMERR_BADVALUE;
  if (im->depth != 1 && im->depth != 2 && im->depth != 4 && im->depth != 8 &&
      im->depth != 16 && im->depth != 24 && im->depth != 32)
    return D3DRMERR_BADVALUE;
  if (!im->rgb && (im->depth > 8 || !im->palette))
    return D3DRMERR_BADVALUE;
  argb = (uint32_t *)realloc(t->argb, (size_t)im->width * (size_t)im->height * 4);
  if (!argb)
    return D3DRMERR_BADALLOC;
  t->argb = argb;
  t->w = im->width;
  t->h = im->height;
  t->alpha = im->rgb && im->alpha_mask != 0;
  for (y = 0; y < im->height; y++) {
    const unsigned char *row = (const unsigned char *)im->buffer1 + (long)y * im->bytes_per_line;
    for (x = 0; x < im->width; x++) {
      unsigned long px = 0;
      unsigned a, r, g, b;
      if (im->depth < 8) {
        int per = 8 / im->depth, k = x % per;
        px = (unsigned long)(row[x / per] >> (8 - im->depth * (k + 1))) & ((1u << im->depth) - 1);
      } else {
        int i, n = im->depth / 8;
        for (i = 0; i < n; i++)
          px |= (unsigned long)row[x * n + i] << (8 * i);
      }
      if (im->rgb) {
        r = channel(px, im->red_mask);
        g = channel(px, im->green_mask);
        b = channel(px, im->blue_mask);
        a = im->alpha_mask ? channel(px, im->alpha_mask) : 255;
      } else {
        const D3DRMPALETTEENTRY *e;
        if ((int)px >= im->palette_size)
          px = 0;
        e = &im->palette[px];
        r = e->red;
        g = e->green;
        b = e->blue;
        a = 255;
      }
      argb[(long)y * im->width + x] = ((uint32_t)a << 24) | ((uint32_t)r << 16) |
                                      ((uint32_t)g << 8) | b;
    }
  }
  t->serial++;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::InitFromImage: the texture keeps a pointer to the
 * image of the program. */
HRESULT rm_tex_InitFromImage(rm_tex *t, LPD3DRMIMAGE image) {
  HRESULT hr;
  if (!image)
    return D3DRMERR_BADVALUE;
  tex_clear(t);
  t->image = *image;
  hr = convert(t);
  if (hr != D3DRM_OK)
    memset(&t->image, 0, sizeof(t->image));
  return hr;
}

/* Makes a copy of a texture (Clone). The copy has its own pixels. A
 * copy of a texture with an image of the program uses the same image
 * memory. Gives NULL when there is no memory. */
rm_tex *rm_tex_clone(rm_tex *t) {
  rm_tex *n = rm_tex_new(t->hdr.rm);
  size_t px = (size_t)t->w * (size_t)t->h * 4;
  int bad = 0;
  if (!n)
    return NULL;
  n->image = t->image;
  n->own_image = t->own_image;
  if (t->own_image) {
    size_t bytes = (size_t)t->image.bytes_per_line * (size_t)t->image.height;
    n->image.buffer1 = NULL;
    n->image.palette = NULL;
    if (t->image.buffer1 && bytes) {
      n->image.buffer1 = malloc(bytes);
      bad |= !n->image.buffer1;
      if (n->image.buffer1)
        memcpy(n->image.buffer1, t->image.buffer1, bytes);
    }
    if (t->image.palette && t->image.palette_size > 0) {
      size_t pb = (size_t)t->image.palette_size * sizeof(D3DRMPALETTEENTRY);
      n->image.palette = (D3DRMPALETTEENTRY *)malloc(pb);
      bad |= !n->image.palette;
      if (n->image.palette)
        memcpy(n->image.palette, t->image.palette, pb);
    }
  }
  if (t->argb && px) {
    n->argb = (uint32_t *)malloc(px);
    bad |= !n->argb;
    if (n->argb)
      memcpy(n->argb, t->argb, px);
  }
  n->w = t->w;
  n->h = t->h;
  n->alpha = t->alpha;
  n->colors = t->colors;
  n->shades = t->shades;
  n->decal_scale = t->decal_scale;
  n->decal_transparency = t->decal_transparency;
  n->decal_color = t->decal_color;
  n->decal_w = t->decal_w;
  n->decal_h = t->decal_h;
  n->decal_x = t->decal_x;
  n->decal_y = t->decal_y;
  n->cache_importance = t->cache_importance;
  n->cache_flags = t->cache_flags;
  n->src_surf = t->src_surf;
  if (n->src_surf)
    n->src_surf->lpVtbl->AddRef(n->src_surf);
  if (bad) {
    rm_unref(n);
    return NULL;
  }
  return n;
}

/* Gives the image of 32-bit pixels that the library made for a
 * texture. */
static HRESULT own_image(rm_tex *t, int w, int h, uint32_t *px) {
  tex_clear(t);
  t->own_image = 1;
  t->image.width = w;
  t->image.height = h;
  t->image.aspectx = t->image.aspecty = 1;
  t->image.depth = 32;
  t->image.rgb = TRUE;
  t->image.bytes_per_line = w * 4;
  t->image.buffer1 = px;
  t->image.red_mask = 0xFF0000UL;
  t->image.green_mask = 0xFF00UL;
  t->image.blue_mask = 0xFFUL;
  t->image.alpha_mask = 0;
  return convert(t);
}

/* Gives a 16-bit or 32-bit little-endian value of a byte array. */
static unsigned long le(const unsigned char *p, int n) {
  unsigned long v = 0;
  int i;
  for (i = n - 1; i >= 0; i--)
    v = (v << 8) | p[i];
  return v;
}

/* Reads a whole file. Gives NULL when it cannot. */
static unsigned char *read_file(const char *name, long *size) {
  FILE *f = fopen(name, "rb");
  unsigned char *d;
  long n;
  if (!f)
    return NULL;
  if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) <= 0 || n > 64L * 1024 * 1024 ||
      fseek(f, 0, SEEK_SET) != 0) {
    fclose(f);
    return NULL;
  }
  d = (unsigned char *)malloc((size_t)n);
  if (d && fread(d, 1, (size_t)n, f) != (size_t)n) {
    free(d);
    d = NULL;
  }
  fclose(f);
  *size = n;
  return d;
}

/* Reads a Windows bitmap into 32-bit pixels. */
static HRESULT load_bmp(rm_tex *t, const unsigned char *d, long n) {
  unsigned long off, hsize, ncol;
  long w, h, y, x;
  int bits, top_down = 0;
  const unsigned char *pal;
  uint32_t *px;
  long stride;
  if (n < 54)
    return D3DRMERR_BADFILE;
  off = le(d + 10, 4);
  hsize = le(d + 14, 4);
  if (hsize < 40)
    return D3DRMERR_BADFILE;
  w = (long)(int32_t)le(d + 18, 4);
  h = (long)(int32_t)le(d + 22, 4);
  bits = (int)le(d + 28, 2);
  if (le(d + 30, 4) != 0)
    return D3DRMERR_BADFILE; /* compressed */
  if (h < 0) {
    h = -h;
    top_down = 1;
  }
  if (w <= 0 || h <= 0 || w > 4096 || h > 4096)
    return D3DRMERR_BADFILE;
  if (bits != 1 && bits != 4 && bits != 8 && bits != 24 && bits != 32)
    return D3DRMERR_BADFILE;
  ncol = le(d + 46, 4);
  if (bits <= 8 && ncol == 0)
    ncol = 1UL << bits;
  pal = d + 14 + hsize;
  stride = ((w * bits + 31) / 32) * 4;
  if ((unsigned long)n < off || (unsigned long)(n - (long)off) < (unsigned long)(stride * h) ||
      (bits <= 8 && (unsigned long)(pal - d) + ncol * 4 > (unsigned long)n))
    return D3DRMERR_BADFILE;
  px = (uint32_t *)malloc((size_t)w * (size_t)h * 4);
  if (!px)
    return D3DRMERR_BADALLOC;
  for (y = 0; y < h; y++) {
    const unsigned char *row = d + off + (top_down ? y : h - 1 - y) * stride;
    for (x = 0; x < w; x++) {
      unsigned long v;
      if (bits <= 8) {
        int per = 8 / bits, k = (int)(x % per);
        unsigned idx = (row[x / per] >> (8 - bits * (k + 1))) & ((1u << bits) - 1);
        if (idx >= ncol)
          idx = 0;
        v = le(pal + idx * 4, 3);
      } else {
        v = le(row + x * (bits / 8), 3);
      }
      px[y * w + x] = (uint32_t)v | 0xFF000000UL;
    }
  }
  return own_image(t, (int)w, (int)h, px);
}

/* Skips the spaces and the comments of a pixmap header. */
static long ppm_skip(const unsigned char *d, long n, long i) {
  while (i < n && (d[i] == ' ' || d[i] == '\t' || d[i] == '\r' || d[i] == '\n' || d[i] == '#')) {
    if (d[i] == '#')
      while (i < n && d[i] != '\n')
        i++;
    else
      i++;
  }
  return i;
}

/* Reads a number of a pixmap header. */
static long ppm_num(const unsigned char *d, long n, long *i) {
  long v = 0;
  *i = ppm_skip(d, n, *i);
  if (*i >= n || d[*i] < '0' || d[*i] > '9')
    return -1;
  while (*i < n && d[*i] >= '0' && d[*i] <= '9' && v < 100000)
    v = v * 10 + (d[(*i)++] - '0');
  return v;
}

/* Reads a binary portable pixmap (P6) into 32-bit pixels. */
static HRESULT load_ppm(rm_tex *t, const unsigned char *d, long n) {
  long i = 2, w, h, max, k;
  uint32_t *px;
  w = ppm_num(d, n, &i);
  h = ppm_num(d, n, &i);
  max = ppm_num(d, n, &i);
  if (w <= 0 || h <= 0 || w > 4096 || h > 4096 || max <= 0 || max > 255)
    return D3DRMERR_BADFILE;
  i++; /* one space after the header */
  if (n - i < w * h * 3)
    return D3DRMERR_BADFILE;
  px = (uint32_t *)malloc((size_t)w * (size_t)h * 4);
  if (!px)
    return D3DRMERR_BADALLOC;
  for (k = 0; k < w * h; k++, i += 3)
    px[k] = 0xFF000000UL | ((uint32_t)(d[i] * 255 / max) << 16) |
            ((uint32_t)(d[i + 1] * 255 / max) << 8) | (uint32_t)(d[i + 2] * 255 / max);
  return own_image(t, (int)w, (int)h, px);
}

/* Reads a whole file, by its name or from each directory of the search
 * path of rm (rm can be NULL). Gives NULL when it cannot. */
unsigned char *rm_read_file(rm_d3drm *rm, const char *name, long *size) {
  unsigned char *d = read_file(name, size);
  const char *s = rm ? rm->search : NULL;
  while (!d && s && *s) {
    const char *e = s;
    char path[512];
    size_t a;
    while (*e && *e != ';')
      e++;
    a = (size_t)(e - s);
    if (a > 0 && a + strlen(name) + 2 < sizeof(path)) {
      memcpy(path, s, a);
      path[a] = '/';
      strcpy(path + a + 1, name);
      d = read_file(path, size);
    }
    s = *e ? e + 1 : e;
  }
  return d;
}

/* IDirect3DRMTexture::InitFromFile. */
HRESULT rm_tex_InitFromFile(rm_tex *t, const char FAR *name) {
  unsigned char *d;
  long n = 0;
  HRESULT hr;
  if (!name)
    return D3DRMERR_BADVALUE;
  d = rm_read_file(t->hdr.rm, name, &n);
  if (!d)
    return D3DRMERR_FILENOTFOUND;
  if (n >= 2 && d[0] == 'B' && d[1] == 'M')
    hr = load_bmp(t, d, n);
  else if (n >= 2 && d[0] == 'P' && d[1] == '6')
    hr = load_ppm(t, d, n);
  else
    hr = D3DRMERR_BADFILE;
  free(d);
  return hr;
}

/* Reads the pixels of a DirectDraw surface into the image. */
static HRESULT read_surface(rm_tex *t, LPDIRECTDRAWSURFACE s) {
  DDSURFACEDESC d;
  uint32_t *px;
  D3DRMPALETTEENTRY pal[256];
  int have_pal = 0;
  DWORD x, y;
  HRESULT hr;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  if (s->lpVtbl->Lock(s, NULL, &d, DDLOCK_WAIT, NULL) != DD_OK)
    return D3DRMERR_BADVALUE;
  if (d.dwWidth == 0 || d.dwHeight == 0 || d.dwWidth > 4096 || d.dwHeight > 4096 ||
      (d.ddpfPixelFormat.dwRGBBitCount != 8 && d.ddpfPixelFormat.dwRGBBitCount != 16 &&
       d.ddpfPixelFormat.dwRGBBitCount != 24 && d.ddpfPixelFormat.dwRGBBitCount != 32)) {
    s->lpVtbl->Unlock(s, NULL);
    return D3DRMERR_BADVALUE;
  }
  if (d.ddpfPixelFormat.dwRGBBitCount == 8) {
    LPDIRECTDRAWPALETTE p = NULL;
    PALETTEENTRY e[256];
    int i;
    memset(pal, 0, sizeof(pal));
    if (s->lpVtbl->GetPalette(s, &p) == DD_OK && p) {
      if (p->lpVtbl->GetEntries(p, 0, 0, 256, e) == DD_OK) {
        for (i = 0; i < 256; i++) {
          pal[i].red = e[i].peRed;
          pal[i].green = e[i].peGreen;
          pal[i].blue = e[i].peBlue;
        }
        have_pal = 1;
      }
      p->lpVtbl->Release(p);
    }
  }
  px = (uint32_t *)malloc((size_t)d.dwWidth * d.dwHeight * 4);
  if (!px) {
    s->lpVtbl->Unlock(s, NULL);
    return D3DRMERR_BADALLOC;
  }
  for (y = 0; y < d.dwHeight; y++) {
    const unsigned char *row = (const unsigned char *)d.lpSurface + (long)y * d.lPitch;
    for (x = 0; x < d.dwWidth; x++) {
      DWORD bpp = d.ddpfPixelFormat.dwRGBBitCount / 8;
      unsigned long v = le(row + x * bpp, (int)bpp);
      unsigned r, g, b, a = 255;
      if (bpp == 1) {
        r = have_pal ? pal[v].red : (unsigned)v;
        g = have_pal ? pal[v].green : (unsigned)v;
        b = have_pal ? pal[v].blue : (unsigned)v;
      } else {
        r = channel(v, d.ddpfPixelFormat.dwRBitMask);
        g = channel(v, d.ddpfPixelFormat.dwGBitMask);
        b = channel(v, d.ddpfPixelFormat.dwBBitMask);
        if (d.ddpfPixelFormat.dwFlags & DDPF_ALPHAPIXELS)
          a = channel(v, d.ddpfPixelFormat.dwRGBAlphaBitMask);
      }
      px[y * d.dwWidth + x] = ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
  }
  s->lpVtbl->Unlock(s, NULL);
  hr = own_image(t, (int)d.dwWidth, (int)d.dwHeight, px);
  t->image.alpha_mask = (d.ddpfPixelFormat.dwFlags & DDPF_ALPHAPIXELS) ? 0xFF000000UL : 0;
  t->alpha = t->image.alpha_mask != 0;
  return hr;
}

/* IDirect3DRMTexture2::InitFromSurface. */
HRESULT rm_tex_InitFromSurface(rm_tex *t, LPDIRECTDRAWSURFACE s) {
  HRESULT hr;
  if (!s)
    return D3DRMERR_BADVALUE;
  hr = read_surface(t, s);
  if (hr != D3DRM_OK)
    return hr;
  s->lpVtbl->AddRef(s);
  t->src_surf = s;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::InitFromResource: the library has no resources. */
HRESULT rm_tex_InitFromResource(rm_tex *t, HRSRC res) {
  (void)t;
  (void)res;
  return D3DRMERR_FILENOTFOUND;
}

/* IDirect3DRMTexture2::InitFromResource: the library has no resources. */
HRESULT rm_tex_InitFromResource2(rm_tex *t, HMODULE mod, LPCSTR name, LPCSTR type) {
  (void)t;
  (void)mod;
  (void)name;
  (void)type;
  return D3DRMERR_FILENOTFOUND;
}

/* IDirect3DRMTexture::Changed: reads the image again. */
HRESULT rm_tex_Changed(rm_tex *t, BOOL pixels, BOOL palette) {
  (void)pixels;
  (void)palette;
  if (t->src_surf) {
    LPDIRECTDRAWSURFACE s = t->src_surf;
    HRESULT hr;
    t->src_surf = NULL;
    hr = read_surface(t, s);
    t->src_surf = s;
    return hr;
  }
  if (!t->image.buffer1)
    return D3DRMERR_BADOBJECT;
  return convert(t);
}

/* IDirect3DRMTexture3::Changed. */
HRESULT rm_tex_Changed3(rm_tex *t, DWORD flags, DWORD n, LPRECT rects) {
  (void)n;
  (void)rects;
  return rm_tex_Changed(t, (flags & D3DRMTEXTURE_CHANGEDPIXELS) != 0,
                        (flags & D3DRMTEXTURE_CHANGEDPALETTE) != 0);
}

/* IDirect3DRMTexture::GetImage. */
D3DRMIMAGE FAR *rm_tex_GetImage(rm_tex *t) {
  return t->image.buffer1 ? &t->image : NULL;
}

/* IDirect3DRMTexture3::GetSurface. */
HRESULT rm_tex_GetSurface(rm_tex *t, DWORD flags, LPDIRECTDRAWSURFACE FAR *s) {
  (void)flags;
  if (!s)
    return D3DRMERR_BADVALUE;
  *s = t->src_surf;
  if (!t->src_surf)
    return D3DRMERR_NOTCREATEDFROMDDS;
  t->src_surf->lpVtbl->AddRef(t->src_surf);
  return D3DRM_OK;
}

/* IDirect3DRMTexture2::GenerateMIPMap: Direct3D makes the smaller
 * images. */
HRESULT rm_tex_GenerateMIPMap(rm_tex *t, DWORD flags) {
  (void)t;
  (void)flags;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::SetColors. */
HRESULT rm_tex_SetColors(rm_tex *t, DWORD n) {
  t->colors = n;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::GetColors. */
DWORD rm_tex_GetColors(rm_tex *t) {
  return t->colors;
}

/* IDirect3DRMTexture::SetShades. */
HRESULT rm_tex_SetShades(rm_tex *t, DWORD n) {
  t->shades = n;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::GetShades. */
DWORD rm_tex_GetShades(rm_tex *t) {
  return t->shades;
}

/* IDirect3DRMTexture::SetDecalSize. */
HRESULT rm_tex_SetDecalSize(rm_tex *t, D3DVALUE w, D3DVALUE h) {
  t->decal_w = w;
  t->decal_h = h;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::GetDecalSize. */
HRESULT rm_tex_GetDecalSize(rm_tex *t, D3DVALUE FAR *w, D3DVALUE FAR *h) {
  if (!w || !h)
    return D3DRMERR_BADVALUE;
  *w = t->decal_w;
  *h = t->decal_h;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::SetDecalOrigin. */
HRESULT rm_tex_SetDecalOrigin(rm_tex *t, LONG x, LONG y) {
  t->decal_x = x;
  t->decal_y = y;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::GetDecalOrigin. */
HRESULT rm_tex_GetDecalOrigin(rm_tex *t, LONG FAR *x, LONG FAR *y) {
  if (!x || !y)
    return D3DRMERR_BADVALUE;
  *x = t->decal_x;
  *y = t->decal_y;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::SetDecalScale. */
HRESULT rm_tex_SetDecalScale(rm_tex *t, DWORD on) {
  t->decal_scale = on;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::GetDecalScale. */
DWORD rm_tex_GetDecalScale(rm_tex *t) {
  return t->decal_scale;
}

/* IDirect3DRMTexture::SetDecalTransparency: the transparent color of
 * the texture is on or off. */
HRESULT rm_tex_SetDecalTransparency(rm_tex *t, BOOL on) {
  t->decal_transparency = on;
  t->serial++;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::GetDecalTransparency. */
BOOL rm_tex_GetDecalTransparency(rm_tex *t) {
  return t->decal_transparency;
}

/* IDirect3DRMTexture::SetDecalTransparentColor. */
HRESULT rm_tex_SetDecalTransparentColor(rm_tex *t, D3DCOLOR c) {
  t->decal_color = c;
  t->serial++;
  return D3DRM_OK;
}

/* IDirect3DRMTexture::GetDecalTransparentColor. */
D3DCOLOR rm_tex_GetDecalTransparentColor(rm_tex *t) {
  return t->decal_color;
}

/* IDirect3DRMTexture2::SetCacheOptions. */
HRESULT rm_tex_SetCacheOptions(rm_tex *t, LONG importance, DWORD flags) {
  t->cache_importance = importance;
  t->cache_flags = flags;
  return D3DRM_OK;
}

/* IDirect3DRMTexture2::GetCacheOptions. */
HRESULT rm_tex_GetCacheOptions(rm_tex *t, LPLONG importance, LPDWORD flags) {
  if (!importance || !flags)
    return D3DRMERR_BADVALUE;
  *importance = t->cache_importance;
  *flags = t->cache_flags;
  return D3DRM_OK;
}

/* IDirect3DRMTexture3::SetDownsampleCallback: the library does not make
 * smaller copies. */
HRESULT rm_tex_SetDownsampleCallback(rm_tex *t, D3DRMDOWNSAMPLECALLBACK cb, LPVOID arg) {
  (void)t;
  (void)cb;
  (void)arg;
  return D3DRM_OK;
}

/* IDirect3DRMTexture3::SetValidationCallback: the library does not
 * call it. */
HRESULT rm_tex_SetValidationCallback(rm_tex *t, D3DRMVALIDATIONCALLBACK cb, LPVOID arg) {
  (void)t;
  (void)cb;
  (void)arg;
  return D3DRM_OK;
}

/* Writes the pixels of a texture into its copy for a device. */
static int upload(rm_tex *t, rm_texdev *c) {
  DDSURFACEDESC d;
  int y, x;
  uint32_t key = t->decal_color & 0xFFFFFFUL;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  if (c->surf->lpVtbl->Lock(c->surf, NULL, &d, DDLOCK_WAIT, NULL) != DD_OK)
    return -1;
  for (y = 0; y < t->h; y++) {
    uint32_t *row = (uint32_t *)(void *)((unsigned char *)d.lpSurface + (long)y * d.lPitch);
    const uint32_t *src = t->argb + (long)y * t->w;
    for (x = 0; x < t->w; x++) {
      uint32_t p = src[x];
      if (t->decal_transparency && (p & 0xFFFFFFUL) == key)
        p &= 0xFFFFFFUL;
      row[x] = p;
    }
  }
  c->surf->lpVtbl->Unlock(c->surf, NULL);
  c->serial = t->serial;
  return 0;
}

/* Gives the Direct3D texture handle of a texture for a device, or 0. */
D3DTEXTUREHANDLE rm_tex_handle(rm_tex *t, rm_dev *dev) {
  rm_texdev *c;
  DDSURFACEDESC d;
  if (!t->argb || !dev->dd || !dev->d3ddev)
    return 0;
  for (c = t->copies; c; c = c->next)
    if (c->dev == dev)
      break;
  if (!c) {
    c = (rm_texdev *)calloc(1, sizeof(*c));
    if (!c)
      return 0;
    c->dev = dev;
    c->next = t->copies;
    t->copies = c;
    memset(&d, 0, sizeof(d));
    d.dwSize = sizeof(d);
    d.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
    d.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
    d.dwWidth = (DWORD)t->w;
    d.dwHeight = (DWORD)t->h;
    d.ddpfPixelFormat.dwSize = sizeof(d.ddpfPixelFormat);
    d.ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
    d.ddpfPixelFormat.dwRGBBitCount = 32;
    d.ddpfPixelFormat.dwRBitMask = 0xFF0000UL;
    d.ddpfPixelFormat.dwGBitMask = 0xFF00UL;
    d.ddpfPixelFormat.dwBBitMask = 0xFFUL;
    d.ddpfPixelFormat.dwRGBAlphaBitMask = 0xFF000000UL;
    if (dev->dd->lpVtbl->CreateSurface(dev->dd, &d, &c->surf, NULL) != DD_OK ||
        c->surf->lpVtbl->QueryInterface(c->surf, &IID_IDirect3DTexture2, (void **)&c->tex) !=
            DD_OK ||
        c->tex->lpVtbl->GetHandle(c->tex, dev->d3ddev, &c->handle) != D3D_OK)
      c->handle = 0;
    c->serial = t->serial - 1;
  }
  if (!c->handle)
    return 0;
  if (c->serial != t->serial && upload(t, c))
    return 0;
  return c->handle;
}
