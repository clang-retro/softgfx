#!/usr/bin/env python3
"""gen-d2d1.py - writes the interface parts of include/d2d1.h,
include/dwrite.h and include/wincodec.h from the interface lists in
this file.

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


R = "DWRITE_TEXT_RANGE textRange"
RP = "DWRITE_TEXT_RANGE *textRange = NULL"
WSS = "DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STRETCH stretch, DWRITE_FONT_STYLE style"
AN = "IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, " \
     "IDWriteTextAnalysisSink *analysisSink"

# DirectWrite 1.0. A method name that starts with '^' replaces a method
# of a base interface with the same name (refer to dwrite.h).
DWRITE = [
    ("IDWriteFontFileStream", "IUnknown", "6d4865fe-0ab8-4d91-8f62-5dd6be34a3e0", [
        "HRESULT ReadFileFragment(const void **fragmentStart, UINT64 fileOffset, UINT64 fragmentSize, "
        "void **fragmentContext)",
        "void ReleaseFileFragment(void *fragmentContext)",
        "HRESULT GetFileSize(UINT64 *fileSize)",
        "HRESULT GetLastWriteTime(UINT64 *lastWriteTime)",
    ]),
    ("IDWriteFontFileLoader", "IUnknown", "727cad4e-d6af-4c9e-8a08-d695b11caa49", [
        "HRESULT CreateStreamFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, "
        "IDWriteFontFileStream **fontFileStream)",
    ]),
    ("IDWriteLocalFontFileLoader", "IDWriteFontFileLoader", "b2d9f3ec-c9fe-4a11-a2ec-d86208f7c0a2", [
        "HRESULT GetFilePathLengthFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, "
        "UINT32 *filePathLength)",
        "HRESULT GetFilePathFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, "
        "WCHAR *filePath, UINT32 filePathSize)",
        "HRESULT GetLastWriteTimeFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, "
        "FILETIME *lastWriteTime)",
    ]),
    ("IDWriteFontFile", "IUnknown", "739d886a-cef5-47dc-8769-1a8b41bebbb0", [
        "HRESULT GetReferenceKey(const void **fontFileReferenceKey, UINT32 *fontFileReferenceKeySize)",
        "HRESULT GetLoader(IDWriteFontFileLoader **fontFileLoader)",
        "HRESULT Analyze(BOOL *isSupportedFontType, DWRITE_FONT_FILE_TYPE *fontFileType, "
        "DWRITE_FONT_FACE_TYPE *fontFaceType, UINT32 *numberOfFaces)",
    ]),
    ("IDWriteFontFileEnumerator", "IUnknown", "72755049-5ff7-435d-8348-4be97cfa6c7c", [
        "HRESULT MoveNext(BOOL *hasCurrentFile)",
        "HRESULT GetCurrentFontFile(IDWriteFontFile **fontFile)",
    ]),
    ("IDWriteFontCollectionLoader", "IUnknown", "cca920e4-52f0-492b-bfa8-29c72ee0a468", [
        "HRESULT CreateEnumeratorFromKey(IDWriteFactory *factory, const void *collectionKey, "
        "UINT32 collectionKeySize, IDWriteFontFileEnumerator **fontFileEnumerator)",
    ]),
    ("IDWriteLocalizedStrings", "IUnknown", "08256209-099a-4b34-b86d-c22b110e7771", [
        "UINT32 GetCount()",
        "HRESULT FindLocaleName(const WCHAR *localeName, UINT32 *index, BOOL *exists)",
        "HRESULT GetLocaleNameLength(UINT32 index, UINT32 *length)",
        "HRESULT GetLocaleName(UINT32 index, WCHAR *localeName, UINT32 size)",
        "HRESULT GetStringLength(UINT32 index, UINT32 *length)",
        "HRESULT GetString(UINT32 index, WCHAR *stringBuffer, UINT32 size)",
    ]),
    ("IDWriteRenderingParams", "IUnknown", "2f0da53a-2add-47cd-82ee-d9ec34688e75", [
        "FLOAT GetGamma()",
        "FLOAT GetEnhancedContrast()",
        "FLOAT GetClearTypeLevel()",
        "DWRITE_PIXEL_GEOMETRY GetPixelGeometry()",
        "DWRITE_RENDERING_MODE GetRenderingMode()",
    ]),
    ("IDWriteFontFace", "IUnknown", "5f49804d-7024-4d43-bfa9-d25984f53849", [
        "DWRITE_FONT_FACE_TYPE GetType()",
        "HRESULT GetFiles(UINT32 *numberOfFiles, IDWriteFontFile **fontFiles)",
        "UINT32 GetIndex()",
        "DWRITE_FONT_SIMULATIONS GetSimulations()",
        "BOOL IsSymbolFont()",
        "void GetMetrics(DWRITE_FONT_METRICS *fontFaceMetrics)",
        "UINT16 GetGlyphCount()",
        "HRESULT GetDesignGlyphMetrics(const UINT16 *glyphIndices, UINT32 glyphCount, "
        "DWRITE_GLYPH_METRICS *glyphMetrics, BOOL isSideways = FALSE)",
        "HRESULT GetGlyphIndices(const UINT32 *codePoints, UINT32 codePointCount, UINT16 *glyphIndices)",
        "HRESULT TryGetFontTable(UINT32 openTypeTableTag, const void **tableData, UINT32 *tableSize, "
        "void **tableContext, BOOL *exists)",
        "void ReleaseFontTable(void *tableContext)",
        "HRESULT GetGlyphRunOutline(FLOAT emSize, const UINT16 *glyphIndices, const FLOAT *glyphAdvances, "
        "const DWRITE_GLYPH_OFFSET *glyphOffsets, UINT32 glyphCount, BOOL isSideways, BOOL isRightToLeft, "
        "IDWriteGeometrySink *geometrySink)",
        "HRESULT GetRecommendedRenderingMode(FLOAT emSize, FLOAT pixelsPerDip, "
        "DWRITE_MEASURING_MODE measuringMode, IDWriteRenderingParams *renderingParams, "
        "DWRITE_RENDERING_MODE *renderingMode)",
        "HRESULT GetGdiCompatibleMetrics(FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, "
        "DWRITE_FONT_METRICS *fontFaceMetrics)",
        "HRESULT GetGdiCompatibleGlyphMetrics(FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, "
        "BOOL useGdiNatural, const UINT16 *glyphIndices, UINT32 glyphCount, DWRITE_GLYPH_METRICS *glyphMetrics, "
        "BOOL isSideways = FALSE)",
    ]),
    ("IDWriteFont", "IUnknown", "acd16696-8c14-4f5d-877e-fe3fc1d32737", [
        "HRESULT GetFontFamily(IDWriteFontFamily **fontFamily)",
        "DWRITE_FONT_WEIGHT GetWeight()",
        "DWRITE_FONT_STRETCH GetStretch()",
        "DWRITE_FONT_STYLE GetStyle()",
        "BOOL IsSymbolFont()",
        "HRESULT GetFaceNames(IDWriteLocalizedStrings **names)",
        "HRESULT GetInformationalStrings(DWRITE_INFORMATIONAL_STRING_ID informationalStringID, "
        "IDWriteLocalizedStrings **informationalStrings, BOOL *exists)",
        "DWRITE_FONT_SIMULATIONS GetSimulations()",
        "void GetMetrics(DWRITE_FONT_METRICS *fontMetrics)",
        "HRESULT HasCharacter(UINT32 unicodeValue, BOOL *exists)",
        "HRESULT CreateFontFace(IDWriteFontFace **fontFace)",
    ]),
    ("IDWriteFontList", "IUnknown", "1a0d8438-1d97-4ec1-aef9-a2fb86ed6acb", [
        "HRESULT GetFontCollection(IDWriteFontCollection **fontCollection)",
        "UINT32 GetFontCount()",
        "HRESULT GetFont(UINT32 index, IDWriteFont **font)",
    ]),
    ("IDWriteFontFamily", "IDWriteFontList", "da20d8ef-812a-4c43-9802-62ec4abd7add", [
        "HRESULT GetFamilyNames(IDWriteLocalizedStrings **names)",
        "HRESULT GetFirstMatchingFont(" + WSS + ", IDWriteFont **matchingFont)",
        "HRESULT GetMatchingFonts(" + WSS + ", IDWriteFontList **matchingFonts)",
    ]),
    ("IDWriteFontCollection", "IUnknown", "a84cee02-3eea-4eee-a827-87c1a02a0fcc", [
        "UINT32 GetFontFamilyCount()",
        "HRESULT GetFontFamily(UINT32 index, IDWriteFontFamily **fontFamily)",
        "HRESULT FindFamilyName(const WCHAR *familyName, UINT32 *index, BOOL *exists)",
        "HRESULT GetFontFromFontFace(IDWriteFontFace *fontFace, IDWriteFont **font)",
    ]),
    ("IDWritePixelSnapping", "IUnknown", "eaf3a2da-ecf4-4d24-b644-b34f6842024b", [
        "HRESULT IsPixelSnappingDisabled(void *clientDrawingContext, BOOL *isDisabled)",
        "HRESULT GetCurrentTransform(void *clientDrawingContext, DWRITE_MATRIX *transform)",
        "HRESULT GetPixelsPerDip(void *clientDrawingContext, FLOAT *pixelsPerDip)",
    ]),
    ("IDWriteTextRenderer", "IDWritePixelSnapping", "ef8a8135-5cc6-45fe-8825-c5a0724eb819", [
        "HRESULT DrawGlyphRun(void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, "
        "DWRITE_MEASURING_MODE measuringMode, const DWRITE_GLYPH_RUN *glyphRun, "
        "const DWRITE_GLYPH_RUN_DESCRIPTION *glyphRunDescription, IUnknown *clientDrawingEffect)",
        "HRESULT DrawUnderline(void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, "
        "const DWRITE_UNDERLINE *underline, IUnknown *clientDrawingEffect)",
        "HRESULT DrawStrikethrough(void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, "
        "const DWRITE_STRIKETHROUGH *strikethrough, IUnknown *clientDrawingEffect)",
        "HRESULT DrawInlineObject(void *clientDrawingContext, FLOAT originX, FLOAT originY, "
        "IDWriteInlineObject *inlineObject, BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect)",
    ]),
    ("IDWriteInlineObject", "IUnknown", "8339fde3-106f-47ab-8373-1c6295eb10b3", [
        "HRESULT Draw(void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY, "
        "BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect)",
        "HRESULT GetMetrics(DWRITE_INLINE_OBJECT_METRICS *metrics)",
        "HRESULT GetOverhangMetrics(DWRITE_OVERHANG_METRICS *overhangs)",
        "HRESULT GetBreakConditions(DWRITE_BREAK_CONDITION *breakConditionBefore, "
        "DWRITE_BREAK_CONDITION *breakConditionAfter)",
    ]),
    ("IDWriteTextFormat", "IUnknown", "9c906818-31d7-4fd3-a151-7c5e225db55a", [
        "HRESULT SetTextAlignment(DWRITE_TEXT_ALIGNMENT textAlignment)",
        "HRESULT SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment)",
        "HRESULT SetWordWrapping(DWRITE_WORD_WRAPPING wordWrapping)",
        "HRESULT SetReadingDirection(DWRITE_READING_DIRECTION readingDirection)",
        "HRESULT SetFlowDirection(DWRITE_FLOW_DIRECTION flowDirection)",
        "HRESULT SetIncrementalTabStop(FLOAT incrementalTabStop)",
        "HRESULT SetTrimming(const DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject *trimmingSign)",
        "HRESULT SetLineSpacing(DWRITE_LINE_SPACING_METHOD lineSpacingMethod, FLOAT lineSpacing, "
        "FLOAT baseline)",
        "DWRITE_TEXT_ALIGNMENT GetTextAlignment()",
        "DWRITE_PARAGRAPH_ALIGNMENT GetParagraphAlignment()",
        "DWRITE_WORD_WRAPPING GetWordWrapping()",
        "DWRITE_READING_DIRECTION GetReadingDirection()",
        "DWRITE_FLOW_DIRECTION GetFlowDirection()",
        "FLOAT GetIncrementalTabStop()",
        "HRESULT GetTrimming(DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject **trimmingSign)",
        "HRESULT GetLineSpacing(DWRITE_LINE_SPACING_METHOD *lineSpacingMethod, FLOAT *lineSpacing, "
        "FLOAT *baseline)",
        "HRESULT GetFontCollection(IDWriteFontCollection **fontCollection)",
        "UINT32 GetFontFamilyNameLength()",
        "HRESULT GetFontFamilyName(WCHAR *fontFamilyName, UINT32 nameSize)",
        "DWRITE_FONT_WEIGHT GetFontWeight()",
        "DWRITE_FONT_STYLE GetFontStyle()",
        "DWRITE_FONT_STRETCH GetFontStretch()",
        "FLOAT GetFontSize()",
        "UINT32 GetLocaleNameLength()",
        "HRESULT GetLocaleName(WCHAR *localeName, UINT32 nameSize)",
    ]),
    ("IDWriteTypography", "IUnknown", "55f1112b-1dc2-4b3c-9541-f46894ed85b6", [
        "HRESULT AddFontFeature(DWRITE_FONT_FEATURE fontFeature)",
        "UINT32 GetFontFeatureCount()",
        "HRESULT GetFontFeature(UINT32 fontFeatureIndex, DWRITE_FONT_FEATURE *fontFeature)",
    ]),
    ("IDWriteBitmapRenderTarget", "IUnknown", "5e5a32a3-8dff-4773-9ff6-0696eab77267", [
        "HRESULT DrawGlyphRun(FLOAT baselineOriginX, FLOAT baselineOriginY, DWRITE_MEASURING_MODE measuringMode, "
        "const DWRITE_GLYPH_RUN *glyphRun, IDWriteRenderingParams *renderingParams, COLORREF textColor, "
        "RECT *blackBoxRect = NULL)",
        "HDC GetMemoryDC()",
        "FLOAT GetPixelsPerDip()",
        "HRESULT SetPixelsPerDip(FLOAT pixelsPerDip)",
        "HRESULT GetCurrentTransform(DWRITE_MATRIX *transform)",
        "HRESULT SetCurrentTransform(const DWRITE_MATRIX *transform)",
        "HRESULT GetSize(SIZE *size)",
        "HRESULT Resize(UINT32 width, UINT32 height)",
    ]),
    ("IDWriteGdiInterop", "IUnknown", "1edd9491-9853-4299-898f-6432983b6f3a", [
        "HRESULT CreateFontFromLOGFONT(const LOGFONTW *logFont, IDWriteFont **font)",
        "HRESULT ConvertFontToLOGFONT(IDWriteFont *font, LOGFONTW *logFont, BOOL *isSystemFont)",
        "HRESULT ConvertFontFaceToLOGFONT(IDWriteFontFace *font, LOGFONTW *logFont)",
        "HRESULT CreateFontFaceFromHdc(HDC hdc, IDWriteFontFace **fontFace)",
        "HRESULT CreateBitmapRenderTarget(HDC hdc, UINT32 width, UINT32 height, "
        "IDWriteBitmapRenderTarget **renderTarget)",
    ]),
    ("IDWriteTextLayout", "IDWriteTextFormat", "53737037-6d14-410b-9bfe-0b182bb70961", [
        "HRESULT SetMaxWidth(FLOAT maxWidth)",
        "HRESULT SetMaxHeight(FLOAT maxHeight)",
        "HRESULT SetFontCollection(IDWriteFontCollection *fontCollection, " + R + ")",
        "HRESULT SetFontFamilyName(const WCHAR *fontFamilyName, " + R + ")",
        "HRESULT SetFontWeight(DWRITE_FONT_WEIGHT fontWeight, " + R + ")",
        "HRESULT SetFontStyle(DWRITE_FONT_STYLE fontStyle, " + R + ")",
        "HRESULT SetFontStretch(DWRITE_FONT_STRETCH fontStretch, " + R + ")",
        "HRESULT SetFontSize(FLOAT fontSize, " + R + ")",
        "HRESULT SetUnderline(BOOL hasUnderline, " + R + ")",
        "HRESULT SetStrikethrough(BOOL hasStrikethrough, " + R + ")",
        "HRESULT SetDrawingEffect(IUnknown *drawingEffect, " + R + ")",
        "HRESULT SetInlineObject(IDWriteInlineObject *inlineObject, " + R + ")",
        "HRESULT SetTypography(IDWriteTypography *typography, " + R + ")",
        "HRESULT SetLocaleName(const WCHAR *localeName, " + R + ")",
        "FLOAT GetMaxWidth()",
        "FLOAT GetMaxHeight()",
        "HRESULT ^GetFontCollection(UINT32 currentPosition, IDWriteFontCollection **fontCollection, " + RP + ")",
        "HRESULT ^GetFontFamilyNameLength(UINT32 currentPosition, UINT32 *nameLength, " + RP + ")",
        "HRESULT ^GetFontFamilyName(UINT32 currentPosition, WCHAR *fontFamilyName, UINT32 nameSize, " + RP + ")",
        "HRESULT ^GetFontWeight(UINT32 currentPosition, DWRITE_FONT_WEIGHT *fontWeight, " + RP + ")",
        "HRESULT ^GetFontStyle(UINT32 currentPosition, DWRITE_FONT_STYLE *fontStyle, " + RP + ")",
        "HRESULT ^GetFontStretch(UINT32 currentPosition, DWRITE_FONT_STRETCH *fontStretch, " + RP + ")",
        "HRESULT ^GetFontSize(UINT32 currentPosition, FLOAT *fontSize, " + RP + ")",
        "HRESULT GetUnderline(UINT32 currentPosition, BOOL *hasUnderline, " + RP + ")",
        "HRESULT GetStrikethrough(UINT32 currentPosition, BOOL *hasStrikethrough, " + RP + ")",
        "HRESULT GetDrawingEffect(UINT32 currentPosition, IUnknown **drawingEffect, " + RP + ")",
        "HRESULT GetInlineObject(UINT32 currentPosition, IDWriteInlineObject **inlineObject, " + RP + ")",
        "HRESULT GetTypography(UINT32 currentPosition, IDWriteTypography **typography, " + RP + ")",
        "HRESULT ^GetLocaleNameLength(UINT32 currentPosition, UINT32 *nameLength, " + RP + ")",
        "HRESULT ^GetLocaleName(UINT32 currentPosition, WCHAR *localeName, UINT32 nameSize, " + RP + ")",
        "HRESULT Draw(void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY)",
        "HRESULT GetLineMetrics(DWRITE_LINE_METRICS *lineMetrics, UINT32 maxLineCount, UINT32 *actualLineCount)",
        "HRESULT GetMetrics(DWRITE_TEXT_METRICS *textMetrics)",
        "HRESULT GetOverhangMetrics(DWRITE_OVERHANG_METRICS *overhangs)",
        "HRESULT GetClusterMetrics(DWRITE_CLUSTER_METRICS *clusterMetrics, UINT32 maxClusterCount, "
        "UINT32 *actualClusterCount)",
        "HRESULT DetermineMinWidth(FLOAT *minWidth)",
        "HRESULT HitTestPoint(FLOAT pointX, FLOAT pointY, BOOL *isTrailingHit, BOOL *isInside, "
        "DWRITE_HIT_TEST_METRICS *hitTestMetrics)",
        "HRESULT HitTestTextPosition(UINT32 textPosition, BOOL isTrailingHit, FLOAT *pointX, FLOAT *pointY, "
        "DWRITE_HIT_TEST_METRICS *hitTestMetrics)",
        "HRESULT HitTestTextRange(UINT32 textPosition, UINT32 textLength, FLOAT originX, FLOAT originY, "
        "DWRITE_HIT_TEST_METRICS *hitTestMetrics, UINT32 maxHitTestMetricsCount, "
        "UINT32 *actualHitTestMetricsCount)",
    ]),
    ("IDWriteNumberSubstitution", "IUnknown", "14885cc9-bab0-4f90-b6ed-5c366a2cd03d", []),
    ("IDWriteTextAnalysisSource", "IUnknown", "688e1a58-5094-47c8-adc8-fbcea60ae92b", [
        "HRESULT GetTextAtPosition(UINT32 textPosition, const WCHAR **textString, UINT32 *textLength)",
        "HRESULT GetTextBeforePosition(UINT32 textPosition, const WCHAR **textString, UINT32 *textLength)",
        "DWRITE_READING_DIRECTION GetParagraphReadingDirection()",
        "HRESULT GetLocaleName(UINT32 textPosition, UINT32 *textLength, const WCHAR **localeName)",
        "HRESULT GetNumberSubstitution(UINT32 textPosition, UINT32 *textLength, "
        "IDWriteNumberSubstitution **numberSubstitution)",
    ]),
    ("IDWriteTextAnalysisSink", "IUnknown", "5810cd44-0ca0-4701-b3fa-bec5182ae4f6", [
        "HRESULT SetScriptAnalysis(UINT32 textPosition, UINT32 textLength, "
        "const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis)",
        "HRESULT SetLineBreakpoints(UINT32 textPosition, UINT32 textLength, "
        "const DWRITE_LINE_BREAKPOINT *lineBreakpoints)",
        "HRESULT SetBidiLevel(UINT32 textPosition, UINT32 textLength, UINT8 explicitLevel, UINT8 resolvedLevel)",
        "HRESULT SetNumberSubstitution(UINT32 textPosition, UINT32 textLength, "
        "IDWriteNumberSubstitution *numberSubstitution)",
    ]),
    ("IDWriteTextAnalyzer", "IUnknown", "b7e6163e-7f46-43b4-84b3-e4e6249c365d", [
        "HRESULT AnalyzeScript(" + AN + ")",
        "HRESULT AnalyzeBidi(" + AN + ")",
        "HRESULT AnalyzeNumberSubstitution(" + AN + ")",
        "HRESULT AnalyzeLineBreakpoints(" + AN + ")",
        "HRESULT GetGlyphs(const WCHAR *textString, UINT32 textLength, IDWriteFontFace *fontFace, "
        "BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, "
        "const WCHAR *localeName, IDWriteNumberSubstitution *numberSubstitution, "
        "const DWRITE_TYPOGRAPHIC_FEATURES **features, const UINT32 *featureRangeLengths, UINT32 featureRanges, "
        "UINT32 maxGlyphCount, UINT16 *clusterMap, DWRITE_SHAPING_TEXT_PROPERTIES *textProps, "
        "UINT16 *glyphIndices, DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 *actualGlyphCount)",
        "HRESULT GetGlyphPlacements(const WCHAR *textString, const UINT16 *clusterMap, "
        "DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT32 textLength, const UINT16 *glyphIndices, "
        "const DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 glyphCount, IDWriteFontFace *fontFace, "
        "FLOAT fontEmSize, BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, "
        "const WCHAR *localeName, const DWRITE_TYPOGRAPHIC_FEATURES **features, "
        "const UINT32 *featureRangeLengths, UINT32 featureRanges, FLOAT *glyphAdvances, "
        "DWRITE_GLYPH_OFFSET *glyphOffsets)",
        "HRESULT GetGdiCompatibleGlyphPlacements(const WCHAR *textString, const UINT16 *clusterMap, "
        "DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT32 textLength, const UINT16 *glyphIndices, "
        "const DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 glyphCount, IDWriteFontFace *fontFace, "
        "FLOAT fontEmSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, "
        "BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, "
        "const WCHAR *localeName, const DWRITE_TYPOGRAPHIC_FEATURES **features, "
        "const UINT32 *featureRangeLengths, UINT32 featureRanges, FLOAT *glyphAdvances, "
        "DWRITE_GLYPH_OFFSET *glyphOffsets)",
    ]),
    ("IDWriteGlyphRunAnalysis", "IUnknown", "7d97dbf7-e085-42d4-81e3-6a883bded118", [
        "HRESULT GetAlphaTextureBounds(DWRITE_TEXTURE_TYPE textureType, RECT *textureBounds)",
        "HRESULT CreateAlphaTexture(DWRITE_TEXTURE_TYPE textureType, const RECT *textureBounds, "
        "BYTE *alphaValues, UINT32 bufferSize)",
        "HRESULT GetAlphaBlendParams(IDWriteRenderingParams *renderingParams, FLOAT *blendGamma, "
        "FLOAT *blendEnhancedContrast, FLOAT *blendClearTypeLevel)",
    ]),
    ("IDWriteFactory", "IUnknown", "b859ee5a-d838-4b5b-a2e8-1adc7d93db48", [
        "HRESULT GetSystemFontCollection(IDWriteFontCollection **fontCollection, BOOL checkForUpdates = FALSE)",
        "HRESULT CreateCustomFontCollection(IDWriteFontCollectionLoader *collectionLoader, "
        "const void *collectionKey, UINT32 collectionKeySize, IDWriteFontCollection **fontCollection)",
        "HRESULT RegisterFontCollectionLoader(IDWriteFontCollectionLoader *fontCollectionLoader)",
        "HRESULT UnregisterFontCollectionLoader(IDWriteFontCollectionLoader *fontCollectionLoader)",
        "HRESULT CreateFontFileReference(const WCHAR *filePath, const FILETIME *lastWriteTime, "
        "IDWriteFontFile **fontFile)",
        "HRESULT CreateCustomFontFileReference(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, "
        "IDWriteFontFileLoader *fontFileLoader, IDWriteFontFile **fontFile)",
        "HRESULT CreateFontFace(DWRITE_FONT_FACE_TYPE fontFaceType, UINT32 numberOfFiles, "
        "IDWriteFontFile *const *fontFiles, UINT32 faceIndex, DWRITE_FONT_SIMULATIONS fontFaceSimulationFlags, "
        "IDWriteFontFace **fontFace)",
        "HRESULT CreateRenderingParams(IDWriteRenderingParams **renderingParams)",
        "HRESULT CreateMonitorRenderingParams(HMONITOR monitor, IDWriteRenderingParams **renderingParams)",
        "HRESULT CreateCustomRenderingParams(FLOAT gamma, FLOAT enhancedContrast, FLOAT clearTypeLevel, "
        "DWRITE_PIXEL_GEOMETRY pixelGeometry, DWRITE_RENDERING_MODE renderingMode, "
        "IDWriteRenderingParams **renderingParams)",
        "HRESULT RegisterFontFileLoader(IDWriteFontFileLoader *fontFileLoader)",
        "HRESULT UnregisterFontFileLoader(IDWriteFontFileLoader *fontFileLoader)",
        "HRESULT CreateTextFormat(const WCHAR *fontFamilyName, IDWriteFontCollection *fontCollection, "
        "DWRITE_FONT_WEIGHT fontWeight, DWRITE_FONT_STYLE fontStyle, DWRITE_FONT_STRETCH fontStretch, "
        "FLOAT fontSize, const WCHAR *localeName, IDWriteTextFormat **textFormat)",
        "HRESULT CreateTypography(IDWriteTypography **typography)",
        "HRESULT GetGdiInterop(IDWriteGdiInterop **gdiInterop)",
        "HRESULT CreateTextLayout(const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, "
        "FLOAT maxWidth, FLOAT maxHeight, IDWriteTextLayout **textLayout)",
        "HRESULT CreateGdiCompatibleTextLayout(const WCHAR *string, UINT32 stringLength, "
        "IDWriteTextFormat *textFormat, FLOAT layoutWidth, FLOAT layoutHeight, FLOAT pixelsPerDip, "
        "const DWRITE_MATRIX *transform, BOOL useGdiNatural, IDWriteTextLayout **textLayout)",
        "HRESULT CreateEllipsisTrimmingSign(IDWriteTextFormat *textFormat, IDWriteInlineObject **trimmingSign)",
        "HRESULT CreateTextAnalyzer(IDWriteTextAnalyzer **textAnalyzer)",
        "HRESULT CreateNumberSubstitution(DWRITE_NUMBER_SUBSTITUTION_METHOD substitutionMethod, "
        "const WCHAR *localeName, BOOL ignoreUserOverride, IDWriteNumberSubstitution **numberSubstitution)",
        "HRESULT CreateGlyphRunAnalysis(const DWRITE_GLYPH_RUN *glyphRun, FLOAT pixelsPerDip, "
        "const DWRITE_MATRIX *transform, DWRITE_RENDERING_MODE renderingMode, "
        "DWRITE_MEASURING_MODE measuringMode, FLOAT baselineOriginX, FLOAT baselineOriginY, "
        "IDWriteGlyphRunAnalysis **glyphRunAnalysis)",
    ]),
]


# The COM stream interfaces, for systems other than Windows (on Windows,
# objidl.h declares them).
STREAM = [
    ("ISequentialStream", "IUnknown", "0c733a30-2a1c-11ce-ade5-00aa0044773a", [
        "HRESULT Read(void *pv, ULONG cb, ULONG *pcbRead)",
        "HRESULT Write(const void *pv, ULONG cb, ULONG *pcbWritten)",
    ]),
    ("IStream", "ISequentialStream", "0000000c-0000-0000-c000-000000000046", [
        "HRESULT Seek(LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER *plibNewPosition)",
        "HRESULT SetSize(ULARGE_INTEGER libNewSize)",
        "HRESULT CopyTo(IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead, ULARGE_INTEGER *pcbWritten)",
        "HRESULT Commit(DWORD grfCommitFlags)",
        "HRESULT Revert()",
        "HRESULT LockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType)",
        "HRESULT UnlockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType)",
        "HRESULT Stat(STATSTG *pstatstg, DWORD grfStatFlag)",
        "HRESULT Clone(IStream **ppstm)",
    ]),
    ("IPersist", "IUnknown", "0000010c-0000-0000-c000-000000000046", [
        "HRESULT GetClassID(CLSID *pClassID)",
    ]),
    ("IPersistStream", "IPersist", "00000109-0000-0000-c000-000000000046", [
        "HRESULT IsDirty()",
        "HRESULT Load(IStream *pStm)",
        "HRESULT Save(IStream *pStm, BOOL fClearDirty)",
        "HRESULT GetSizeMax(ULARGE_INTEGER *pcbSize)",
    ]),
]

PF = "REFWICPixelFormatGUID"

# The Windows Imaging Component (WIC) of Windows XP SP3 and Vista.
WIC = [
    ("IWICColorContext", "IUnknown", "3c613a02-34b2-44ea-9a7c-45aea9c6fd6d", [
        "HRESULT InitializeFromFilename(LPCWSTR wzFilename)",
        "HRESULT InitializeFromMemory(const BYTE *pbBuffer, UINT cbBufferSize)",
        "HRESULT InitializeFromExifColorSpace(UINT value)",
        "HRESULT GetType(WICColorContextType *pType)",
        "HRESULT GetProfileBytes(UINT cbBuffer, BYTE *pbBuffer, UINT *pcbActual)",
        "HRESULT GetExifColorSpace(UINT *pValue)",
    ]),
    ("IWICBitmapSource", "IUnknown", "00000120-a8f2-4877-ba0a-fd2b6645fb94", [
        "HRESULT GetSize(UINT *puiWidth, UINT *puiHeight)",
        "HRESULT GetPixelFormat(WICPixelFormatGUID *pPixelFormat)",
        "HRESULT GetResolution(double *pDpiX, double *pDpiY)",
        "HRESULT CopyPalette(IWICPalette *pIPalette)",
        "HRESULT CopyPixels(const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer)",
    ]),
    ("IWICBitmapLock", "IUnknown", "00000123-a8f2-4877-ba0a-fd2b6645fb94", [
        "HRESULT GetSize(UINT *puiWidth, UINT *puiHeight)",
        "HRESULT GetStride(UINT *pcbStride)",
        "HRESULT GetDataPointer(UINT *pcbBufferSize, WICInProcPointer *ppbData)",
        "HRESULT GetPixelFormat(WICPixelFormatGUID *pPixelFormat)",
    ]),
    ("IWICBitmapFlipRotator", "IWICBitmapSource", "5009834f-2d6a-41ce-9e1b-17c5aff7a782", [
        "HRESULT Initialize(IWICBitmapSource *pISource, WICBitmapTransformOptions options)",
    ]),
    ("IWICBitmap", "IWICBitmapSource", "00000121-a8f2-4877-ba0a-fd2b6645fb94", [
        "HRESULT Lock(const WICRect *prcLock, DWORD flags, IWICBitmapLock **ppILock)",
        "HRESULT SetPalette(IWICPalette *pIPalette)",
        "HRESULT SetResolution(double dpiX, double dpiY)",
    ]),
    ("IWICPalette", "IUnknown", "00000040-a8f2-4877-ba0a-fd2b6645fb94", [
        "HRESULT InitializePredefined(WICBitmapPaletteType ePaletteType, BOOL fAddTransparentColor)",
        "HRESULT InitializeCustom(WICColor *pColors, UINT cCount)",
        "HRESULT InitializeFromBitmap(IWICBitmapSource *pISurface, UINT cCount, BOOL fAddTransparentColor)",
        "HRESULT InitializeFromPalette(IWICPalette *pIPalette)",
        "HRESULT GetType(WICBitmapPaletteType *pePaletteType)",
        "HRESULT GetColorCount(UINT *pcCount)",
        "HRESULT GetColors(UINT cCount, WICColor *pColors, UINT *pcActualColors)",
        "HRESULT IsBlackWhite(BOOL *pfIsBlackWhite)",
        "HRESULT IsGrayscale(BOOL *pfIsGrayscale)",
        "HRESULT HasAlpha(BOOL *pfHasAlpha)",
    ]),
    ("IWICMetadataQueryReader", "IUnknown", "30989668-e1c9-4597-b395-458eedb808df", [
        "HRESULT GetContainerFormat(GUID *pguidContainerFormat)",
        "HRESULT GetLocation(UINT cchMaxLength, WCHAR *wzNamespace, UINT *pcchActualLength)",
        "HRESULT GetMetadataByName(LPCWSTR wzName, PROPVARIANT *pvarValue)",
        "HRESULT GetEnumerator(IEnumString **ppIEnumString)",
    ]),
    ("IWICMetadataQueryWriter", "IWICMetadataQueryReader", "a721791a-0def-4d06-bd91-2118bf1db10b", [
        "HRESULT SetMetadataByName(LPCWSTR wzName, const PROPVARIANT *pvarValue)",
        "HRESULT RemoveMetadataByName(LPCWSTR wzName)",
    ]),
    ("IWICBitmapFrameDecode", "IWICBitmapSource", "3b16811b-6a43-4ec9-a813-3d930c13b940", [
        "HRESULT GetMetadataQueryReader(IWICMetadataQueryReader **ppIMetadataQueryReader)",
        "HRESULT GetColorContexts(UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount)",
        "HRESULT GetThumbnail(IWICBitmapSource **ppIThumbnail)",
    ]),
    ("IWICBitmapDecoder", "IUnknown", "9edde9e7-8dee-47ea-99df-e6faf2ed44bf", [
        "HRESULT QueryCapability(IStream *pIStream, DWORD *pdwCapability)",
        "HRESULT Initialize(IStream *pIStream, WICDecodeOptions cacheOptions)",
        "HRESULT GetContainerFormat(GUID *pguidContainerFormat)",
        "HRESULT GetDecoderInfo(IWICBitmapDecoderInfo **ppIDecoderInfo)",
        "HRESULT CopyPalette(IWICPalette *pIPalette)",
        "HRESULT GetMetadataQueryReader(IWICMetadataQueryReader **ppIMetadataQueryReader)",
        "HRESULT GetPreview(IWICBitmapSource **ppIBitmapSource)",
        "HRESULT GetColorContexts(UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount)",
        "HRESULT GetThumbnail(IWICBitmapSource **ppIThumbnail)",
        "HRESULT GetFrameCount(UINT *pCount)",
        "HRESULT GetFrame(UINT index, IWICBitmapFrameDecode **ppIBitmapFrame)",
    ]),
    ("IWICFormatConverter", "IWICBitmapSource", "00000301-a8f2-4877-ba0a-fd2b6645fb94", [
        "HRESULT Initialize(IWICBitmapSource *pISource, " + PF + " dstFormat, WICBitmapDitherType dither, "
        "IWICPalette *pIPalette, double alphaThresholdPercent, WICBitmapPaletteType paletteTranslate)",
        "HRESULT CanConvert(" + PF + " srcPixelFormat, " + PF + " dstPixelFormat, BOOL *pfCanConvert)",
    ]),
    ("IWICStream", "IStream", "135ff860-22b7-4ddf-b0f6-218f4f299a43", [
        "HRESULT InitializeFromIStream(IStream *pIStream)",
        "HRESULT InitializeFromFilename(LPCWSTR wzFileName, DWORD dwDesiredAccess)",
        "HRESULT InitializeFromMemory(WICInProcPointer pbBuffer, DWORD cbBufferSize)",
        "HRESULT InitializeFromIStreamRegion(IStream *pIStream, ULARGE_INTEGER ulOffset, "
        "ULARGE_INTEGER ulMaxSize)",
    ]),
    ("IWICBitmapScaler", "IWICBitmapSource", "00000302-a8f2-4877-ba0a-fd2b6645fb94", [
        "HRESULT Initialize(IWICBitmapSource *pISource, UINT uiWidth, UINT uiHeight, "
        "WICBitmapInterpolationMode mode)",
    ]),
    ("IWICBitmapClipper", "IWICBitmapSource", "e4fbcf03-223d-4e81-9333-d635556dd1b5", [
        "HRESULT Initialize(IWICBitmapSource *pISource, const WICRect *prc)",
    ]),
    ("IWICColorTransform", "IWICBitmapSource", "b66f034f-d0e2-40ab-b436-6de39e321a94", [
        "HRESULT Initialize(IWICBitmapSource *pIBitmapSource, IWICColorContext *pIContextSource, "
        "IWICColorContext *pIContextDest, " + PF + " pixelFmtDest)",
    ]),
    ("IWICFastMetadataEncoder", "IUnknown", "b84e2c09-78c9-4ac4-8bd3-524ae1663a2f", [
        "HRESULT Commit()",
        "HRESULT GetMetadataQueryWriter(IWICMetadataQueryWriter **ppIMetadataQueryWriter)",
    ]),
    ("IWICImagingFactory", "IUnknown", "ec5ec8a9-c395-4314-9c77-54d7a935ff70", [
        "HRESULT CreateDecoderFromFilename(LPCWSTR wzFilename, const GUID *pguidVendor, DWORD dwDesiredAccess, "
        "WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder)",
        "HRESULT CreateDecoderFromStream(IStream *pIStream, const GUID *pguidVendor, "
        "WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder)",
        "HRESULT CreateDecoderFromFileHandle(ULONG_PTR hFile, const GUID *pguidVendor, "
        "WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder)",
        "HRESULT CreateComponentInfo(REFCLSID clsidComponent, IWICComponentInfo **ppIInfo)",
        "HRESULT CreateDecoder(REFGUID guidContainerFormat, const GUID *pguidVendor, "
        "IWICBitmapDecoder **ppIDecoder)",
        "HRESULT CreateEncoder(REFGUID guidContainerFormat, const GUID *pguidVendor, "
        "IWICBitmapEncoder **ppIEncoder)",
        "HRESULT CreatePalette(IWICPalette **ppIPalette)",
        "HRESULT CreateFormatConverter(IWICFormatConverter **ppIFormatConverter)",
        "HRESULT CreateBitmapScaler(IWICBitmapScaler **ppIBitmapScaler)",
        "HRESULT CreateBitmapClipper(IWICBitmapClipper **ppIBitmapClipper)",
        "HRESULT CreateBitmapFlipRotator(IWICBitmapFlipRotator **ppIBitmapFlipRotator)",
        "HRESULT CreateStream(IWICStream **ppIWICStream)",
        "HRESULT CreateColorContext(IWICColorContext **ppIWICColorContext)",
        "HRESULT CreateColorTransformer(IWICColorTransform **ppIWICColorTransform)",
        "HRESULT CreateBitmap(UINT uiWidth, UINT uiHeight, " + PF + " pixelFormat, "
        "WICBitmapCreateCacheOption option, IWICBitmap **ppIBitmap)",
        "HRESULT CreateBitmapFromSource(IWICBitmapSource *pIBitmapSource, WICBitmapCreateCacheOption option, "
        "IWICBitmap **ppIBitmap)",
        "HRESULT CreateBitmapFromSourceRect(IWICBitmapSource *pIBitmapSource, UINT x, UINT y, UINT width, "
        "UINT height, IWICBitmap **ppIBitmap)",
        "HRESULT CreateBitmapFromMemory(UINT uiWidth, UINT uiHeight, " + PF + " pixelFormat, UINT cbStride, "
        "UINT cbBufferSize, BYTE *pbBuffer, IWICBitmap **ppIBitmap)",
        "HRESULT CreateBitmapFromHBITMAP(HBITMAP hBitmap, HPALETTE hPalette, "
        "WICBitmapAlphaChannelOption options, IWICBitmap **ppIBitmap)",
        "HRESULT CreateBitmapFromHICON(HICON hIcon, IWICBitmap **ppIBitmap)",
        "HRESULT CreateComponentEnumerator(DWORD componentTypes, DWORD options, IEnumUnknown **ppIEnumUnknown)",
        "HRESULT CreateFastMetadataEncoderFromDecoder(IWICBitmapDecoder *pIDecoder, "
        "IWICFastMetadataEncoder **ppIFastEncoder)",
        "HRESULT CreateFastMetadataEncoderFromFrameDecode(IWICBitmapFrameDecode *pIFrameDecoder, "
        "IWICFastMetadataEncoder **ppIFastEncoder)",
        "HRESULT CreateQueryWriter(REFGUID guidMetadataFormat, const GUID *pguidVendor, "
        "IWICMetadataQueryWriter **ppIQueryWriter)",
        "HRESULT CreateQueryWriterFromReader(IWICMetadataQueryReader *pIQueryReader, const GUID *pguidVendor, "
        "IWICMetadataQueryWriter **ppIQueryWriter)",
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
    m = re.match(r"\s*(&?)([\w ]+?\**)\s*\^?(\w+)\((.*)\)\s*$", method)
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


def overrides(method):
    """Tells if a method replaces a method of a base interface with the
    same name (its name starts with '^')."""
    return re.search(r"\^\w+\(", method) is not None


def field(iface, method):
    """Gives the name of the vtable entry of a method of iface."""
    name = parse(method)[2]
    return "%s_%s" % (iface, name) if overrides(method) else name


def param_name(decl):
    """Gives the name of a parameter declaration."""
    return re.findall(r"\w+", decl)[-1]


def chain(table, name):
    """Gives the list of (interface, methods) from IUnknown to name. A
    base interface can be in any table of this file."""
    by = {i[0]: i for i in D2D1 + DWRITE + STREAM + WIC}
    by.update({i[0]: i for i in table})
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
            if overrides(mt):
                o.append("  using %s::%s;" % (base, parse(mt)[2]))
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
                o.append("  %s(STDMETHODCALLTYPE *%s)(%s);" % (rt, field(iname, mt), ", ".join(ps)))
        o.append("} %sVtbl;" % name)
        o.append("interface %s {" % name)
        o.append("  const %sVtbl *lpVtbl;" % name)
        o.append("};")
        o.append("#ifdef COBJMACROS")
        last = {}
        for iname, _, _, ms in chain(table, name):
            for mt in ms:
                last[parse(mt)[2]] = iname
        for iname, _, _, ms in chain(table, name):
            for mt in ms:
                typ, agg, mname, params = parse(mt)
                if last[mname] != iname:
                    continue
                fname = field(iname, mt)
                names = [param_name(d) for d, _ in params]
                if agg:
                    ps = ", ".join(["%s *This" % name] + [d for d, _ in params])
                    o.append("static inline %s %s_%s(%s) {" % (typ, name, mname, ps))
                    o.append("  %s __ret;" % typ)
                    o.append("  return *This->lpVtbl->%s(%s);" % (fname, ", ".join(["This", "&__ret"] + names)))
                    o.append("}")
                else:
                    a = ", ".join(["This"] + names)
                    o.append("#define %s_%s(%s) (This)->lpVtbl->%s(%s)" % (name, mname, a, fname, a))
        o.append("#endif")
        o.append("#endif")
        o.append("")
    return o


def write(path, table, part="INTERFACES"):
    """Replaces a generated part of the header at path. The part is
    between the lines BEGIN GENERATED <part> and END GENERATED <part>."""
    text = open(path).read()
    a = text.index("/* BEGIN GENERATED %s */" % part)
    b = text.index("/* END GENERATED %s */" % part)
    body = "\n".join(emit(table))
    text = text[:a] + "/* BEGIN GENERATED %s */\n" % part + body + "\n" + text[b:]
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



def one(iface, base_chain, pre):
    """Gives the prefixes of a class whose methods all use one prefix."""
    return dict((n, pre) for n in base_chain + [iface])


# The classes of softgfx DirectWrite.
DW_CLASSES = {
    "src/d2d/dwrite_thunks_font.h": [
        ("dwstream", "IDWriteFontFileStream", one("IDWriteFontFileStream", ["IUnknown"], "fs_")),
        ("dwloader", "IDWriteLocalFontFileLoader",
         one("IDWriteLocalFontFileLoader", ["IUnknown", "IDWriteFontFileLoader"], "lfl_")),
        ("dwmemloader", "IDWriteFontFileLoader", one("IDWriteFontFileLoader", ["IUnknown"], "mfl_")),
        ("dwfile", "IDWriteFontFile", one("IDWriteFontFile", ["IUnknown"], "ff_")),
        ("dwstrings", "IDWriteLocalizedStrings", one("IDWriteLocalizedStrings", ["IUnknown"], "ls_")),
        ("dwface", "IDWriteFontFace", one("IDWriteFontFace", ["IUnknown"], "fc_")),
    ],
    "src/d2d/dwrite_thunks_coll.h": [
        ("dwfont", "IDWriteFont", one("IDWriteFont", ["IUnknown"], "fn_")),
        ("dwlist", "IDWriteFontList", one("IDWriteFontList", ["IUnknown"], "fl_")),
        ("dwfamily", "IDWriteFontFamily", one("IDWriteFontFamily", ["IUnknown", "IDWriteFontList"], "fam_")),
        ("dwcoll", "IDWriteFontCollection", one("IDWriteFontCollection", ["IUnknown"], "col_")),
    ],
    "src/d2d/dwrite_thunks_layout.h": [
        ("dwformat", "IDWriteTextFormat", one("IDWriteTextFormat", ["IUnknown"], "tf_")),
        ("dwlayout", "IDWriteTextLayout", one("IDWriteTextLayout", ["IUnknown", "IDWriteTextFormat"], "tl_")),
        ("dwtypo", "IDWriteTypography", one("IDWriteTypography", ["IUnknown"], "ty_")),
        ("dwinline", "IDWriteInlineObject", one("IDWriteInlineObject", ["IUnknown"], "el_")),
    ],
    "src/d2d/dwrite_thunks_factory.h": [
        ("dwparams", "IDWriteRenderingParams", one("IDWriteRenderingParams", ["IUnknown"], "rp_")),
        ("dwnumsub", "IDWriteNumberSubstitution", one("IDWriteNumberSubstitution", ["IUnknown"], "ns_")),
        ("dwfactory", "IDWriteFactory", one("IDWriteFactory", ["IUnknown"], "dwf_")),
    ],
}

# The classes of the softgfx WIC. The bitmap sources share the prefix
# src_ for the methods of IUnknown and IWICBitmapSource.
SRC = {"IUnknown": "src_", "IWICBitmapSource": "src_"}
WIC_CLASSES = {
    "src/wic/wic_thunks_source.h": [
        ("wicbitmap", "IWICBitmap", dict(SRC, IWICBitmap="bm_")),
        ("wicframe", "IWICBitmapFrameDecode", dict(SRC, IWICBitmapFrameDecode="fr_")),
        ("wicconv", "IWICFormatConverter", dict(SRC, IWICFormatConverter="cv_")),
        ("wicscaler", "IWICBitmapScaler", dict(SRC, IWICBitmapScaler="sc_")),
        ("wicclipper", "IWICBitmapClipper", dict(SRC, IWICBitmapClipper="cl_")),
        ("wicflip", "IWICBitmapFlipRotator", dict(SRC, IWICBitmapFlipRotator="fl_")),
        ("wiclock", "IWICBitmapLock", one("IWICBitmapLock", ["IUnknown"], "lk_")),
    ],
    "src/wic/wic_thunks_decoder.h": [
        ("wicdecoder", "IWICBitmapDecoder", one("IWICBitmapDecoder", ["IUnknown"], "dec_")),
    ],
    "src/wic/wic_thunks_factory.h": [
        ("wicpalette", "IWICPalette", one("IWICPalette", ["IUnknown"], "pal_")),
        ("wicstream", "IWICStream", one("IWICStream", ["IUnknown", "ISequentialStream", "IStream"], "st_")),
        ("wicfactory", "IWICImagingFactory", one("IWICImagingFactory", ["IUnknown"], "wf_")),
    ],
}


def emit_thunks(table, classes, guard):
    """Gives the lines of a file of thunks and vtables."""
    api = "DirectWrite" if "dwrite" in guard else "WIC" if "wic" in guard else "Direct2D"
    o = ["/* %s - the vtables of softgfx %s objects." % (guard.split("/")[-1], api), " *",
         " * This file comes from tools/gen-d2d1.py. Do not change it by hand.", " *",
         " * Part of clang-retro softgfx.", " * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception", " */", ""]
    for cname, iface, prefixes in classes:
        entries = []
        for dname, _, _, ms in chain(table, iface):
            pre = prefixes[dname]
            for mt in ms:
                typ, agg, mname, params = parse(mt)
                tname = "%s_%s" % (cname, field(dname, mt))
                if overrides(mt):
                    mname += "At"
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
    write("include/dwrite.h", DWRITE)
    for path, classes in CLASSES.items():
        open(path, "w").write("\n".join(emit_thunks(D2D1, classes, path)))
    for path, classes in DW_CLASSES.items():
        open(path, "w").write("\n".join(emit_thunks(DWRITE, classes, path)))
    write("include/sgfx_objidl.h", STREAM, "STREAMS")
    write("include/wincodec.h", WIC)
    for path, classes in WIC_CLASSES.items():
        open(path, "w").write("\n".join(emit_thunks(STREAM + WIC, classes, path)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
