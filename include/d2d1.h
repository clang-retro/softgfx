/* d2d1.h - Direct2D 1.0, the 2D drawing interface of Windows 7.
 *
 * softgfx implements Direct2D in software (libsgfx-d2d.a). The vtables
 * have the order of the Windows interfaces, so that a program can use
 * the same objects as the objects of d2d1.dll. A method that gives a
 * structure (for example GetSize) has a hidden pointer to the result
 * after This, as in the Microsoft C++ ABI. In C++, an inline function
 * gives the structure by value.
 *
 * The interface part of this file comes from tools/gen-d2d1.py. Do not
 * change it by hand: change the script and run it again.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D2D1_H
#define SGFX_D2D1_H

#include "dcommon.h"
#include "d2derr.h"

#ifndef interface
#define interface struct
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef D2D_POINT_2U D2D1_POINT_2U;
typedef D2D_POINT_2F D2D1_POINT_2F;
typedef D2D_RECT_F D2D1_RECT_F;
typedef D2D_RECT_U D2D1_RECT_U;
typedef D2D_SIZE_F D2D1_SIZE_F;
typedef D2D_SIZE_U D2D1_SIZE_U;
typedef D2D_COLOR_F D2D1_COLOR_F;
typedef D2D_MATRIX_3X2_F D2D1_MATRIX_3X2_F;
typedef UINT64 D2D1_TAG;

#define D2D1_DEFAULT_FLATTENING_TOLERANCE (0.25f)
#define D2D1_INVALID_TAG ((D2D1_TAG)0)

/* The interfaces of other APIs that Direct2D refers to. */
#ifndef __IWICBitmapSource_FWD_DEFINED__
#define __IWICBitmapSource_FWD_DEFINED__
typedef interface IWICBitmapSource IWICBitmapSource;
#endif
#ifndef __IWICBitmap_FWD_DEFINED__
#define __IWICBitmap_FWD_DEFINED__
typedef interface IWICBitmap IWICBitmap;
#endif
#ifndef __IDXGISurface_FWD_DEFINED__
#define __IDXGISurface_FWD_DEFINED__
typedef interface IDXGISurface IDXGISurface;
#endif
#ifndef __IDWriteTextFormat_FWD_DEFINED__
#define __IDWriteTextFormat_FWD_DEFINED__
typedef interface IDWriteTextFormat IDWriteTextFormat;
#endif
#ifndef __IDWriteTextLayout_FWD_DEFINED__
#define __IDWriteTextLayout_FWD_DEFINED__
typedef interface IDWriteTextLayout IDWriteTextLayout;
#endif
#ifndef __IDWriteRenderingParams_FWD_DEFINED__
#define __IDWriteRenderingParams_FWD_DEFINED__
typedef interface IDWriteRenderingParams IDWriteRenderingParams;
#endif
#ifndef __IDWriteFontFace_FWD_DEFINED__
#define __IDWriteFontFace_FWD_DEFINED__
typedef interface IDWriteFontFace IDWriteFontFace;
#endif
#ifndef SGFX_DWRITE_GLYPH_RUN_FWD
#define SGFX_DWRITE_GLYPH_RUN_FWD
typedef struct DWRITE_GLYPH_RUN DWRITE_GLYPH_RUN;
#endif

/* The gamma of the interpolation of gradient colors. */
typedef enum D2D1_GAMMA {
  D2D1_GAMMA_2_2 = 0,
  D2D1_GAMMA_1_0 = 1,
  D2D1_GAMMA_FORCE_DWORD = 0x7FFFFFFF
} D2D1_GAMMA;

/* The type of content of an opacity mask. */
typedef enum D2D1_OPACITY_MASK_CONTENT {
  D2D1_OPACITY_MASK_CONTENT_GRAPHICS = 0,
  D2D1_OPACITY_MASK_CONTENT_TEXT_NATURAL = 1,
  D2D1_OPACITY_MASK_CONTENT_TEXT_GDI_COMPATIBLE = 2,
  D2D1_OPACITY_MASK_CONTENT_FORCE_DWORD = 0x7FFFFFFF
} D2D1_OPACITY_MASK_CONTENT;

/* What a brush draws outside its area. */
typedef enum D2D1_EXTEND_MODE {
  D2D1_EXTEND_MODE_CLAMP = 0,
  D2D1_EXTEND_MODE_WRAP = 1,
  D2D1_EXTEND_MODE_MIRROR = 2,
  D2D1_EXTEND_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_EXTEND_MODE;

typedef enum D2D1_ANTIALIAS_MODE {
  D2D1_ANTIALIAS_MODE_PER_PRIMITIVE = 0,
  D2D1_ANTIALIAS_MODE_ALIASED = 1,
  D2D1_ANTIALIAS_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_ANTIALIAS_MODE;

typedef enum D2D1_TEXT_ANTIALIAS_MODE {
  D2D1_TEXT_ANTIALIAS_MODE_DEFAULT = 0,
  D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE = 1,
  D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE = 2,
  D2D1_TEXT_ANTIALIAS_MODE_ALIASED = 3,
  D2D1_TEXT_ANTIALIAS_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_TEXT_ANTIALIAS_MODE;

typedef enum D2D1_BITMAP_INTERPOLATION_MODE {
  D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR = 0,
  D2D1_BITMAP_INTERPOLATION_MODE_LINEAR = 1,
  D2D1_BITMAP_INTERPOLATION_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_BITMAP_INTERPOLATION_MODE;

typedef enum D2D1_DRAW_TEXT_OPTIONS {
  D2D1_DRAW_TEXT_OPTIONS_NO_SNAP = 0x00000001,
  D2D1_DRAW_TEXT_OPTIONS_CLIP = 0x00000002,
  D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT = 0x00000004,
  D2D1_DRAW_TEXT_OPTIONS_NONE = 0x00000000,
  D2D1_DRAW_TEXT_OPTIONS_FORCE_DWORD = 0x7FFFFFFF
} D2D1_DRAW_TEXT_OPTIONS;

typedef enum D2D1_ARC_SIZE {
  D2D1_ARC_SIZE_SMALL = 0,
  D2D1_ARC_SIZE_LARGE = 1,
  D2D1_ARC_SIZE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_ARC_SIZE;

typedef enum D2D1_CAP_STYLE {
  D2D1_CAP_STYLE_FLAT = 0,
  D2D1_CAP_STYLE_SQUARE = 1,
  D2D1_CAP_STYLE_ROUND = 2,
  D2D1_CAP_STYLE_TRIANGLE = 3,
  D2D1_CAP_STYLE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_CAP_STYLE;

typedef enum D2D1_DASH_STYLE {
  D2D1_DASH_STYLE_SOLID = 0,
  D2D1_DASH_STYLE_DASH = 1,
  D2D1_DASH_STYLE_DOT = 2,
  D2D1_DASH_STYLE_DASH_DOT = 3,
  D2D1_DASH_STYLE_DASH_DOT_DOT = 4,
  D2D1_DASH_STYLE_CUSTOM = 5,
  D2D1_DASH_STYLE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_DASH_STYLE;

typedef enum D2D1_LINE_JOIN {
  D2D1_LINE_JOIN_MITER = 0,
  D2D1_LINE_JOIN_BEVEL = 1,
  D2D1_LINE_JOIN_ROUND = 2,
  D2D1_LINE_JOIN_MITER_OR_BEVEL = 3,
  D2D1_LINE_JOIN_FORCE_DWORD = 0x7FFFFFFF
} D2D1_LINE_JOIN;

typedef enum D2D1_COMBINE_MODE {
  D2D1_COMBINE_MODE_UNION = 0,
  D2D1_COMBINE_MODE_INTERSECT = 1,
  D2D1_COMBINE_MODE_XOR = 2,
  D2D1_COMBINE_MODE_EXCLUDE = 3,
  D2D1_COMBINE_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_COMBINE_MODE;

typedef enum D2D1_GEOMETRY_RELATION {
  D2D1_GEOMETRY_RELATION_UNKNOWN = 0,
  D2D1_GEOMETRY_RELATION_DISJOINT = 1,
  D2D1_GEOMETRY_RELATION_IS_CONTAINED = 2,
  D2D1_GEOMETRY_RELATION_CONTAINS = 3,
  D2D1_GEOMETRY_RELATION_OVERLAP = 4,
  D2D1_GEOMETRY_RELATION_FORCE_DWORD = 0x7FFFFFFF
} D2D1_GEOMETRY_RELATION;

typedef enum D2D1_GEOMETRY_SIMPLIFICATION_OPTION {
  D2D1_GEOMETRY_SIMPLIFICATION_OPTION_CUBICS_AND_LINES = 0,
  D2D1_GEOMETRY_SIMPLIFICATION_OPTION_LINES = 1,
  D2D1_GEOMETRY_SIMPLIFICATION_OPTION_FORCE_DWORD = 0x7FFFFFFF
} D2D1_GEOMETRY_SIMPLIFICATION_OPTION;

typedef enum D2D1_FIGURE_BEGIN {
  D2D1_FIGURE_BEGIN_FILLED = 0,
  D2D1_FIGURE_BEGIN_HOLLOW = 1,
  D2D1_FIGURE_BEGIN_FORCE_DWORD = 0x7FFFFFFF
} D2D1_FIGURE_BEGIN;

typedef enum D2D1_FIGURE_END {
  D2D1_FIGURE_END_OPEN = 0,
  D2D1_FIGURE_END_CLOSED = 1,
  D2D1_FIGURE_END_FORCE_DWORD = 0x7FFFFFFF
} D2D1_FIGURE_END;

typedef enum D2D1_PATH_SEGMENT {
  D2D1_PATH_SEGMENT_NONE = 0x00000000,
  D2D1_PATH_SEGMENT_FORCE_UNSTROKED = 0x00000001,
  D2D1_PATH_SEGMENT_FORCE_ROUND_LINE_JOIN = 0x00000002,
  D2D1_PATH_SEGMENT_FORCE_DWORD = 0x7FFFFFFF
} D2D1_PATH_SEGMENT;

typedef enum D2D1_SWEEP_DIRECTION {
  D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE = 0,
  D2D1_SWEEP_DIRECTION_CLOCKWISE = 1,
  D2D1_SWEEP_DIRECTION_FORCE_DWORD = 0x7FFFFFFF
} D2D1_SWEEP_DIRECTION;

typedef enum D2D1_FILL_MODE {
  D2D1_FILL_MODE_ALTERNATE = 0,
  D2D1_FILL_MODE_WINDING = 1,
  D2D1_FILL_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_FILL_MODE;

typedef enum D2D1_LAYER_OPTIONS {
  D2D1_LAYER_OPTIONS_NONE = 0x00000000,
  D2D1_LAYER_OPTIONS_INITIALIZE_FOR_CLEARTYPE = 0x00000001,
  D2D1_LAYER_OPTIONS_FORCE_DWORD = 0x7FFFFFFF
} D2D1_LAYER_OPTIONS;

typedef enum D2D1_WINDOW_STATE {
  D2D1_WINDOW_STATE_NONE = 0x0000000,
  D2D1_WINDOW_STATE_OCCLUDED = 0x0000001,
  D2D1_WINDOW_STATE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_WINDOW_STATE;

typedef enum D2D1_RENDER_TARGET_TYPE {
  D2D1_RENDER_TARGET_TYPE_DEFAULT = 0,
  D2D1_RENDER_TARGET_TYPE_SOFTWARE = 1,
  D2D1_RENDER_TARGET_TYPE_HARDWARE = 2,
  D2D1_RENDER_TARGET_TYPE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_RENDER_TARGET_TYPE;

typedef enum D2D1_FEATURE_LEVEL {
  D2D1_FEATURE_LEVEL_DEFAULT = 0,
  D2D1_FEATURE_LEVEL_9 = 0x9100,
  D2D1_FEATURE_LEVEL_10 = 0xA000,
  D2D1_FEATURE_LEVEL_FORCE_DWORD = 0x7FFFFFFF
} D2D1_FEATURE_LEVEL;

typedef enum D2D1_RENDER_TARGET_USAGE {
  D2D1_RENDER_TARGET_USAGE_NONE = 0x00000000,
  D2D1_RENDER_TARGET_USAGE_FORCE_BITMAP_REMOTING = 0x00000001,
  D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE = 0x00000002,
  D2D1_RENDER_TARGET_USAGE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_RENDER_TARGET_USAGE;

typedef enum D2D1_PRESENT_OPTIONS {
  D2D1_PRESENT_OPTIONS_NONE = 0x00000000,
  D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS = 0x00000001,
  D2D1_PRESENT_OPTIONS_IMMEDIATELY = 0x00000002,
  D2D1_PRESENT_OPTIONS_FORCE_DWORD = 0x7FFFFFFF
} D2D1_PRESENT_OPTIONS;

typedef enum D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS {
  D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE = 0x00000000,
  D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_GDI_COMPATIBLE = 0x00000001,
  D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_FORCE_DWORD = 0x7FFFFFFF
} D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS;

typedef enum D2D1_DC_INITIALIZE_MODE {
  D2D1_DC_INITIALIZE_MODE_COPY = 0,
  D2D1_DC_INITIALIZE_MODE_CLEAR = 1,
  D2D1_DC_INITIALIZE_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_DC_INITIALIZE_MODE;

typedef enum D2D1_DEBUG_LEVEL {
  D2D1_DEBUG_LEVEL_NONE = 0,
  D2D1_DEBUG_LEVEL_ERROR = 1,
  D2D1_DEBUG_LEVEL_WARNING = 2,
  D2D1_DEBUG_LEVEL_INFORMATION = 3,
  D2D1_DEBUG_LEVEL_FORCE_DWORD = 0x7FFFFFFF
} D2D1_DEBUG_LEVEL;

typedef enum D2D1_FACTORY_TYPE {
  D2D1_FACTORY_TYPE_SINGLE_THREADED = 0,
  D2D1_FACTORY_TYPE_MULTI_THREADED = 1,
  D2D1_FACTORY_TYPE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_FACTORY_TYPE;

typedef struct D2D1_BITMAP_PROPERTIES {
  D2D1_PIXEL_FORMAT pixelFormat;
  FLOAT dpiX;
  FLOAT dpiY;
} D2D1_BITMAP_PROPERTIES;

typedef struct D2D1_GRADIENT_STOP {
  FLOAT position;
  D2D1_COLOR_F color;
} D2D1_GRADIENT_STOP;

typedef struct D2D1_BRUSH_PROPERTIES {
  FLOAT opacity;
  D2D1_MATRIX_3X2_F transform;
} D2D1_BRUSH_PROPERTIES;

typedef struct D2D1_BITMAP_BRUSH_PROPERTIES {
  D2D1_EXTEND_MODE extendModeX;
  D2D1_EXTEND_MODE extendModeY;
  D2D1_BITMAP_INTERPOLATION_MODE interpolationMode;
} D2D1_BITMAP_BRUSH_PROPERTIES;

typedef struct D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES {
  D2D1_POINT_2F startPoint;
  D2D1_POINT_2F endPoint;
} D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES;

typedef struct D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES {
  D2D1_POINT_2F center;
  D2D1_POINT_2F gradientOriginOffset;
  FLOAT radiusX;
  FLOAT radiusY;
} D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES;

typedef struct D2D1_BEZIER_SEGMENT {
  D2D1_POINT_2F point1;
  D2D1_POINT_2F point2;
  D2D1_POINT_2F point3;
} D2D1_BEZIER_SEGMENT;

typedef struct D2D1_TRIANGLE {
  D2D1_POINT_2F point1;
  D2D1_POINT_2F point2;
  D2D1_POINT_2F point3;
} D2D1_TRIANGLE;

typedef struct D2D1_ARC_SEGMENT {
  D2D1_POINT_2F point;
  D2D1_SIZE_F size;
  FLOAT rotationAngle;
  D2D1_SWEEP_DIRECTION sweepDirection;
  D2D1_ARC_SIZE arcSize;
} D2D1_ARC_SEGMENT;

typedef struct D2D1_QUADRATIC_BEZIER_SEGMENT {
  D2D1_POINT_2F point1;
  D2D1_POINT_2F point2;
} D2D1_QUADRATIC_BEZIER_SEGMENT;

typedef struct D2D1_ELLIPSE {
  D2D1_POINT_2F point;
  FLOAT radiusX;
  FLOAT radiusY;
} D2D1_ELLIPSE;

typedef struct D2D1_ROUNDED_RECT {
  D2D1_RECT_F rect;
  FLOAT radiusX;
  FLOAT radiusY;
} D2D1_ROUNDED_RECT;

typedef struct D2D1_STROKE_STYLE_PROPERTIES {
  D2D1_CAP_STYLE startCap;
  D2D1_CAP_STYLE endCap;
  D2D1_CAP_STYLE dashCap;
  D2D1_LINE_JOIN lineJoin;
  FLOAT miterLimit;
  D2D1_DASH_STYLE dashStyle;
  FLOAT dashOffset;
} D2D1_STROKE_STYLE_PROPERTIES;

/* The geometry and the brush of a layer. */
typedef struct D2D1_LAYER_PARAMETERS {
  D2D1_RECT_F contentBounds;
  interface ID2D1Geometry *geometricMask;
  D2D1_ANTIALIAS_MODE maskAntialiasMode;
  D2D1_MATRIX_3X2_F maskTransform;
  FLOAT opacity;
  interface ID2D1Brush *opacityBrush;
  D2D1_LAYER_OPTIONS layerOptions;
} D2D1_LAYER_PARAMETERS;

typedef struct D2D1_RENDER_TARGET_PROPERTIES {
  D2D1_RENDER_TARGET_TYPE type;
  D2D1_PIXEL_FORMAT pixelFormat;
  FLOAT dpiX;
  FLOAT dpiY;
  D2D1_RENDER_TARGET_USAGE usage;
  D2D1_FEATURE_LEVEL minLevel;
} D2D1_RENDER_TARGET_PROPERTIES;

typedef struct D2D1_HWND_RENDER_TARGET_PROPERTIES {
  HWND hwnd;
  D2D1_SIZE_U pixelSize;
  D2D1_PRESENT_OPTIONS presentOptions;
} D2D1_HWND_RENDER_TARGET_PROPERTIES;

typedef struct D2D1_DRAWING_STATE_DESCRIPTION {
  D2D1_ANTIALIAS_MODE antialiasMode;
  D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode;
  D2D1_TAG tag1;
  D2D1_TAG tag2;
  D2D1_MATRIX_3X2_F transform;
} D2D1_DRAWING_STATE_DESCRIPTION;

typedef struct D2D1_FACTORY_OPTIONS {
  D2D1_DEBUG_LEVEL debugLevel;
} D2D1_FACTORY_OPTIONS;

#ifdef __cplusplus
}
#endif

/* BEGIN GENERATED INTERFACES */
/* Forward declarations of the interfaces. */
#ifndef __ID2D1Resource_FWD_DEFINED__
#define __ID2D1Resource_FWD_DEFINED__
typedef interface ID2D1Resource ID2D1Resource;
#endif
#ifndef __ID2D1Image_FWD_DEFINED__
#define __ID2D1Image_FWD_DEFINED__
typedef interface ID2D1Image ID2D1Image;
#endif
#ifndef __ID2D1Bitmap_FWD_DEFINED__
#define __ID2D1Bitmap_FWD_DEFINED__
typedef interface ID2D1Bitmap ID2D1Bitmap;
#endif
#ifndef __ID2D1GradientStopCollection_FWD_DEFINED__
#define __ID2D1GradientStopCollection_FWD_DEFINED__
typedef interface ID2D1GradientStopCollection ID2D1GradientStopCollection;
#endif
#ifndef __ID2D1Brush_FWD_DEFINED__
#define __ID2D1Brush_FWD_DEFINED__
typedef interface ID2D1Brush ID2D1Brush;
#endif
#ifndef __ID2D1BitmapBrush_FWD_DEFINED__
#define __ID2D1BitmapBrush_FWD_DEFINED__
typedef interface ID2D1BitmapBrush ID2D1BitmapBrush;
#endif
#ifndef __ID2D1SolidColorBrush_FWD_DEFINED__
#define __ID2D1SolidColorBrush_FWD_DEFINED__
typedef interface ID2D1SolidColorBrush ID2D1SolidColorBrush;
#endif
#ifndef __ID2D1LinearGradientBrush_FWD_DEFINED__
#define __ID2D1LinearGradientBrush_FWD_DEFINED__
typedef interface ID2D1LinearGradientBrush ID2D1LinearGradientBrush;
#endif
#ifndef __ID2D1RadialGradientBrush_FWD_DEFINED__
#define __ID2D1RadialGradientBrush_FWD_DEFINED__
typedef interface ID2D1RadialGradientBrush ID2D1RadialGradientBrush;
#endif
#ifndef __ID2D1StrokeStyle_FWD_DEFINED__
#define __ID2D1StrokeStyle_FWD_DEFINED__
typedef interface ID2D1StrokeStyle ID2D1StrokeStyle;
#endif
#ifndef __ID2D1Geometry_FWD_DEFINED__
#define __ID2D1Geometry_FWD_DEFINED__
typedef interface ID2D1Geometry ID2D1Geometry;
#endif
#ifndef __ID2D1RectangleGeometry_FWD_DEFINED__
#define __ID2D1RectangleGeometry_FWD_DEFINED__
typedef interface ID2D1RectangleGeometry ID2D1RectangleGeometry;
#endif
#ifndef __ID2D1RoundedRectangleGeometry_FWD_DEFINED__
#define __ID2D1RoundedRectangleGeometry_FWD_DEFINED__
typedef interface ID2D1RoundedRectangleGeometry ID2D1RoundedRectangleGeometry;
#endif
#ifndef __ID2D1EllipseGeometry_FWD_DEFINED__
#define __ID2D1EllipseGeometry_FWD_DEFINED__
typedef interface ID2D1EllipseGeometry ID2D1EllipseGeometry;
#endif
#ifndef __ID2D1GeometryGroup_FWD_DEFINED__
#define __ID2D1GeometryGroup_FWD_DEFINED__
typedef interface ID2D1GeometryGroup ID2D1GeometryGroup;
#endif
#ifndef __ID2D1TransformedGeometry_FWD_DEFINED__
#define __ID2D1TransformedGeometry_FWD_DEFINED__
typedef interface ID2D1TransformedGeometry ID2D1TransformedGeometry;
#endif
#ifndef __ID2D1SimplifiedGeometrySink_FWD_DEFINED__
#define __ID2D1SimplifiedGeometrySink_FWD_DEFINED__
typedef interface ID2D1SimplifiedGeometrySink ID2D1SimplifiedGeometrySink;
#endif
#ifndef __ID2D1GeometrySink_FWD_DEFINED__
#define __ID2D1GeometrySink_FWD_DEFINED__
typedef interface ID2D1GeometrySink ID2D1GeometrySink;
#endif
#ifndef __ID2D1TessellationSink_FWD_DEFINED__
#define __ID2D1TessellationSink_FWD_DEFINED__
typedef interface ID2D1TessellationSink ID2D1TessellationSink;
#endif
#ifndef __ID2D1PathGeometry_FWD_DEFINED__
#define __ID2D1PathGeometry_FWD_DEFINED__
typedef interface ID2D1PathGeometry ID2D1PathGeometry;
#endif
#ifndef __ID2D1Mesh_FWD_DEFINED__
#define __ID2D1Mesh_FWD_DEFINED__
typedef interface ID2D1Mesh ID2D1Mesh;
#endif
#ifndef __ID2D1Layer_FWD_DEFINED__
#define __ID2D1Layer_FWD_DEFINED__
typedef interface ID2D1Layer ID2D1Layer;
#endif
#ifndef __ID2D1DrawingStateBlock_FWD_DEFINED__
#define __ID2D1DrawingStateBlock_FWD_DEFINED__
typedef interface ID2D1DrawingStateBlock ID2D1DrawingStateBlock;
#endif
#ifndef __ID2D1RenderTarget_FWD_DEFINED__
#define __ID2D1RenderTarget_FWD_DEFINED__
typedef interface ID2D1RenderTarget ID2D1RenderTarget;
#endif
#ifndef __ID2D1BitmapRenderTarget_FWD_DEFINED__
#define __ID2D1BitmapRenderTarget_FWD_DEFINED__
typedef interface ID2D1BitmapRenderTarget ID2D1BitmapRenderTarget;
#endif
#ifndef __ID2D1HwndRenderTarget_FWD_DEFINED__
#define __ID2D1HwndRenderTarget_FWD_DEFINED__
typedef interface ID2D1HwndRenderTarget ID2D1HwndRenderTarget;
#endif
#ifndef __ID2D1GdiInteropRenderTarget_FWD_DEFINED__
#define __ID2D1GdiInteropRenderTarget_FWD_DEFINED__
typedef interface ID2D1GdiInteropRenderTarget ID2D1GdiInteropRenderTarget;
#endif
#ifndef __ID2D1DCRenderTarget_FWD_DEFINED__
#define __ID2D1DCRenderTarget_FWD_DEFINED__
typedef interface ID2D1DCRenderTarget ID2D1DCRenderTarget;
#endif
#ifndef __ID2D1Factory_FWD_DEFINED__
#define __ID2D1Factory_FWD_DEFINED__
typedef interface ID2D1Factory ID2D1Factory;
#endif

#ifdef __cplusplus
extern "C" {
#endif
DEFINE_GUID(IID_ID2D1Resource, 0x2cd90691, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1Image, 0x65019f75, 0x8da2, 0x497c, 0xb3, 0x2c, 0xdf, 0xa3, 0x4e, 0x48, 0xed, 0xe6);
DEFINE_GUID(IID_ID2D1Bitmap, 0xa2296057, 0xea42, 0x4099, 0x98, 0x3b, 0x53, 0x9f, 0xb6, 0x50, 0x54, 0x26);
DEFINE_GUID(IID_ID2D1GradientStopCollection, 0x2cd906a7, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1Brush, 0x2cd906a8, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1BitmapBrush, 0x2cd906aa, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1SolidColorBrush, 0x2cd906a9, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1LinearGradientBrush, 0x2cd906ab, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1RadialGradientBrush, 0x2cd906ac, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1StrokeStyle, 0x2cd9069d, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1Geometry, 0x2cd906a1, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1RectangleGeometry, 0x2cd906a2, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1RoundedRectangleGeometry, 0x2cd906a3, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1EllipseGeometry, 0x2cd906a4, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1GeometryGroup, 0x2cd906a6, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1TransformedGeometry, 0x2cd906bb, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1SimplifiedGeometrySink, 0x2cd9069e, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1GeometrySink, 0x2cd9069f, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1TessellationSink, 0x2cd906c1, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1PathGeometry, 0x2cd906a5, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1Mesh, 0x2cd906c2, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1Layer, 0x2cd9069b, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1DrawingStateBlock, 0x28506e39, 0xebf6, 0x46a1, 0xbb, 0x47, 0xfd, 0x85, 0x56, 0x5a, 0xb9, 0x57);
DEFINE_GUID(IID_ID2D1RenderTarget, 0x2cd90694, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1BitmapRenderTarget, 0x2cd90695, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1HwndRenderTarget, 0x2cd90698, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9);
DEFINE_GUID(IID_ID2D1GdiInteropRenderTarget, 0xe0db51c3, 0x6f77, 0x4bae, 0xb3, 0xd5, 0xe4, 0x75, 0x09, 0xb3, 0x58, 0x38);
DEFINE_GUID(IID_ID2D1DCRenderTarget, 0x1c51bc64, 0xde61, 0x46fd, 0x98, 0x99, 0x63, 0xa5, 0xd8, 0xf0, 0x39, 0x50);
DEFINE_GUID(IID_ID2D1Factory, 0x06152247, 0x6f50, 0x465a, 0x92, 0x45, 0x11, 0x8b, 0xfd, 0x3b, 0x60, 0x07);
#ifdef __cplusplus
}
#endif

/* ID2D1Resource */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Resource : public IUnknown {
  virtual void STDMETHODCALLTYPE GetFactory(ID2D1Factory **factory) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Resource, 0x2cd90691, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1ResourceVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Resource *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Resource *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Resource *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1Resource *This, ID2D1Factory **factory);
} ID2D1ResourceVtbl;
interface ID2D1Resource {
  const ID2D1ResourceVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Resource_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Resource_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Resource_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Resource_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#endif
#endif

/* ID2D1Image */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Image : public ID2D1Resource {
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Image, 0x65019f75, 0x8da2, 0x497c, 0xb3, 0x2c, 0xdf, 0xa3, 0x4e, 0x48, 0xed, 0xe6)
#endif
#else
typedef struct ID2D1ImageVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Image *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Image *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Image *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1Image *This, ID2D1Factory **factory);
  /* ID2D1Image */
} ID2D1ImageVtbl;
interface ID2D1Image {
  const ID2D1ImageVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Image_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Image_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Image_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Image_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#endif
#endif

/* ID2D1Bitmap */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Bitmap : public ID2D1Image {
  virtual D2D1_SIZE_F *STDMETHODCALLTYPE GetSize(D2D1_SIZE_F *__ret) = 0;
  D2D1_SIZE_F STDMETHODCALLTYPE GetSize() {
    D2D1_SIZE_F __ret;
    return *GetSize(&__ret);
  }
  virtual D2D1_SIZE_U *STDMETHODCALLTYPE GetPixelSize(D2D1_SIZE_U *__ret) = 0;
  D2D1_SIZE_U STDMETHODCALLTYPE GetPixelSize() {
    D2D1_SIZE_U __ret;
    return *GetPixelSize(&__ret);
  }
  virtual D2D1_PIXEL_FORMAT *STDMETHODCALLTYPE GetPixelFormat(D2D1_PIXEL_FORMAT *__ret) = 0;
  D2D1_PIXEL_FORMAT STDMETHODCALLTYPE GetPixelFormat() {
    D2D1_PIXEL_FORMAT __ret;
    return *GetPixelFormat(&__ret);
  }
  virtual void STDMETHODCALLTYPE GetDpi(FLOAT *dpiX, FLOAT *dpiY) = 0;
  virtual HRESULT STDMETHODCALLTYPE CopyFromBitmap(const D2D1_POINT_2U *destPoint, ID2D1Bitmap *bitmap, const D2D1_RECT_U *srcRect) = 0;
  virtual HRESULT STDMETHODCALLTYPE CopyFromRenderTarget(const D2D1_POINT_2U *destPoint, ID2D1RenderTarget *renderTarget, const D2D1_RECT_U *srcRect) = 0;
  virtual HRESULT STDMETHODCALLTYPE CopyFromMemory(const D2D1_RECT_U *dstRect, const void *srcData, UINT32 pitch) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Bitmap, 0xa2296057, 0xea42, 0x4099, 0x98, 0x3b, 0x53, 0x9f, 0xb6, 0x50, 0x54, 0x26)
#endif
#else
typedef struct ID2D1BitmapVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Bitmap *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Bitmap *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Bitmap *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1Bitmap *This, ID2D1Factory **factory);
  /* ID2D1Image */
  /* ID2D1Bitmap */
  D2D1_SIZE_F *(STDMETHODCALLTYPE *GetSize)(ID2D1Bitmap *This, D2D1_SIZE_F *__ret);
  D2D1_SIZE_U *(STDMETHODCALLTYPE *GetPixelSize)(ID2D1Bitmap *This, D2D1_SIZE_U *__ret);
  D2D1_PIXEL_FORMAT *(STDMETHODCALLTYPE *GetPixelFormat)(ID2D1Bitmap *This, D2D1_PIXEL_FORMAT *__ret);
  void (STDMETHODCALLTYPE *GetDpi)(ID2D1Bitmap *This, FLOAT *dpiX, FLOAT *dpiY);
  HRESULT (STDMETHODCALLTYPE *CopyFromBitmap)(ID2D1Bitmap *This, const D2D1_POINT_2U *destPoint, ID2D1Bitmap *bitmap, const D2D1_RECT_U *srcRect);
  HRESULT (STDMETHODCALLTYPE *CopyFromRenderTarget)(ID2D1Bitmap *This, const D2D1_POINT_2U *destPoint, ID2D1RenderTarget *renderTarget, const D2D1_RECT_U *srcRect);
  HRESULT (STDMETHODCALLTYPE *CopyFromMemory)(ID2D1Bitmap *This, const D2D1_RECT_U *dstRect, const void *srcData, UINT32 pitch);
} ID2D1BitmapVtbl;
interface ID2D1Bitmap {
  const ID2D1BitmapVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Bitmap_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Bitmap_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Bitmap_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Bitmap_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
static inline D2D1_SIZE_F ID2D1Bitmap_GetSize(ID2D1Bitmap *This) {
  D2D1_SIZE_F __ret;
  return *This->lpVtbl->GetSize(This, &__ret);
}
static inline D2D1_SIZE_U ID2D1Bitmap_GetPixelSize(ID2D1Bitmap *This) {
  D2D1_SIZE_U __ret;
  return *This->lpVtbl->GetPixelSize(This, &__ret);
}
static inline D2D1_PIXEL_FORMAT ID2D1Bitmap_GetPixelFormat(ID2D1Bitmap *This) {
  D2D1_PIXEL_FORMAT __ret;
  return *This->lpVtbl->GetPixelFormat(This, &__ret);
}
#define ID2D1Bitmap_GetDpi(This, dpiX, dpiY) (This)->lpVtbl->GetDpi(This, dpiX, dpiY)
#define ID2D1Bitmap_CopyFromBitmap(This, destPoint, bitmap, srcRect) (This)->lpVtbl->CopyFromBitmap(This, destPoint, bitmap, srcRect)
#define ID2D1Bitmap_CopyFromRenderTarget(This, destPoint, renderTarget, srcRect) (This)->lpVtbl->CopyFromRenderTarget(This, destPoint, renderTarget, srcRect)
#define ID2D1Bitmap_CopyFromMemory(This, dstRect, srcData, pitch) (This)->lpVtbl->CopyFromMemory(This, dstRect, srcData, pitch)
#endif
#endif

/* ID2D1GradientStopCollection */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1GradientStopCollection : public ID2D1Resource {
  virtual UINT32 STDMETHODCALLTYPE GetGradientStopCount() = 0;
  virtual void STDMETHODCALLTYPE GetGradientStops(D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount) = 0;
  virtual D2D1_GAMMA STDMETHODCALLTYPE GetColorInterpolationGamma() = 0;
  virtual D2D1_EXTEND_MODE STDMETHODCALLTYPE GetExtendMode() = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1GradientStopCollection, 0x2cd906a7, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1GradientStopCollectionVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1GradientStopCollection *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1GradientStopCollection *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1GradientStopCollection *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1GradientStopCollection *This, ID2D1Factory **factory);
  /* ID2D1GradientStopCollection */
  UINT32 (STDMETHODCALLTYPE *GetGradientStopCount)(ID2D1GradientStopCollection *This);
  void (STDMETHODCALLTYPE *GetGradientStops)(ID2D1GradientStopCollection *This, D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount);
  D2D1_GAMMA (STDMETHODCALLTYPE *GetColorInterpolationGamma)(ID2D1GradientStopCollection *This);
  D2D1_EXTEND_MODE (STDMETHODCALLTYPE *GetExtendMode)(ID2D1GradientStopCollection *This);
} ID2D1GradientStopCollectionVtbl;
interface ID2D1GradientStopCollection {
  const ID2D1GradientStopCollectionVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1GradientStopCollection_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1GradientStopCollection_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1GradientStopCollection_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1GradientStopCollection_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1GradientStopCollection_GetGradientStopCount(This) (This)->lpVtbl->GetGradientStopCount(This)
#define ID2D1GradientStopCollection_GetGradientStops(This, gradientStops, gradientStopsCount) (This)->lpVtbl->GetGradientStops(This, gradientStops, gradientStopsCount)
#define ID2D1GradientStopCollection_GetColorInterpolationGamma(This) (This)->lpVtbl->GetColorInterpolationGamma(This)
#define ID2D1GradientStopCollection_GetExtendMode(This) (This)->lpVtbl->GetExtendMode(This)
#endif
#endif

/* ID2D1Brush */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Brush : public ID2D1Resource {
  virtual void STDMETHODCALLTYPE SetOpacity(FLOAT opacity) = 0;
  virtual void STDMETHODCALLTYPE SetTransform(const D2D1_MATRIX_3X2_F *transform) = 0;
  virtual FLOAT STDMETHODCALLTYPE GetOpacity() = 0;
  virtual void STDMETHODCALLTYPE GetTransform(D2D1_MATRIX_3X2_F *transform) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Brush, 0x2cd906a8, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1BrushVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Brush *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Brush *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Brush *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1Brush *This, ID2D1Factory **factory);
  /* ID2D1Brush */
  void (STDMETHODCALLTYPE *SetOpacity)(ID2D1Brush *This, FLOAT opacity);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1Brush *This, const D2D1_MATRIX_3X2_F *transform);
  FLOAT (STDMETHODCALLTYPE *GetOpacity)(ID2D1Brush *This);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1Brush *This, D2D1_MATRIX_3X2_F *transform);
} ID2D1BrushVtbl;
interface ID2D1Brush {
  const ID2D1BrushVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Brush_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Brush_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Brush_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Brush_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1Brush_SetOpacity(This, opacity) (This)->lpVtbl->SetOpacity(This, opacity)
#define ID2D1Brush_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1Brush_GetOpacity(This) (This)->lpVtbl->GetOpacity(This)
#define ID2D1Brush_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#endif
#endif

/* ID2D1BitmapBrush */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1BitmapBrush : public ID2D1Brush {
  virtual void STDMETHODCALLTYPE SetExtendModeX(D2D1_EXTEND_MODE extendModeX) = 0;
  virtual void STDMETHODCALLTYPE SetExtendModeY(D2D1_EXTEND_MODE extendModeY) = 0;
  virtual void STDMETHODCALLTYPE SetInterpolationMode(D2D1_BITMAP_INTERPOLATION_MODE interpolationMode) = 0;
  virtual void STDMETHODCALLTYPE SetBitmap(ID2D1Bitmap *bitmap) = 0;
  virtual D2D1_EXTEND_MODE STDMETHODCALLTYPE GetExtendModeX() = 0;
  virtual D2D1_EXTEND_MODE STDMETHODCALLTYPE GetExtendModeY() = 0;
  virtual D2D1_BITMAP_INTERPOLATION_MODE STDMETHODCALLTYPE GetInterpolationMode() = 0;
  virtual void STDMETHODCALLTYPE GetBitmap(ID2D1Bitmap **bitmap) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1BitmapBrush, 0x2cd906aa, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1BitmapBrushVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1BitmapBrush *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1BitmapBrush *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1BitmapBrush *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1BitmapBrush *This, ID2D1Factory **factory);
  /* ID2D1Brush */
  void (STDMETHODCALLTYPE *SetOpacity)(ID2D1BitmapBrush *This, FLOAT opacity);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1BitmapBrush *This, const D2D1_MATRIX_3X2_F *transform);
  FLOAT (STDMETHODCALLTYPE *GetOpacity)(ID2D1BitmapBrush *This);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1BitmapBrush *This, D2D1_MATRIX_3X2_F *transform);
  /* ID2D1BitmapBrush */
  void (STDMETHODCALLTYPE *SetExtendModeX)(ID2D1BitmapBrush *This, D2D1_EXTEND_MODE extendModeX);
  void (STDMETHODCALLTYPE *SetExtendModeY)(ID2D1BitmapBrush *This, D2D1_EXTEND_MODE extendModeY);
  void (STDMETHODCALLTYPE *SetInterpolationMode)(ID2D1BitmapBrush *This, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode);
  void (STDMETHODCALLTYPE *SetBitmap)(ID2D1BitmapBrush *This, ID2D1Bitmap *bitmap);
  D2D1_EXTEND_MODE (STDMETHODCALLTYPE *GetExtendModeX)(ID2D1BitmapBrush *This);
  D2D1_EXTEND_MODE (STDMETHODCALLTYPE *GetExtendModeY)(ID2D1BitmapBrush *This);
  D2D1_BITMAP_INTERPOLATION_MODE (STDMETHODCALLTYPE *GetInterpolationMode)(ID2D1BitmapBrush *This);
  void (STDMETHODCALLTYPE *GetBitmap)(ID2D1BitmapBrush *This, ID2D1Bitmap **bitmap);
} ID2D1BitmapBrushVtbl;
interface ID2D1BitmapBrush {
  const ID2D1BitmapBrushVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1BitmapBrush_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1BitmapBrush_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1BitmapBrush_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1BitmapBrush_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1BitmapBrush_SetOpacity(This, opacity) (This)->lpVtbl->SetOpacity(This, opacity)
#define ID2D1BitmapBrush_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1BitmapBrush_GetOpacity(This) (This)->lpVtbl->GetOpacity(This)
#define ID2D1BitmapBrush_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1BitmapBrush_SetExtendModeX(This, extendModeX) (This)->lpVtbl->SetExtendModeX(This, extendModeX)
#define ID2D1BitmapBrush_SetExtendModeY(This, extendModeY) (This)->lpVtbl->SetExtendModeY(This, extendModeY)
#define ID2D1BitmapBrush_SetInterpolationMode(This, interpolationMode) (This)->lpVtbl->SetInterpolationMode(This, interpolationMode)
#define ID2D1BitmapBrush_SetBitmap(This, bitmap) (This)->lpVtbl->SetBitmap(This, bitmap)
#define ID2D1BitmapBrush_GetExtendModeX(This) (This)->lpVtbl->GetExtendModeX(This)
#define ID2D1BitmapBrush_GetExtendModeY(This) (This)->lpVtbl->GetExtendModeY(This)
#define ID2D1BitmapBrush_GetInterpolationMode(This) (This)->lpVtbl->GetInterpolationMode(This)
#define ID2D1BitmapBrush_GetBitmap(This, bitmap) (This)->lpVtbl->GetBitmap(This, bitmap)
#endif
#endif

/* ID2D1SolidColorBrush */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1SolidColorBrush : public ID2D1Brush {
  virtual void STDMETHODCALLTYPE SetColor(const D2D1_COLOR_F *color) = 0;
  virtual D2D1_COLOR_F *STDMETHODCALLTYPE GetColor(D2D1_COLOR_F *__ret) = 0;
  D2D1_COLOR_F STDMETHODCALLTYPE GetColor() {
    D2D1_COLOR_F __ret;
    return *GetColor(&__ret);
  }
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1SolidColorBrush, 0x2cd906a9, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1SolidColorBrushVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1SolidColorBrush *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1SolidColorBrush *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1SolidColorBrush *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1SolidColorBrush *This, ID2D1Factory **factory);
  /* ID2D1Brush */
  void (STDMETHODCALLTYPE *SetOpacity)(ID2D1SolidColorBrush *This, FLOAT opacity);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1SolidColorBrush *This, const D2D1_MATRIX_3X2_F *transform);
  FLOAT (STDMETHODCALLTYPE *GetOpacity)(ID2D1SolidColorBrush *This);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1SolidColorBrush *This, D2D1_MATRIX_3X2_F *transform);
  /* ID2D1SolidColorBrush */
  void (STDMETHODCALLTYPE *SetColor)(ID2D1SolidColorBrush *This, const D2D1_COLOR_F *color);
  D2D1_COLOR_F *(STDMETHODCALLTYPE *GetColor)(ID2D1SolidColorBrush *This, D2D1_COLOR_F *__ret);
} ID2D1SolidColorBrushVtbl;
interface ID2D1SolidColorBrush {
  const ID2D1SolidColorBrushVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1SolidColorBrush_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1SolidColorBrush_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1SolidColorBrush_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1SolidColorBrush_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1SolidColorBrush_SetOpacity(This, opacity) (This)->lpVtbl->SetOpacity(This, opacity)
#define ID2D1SolidColorBrush_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1SolidColorBrush_GetOpacity(This) (This)->lpVtbl->GetOpacity(This)
#define ID2D1SolidColorBrush_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1SolidColorBrush_SetColor(This, color) (This)->lpVtbl->SetColor(This, color)
static inline D2D1_COLOR_F ID2D1SolidColorBrush_GetColor(ID2D1SolidColorBrush *This) {
  D2D1_COLOR_F __ret;
  return *This->lpVtbl->GetColor(This, &__ret);
}
#endif
#endif

/* ID2D1LinearGradientBrush */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1LinearGradientBrush : public ID2D1Brush {
  virtual void STDMETHODCALLTYPE SetStartPoint(D2D1_POINT_2F startPoint) = 0;
  virtual void STDMETHODCALLTYPE SetEndPoint(D2D1_POINT_2F endPoint) = 0;
  virtual D2D1_POINT_2F *STDMETHODCALLTYPE GetStartPoint(D2D1_POINT_2F *__ret) = 0;
  D2D1_POINT_2F STDMETHODCALLTYPE GetStartPoint() {
    D2D1_POINT_2F __ret;
    return *GetStartPoint(&__ret);
  }
  virtual D2D1_POINT_2F *STDMETHODCALLTYPE GetEndPoint(D2D1_POINT_2F *__ret) = 0;
  D2D1_POINT_2F STDMETHODCALLTYPE GetEndPoint() {
    D2D1_POINT_2F __ret;
    return *GetEndPoint(&__ret);
  }
  virtual void STDMETHODCALLTYPE GetGradientStopCollection(ID2D1GradientStopCollection **gradientStopCollection) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1LinearGradientBrush, 0x2cd906ab, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1LinearGradientBrushVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1LinearGradientBrush *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1LinearGradientBrush *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1LinearGradientBrush *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1LinearGradientBrush *This, ID2D1Factory **factory);
  /* ID2D1Brush */
  void (STDMETHODCALLTYPE *SetOpacity)(ID2D1LinearGradientBrush *This, FLOAT opacity);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1LinearGradientBrush *This, const D2D1_MATRIX_3X2_F *transform);
  FLOAT (STDMETHODCALLTYPE *GetOpacity)(ID2D1LinearGradientBrush *This);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1LinearGradientBrush *This, D2D1_MATRIX_3X2_F *transform);
  /* ID2D1LinearGradientBrush */
  void (STDMETHODCALLTYPE *SetStartPoint)(ID2D1LinearGradientBrush *This, D2D1_POINT_2F startPoint);
  void (STDMETHODCALLTYPE *SetEndPoint)(ID2D1LinearGradientBrush *This, D2D1_POINT_2F endPoint);
  D2D1_POINT_2F *(STDMETHODCALLTYPE *GetStartPoint)(ID2D1LinearGradientBrush *This, D2D1_POINT_2F *__ret);
  D2D1_POINT_2F *(STDMETHODCALLTYPE *GetEndPoint)(ID2D1LinearGradientBrush *This, D2D1_POINT_2F *__ret);
  void (STDMETHODCALLTYPE *GetGradientStopCollection)(ID2D1LinearGradientBrush *This, ID2D1GradientStopCollection **gradientStopCollection);
} ID2D1LinearGradientBrushVtbl;
interface ID2D1LinearGradientBrush {
  const ID2D1LinearGradientBrushVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1LinearGradientBrush_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1LinearGradientBrush_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1LinearGradientBrush_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1LinearGradientBrush_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1LinearGradientBrush_SetOpacity(This, opacity) (This)->lpVtbl->SetOpacity(This, opacity)
#define ID2D1LinearGradientBrush_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1LinearGradientBrush_GetOpacity(This) (This)->lpVtbl->GetOpacity(This)
#define ID2D1LinearGradientBrush_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1LinearGradientBrush_SetStartPoint(This, startPoint) (This)->lpVtbl->SetStartPoint(This, startPoint)
#define ID2D1LinearGradientBrush_SetEndPoint(This, endPoint) (This)->lpVtbl->SetEndPoint(This, endPoint)
static inline D2D1_POINT_2F ID2D1LinearGradientBrush_GetStartPoint(ID2D1LinearGradientBrush *This) {
  D2D1_POINT_2F __ret;
  return *This->lpVtbl->GetStartPoint(This, &__ret);
}
static inline D2D1_POINT_2F ID2D1LinearGradientBrush_GetEndPoint(ID2D1LinearGradientBrush *This) {
  D2D1_POINT_2F __ret;
  return *This->lpVtbl->GetEndPoint(This, &__ret);
}
#define ID2D1LinearGradientBrush_GetGradientStopCollection(This, gradientStopCollection) (This)->lpVtbl->GetGradientStopCollection(This, gradientStopCollection)
#endif
#endif

/* ID2D1RadialGradientBrush */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1RadialGradientBrush : public ID2D1Brush {
  virtual void STDMETHODCALLTYPE SetCenter(D2D1_POINT_2F center) = 0;
  virtual void STDMETHODCALLTYPE SetGradientOriginOffset(D2D1_POINT_2F gradientOriginOffset) = 0;
  virtual void STDMETHODCALLTYPE SetRadiusX(FLOAT radiusX) = 0;
  virtual void STDMETHODCALLTYPE SetRadiusY(FLOAT radiusY) = 0;
  virtual D2D1_POINT_2F *STDMETHODCALLTYPE GetCenter(D2D1_POINT_2F *__ret) = 0;
  D2D1_POINT_2F STDMETHODCALLTYPE GetCenter() {
    D2D1_POINT_2F __ret;
    return *GetCenter(&__ret);
  }
  virtual D2D1_POINT_2F *STDMETHODCALLTYPE GetGradientOriginOffset(D2D1_POINT_2F *__ret) = 0;
  D2D1_POINT_2F STDMETHODCALLTYPE GetGradientOriginOffset() {
    D2D1_POINT_2F __ret;
    return *GetGradientOriginOffset(&__ret);
  }
  virtual FLOAT STDMETHODCALLTYPE GetRadiusX() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetRadiusY() = 0;
  virtual void STDMETHODCALLTYPE GetGradientStopCollection(ID2D1GradientStopCollection **gradientStopCollection) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1RadialGradientBrush, 0x2cd906ac, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1RadialGradientBrushVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1RadialGradientBrush *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1RadialGradientBrush *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1RadialGradientBrush *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1RadialGradientBrush *This, ID2D1Factory **factory);
  /* ID2D1Brush */
  void (STDMETHODCALLTYPE *SetOpacity)(ID2D1RadialGradientBrush *This, FLOAT opacity);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1RadialGradientBrush *This, const D2D1_MATRIX_3X2_F *transform);
  FLOAT (STDMETHODCALLTYPE *GetOpacity)(ID2D1RadialGradientBrush *This);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1RadialGradientBrush *This, D2D1_MATRIX_3X2_F *transform);
  /* ID2D1RadialGradientBrush */
  void (STDMETHODCALLTYPE *SetCenter)(ID2D1RadialGradientBrush *This, D2D1_POINT_2F center);
  void (STDMETHODCALLTYPE *SetGradientOriginOffset)(ID2D1RadialGradientBrush *This, D2D1_POINT_2F gradientOriginOffset);
  void (STDMETHODCALLTYPE *SetRadiusX)(ID2D1RadialGradientBrush *This, FLOAT radiusX);
  void (STDMETHODCALLTYPE *SetRadiusY)(ID2D1RadialGradientBrush *This, FLOAT radiusY);
  D2D1_POINT_2F *(STDMETHODCALLTYPE *GetCenter)(ID2D1RadialGradientBrush *This, D2D1_POINT_2F *__ret);
  D2D1_POINT_2F *(STDMETHODCALLTYPE *GetGradientOriginOffset)(ID2D1RadialGradientBrush *This, D2D1_POINT_2F *__ret);
  FLOAT (STDMETHODCALLTYPE *GetRadiusX)(ID2D1RadialGradientBrush *This);
  FLOAT (STDMETHODCALLTYPE *GetRadiusY)(ID2D1RadialGradientBrush *This);
  void (STDMETHODCALLTYPE *GetGradientStopCollection)(ID2D1RadialGradientBrush *This, ID2D1GradientStopCollection **gradientStopCollection);
} ID2D1RadialGradientBrushVtbl;
interface ID2D1RadialGradientBrush {
  const ID2D1RadialGradientBrushVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1RadialGradientBrush_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1RadialGradientBrush_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1RadialGradientBrush_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1RadialGradientBrush_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1RadialGradientBrush_SetOpacity(This, opacity) (This)->lpVtbl->SetOpacity(This, opacity)
#define ID2D1RadialGradientBrush_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1RadialGradientBrush_GetOpacity(This) (This)->lpVtbl->GetOpacity(This)
#define ID2D1RadialGradientBrush_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1RadialGradientBrush_SetCenter(This, center) (This)->lpVtbl->SetCenter(This, center)
#define ID2D1RadialGradientBrush_SetGradientOriginOffset(This, gradientOriginOffset) (This)->lpVtbl->SetGradientOriginOffset(This, gradientOriginOffset)
#define ID2D1RadialGradientBrush_SetRadiusX(This, radiusX) (This)->lpVtbl->SetRadiusX(This, radiusX)
#define ID2D1RadialGradientBrush_SetRadiusY(This, radiusY) (This)->lpVtbl->SetRadiusY(This, radiusY)
static inline D2D1_POINT_2F ID2D1RadialGradientBrush_GetCenter(ID2D1RadialGradientBrush *This) {
  D2D1_POINT_2F __ret;
  return *This->lpVtbl->GetCenter(This, &__ret);
}
static inline D2D1_POINT_2F ID2D1RadialGradientBrush_GetGradientOriginOffset(ID2D1RadialGradientBrush *This) {
  D2D1_POINT_2F __ret;
  return *This->lpVtbl->GetGradientOriginOffset(This, &__ret);
}
#define ID2D1RadialGradientBrush_GetRadiusX(This) (This)->lpVtbl->GetRadiusX(This)
#define ID2D1RadialGradientBrush_GetRadiusY(This) (This)->lpVtbl->GetRadiusY(This)
#define ID2D1RadialGradientBrush_GetGradientStopCollection(This, gradientStopCollection) (This)->lpVtbl->GetGradientStopCollection(This, gradientStopCollection)
#endif
#endif

/* ID2D1StrokeStyle */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1StrokeStyle : public ID2D1Resource {
  virtual D2D1_CAP_STYLE STDMETHODCALLTYPE GetStartCap() = 0;
  virtual D2D1_CAP_STYLE STDMETHODCALLTYPE GetEndCap() = 0;
  virtual D2D1_CAP_STYLE STDMETHODCALLTYPE GetDashCap() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetMiterLimit() = 0;
  virtual D2D1_LINE_JOIN STDMETHODCALLTYPE GetLineJoin() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetDashOffset() = 0;
  virtual D2D1_DASH_STYLE STDMETHODCALLTYPE GetDashStyle() = 0;
  virtual UINT32 STDMETHODCALLTYPE GetDashesCount() = 0;
  virtual void STDMETHODCALLTYPE GetDashes(FLOAT *dashes, UINT32 dashesCount) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1StrokeStyle, 0x2cd9069d, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1StrokeStyleVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1StrokeStyle *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1StrokeStyle *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1StrokeStyle *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1StrokeStyle *This, ID2D1Factory **factory);
  /* ID2D1StrokeStyle */
  D2D1_CAP_STYLE (STDMETHODCALLTYPE *GetStartCap)(ID2D1StrokeStyle *This);
  D2D1_CAP_STYLE (STDMETHODCALLTYPE *GetEndCap)(ID2D1StrokeStyle *This);
  D2D1_CAP_STYLE (STDMETHODCALLTYPE *GetDashCap)(ID2D1StrokeStyle *This);
  FLOAT (STDMETHODCALLTYPE *GetMiterLimit)(ID2D1StrokeStyle *This);
  D2D1_LINE_JOIN (STDMETHODCALLTYPE *GetLineJoin)(ID2D1StrokeStyle *This);
  FLOAT (STDMETHODCALLTYPE *GetDashOffset)(ID2D1StrokeStyle *This);
  D2D1_DASH_STYLE (STDMETHODCALLTYPE *GetDashStyle)(ID2D1StrokeStyle *This);
  UINT32 (STDMETHODCALLTYPE *GetDashesCount)(ID2D1StrokeStyle *This);
  void (STDMETHODCALLTYPE *GetDashes)(ID2D1StrokeStyle *This, FLOAT *dashes, UINT32 dashesCount);
} ID2D1StrokeStyleVtbl;
interface ID2D1StrokeStyle {
  const ID2D1StrokeStyleVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1StrokeStyle_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1StrokeStyle_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1StrokeStyle_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1StrokeStyle_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1StrokeStyle_GetStartCap(This) (This)->lpVtbl->GetStartCap(This)
#define ID2D1StrokeStyle_GetEndCap(This) (This)->lpVtbl->GetEndCap(This)
#define ID2D1StrokeStyle_GetDashCap(This) (This)->lpVtbl->GetDashCap(This)
#define ID2D1StrokeStyle_GetMiterLimit(This) (This)->lpVtbl->GetMiterLimit(This)
#define ID2D1StrokeStyle_GetLineJoin(This) (This)->lpVtbl->GetLineJoin(This)
#define ID2D1StrokeStyle_GetDashOffset(This) (This)->lpVtbl->GetDashOffset(This)
#define ID2D1StrokeStyle_GetDashStyle(This) (This)->lpVtbl->GetDashStyle(This)
#define ID2D1StrokeStyle_GetDashesCount(This) (This)->lpVtbl->GetDashesCount(This)
#define ID2D1StrokeStyle_GetDashes(This, dashes, dashesCount) (This)->lpVtbl->GetDashes(This, dashes, dashesCount)
#endif
#endif

/* ID2D1Geometry */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Geometry : public ID2D1Resource {
  virtual HRESULT STDMETHODCALLTYPE GetBounds(const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetWidenedBounds(FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds) = 0;
  virtual HRESULT STDMETHODCALLTYPE StrokeContainsPoint(D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) = 0;
  virtual HRESULT STDMETHODCALLTYPE FillContainsPoint(D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) = 0;
  virtual HRESULT STDMETHODCALLTYPE CompareWithGeometry(ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation) = 0;
  virtual HRESULT STDMETHODCALLTYPE Simplify(D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) = 0;
  virtual HRESULT STDMETHODCALLTYPE Tessellate(const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink) = 0;
  virtual HRESULT STDMETHODCALLTYPE CombineWithGeometry(ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) = 0;
  virtual HRESULT STDMETHODCALLTYPE Outline(const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) = 0;
  virtual HRESULT STDMETHODCALLTYPE ComputeArea(const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area) = 0;
  virtual HRESULT STDMETHODCALLTYPE ComputeLength(const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length) = 0;
  virtual HRESULT STDMETHODCALLTYPE ComputePointAtLength(FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector) = 0;
  virtual HRESULT STDMETHODCALLTYPE Widen(FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Geometry, 0x2cd906a1, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1GeometryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Geometry *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Geometry *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Geometry *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1Geometry *This, ID2D1Factory **factory);
  /* ID2D1Geometry */
  HRESULT (STDMETHODCALLTYPE *GetBounds)(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *GetWidenedBounds)(ID2D1Geometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *StrokeContainsPoint)(ID2D1Geometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *FillContainsPoint)(ID2D1Geometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *CompareWithGeometry)(ID2D1Geometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation);
  HRESULT (STDMETHODCALLTYPE *Simplify)(ID2D1Geometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Tessellate)(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink);
  HRESULT (STDMETHODCALLTYPE *CombineWithGeometry)(ID2D1Geometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Outline)(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *ComputeArea)(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area);
  HRESULT (STDMETHODCALLTYPE *ComputeLength)(ID2D1Geometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length);
  HRESULT (STDMETHODCALLTYPE *ComputePointAtLength)(ID2D1Geometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector);
  HRESULT (STDMETHODCALLTYPE *Widen)(ID2D1Geometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
} ID2D1GeometryVtbl;
interface ID2D1Geometry {
  const ID2D1GeometryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Geometry_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Geometry_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Geometry_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Geometry_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1Geometry_GetBounds(This, worldTransform, bounds) (This)->lpVtbl->GetBounds(This, worldTransform, bounds)
#define ID2D1Geometry_GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds) (This)->lpVtbl->GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds)
#define ID2D1Geometry_StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains)
#define ID2D1Geometry_FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains)
#define ID2D1Geometry_CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation) (This)->lpVtbl->CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation)
#define ID2D1Geometry_Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1Geometry_Tessellate(This, worldTransform, flatteningTolerance, tessellationSink) (This)->lpVtbl->Tessellate(This, worldTransform, flatteningTolerance, tessellationSink)
#define ID2D1Geometry_CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink)
#define ID2D1Geometry_Outline(This, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Outline(This, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1Geometry_ComputeArea(This, worldTransform, flatteningTolerance, area) (This)->lpVtbl->ComputeArea(This, worldTransform, flatteningTolerance, area)
#define ID2D1Geometry_ComputeLength(This, worldTransform, flatteningTolerance, length) (This)->lpVtbl->ComputeLength(This, worldTransform, flatteningTolerance, length)
#define ID2D1Geometry_ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector) (This)->lpVtbl->ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector)
#define ID2D1Geometry_Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink)
#endif
#endif

/* ID2D1RectangleGeometry */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1RectangleGeometry : public ID2D1Geometry {
  virtual void STDMETHODCALLTYPE GetRect(D2D1_RECT_F *rect) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1RectangleGeometry, 0x2cd906a2, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1RectangleGeometryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1RectangleGeometry *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1RectangleGeometry *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1RectangleGeometry *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1RectangleGeometry *This, ID2D1Factory **factory);
  /* ID2D1Geometry */
  HRESULT (STDMETHODCALLTYPE *GetBounds)(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *GetWidenedBounds)(ID2D1RectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *StrokeContainsPoint)(ID2D1RectangleGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *FillContainsPoint)(ID2D1RectangleGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *CompareWithGeometry)(ID2D1RectangleGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation);
  HRESULT (STDMETHODCALLTYPE *Simplify)(ID2D1RectangleGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Tessellate)(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink);
  HRESULT (STDMETHODCALLTYPE *CombineWithGeometry)(ID2D1RectangleGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Outline)(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *ComputeArea)(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area);
  HRESULT (STDMETHODCALLTYPE *ComputeLength)(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length);
  HRESULT (STDMETHODCALLTYPE *ComputePointAtLength)(ID2D1RectangleGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector);
  HRESULT (STDMETHODCALLTYPE *Widen)(ID2D1RectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  /* ID2D1RectangleGeometry */
  void (STDMETHODCALLTYPE *GetRect)(ID2D1RectangleGeometry *This, D2D1_RECT_F *rect);
} ID2D1RectangleGeometryVtbl;
interface ID2D1RectangleGeometry {
  const ID2D1RectangleGeometryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1RectangleGeometry_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1RectangleGeometry_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1RectangleGeometry_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1RectangleGeometry_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1RectangleGeometry_GetBounds(This, worldTransform, bounds) (This)->lpVtbl->GetBounds(This, worldTransform, bounds)
#define ID2D1RectangleGeometry_GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds) (This)->lpVtbl->GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds)
#define ID2D1RectangleGeometry_StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains)
#define ID2D1RectangleGeometry_FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains)
#define ID2D1RectangleGeometry_CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation) (This)->lpVtbl->CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation)
#define ID2D1RectangleGeometry_Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1RectangleGeometry_Tessellate(This, worldTransform, flatteningTolerance, tessellationSink) (This)->lpVtbl->Tessellate(This, worldTransform, flatteningTolerance, tessellationSink)
#define ID2D1RectangleGeometry_CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink)
#define ID2D1RectangleGeometry_Outline(This, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Outline(This, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1RectangleGeometry_ComputeArea(This, worldTransform, flatteningTolerance, area) (This)->lpVtbl->ComputeArea(This, worldTransform, flatteningTolerance, area)
#define ID2D1RectangleGeometry_ComputeLength(This, worldTransform, flatteningTolerance, length) (This)->lpVtbl->ComputeLength(This, worldTransform, flatteningTolerance, length)
#define ID2D1RectangleGeometry_ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector) (This)->lpVtbl->ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector)
#define ID2D1RectangleGeometry_Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1RectangleGeometry_GetRect(This, rect) (This)->lpVtbl->GetRect(This, rect)
#endif
#endif

/* ID2D1RoundedRectangleGeometry */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1RoundedRectangleGeometry : public ID2D1Geometry {
  virtual void STDMETHODCALLTYPE GetRoundedRect(D2D1_ROUNDED_RECT *roundedRect) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1RoundedRectangleGeometry, 0x2cd906a3, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1RoundedRectangleGeometryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1RoundedRectangleGeometry *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1RoundedRectangleGeometry *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1RoundedRectangleGeometry *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1RoundedRectangleGeometry *This, ID2D1Factory **factory);
  /* ID2D1Geometry */
  HRESULT (STDMETHODCALLTYPE *GetBounds)(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *GetWidenedBounds)(ID2D1RoundedRectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *StrokeContainsPoint)(ID2D1RoundedRectangleGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *FillContainsPoint)(ID2D1RoundedRectangleGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *CompareWithGeometry)(ID2D1RoundedRectangleGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation);
  HRESULT (STDMETHODCALLTYPE *Simplify)(ID2D1RoundedRectangleGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Tessellate)(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink);
  HRESULT (STDMETHODCALLTYPE *CombineWithGeometry)(ID2D1RoundedRectangleGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Outline)(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *ComputeArea)(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area);
  HRESULT (STDMETHODCALLTYPE *ComputeLength)(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length);
  HRESULT (STDMETHODCALLTYPE *ComputePointAtLength)(ID2D1RoundedRectangleGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector);
  HRESULT (STDMETHODCALLTYPE *Widen)(ID2D1RoundedRectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  /* ID2D1RoundedRectangleGeometry */
  void (STDMETHODCALLTYPE *GetRoundedRect)(ID2D1RoundedRectangleGeometry *This, D2D1_ROUNDED_RECT *roundedRect);
} ID2D1RoundedRectangleGeometryVtbl;
interface ID2D1RoundedRectangleGeometry {
  const ID2D1RoundedRectangleGeometryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1RoundedRectangleGeometry_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1RoundedRectangleGeometry_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1RoundedRectangleGeometry_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1RoundedRectangleGeometry_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1RoundedRectangleGeometry_GetBounds(This, worldTransform, bounds) (This)->lpVtbl->GetBounds(This, worldTransform, bounds)
#define ID2D1RoundedRectangleGeometry_GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds) (This)->lpVtbl->GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds)
#define ID2D1RoundedRectangleGeometry_StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains)
#define ID2D1RoundedRectangleGeometry_FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains)
#define ID2D1RoundedRectangleGeometry_CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation) (This)->lpVtbl->CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation)
#define ID2D1RoundedRectangleGeometry_Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1RoundedRectangleGeometry_Tessellate(This, worldTransform, flatteningTolerance, tessellationSink) (This)->lpVtbl->Tessellate(This, worldTransform, flatteningTolerance, tessellationSink)
#define ID2D1RoundedRectangleGeometry_CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink)
#define ID2D1RoundedRectangleGeometry_Outline(This, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Outline(This, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1RoundedRectangleGeometry_ComputeArea(This, worldTransform, flatteningTolerance, area) (This)->lpVtbl->ComputeArea(This, worldTransform, flatteningTolerance, area)
#define ID2D1RoundedRectangleGeometry_ComputeLength(This, worldTransform, flatteningTolerance, length) (This)->lpVtbl->ComputeLength(This, worldTransform, flatteningTolerance, length)
#define ID2D1RoundedRectangleGeometry_ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector) (This)->lpVtbl->ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector)
#define ID2D1RoundedRectangleGeometry_Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1RoundedRectangleGeometry_GetRoundedRect(This, roundedRect) (This)->lpVtbl->GetRoundedRect(This, roundedRect)
#endif
#endif

/* ID2D1EllipseGeometry */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1EllipseGeometry : public ID2D1Geometry {
  virtual void STDMETHODCALLTYPE GetEllipse(D2D1_ELLIPSE *ellipse) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1EllipseGeometry, 0x2cd906a4, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1EllipseGeometryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1EllipseGeometry *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1EllipseGeometry *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1EllipseGeometry *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1EllipseGeometry *This, ID2D1Factory **factory);
  /* ID2D1Geometry */
  HRESULT (STDMETHODCALLTYPE *GetBounds)(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *GetWidenedBounds)(ID2D1EllipseGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *StrokeContainsPoint)(ID2D1EllipseGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *FillContainsPoint)(ID2D1EllipseGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *CompareWithGeometry)(ID2D1EllipseGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation);
  HRESULT (STDMETHODCALLTYPE *Simplify)(ID2D1EllipseGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Tessellate)(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink);
  HRESULT (STDMETHODCALLTYPE *CombineWithGeometry)(ID2D1EllipseGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Outline)(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *ComputeArea)(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area);
  HRESULT (STDMETHODCALLTYPE *ComputeLength)(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length);
  HRESULT (STDMETHODCALLTYPE *ComputePointAtLength)(ID2D1EllipseGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector);
  HRESULT (STDMETHODCALLTYPE *Widen)(ID2D1EllipseGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  /* ID2D1EllipseGeometry */
  void (STDMETHODCALLTYPE *GetEllipse)(ID2D1EllipseGeometry *This, D2D1_ELLIPSE *ellipse);
} ID2D1EllipseGeometryVtbl;
interface ID2D1EllipseGeometry {
  const ID2D1EllipseGeometryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1EllipseGeometry_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1EllipseGeometry_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1EllipseGeometry_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1EllipseGeometry_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1EllipseGeometry_GetBounds(This, worldTransform, bounds) (This)->lpVtbl->GetBounds(This, worldTransform, bounds)
#define ID2D1EllipseGeometry_GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds) (This)->lpVtbl->GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds)
#define ID2D1EllipseGeometry_StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains)
#define ID2D1EllipseGeometry_FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains)
#define ID2D1EllipseGeometry_CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation) (This)->lpVtbl->CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation)
#define ID2D1EllipseGeometry_Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1EllipseGeometry_Tessellate(This, worldTransform, flatteningTolerance, tessellationSink) (This)->lpVtbl->Tessellate(This, worldTransform, flatteningTolerance, tessellationSink)
#define ID2D1EllipseGeometry_CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink)
#define ID2D1EllipseGeometry_Outline(This, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Outline(This, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1EllipseGeometry_ComputeArea(This, worldTransform, flatteningTolerance, area) (This)->lpVtbl->ComputeArea(This, worldTransform, flatteningTolerance, area)
#define ID2D1EllipseGeometry_ComputeLength(This, worldTransform, flatteningTolerance, length) (This)->lpVtbl->ComputeLength(This, worldTransform, flatteningTolerance, length)
#define ID2D1EllipseGeometry_ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector) (This)->lpVtbl->ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector)
#define ID2D1EllipseGeometry_Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1EllipseGeometry_GetEllipse(This, ellipse) (This)->lpVtbl->GetEllipse(This, ellipse)
#endif
#endif

/* ID2D1GeometryGroup */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1GeometryGroup : public ID2D1Geometry {
  virtual D2D1_FILL_MODE STDMETHODCALLTYPE GetFillMode() = 0;
  virtual UINT32 STDMETHODCALLTYPE GetSourceGeometryCount() = 0;
  virtual void STDMETHODCALLTYPE GetSourceGeometries(ID2D1Geometry **geometries, UINT32 geometriesCount) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1GeometryGroup, 0x2cd906a6, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1GeometryGroupVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1GeometryGroup *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1GeometryGroup *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1GeometryGroup *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1GeometryGroup *This, ID2D1Factory **factory);
  /* ID2D1Geometry */
  HRESULT (STDMETHODCALLTYPE *GetBounds)(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *GetWidenedBounds)(ID2D1GeometryGroup *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *StrokeContainsPoint)(ID2D1GeometryGroup *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *FillContainsPoint)(ID2D1GeometryGroup *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *CompareWithGeometry)(ID2D1GeometryGroup *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation);
  HRESULT (STDMETHODCALLTYPE *Simplify)(ID2D1GeometryGroup *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Tessellate)(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink);
  HRESULT (STDMETHODCALLTYPE *CombineWithGeometry)(ID2D1GeometryGroup *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Outline)(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *ComputeArea)(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area);
  HRESULT (STDMETHODCALLTYPE *ComputeLength)(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length);
  HRESULT (STDMETHODCALLTYPE *ComputePointAtLength)(ID2D1GeometryGroup *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector);
  HRESULT (STDMETHODCALLTYPE *Widen)(ID2D1GeometryGroup *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  /* ID2D1GeometryGroup */
  D2D1_FILL_MODE (STDMETHODCALLTYPE *GetFillMode)(ID2D1GeometryGroup *This);
  UINT32 (STDMETHODCALLTYPE *GetSourceGeometryCount)(ID2D1GeometryGroup *This);
  void (STDMETHODCALLTYPE *GetSourceGeometries)(ID2D1GeometryGroup *This, ID2D1Geometry **geometries, UINT32 geometriesCount);
} ID2D1GeometryGroupVtbl;
interface ID2D1GeometryGroup {
  const ID2D1GeometryGroupVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1GeometryGroup_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1GeometryGroup_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1GeometryGroup_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1GeometryGroup_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1GeometryGroup_GetBounds(This, worldTransform, bounds) (This)->lpVtbl->GetBounds(This, worldTransform, bounds)
#define ID2D1GeometryGroup_GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds) (This)->lpVtbl->GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds)
#define ID2D1GeometryGroup_StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains)
#define ID2D1GeometryGroup_FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains)
#define ID2D1GeometryGroup_CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation) (This)->lpVtbl->CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation)
#define ID2D1GeometryGroup_Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1GeometryGroup_Tessellate(This, worldTransform, flatteningTolerance, tessellationSink) (This)->lpVtbl->Tessellate(This, worldTransform, flatteningTolerance, tessellationSink)
#define ID2D1GeometryGroup_CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink)
#define ID2D1GeometryGroup_Outline(This, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Outline(This, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1GeometryGroup_ComputeArea(This, worldTransform, flatteningTolerance, area) (This)->lpVtbl->ComputeArea(This, worldTransform, flatteningTolerance, area)
#define ID2D1GeometryGroup_ComputeLength(This, worldTransform, flatteningTolerance, length) (This)->lpVtbl->ComputeLength(This, worldTransform, flatteningTolerance, length)
#define ID2D1GeometryGroup_ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector) (This)->lpVtbl->ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector)
#define ID2D1GeometryGroup_Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1GeometryGroup_GetFillMode(This) (This)->lpVtbl->GetFillMode(This)
#define ID2D1GeometryGroup_GetSourceGeometryCount(This) (This)->lpVtbl->GetSourceGeometryCount(This)
#define ID2D1GeometryGroup_GetSourceGeometries(This, geometries, geometriesCount) (This)->lpVtbl->GetSourceGeometries(This, geometries, geometriesCount)
#endif
#endif

/* ID2D1TransformedGeometry */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1TransformedGeometry : public ID2D1Geometry {
  virtual void STDMETHODCALLTYPE GetSourceGeometry(ID2D1Geometry **sourceGeometry) = 0;
  virtual void STDMETHODCALLTYPE GetTransform(D2D1_MATRIX_3X2_F *transform) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1TransformedGeometry, 0x2cd906bb, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1TransformedGeometryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1TransformedGeometry *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1TransformedGeometry *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1TransformedGeometry *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1TransformedGeometry *This, ID2D1Factory **factory);
  /* ID2D1Geometry */
  HRESULT (STDMETHODCALLTYPE *GetBounds)(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *GetWidenedBounds)(ID2D1TransformedGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *StrokeContainsPoint)(ID2D1TransformedGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *FillContainsPoint)(ID2D1TransformedGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *CompareWithGeometry)(ID2D1TransformedGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation);
  HRESULT (STDMETHODCALLTYPE *Simplify)(ID2D1TransformedGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Tessellate)(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink);
  HRESULT (STDMETHODCALLTYPE *CombineWithGeometry)(ID2D1TransformedGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Outline)(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *ComputeArea)(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area);
  HRESULT (STDMETHODCALLTYPE *ComputeLength)(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length);
  HRESULT (STDMETHODCALLTYPE *ComputePointAtLength)(ID2D1TransformedGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector);
  HRESULT (STDMETHODCALLTYPE *Widen)(ID2D1TransformedGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  /* ID2D1TransformedGeometry */
  void (STDMETHODCALLTYPE *GetSourceGeometry)(ID2D1TransformedGeometry *This, ID2D1Geometry **sourceGeometry);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1TransformedGeometry *This, D2D1_MATRIX_3X2_F *transform);
} ID2D1TransformedGeometryVtbl;
interface ID2D1TransformedGeometry {
  const ID2D1TransformedGeometryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1TransformedGeometry_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1TransformedGeometry_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1TransformedGeometry_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1TransformedGeometry_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1TransformedGeometry_GetBounds(This, worldTransform, bounds) (This)->lpVtbl->GetBounds(This, worldTransform, bounds)
#define ID2D1TransformedGeometry_GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds) (This)->lpVtbl->GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds)
#define ID2D1TransformedGeometry_StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains)
#define ID2D1TransformedGeometry_FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains)
#define ID2D1TransformedGeometry_CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation) (This)->lpVtbl->CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation)
#define ID2D1TransformedGeometry_Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1TransformedGeometry_Tessellate(This, worldTransform, flatteningTolerance, tessellationSink) (This)->lpVtbl->Tessellate(This, worldTransform, flatteningTolerance, tessellationSink)
#define ID2D1TransformedGeometry_CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink)
#define ID2D1TransformedGeometry_Outline(This, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Outline(This, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1TransformedGeometry_ComputeArea(This, worldTransform, flatteningTolerance, area) (This)->lpVtbl->ComputeArea(This, worldTransform, flatteningTolerance, area)
#define ID2D1TransformedGeometry_ComputeLength(This, worldTransform, flatteningTolerance, length) (This)->lpVtbl->ComputeLength(This, worldTransform, flatteningTolerance, length)
#define ID2D1TransformedGeometry_ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector) (This)->lpVtbl->ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector)
#define ID2D1TransformedGeometry_Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1TransformedGeometry_GetSourceGeometry(This, sourceGeometry) (This)->lpVtbl->GetSourceGeometry(This, sourceGeometry)
#define ID2D1TransformedGeometry_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#endif
#endif

/* ID2D1SimplifiedGeometrySink */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1SimplifiedGeometrySink : public IUnknown {
  virtual void STDMETHODCALLTYPE SetFillMode(D2D1_FILL_MODE fillMode) = 0;
  virtual void STDMETHODCALLTYPE SetSegmentFlags(D2D1_PATH_SEGMENT vertexFlags) = 0;
  virtual void STDMETHODCALLTYPE BeginFigure(D2D1_POINT_2F startPoint, D2D1_FIGURE_BEGIN figureBegin) = 0;
  virtual void STDMETHODCALLTYPE AddLines(const D2D1_POINT_2F *points, UINT32 pointsCount) = 0;
  virtual void STDMETHODCALLTYPE AddBeziers(const D2D1_BEZIER_SEGMENT *beziers, UINT32 beziersCount) = 0;
  virtual void STDMETHODCALLTYPE EndFigure(D2D1_FIGURE_END figureEnd) = 0;
  virtual HRESULT STDMETHODCALLTYPE Close() = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1SimplifiedGeometrySink, 0x2cd9069e, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1SimplifiedGeometrySinkVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1SimplifiedGeometrySink *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1SimplifiedGeometrySink *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1SimplifiedGeometrySink *This);
  /* ID2D1SimplifiedGeometrySink */
  void (STDMETHODCALLTYPE *SetFillMode)(ID2D1SimplifiedGeometrySink *This, D2D1_FILL_MODE fillMode);
  void (STDMETHODCALLTYPE *SetSegmentFlags)(ID2D1SimplifiedGeometrySink *This, D2D1_PATH_SEGMENT vertexFlags);
  void (STDMETHODCALLTYPE *BeginFigure)(ID2D1SimplifiedGeometrySink *This, D2D1_POINT_2F startPoint, D2D1_FIGURE_BEGIN figureBegin);
  void (STDMETHODCALLTYPE *AddLines)(ID2D1SimplifiedGeometrySink *This, const D2D1_POINT_2F *points, UINT32 pointsCount);
  void (STDMETHODCALLTYPE *AddBeziers)(ID2D1SimplifiedGeometrySink *This, const D2D1_BEZIER_SEGMENT *beziers, UINT32 beziersCount);
  void (STDMETHODCALLTYPE *EndFigure)(ID2D1SimplifiedGeometrySink *This, D2D1_FIGURE_END figureEnd);
  HRESULT (STDMETHODCALLTYPE *Close)(ID2D1SimplifiedGeometrySink *This);
} ID2D1SimplifiedGeometrySinkVtbl;
interface ID2D1SimplifiedGeometrySink {
  const ID2D1SimplifiedGeometrySinkVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1SimplifiedGeometrySink_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1SimplifiedGeometrySink_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1SimplifiedGeometrySink_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1SimplifiedGeometrySink_SetFillMode(This, fillMode) (This)->lpVtbl->SetFillMode(This, fillMode)
#define ID2D1SimplifiedGeometrySink_SetSegmentFlags(This, vertexFlags) (This)->lpVtbl->SetSegmentFlags(This, vertexFlags)
#define ID2D1SimplifiedGeometrySink_BeginFigure(This, startPoint, figureBegin) (This)->lpVtbl->BeginFigure(This, startPoint, figureBegin)
#define ID2D1SimplifiedGeometrySink_AddLines(This, points, pointsCount) (This)->lpVtbl->AddLines(This, points, pointsCount)
#define ID2D1SimplifiedGeometrySink_AddBeziers(This, beziers, beziersCount) (This)->lpVtbl->AddBeziers(This, beziers, beziersCount)
#define ID2D1SimplifiedGeometrySink_EndFigure(This, figureEnd) (This)->lpVtbl->EndFigure(This, figureEnd)
#define ID2D1SimplifiedGeometrySink_Close(This) (This)->lpVtbl->Close(This)
#endif
#endif

/* ID2D1GeometrySink */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1GeometrySink : public ID2D1SimplifiedGeometrySink {
  virtual void STDMETHODCALLTYPE AddLine(D2D1_POINT_2F point) = 0;
  virtual void STDMETHODCALLTYPE AddBezier(const D2D1_BEZIER_SEGMENT *bezier) = 0;
  virtual void STDMETHODCALLTYPE AddQuadraticBezier(const D2D1_QUADRATIC_BEZIER_SEGMENT *bezier) = 0;
  virtual void STDMETHODCALLTYPE AddQuadraticBeziers(const D2D1_QUADRATIC_BEZIER_SEGMENT *beziers, UINT32 beziersCount) = 0;
  virtual void STDMETHODCALLTYPE AddArc(const D2D1_ARC_SEGMENT *arc) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1GeometrySink, 0x2cd9069f, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1GeometrySinkVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1GeometrySink *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1GeometrySink *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1GeometrySink *This);
  /* ID2D1SimplifiedGeometrySink */
  void (STDMETHODCALLTYPE *SetFillMode)(ID2D1GeometrySink *This, D2D1_FILL_MODE fillMode);
  void (STDMETHODCALLTYPE *SetSegmentFlags)(ID2D1GeometrySink *This, D2D1_PATH_SEGMENT vertexFlags);
  void (STDMETHODCALLTYPE *BeginFigure)(ID2D1GeometrySink *This, D2D1_POINT_2F startPoint, D2D1_FIGURE_BEGIN figureBegin);
  void (STDMETHODCALLTYPE *AddLines)(ID2D1GeometrySink *This, const D2D1_POINT_2F *points, UINT32 pointsCount);
  void (STDMETHODCALLTYPE *AddBeziers)(ID2D1GeometrySink *This, const D2D1_BEZIER_SEGMENT *beziers, UINT32 beziersCount);
  void (STDMETHODCALLTYPE *EndFigure)(ID2D1GeometrySink *This, D2D1_FIGURE_END figureEnd);
  HRESULT (STDMETHODCALLTYPE *Close)(ID2D1GeometrySink *This);
  /* ID2D1GeometrySink */
  void (STDMETHODCALLTYPE *AddLine)(ID2D1GeometrySink *This, D2D1_POINT_2F point);
  void (STDMETHODCALLTYPE *AddBezier)(ID2D1GeometrySink *This, const D2D1_BEZIER_SEGMENT *bezier);
  void (STDMETHODCALLTYPE *AddQuadraticBezier)(ID2D1GeometrySink *This, const D2D1_QUADRATIC_BEZIER_SEGMENT *bezier);
  void (STDMETHODCALLTYPE *AddQuadraticBeziers)(ID2D1GeometrySink *This, const D2D1_QUADRATIC_BEZIER_SEGMENT *beziers, UINT32 beziersCount);
  void (STDMETHODCALLTYPE *AddArc)(ID2D1GeometrySink *This, const D2D1_ARC_SEGMENT *arc);
} ID2D1GeometrySinkVtbl;
interface ID2D1GeometrySink {
  const ID2D1GeometrySinkVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1GeometrySink_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1GeometrySink_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1GeometrySink_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1GeometrySink_SetFillMode(This, fillMode) (This)->lpVtbl->SetFillMode(This, fillMode)
#define ID2D1GeometrySink_SetSegmentFlags(This, vertexFlags) (This)->lpVtbl->SetSegmentFlags(This, vertexFlags)
#define ID2D1GeometrySink_BeginFigure(This, startPoint, figureBegin) (This)->lpVtbl->BeginFigure(This, startPoint, figureBegin)
#define ID2D1GeometrySink_AddLines(This, points, pointsCount) (This)->lpVtbl->AddLines(This, points, pointsCount)
#define ID2D1GeometrySink_AddBeziers(This, beziers, beziersCount) (This)->lpVtbl->AddBeziers(This, beziers, beziersCount)
#define ID2D1GeometrySink_EndFigure(This, figureEnd) (This)->lpVtbl->EndFigure(This, figureEnd)
#define ID2D1GeometrySink_Close(This) (This)->lpVtbl->Close(This)
#define ID2D1GeometrySink_AddLine(This, point) (This)->lpVtbl->AddLine(This, point)
#define ID2D1GeometrySink_AddBezier(This, bezier) (This)->lpVtbl->AddBezier(This, bezier)
#define ID2D1GeometrySink_AddQuadraticBezier(This, bezier) (This)->lpVtbl->AddQuadraticBezier(This, bezier)
#define ID2D1GeometrySink_AddQuadraticBeziers(This, beziers, beziersCount) (This)->lpVtbl->AddQuadraticBeziers(This, beziers, beziersCount)
#define ID2D1GeometrySink_AddArc(This, arc) (This)->lpVtbl->AddArc(This, arc)
#endif
#endif

/* ID2D1TessellationSink */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1TessellationSink : public IUnknown {
  virtual void STDMETHODCALLTYPE AddTriangles(const D2D1_TRIANGLE *triangles, UINT32 trianglesCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE Close() = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1TessellationSink, 0x2cd906c1, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1TessellationSinkVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1TessellationSink *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1TessellationSink *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1TessellationSink *This);
  /* ID2D1TessellationSink */
  void (STDMETHODCALLTYPE *AddTriangles)(ID2D1TessellationSink *This, const D2D1_TRIANGLE *triangles, UINT32 trianglesCount);
  HRESULT (STDMETHODCALLTYPE *Close)(ID2D1TessellationSink *This);
} ID2D1TessellationSinkVtbl;
interface ID2D1TessellationSink {
  const ID2D1TessellationSinkVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1TessellationSink_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1TessellationSink_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1TessellationSink_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1TessellationSink_AddTriangles(This, triangles, trianglesCount) (This)->lpVtbl->AddTriangles(This, triangles, trianglesCount)
#define ID2D1TessellationSink_Close(This) (This)->lpVtbl->Close(This)
#endif
#endif

/* ID2D1PathGeometry */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1PathGeometry : public ID2D1Geometry {
  virtual HRESULT STDMETHODCALLTYPE Open(ID2D1GeometrySink **geometrySink) = 0;
  virtual HRESULT STDMETHODCALLTYPE Stream(ID2D1GeometrySink *geometrySink) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetSegmentCount(UINT32 *count) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFigureCount(UINT32 *count) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1PathGeometry, 0x2cd906a5, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1PathGeometryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1PathGeometry *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1PathGeometry *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1PathGeometry *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1PathGeometry *This, ID2D1Factory **factory);
  /* ID2D1Geometry */
  HRESULT (STDMETHODCALLTYPE *GetBounds)(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *GetWidenedBounds)(ID2D1PathGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds);
  HRESULT (STDMETHODCALLTYPE *StrokeContainsPoint)(ID2D1PathGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *FillContainsPoint)(ID2D1PathGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains);
  HRESULT (STDMETHODCALLTYPE *CompareWithGeometry)(ID2D1PathGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation);
  HRESULT (STDMETHODCALLTYPE *Simplify)(ID2D1PathGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Tessellate)(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink);
  HRESULT (STDMETHODCALLTYPE *CombineWithGeometry)(ID2D1PathGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *Outline)(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *ComputeArea)(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area);
  HRESULT (STDMETHODCALLTYPE *ComputeLength)(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length);
  HRESULT (STDMETHODCALLTYPE *ComputePointAtLength)(ID2D1PathGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector);
  HRESULT (STDMETHODCALLTYPE *Widen)(ID2D1PathGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink);
  /* ID2D1PathGeometry */
  HRESULT (STDMETHODCALLTYPE *Open)(ID2D1PathGeometry *This, ID2D1GeometrySink **geometrySink);
  HRESULT (STDMETHODCALLTYPE *Stream)(ID2D1PathGeometry *This, ID2D1GeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *GetSegmentCount)(ID2D1PathGeometry *This, UINT32 *count);
  HRESULT (STDMETHODCALLTYPE *GetFigureCount)(ID2D1PathGeometry *This, UINT32 *count);
} ID2D1PathGeometryVtbl;
interface ID2D1PathGeometry {
  const ID2D1PathGeometryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1PathGeometry_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1PathGeometry_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1PathGeometry_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1PathGeometry_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1PathGeometry_GetBounds(This, worldTransform, bounds) (This)->lpVtbl->GetBounds(This, worldTransform, bounds)
#define ID2D1PathGeometry_GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds) (This)->lpVtbl->GetWidenedBounds(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds)
#define ID2D1PathGeometry_StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->StrokeContainsPoint(This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains)
#define ID2D1PathGeometry_FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains) (This)->lpVtbl->FillContainsPoint(This, point, worldTransform, flatteningTolerance, contains)
#define ID2D1PathGeometry_CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation) (This)->lpVtbl->CompareWithGeometry(This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation)
#define ID2D1PathGeometry_Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Simplify(This, simplificationOption, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1PathGeometry_Tessellate(This, worldTransform, flatteningTolerance, tessellationSink) (This)->lpVtbl->Tessellate(This, worldTransform, flatteningTolerance, tessellationSink)
#define ID2D1PathGeometry_CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->CombineWithGeometry(This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink)
#define ID2D1PathGeometry_Outline(This, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Outline(This, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1PathGeometry_ComputeArea(This, worldTransform, flatteningTolerance, area) (This)->lpVtbl->ComputeArea(This, worldTransform, flatteningTolerance, area)
#define ID2D1PathGeometry_ComputeLength(This, worldTransform, flatteningTolerance, length) (This)->lpVtbl->ComputeLength(This, worldTransform, flatteningTolerance, length)
#define ID2D1PathGeometry_ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector) (This)->lpVtbl->ComputePointAtLength(This, length, worldTransform, flatteningTolerance, point, unitTangentVector)
#define ID2D1PathGeometry_Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink) (This)->lpVtbl->Widen(This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink)
#define ID2D1PathGeometry_Open(This, geometrySink) (This)->lpVtbl->Open(This, geometrySink)
#define ID2D1PathGeometry_Stream(This, geometrySink) (This)->lpVtbl->Stream(This, geometrySink)
#define ID2D1PathGeometry_GetSegmentCount(This, count) (This)->lpVtbl->GetSegmentCount(This, count)
#define ID2D1PathGeometry_GetFigureCount(This, count) (This)->lpVtbl->GetFigureCount(This, count)
#endif
#endif

/* ID2D1Mesh */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Mesh : public ID2D1Resource {
  virtual HRESULT STDMETHODCALLTYPE Open(ID2D1TessellationSink **tessellationSink) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Mesh, 0x2cd906c2, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1MeshVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Mesh *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Mesh *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Mesh *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1Mesh *This, ID2D1Factory **factory);
  /* ID2D1Mesh */
  HRESULT (STDMETHODCALLTYPE *Open)(ID2D1Mesh *This, ID2D1TessellationSink **tessellationSink);
} ID2D1MeshVtbl;
interface ID2D1Mesh {
  const ID2D1MeshVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Mesh_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Mesh_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Mesh_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Mesh_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1Mesh_Open(This, tessellationSink) (This)->lpVtbl->Open(This, tessellationSink)
#endif
#endif

/* ID2D1Layer */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Layer : public ID2D1Resource {
  virtual D2D1_SIZE_F *STDMETHODCALLTYPE GetSize(D2D1_SIZE_F *__ret) = 0;
  D2D1_SIZE_F STDMETHODCALLTYPE GetSize() {
    D2D1_SIZE_F __ret;
    return *GetSize(&__ret);
  }
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Layer, 0x2cd9069b, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1LayerVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Layer *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Layer *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Layer *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1Layer *This, ID2D1Factory **factory);
  /* ID2D1Layer */
  D2D1_SIZE_F *(STDMETHODCALLTYPE *GetSize)(ID2D1Layer *This, D2D1_SIZE_F *__ret);
} ID2D1LayerVtbl;
interface ID2D1Layer {
  const ID2D1LayerVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Layer_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Layer_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Layer_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Layer_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
static inline D2D1_SIZE_F ID2D1Layer_GetSize(ID2D1Layer *This) {
  D2D1_SIZE_F __ret;
  return *This->lpVtbl->GetSize(This, &__ret);
}
#endif
#endif

/* ID2D1DrawingStateBlock */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1DrawingStateBlock : public ID2D1Resource {
  virtual void STDMETHODCALLTYPE GetDescription(D2D1_DRAWING_STATE_DESCRIPTION *stateDescription) = 0;
  virtual void STDMETHODCALLTYPE SetDescription(const D2D1_DRAWING_STATE_DESCRIPTION *stateDescription) = 0;
  virtual void STDMETHODCALLTYPE SetTextRenderingParams(IDWriteRenderingParams *textRenderingParams = NULL) = 0;
  virtual void STDMETHODCALLTYPE GetTextRenderingParams(IDWriteRenderingParams **textRenderingParams) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1DrawingStateBlock, 0x28506e39, 0xebf6, 0x46a1, 0xbb, 0x47, 0xfd, 0x85, 0x56, 0x5a, 0xb9, 0x57)
#endif
#else
typedef struct ID2D1DrawingStateBlockVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1DrawingStateBlock *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1DrawingStateBlock *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1DrawingStateBlock *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1DrawingStateBlock *This, ID2D1Factory **factory);
  /* ID2D1DrawingStateBlock */
  void (STDMETHODCALLTYPE *GetDescription)(ID2D1DrawingStateBlock *This, D2D1_DRAWING_STATE_DESCRIPTION *stateDescription);
  void (STDMETHODCALLTYPE *SetDescription)(ID2D1DrawingStateBlock *This, const D2D1_DRAWING_STATE_DESCRIPTION *stateDescription);
  void (STDMETHODCALLTYPE *SetTextRenderingParams)(ID2D1DrawingStateBlock *This, IDWriteRenderingParams *textRenderingParams);
  void (STDMETHODCALLTYPE *GetTextRenderingParams)(ID2D1DrawingStateBlock *This, IDWriteRenderingParams **textRenderingParams);
} ID2D1DrawingStateBlockVtbl;
interface ID2D1DrawingStateBlock {
  const ID2D1DrawingStateBlockVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1DrawingStateBlock_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1DrawingStateBlock_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1DrawingStateBlock_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1DrawingStateBlock_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1DrawingStateBlock_GetDescription(This, stateDescription) (This)->lpVtbl->GetDescription(This, stateDescription)
#define ID2D1DrawingStateBlock_SetDescription(This, stateDescription) (This)->lpVtbl->SetDescription(This, stateDescription)
#define ID2D1DrawingStateBlock_SetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->SetTextRenderingParams(This, textRenderingParams)
#define ID2D1DrawingStateBlock_GetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->GetTextRenderingParams(This, textRenderingParams)
#endif
#endif

/* ID2D1RenderTarget */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1RenderTarget : public ID2D1Resource {
  virtual HRESULT STDMETHODCALLTYPE CreateBitmap(D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapFromWicBitmap(IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateSharedBitmap(REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapBrush(ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateSolidColorBrush(const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateGradientStopCollection(const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateLinearGradientBrush(const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateRadialGradientBrush(const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateCompatibleRenderTarget(const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateLayer(const D2D1_SIZE_F *size, ID2D1Layer **layer) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateMesh(ID2D1Mesh **mesh) = 0;
  virtual void STDMETHODCALLTYPE DrawLine(D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, ID2D1StrokeStyle *strokeStyle = NULL) = 0;
  virtual void STDMETHODCALLTYPE DrawRectangle(const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, ID2D1StrokeStyle *strokeStyle = NULL) = 0;
  virtual void STDMETHODCALLTYPE FillRectangle(const D2D1_RECT_F *rect, ID2D1Brush *brush) = 0;
  virtual void STDMETHODCALLTYPE DrawRoundedRectangle(const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, ID2D1StrokeStyle *strokeStyle = NULL) = 0;
  virtual void STDMETHODCALLTYPE FillRoundedRectangle(const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush) = 0;
  virtual void STDMETHODCALLTYPE DrawEllipse(const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, ID2D1StrokeStyle *strokeStyle = NULL) = 0;
  virtual void STDMETHODCALLTYPE FillEllipse(const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush) = 0;
  virtual void STDMETHODCALLTYPE DrawGeometry(ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, ID2D1StrokeStyle *strokeStyle = NULL) = 0;
  virtual void STDMETHODCALLTYPE FillGeometry(ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush = NULL) = 0;
  virtual void STDMETHODCALLTYPE FillMesh(ID2D1Mesh *mesh, ID2D1Brush *brush) = 0;
  virtual void STDMETHODCALLTYPE FillOpacityMask(ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle = NULL, const D2D1_RECT_F *sourceRectangle = NULL) = 0;
  virtual void STDMETHODCALLTYPE DrawBitmap(ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle = NULL, FLOAT opacity = 1.0f, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode = D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, const D2D1_RECT_F *sourceRectangle = NULL) = 0;
  virtual void STDMETHODCALLTYPE DrawText(const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE, DWRITE_MEASURING_MODE measuringMode = DWRITE_MEASURING_MODE_NATURAL) = 0;
  virtual void STDMETHODCALLTYPE DrawTextLayout(D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE) = 0;
  virtual void STDMETHODCALLTYPE DrawGlyphRun(D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode = DWRITE_MEASURING_MODE_NATURAL) = 0;
  virtual void STDMETHODCALLTYPE SetTransform(const D2D1_MATRIX_3X2_F *transform) = 0;
  virtual void STDMETHODCALLTYPE GetTransform(D2D1_MATRIX_3X2_F *transform) = 0;
  virtual void STDMETHODCALLTYPE SetAntialiasMode(D2D1_ANTIALIAS_MODE antialiasMode) = 0;
  virtual D2D1_ANTIALIAS_MODE STDMETHODCALLTYPE GetAntialiasMode() = 0;
  virtual void STDMETHODCALLTYPE SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode) = 0;
  virtual D2D1_TEXT_ANTIALIAS_MODE STDMETHODCALLTYPE GetTextAntialiasMode() = 0;
  virtual void STDMETHODCALLTYPE SetTextRenderingParams(IDWriteRenderingParams *textRenderingParams = NULL) = 0;
  virtual void STDMETHODCALLTYPE GetTextRenderingParams(IDWriteRenderingParams **textRenderingParams) = 0;
  virtual void STDMETHODCALLTYPE SetTags(D2D1_TAG tag1, D2D1_TAG tag2) = 0;
  virtual void STDMETHODCALLTYPE GetTags(D2D1_TAG *tag1 = NULL, D2D1_TAG *tag2 = NULL) = 0;
  virtual void STDMETHODCALLTYPE PushLayer(const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer) = 0;
  virtual void STDMETHODCALLTYPE PopLayer() = 0;
  virtual HRESULT STDMETHODCALLTYPE Flush(D2D1_TAG *tag1 = NULL, D2D1_TAG *tag2 = NULL) = 0;
  virtual void STDMETHODCALLTYPE SaveDrawingState(ID2D1DrawingStateBlock *drawingStateBlock) = 0;
  virtual void STDMETHODCALLTYPE RestoreDrawingState(ID2D1DrawingStateBlock *drawingStateBlock) = 0;
  virtual void STDMETHODCALLTYPE PushAxisAlignedClip(const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode) = 0;
  virtual void STDMETHODCALLTYPE PopAxisAlignedClip() = 0;
  virtual void STDMETHODCALLTYPE Clear(const D2D1_COLOR_F *clearColor = NULL) = 0;
  virtual void STDMETHODCALLTYPE BeginDraw() = 0;
  virtual HRESULT STDMETHODCALLTYPE EndDraw(D2D1_TAG *tag1 = NULL, D2D1_TAG *tag2 = NULL) = 0;
  virtual D2D1_PIXEL_FORMAT *STDMETHODCALLTYPE GetPixelFormat(D2D1_PIXEL_FORMAT *__ret) = 0;
  D2D1_PIXEL_FORMAT STDMETHODCALLTYPE GetPixelFormat() {
    D2D1_PIXEL_FORMAT __ret;
    return *GetPixelFormat(&__ret);
  }
  virtual void STDMETHODCALLTYPE SetDpi(FLOAT dpiX, FLOAT dpiY) = 0;
  virtual void STDMETHODCALLTYPE GetDpi(FLOAT *dpiX, FLOAT *dpiY) = 0;
  virtual D2D1_SIZE_F *STDMETHODCALLTYPE GetSize(D2D1_SIZE_F *__ret) = 0;
  D2D1_SIZE_F STDMETHODCALLTYPE GetSize() {
    D2D1_SIZE_F __ret;
    return *GetSize(&__ret);
  }
  virtual D2D1_SIZE_U *STDMETHODCALLTYPE GetPixelSize(D2D1_SIZE_U *__ret) = 0;
  D2D1_SIZE_U STDMETHODCALLTYPE GetPixelSize() {
    D2D1_SIZE_U __ret;
    return *GetPixelSize(&__ret);
  }
  virtual UINT32 STDMETHODCALLTYPE GetMaximumBitmapSize() = 0;
  virtual BOOL STDMETHODCALLTYPE IsSupported(const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1RenderTarget, 0x2cd90694, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1RenderTargetVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1RenderTarget *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1RenderTarget *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1RenderTarget *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1RenderTarget *This, ID2D1Factory **factory);
  /* ID2D1RenderTarget */
  HRESULT (STDMETHODCALLTYPE *CreateBitmap)(ID2D1RenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromWicBitmap)(ID2D1RenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateSharedBitmap)(ID2D1RenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapBrush)(ID2D1RenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush);
  HRESULT (STDMETHODCALLTYPE *CreateSolidColorBrush)(ID2D1RenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush);
  HRESULT (STDMETHODCALLTYPE *CreateGradientStopCollection)(ID2D1RenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection);
  HRESULT (STDMETHODCALLTYPE *CreateLinearGradientBrush)(ID2D1RenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateRadialGradientBrush)(ID2D1RenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateCompatibleRenderTarget)(ID2D1RenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget);
  HRESULT (STDMETHODCALLTYPE *CreateLayer)(ID2D1RenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer);
  HRESULT (STDMETHODCALLTYPE *CreateMesh)(ID2D1RenderTarget *This, ID2D1Mesh **mesh);
  void (STDMETHODCALLTYPE *DrawLine)(ID2D1RenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *DrawRectangle)(ID2D1RenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRectangle)(ID2D1RenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawRoundedRectangle)(ID2D1RenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRoundedRectangle)(ID2D1RenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawEllipse)(ID2D1RenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillEllipse)(ID2D1RenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawGeometry)(ID2D1RenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillGeometry)(ID2D1RenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush);
  void (STDMETHODCALLTYPE *FillMesh)(ID2D1RenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *FillOpacityMask)(ID2D1RenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawBitmap)(ID2D1RenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawText)(ID2D1RenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *DrawTextLayout)(ID2D1RenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options);
  void (STDMETHODCALLTYPE *DrawGlyphRun)(ID2D1RenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1RenderTarget *This, const D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1RenderTarget *This, D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *SetAntialiasMode)(ID2D1RenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode);
  D2D1_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetAntialiasMode)(ID2D1RenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextAntialiasMode)(ID2D1RenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode);
  D2D1_TEXT_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetTextAntialiasMode)(ID2D1RenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextRenderingParams)(ID2D1RenderTarget *This, IDWriteRenderingParams *textRenderingParams);
  void (STDMETHODCALLTYPE *GetTextRenderingParams)(ID2D1RenderTarget *This, IDWriteRenderingParams **textRenderingParams);
  void (STDMETHODCALLTYPE *SetTags)(ID2D1RenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2);
  void (STDMETHODCALLTYPE *GetTags)(ID2D1RenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *PushLayer)(ID2D1RenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer);
  void (STDMETHODCALLTYPE *PopLayer)(ID2D1RenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *Flush)(ID2D1RenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *SaveDrawingState)(ID2D1RenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *RestoreDrawingState)(ID2D1RenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *PushAxisAlignedClip)(ID2D1RenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode);
  void (STDMETHODCALLTYPE *PopAxisAlignedClip)(ID2D1RenderTarget *This);
  void (STDMETHODCALLTYPE *Clear)(ID2D1RenderTarget *This, const D2D1_COLOR_F *clearColor);
  void (STDMETHODCALLTYPE *BeginDraw)(ID2D1RenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *EndDraw)(ID2D1RenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  D2D1_PIXEL_FORMAT *(STDMETHODCALLTYPE *GetPixelFormat)(ID2D1RenderTarget *This, D2D1_PIXEL_FORMAT *__ret);
  void (STDMETHODCALLTYPE *SetDpi)(ID2D1RenderTarget *This, FLOAT dpiX, FLOAT dpiY);
  void (STDMETHODCALLTYPE *GetDpi)(ID2D1RenderTarget *This, FLOAT *dpiX, FLOAT *dpiY);
  D2D1_SIZE_F *(STDMETHODCALLTYPE *GetSize)(ID2D1RenderTarget *This, D2D1_SIZE_F *__ret);
  D2D1_SIZE_U *(STDMETHODCALLTYPE *GetPixelSize)(ID2D1RenderTarget *This, D2D1_SIZE_U *__ret);
  UINT32 (STDMETHODCALLTYPE *GetMaximumBitmapSize)(ID2D1RenderTarget *This);
  BOOL (STDMETHODCALLTYPE *IsSupported)(ID2D1RenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties);
} ID2D1RenderTargetVtbl;
interface ID2D1RenderTarget {
  const ID2D1RenderTargetVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1RenderTarget_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1RenderTarget_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1RenderTarget_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1RenderTarget_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1RenderTarget_CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap)
#define ID2D1RenderTarget_CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap)
#define ID2D1RenderTarget_CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap) (This)->lpVtbl->CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap)
#define ID2D1RenderTarget_CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush) (This)->lpVtbl->CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush)
#define ID2D1RenderTarget_CreateSolidColorBrush(This, color, brushProperties, solidColorBrush) (This)->lpVtbl->CreateSolidColorBrush(This, color, brushProperties, solidColorBrush)
#define ID2D1RenderTarget_CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection) (This)->lpVtbl->CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection)
#define ID2D1RenderTarget_CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush) (This)->lpVtbl->CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush)
#define ID2D1RenderTarget_CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush) (This)->lpVtbl->CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush)
#define ID2D1RenderTarget_CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget) (This)->lpVtbl->CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget)
#define ID2D1RenderTarget_CreateLayer(This, size, layer) (This)->lpVtbl->CreateLayer(This, size, layer)
#define ID2D1RenderTarget_CreateMesh(This, mesh) (This)->lpVtbl->CreateMesh(This, mesh)
#define ID2D1RenderTarget_DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle)
#define ID2D1RenderTarget_DrawRectangle(This, rect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRectangle(This, rect, brush, strokeWidth, strokeStyle)
#define ID2D1RenderTarget_FillRectangle(This, rect, brush) (This)->lpVtbl->FillRectangle(This, rect, brush)
#define ID2D1RenderTarget_DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle)
#define ID2D1RenderTarget_FillRoundedRectangle(This, roundedRect, brush) (This)->lpVtbl->FillRoundedRectangle(This, roundedRect, brush)
#define ID2D1RenderTarget_DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle)
#define ID2D1RenderTarget_FillEllipse(This, ellipse, brush) (This)->lpVtbl->FillEllipse(This, ellipse, brush)
#define ID2D1RenderTarget_DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle)
#define ID2D1RenderTarget_FillGeometry(This, geometry, brush, opacityBrush) (This)->lpVtbl->FillGeometry(This, geometry, brush, opacityBrush)
#define ID2D1RenderTarget_FillMesh(This, mesh, brush) (This)->lpVtbl->FillMesh(This, mesh, brush)
#define ID2D1RenderTarget_FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle) (This)->lpVtbl->FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle)
#define ID2D1RenderTarget_DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle) (This)->lpVtbl->DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle)
#define ID2D1RenderTarget_DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode) (This)->lpVtbl->DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode)
#define ID2D1RenderTarget_DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options) (This)->lpVtbl->DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options)
#define ID2D1RenderTarget_DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode) (This)->lpVtbl->DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode)
#define ID2D1RenderTarget_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1RenderTarget_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1RenderTarget_SetAntialiasMode(This, antialiasMode) (This)->lpVtbl->SetAntialiasMode(This, antialiasMode)
#define ID2D1RenderTarget_GetAntialiasMode(This) (This)->lpVtbl->GetAntialiasMode(This)
#define ID2D1RenderTarget_SetTextAntialiasMode(This, textAntialiasMode) (This)->lpVtbl->SetTextAntialiasMode(This, textAntialiasMode)
#define ID2D1RenderTarget_GetTextAntialiasMode(This) (This)->lpVtbl->GetTextAntialiasMode(This)
#define ID2D1RenderTarget_SetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->SetTextRenderingParams(This, textRenderingParams)
#define ID2D1RenderTarget_GetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->GetTextRenderingParams(This, textRenderingParams)
#define ID2D1RenderTarget_SetTags(This, tag1, tag2) (This)->lpVtbl->SetTags(This, tag1, tag2)
#define ID2D1RenderTarget_GetTags(This, tag1, tag2) (This)->lpVtbl->GetTags(This, tag1, tag2)
#define ID2D1RenderTarget_PushLayer(This, layerParameters, layer) (This)->lpVtbl->PushLayer(This, layerParameters, layer)
#define ID2D1RenderTarget_PopLayer(This) (This)->lpVtbl->PopLayer(This)
#define ID2D1RenderTarget_Flush(This, tag1, tag2) (This)->lpVtbl->Flush(This, tag1, tag2)
#define ID2D1RenderTarget_SaveDrawingState(This, drawingStateBlock) (This)->lpVtbl->SaveDrawingState(This, drawingStateBlock)
#define ID2D1RenderTarget_RestoreDrawingState(This, drawingStateBlock) (This)->lpVtbl->RestoreDrawingState(This, drawingStateBlock)
#define ID2D1RenderTarget_PushAxisAlignedClip(This, clipRect, antialiasMode) (This)->lpVtbl->PushAxisAlignedClip(This, clipRect, antialiasMode)
#define ID2D1RenderTarget_PopAxisAlignedClip(This) (This)->lpVtbl->PopAxisAlignedClip(This)
#define ID2D1RenderTarget_Clear(This, clearColor) (This)->lpVtbl->Clear(This, clearColor)
#define ID2D1RenderTarget_BeginDraw(This) (This)->lpVtbl->BeginDraw(This)
#define ID2D1RenderTarget_EndDraw(This, tag1, tag2) (This)->lpVtbl->EndDraw(This, tag1, tag2)
static inline D2D1_PIXEL_FORMAT ID2D1RenderTarget_GetPixelFormat(ID2D1RenderTarget *This) {
  D2D1_PIXEL_FORMAT __ret;
  return *This->lpVtbl->GetPixelFormat(This, &__ret);
}
#define ID2D1RenderTarget_SetDpi(This, dpiX, dpiY) (This)->lpVtbl->SetDpi(This, dpiX, dpiY)
#define ID2D1RenderTarget_GetDpi(This, dpiX, dpiY) (This)->lpVtbl->GetDpi(This, dpiX, dpiY)
static inline D2D1_SIZE_F ID2D1RenderTarget_GetSize(ID2D1RenderTarget *This) {
  D2D1_SIZE_F __ret;
  return *This->lpVtbl->GetSize(This, &__ret);
}
static inline D2D1_SIZE_U ID2D1RenderTarget_GetPixelSize(ID2D1RenderTarget *This) {
  D2D1_SIZE_U __ret;
  return *This->lpVtbl->GetPixelSize(This, &__ret);
}
#define ID2D1RenderTarget_GetMaximumBitmapSize(This) (This)->lpVtbl->GetMaximumBitmapSize(This)
#define ID2D1RenderTarget_IsSupported(This, renderTargetProperties) (This)->lpVtbl->IsSupported(This, renderTargetProperties)
#endif
#endif

/* ID2D1BitmapRenderTarget */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1BitmapRenderTarget : public ID2D1RenderTarget {
  virtual HRESULT STDMETHODCALLTYPE GetBitmap(ID2D1Bitmap **bitmap) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1BitmapRenderTarget, 0x2cd90695, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1BitmapRenderTargetVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1BitmapRenderTarget *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1BitmapRenderTarget *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1BitmapRenderTarget *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1BitmapRenderTarget *This, ID2D1Factory **factory);
  /* ID2D1RenderTarget */
  HRESULT (STDMETHODCALLTYPE *CreateBitmap)(ID2D1BitmapRenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromWicBitmap)(ID2D1BitmapRenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateSharedBitmap)(ID2D1BitmapRenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapBrush)(ID2D1BitmapRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush);
  HRESULT (STDMETHODCALLTYPE *CreateSolidColorBrush)(ID2D1BitmapRenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush);
  HRESULT (STDMETHODCALLTYPE *CreateGradientStopCollection)(ID2D1BitmapRenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection);
  HRESULT (STDMETHODCALLTYPE *CreateLinearGradientBrush)(ID2D1BitmapRenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateRadialGradientBrush)(ID2D1BitmapRenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateCompatibleRenderTarget)(ID2D1BitmapRenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget);
  HRESULT (STDMETHODCALLTYPE *CreateLayer)(ID2D1BitmapRenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer);
  HRESULT (STDMETHODCALLTYPE *CreateMesh)(ID2D1BitmapRenderTarget *This, ID2D1Mesh **mesh);
  void (STDMETHODCALLTYPE *DrawLine)(ID2D1BitmapRenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *DrawRectangle)(ID2D1BitmapRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRectangle)(ID2D1BitmapRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawRoundedRectangle)(ID2D1BitmapRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRoundedRectangle)(ID2D1BitmapRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawEllipse)(ID2D1BitmapRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillEllipse)(ID2D1BitmapRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawGeometry)(ID2D1BitmapRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillGeometry)(ID2D1BitmapRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush);
  void (STDMETHODCALLTYPE *FillMesh)(ID2D1BitmapRenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *FillOpacityMask)(ID2D1BitmapRenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawBitmap)(ID2D1BitmapRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawText)(ID2D1BitmapRenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *DrawTextLayout)(ID2D1BitmapRenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options);
  void (STDMETHODCALLTYPE *DrawGlyphRun)(ID2D1BitmapRenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1BitmapRenderTarget *This, const D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1BitmapRenderTarget *This, D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *SetAntialiasMode)(ID2D1BitmapRenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode);
  D2D1_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetAntialiasMode)(ID2D1BitmapRenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextAntialiasMode)(ID2D1BitmapRenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode);
  D2D1_TEXT_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetTextAntialiasMode)(ID2D1BitmapRenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextRenderingParams)(ID2D1BitmapRenderTarget *This, IDWriteRenderingParams *textRenderingParams);
  void (STDMETHODCALLTYPE *GetTextRenderingParams)(ID2D1BitmapRenderTarget *This, IDWriteRenderingParams **textRenderingParams);
  void (STDMETHODCALLTYPE *SetTags)(ID2D1BitmapRenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2);
  void (STDMETHODCALLTYPE *GetTags)(ID2D1BitmapRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *PushLayer)(ID2D1BitmapRenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer);
  void (STDMETHODCALLTYPE *PopLayer)(ID2D1BitmapRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *Flush)(ID2D1BitmapRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *SaveDrawingState)(ID2D1BitmapRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *RestoreDrawingState)(ID2D1BitmapRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *PushAxisAlignedClip)(ID2D1BitmapRenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode);
  void (STDMETHODCALLTYPE *PopAxisAlignedClip)(ID2D1BitmapRenderTarget *This);
  void (STDMETHODCALLTYPE *Clear)(ID2D1BitmapRenderTarget *This, const D2D1_COLOR_F *clearColor);
  void (STDMETHODCALLTYPE *BeginDraw)(ID2D1BitmapRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *EndDraw)(ID2D1BitmapRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  D2D1_PIXEL_FORMAT *(STDMETHODCALLTYPE *GetPixelFormat)(ID2D1BitmapRenderTarget *This, D2D1_PIXEL_FORMAT *__ret);
  void (STDMETHODCALLTYPE *SetDpi)(ID2D1BitmapRenderTarget *This, FLOAT dpiX, FLOAT dpiY);
  void (STDMETHODCALLTYPE *GetDpi)(ID2D1BitmapRenderTarget *This, FLOAT *dpiX, FLOAT *dpiY);
  D2D1_SIZE_F *(STDMETHODCALLTYPE *GetSize)(ID2D1BitmapRenderTarget *This, D2D1_SIZE_F *__ret);
  D2D1_SIZE_U *(STDMETHODCALLTYPE *GetPixelSize)(ID2D1BitmapRenderTarget *This, D2D1_SIZE_U *__ret);
  UINT32 (STDMETHODCALLTYPE *GetMaximumBitmapSize)(ID2D1BitmapRenderTarget *This);
  BOOL (STDMETHODCALLTYPE *IsSupported)(ID2D1BitmapRenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties);
  /* ID2D1BitmapRenderTarget */
  HRESULT (STDMETHODCALLTYPE *GetBitmap)(ID2D1BitmapRenderTarget *This, ID2D1Bitmap **bitmap);
} ID2D1BitmapRenderTargetVtbl;
interface ID2D1BitmapRenderTarget {
  const ID2D1BitmapRenderTargetVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1BitmapRenderTarget_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1BitmapRenderTarget_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1BitmapRenderTarget_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1BitmapRenderTarget_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1BitmapRenderTarget_CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap)
#define ID2D1BitmapRenderTarget_CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap)
#define ID2D1BitmapRenderTarget_CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap) (This)->lpVtbl->CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap)
#define ID2D1BitmapRenderTarget_CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush) (This)->lpVtbl->CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush)
#define ID2D1BitmapRenderTarget_CreateSolidColorBrush(This, color, brushProperties, solidColorBrush) (This)->lpVtbl->CreateSolidColorBrush(This, color, brushProperties, solidColorBrush)
#define ID2D1BitmapRenderTarget_CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection) (This)->lpVtbl->CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection)
#define ID2D1BitmapRenderTarget_CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush) (This)->lpVtbl->CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush)
#define ID2D1BitmapRenderTarget_CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush) (This)->lpVtbl->CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush)
#define ID2D1BitmapRenderTarget_CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget) (This)->lpVtbl->CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget)
#define ID2D1BitmapRenderTarget_CreateLayer(This, size, layer) (This)->lpVtbl->CreateLayer(This, size, layer)
#define ID2D1BitmapRenderTarget_CreateMesh(This, mesh) (This)->lpVtbl->CreateMesh(This, mesh)
#define ID2D1BitmapRenderTarget_DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle)
#define ID2D1BitmapRenderTarget_DrawRectangle(This, rect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRectangle(This, rect, brush, strokeWidth, strokeStyle)
#define ID2D1BitmapRenderTarget_FillRectangle(This, rect, brush) (This)->lpVtbl->FillRectangle(This, rect, brush)
#define ID2D1BitmapRenderTarget_DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle)
#define ID2D1BitmapRenderTarget_FillRoundedRectangle(This, roundedRect, brush) (This)->lpVtbl->FillRoundedRectangle(This, roundedRect, brush)
#define ID2D1BitmapRenderTarget_DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle)
#define ID2D1BitmapRenderTarget_FillEllipse(This, ellipse, brush) (This)->lpVtbl->FillEllipse(This, ellipse, brush)
#define ID2D1BitmapRenderTarget_DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle)
#define ID2D1BitmapRenderTarget_FillGeometry(This, geometry, brush, opacityBrush) (This)->lpVtbl->FillGeometry(This, geometry, brush, opacityBrush)
#define ID2D1BitmapRenderTarget_FillMesh(This, mesh, brush) (This)->lpVtbl->FillMesh(This, mesh, brush)
#define ID2D1BitmapRenderTarget_FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle) (This)->lpVtbl->FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle)
#define ID2D1BitmapRenderTarget_DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle) (This)->lpVtbl->DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle)
#define ID2D1BitmapRenderTarget_DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode) (This)->lpVtbl->DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode)
#define ID2D1BitmapRenderTarget_DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options) (This)->lpVtbl->DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options)
#define ID2D1BitmapRenderTarget_DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode) (This)->lpVtbl->DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode)
#define ID2D1BitmapRenderTarget_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1BitmapRenderTarget_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1BitmapRenderTarget_SetAntialiasMode(This, antialiasMode) (This)->lpVtbl->SetAntialiasMode(This, antialiasMode)
#define ID2D1BitmapRenderTarget_GetAntialiasMode(This) (This)->lpVtbl->GetAntialiasMode(This)
#define ID2D1BitmapRenderTarget_SetTextAntialiasMode(This, textAntialiasMode) (This)->lpVtbl->SetTextAntialiasMode(This, textAntialiasMode)
#define ID2D1BitmapRenderTarget_GetTextAntialiasMode(This) (This)->lpVtbl->GetTextAntialiasMode(This)
#define ID2D1BitmapRenderTarget_SetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->SetTextRenderingParams(This, textRenderingParams)
#define ID2D1BitmapRenderTarget_GetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->GetTextRenderingParams(This, textRenderingParams)
#define ID2D1BitmapRenderTarget_SetTags(This, tag1, tag2) (This)->lpVtbl->SetTags(This, tag1, tag2)
#define ID2D1BitmapRenderTarget_GetTags(This, tag1, tag2) (This)->lpVtbl->GetTags(This, tag1, tag2)
#define ID2D1BitmapRenderTarget_PushLayer(This, layerParameters, layer) (This)->lpVtbl->PushLayer(This, layerParameters, layer)
#define ID2D1BitmapRenderTarget_PopLayer(This) (This)->lpVtbl->PopLayer(This)
#define ID2D1BitmapRenderTarget_Flush(This, tag1, tag2) (This)->lpVtbl->Flush(This, tag1, tag2)
#define ID2D1BitmapRenderTarget_SaveDrawingState(This, drawingStateBlock) (This)->lpVtbl->SaveDrawingState(This, drawingStateBlock)
#define ID2D1BitmapRenderTarget_RestoreDrawingState(This, drawingStateBlock) (This)->lpVtbl->RestoreDrawingState(This, drawingStateBlock)
#define ID2D1BitmapRenderTarget_PushAxisAlignedClip(This, clipRect, antialiasMode) (This)->lpVtbl->PushAxisAlignedClip(This, clipRect, antialiasMode)
#define ID2D1BitmapRenderTarget_PopAxisAlignedClip(This) (This)->lpVtbl->PopAxisAlignedClip(This)
#define ID2D1BitmapRenderTarget_Clear(This, clearColor) (This)->lpVtbl->Clear(This, clearColor)
#define ID2D1BitmapRenderTarget_BeginDraw(This) (This)->lpVtbl->BeginDraw(This)
#define ID2D1BitmapRenderTarget_EndDraw(This, tag1, tag2) (This)->lpVtbl->EndDraw(This, tag1, tag2)
static inline D2D1_PIXEL_FORMAT ID2D1BitmapRenderTarget_GetPixelFormat(ID2D1BitmapRenderTarget *This) {
  D2D1_PIXEL_FORMAT __ret;
  return *This->lpVtbl->GetPixelFormat(This, &__ret);
}
#define ID2D1BitmapRenderTarget_SetDpi(This, dpiX, dpiY) (This)->lpVtbl->SetDpi(This, dpiX, dpiY)
#define ID2D1BitmapRenderTarget_GetDpi(This, dpiX, dpiY) (This)->lpVtbl->GetDpi(This, dpiX, dpiY)
static inline D2D1_SIZE_F ID2D1BitmapRenderTarget_GetSize(ID2D1BitmapRenderTarget *This) {
  D2D1_SIZE_F __ret;
  return *This->lpVtbl->GetSize(This, &__ret);
}
static inline D2D1_SIZE_U ID2D1BitmapRenderTarget_GetPixelSize(ID2D1BitmapRenderTarget *This) {
  D2D1_SIZE_U __ret;
  return *This->lpVtbl->GetPixelSize(This, &__ret);
}
#define ID2D1BitmapRenderTarget_GetMaximumBitmapSize(This) (This)->lpVtbl->GetMaximumBitmapSize(This)
#define ID2D1BitmapRenderTarget_IsSupported(This, renderTargetProperties) (This)->lpVtbl->IsSupported(This, renderTargetProperties)
#define ID2D1BitmapRenderTarget_GetBitmap(This, bitmap) (This)->lpVtbl->GetBitmap(This, bitmap)
#endif
#endif

/* ID2D1HwndRenderTarget */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1HwndRenderTarget : public ID2D1RenderTarget {
  virtual D2D1_WINDOW_STATE STDMETHODCALLTYPE CheckWindowState() = 0;
  virtual HRESULT STDMETHODCALLTYPE Resize(const D2D1_SIZE_U *pixelSize) = 0;
  virtual HWND STDMETHODCALLTYPE GetHwnd() = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1HwndRenderTarget, 0x2cd90698, 0x12e2, 0x11dc, 0x9f, 0xed, 0x00, 0x11, 0x43, 0xa0, 0x55, 0xf9)
#endif
#else
typedef struct ID2D1HwndRenderTargetVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1HwndRenderTarget *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1HwndRenderTarget *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1HwndRenderTarget *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1HwndRenderTarget *This, ID2D1Factory **factory);
  /* ID2D1RenderTarget */
  HRESULT (STDMETHODCALLTYPE *CreateBitmap)(ID2D1HwndRenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromWicBitmap)(ID2D1HwndRenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateSharedBitmap)(ID2D1HwndRenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapBrush)(ID2D1HwndRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush);
  HRESULT (STDMETHODCALLTYPE *CreateSolidColorBrush)(ID2D1HwndRenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush);
  HRESULT (STDMETHODCALLTYPE *CreateGradientStopCollection)(ID2D1HwndRenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection);
  HRESULT (STDMETHODCALLTYPE *CreateLinearGradientBrush)(ID2D1HwndRenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateRadialGradientBrush)(ID2D1HwndRenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateCompatibleRenderTarget)(ID2D1HwndRenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget);
  HRESULT (STDMETHODCALLTYPE *CreateLayer)(ID2D1HwndRenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer);
  HRESULT (STDMETHODCALLTYPE *CreateMesh)(ID2D1HwndRenderTarget *This, ID2D1Mesh **mesh);
  void (STDMETHODCALLTYPE *DrawLine)(ID2D1HwndRenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *DrawRectangle)(ID2D1HwndRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRectangle)(ID2D1HwndRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawRoundedRectangle)(ID2D1HwndRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRoundedRectangle)(ID2D1HwndRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawEllipse)(ID2D1HwndRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillEllipse)(ID2D1HwndRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawGeometry)(ID2D1HwndRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillGeometry)(ID2D1HwndRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush);
  void (STDMETHODCALLTYPE *FillMesh)(ID2D1HwndRenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *FillOpacityMask)(ID2D1HwndRenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawBitmap)(ID2D1HwndRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawText)(ID2D1HwndRenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *DrawTextLayout)(ID2D1HwndRenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options);
  void (STDMETHODCALLTYPE *DrawGlyphRun)(ID2D1HwndRenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1HwndRenderTarget *This, const D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1HwndRenderTarget *This, D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *SetAntialiasMode)(ID2D1HwndRenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode);
  D2D1_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetAntialiasMode)(ID2D1HwndRenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextAntialiasMode)(ID2D1HwndRenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode);
  D2D1_TEXT_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetTextAntialiasMode)(ID2D1HwndRenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextRenderingParams)(ID2D1HwndRenderTarget *This, IDWriteRenderingParams *textRenderingParams);
  void (STDMETHODCALLTYPE *GetTextRenderingParams)(ID2D1HwndRenderTarget *This, IDWriteRenderingParams **textRenderingParams);
  void (STDMETHODCALLTYPE *SetTags)(ID2D1HwndRenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2);
  void (STDMETHODCALLTYPE *GetTags)(ID2D1HwndRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *PushLayer)(ID2D1HwndRenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer);
  void (STDMETHODCALLTYPE *PopLayer)(ID2D1HwndRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *Flush)(ID2D1HwndRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *SaveDrawingState)(ID2D1HwndRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *RestoreDrawingState)(ID2D1HwndRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *PushAxisAlignedClip)(ID2D1HwndRenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode);
  void (STDMETHODCALLTYPE *PopAxisAlignedClip)(ID2D1HwndRenderTarget *This);
  void (STDMETHODCALLTYPE *Clear)(ID2D1HwndRenderTarget *This, const D2D1_COLOR_F *clearColor);
  void (STDMETHODCALLTYPE *BeginDraw)(ID2D1HwndRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *EndDraw)(ID2D1HwndRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  D2D1_PIXEL_FORMAT *(STDMETHODCALLTYPE *GetPixelFormat)(ID2D1HwndRenderTarget *This, D2D1_PIXEL_FORMAT *__ret);
  void (STDMETHODCALLTYPE *SetDpi)(ID2D1HwndRenderTarget *This, FLOAT dpiX, FLOAT dpiY);
  void (STDMETHODCALLTYPE *GetDpi)(ID2D1HwndRenderTarget *This, FLOAT *dpiX, FLOAT *dpiY);
  D2D1_SIZE_F *(STDMETHODCALLTYPE *GetSize)(ID2D1HwndRenderTarget *This, D2D1_SIZE_F *__ret);
  D2D1_SIZE_U *(STDMETHODCALLTYPE *GetPixelSize)(ID2D1HwndRenderTarget *This, D2D1_SIZE_U *__ret);
  UINT32 (STDMETHODCALLTYPE *GetMaximumBitmapSize)(ID2D1HwndRenderTarget *This);
  BOOL (STDMETHODCALLTYPE *IsSupported)(ID2D1HwndRenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties);
  /* ID2D1HwndRenderTarget */
  D2D1_WINDOW_STATE (STDMETHODCALLTYPE *CheckWindowState)(ID2D1HwndRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *Resize)(ID2D1HwndRenderTarget *This, const D2D1_SIZE_U *pixelSize);
  HWND (STDMETHODCALLTYPE *GetHwnd)(ID2D1HwndRenderTarget *This);
} ID2D1HwndRenderTargetVtbl;
interface ID2D1HwndRenderTarget {
  const ID2D1HwndRenderTargetVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1HwndRenderTarget_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1HwndRenderTarget_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1HwndRenderTarget_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1HwndRenderTarget_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1HwndRenderTarget_CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap)
#define ID2D1HwndRenderTarget_CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap)
#define ID2D1HwndRenderTarget_CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap) (This)->lpVtbl->CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap)
#define ID2D1HwndRenderTarget_CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush) (This)->lpVtbl->CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush)
#define ID2D1HwndRenderTarget_CreateSolidColorBrush(This, color, brushProperties, solidColorBrush) (This)->lpVtbl->CreateSolidColorBrush(This, color, brushProperties, solidColorBrush)
#define ID2D1HwndRenderTarget_CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection) (This)->lpVtbl->CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection)
#define ID2D1HwndRenderTarget_CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush) (This)->lpVtbl->CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush)
#define ID2D1HwndRenderTarget_CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush) (This)->lpVtbl->CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush)
#define ID2D1HwndRenderTarget_CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget) (This)->lpVtbl->CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget)
#define ID2D1HwndRenderTarget_CreateLayer(This, size, layer) (This)->lpVtbl->CreateLayer(This, size, layer)
#define ID2D1HwndRenderTarget_CreateMesh(This, mesh) (This)->lpVtbl->CreateMesh(This, mesh)
#define ID2D1HwndRenderTarget_DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle)
#define ID2D1HwndRenderTarget_DrawRectangle(This, rect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRectangle(This, rect, brush, strokeWidth, strokeStyle)
#define ID2D1HwndRenderTarget_FillRectangle(This, rect, brush) (This)->lpVtbl->FillRectangle(This, rect, brush)
#define ID2D1HwndRenderTarget_DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle)
#define ID2D1HwndRenderTarget_FillRoundedRectangle(This, roundedRect, brush) (This)->lpVtbl->FillRoundedRectangle(This, roundedRect, brush)
#define ID2D1HwndRenderTarget_DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle)
#define ID2D1HwndRenderTarget_FillEllipse(This, ellipse, brush) (This)->lpVtbl->FillEllipse(This, ellipse, brush)
#define ID2D1HwndRenderTarget_DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle)
#define ID2D1HwndRenderTarget_FillGeometry(This, geometry, brush, opacityBrush) (This)->lpVtbl->FillGeometry(This, geometry, brush, opacityBrush)
#define ID2D1HwndRenderTarget_FillMesh(This, mesh, brush) (This)->lpVtbl->FillMesh(This, mesh, brush)
#define ID2D1HwndRenderTarget_FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle) (This)->lpVtbl->FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle)
#define ID2D1HwndRenderTarget_DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle) (This)->lpVtbl->DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle)
#define ID2D1HwndRenderTarget_DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode) (This)->lpVtbl->DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode)
#define ID2D1HwndRenderTarget_DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options) (This)->lpVtbl->DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options)
#define ID2D1HwndRenderTarget_DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode) (This)->lpVtbl->DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode)
#define ID2D1HwndRenderTarget_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1HwndRenderTarget_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1HwndRenderTarget_SetAntialiasMode(This, antialiasMode) (This)->lpVtbl->SetAntialiasMode(This, antialiasMode)
#define ID2D1HwndRenderTarget_GetAntialiasMode(This) (This)->lpVtbl->GetAntialiasMode(This)
#define ID2D1HwndRenderTarget_SetTextAntialiasMode(This, textAntialiasMode) (This)->lpVtbl->SetTextAntialiasMode(This, textAntialiasMode)
#define ID2D1HwndRenderTarget_GetTextAntialiasMode(This) (This)->lpVtbl->GetTextAntialiasMode(This)
#define ID2D1HwndRenderTarget_SetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->SetTextRenderingParams(This, textRenderingParams)
#define ID2D1HwndRenderTarget_GetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->GetTextRenderingParams(This, textRenderingParams)
#define ID2D1HwndRenderTarget_SetTags(This, tag1, tag2) (This)->lpVtbl->SetTags(This, tag1, tag2)
#define ID2D1HwndRenderTarget_GetTags(This, tag1, tag2) (This)->lpVtbl->GetTags(This, tag1, tag2)
#define ID2D1HwndRenderTarget_PushLayer(This, layerParameters, layer) (This)->lpVtbl->PushLayer(This, layerParameters, layer)
#define ID2D1HwndRenderTarget_PopLayer(This) (This)->lpVtbl->PopLayer(This)
#define ID2D1HwndRenderTarget_Flush(This, tag1, tag2) (This)->lpVtbl->Flush(This, tag1, tag2)
#define ID2D1HwndRenderTarget_SaveDrawingState(This, drawingStateBlock) (This)->lpVtbl->SaveDrawingState(This, drawingStateBlock)
#define ID2D1HwndRenderTarget_RestoreDrawingState(This, drawingStateBlock) (This)->lpVtbl->RestoreDrawingState(This, drawingStateBlock)
#define ID2D1HwndRenderTarget_PushAxisAlignedClip(This, clipRect, antialiasMode) (This)->lpVtbl->PushAxisAlignedClip(This, clipRect, antialiasMode)
#define ID2D1HwndRenderTarget_PopAxisAlignedClip(This) (This)->lpVtbl->PopAxisAlignedClip(This)
#define ID2D1HwndRenderTarget_Clear(This, clearColor) (This)->lpVtbl->Clear(This, clearColor)
#define ID2D1HwndRenderTarget_BeginDraw(This) (This)->lpVtbl->BeginDraw(This)
#define ID2D1HwndRenderTarget_EndDraw(This, tag1, tag2) (This)->lpVtbl->EndDraw(This, tag1, tag2)
static inline D2D1_PIXEL_FORMAT ID2D1HwndRenderTarget_GetPixelFormat(ID2D1HwndRenderTarget *This) {
  D2D1_PIXEL_FORMAT __ret;
  return *This->lpVtbl->GetPixelFormat(This, &__ret);
}
#define ID2D1HwndRenderTarget_SetDpi(This, dpiX, dpiY) (This)->lpVtbl->SetDpi(This, dpiX, dpiY)
#define ID2D1HwndRenderTarget_GetDpi(This, dpiX, dpiY) (This)->lpVtbl->GetDpi(This, dpiX, dpiY)
static inline D2D1_SIZE_F ID2D1HwndRenderTarget_GetSize(ID2D1HwndRenderTarget *This) {
  D2D1_SIZE_F __ret;
  return *This->lpVtbl->GetSize(This, &__ret);
}
static inline D2D1_SIZE_U ID2D1HwndRenderTarget_GetPixelSize(ID2D1HwndRenderTarget *This) {
  D2D1_SIZE_U __ret;
  return *This->lpVtbl->GetPixelSize(This, &__ret);
}
#define ID2D1HwndRenderTarget_GetMaximumBitmapSize(This) (This)->lpVtbl->GetMaximumBitmapSize(This)
#define ID2D1HwndRenderTarget_IsSupported(This, renderTargetProperties) (This)->lpVtbl->IsSupported(This, renderTargetProperties)
#define ID2D1HwndRenderTarget_CheckWindowState(This) (This)->lpVtbl->CheckWindowState(This)
#define ID2D1HwndRenderTarget_Resize(This, pixelSize) (This)->lpVtbl->Resize(This, pixelSize)
#define ID2D1HwndRenderTarget_GetHwnd(This) (This)->lpVtbl->GetHwnd(This)
#endif
#endif

/* ID2D1GdiInteropRenderTarget */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1GdiInteropRenderTarget : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetDC(D2D1_DC_INITIALIZE_MODE mode, HDC *hdc) = 0;
  virtual HRESULT STDMETHODCALLTYPE ReleaseDC(const RECT *update) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1GdiInteropRenderTarget, 0xe0db51c3, 0x6f77, 0x4bae, 0xb3, 0xd5, 0xe4, 0x75, 0x09, 0xb3, 0x58, 0x38)
#endif
#else
typedef struct ID2D1GdiInteropRenderTargetVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1GdiInteropRenderTarget *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1GdiInteropRenderTarget *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1GdiInteropRenderTarget *This);
  /* ID2D1GdiInteropRenderTarget */
  HRESULT (STDMETHODCALLTYPE *GetDC)(ID2D1GdiInteropRenderTarget *This, D2D1_DC_INITIALIZE_MODE mode, HDC *hdc);
  HRESULT (STDMETHODCALLTYPE *ReleaseDC)(ID2D1GdiInteropRenderTarget *This, const RECT *update);
} ID2D1GdiInteropRenderTargetVtbl;
interface ID2D1GdiInteropRenderTarget {
  const ID2D1GdiInteropRenderTargetVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1GdiInteropRenderTarget_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1GdiInteropRenderTarget_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1GdiInteropRenderTarget_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1GdiInteropRenderTarget_GetDC(This, mode, hdc) (This)->lpVtbl->GetDC(This, mode, hdc)
#define ID2D1GdiInteropRenderTarget_ReleaseDC(This, update) (This)->lpVtbl->ReleaseDC(This, update)
#endif
#endif

/* ID2D1DCRenderTarget */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1DCRenderTarget : public ID2D1RenderTarget {
  virtual HRESULT STDMETHODCALLTYPE BindDC(const HDC hDC, const RECT *pSubRect) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1DCRenderTarget, 0x1c51bc64, 0xde61, 0x46fd, 0x98, 0x99, 0x63, 0xa5, 0xd8, 0xf0, 0x39, 0x50)
#endif
#else
typedef struct ID2D1DCRenderTargetVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1DCRenderTarget *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1DCRenderTarget *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1DCRenderTarget *This);
  /* ID2D1Resource */
  void (STDMETHODCALLTYPE *GetFactory)(ID2D1DCRenderTarget *This, ID2D1Factory **factory);
  /* ID2D1RenderTarget */
  HRESULT (STDMETHODCALLTYPE *CreateBitmap)(ID2D1DCRenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromWicBitmap)(ID2D1DCRenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateSharedBitmap)(ID2D1DCRenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapBrush)(ID2D1DCRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush);
  HRESULT (STDMETHODCALLTYPE *CreateSolidColorBrush)(ID2D1DCRenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush);
  HRESULT (STDMETHODCALLTYPE *CreateGradientStopCollection)(ID2D1DCRenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection);
  HRESULT (STDMETHODCALLTYPE *CreateLinearGradientBrush)(ID2D1DCRenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateRadialGradientBrush)(ID2D1DCRenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush);
  HRESULT (STDMETHODCALLTYPE *CreateCompatibleRenderTarget)(ID2D1DCRenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget);
  HRESULT (STDMETHODCALLTYPE *CreateLayer)(ID2D1DCRenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer);
  HRESULT (STDMETHODCALLTYPE *CreateMesh)(ID2D1DCRenderTarget *This, ID2D1Mesh **mesh);
  void (STDMETHODCALLTYPE *DrawLine)(ID2D1DCRenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *DrawRectangle)(ID2D1DCRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRectangle)(ID2D1DCRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawRoundedRectangle)(ID2D1DCRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillRoundedRectangle)(ID2D1DCRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawEllipse)(ID2D1DCRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillEllipse)(ID2D1DCRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *DrawGeometry)(ID2D1DCRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle);
  void (STDMETHODCALLTYPE *FillGeometry)(ID2D1DCRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush);
  void (STDMETHODCALLTYPE *FillMesh)(ID2D1DCRenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush);
  void (STDMETHODCALLTYPE *FillOpacityMask)(ID2D1DCRenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawBitmap)(ID2D1DCRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle);
  void (STDMETHODCALLTYPE *DrawText)(ID2D1DCRenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *DrawTextLayout)(ID2D1DCRenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options);
  void (STDMETHODCALLTYPE *DrawGlyphRun)(ID2D1DCRenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode);
  void (STDMETHODCALLTYPE *SetTransform)(ID2D1DCRenderTarget *This, const D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *GetTransform)(ID2D1DCRenderTarget *This, D2D1_MATRIX_3X2_F *transform);
  void (STDMETHODCALLTYPE *SetAntialiasMode)(ID2D1DCRenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode);
  D2D1_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetAntialiasMode)(ID2D1DCRenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextAntialiasMode)(ID2D1DCRenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode);
  D2D1_TEXT_ANTIALIAS_MODE (STDMETHODCALLTYPE *GetTextAntialiasMode)(ID2D1DCRenderTarget *This);
  void (STDMETHODCALLTYPE *SetTextRenderingParams)(ID2D1DCRenderTarget *This, IDWriteRenderingParams *textRenderingParams);
  void (STDMETHODCALLTYPE *GetTextRenderingParams)(ID2D1DCRenderTarget *This, IDWriteRenderingParams **textRenderingParams);
  void (STDMETHODCALLTYPE *SetTags)(ID2D1DCRenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2);
  void (STDMETHODCALLTYPE *GetTags)(ID2D1DCRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *PushLayer)(ID2D1DCRenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer);
  void (STDMETHODCALLTYPE *PopLayer)(ID2D1DCRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *Flush)(ID2D1DCRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  void (STDMETHODCALLTYPE *SaveDrawingState)(ID2D1DCRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *RestoreDrawingState)(ID2D1DCRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock);
  void (STDMETHODCALLTYPE *PushAxisAlignedClip)(ID2D1DCRenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode);
  void (STDMETHODCALLTYPE *PopAxisAlignedClip)(ID2D1DCRenderTarget *This);
  void (STDMETHODCALLTYPE *Clear)(ID2D1DCRenderTarget *This, const D2D1_COLOR_F *clearColor);
  void (STDMETHODCALLTYPE *BeginDraw)(ID2D1DCRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *EndDraw)(ID2D1DCRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2);
  D2D1_PIXEL_FORMAT *(STDMETHODCALLTYPE *GetPixelFormat)(ID2D1DCRenderTarget *This, D2D1_PIXEL_FORMAT *__ret);
  void (STDMETHODCALLTYPE *SetDpi)(ID2D1DCRenderTarget *This, FLOAT dpiX, FLOAT dpiY);
  void (STDMETHODCALLTYPE *GetDpi)(ID2D1DCRenderTarget *This, FLOAT *dpiX, FLOAT *dpiY);
  D2D1_SIZE_F *(STDMETHODCALLTYPE *GetSize)(ID2D1DCRenderTarget *This, D2D1_SIZE_F *__ret);
  D2D1_SIZE_U *(STDMETHODCALLTYPE *GetPixelSize)(ID2D1DCRenderTarget *This, D2D1_SIZE_U *__ret);
  UINT32 (STDMETHODCALLTYPE *GetMaximumBitmapSize)(ID2D1DCRenderTarget *This);
  BOOL (STDMETHODCALLTYPE *IsSupported)(ID2D1DCRenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties);
  /* ID2D1DCRenderTarget */
  HRESULT (STDMETHODCALLTYPE *BindDC)(ID2D1DCRenderTarget *This, const HDC hDC, const RECT *pSubRect);
} ID2D1DCRenderTargetVtbl;
interface ID2D1DCRenderTarget {
  const ID2D1DCRenderTargetVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1DCRenderTarget_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1DCRenderTarget_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1DCRenderTarget_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1DCRenderTarget_GetFactory(This, factory) (This)->lpVtbl->GetFactory(This, factory)
#define ID2D1DCRenderTarget_CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmap(This, size, srcData, pitch, bitmapProperties, bitmap)
#define ID2D1DCRenderTarget_CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap) (This)->lpVtbl->CreateBitmapFromWicBitmap(This, wicBitmapSource, bitmapProperties, bitmap)
#define ID2D1DCRenderTarget_CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap) (This)->lpVtbl->CreateSharedBitmap(This, riid, data, bitmapProperties, bitmap)
#define ID2D1DCRenderTarget_CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush) (This)->lpVtbl->CreateBitmapBrush(This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush)
#define ID2D1DCRenderTarget_CreateSolidColorBrush(This, color, brushProperties, solidColorBrush) (This)->lpVtbl->CreateSolidColorBrush(This, color, brushProperties, solidColorBrush)
#define ID2D1DCRenderTarget_CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection) (This)->lpVtbl->CreateGradientStopCollection(This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection)
#define ID2D1DCRenderTarget_CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush) (This)->lpVtbl->CreateLinearGradientBrush(This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush)
#define ID2D1DCRenderTarget_CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush) (This)->lpVtbl->CreateRadialGradientBrush(This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush)
#define ID2D1DCRenderTarget_CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget) (This)->lpVtbl->CreateCompatibleRenderTarget(This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget)
#define ID2D1DCRenderTarget_CreateLayer(This, size, layer) (This)->lpVtbl->CreateLayer(This, size, layer)
#define ID2D1DCRenderTarget_CreateMesh(This, mesh) (This)->lpVtbl->CreateMesh(This, mesh)
#define ID2D1DCRenderTarget_DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawLine(This, point0, point1, brush, strokeWidth, strokeStyle)
#define ID2D1DCRenderTarget_DrawRectangle(This, rect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRectangle(This, rect, brush, strokeWidth, strokeStyle)
#define ID2D1DCRenderTarget_FillRectangle(This, rect, brush) (This)->lpVtbl->FillRectangle(This, rect, brush)
#define ID2D1DCRenderTarget_DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawRoundedRectangle(This, roundedRect, brush, strokeWidth, strokeStyle)
#define ID2D1DCRenderTarget_FillRoundedRectangle(This, roundedRect, brush) (This)->lpVtbl->FillRoundedRectangle(This, roundedRect, brush)
#define ID2D1DCRenderTarget_DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawEllipse(This, ellipse, brush, strokeWidth, strokeStyle)
#define ID2D1DCRenderTarget_FillEllipse(This, ellipse, brush) (This)->lpVtbl->FillEllipse(This, ellipse, brush)
#define ID2D1DCRenderTarget_DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle) (This)->lpVtbl->DrawGeometry(This, geometry, brush, strokeWidth, strokeStyle)
#define ID2D1DCRenderTarget_FillGeometry(This, geometry, brush, opacityBrush) (This)->lpVtbl->FillGeometry(This, geometry, brush, opacityBrush)
#define ID2D1DCRenderTarget_FillMesh(This, mesh, brush) (This)->lpVtbl->FillMesh(This, mesh, brush)
#define ID2D1DCRenderTarget_FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle) (This)->lpVtbl->FillOpacityMask(This, opacityMask, brush, content, destinationRectangle, sourceRectangle)
#define ID2D1DCRenderTarget_DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle) (This)->lpVtbl->DrawBitmap(This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle)
#define ID2D1DCRenderTarget_DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode) (This)->lpVtbl->DrawText(This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode)
#define ID2D1DCRenderTarget_DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options) (This)->lpVtbl->DrawTextLayout(This, origin, textLayout, defaultForegroundBrush, options)
#define ID2D1DCRenderTarget_DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode) (This)->lpVtbl->DrawGlyphRun(This, baselineOrigin, glyphRun, foregroundBrush, measuringMode)
#define ID2D1DCRenderTarget_SetTransform(This, transform) (This)->lpVtbl->SetTransform(This, transform)
#define ID2D1DCRenderTarget_GetTransform(This, transform) (This)->lpVtbl->GetTransform(This, transform)
#define ID2D1DCRenderTarget_SetAntialiasMode(This, antialiasMode) (This)->lpVtbl->SetAntialiasMode(This, antialiasMode)
#define ID2D1DCRenderTarget_GetAntialiasMode(This) (This)->lpVtbl->GetAntialiasMode(This)
#define ID2D1DCRenderTarget_SetTextAntialiasMode(This, textAntialiasMode) (This)->lpVtbl->SetTextAntialiasMode(This, textAntialiasMode)
#define ID2D1DCRenderTarget_GetTextAntialiasMode(This) (This)->lpVtbl->GetTextAntialiasMode(This)
#define ID2D1DCRenderTarget_SetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->SetTextRenderingParams(This, textRenderingParams)
#define ID2D1DCRenderTarget_GetTextRenderingParams(This, textRenderingParams) (This)->lpVtbl->GetTextRenderingParams(This, textRenderingParams)
#define ID2D1DCRenderTarget_SetTags(This, tag1, tag2) (This)->lpVtbl->SetTags(This, tag1, tag2)
#define ID2D1DCRenderTarget_GetTags(This, tag1, tag2) (This)->lpVtbl->GetTags(This, tag1, tag2)
#define ID2D1DCRenderTarget_PushLayer(This, layerParameters, layer) (This)->lpVtbl->PushLayer(This, layerParameters, layer)
#define ID2D1DCRenderTarget_PopLayer(This) (This)->lpVtbl->PopLayer(This)
#define ID2D1DCRenderTarget_Flush(This, tag1, tag2) (This)->lpVtbl->Flush(This, tag1, tag2)
#define ID2D1DCRenderTarget_SaveDrawingState(This, drawingStateBlock) (This)->lpVtbl->SaveDrawingState(This, drawingStateBlock)
#define ID2D1DCRenderTarget_RestoreDrawingState(This, drawingStateBlock) (This)->lpVtbl->RestoreDrawingState(This, drawingStateBlock)
#define ID2D1DCRenderTarget_PushAxisAlignedClip(This, clipRect, antialiasMode) (This)->lpVtbl->PushAxisAlignedClip(This, clipRect, antialiasMode)
#define ID2D1DCRenderTarget_PopAxisAlignedClip(This) (This)->lpVtbl->PopAxisAlignedClip(This)
#define ID2D1DCRenderTarget_Clear(This, clearColor) (This)->lpVtbl->Clear(This, clearColor)
#define ID2D1DCRenderTarget_BeginDraw(This) (This)->lpVtbl->BeginDraw(This)
#define ID2D1DCRenderTarget_EndDraw(This, tag1, tag2) (This)->lpVtbl->EndDraw(This, tag1, tag2)
static inline D2D1_PIXEL_FORMAT ID2D1DCRenderTarget_GetPixelFormat(ID2D1DCRenderTarget *This) {
  D2D1_PIXEL_FORMAT __ret;
  return *This->lpVtbl->GetPixelFormat(This, &__ret);
}
#define ID2D1DCRenderTarget_SetDpi(This, dpiX, dpiY) (This)->lpVtbl->SetDpi(This, dpiX, dpiY)
#define ID2D1DCRenderTarget_GetDpi(This, dpiX, dpiY) (This)->lpVtbl->GetDpi(This, dpiX, dpiY)
static inline D2D1_SIZE_F ID2D1DCRenderTarget_GetSize(ID2D1DCRenderTarget *This) {
  D2D1_SIZE_F __ret;
  return *This->lpVtbl->GetSize(This, &__ret);
}
static inline D2D1_SIZE_U ID2D1DCRenderTarget_GetPixelSize(ID2D1DCRenderTarget *This) {
  D2D1_SIZE_U __ret;
  return *This->lpVtbl->GetPixelSize(This, &__ret);
}
#define ID2D1DCRenderTarget_GetMaximumBitmapSize(This) (This)->lpVtbl->GetMaximumBitmapSize(This)
#define ID2D1DCRenderTarget_IsSupported(This, renderTargetProperties) (This)->lpVtbl->IsSupported(This, renderTargetProperties)
#define ID2D1DCRenderTarget_BindDC(This, hDC, pSubRect) (This)->lpVtbl->BindDC(This, hDC, pSubRect)
#endif
#endif

/* ID2D1Factory */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ID2D1Factory : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE ReloadSystemMetrics() = 0;
  virtual void STDMETHODCALLTYPE GetDesktopDpi(FLOAT *dpiX, FLOAT *dpiY) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateRectangleGeometry(const D2D1_RECT_F *rectangle, ID2D1RectangleGeometry **rectangleGeometry) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateRoundedRectangleGeometry(const D2D1_ROUNDED_RECT *roundedRectangle, ID2D1RoundedRectangleGeometry **roundedRectangleGeometry) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateEllipseGeometry(const D2D1_ELLIPSE *ellipse, ID2D1EllipseGeometry **ellipseGeometry) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateGeometryGroup(D2D1_FILL_MODE fillMode, ID2D1Geometry **geometries, UINT32 geometriesCount, ID2D1GeometryGroup **geometryGroup) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateTransformedGeometry(ID2D1Geometry *sourceGeometry, const D2D1_MATRIX_3X2_F *transform, ID2D1TransformedGeometry **transformedGeometry) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreatePathGeometry(ID2D1PathGeometry **pathGeometry) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateStrokeStyle(const D2D1_STROKE_STYLE_PROPERTIES *strokeStyleProperties, const FLOAT *dashes, UINT32 dashesCount, ID2D1StrokeStyle **strokeStyle) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateDrawingStateBlock(const D2D1_DRAWING_STATE_DESCRIPTION *drawingStateDescription, IDWriteRenderingParams *textRenderingParams, ID2D1DrawingStateBlock **drawingStateBlock) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateWicBitmapRenderTarget(IWICBitmap *target, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1RenderTarget **renderTarget) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateHwndRenderTarget(const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, const D2D1_HWND_RENDER_TARGET_PROPERTIES *hwndRenderTargetProperties, ID2D1HwndRenderTarget **hwndRenderTarget) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateDxgiSurfaceRenderTarget(IDXGISurface *dxgiSurface, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1RenderTarget **renderTarget) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateDCRenderTarget(const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1DCRenderTarget **dcRenderTarget) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ID2D1Factory, 0x06152247, 0x6f50, 0x465a, 0x92, 0x45, 0x11, 0x8b, 0xfd, 0x3b, 0x60, 0x07)
#endif
#else
typedef struct ID2D1FactoryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ID2D1Factory *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ID2D1Factory *This);
  ULONG (STDMETHODCALLTYPE *Release)(ID2D1Factory *This);
  /* ID2D1Factory */
  HRESULT (STDMETHODCALLTYPE *ReloadSystemMetrics)(ID2D1Factory *This);
  void (STDMETHODCALLTYPE *GetDesktopDpi)(ID2D1Factory *This, FLOAT *dpiX, FLOAT *dpiY);
  HRESULT (STDMETHODCALLTYPE *CreateRectangleGeometry)(ID2D1Factory *This, const D2D1_RECT_F *rectangle, ID2D1RectangleGeometry **rectangleGeometry);
  HRESULT (STDMETHODCALLTYPE *CreateRoundedRectangleGeometry)(ID2D1Factory *This, const D2D1_ROUNDED_RECT *roundedRectangle, ID2D1RoundedRectangleGeometry **roundedRectangleGeometry);
  HRESULT (STDMETHODCALLTYPE *CreateEllipseGeometry)(ID2D1Factory *This, const D2D1_ELLIPSE *ellipse, ID2D1EllipseGeometry **ellipseGeometry);
  HRESULT (STDMETHODCALLTYPE *CreateGeometryGroup)(ID2D1Factory *This, D2D1_FILL_MODE fillMode, ID2D1Geometry **geometries, UINT32 geometriesCount, ID2D1GeometryGroup **geometryGroup);
  HRESULT (STDMETHODCALLTYPE *CreateTransformedGeometry)(ID2D1Factory *This, ID2D1Geometry *sourceGeometry, const D2D1_MATRIX_3X2_F *transform, ID2D1TransformedGeometry **transformedGeometry);
  HRESULT (STDMETHODCALLTYPE *CreatePathGeometry)(ID2D1Factory *This, ID2D1PathGeometry **pathGeometry);
  HRESULT (STDMETHODCALLTYPE *CreateStrokeStyle)(ID2D1Factory *This, const D2D1_STROKE_STYLE_PROPERTIES *strokeStyleProperties, const FLOAT *dashes, UINT32 dashesCount, ID2D1StrokeStyle **strokeStyle);
  HRESULT (STDMETHODCALLTYPE *CreateDrawingStateBlock)(ID2D1Factory *This, const D2D1_DRAWING_STATE_DESCRIPTION *drawingStateDescription, IDWriteRenderingParams *textRenderingParams, ID2D1DrawingStateBlock **drawingStateBlock);
  HRESULT (STDMETHODCALLTYPE *CreateWicBitmapRenderTarget)(ID2D1Factory *This, IWICBitmap *target, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1RenderTarget **renderTarget);
  HRESULT (STDMETHODCALLTYPE *CreateHwndRenderTarget)(ID2D1Factory *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, const D2D1_HWND_RENDER_TARGET_PROPERTIES *hwndRenderTargetProperties, ID2D1HwndRenderTarget **hwndRenderTarget);
  HRESULT (STDMETHODCALLTYPE *CreateDxgiSurfaceRenderTarget)(ID2D1Factory *This, IDXGISurface *dxgiSurface, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1RenderTarget **renderTarget);
  HRESULT (STDMETHODCALLTYPE *CreateDCRenderTarget)(ID2D1Factory *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1DCRenderTarget **dcRenderTarget);
} ID2D1FactoryVtbl;
interface ID2D1Factory {
  const ID2D1FactoryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ID2D1Factory_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ID2D1Factory_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ID2D1Factory_Release(This) (This)->lpVtbl->Release(This)
#define ID2D1Factory_ReloadSystemMetrics(This) (This)->lpVtbl->ReloadSystemMetrics(This)
#define ID2D1Factory_GetDesktopDpi(This, dpiX, dpiY) (This)->lpVtbl->GetDesktopDpi(This, dpiX, dpiY)
#define ID2D1Factory_CreateRectangleGeometry(This, rectangle, rectangleGeometry) (This)->lpVtbl->CreateRectangleGeometry(This, rectangle, rectangleGeometry)
#define ID2D1Factory_CreateRoundedRectangleGeometry(This, roundedRectangle, roundedRectangleGeometry) (This)->lpVtbl->CreateRoundedRectangleGeometry(This, roundedRectangle, roundedRectangleGeometry)
#define ID2D1Factory_CreateEllipseGeometry(This, ellipse, ellipseGeometry) (This)->lpVtbl->CreateEllipseGeometry(This, ellipse, ellipseGeometry)
#define ID2D1Factory_CreateGeometryGroup(This, fillMode, geometries, geometriesCount, geometryGroup) (This)->lpVtbl->CreateGeometryGroup(This, fillMode, geometries, geometriesCount, geometryGroup)
#define ID2D1Factory_CreateTransformedGeometry(This, sourceGeometry, transform, transformedGeometry) (This)->lpVtbl->CreateTransformedGeometry(This, sourceGeometry, transform, transformedGeometry)
#define ID2D1Factory_CreatePathGeometry(This, pathGeometry) (This)->lpVtbl->CreatePathGeometry(This, pathGeometry)
#define ID2D1Factory_CreateStrokeStyle(This, strokeStyleProperties, dashes, dashesCount, strokeStyle) (This)->lpVtbl->CreateStrokeStyle(This, strokeStyleProperties, dashes, dashesCount, strokeStyle)
#define ID2D1Factory_CreateDrawingStateBlock(This, drawingStateDescription, textRenderingParams, drawingStateBlock) (This)->lpVtbl->CreateDrawingStateBlock(This, drawingStateDescription, textRenderingParams, drawingStateBlock)
#define ID2D1Factory_CreateWicBitmapRenderTarget(This, target, renderTargetProperties, renderTarget) (This)->lpVtbl->CreateWicBitmapRenderTarget(This, target, renderTargetProperties, renderTarget)
#define ID2D1Factory_CreateHwndRenderTarget(This, renderTargetProperties, hwndRenderTargetProperties, hwndRenderTarget) (This)->lpVtbl->CreateHwndRenderTarget(This, renderTargetProperties, hwndRenderTargetProperties, hwndRenderTarget)
#define ID2D1Factory_CreateDxgiSurfaceRenderTarget(This, dxgiSurface, renderTargetProperties, renderTarget) (This)->lpVtbl->CreateDxgiSurfaceRenderTarget(This, dxgiSurface, renderTargetProperties, renderTarget)
#define ID2D1Factory_CreateDCRenderTarget(This, renderTargetProperties, dcRenderTarget) (This)->lpVtbl->CreateDCRenderTarget(This, renderTargetProperties, dcRenderTarget)
#endif
#endif

/* END GENERATED INTERFACES */

#ifdef __cplusplus
extern "C" {
#endif

/* The functions of d2d1.dll. On Windows, softgfx does not define these
 * names, so that a program can also link d2d1.dll: use the Sgfx
 * functions of sgfx_d2d.h. On the other systems, libsgfx-d2d.a defines
 * them. */
HRESULT WINAPI D2D1CreateFactory(D2D1_FACTORY_TYPE factoryType, REFIID riid,
                                 const D2D1_FACTORY_OPTIONS *pFactoryOptions, void **ppIFactory);
void WINAPI D2D1MakeRotateMatrix(FLOAT angle, D2D1_POINT_2F center, D2D1_MATRIX_3X2_F *matrix);
void WINAPI D2D1MakeSkewMatrix(FLOAT angleX, FLOAT angleY, D2D1_POINT_2F center,
                               D2D1_MATRIX_3X2_F *matrix);
BOOL WINAPI D2D1IsMatrixInvertible(const D2D1_MATRIX_3X2_F *matrix);
BOOL WINAPI D2D1InvertMatrix(D2D1_MATRIX_3X2_F *matrix);

#ifdef __cplusplus
}
#endif

#endif /* SGFX_D2D1_H */
