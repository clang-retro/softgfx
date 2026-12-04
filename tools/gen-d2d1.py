#!/usr/bin/env python3
"""gen-d2d1.py - writes the interface part of include/d2d1.h and
include/dwrite.h from the interface lists in this file.

Each interface has a C++ declaration (a class with pure virtual
functions) and a C declaration (a vtable structure and the macros
IFoo_Method). This script writes the two, so that they agree.

A method whose type starts with '&' gives a structure. It has a hidden
pointer to the result after This, as in the Microsoft C++ ABI: the
vtable entry is 'T *Method(This, T *__ret, ...)'. In C++, an inline
function gives the structure by value. In C, a static inline function
IFoo_Method gives it by value.

A parameter can have a default value ('FLOAT w = 1.0f'). Only C++ uses
the default value.

Run it from the root of softgfx:  python3 tools/gen-d2d1.py

Part of clang-retro softgfx.
SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""

import re
import sys

UNKNOWN = ("IUnknown", None, None, [
    "HRESULT QueryInterface(REFIID riid, void **ppvObject)",
    "ULONG AddRef()",
    "ULONG Release()",
])

M = "const D2D1_MATRIX_3X2_F *"

D2D1 = [
    ("ID2D1Resource", "IUnknown", "2cd90691-12e2-11dc-9fed-001143a055f9", [
        "void GetFactory(ID2D1Factory **factory)",
    ]),
    ("ID2D1Image", "ID2D1Resource", "65019f75-8da2-497c-b32c-dfa34e48ede6", []),
    ("ID2D1Bitmap", "ID2D1Image", "a2296057-ea42-4099-983b-539fb6505426", [
        "&D2D1_SIZE_F GetSize()",
        "&D2D1_SIZE_U GetPixelSize()",
        "&D2D1_PIXEL_FORMAT GetPixelFormat()",
        "void GetDpi(FLOAT *dpiX, FLOAT *dpiY)",
        "HRESULT CopyFromBitmap(const D2D1_POINT_2U *destPoint, ID2D1Bitmap *bitmap, "
        "const D2D1_RECT_U *srcRect)",
        "HRESULT CopyFromRenderTarget(const D2D1_POINT_2U *destPoint, ID2D1RenderTarget *renderTarget, "
        "const D2D1_RECT_U *srcRect)",
        "HRESULT CopyFromMemory(const D2D1_RECT_U *dstRect, const void *srcData, UINT32 pitch)",
    ]),
    ("ID2D1GradientStopCollection", "ID2D1Resource", "2cd906a7-12e2-11dc-9fed-001143a055f9", [
        "UINT32 GetGradientStopCount()",
        "void GetGradientStops(D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount)",
        "D2D1_GAMMA GetColorInterpolationGamma()",
        "D2D1_EXTEND_MODE GetExtendMode()",
    ]),
    ("ID2D1Brush", "ID2D1Resource", "2cd906a8-12e2-11dc-9fed-001143a055f9", [
        "void SetOpacity(FLOAT opacity)",
        "void SetTransform(" + M + "transform)",
        "FLOAT GetOpacity()",
        "void GetTransform(D2D1_MATRIX_3X2_F *transform)",
    ]),
    ("ID2D1BitmapBrush", "ID2D1Brush", "2cd906aa-12e2-11dc-9fed-001143a055f9", [
        "void SetExtendModeX(D2D1_EXTEND_MODE extendModeX)",
        "void SetExtendModeY(D2D1_EXTEND_MODE extendModeY)",
        "void SetInterpolationMode(D2D1_BITMAP_INTERPOLATION_MODE interpolationMode)",
        "void SetBitmap(ID2D1Bitmap *bitmap)",
        "D2D1_EXTEND_MODE GetExtendModeX()",
        "D2D1_EXTEND_MODE GetExtendModeY()",
        "D2D1_BITMAP_INTERPOLATION_MODE GetInterpolationMode()",
        "void GetBitmap(ID2D1Bitmap **bitmap)",
    ]),
    ("ID2D1SolidColorBrush", "ID2D1Brush", "2cd906a9-12e2-11dc-9fed-001143a055f9", [
        "void SetColor(const D2D1_COLOR_F *color)",
        "&D2D1_COLOR_F GetColor()",
    ]),
    ("ID2D1LinearGradientBrush", "ID2D1Brush", "2cd906ab-12e2-11dc-9fed-001143a055f9", [
        "void SetStartPoint(D2D1_POINT_2F startPoint)",
        "void SetEndPoint(D2D1_POINT_2F endPoint)",
        "&D2D1_POINT_2F GetStartPoint()",
        "&D2D1_POINT_2F GetEndPoint()",
        "void GetGradientStopCollection(ID2D1GradientStopCollection **gradientStopCollection)",
    ]),
    ("ID2D1RadialGradientBrush", "ID2D1Brush", "2cd906ac-12e2-11dc-9fed-001143a055f9", [
        "void SetCenter(D2D1_POINT_2F center)",
        "void SetGradientOriginOffset(D2D1_POINT_2F gradientOriginOffset)",
        "void SetRadiusX(FLOAT radiusX)",
        "void SetRadiusY(FLOAT radiusY)",
        "&D2D1_POINT_2F GetCenter()",
        "&D2D1_POINT_2F GetGradientOriginOffset()",
        "FLOAT GetRadiusX()",
        "FLOAT GetRadiusY()",
        "void GetGradientStopCollection(ID2D1GradientStopCollection **gradientStopCollection)",
    ]),
    ("ID2D1StrokeStyle", "ID2D1Resource", "2cd9069d-12e2-11dc-9fed-001143a055f9", [
        "D2D1_CAP_STYLE GetStartCap()",
        "D2D1_CAP_STYLE GetEndCap()",
        "D2D1_CAP_STYLE GetDashCap()",
        "FLOAT GetMiterLimit()",
        "D2D1_LINE_JOIN GetLineJoin()",
        "FLOAT GetDashOffset()",
        "D2D1_DASH_STYLE GetDashStyle()",
        "UINT32 GetDashesCount()",
        "void GetDashes(FLOAT *dashes, UINT32 dashesCount)",
    ]),
    ("ID2D1Geometry", "ID2D1Resource", "2cd906a1-12e2-11dc-9fed-001143a055f9", [
        "HRESULT GetBounds(" + M + "worldTransform, D2D1_RECT_F *bounds)",
        "HRESULT GetWidenedBounds(FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, " + M +
        "worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds)",
        "HRESULT StrokeContainsPoint(D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, " +
        M + "worldTransform, FLOAT flatteningTolerance, BOOL *contains)",
        "HRESULT FillContainsPoint(D2D1_POINT_2F point, " + M +
        "worldTransform, FLOAT flatteningTolerance, BOOL *contains)",
        "HRESULT CompareWithGeometry(ID2D1Geometry *inputGeometry, " + M +
        "inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation)",
        "HRESULT Simplify(D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, " + M +
        "worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink)",
        "HRESULT Tessellate(" + M + "worldTransform, FLOAT flatteningTolerance, "
        "ID2D1TessellationSink *tessellationSink)",
        "HRESULT CombineWithGeometry(ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, " + M +
        "inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink)",
        "HRESULT Outline(" + M + "worldTransform, FLOAT flatteningTolerance, "
        "ID2D1SimplifiedGeometrySink *geometrySink)",
        "HRESULT ComputeArea(" + M + "worldTransform, FLOAT flatteningTolerance, FLOAT *area)",
        "HRESULT ComputeLength(" + M + "worldTransform, FLOAT flatteningTolerance, FLOAT *length)",
        "HRESULT ComputePointAtLength(FLOAT length, " + M + "worldTransform, FLOAT flatteningTolerance, "
        "D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector)",
        "HRESULT Widen(FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, " + M +
        "worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink)",
    ]),
    ("ID2D1RectangleGeometry", "ID2D1Geometry", "2cd906a2-12e2-11dc-9fed-001143a055f9", [
        "void GetRect(D2D1_RECT_F *rect)",
    ]),
    ("ID2D1RoundedRectangleGeometry", "ID2D1Geometry", "2cd906a3-12e2-11dc-9fed-001143a055f9", [
        "void GetRoundedRect(D2D1_ROUNDED_RECT *roundedRect)",
    ]),
    ("ID2D1EllipseGeometry", "ID2D1Geometry", "2cd906a4-12e2-11dc-9fed-001143a055f9", [
        "void GetEllipse(D2D1_ELLIPSE *ellipse)",
    ]),
    ("ID2D1GeometryGroup", "ID2D1Geometry", "2cd906a6-12e2-11dc-9fed-001143a055f9", [
        "D2D1_FILL_MODE GetFillMode()",
        "UINT32 GetSourceGeometryCount()",
        "void GetSourceGeometries(ID2D1Geometry **geometries, UINT32 geometriesCount)",
    ]),
    ("ID2D1TransformedGeometry", "ID2D1Geometry", "2cd906bb-12e2-11dc-9fed-001143a055f9", [
        "void GetSourceGeometry(ID2D1Geometry **sourceGeometry)",
        "void GetTransform(D2D1_MATRIX_3X2_F *transform)",
    ]),
    ("ID2D1SimplifiedGeometrySink", "IUnknown", "2cd9069e-12e2-11dc-9fed-001143a055f9", [
        "void SetFillMode(D2D1_FILL_MODE fillMode)",
        "void SetSegmentFlags(D2D1_PATH_SEGMENT vertexFlags)",
        "void BeginFigure(D2D1_POINT_2F startPoint, D2D1_FIGURE_BEGIN figureBegin)",
        "void AddLines(const D2D1_POINT_2F *points, UINT32 pointsCount)",
        "void AddBeziers(const D2D1_BEZIER_SEGMENT *beziers, UINT32 beziersCount)",
        "void EndFigure(D2D1_FIGURE_END figureEnd)",
        "HRESULT Close()",
    ]),
    ("ID2D1GeometrySink", "ID2D1SimplifiedGeometrySink", "2cd9069f-12e2-11dc-9fed-001143a055f9", [
        "void AddLine(D2D1_POINT_2F point)",
        "void AddBezier(const D2D1_BEZIER_SEGMENT *bezier)",
        "void AddQuadraticBezier(const D2D1_QUADRATIC_BEZIER_SEGMENT *bezier)",
        "void AddQuadraticBeziers(const D2D1_QUADRATIC_BEZIER_SEGMENT *beziers, UINT32 beziersCount)",
        "void AddArc(const D2D1_ARC_SEGMENT *arc)",
    ]),
    ("ID2D1TessellationSink", "IUnknown", "2cd906c1-12e2-11dc-9fed-001143a055f9", [
        "void AddTriangles(const D2D1_TRIANGLE *triangles, UINT32 trianglesCount)",
        "HRESULT Close()",
    ]),
    ("ID2D1PathGeometry", "ID2D1Geometry", "2cd906a5-12e2-11dc-9fed-001143a055f9", [
        "HRESULT Open(ID2D1GeometrySink **geometrySink)",
        "HRESULT Stream(ID2D1GeometrySink *geometrySink)",
        "HRESULT GetSegmentCount(UINT32 *count)",
        "HRESULT GetFigureCount(UINT32 *count)",
    ]),
    ("ID2D1Mesh", "ID2D1Resource", "2cd906c2-12e2-11dc-9fed-001143a055f9", [
        "HRESULT Open(ID2D1TessellationSink **tessellationSink)",
    ]),
    ("ID2D1Layer", "ID2D1Resource", "2cd9069b-12e2-11dc-9fed-001143a055f9", [
        "&D2D1_SIZE_F GetSize()",
    ]),
    ("ID2D1DrawingStateBlock", "ID2D1Resource", "28506e39-ebf6-46a1-bb47-fd85565ab957", [
        "void GetDescription(D2D1_DRAWING_STATE_DESCRIPTION *stateDescription)",
        "void SetDescription(const D2D1_DRAWING_STATE_DESCRIPTION *stateDescription)",
        "void SetTextRenderingParams(IDWriteRenderingParams *textRenderingParams = NULL)",
        "void GetTextRenderingParams(IDWriteRenderingParams **textRenderingParams)",
    ]),
    ("ID2D1RenderTarget", "ID2D1Resource", "2cd90694-12e2-11dc-9fed-001143a055f9", [
        "HRESULT CreateBitmap(D2D1_SIZE_U size, const void *srcData, UINT32 pitch, "
        "const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap)",
        "HRESULT CreateBitmapFromWicBitmap(IWICBitmapSource *wicBitmapSource, "
        "const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap)",
        "HRESULT CreateSharedBitmap(REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, "
        "ID2D1Bitmap **bitmap)",
        "HRESULT CreateBitmapBrush(ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, "
        "const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush)",
        "HRESULT CreateSolidColorBrush(const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, "
        "ID2D1SolidColorBrush **solidColorBrush)",
        "HRESULT CreateGradientStopCollection(const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, "
        "D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, "
        "ID2D1GradientStopCollection **gradientStopCollection)",
        "HRESULT CreateLinearGradientBrush(const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, "
        "const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, "
        "ID2D1LinearGradientBrush **linearGradientBrush)",
        "HRESULT CreateRadialGradientBrush(const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, "
        "const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, "
        "ID2D1RadialGradientBrush **radialGradientBrush)",
        "HRESULT CreateCompatibleRenderTarget(const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, "
        "const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, "
        "ID2D1BitmapRenderTarget **bitmapRenderTarget)",
        "HRESULT CreateLayer(const D2D1_SIZE_F *size, ID2D1Layer **layer)",
        "HRESULT CreateMesh(ID2D1Mesh **mesh)",
        "void DrawLine(D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, "
        "ID2D1StrokeStyle *strokeStyle = NULL)",
        "void DrawRectangle(const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, "
        "ID2D1StrokeStyle *strokeStyle = NULL)",
        "void FillRectangle(const D2D1_RECT_F *rect, ID2D1Brush *brush)",
        "void DrawRoundedRectangle(const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, "
        "FLOAT strokeWidth = 1.0f, ID2D1StrokeStyle *strokeStyle = NULL)",
        "void FillRoundedRectangle(const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush)",
        "void DrawEllipse(const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, "
        "ID2D1StrokeStyle *strokeStyle = NULL)",
        "void FillEllipse(const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush)",
        "void DrawGeometry(ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth = 1.0f, "
        "ID2D1StrokeStyle *strokeStyle = NULL)",
        "void FillGeometry(ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush = NULL)",
        "void FillMesh(ID2D1Mesh *mesh, ID2D1Brush *brush)",
        "void FillOpacityMask(ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, "
        "const D2D1_RECT_F *destinationRectangle = NULL, const D2D1_RECT_F *sourceRectangle = NULL)",
        "void DrawBitmap(ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle = NULL, "
        "FLOAT opacity = 1.0f, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode = "
        "D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, const D2D1_RECT_F *sourceRectangle = NULL)",
        "void DrawText(const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, "
        "const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, "
        "D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE, "
        "DWRITE_MEASURING_MODE measuringMode = DWRITE_MEASURING_MODE_NATURAL)",
        "void DrawTextLayout(D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, "
        "ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE)",
        "void DrawGlyphRun(D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, "
        "ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode = DWRITE_MEASURING_MODE_NATURAL)",
        "void SetTransform(" + M + "transform)",
        "void GetTransform(D2D1_MATRIX_3X2_F *transform)",
        "void SetAntialiasMode(D2D1_ANTIALIAS_MODE antialiasMode)",
        "D2D1_ANTIALIAS_MODE GetAntialiasMode()",
        "void SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode)",
        "D2D1_TEXT_ANTIALIAS_MODE GetTextAntialiasMode()",
        "void SetTextRenderingParams(IDWriteRenderingParams *textRenderingParams = NULL)",
        "void GetTextRenderingParams(IDWriteRenderingParams **textRenderingParams)",
        "void SetTags(D2D1_TAG tag1, D2D1_TAG tag2)",
        "void GetTags(D2D1_TAG *tag1 = NULL, D2D1_TAG *tag2 = NULL)",
        "void PushLayer(const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer)",
        "void PopLayer()",
        "HRESULT Flush(D2D1_TAG *tag1 = NULL, D2D1_TAG *tag2 = NULL)",
        "void SaveDrawingState(ID2D1DrawingStateBlock *drawingStateBlock)",
        "void RestoreDrawingState(ID2D1DrawingStateBlock *drawingStateBlock)",
        "void PushAxisAlignedClip(const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode)",
        "void PopAxisAlignedClip()",
        "void Clear(const D2D1_COLOR_F *clearColor = NULL)",
        "void BeginDraw()",
        "HRESULT EndDraw(D2D1_TAG *tag1 = NULL, D2D1_TAG *tag2 = NULL)",
        "&D2D1_PIXEL_FORMAT GetPixelFormat()",
        "void SetDpi(FLOAT dpiX, FLOAT dpiY)",
        "void GetDpi(FLOAT *dpiX, FLOAT *dpiY)",
        "&D2D1_SIZE_F GetSize()",
        "&D2D1_SIZE_U GetPixelSize()",
        "UINT32 GetMaximumBitmapSize()",
        "BOOL IsSupported(const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties)",
    ]),
    ("ID2D1BitmapRenderTarget", "ID2D1RenderTarget", "2cd90695-12e2-11dc-9fed-001143a055f9", [
        "HRESULT GetBitmap(ID2D1Bitmap **bitmap)",
    ]),
    ("ID2D1HwndRenderTarget", "ID2D1RenderTarget", "2cd90698-12e2-11dc-9fed-001143a055f9", [
        "D2D1_WINDOW_STATE CheckWindowState()",
        "HRESULT Resize(const D2D1_SIZE_U *pixelSize)",
        "HWND GetHwnd()",
    ]),
    ("ID2D1GdiInteropRenderTarget", "IUnknown", "e0db51c3-6f77-4bae-b3d5-e47509b35838", [
        "HRESULT GetDC(D2D1_DC_INITIALIZE_MODE mode, HDC *hdc)",
        "HRESULT ReleaseDC(const RECT *update)",
    ]),
    ("ID2D1DCRenderTarget", "ID2D1RenderTarget", "1c51bc64-de61-46fd-9899-63a5d8f03950", [
        "HRESULT BindDC(const HDC hDC, const RECT *pSubRect)",
    ]),
    ("ID2D1Factory", "IUnknown", "06152247-6f50-465a-9245-118bfd3b6007", [
        "HRESULT ReloadSystemMetrics()",
        "void GetDesktopDpi(FLOAT *dpiX, FLOAT *dpiY)",
        "HRESULT CreateRectangleGeometry(const D2D1_RECT_F *rectangle, ID2D1RectangleGeometry **rectangleGeometry)",
        "HRESULT CreateRoundedRectangleGeometry(const D2D1_ROUNDED_RECT *roundedRectangle, "
        "ID2D1RoundedRectangleGeometry **roundedRectangleGeometry)",
        "HRESULT CreateEllipseGeometry(const D2D1_ELLIPSE *ellipse, ID2D1EllipseGeometry **ellipseGeometry)",
        "HRESULT CreateGeometryGroup(D2D1_FILL_MODE fillMode, ID2D1Geometry **geometries, UINT32 geometriesCount, "
        "ID2D1GeometryGroup **geometryGroup)",
        "HRESULT CreateTransformedGeometry(ID2D1Geometry *sourceGeometry, " + M + "transform, "
        "ID2D1TransformedGeometry **transformedGeometry)",
        "HRESULT CreatePathGeometry(ID2D1PathGeometry **pathGeometry)",
        "HRESULT CreateStrokeStyle(const D2D1_STROKE_STYLE_PROPERTIES *strokeStyleProperties, "
        "const FLOAT *dashes, UINT32 dashesCount, ID2D1StrokeStyle **strokeStyle)",
        "HRESULT CreateDrawingStateBlock(const D2D1_DRAWING_STATE_DESCRIPTION *drawingStateDescription, "
        "IDWriteRenderingParams *textRenderingParams, ID2D1DrawingStateBlock **drawingStateBlock)",
        "HRESULT CreateWicBitmapRenderTarget(IWICBitmap *target, "
        "const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1RenderTarget **renderTarget)",
        "HRESULT CreateHwndRenderTarget(const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, "
        "const D2D1_HWND_RENDER_TARGET_PROPERTIES *hwndRenderTargetProperties, "
        "ID2D1HwndRenderTarget **hwndRenderTarget)",
        "HRESULT CreateDxgiSurfaceRenderTarget(IDXGISurface *dxgiSurface, "
        "const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, ID2D1RenderTarget **renderTarget)",
        "HRESULT CreateDCRenderTarget(const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties, "
        "ID2D1DCRenderTarget **dcRenderTarget)",
    ]),
]


def split_params(text):
    """Splits a parameter list at the commas that are not in brackets."""
    out, depth, cur = [], 0, ""
    for ch in text:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def parse(method):
    """Gives (type, aggregate, name, params) of a method text. Each
    parameter is (declaration, default or None)."""
    m = re.match(r"\s*(&?)([\w ]+?\**)\s*(\w+)\((.*)\)\s*$", method)
    if not m:
        sys.exit("bad method: " + method)
    agg, typ, name, ptext = m.groups()
    params = []
    for p in split_params(ptext):
        if "=" in p:
            d, v = p.split("=", 1)
            params.append((d.strip(), v.strip()))
        else:
            params.append((p, None))
    return typ.strip(), agg == "&", name, params


def param_name(decl):
    """Gives the name of a parameter declaration."""
    return re.findall(r"\w+", decl)[-1]


def chain(table, name):
    """Gives the list of (interface, methods) from IUnknown to name."""
    by = {i[0]: i for i in table}
    by["IUnknown"] = UNKNOWN
    out = []
    while name:
        it = by[name]
        out.insert(0, it)
        name = it[1]
    return out


def guid_args(g):
    """Gives the arguments of DEFINE_GUID for a GUID text."""
    p = g.split("-")
    b = p[3] + p[4]
    return "0x%s, 0x%s, 0x%s, %s" % (p[0], p[1], p[2],
                                     ", ".join("0x" + b[i:i + 2] for i in range(0, 16, 2)))


def emit(table):
    """Gives the lines of the interface part of a header."""
    o = []
    o.append("/* Forward declarations of the interfaces. */")
    for name, _, _, _ in table:
        o += ["#ifndef __%s_FWD_DEFINED__" % name, "#define __%s_FWD_DEFINED__" % name,
              "typedef interface %s %s;" % (name, name), "#endif"]
    o.append("")
    o.append("#ifdef __cplusplus")
    o.append('extern "C" {')
    o.append("#endif")
    for name, _, g, _ in table:
        o.append("DEFINE_GUID(IID_%s, %s);" % (name, guid_args(g)))
    o.append("#ifdef __cplusplus")
    o.append("}")
    o.append("#endif")
    o.append("")
    for name, base, g, methods in table:
        o.append("/* %s */" % name)
        o.append("#if defined(__cplusplus) && !defined(CINTERFACE)")
        o.append("interface %s : public %s {" % (name, base))
        for mt in methods:
            typ, agg, mname, params = parse(mt)
            decls = ", ".join(d + (" = " + v if v else "") for d, v in params)
            if agg:
                d2 = ", ".join(["%s *__ret" % typ] + [d for d, _ in params])
                o.append("  virtual %s *STDMETHODCALLTYPE %s(%s) = 0;" % (typ, mname, d2))
                args = ", ".join(["&__ret"] + [param_name(d) for d, _ in params])
                o.append("  %s STDMETHODCALLTYPE %s(%s) {" % (typ, mname, decls))
                o.append("    %s __ret;" % typ)
                o.append("    return *%s(%s);" % (mname, args))
                o.append("  }")
            else:
                o.append("  virtual %s STDMETHODCALLTYPE %s(%s) = 0;" % (typ, mname, decls))
        o.append("};")
        o.append("#ifdef __CRT_UUID_DECL")
        o.append("__CRT_UUID_DECL(%s, %s)" % (name, guid_args(g)))
        o.append("#endif")
        o.append("#else")
        o.append("typedef struct %sVtbl {" % name)
        for iname, _, _, ms in chain(table, name):
            o.append("  /* %s */" % iname)
            for mt in ms:
                typ, agg, mname, params = parse(mt)
                ps = ["%s *This" % name]
                if agg:
                    ps.append("%s *__ret" % typ)
                ps += [d for d, _ in params]
                rt = typ + " *" if agg else typ + " "
                o.append("  %s(STDMETHODCALLTYPE *%s)(%s);" % (rt, mname, ", ".join(ps)))
        o.append("} %sVtbl;" % name)
        o.append("interface %s {" % name)
        o.append("  const %sVtbl *lpVtbl;" % name)
        o.append("};")
        o.append("#ifdef COBJMACROS")
        for iname, _, _, ms in chain(table, name):
            for mt in ms:
                typ, agg, mname, params = parse(mt)
                names = [param_name(d) for d, _ in params]
                if agg:
                    ps = ", ".join(["%s *This" % name] + [d for d, _ in params])
                    o.append("static inline %s %s_%s(%s) {" % (typ, name, mname, ps))
                    o.append("  %s __ret;" % typ)
                    o.append("  return *This->lpVtbl->%s(%s);" % (mname, ", ".join(["This", "&__ret"] + names)))
                    o.append("}")
                else:
                    a = ", ".join(["This"] + names)
                    o.append("#define %s_%s(%s) (This)->lpVtbl->%s(%s)" % (name, mname, a, mname, a))
        o.append("#endif")
        o.append("#endif")
        o.append("")
    return o


def write(path, table):
    """Replaces the generated part of the header at path."""
    text = open(path).read()
    a = text.index("/* BEGIN GENERATED INTERFACES */")
    b = text.index("/* END GENERATED INTERFACES */")
    body = "\n".join(emit(table))
    text = text[:a] + "/* BEGIN GENERATED INTERFACES */\n" + body + "\n" + text[b:]
    open(path, "w").write(text)


# The classes of softgfx and the files of their vtables. For each class:
# the name, the interface, and the prefix of the functions that
# implement the methods of each interface of the chain. A thunk with
# the type of the vtable calls the function, with This changed to the
# interface that declares the method.
GEO = {"IUnknown": "geom_", "ID2D1Resource": "geom_", "ID2D1Geometry": "geom_"}
RT = {"IUnknown": "rt_", "ID2D1Resource": "rt_", "ID2D1RenderTarget": "rt_"}
BR = {"IUnknown": "br_", "ID2D1Resource": "br_", "ID2D1Brush": "br_"}
CLASSES = {
    "src/d2d/geometry_thunks.h": [
        ("rect", "ID2D1RectangleGeometry", dict(GEO, ID2D1RectangleGeometry="rg_")),
        ("rrect", "ID2D1RoundedRectangleGeometry", dict(GEO, ID2D1RoundedRectangleGeometry="rrg_")),
        ("ellipse", "ID2D1EllipseGeometry", dict(GEO, ID2D1EllipseGeometry="eg_")),
        ("group", "ID2D1GeometryGroup", dict(GEO, ID2D1GeometryGroup="gg_")),
        ("transformed", "ID2D1TransformedGeometry", dict(GEO, ID2D1TransformedGeometry="tg_")),
        ("pathg", "ID2D1PathGeometry", dict(GEO, ID2D1PathGeometry="pg_")),
        ("gsink", "ID2D1GeometrySink", {"IUnknown": "sink_", "ID2D1SimplifiedGeometrySink": "sink_",
                                       "ID2D1GeometrySink": "sink_"}),
    ],
    "src/d2d/target_thunks.h": [
        ("rtbase", "ID2D1RenderTarget", RT),
        ("rtbitmap", "ID2D1BitmapRenderTarget", dict(RT, ID2D1BitmapRenderTarget="brt_")),
        ("rthwnd", "ID2D1HwndRenderTarget", dict(RT, ID2D1HwndRenderTarget="hrt_")),
        ("rtdc", "ID2D1DCRenderTarget", dict(RT, ID2D1DCRenderTarget="dcrt_")),
        ("rtgdi", "ID2D1GdiInteropRenderTarget", {"IUnknown": "gdi_", "ID2D1GdiInteropRenderTarget": "gdi_"}),
    ],
    "src/d2d/brush_thunks.h": [
        ("solid", "ID2D1SolidColorBrush", dict(BR, ID2D1SolidColorBrush="sb_")),
        ("linear", "ID2D1LinearGradientBrush", dict(BR, ID2D1LinearGradientBrush="lb_")),
        ("radial", "ID2D1RadialGradientBrush", dict(BR, ID2D1RadialGradientBrush="rb_")),
        ("bmpbr", "ID2D1BitmapBrush", dict(BR, ID2D1BitmapBrush="bb_")),
    ],
}


def emit_thunks(table, classes, guard):
    """Gives the lines of a file of thunks and vtables."""
    o = ["/* %s - the vtables of softgfx Direct2D objects." % guard.split("/")[-1], " *",
         " * This file comes from tools/gen-d2d1.py. Do not change it by hand.", " *",
         " * Part of clang-retro softgfx.", " * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception", " */", ""]
    for cname, iface, prefixes in classes:
        entries = []
        for dname, _, _, ms in chain(table, iface):
            pre = prefixes[dname]
            for mt in ms:
                typ, agg, mname, params = parse(mt)
                tname = "%s_%s" % (cname, mname)
                ps = ["%s *This" % iface]
                args = ["(%s *)This" % dname]
                if agg:
                    ps.append("%s *__ret" % typ)
                    args.append("__ret")
                ps += [d for d, _ in params]
                args += [param_name(d) for d, _ in params]
                rt = typ + " *" if agg else typ + " "
                o.append("/* Calls %s%s for %s. */" % (pre, mname, iface))
                o.append("static D2D_METHOD %sSTDMETHODCALLTYPE %s(%s) {" % (rt, tname, ", ".join(ps)))
                call = "%s%s(%s)" % (pre, mname, ", ".join(args))
                o.append("  %s%s;" % ("" if typ == "void" and not agg else "return ", call))
                o.append("}")
                entries.append(tname)
        o.append("static const %sVtbl %s_vtbl = {" % (iface, cname))
        for e in entries:
            o.append("    %s," % e)
        o.append("};")
        o.append("")
    return o


def main():
    """Writes the headers and the vtables of the implementation."""
    write("include/d2d1.h", D2D1)
    for path, classes in CLASSES.items():
        open(path, "w").write("\n".join(emit_thunks(D2D1, classes, path)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
