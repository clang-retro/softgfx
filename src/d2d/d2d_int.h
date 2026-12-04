/* d2d_int.h - the internal interface of softgfx Direct2D.
 *
 * The parts:
 * - path.c: the path of a geometry (figures of lines and cubic Bezier
 *   curves) and the change of a path to lines.
 * - raster.c: the scan converter. It changes edges to the coverage of
 *   each pixel, with anti-aliasing or without it.
 * - stroke.c: the stroke of a path. It makes polygons that the scan
 *   converter fills with the nonzero rule.
 * - geometry.c, brush.c, bitmap.c, target.c, factory.c: the COM
 *   objects.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D2D_INT_H
#define SGFX_D2D_INT_H

#define COBJMACROS
#include "../../include/d2d1.h"
#include "../../include/sgfx_d2d.h"
#include "../sgfx_int.h"

#ifdef __cplusplus
#error "this is C"
#endif

/* D2D_METHOD marks a function that a vtable calls. The caller uses the
 * type of a base interface, so the clang function sanitizer sees a
 * different type and stops the program. The attribute removes that
 * check for the method. */
#if defined(__clang__) && defined(__has_attribute)
#if __has_attribute(no_sanitize)
#define D2D_METHOD __attribute__((no_sanitize("function")))
#endif
#endif
#ifndef D2D_METHOD
#define D2D_METHOD
#endif

/* A point. */
typedef struct d2d_pt {
  float x, y;
} d2d_pt;

/* Matrix functions (math.c). */

/* Sets m to the identity matrix. */
void d2d_mat_identity(D2D1_MATRIX_3X2_F *m);
/* Sets out to a then b (a point changes by a first). out can be a or b. */
void d2d_mat_mul(D2D1_MATRIX_3X2_F *out, const D2D1_MATRIX_3X2_F *a, const D2D1_MATRIX_3X2_F *b);
/* Sets out to the inverse of m. Gives 0 when m has no inverse. */
int d2d_mat_invert(D2D1_MATRIX_3X2_F *out, const D2D1_MATRIX_3X2_F *m);
/* Gives the point p changed by m (m can be NULL: no change). */
d2d_pt d2d_mat_apply(const D2D1_MATRIX_3X2_F *m, d2d_pt p);
/* Gives the largest change of length that m makes (the larger singular
 * value). Gives 1 for NULL. */
float d2d_mat_scale(const D2D1_MATRIX_3X2_F *m);
/* Gives 1 when m only scales and moves (no rotation and no skew). */
int d2d_mat_axis_aligned(const D2D1_MATRIX_3X2_F *m);

/* Paths (path.c). */

#define D2D_SEG_LINE 0
#define D2D_SEG_CUBIC 1

/* A segment: a line to p[0], or a cubic curve with the control points
 * p[0] and p[1] to p[2]. flags has the D2D1_PATH_SEGMENT bits. */
typedef struct d2d_seg {
  unsigned char type, flags;
  d2d_pt p[3];
} d2d_seg;

/* A figure: a start point and nseg segments from segs[first]. */
typedef struct d2d_fig {
  d2d_pt start;
  long first, nseg;
  unsigned char hollow, closed;
} d2d_fig;

/* A path: figures and their segments, and the fill mode. */
typedef struct d2d_path {
  d2d_fig *figs;
  long nfig, capfig;
  d2d_seg *segs;
  long nseg, capseg;
  D2D1_FILL_MODE fill_mode;
  int open_fig; /* 1 while a figure has no end */
  int error;    /* 1 after an allocation failed */
} d2d_path;

/* Frees the memory of a path and sets it to empty. */
void d2d_path_free(d2d_path *p);
/* Removes the figures of a path. */
void d2d_path_clear(d2d_path *p);
/* Starts a figure at pt. */
void d2d_path_begin(d2d_path *p, d2d_pt pt, int hollow);
/* Adds a line to pt. */
void d2d_path_line(d2d_path *p, d2d_pt pt, int flags);
/* Adds a cubic curve. */
void d2d_path_cubic(d2d_path *p, d2d_pt c1, d2d_pt c2, d2d_pt end, int flags);
/* Adds a quadratic curve as a cubic curve. */
void d2d_path_quad(d2d_path *p, d2d_pt c, d2d_pt end, int flags);
/* Adds an elliptic arc as cubic curves. */
void d2d_path_arc(d2d_path *p, const D2D1_ARC_SEGMENT *arc, int flags);
/* Ends the figure. */
void d2d_path_end(d2d_path *p, int closed);
/* Gives the current point of the open figure. */
d2d_pt d2d_path_current(const d2d_path *p);
/* Adds the figures of src, changed by m (NULL: no change). */
void d2d_path_append(d2d_path *dst, const d2d_path *src, const D2D1_MATRIX_3X2_F *m);
/* Adds a rectangle, a rounded rectangle or an ellipse as a figure. */
void d2d_path_rect(d2d_path *p, const D2D1_RECT_F *r);
void d2d_path_rounded_rect(d2d_path *p, const D2D1_ROUNDED_RECT *r);
void d2d_path_ellipse(d2d_path *p, const D2D1_ELLIPSE *e);

/* A polyline: the points of one figure after the change to lines. */
typedef struct d2d_poly {
  d2d_pt *pts;
  unsigned char *round; /* 1 where the join at the point must be round */
  unsigned char *skip;  /* 1 where the line from the point is not stroked */
  long n, cap;
  int closed;
} d2d_poly;

/* Changes figure f of path p to lines, with the matrix m (NULL: no
 * change) and the flatness tol in the space after m. Points that are
 * the same as the point before are removed. Gives 0 when no memory. */
int d2d_flatten_fig(const d2d_path *p, long f, const D2D1_MATRIX_3X2_F *m, float tol, d2d_poly *out);
/* Frees the memory of a polyline. */
void d2d_poly_free(d2d_poly *pl);

/* Gives the bounds of the path changed by m. Gives 0 for an empty
 * path (then the bounds are an empty rectangle). */
int d2d_path_bounds(const d2d_path *p, const D2D1_MATRIX_3X2_F *m, D2D1_RECT_F *out);

/* Edges and the scan converter (raster.c). */

typedef struct d2d_edge {
  float x0, y0, x1, y1; /* y0 < y1 */
  int dir;              /* 1 down, -1 up */
} d2d_edge;

typedef struct d2d_edges {
  d2d_edge *e;
  long n, cap;
  float minx, miny, maxx, maxy;
  int error;
} d2d_edges;

/* Sets a list of edges to empty. */
void d2d_edges_init(d2d_edges *E);
/* Frees the memory of a list of edges. */
void d2d_edges_free(d2d_edges *E);
/* Adds the edge from a to b. A horizontal edge is not kept. */
void d2d_edges_add(d2d_edges *E, d2d_pt a, d2d_pt b);
/* Adds a closed polygon of n points. */
void d2d_edges_polygon(d2d_edges *E, const d2d_pt *pts, long n);
/* Adds the filled figures of a path, changed by m. */
void d2d_edges_fill_path(d2d_edges *E, const d2d_path *p, const D2D1_MATRIX_3X2_F *m, float tol);

/* A function that receives the coverage of a row: cov[i] is the
 * coverage (0 to 255) of the pixel (x + i, y). */
typedef void (*d2d_span_fn)(void *ctx, int y, int x, int n, const uint8_t *cov);

/* Scan converts the edges in the clip rectangle. winding is 1 for the
 * nonzero rule, 0 for the even-odd rule. aa is 1 for anti-aliasing.
 * Calls fn for each row that has coverage. Gives 0 when no memory. */
int d2d_raster(const d2d_edges *E, int winding, int aa, const sgfx_irect *clip, d2d_span_fn fn,
               void *ctx);

/* Gives the winding number of the edges at the point (x, y) for the
 * rule (winding: nonzero), as 0 (outside) or 1 (inside). */
int d2d_edges_contain(const d2d_edges *E, int winding, float x, float y);

/* Strokes (stroke.c). */

/* The parts of a stroke style. */
typedef struct d2d_stroke_props {
  D2D1_CAP_STYLE start_cap, end_cap, dash_cap;
  D2D1_LINE_JOIN join;
  float miter_limit;
  D2D1_DASH_STYLE dash_style;
  float dash_offset;
  float *dashes;
  UINT32 ndash;
} d2d_stroke_props;

/* Adds the polygons of the stroke of path p to E. width is in the
 * space of the path; m changes the polygons to the space of E. style
 * can be NULL (a solid line with flat caps and miter joins). */
void d2d_stroke_path(d2d_edges *E, const d2d_path *p, float width, const d2d_stroke_props *style,
                     const D2D1_MATRIX_3X2_F *m, float tol);

/* Gives the properties of a stroke style object (NULL for NULL). */
const d2d_stroke_props *d2d_stroke_style_props(ID2D1StrokeStyle *s);

/* Geometries (geometry.c). */

/* Gives the path of a geometry of softgfx, or NULL for a geometry of
 * another implementation. */
const d2d_path *d2d_geometry_path(ID2D1Geometry *g);
/* Gives the figures of any geometry: the path of a geometry of softgfx,
 * or the result of Simplify of another geometry in tmp (then free tmp
 * with d2d_path_free). Gives NULL on failure. */
const d2d_path *d2d_geometry_any_path(ID2D1Geometry *g, d2d_path *tmp);
/* Makes a path geometry from a path (the geometry takes the path). */
HRESULT d2d_path_geometry_from(ID2D1Factory *f, d2d_path *p, ID2D1PathGeometry **out);
/* Gives the triangles of a mesh. */
const D2D1_TRIANGLE *d2d_mesh_triangles(ID2D1Mesh *m, UINT32 *count);
/* Makes a mesh. */
HRESULT d2d_mesh_create(ID2D1Factory *f, ID2D1Mesh **out);

/* Bitmaps (bitmap.c). A bitmap keeps its pixels as premultiplied
 * 0xAARRGGBB values, or as alpha values (8 bits) for A8. */
typedef struct d2d_bitmap {
  const ID2D1BitmapVtbl *lpVtbl;
  LONG ref;
  ID2D1Factory *factory;
  UINT32 width, height;
  D2D1_PIXEL_FORMAT format;
  float dpi_x, dpi_y;
  uint32_t *px; /* width * height, or NULL for A8 */
  uint8_t *a8;  /* width * height for A8 */
  void *owner;  /* the render target of a compatible render target */
} d2d_bitmap;

/* Gives the bitmap of softgfx of an interface, or NULL. */
d2d_bitmap *d2d_bitmap_impl(ID2D1Bitmap *b);
/* Makes a bitmap. data can be NULL (transparent black). */
HRESULT d2d_bitmap_create(ID2D1Factory *f, UINT32 w, UINT32 h, const void *data, UINT32 pitch,
                          const D2D1_PIXEL_FORMAT *fmt, float dpix, float dpiy, ID2D1Bitmap **out);
/* Gives the pixel (x, y) of a bitmap as premultiplied 0xAARRGGBB. */
uint32_t d2d_bitmap_pixel(const d2d_bitmap *b, long x, long y);

/* Brushes (brush.c). */

#define D2D_BRUSH_SOLID 1
#define D2D_BRUSH_LINEAR 2
#define D2D_BRUSH_RADIAL 3
#define D2D_BRUSH_BITMAP 4

/* A shader: it gives the colors of a brush for the pixels of a row. */
typedef struct d2d_shader {
  int kind;
  uint32_t color;          /* solid: premultiplied, with the opacity */
  D2D1_MATRIX_3X2_F inv;   /* device space to brush space */
  const uint32_t *ramp;    /* gradients: 256 premultiplied colors */
  D2D1_EXTEND_MODE ext_x, ext_y;
  float a, b, c;           /* gradient parameters */
  float fx, fy, rx, ry, cx, cy;
  const d2d_bitmap *bmp;
  int linear;              /* bitmaps: 1 for bilinear filtering */
  long sx0, sy0, sx1, sy1; /* bitmaps: the source rectangle (clamp) */
  int opacity;             /* 0 to 256 */
} d2d_shader;

/* Prepares a shader for a brush of softgfx with the world transform
 * world. Gives 0 when the brush draws nothing. */
int d2d_shader_init(d2d_shader *s, ID2D1Brush *brush, const D2D1_MATRIX_3X2_F *world);
/* Prepares a shader that draws the rectangle src of a bitmap (in
 * pixels) into the rectangle dst (in the space before world). */
void d2d_shader_bitmap(d2d_shader *s, const d2d_bitmap *b, const D2D1_RECT_F *src, const D2D1_RECT_F *dst,
                       const D2D1_MATRIX_3X2_F *world, float opacity, int linear);
/* Writes the premultiplied colors of n pixels from (x, y) to out. */
void d2d_shade(const d2d_shader *s, int x, int y, int n, uint32_t *out);
/* Gives 1 when a brush is an object of softgfx. */
int d2d_is_brush(ID2D1Brush *b);

/* The factory (factory.c). */
extern const ID2D1FactoryVtbl d2d_factory_vtbl;

/* Gives the DPI of a factory. */
void d2d_factory_dpi(ID2D1Factory *f, float *dx, float *dy);

/* COM helpers. */

/* Gives 1 when riid is one of the IIDs in the NULL-terminated list. */
int d2d_iid_in(REFIID riid, const IID *const *list);
/* Gives 1 when two IIDs are the same. */
int d2d_iid_eq(REFIID a, const IID *b);

/* Render targets (target.c). */

#define D2D_RT_BITMAP 1 /* a compatible render target */
#define D2D_RT_HWND 2
#define D2D_RT_DC 3
#define D2D_RT_MEMORY 4
#define D2D_RT_WIC 5

/* The state of a clip or a layer of the stack of a render target. */
typedef struct d2d_layer_state {
  int is_layer;
  sgfx_irect clip;        /* the clip before this entry */
  uint32_t *px;           /* layer: the pixels before the layer */
  D2D1_LAYER_PARAMETERS params;
  D2D1_MATRIX_3X2_F world; /* layer: the transform of PushLayer */
  ID2D1Layer *layer;
} d2d_layer_state;

typedef struct d2d_rt d2d_rt;

/* A render target. All kinds use this structure: the vtable gives the
 * kind of interface. */
struct d2d_rt {
  const void *lpVtbl;
  const ID2D1GdiInteropRenderTargetVtbl *gdi_vtbl;
  LONG ref;
  int kind;
  ID2D1Factory *factory;
  D2D1_RENDER_TARGET_PROPERTIES props;
  float dpi_x, dpi_y;
  UINT32 width, height;   /* pixels */
  uint32_t *px;           /* the current pixels (a layer or the target) */
  uint32_t *base;         /* the pixels of the target */
  int own_base;           /* 1 when the target frees base */
  sgfx_irect clip;
  int drawing;            /* 1 between BeginDraw and EndDraw */
  HRESULT error;          /* the first error since BeginDraw */
  D2D1_DRAWING_STATE_DESCRIPTION state;
  IDWriteRenderingParams *text_params;
  d2d_layer_state *stack;
  int depth, cap;
  /* Kind data. */
  HWND hwnd;
  D2D1_PRESENT_OPTIONS present;
  HDC hdc;
  RECT dc_rect;
  void *sys;              /* data of the system (a DIB section on Windows) */
  ID2D1Bitmap *bitmap;    /* D2D_RT_BITMAP: the bitmap */
  void *mem;              /* D2D_RT_MEMORY: the memory of the caller */
  long mem_pitch;
  IWICBitmap *wic;
  /* Called by EndDraw (and Flush) to show the pixels. */
  HRESULT (*flush)(d2d_rt *rt);
};

/* Makes a render target of a kind with the properties props and a size
 * in pixels. Gives the target with a reference count of 1. */
HRESULT d2d_rt_create(ID2D1Factory *f, int kind, const D2D1_RENDER_TARGET_PROPERTIES *props, UINT32 w,
                      UINT32 h, d2d_rt **out);
/* Changes the size of a render target. The pixels are cleared. */
HRESULT d2d_rt_resize(d2d_rt *rt, UINT32 w, UINT32 h);
/* Gives the render target of softgfx of an interface, or NULL. */
d2d_rt *d2d_rt_impl(ID2D1RenderTarget *t);

/* The constructors of the other objects. */
HRESULT d2d_create_stops(ID2D1Factory *f, const D2D1_GRADIENT_STOP *stops, UINT32 n, D2D1_GAMMA gamma,
                         D2D1_EXTEND_MODE ext, ID2D1GradientStopCollection **out);
HRESULT d2d_create_solid_brush(ID2D1Factory *f, const D2D1_COLOR_F *c, const D2D1_BRUSH_PROPERTIES *p,
                               ID2D1SolidColorBrush **out);
HRESULT d2d_create_linear_brush(ID2D1Factory *f, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *lp,
                                const D2D1_BRUSH_PROPERTIES *p, ID2D1GradientStopCollection *stops,
                                ID2D1LinearGradientBrush **out);
HRESULT d2d_create_radial_brush(ID2D1Factory *f, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *rp,
                                const D2D1_BRUSH_PROPERTIES *p, ID2D1GradientStopCollection *stops,
                                ID2D1RadialGradientBrush **out);
HRESULT d2d_create_bitmap_brush(ID2D1Factory *f, ID2D1Bitmap *bmp, const D2D1_BITMAP_BRUSH_PROPERTIES *bp,
                                const D2D1_BRUSH_PROPERTIES *p, ID2D1BitmapBrush **out);
/* Makes a bitmap from a WIC bitmap source (IWICBitmapSource). */
HRESULT d2d_bitmap_from_wic(ID2D1Factory *f, IWICBitmapSource *src, const D2D1_BITMAP_PROPERTIES *props,
                            ID2D1Bitmap **out);
/* Gives the size of a WIC bitmap. */
HRESULT d2d_wic_size(IWICBitmap *wic, UINT32 *w, UINT32 *h);
/* Writes the pixels of a WIC render target to its WIC bitmap. */
HRESULT d2d_wic_write(d2d_rt *rt);

/* Present functions of the systems (present.c). */

/* Shows the pixels of an HWND render target. */
HRESULT d2d_present_hwnd(d2d_rt *rt);
/* Gives the size of the client area of a window. */
void d2d_window_size(HWND hwnd, UINT32 *w, UINT32 *h);
/* Binds a DC render target to a DC: reads the pixels of the DC. */
HRESULT d2d_dc_bind(d2d_rt *rt, HDC hdc, const RECT *r);
/* Writes the pixels of a DC render target to its DC. */
HRESULT d2d_present_dc(d2d_rt *rt);
/* Frees the data of the system of a render target. */
void d2d_present_free(d2d_rt *rt);

/* The text functions of DirectWrite (text.c), for DrawText,
 * DrawTextLayout and DrawGlyphRun. */
void d2d_draw_text(d2d_rt *rt, const WCHAR *s, UINT32 len, IDWriteTextFormat *fmt, const D2D1_RECT_F *r,
                   ID2D1Brush *brush, D2D1_DRAW_TEXT_OPTIONS opt, DWRITE_MEASURING_MODE mm);
void d2d_draw_text_layout(d2d_rt *rt, D2D1_POINT_2F origin, IDWriteTextLayout *layout, ID2D1Brush *brush,
                          D2D1_DRAW_TEXT_OPTIONS opt);
void d2d_draw_glyph_run(d2d_rt *rt, D2D1_POINT_2F origin, const DWRITE_GLYPH_RUN *run, ID2D1Brush *brush,
                        DWRITE_MEASURING_MODE mm);

/* Gives the matrix of the world transform to pixels (target.c). */
void d2d_rt_world_device(const d2d_rt *rt, D2D1_MATRIX_3X2_F *out);

/* Fills the edges with a brush on a render target (target.c). */
void d2d_rt_fill_edges(d2d_rt *rt, const d2d_edges *E, int winding, ID2D1Brush *brush, ID2D1Brush *opacity);

#endif /* SGFX_D2D_INT_H */
