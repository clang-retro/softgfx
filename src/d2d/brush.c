/* brush.c - the brushes of softgfx Direct2D: solid colors, linear and
 * radial gradients, bitmaps. The gradient stop collections.
 *
 * A shader (d2d_shader) gives the colors of a brush for each pixel. It
 * has the matrix from the pixels of the target to the space of the
 * brush. The colors are premultiplied 0xAARRGGBB values.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "d2d_int.h"

/* Gives v from 0 to 1. */
static float clamp01(float v) {
  return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

/* Gives the premultiplied pixel of a color with an opacity. */
static uint32_t premul(const D2D1_COLOR_F *c, float opacity) {
  float a = clamp01(c->a) * clamp01(opacity);
  uint32_t A = (uint32_t)(a * 255.0f + 0.5f);
  uint32_t R = (uint32_t)(clamp01(c->r) * a * 255.0f + 0.5f);
  uint32_t G = (uint32_t)(clamp01(c->g) * a * 255.0f + 0.5f);
  uint32_t B = (uint32_t)(clamp01(c->b) * a * 255.0f + 0.5f);
  return (A << 24) | (R << 16) | (G << 8) | B;
}

/* Gradient stop collections. */

typedef struct d2d_stops {
  const ID2D1GradientStopCollectionVtbl *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  D2D1_GRADIENT_STOP *stops; /* sorted by position */
  UINT32 n;
  D2D1_GAMMA gamma;
  D2D1_EXTEND_MODE extend;
  D2D1_COLOR_F ramp[256]; /* straight colors at the 256 positions */
} d2d_stops;

static const ID2D1GradientStopCollectionVtbl stops_vtbl;

/* Gives an interface of a stop collection. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE gs_QueryInterface(ID2D1GradientStopCollection *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_ID2D1GradientStopCollection, &IID_ID2D1Resource, NULL};
  if (!ppv)
    return E_POINTER;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    ((d2d_stops *)This)->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static D2D_METHOD ULONG STDMETHODCALLTYPE gs_AddRef(ID2D1GradientStopCollection *This) {
  return (ULONG)++((d2d_stops *)This)->ref;
}

/* Removes a reference; frees the collection at 0. */
static D2D_METHOD ULONG STDMETHODCALLTYPE gs_Release(ID2D1GradientStopCollection *This) {
  d2d_stops *s = (d2d_stops *)This;
  LONG r = --s->ref;
  if (!r) {
    ID2D1Factory_Release(s->factory);
    free(s->stops);
    free(s);
  }
  return (ULONG)r;
}

/* Gives the factory. */
static D2D_METHOD void STDMETHODCALLTYPE gs_GetFactory(ID2D1GradientStopCollection *This, ID2D1Factory **f) {
  *f = ((d2d_stops *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Gives the number of stops. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE gs_GetGradientStopCount(ID2D1GradientStopCollection *This) {
  return ((d2d_stops *)This)->n;
}

/* Gives the stops. */
static D2D_METHOD void STDMETHODCALLTYPE gs_GetGradientStops(ID2D1GradientStopCollection *This, D2D1_GRADIENT_STOP *out,
                                                  UINT32 count) {
  d2d_stops *s = (d2d_stops *)This;
  UINT32 i;
  for (i = 0; i < count && i < s->n; i++)
    out[i] = s->stops[i];
}

/* Gives the gamma of the interpolation. */
static D2D_METHOD D2D1_GAMMA STDMETHODCALLTYPE gs_GetColorInterpolationGamma(ID2D1GradientStopCollection *This) {
  return ((d2d_stops *)This)->gamma;
}

/* Gives the extend mode. */
static D2D_METHOD D2D1_EXTEND_MODE STDMETHODCALLTYPE gs_GetExtendMode(ID2D1GradientStopCollection *This) {
  return ((d2d_stops *)This)->extend;
}

static const ID2D1GradientStopCollectionVtbl stops_vtbl = {
    gs_QueryInterface,       gs_AddRef,           gs_Release,
    gs_GetFactory,           gs_GetGradientStopCount, gs_GetGradientStops,
    gs_GetColorInterpolationGamma, gs_GetExtendMode,
};

/* Gives the linear value of an sRGB value. */
static float to_linear(float v) {
  return v <= 0.04045f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f);
}

/* Gives the sRGB value of a linear value. */
static float to_srgb(float v) {
  return v <= 0.0031308f ? v * 12.92f : 1.055f * powf(v, 1.0f / 2.4f) - 0.055f;
}

/* Compares two stops by position. */
static int cmp_stop(const void *a, const void *b) {
  float x = ((const D2D1_GRADIENT_STOP *)a)->position, y = ((const D2D1_GRADIENT_STOP *)b)->position;
  return x < y ? -1 : x > y;
}

/* Makes the 256 colors of a collection. */
static void make_ramp(d2d_stops *s) {
  int i;
  for (i = 0; i < 256; i++) {
    float t = (float)i / 255.0f;
    D2D1_COLOR_F c;
    UINT32 k = 0;
    if (!s->n) {
      memset(&c, 0, sizeof(c));
    } else if (t <= s->stops[0].position) {
      c = s->stops[0].color;
    } else if (t >= s->stops[s->n - 1].position) {
      c = s->stops[s->n - 1].color;
    } else {
      const D2D1_COLOR_F *a, *b;
      float u;
      while (k + 1 < s->n && s->stops[k + 1].position < t)
        k++;
      a = &s->stops[k].color;
      b = &s->stops[k + 1].color;
      u = s->stops[k + 1].position > s->stops[k].position
              ? (t - s->stops[k].position) / (s->stops[k + 1].position - s->stops[k].position)
              : 1.0f;
      if (s->gamma == D2D1_GAMMA_1_0) {
        c.r = to_srgb(to_linear(a->r) + (to_linear(b->r) - to_linear(a->r)) * u);
        c.g = to_srgb(to_linear(a->g) + (to_linear(b->g) - to_linear(a->g)) * u);
        c.b = to_srgb(to_linear(a->b) + (to_linear(b->b) - to_linear(a->b)) * u);
      } else {
        c.r = a->r + (b->r - a->r) * u;
        c.g = a->g + (b->g - a->g) * u;
        c.b = a->b + (b->b - a->b) * u;
      }
      c.a = a->a + (b->a - a->a) * u;
    }
    s->ramp[i] = c;
  }
}

/* Makes a gradient stop collection (render target method). */
HRESULT d2d_create_stops(ID2D1Factory *f, const D2D1_GRADIENT_STOP *stops, UINT32 n, D2D1_GAMMA gamma,
                         D2D1_EXTEND_MODE ext, ID2D1GradientStopCollection **out) {
  d2d_stops *s;
  if (!out || (n && !stops))
    return E_INVALIDARG;
  *out = NULL;
  s = (d2d_stops *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = &stops_vtbl;
  s->ref = 1;
  s->factory = f;
  ID2D1Factory_AddRef(f);
  s->gamma = gamma;
  s->extend = ext;
  if (n) {
    s->stops = (D2D1_GRADIENT_STOP *)malloc(n * sizeof(*stops));
    if (!s->stops) {
      gs_Release((ID2D1GradientStopCollection *)s);
      return E_OUTOFMEMORY;
    }
    memcpy(s->stops, stops, n * sizeof(*stops));
    /* A stable sort keeps the order of stops at the same position. */
    {
      UINT32 i, j;
      for (i = 1; i < n; i++) {
        D2D1_GRADIENT_STOP t = s->stops[i];
        for (j = i; j > 0 && cmp_stop(&s->stops[j - 1], &t) > 0; j--)
          s->stops[j] = s->stops[j - 1];
        s->stops[j] = t;
      }
    }
    s->n = n;
  }
  make_ramp(s);
  *out = (ID2D1GradientStopCollection *)s;
  return S_OK;
}

/* Brushes. */

typedef struct d2d_brush {
  const void *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  int kind;
  float opacity;
  D2D1_MATRIX_3X2_F transform;
  D2D1_COLOR_F color;
  D2D1_POINT_2F start, end;
  D2D1_POINT_2F center, offset;
  float rx, ry;
  ID2D1GradientStopCollection *stops;
  uint32_t ramp[256]; /* premultiplied, with the opacity */
  float ramp_opacity; /* the opacity of ramp, or -1 */
  ID2D1Bitmap *bitmap;
  D2D1_EXTEND_MODE ext_x, ext_y;
  D2D1_BITMAP_INTERPOLATION_MODE interp;
} d2d_brush;

static const ID2D1SolidColorBrushVtbl solid_vtbl;
static const ID2D1LinearGradientBrushVtbl linear_vtbl;
static const ID2D1RadialGradientBrushVtbl radial_vtbl;
static const ID2D1BitmapBrushVtbl bmpbr_vtbl;

/* Gives 1 when a brush is an object of softgfx. */
int d2d_is_brush(ID2D1Brush *b) {
  const void *v = b ? *(const void *const *)b : NULL;
  return v && (v == &solid_vtbl || v == &linear_vtbl || v == &radial_vtbl || v == &bmpbr_vtbl);
}

/* Gives an interface of a brush. */
static HRESULT br_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  d2d_brush *b = (d2d_brush *)This;
  const IID *ids[4];
  if (!ppv)
    return E_POINTER;
  ids[0] = b->kind == D2D_BRUSH_SOLID    ? &IID_ID2D1SolidColorBrush
           : b->kind == D2D_BRUSH_LINEAR ? &IID_ID2D1LinearGradientBrush
           : b->kind == D2D_BRUSH_RADIAL ? &IID_ID2D1RadialGradientBrush
                                         : &IID_ID2D1BitmapBrush;
  ids[1] = &IID_ID2D1Brush;
  ids[2] = &IID_ID2D1Resource;
  ids[3] = NULL;
  if (d2d_iid_in(riid, ids)) {
    *ppv = This;
    b->ref++;
    return S_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG br_AddRef(IUnknown *This) {
  return (ULONG)++((d2d_brush *)This)->ref;
}

/* Removes a reference; frees the brush at 0. */
static ULONG br_Release(IUnknown *This) {
  d2d_brush *b = (d2d_brush *)This;
  LONG r = --b->ref;
  if (!r) {
    if (b->stops)
      ID2D1GradientStopCollection_Release(b->stops);
    if (b->bitmap)
      ID2D1Bitmap_Release(b->bitmap);
    ID2D1Factory_Release(b->factory);
    free(b);
  }
  return (ULONG)r;
}

/* Gives the factory. */
static void br_GetFactory(ID2D1Resource *This, ID2D1Factory **f) {
  *f = ((d2d_brush *)This)->factory;
  ID2D1Factory_AddRef(*f);
}

/* Sets the opacity. */
static void br_SetOpacity(ID2D1Brush *This, FLOAT o) {
  ((d2d_brush *)This)->opacity = o;
}

/* Sets the transform. */
static void br_SetTransform(ID2D1Brush *This, const D2D1_MATRIX_3X2_F *m) {
  if (m)
    ((d2d_brush *)This)->transform = *m;
}

/* Gives the opacity. */
static FLOAT br_GetOpacity(ID2D1Brush *This) {
  return ((d2d_brush *)This)->opacity;
}

/* Gives the transform. */
static void br_GetTransform(ID2D1Brush *This, D2D1_MATRIX_3X2_F *m) {
  *m = ((d2d_brush *)This)->transform;
}

/* Sets the color. */
static void sb_SetColor(ID2D1SolidColorBrush *This, const D2D1_COLOR_F *c) {
  if (c)
    ((d2d_brush *)This)->color = *c;
}

/* Gives the color. */
static D2D1_COLOR_F *sb_GetColor(ID2D1SolidColorBrush *This, D2D1_COLOR_F *ret) {
  *ret = ((d2d_brush *)This)->color;
  return ret;
}

/* Sets the start point. */
static void lb_SetStartPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F p) {
  ((d2d_brush *)This)->start = p;
}

/* Sets the end point. */
static void lb_SetEndPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F p) {
  ((d2d_brush *)This)->end = p;
}

/* Gives the start point. */
static D2D1_POINT_2F *lb_GetStartPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F *ret) {
  *ret = ((d2d_brush *)This)->start;
  return ret;
}

/* Gives the end point. */
static D2D1_POINT_2F *lb_GetEndPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F *ret) {
  *ret = ((d2d_brush *)This)->end;
  return ret;
}

/* Gives the stops, with a reference. */
static void lb_GetGradientStopCollection(ID2D1LinearGradientBrush *This, ID2D1GradientStopCollection **s) {
  *s = ((d2d_brush *)This)->stops;
  ID2D1GradientStopCollection_AddRef(*s);
}

/* Sets the center. */
static void rb_SetCenter(ID2D1RadialGradientBrush *This, D2D1_POINT_2F p) {
  ((d2d_brush *)This)->center = p;
}

/* Sets the offset of the origin. */
static void rb_SetGradientOriginOffset(ID2D1RadialGradientBrush *This, D2D1_POINT_2F p) {
  ((d2d_brush *)This)->offset = p;
}

/* Sets the x radius. */
static void rb_SetRadiusX(ID2D1RadialGradientBrush *This, FLOAT r) {
  ((d2d_brush *)This)->rx = r;
}

/* Sets the y radius. */
static void rb_SetRadiusY(ID2D1RadialGradientBrush *This, FLOAT r) {
  ((d2d_brush *)This)->ry = r;
}

/* Gives the center. */
static D2D1_POINT_2F *rb_GetCenter(ID2D1RadialGradientBrush *This, D2D1_POINT_2F *ret) {
  *ret = ((d2d_brush *)This)->center;
  return ret;
}

/* Gives the offset of the origin. */
static D2D1_POINT_2F *rb_GetGradientOriginOffset(ID2D1RadialGradientBrush *This, D2D1_POINT_2F *ret) {
  *ret = ((d2d_brush *)This)->offset;
  return ret;
}

/* Gives the x radius. */
static FLOAT rb_GetRadiusX(ID2D1RadialGradientBrush *This) {
  return ((d2d_brush *)This)->rx;
}

/* Gives the y radius. */
static FLOAT rb_GetRadiusY(ID2D1RadialGradientBrush *This) {
  return ((d2d_brush *)This)->ry;
}

/* Gives the stops, with a reference. */
static void rb_GetGradientStopCollection(ID2D1RadialGradientBrush *This, ID2D1GradientStopCollection **s) {
  *s = ((d2d_brush *)This)->stops;
  ID2D1GradientStopCollection_AddRef(*s);
}

/* Sets the x extend mode. */
static void bb_SetExtendModeX(ID2D1BitmapBrush *This, D2D1_EXTEND_MODE m) {
  ((d2d_brush *)This)->ext_x = m;
}

/* Sets the y extend mode. */
static void bb_SetExtendModeY(ID2D1BitmapBrush *This, D2D1_EXTEND_MODE m) {
  ((d2d_brush *)This)->ext_y = m;
}

/* Sets the interpolation mode. */
static void bb_SetInterpolationMode(ID2D1BitmapBrush *This, D2D1_BITMAP_INTERPOLATION_MODE m) {
  ((d2d_brush *)This)->interp = m;
}

/* Sets the bitmap (it can be NULL). */
static void bb_SetBitmap(ID2D1BitmapBrush *This, ID2D1Bitmap *bmp) {
  d2d_brush *b = (d2d_brush *)This;
  if (bmp)
    ID2D1Bitmap_AddRef(bmp);
  if (b->bitmap)
    ID2D1Bitmap_Release(b->bitmap);
  b->bitmap = bmp;
}

/* Gives the x extend mode. */
static D2D1_EXTEND_MODE bb_GetExtendModeX(ID2D1BitmapBrush *This) {
  return ((d2d_brush *)This)->ext_x;
}

/* Gives the y extend mode. */
static D2D1_EXTEND_MODE bb_GetExtendModeY(ID2D1BitmapBrush *This) {
  return ((d2d_brush *)This)->ext_y;
}

/* Gives the interpolation mode. */
static D2D1_BITMAP_INTERPOLATION_MODE bb_GetInterpolationMode(ID2D1BitmapBrush *This) {
  return ((d2d_brush *)This)->interp;
}

/* Gives the bitmap, with a reference, or NULL. */
static void bb_GetBitmap(ID2D1BitmapBrush *This, ID2D1Bitmap **bmp) {
  *bmp = ((d2d_brush *)This)->bitmap;
  if (*bmp)
    ID2D1Bitmap_AddRef(*bmp);
}

#include "brush_thunks.h"

/* Makes a brush of a kind with the brush properties p. */
static d2d_brush *brush_new(ID2D1Factory *f, int kind, const void *vtbl, const D2D1_BRUSH_PROPERTIES *p) {
  d2d_brush *b = (d2d_brush *)calloc(1, sizeof(*b));
  if (!b)
    return NULL;
  b->lpVtbl = vtbl;
  b->ref = 1;
  b->factory = f;
  ID2D1Factory_AddRef(f);
  b->kind = kind;
  b->ramp_opacity = -1.0f;
  if (p) {
    b->opacity = p->opacity;
    b->transform = p->transform;
  } else {
    b->opacity = 1.0f;
    d2d_mat_identity(&b->transform);
  }
  return b;
}

/* Makes a solid color brush. */
HRESULT d2d_create_solid_brush(ID2D1Factory *f, const D2D1_COLOR_F *c, const D2D1_BRUSH_PROPERTIES *p,
                               ID2D1SolidColorBrush **out) {
  d2d_brush *b;
  if (!out || !c)
    return E_INVALIDARG;
  *out = NULL;
  b = brush_new(f, D2D_BRUSH_SOLID, &solid_vtbl, p);
  if (!b)
    return E_OUTOFMEMORY;
  b->color = *c;
  *out = (ID2D1SolidColorBrush *)b;
  return S_OK;
}

/* Makes a linear gradient brush. */
HRESULT d2d_create_linear_brush(ID2D1Factory *f, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *lp,
                                const D2D1_BRUSH_PROPERTIES *p, ID2D1GradientStopCollection *stops,
                                ID2D1LinearGradientBrush **out) {
  d2d_brush *b;
  if (!out || !lp || !stops || stops->lpVtbl != &stops_vtbl)
    return E_INVALIDARG;
  *out = NULL;
  b = brush_new(f, D2D_BRUSH_LINEAR, &linear_vtbl, p);
  if (!b)
    return E_OUTOFMEMORY;
  b->start = lp->startPoint;
  b->end = lp->endPoint;
  b->stops = stops;
  ID2D1GradientStopCollection_AddRef(stops);
  *out = (ID2D1LinearGradientBrush *)b;
  return S_OK;
}

/* Makes a radial gradient brush. */
HRESULT d2d_create_radial_brush(ID2D1Factory *f, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *rp,
                                const D2D1_BRUSH_PROPERTIES *p, ID2D1GradientStopCollection *stops,
                                ID2D1RadialGradientBrush **out) {
  d2d_brush *b;
  if (!out || !rp || !stops || stops->lpVtbl != &stops_vtbl)
    return E_INVALIDARG;
  *out = NULL;
  b = brush_new(f, D2D_BRUSH_RADIAL, &radial_vtbl, p);
  if (!b)
    return E_OUTOFMEMORY;
  b->center = rp->center;
  b->offset = rp->gradientOriginOffset;
  b->rx = rp->radiusX;
  b->ry = rp->radiusY;
  b->stops = stops;
  ID2D1GradientStopCollection_AddRef(stops);
  *out = (ID2D1RadialGradientBrush *)b;
  return S_OK;
}

/* Makes a bitmap brush. The bitmap can be NULL (the brush draws
 * nothing). */
HRESULT d2d_create_bitmap_brush(ID2D1Factory *f, ID2D1Bitmap *bmp, const D2D1_BITMAP_BRUSH_PROPERTIES *bp,
                                const D2D1_BRUSH_PROPERTIES *p, ID2D1BitmapBrush **out) {
  d2d_brush *b;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (bmp && !d2d_bitmap_impl(bmp))
    return D2DERR_WRONG_FACTORY;
  b = brush_new(f, D2D_BRUSH_BITMAP, &bmpbr_vtbl, p);
  if (!b)
    return E_OUTOFMEMORY;
  if (bp) {
    b->ext_x = bp->extendModeX;
    b->ext_y = bp->extendModeY;
    b->interp = bp->interpolationMode;
  } else {
    b->ext_x = b->ext_y = D2D1_EXTEND_MODE_CLAMP;
    b->interp = D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
  }
  bb_SetBitmap((ID2D1BitmapBrush *)b, bmp);
  *out = (ID2D1BitmapBrush *)b;
  return S_OK;
}

/* Shaders. */

/* Gives the opacity of a shader (0 to 256) for a value from 0 to 1. */
static int opacity256(float o) {
  return (int)(clamp01(o) * 256.0f + 0.5f);
}

/* Prepares a shader for a brush. */
int d2d_shader_init(d2d_shader *s, ID2D1Brush *brush, const D2D1_MATRIX_3X2_F *world) {
  d2d_brush *b = (d2d_brush *)brush;
  D2D1_MATRIX_3X2_F m;
  memset(s, 0, sizeof(*s));
  if (!d2d_is_brush(brush))
    return 0;
  s->kind = b->kind;
  s->opacity = opacity256(b->opacity);
  if (b->kind == D2D_BRUSH_SOLID) {
    s->color = premul(&b->color, b->opacity);
    return s->color != 0;
  }
  d2d_mat_mul(&m, &b->transform, world);
  if (!d2d_mat_invert(&s->inv, &m))
    return 0;
  if (b->kind == D2D_BRUSH_LINEAR || b->kind == D2D_BRUSH_RADIAL) {
    d2d_stops *st = (d2d_stops *)b->stops;
    int i;
    if (b->ramp_opacity != b->opacity) {
      for (i = 0; i < 256; i++)
        b->ramp[i] = premul(&st->ramp[i], b->opacity);
      b->ramp_opacity = b->opacity;
    }
    s->ramp = b->ramp;
    s->ext_x = st->extend;
    if (!st->n)
      return 0;
  }
  if (b->kind == D2D_BRUSH_LINEAR) {
    /* t = ((p - start) . d) / |d|^2 with p = inv(x, y): t is affine in
     * (x, y): t = a x + b y + c. */
    float dx = b->end.x - b->start.x, dy = b->end.y - b->start.y, l2 = dx * dx + dy * dy;
    if (l2 <= 0.0f) {
      /* Start and end are the same: the color of the last stop. */
      s->kind = D2D_BRUSH_SOLID;
      s->color = s->ramp[255];
      return s->color != 0;
    }
    s->a = (s->inv._11 * dx + s->inv._12 * dy) / l2;
    s->b = (s->inv._21 * dx + s->inv._22 * dy) / l2;
    s->c = ((s->inv._31 - b->start.x) * dx + (s->inv._32 - b->start.y) * dy) / l2;
    return 1;
  }
  if (b->kind == D2D_BRUSH_RADIAL) {
    if (b->rx == 0.0f || b->ry == 0.0f) {
      s->kind = D2D_BRUSH_SOLID;
      s->color = s->ramp[255];
      return s->color != 0;
    }
    s->cx = b->center.x;
    s->cy = b->center.y;
    s->rx = b->rx;
    s->ry = b->ry;
    s->fx = b->offset.x / b->rx;
    s->fy = b->offset.y / b->ry;
    /* The origin must be in the ellipse. */
    {
      float l = sqrtf(s->fx * s->fx + s->fy * s->fy);
      if (l > 0.999f) {
        s->fx *= 0.999f / l;
        s->fy *= 0.999f / l;
      }
    }
    return 1;
  }
  /* Bitmap: the brush space is in DIPs of the bitmap; scale to pixels. */
  {
    const d2d_bitmap *bm = b->bitmap ? d2d_bitmap_impl(b->bitmap) : NULL;
    D2D1_MATRIX_3X2_F sc;
    if (!bm || !bm->width || !bm->height)
      return 0;
    d2d_mat_identity(&sc);
    sc._11 = bm->dpi_x / 96.0f;
    sc._22 = bm->dpi_y / 96.0f;
    d2d_mat_mul(&s->inv, &s->inv, &sc);
    s->bmp = bm;
    s->ext_x = b->ext_x;
    s->ext_y = b->ext_y;
    s->linear = b->interp == D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
    s->sx0 = 0;
    s->sy0 = 0;
    s->sx1 = (long)bm->width;
    s->sy1 = (long)bm->height;
    return 1;
  }
}

/* Prepares a shader for DrawBitmap. */
void d2d_shader_bitmap(d2d_shader *s, const d2d_bitmap *b, const D2D1_RECT_F *src, const D2D1_RECT_F *dst,
                       const D2D1_MATRIX_3X2_F *world, float opacity, int linear) {
  D2D1_MATRIX_3X2_F m, inv;
  float sw = src->right - src->left, sh = src->bottom - src->top;
  float dw = dst->right - dst->left, dh = dst->bottom - dst->top;
  memset(s, 0, sizeof(*s));
  s->kind = D2D_BRUSH_BITMAP;
  s->bmp = b;
  s->opacity = opacity256(opacity);
  s->linear = linear;
  s->ext_x = s->ext_y = D2D1_EXTEND_MODE_CLAMP;
  /* The source pixels go to dst: x' = dst.left + (x - src.left) * dw / sw. */
  d2d_mat_identity(&m);
  m._11 = sw != 0.0f ? dw / sw : 0.0f;
  m._22 = sh != 0.0f ? dh / sh : 0.0f;
  m._31 = dst->left - src->left * m._11;
  m._32 = dst->top - src->top * m._22;
  d2d_mat_mul(&m, &m, world);
  if (!d2d_mat_invert(&inv, &m)) {
    s->opacity = 0;
    d2d_mat_identity(&inv);
  }
  s->inv = inv;
  s->sx0 = (long)floorf(src->left);
  s->sy0 = (long)floorf(src->top);
  s->sx1 = (long)ceilf(src->right);
  s->sy1 = (long)ceilf(src->bottom);
  if (s->sx0 < 0)
    s->sx0 = 0;
  if (s->sy0 < 0)
    s->sy0 = 0;
  if (s->sx1 > (long)b->width)
    s->sx1 = (long)b->width;
  if (s->sy1 > (long)b->height)
    s->sy1 = (long)b->height;
}

/* Gives the index of t (in units of the ramp: 0 to 1) with the extend
 * mode. */
static int ramp_index(float t, D2D1_EXTEND_MODE ext) {
  if (ext == D2D1_EXTEND_MODE_WRAP) {
    t -= floorf(t);
  } else if (ext == D2D1_EXTEND_MODE_MIRROR) {
    t = fmodf(fabsf(t), 2.0f);
    if (t > 1.0f)
      t = 2.0f - t;
  }
  if (!(t > 0.0f))
    return 0;
  if (t >= 1.0f)
    return 255;
  return (int)(t * 255.0f + 0.5f);
}

/* Gives the coordinate v in [lo, hi) with an extend mode. */
static long extend(long v, long lo, long hi, D2D1_EXTEND_MODE ext) {
  long n = hi - lo;
  if (n <= 0)
    return lo;
  if (ext == D2D1_EXTEND_MODE_WRAP) {
    v = (v - lo) % n;
    if (v < 0)
      v += n;
    return lo + v;
  }
  if (ext == D2D1_EXTEND_MODE_MIRROR) {
    long p = (v - lo) % (2 * n);
    if (p < 0)
      p += 2 * n;
    return lo + (p < n ? p : 2 * n - 1 - p);
  }
  return v < lo ? lo : v >= hi ? hi - 1 : v;
}

/* Gives the mix of two premultiplied colors: a * (256 - w) + b * w. */
static uint32_t lerp_px(uint32_t a, uint32_t b, uint32_t w) {
  uint32_t rb = ((a & 0x00FF00FFu) * (256u - w) + (b & 0x00FF00FFu) * w) >> 8;
  uint32_t ag = (((a >> 8) & 0x00FF00FFu) * (256u - w) + ((b >> 8) & 0x00FF00FFu) * w) >> 8;
  return (rb & 0x00FF00FFu) | ((ag & 0x00FF00FFu) << 8);
}

/* Gives the pixel at (x, y) of the bitmap of a shader with its extend
 * modes. */
static uint32_t bmp_px(const d2d_shader *s, long x, long y) {
  x = extend(x, s->sx0, s->sx1, s->ext_x);
  y = extend(y, s->sy0, s->sy1, s->ext_y);
  return d2d_bitmap_pixel(s->bmp, x, y);
}

/* Multiplies a premultiplied color by an opacity of 0 to 256. */
static uint32_t scale_px(uint32_t c, int o) {
  if (o >= 256)
    return c;
  return (((c & 0x00FF00FFu) * (uint32_t)o >> 8) & 0x00FF00FFu) |
         ((((c >> 8) & 0x00FF00FFu) * (uint32_t)o >> 8) & 0x00FF00FFu) << 8;
}

/* Writes the colors of n pixels from (x, y). */
void d2d_shade(const d2d_shader *s, int x, int y, int n, uint32_t *out) {
  int i;
  float px = (float)x + 0.5f, py = (float)y + 0.5f;
  switch (s->kind) {
  case D2D_BRUSH_SOLID:
    for (i = 0; i < n; i++)
      out[i] = s->color;
    return;
  case D2D_BRUSH_LINEAR: {
    float t = s->a * px + s->b * py + s->c;
    for (i = 0; i < n; i++, t += s->a)
      out[i] = s->ramp[ramp_index(t, s->ext_x)];
    return;
  }
  case D2D_BRUSH_RADIAL:
    for (i = 0; i < n; i++, px += 1.0f) {
      /* The point in the space of the unit circle. */
      float ux = (s->inv._11 * px + s->inv._21 * py + s->inv._31 - s->cx) / s->rx;
      float uy = (s->inv._12 * px + s->inv._22 * py + s->inv._32 - s->cy) / s->ry;
      float qx = ux - s->fx, qy = uy - s->fy;
      float a = s->fx * s->fx + s->fy * s->fy - 1.0f;
      float b = 2.0f * (qx * s->fx + qy * s->fy);
      float c = qx * qx + qy * qy;
      float disc = b * b - 4.0f * a * c, t;
      if (disc < 0.0f)
        disc = 0.0f;
      t = (-b - sqrtf(disc)) / (2.0f * a);
      out[i] = s->ramp[ramp_index(t, s->ext_x)];
    }
    return;
  case D2D_BRUSH_BITMAP:
    for (i = 0; i < n; i++, px += 1.0f) {
      float bx = s->inv._11 * px + s->inv._21 * py + s->inv._31;
      float by = s->inv._12 * px + s->inv._22 * py + s->inv._32;
      uint32_t c;
      if (!s->linear) {
        c = bmp_px(s, (long)floorf(bx), (long)floorf(by));
      } else {
        float fx = bx - 0.5f, fy = by - 0.5f;
        long ix = (long)floorf(fx), iy = (long)floorf(fy);
        uint32_t wx = (uint32_t)((fx - (float)ix) * 256.0f), wy = (uint32_t)((fy - (float)iy) * 256.0f);
        uint32_t top = lerp_px(bmp_px(s, ix, iy), bmp_px(s, ix + 1, iy), wx);
        uint32_t bot = lerp_px(bmp_px(s, ix, iy + 1), bmp_px(s, ix + 1, iy + 1), wx);
        c = lerp_px(top, bot, wy);
      }
      out[i] = scale_px(c, s->opacity);
    }
    return;
  default:
    for (i = 0; i < n; i++)
      out[i] = 0;
  }
}
