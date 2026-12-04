/* target_thunks.h - the vtables of softgfx Direct2D objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls rt_QueryInterface for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_QueryInterface(ID2D1RenderTarget *This, REFIID riid, void **ppvObject) {
  return rt_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls rt_AddRef for ID2D1RenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtbase_AddRef(ID2D1RenderTarget *This) {
  return rt_AddRef((IUnknown *)This);
}
/* Calls rt_Release for ID2D1RenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtbase_Release(ID2D1RenderTarget *This) {
  return rt_Release((IUnknown *)This);
}
/* Calls rt_GetFactory for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_GetFactory(ID2D1RenderTarget *This, ID2D1Factory **factory) {
  rt_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls rt_CreateBitmap for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateBitmap(ID2D1RenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmap((ID2D1RenderTarget *)This, size, srcData, pitch, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapFromWicBitmap for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateBitmapFromWicBitmap(ID2D1RenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmapFromWicBitmap((ID2D1RenderTarget *)This, wicBitmapSource, bitmapProperties, bitmap);
}
/* Calls rt_CreateSharedBitmap for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateSharedBitmap(ID2D1RenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateSharedBitmap((ID2D1RenderTarget *)This, riid, data, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapBrush for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateBitmapBrush(ID2D1RenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush) {
  return rt_CreateBitmapBrush((ID2D1RenderTarget *)This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush);
}
/* Calls rt_CreateSolidColorBrush for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateSolidColorBrush(ID2D1RenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush) {
  return rt_CreateSolidColorBrush((ID2D1RenderTarget *)This, color, brushProperties, solidColorBrush);
}
/* Calls rt_CreateGradientStopCollection for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateGradientStopCollection(ID2D1RenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection) {
  return rt_CreateGradientStopCollection((ID2D1RenderTarget *)This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection);
}
/* Calls rt_CreateLinearGradientBrush for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateLinearGradientBrush(ID2D1RenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush) {
  return rt_CreateLinearGradientBrush((ID2D1RenderTarget *)This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush);
}
/* Calls rt_CreateRadialGradientBrush for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateRadialGradientBrush(ID2D1RenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush) {
  return rt_CreateRadialGradientBrush((ID2D1RenderTarget *)This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush);
}
/* Calls rt_CreateCompatibleRenderTarget for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateCompatibleRenderTarget(ID2D1RenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget) {
  return rt_CreateCompatibleRenderTarget((ID2D1RenderTarget *)This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget);
}
/* Calls rt_CreateLayer for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateLayer(ID2D1RenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer) {
  return rt_CreateLayer((ID2D1RenderTarget *)This, size, layer);
}
/* Calls rt_CreateMesh for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_CreateMesh(ID2D1RenderTarget *This, ID2D1Mesh **mesh) {
  return rt_CreateMesh((ID2D1RenderTarget *)This, mesh);
}
/* Calls rt_DrawLine for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawLine(ID2D1RenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawLine((ID2D1RenderTarget *)This, point0, point1, brush, strokeWidth, strokeStyle);
}
/* Calls rt_DrawRectangle for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawRectangle(ID2D1RenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRectangle((ID2D1RenderTarget *)This, rect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRectangle for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_FillRectangle(ID2D1RenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush) {
  rt_FillRectangle((ID2D1RenderTarget *)This, rect, brush);
}
/* Calls rt_DrawRoundedRectangle for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawRoundedRectangle(ID2D1RenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRoundedRectangle for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_FillRoundedRectangle(ID2D1RenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush) {
  rt_FillRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush);
}
/* Calls rt_DrawEllipse for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawEllipse(ID2D1RenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawEllipse((ID2D1RenderTarget *)This, ellipse, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillEllipse for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_FillEllipse(ID2D1RenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush) {
  rt_FillEllipse((ID2D1RenderTarget *)This, ellipse, brush);
}
/* Calls rt_DrawGeometry for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawGeometry(ID2D1RenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawGeometry((ID2D1RenderTarget *)This, geometry, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillGeometry for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_FillGeometry(ID2D1RenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush) {
  rt_FillGeometry((ID2D1RenderTarget *)This, geometry, brush, opacityBrush);
}
/* Calls rt_FillMesh for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_FillMesh(ID2D1RenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush) {
  rt_FillMesh((ID2D1RenderTarget *)This, mesh, brush);
}
/* Calls rt_FillOpacityMask for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_FillOpacityMask(ID2D1RenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle) {
  rt_FillOpacityMask((ID2D1RenderTarget *)This, opacityMask, brush, content, destinationRectangle, sourceRectangle);
}
/* Calls rt_DrawBitmap for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawBitmap(ID2D1RenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle) {
  rt_DrawBitmap((ID2D1RenderTarget *)This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle);
}
/* Calls rt_DrawText for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawText(ID2D1RenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawText((ID2D1RenderTarget *)This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode);
}
/* Calls rt_DrawTextLayout for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawTextLayout(ID2D1RenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options) {
  rt_DrawTextLayout((ID2D1RenderTarget *)This, origin, textLayout, defaultForegroundBrush, options);
}
/* Calls rt_DrawGlyphRun for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_DrawGlyphRun(ID2D1RenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawGlyphRun((ID2D1RenderTarget *)This, baselineOrigin, glyphRun, foregroundBrush, measuringMode);
}
/* Calls rt_SetTransform for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_SetTransform(ID2D1RenderTarget *This, const D2D1_MATRIX_3X2_F *transform) {
  rt_SetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_GetTransform for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_GetTransform(ID2D1RenderTarget *This, D2D1_MATRIX_3X2_F *transform) {
  rt_GetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_SetAntialiasMode for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_SetAntialiasMode(ID2D1RenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_SetAntialiasMode((ID2D1RenderTarget *)This, antialiasMode);
}
/* Calls rt_GetAntialiasMode for ID2D1RenderTarget. */
static D2D_METHOD D2D1_ANTIALIAS_MODE STDMETHODCALLTYPE rtbase_GetAntialiasMode(ID2D1RenderTarget *This) {
  return rt_GetAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextAntialiasMode for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_SetTextAntialiasMode(ID2D1RenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode) {
  rt_SetTextAntialiasMode((ID2D1RenderTarget *)This, textAntialiasMode);
}
/* Calls rt_GetTextAntialiasMode for ID2D1RenderTarget. */
static D2D_METHOD D2D1_TEXT_ANTIALIAS_MODE STDMETHODCALLTYPE rtbase_GetTextAntialiasMode(ID2D1RenderTarget *This) {
  return rt_GetTextAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextRenderingParams for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_SetTextRenderingParams(ID2D1RenderTarget *This, IDWriteRenderingParams *textRenderingParams) {
  rt_SetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_GetTextRenderingParams for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_GetTextRenderingParams(ID2D1RenderTarget *This, IDWriteRenderingParams **textRenderingParams) {
  rt_GetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_SetTags for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_SetTags(ID2D1RenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2) {
  rt_SetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetTags for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_GetTags(ID2D1RenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  rt_GetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_PushLayer for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_PushLayer(ID2D1RenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer) {
  rt_PushLayer((ID2D1RenderTarget *)This, layerParameters, layer);
}
/* Calls rt_PopLayer for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_PopLayer(ID2D1RenderTarget *This) {
  rt_PopLayer((ID2D1RenderTarget *)This);
}
/* Calls rt_Flush for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_Flush(ID2D1RenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_Flush((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_SaveDrawingState for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_SaveDrawingState(ID2D1RenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_SaveDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_RestoreDrawingState for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_RestoreDrawingState(ID2D1RenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_RestoreDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_PushAxisAlignedClip for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_PushAxisAlignedClip(ID2D1RenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_PushAxisAlignedClip((ID2D1RenderTarget *)This, clipRect, antialiasMode);
}
/* Calls rt_PopAxisAlignedClip for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_PopAxisAlignedClip(ID2D1RenderTarget *This) {
  rt_PopAxisAlignedClip((ID2D1RenderTarget *)This);
}
/* Calls rt_Clear for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_Clear(ID2D1RenderTarget *This, const D2D1_COLOR_F *clearColor) {
  rt_Clear((ID2D1RenderTarget *)This, clearColor);
}
/* Calls rt_BeginDraw for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_BeginDraw(ID2D1RenderTarget *This) {
  rt_BeginDraw((ID2D1RenderTarget *)This);
}
/* Calls rt_EndDraw for ID2D1RenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbase_EndDraw(ID2D1RenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_EndDraw((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetPixelFormat for ID2D1RenderTarget. */
static D2D_METHOD D2D1_PIXEL_FORMAT *STDMETHODCALLTYPE rtbase_GetPixelFormat(ID2D1RenderTarget *This, D2D1_PIXEL_FORMAT *__ret) {
  return rt_GetPixelFormat((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_SetDpi for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_SetDpi(ID2D1RenderTarget *This, FLOAT dpiX, FLOAT dpiY) {
  rt_SetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetDpi for ID2D1RenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbase_GetDpi(ID2D1RenderTarget *This, FLOAT *dpiX, FLOAT *dpiY) {
  rt_GetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetSize for ID2D1RenderTarget. */
static D2D_METHOD D2D1_SIZE_F *STDMETHODCALLTYPE rtbase_GetSize(ID2D1RenderTarget *This, D2D1_SIZE_F *__ret) {
  return rt_GetSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetPixelSize for ID2D1RenderTarget. */
static D2D_METHOD D2D1_SIZE_U *STDMETHODCALLTYPE rtbase_GetPixelSize(ID2D1RenderTarget *This, D2D1_SIZE_U *__ret) {
  return rt_GetPixelSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetMaximumBitmapSize for ID2D1RenderTarget. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE rtbase_GetMaximumBitmapSize(ID2D1RenderTarget *This) {
  return rt_GetMaximumBitmapSize((ID2D1RenderTarget *)This);
}
/* Calls rt_IsSupported for ID2D1RenderTarget. */
static D2D_METHOD BOOL STDMETHODCALLTYPE rtbase_IsSupported(ID2D1RenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties) {
  return rt_IsSupported((ID2D1RenderTarget *)This, renderTargetProperties);
}
static const ID2D1RenderTargetVtbl rtbase_vtbl = {
    rtbase_QueryInterface,
    rtbase_AddRef,
    rtbase_Release,
    rtbase_GetFactory,
    rtbase_CreateBitmap,
    rtbase_CreateBitmapFromWicBitmap,
    rtbase_CreateSharedBitmap,
    rtbase_CreateBitmapBrush,
    rtbase_CreateSolidColorBrush,
    rtbase_CreateGradientStopCollection,
    rtbase_CreateLinearGradientBrush,
    rtbase_CreateRadialGradientBrush,
    rtbase_CreateCompatibleRenderTarget,
    rtbase_CreateLayer,
    rtbase_CreateMesh,
    rtbase_DrawLine,
    rtbase_DrawRectangle,
    rtbase_FillRectangle,
    rtbase_DrawRoundedRectangle,
    rtbase_FillRoundedRectangle,
    rtbase_DrawEllipse,
    rtbase_FillEllipse,
    rtbase_DrawGeometry,
    rtbase_FillGeometry,
    rtbase_FillMesh,
    rtbase_FillOpacityMask,
    rtbase_DrawBitmap,
    rtbase_DrawText,
    rtbase_DrawTextLayout,
    rtbase_DrawGlyphRun,
    rtbase_SetTransform,
    rtbase_GetTransform,
    rtbase_SetAntialiasMode,
    rtbase_GetAntialiasMode,
    rtbase_SetTextAntialiasMode,
    rtbase_GetTextAntialiasMode,
    rtbase_SetTextRenderingParams,
    rtbase_GetTextRenderingParams,
    rtbase_SetTags,
    rtbase_GetTags,
    rtbase_PushLayer,
    rtbase_PopLayer,
    rtbase_Flush,
    rtbase_SaveDrawingState,
    rtbase_RestoreDrawingState,
    rtbase_PushAxisAlignedClip,
    rtbase_PopAxisAlignedClip,
    rtbase_Clear,
    rtbase_BeginDraw,
    rtbase_EndDraw,
    rtbase_GetPixelFormat,
    rtbase_SetDpi,
    rtbase_GetDpi,
    rtbase_GetSize,
    rtbase_GetPixelSize,
    rtbase_GetMaximumBitmapSize,
    rtbase_IsSupported,
};

/* Calls rt_QueryInterface for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_QueryInterface(ID2D1BitmapRenderTarget *This, REFIID riid, void **ppvObject) {
  return rt_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls rt_AddRef for ID2D1BitmapRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtbitmap_AddRef(ID2D1BitmapRenderTarget *This) {
  return rt_AddRef((IUnknown *)This);
}
/* Calls rt_Release for ID2D1BitmapRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtbitmap_Release(ID2D1BitmapRenderTarget *This) {
  return rt_Release((IUnknown *)This);
}
/* Calls rt_GetFactory for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_GetFactory(ID2D1BitmapRenderTarget *This, ID2D1Factory **factory) {
  rt_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls rt_CreateBitmap for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateBitmap(ID2D1BitmapRenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmap((ID2D1RenderTarget *)This, size, srcData, pitch, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapFromWicBitmap for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateBitmapFromWicBitmap(ID2D1BitmapRenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmapFromWicBitmap((ID2D1RenderTarget *)This, wicBitmapSource, bitmapProperties, bitmap);
}
/* Calls rt_CreateSharedBitmap for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateSharedBitmap(ID2D1BitmapRenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateSharedBitmap((ID2D1RenderTarget *)This, riid, data, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapBrush for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateBitmapBrush(ID2D1BitmapRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush) {
  return rt_CreateBitmapBrush((ID2D1RenderTarget *)This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush);
}
/* Calls rt_CreateSolidColorBrush for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateSolidColorBrush(ID2D1BitmapRenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush) {
  return rt_CreateSolidColorBrush((ID2D1RenderTarget *)This, color, brushProperties, solidColorBrush);
}
/* Calls rt_CreateGradientStopCollection for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateGradientStopCollection(ID2D1BitmapRenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection) {
  return rt_CreateGradientStopCollection((ID2D1RenderTarget *)This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection);
}
/* Calls rt_CreateLinearGradientBrush for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateLinearGradientBrush(ID2D1BitmapRenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush) {
  return rt_CreateLinearGradientBrush((ID2D1RenderTarget *)This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush);
}
/* Calls rt_CreateRadialGradientBrush for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateRadialGradientBrush(ID2D1BitmapRenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush) {
  return rt_CreateRadialGradientBrush((ID2D1RenderTarget *)This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush);
}
/* Calls rt_CreateCompatibleRenderTarget for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateCompatibleRenderTarget(ID2D1BitmapRenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget) {
  return rt_CreateCompatibleRenderTarget((ID2D1RenderTarget *)This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget);
}
/* Calls rt_CreateLayer for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateLayer(ID2D1BitmapRenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer) {
  return rt_CreateLayer((ID2D1RenderTarget *)This, size, layer);
}
/* Calls rt_CreateMesh for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_CreateMesh(ID2D1BitmapRenderTarget *This, ID2D1Mesh **mesh) {
  return rt_CreateMesh((ID2D1RenderTarget *)This, mesh);
}
/* Calls rt_DrawLine for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawLine(ID2D1BitmapRenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawLine((ID2D1RenderTarget *)This, point0, point1, brush, strokeWidth, strokeStyle);
}
/* Calls rt_DrawRectangle for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawRectangle(ID2D1BitmapRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRectangle((ID2D1RenderTarget *)This, rect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRectangle for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_FillRectangle(ID2D1BitmapRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush) {
  rt_FillRectangle((ID2D1RenderTarget *)This, rect, brush);
}
/* Calls rt_DrawRoundedRectangle for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawRoundedRectangle(ID2D1BitmapRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRoundedRectangle for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_FillRoundedRectangle(ID2D1BitmapRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush) {
  rt_FillRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush);
}
/* Calls rt_DrawEllipse for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawEllipse(ID2D1BitmapRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawEllipse((ID2D1RenderTarget *)This, ellipse, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillEllipse for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_FillEllipse(ID2D1BitmapRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush) {
  rt_FillEllipse((ID2D1RenderTarget *)This, ellipse, brush);
}
/* Calls rt_DrawGeometry for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawGeometry(ID2D1BitmapRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawGeometry((ID2D1RenderTarget *)This, geometry, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillGeometry for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_FillGeometry(ID2D1BitmapRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush) {
  rt_FillGeometry((ID2D1RenderTarget *)This, geometry, brush, opacityBrush);
}
/* Calls rt_FillMesh for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_FillMesh(ID2D1BitmapRenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush) {
  rt_FillMesh((ID2D1RenderTarget *)This, mesh, brush);
}
/* Calls rt_FillOpacityMask for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_FillOpacityMask(ID2D1BitmapRenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle) {
  rt_FillOpacityMask((ID2D1RenderTarget *)This, opacityMask, brush, content, destinationRectangle, sourceRectangle);
}
/* Calls rt_DrawBitmap for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawBitmap(ID2D1BitmapRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle) {
  rt_DrawBitmap((ID2D1RenderTarget *)This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle);
}
/* Calls rt_DrawText for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawText(ID2D1BitmapRenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawText((ID2D1RenderTarget *)This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode);
}
/* Calls rt_DrawTextLayout for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawTextLayout(ID2D1BitmapRenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options) {
  rt_DrawTextLayout((ID2D1RenderTarget *)This, origin, textLayout, defaultForegroundBrush, options);
}
/* Calls rt_DrawGlyphRun for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_DrawGlyphRun(ID2D1BitmapRenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawGlyphRun((ID2D1RenderTarget *)This, baselineOrigin, glyphRun, foregroundBrush, measuringMode);
}
/* Calls rt_SetTransform for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_SetTransform(ID2D1BitmapRenderTarget *This, const D2D1_MATRIX_3X2_F *transform) {
  rt_SetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_GetTransform for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_GetTransform(ID2D1BitmapRenderTarget *This, D2D1_MATRIX_3X2_F *transform) {
  rt_GetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_SetAntialiasMode for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_SetAntialiasMode(ID2D1BitmapRenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_SetAntialiasMode((ID2D1RenderTarget *)This, antialiasMode);
}
/* Calls rt_GetAntialiasMode for ID2D1BitmapRenderTarget. */
static D2D_METHOD D2D1_ANTIALIAS_MODE STDMETHODCALLTYPE rtbitmap_GetAntialiasMode(ID2D1BitmapRenderTarget *This) {
  return rt_GetAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextAntialiasMode for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_SetTextAntialiasMode(ID2D1BitmapRenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode) {
  rt_SetTextAntialiasMode((ID2D1RenderTarget *)This, textAntialiasMode);
}
/* Calls rt_GetTextAntialiasMode for ID2D1BitmapRenderTarget. */
static D2D_METHOD D2D1_TEXT_ANTIALIAS_MODE STDMETHODCALLTYPE rtbitmap_GetTextAntialiasMode(ID2D1BitmapRenderTarget *This) {
  return rt_GetTextAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextRenderingParams for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_SetTextRenderingParams(ID2D1BitmapRenderTarget *This, IDWriteRenderingParams *textRenderingParams) {
  rt_SetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_GetTextRenderingParams for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_GetTextRenderingParams(ID2D1BitmapRenderTarget *This, IDWriteRenderingParams **textRenderingParams) {
  rt_GetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_SetTags for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_SetTags(ID2D1BitmapRenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2) {
  rt_SetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetTags for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_GetTags(ID2D1BitmapRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  rt_GetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_PushLayer for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_PushLayer(ID2D1BitmapRenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer) {
  rt_PushLayer((ID2D1RenderTarget *)This, layerParameters, layer);
}
/* Calls rt_PopLayer for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_PopLayer(ID2D1BitmapRenderTarget *This) {
  rt_PopLayer((ID2D1RenderTarget *)This);
}
/* Calls rt_Flush for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_Flush(ID2D1BitmapRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_Flush((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_SaveDrawingState for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_SaveDrawingState(ID2D1BitmapRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_SaveDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_RestoreDrawingState for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_RestoreDrawingState(ID2D1BitmapRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_RestoreDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_PushAxisAlignedClip for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_PushAxisAlignedClip(ID2D1BitmapRenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_PushAxisAlignedClip((ID2D1RenderTarget *)This, clipRect, antialiasMode);
}
/* Calls rt_PopAxisAlignedClip for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_PopAxisAlignedClip(ID2D1BitmapRenderTarget *This) {
  rt_PopAxisAlignedClip((ID2D1RenderTarget *)This);
}
/* Calls rt_Clear for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_Clear(ID2D1BitmapRenderTarget *This, const D2D1_COLOR_F *clearColor) {
  rt_Clear((ID2D1RenderTarget *)This, clearColor);
}
/* Calls rt_BeginDraw for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_BeginDraw(ID2D1BitmapRenderTarget *This) {
  rt_BeginDraw((ID2D1RenderTarget *)This);
}
/* Calls rt_EndDraw for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_EndDraw(ID2D1BitmapRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_EndDraw((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetPixelFormat for ID2D1BitmapRenderTarget. */
static D2D_METHOD D2D1_PIXEL_FORMAT *STDMETHODCALLTYPE rtbitmap_GetPixelFormat(ID2D1BitmapRenderTarget *This, D2D1_PIXEL_FORMAT *__ret) {
  return rt_GetPixelFormat((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_SetDpi for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_SetDpi(ID2D1BitmapRenderTarget *This, FLOAT dpiX, FLOAT dpiY) {
  rt_SetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetDpi for ID2D1BitmapRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtbitmap_GetDpi(ID2D1BitmapRenderTarget *This, FLOAT *dpiX, FLOAT *dpiY) {
  rt_GetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetSize for ID2D1BitmapRenderTarget. */
static D2D_METHOD D2D1_SIZE_F *STDMETHODCALLTYPE rtbitmap_GetSize(ID2D1BitmapRenderTarget *This, D2D1_SIZE_F *__ret) {
  return rt_GetSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetPixelSize for ID2D1BitmapRenderTarget. */
static D2D_METHOD D2D1_SIZE_U *STDMETHODCALLTYPE rtbitmap_GetPixelSize(ID2D1BitmapRenderTarget *This, D2D1_SIZE_U *__ret) {
  return rt_GetPixelSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetMaximumBitmapSize for ID2D1BitmapRenderTarget. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE rtbitmap_GetMaximumBitmapSize(ID2D1BitmapRenderTarget *This) {
  return rt_GetMaximumBitmapSize((ID2D1RenderTarget *)This);
}
/* Calls rt_IsSupported for ID2D1BitmapRenderTarget. */
static D2D_METHOD BOOL STDMETHODCALLTYPE rtbitmap_IsSupported(ID2D1BitmapRenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties) {
  return rt_IsSupported((ID2D1RenderTarget *)This, renderTargetProperties);
}
/* Calls brt_GetBitmap for ID2D1BitmapRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtbitmap_GetBitmap(ID2D1BitmapRenderTarget *This, ID2D1Bitmap **bitmap) {
  return brt_GetBitmap((ID2D1BitmapRenderTarget *)This, bitmap);
}
static const ID2D1BitmapRenderTargetVtbl rtbitmap_vtbl = {
    rtbitmap_QueryInterface,
    rtbitmap_AddRef,
    rtbitmap_Release,
    rtbitmap_GetFactory,
    rtbitmap_CreateBitmap,
    rtbitmap_CreateBitmapFromWicBitmap,
    rtbitmap_CreateSharedBitmap,
    rtbitmap_CreateBitmapBrush,
    rtbitmap_CreateSolidColorBrush,
    rtbitmap_CreateGradientStopCollection,
    rtbitmap_CreateLinearGradientBrush,
    rtbitmap_CreateRadialGradientBrush,
    rtbitmap_CreateCompatibleRenderTarget,
    rtbitmap_CreateLayer,
    rtbitmap_CreateMesh,
    rtbitmap_DrawLine,
    rtbitmap_DrawRectangle,
    rtbitmap_FillRectangle,
    rtbitmap_DrawRoundedRectangle,
    rtbitmap_FillRoundedRectangle,
    rtbitmap_DrawEllipse,
    rtbitmap_FillEllipse,
    rtbitmap_DrawGeometry,
    rtbitmap_FillGeometry,
    rtbitmap_FillMesh,
    rtbitmap_FillOpacityMask,
    rtbitmap_DrawBitmap,
    rtbitmap_DrawText,
    rtbitmap_DrawTextLayout,
    rtbitmap_DrawGlyphRun,
    rtbitmap_SetTransform,
    rtbitmap_GetTransform,
    rtbitmap_SetAntialiasMode,
    rtbitmap_GetAntialiasMode,
    rtbitmap_SetTextAntialiasMode,
    rtbitmap_GetTextAntialiasMode,
    rtbitmap_SetTextRenderingParams,
    rtbitmap_GetTextRenderingParams,
    rtbitmap_SetTags,
    rtbitmap_GetTags,
    rtbitmap_PushLayer,
    rtbitmap_PopLayer,
    rtbitmap_Flush,
    rtbitmap_SaveDrawingState,
    rtbitmap_RestoreDrawingState,
    rtbitmap_PushAxisAlignedClip,
    rtbitmap_PopAxisAlignedClip,
    rtbitmap_Clear,
    rtbitmap_BeginDraw,
    rtbitmap_EndDraw,
    rtbitmap_GetPixelFormat,
    rtbitmap_SetDpi,
    rtbitmap_GetDpi,
    rtbitmap_GetSize,
    rtbitmap_GetPixelSize,
    rtbitmap_GetMaximumBitmapSize,
    rtbitmap_IsSupported,
    rtbitmap_GetBitmap,
};

/* Calls rt_QueryInterface for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_QueryInterface(ID2D1HwndRenderTarget *This, REFIID riid, void **ppvObject) {
  return rt_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls rt_AddRef for ID2D1HwndRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rthwnd_AddRef(ID2D1HwndRenderTarget *This) {
  return rt_AddRef((IUnknown *)This);
}
/* Calls rt_Release for ID2D1HwndRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rthwnd_Release(ID2D1HwndRenderTarget *This) {
  return rt_Release((IUnknown *)This);
}
/* Calls rt_GetFactory for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_GetFactory(ID2D1HwndRenderTarget *This, ID2D1Factory **factory) {
  rt_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls rt_CreateBitmap for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateBitmap(ID2D1HwndRenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmap((ID2D1RenderTarget *)This, size, srcData, pitch, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapFromWicBitmap for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateBitmapFromWicBitmap(ID2D1HwndRenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmapFromWicBitmap((ID2D1RenderTarget *)This, wicBitmapSource, bitmapProperties, bitmap);
}
/* Calls rt_CreateSharedBitmap for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateSharedBitmap(ID2D1HwndRenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateSharedBitmap((ID2D1RenderTarget *)This, riid, data, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapBrush for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateBitmapBrush(ID2D1HwndRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush) {
  return rt_CreateBitmapBrush((ID2D1RenderTarget *)This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush);
}
/* Calls rt_CreateSolidColorBrush for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateSolidColorBrush(ID2D1HwndRenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush) {
  return rt_CreateSolidColorBrush((ID2D1RenderTarget *)This, color, brushProperties, solidColorBrush);
}
/* Calls rt_CreateGradientStopCollection for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateGradientStopCollection(ID2D1HwndRenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection) {
  return rt_CreateGradientStopCollection((ID2D1RenderTarget *)This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection);
}
/* Calls rt_CreateLinearGradientBrush for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateLinearGradientBrush(ID2D1HwndRenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush) {
  return rt_CreateLinearGradientBrush((ID2D1RenderTarget *)This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush);
}
/* Calls rt_CreateRadialGradientBrush for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateRadialGradientBrush(ID2D1HwndRenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush) {
  return rt_CreateRadialGradientBrush((ID2D1RenderTarget *)This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush);
}
/* Calls rt_CreateCompatibleRenderTarget for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateCompatibleRenderTarget(ID2D1HwndRenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget) {
  return rt_CreateCompatibleRenderTarget((ID2D1RenderTarget *)This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget);
}
/* Calls rt_CreateLayer for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateLayer(ID2D1HwndRenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer) {
  return rt_CreateLayer((ID2D1RenderTarget *)This, size, layer);
}
/* Calls rt_CreateMesh for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_CreateMesh(ID2D1HwndRenderTarget *This, ID2D1Mesh **mesh) {
  return rt_CreateMesh((ID2D1RenderTarget *)This, mesh);
}
/* Calls rt_DrawLine for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawLine(ID2D1HwndRenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawLine((ID2D1RenderTarget *)This, point0, point1, brush, strokeWidth, strokeStyle);
}
/* Calls rt_DrawRectangle for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawRectangle(ID2D1HwndRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRectangle((ID2D1RenderTarget *)This, rect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRectangle for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_FillRectangle(ID2D1HwndRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush) {
  rt_FillRectangle((ID2D1RenderTarget *)This, rect, brush);
}
/* Calls rt_DrawRoundedRectangle for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawRoundedRectangle(ID2D1HwndRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRoundedRectangle for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_FillRoundedRectangle(ID2D1HwndRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush) {
  rt_FillRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush);
}
/* Calls rt_DrawEllipse for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawEllipse(ID2D1HwndRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawEllipse((ID2D1RenderTarget *)This, ellipse, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillEllipse for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_FillEllipse(ID2D1HwndRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush) {
  rt_FillEllipse((ID2D1RenderTarget *)This, ellipse, brush);
}
/* Calls rt_DrawGeometry for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawGeometry(ID2D1HwndRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawGeometry((ID2D1RenderTarget *)This, geometry, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillGeometry for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_FillGeometry(ID2D1HwndRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush) {
  rt_FillGeometry((ID2D1RenderTarget *)This, geometry, brush, opacityBrush);
}
/* Calls rt_FillMesh for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_FillMesh(ID2D1HwndRenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush) {
  rt_FillMesh((ID2D1RenderTarget *)This, mesh, brush);
}
/* Calls rt_FillOpacityMask for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_FillOpacityMask(ID2D1HwndRenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle) {
  rt_FillOpacityMask((ID2D1RenderTarget *)This, opacityMask, brush, content, destinationRectangle, sourceRectangle);
}
/* Calls rt_DrawBitmap for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawBitmap(ID2D1HwndRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle) {
  rt_DrawBitmap((ID2D1RenderTarget *)This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle);
}
/* Calls rt_DrawText for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawText(ID2D1HwndRenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawText((ID2D1RenderTarget *)This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode);
}
/* Calls rt_DrawTextLayout for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawTextLayout(ID2D1HwndRenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options) {
  rt_DrawTextLayout((ID2D1RenderTarget *)This, origin, textLayout, defaultForegroundBrush, options);
}
/* Calls rt_DrawGlyphRun for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_DrawGlyphRun(ID2D1HwndRenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawGlyphRun((ID2D1RenderTarget *)This, baselineOrigin, glyphRun, foregroundBrush, measuringMode);
}
/* Calls rt_SetTransform for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_SetTransform(ID2D1HwndRenderTarget *This, const D2D1_MATRIX_3X2_F *transform) {
  rt_SetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_GetTransform for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_GetTransform(ID2D1HwndRenderTarget *This, D2D1_MATRIX_3X2_F *transform) {
  rt_GetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_SetAntialiasMode for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_SetAntialiasMode(ID2D1HwndRenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_SetAntialiasMode((ID2D1RenderTarget *)This, antialiasMode);
}
/* Calls rt_GetAntialiasMode for ID2D1HwndRenderTarget. */
static D2D_METHOD D2D1_ANTIALIAS_MODE STDMETHODCALLTYPE rthwnd_GetAntialiasMode(ID2D1HwndRenderTarget *This) {
  return rt_GetAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextAntialiasMode for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_SetTextAntialiasMode(ID2D1HwndRenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode) {
  rt_SetTextAntialiasMode((ID2D1RenderTarget *)This, textAntialiasMode);
}
/* Calls rt_GetTextAntialiasMode for ID2D1HwndRenderTarget. */
static D2D_METHOD D2D1_TEXT_ANTIALIAS_MODE STDMETHODCALLTYPE rthwnd_GetTextAntialiasMode(ID2D1HwndRenderTarget *This) {
  return rt_GetTextAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextRenderingParams for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_SetTextRenderingParams(ID2D1HwndRenderTarget *This, IDWriteRenderingParams *textRenderingParams) {
  rt_SetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_GetTextRenderingParams for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_GetTextRenderingParams(ID2D1HwndRenderTarget *This, IDWriteRenderingParams **textRenderingParams) {
  rt_GetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_SetTags for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_SetTags(ID2D1HwndRenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2) {
  rt_SetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetTags for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_GetTags(ID2D1HwndRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  rt_GetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_PushLayer for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_PushLayer(ID2D1HwndRenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer) {
  rt_PushLayer((ID2D1RenderTarget *)This, layerParameters, layer);
}
/* Calls rt_PopLayer for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_PopLayer(ID2D1HwndRenderTarget *This) {
  rt_PopLayer((ID2D1RenderTarget *)This);
}
/* Calls rt_Flush for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_Flush(ID2D1HwndRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_Flush((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_SaveDrawingState for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_SaveDrawingState(ID2D1HwndRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_SaveDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_RestoreDrawingState for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_RestoreDrawingState(ID2D1HwndRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_RestoreDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_PushAxisAlignedClip for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_PushAxisAlignedClip(ID2D1HwndRenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_PushAxisAlignedClip((ID2D1RenderTarget *)This, clipRect, antialiasMode);
}
/* Calls rt_PopAxisAlignedClip for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_PopAxisAlignedClip(ID2D1HwndRenderTarget *This) {
  rt_PopAxisAlignedClip((ID2D1RenderTarget *)This);
}
/* Calls rt_Clear for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_Clear(ID2D1HwndRenderTarget *This, const D2D1_COLOR_F *clearColor) {
  rt_Clear((ID2D1RenderTarget *)This, clearColor);
}
/* Calls rt_BeginDraw for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_BeginDraw(ID2D1HwndRenderTarget *This) {
  rt_BeginDraw((ID2D1RenderTarget *)This);
}
/* Calls rt_EndDraw for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_EndDraw(ID2D1HwndRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_EndDraw((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetPixelFormat for ID2D1HwndRenderTarget. */
static D2D_METHOD D2D1_PIXEL_FORMAT *STDMETHODCALLTYPE rthwnd_GetPixelFormat(ID2D1HwndRenderTarget *This, D2D1_PIXEL_FORMAT *__ret) {
  return rt_GetPixelFormat((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_SetDpi for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_SetDpi(ID2D1HwndRenderTarget *This, FLOAT dpiX, FLOAT dpiY) {
  rt_SetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetDpi for ID2D1HwndRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rthwnd_GetDpi(ID2D1HwndRenderTarget *This, FLOAT *dpiX, FLOAT *dpiY) {
  rt_GetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetSize for ID2D1HwndRenderTarget. */
static D2D_METHOD D2D1_SIZE_F *STDMETHODCALLTYPE rthwnd_GetSize(ID2D1HwndRenderTarget *This, D2D1_SIZE_F *__ret) {
  return rt_GetSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetPixelSize for ID2D1HwndRenderTarget. */
static D2D_METHOD D2D1_SIZE_U *STDMETHODCALLTYPE rthwnd_GetPixelSize(ID2D1HwndRenderTarget *This, D2D1_SIZE_U *__ret) {
  return rt_GetPixelSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetMaximumBitmapSize for ID2D1HwndRenderTarget. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE rthwnd_GetMaximumBitmapSize(ID2D1HwndRenderTarget *This) {
  return rt_GetMaximumBitmapSize((ID2D1RenderTarget *)This);
}
/* Calls rt_IsSupported for ID2D1HwndRenderTarget. */
static D2D_METHOD BOOL STDMETHODCALLTYPE rthwnd_IsSupported(ID2D1HwndRenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties) {
  return rt_IsSupported((ID2D1RenderTarget *)This, renderTargetProperties);
}
/* Calls hrt_CheckWindowState for ID2D1HwndRenderTarget. */
static D2D_METHOD D2D1_WINDOW_STATE STDMETHODCALLTYPE rthwnd_CheckWindowState(ID2D1HwndRenderTarget *This) {
  return hrt_CheckWindowState((ID2D1HwndRenderTarget *)This);
}
/* Calls hrt_Resize for ID2D1HwndRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rthwnd_Resize(ID2D1HwndRenderTarget *This, const D2D1_SIZE_U *pixelSize) {
  return hrt_Resize((ID2D1HwndRenderTarget *)This, pixelSize);
}
/* Calls hrt_GetHwnd for ID2D1HwndRenderTarget. */
static D2D_METHOD HWND STDMETHODCALLTYPE rthwnd_GetHwnd(ID2D1HwndRenderTarget *This) {
  return hrt_GetHwnd((ID2D1HwndRenderTarget *)This);
}
static const ID2D1HwndRenderTargetVtbl rthwnd_vtbl = {
    rthwnd_QueryInterface,
    rthwnd_AddRef,
    rthwnd_Release,
    rthwnd_GetFactory,
    rthwnd_CreateBitmap,
    rthwnd_CreateBitmapFromWicBitmap,
    rthwnd_CreateSharedBitmap,
    rthwnd_CreateBitmapBrush,
    rthwnd_CreateSolidColorBrush,
    rthwnd_CreateGradientStopCollection,
    rthwnd_CreateLinearGradientBrush,
    rthwnd_CreateRadialGradientBrush,
    rthwnd_CreateCompatibleRenderTarget,
    rthwnd_CreateLayer,
    rthwnd_CreateMesh,
    rthwnd_DrawLine,
    rthwnd_DrawRectangle,
    rthwnd_FillRectangle,
    rthwnd_DrawRoundedRectangle,
    rthwnd_FillRoundedRectangle,
    rthwnd_DrawEllipse,
    rthwnd_FillEllipse,
    rthwnd_DrawGeometry,
    rthwnd_FillGeometry,
    rthwnd_FillMesh,
    rthwnd_FillOpacityMask,
    rthwnd_DrawBitmap,
    rthwnd_DrawText,
    rthwnd_DrawTextLayout,
    rthwnd_DrawGlyphRun,
    rthwnd_SetTransform,
    rthwnd_GetTransform,
    rthwnd_SetAntialiasMode,
    rthwnd_GetAntialiasMode,
    rthwnd_SetTextAntialiasMode,
    rthwnd_GetTextAntialiasMode,
    rthwnd_SetTextRenderingParams,
    rthwnd_GetTextRenderingParams,
    rthwnd_SetTags,
    rthwnd_GetTags,
    rthwnd_PushLayer,
    rthwnd_PopLayer,
    rthwnd_Flush,
    rthwnd_SaveDrawingState,
    rthwnd_RestoreDrawingState,
    rthwnd_PushAxisAlignedClip,
    rthwnd_PopAxisAlignedClip,
    rthwnd_Clear,
    rthwnd_BeginDraw,
    rthwnd_EndDraw,
    rthwnd_GetPixelFormat,
    rthwnd_SetDpi,
    rthwnd_GetDpi,
    rthwnd_GetSize,
    rthwnd_GetPixelSize,
    rthwnd_GetMaximumBitmapSize,
    rthwnd_IsSupported,
    rthwnd_CheckWindowState,
    rthwnd_Resize,
    rthwnd_GetHwnd,
};

/* Calls rt_QueryInterface for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_QueryInterface(ID2D1DCRenderTarget *This, REFIID riid, void **ppvObject) {
  return rt_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls rt_AddRef for ID2D1DCRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtdc_AddRef(ID2D1DCRenderTarget *This) {
  return rt_AddRef((IUnknown *)This);
}
/* Calls rt_Release for ID2D1DCRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtdc_Release(ID2D1DCRenderTarget *This) {
  return rt_Release((IUnknown *)This);
}
/* Calls rt_GetFactory for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_GetFactory(ID2D1DCRenderTarget *This, ID2D1Factory **factory) {
  rt_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls rt_CreateBitmap for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateBitmap(ID2D1DCRenderTarget *This, D2D1_SIZE_U size, const void *srcData, UINT32 pitch, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmap((ID2D1RenderTarget *)This, size, srcData, pitch, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapFromWicBitmap for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateBitmapFromWicBitmap(ID2D1DCRenderTarget *This, IWICBitmapSource *wicBitmapSource, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateBitmapFromWicBitmap((ID2D1RenderTarget *)This, wicBitmapSource, bitmapProperties, bitmap);
}
/* Calls rt_CreateSharedBitmap for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateSharedBitmap(ID2D1DCRenderTarget *This, REFIID riid, void *data, const D2D1_BITMAP_PROPERTIES *bitmapProperties, ID2D1Bitmap **bitmap) {
  return rt_CreateSharedBitmap((ID2D1RenderTarget *)This, riid, data, bitmapProperties, bitmap);
}
/* Calls rt_CreateBitmapBrush for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateBitmapBrush(ID2D1DCRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_BITMAP_BRUSH_PROPERTIES *bitmapBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1BitmapBrush **bitmapBrush) {
  return rt_CreateBitmapBrush((ID2D1RenderTarget *)This, bitmap, bitmapBrushProperties, brushProperties, bitmapBrush);
}
/* Calls rt_CreateSolidColorBrush for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateSolidColorBrush(ID2D1DCRenderTarget *This, const D2D1_COLOR_F *color, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1SolidColorBrush **solidColorBrush) {
  return rt_CreateSolidColorBrush((ID2D1RenderTarget *)This, color, brushProperties, solidColorBrush);
}
/* Calls rt_CreateGradientStopCollection for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateGradientStopCollection(ID2D1DCRenderTarget *This, const D2D1_GRADIENT_STOP *gradientStops, UINT32 gradientStopsCount, D2D1_GAMMA colorInterpolationGamma, D2D1_EXTEND_MODE extendMode, ID2D1GradientStopCollection **gradientStopCollection) {
  return rt_CreateGradientStopCollection((ID2D1RenderTarget *)This, gradientStops, gradientStopsCount, colorInterpolationGamma, extendMode, gradientStopCollection);
}
/* Calls rt_CreateLinearGradientBrush for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateLinearGradientBrush(ID2D1DCRenderTarget *This, const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES *linearGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1LinearGradientBrush **linearGradientBrush) {
  return rt_CreateLinearGradientBrush((ID2D1RenderTarget *)This, linearGradientBrushProperties, brushProperties, gradientStopCollection, linearGradientBrush);
}
/* Calls rt_CreateRadialGradientBrush for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateRadialGradientBrush(ID2D1DCRenderTarget *This, const D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES *radialGradientBrushProperties, const D2D1_BRUSH_PROPERTIES *brushProperties, ID2D1GradientStopCollection *gradientStopCollection, ID2D1RadialGradientBrush **radialGradientBrush) {
  return rt_CreateRadialGradientBrush((ID2D1RenderTarget *)This, radialGradientBrushProperties, brushProperties, gradientStopCollection, radialGradientBrush);
}
/* Calls rt_CreateCompatibleRenderTarget for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateCompatibleRenderTarget(ID2D1DCRenderTarget *This, const D2D1_SIZE_F *desiredSize, const D2D1_SIZE_U *desiredPixelSize, const D2D1_PIXEL_FORMAT *desiredFormat, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS options, ID2D1BitmapRenderTarget **bitmapRenderTarget) {
  return rt_CreateCompatibleRenderTarget((ID2D1RenderTarget *)This, desiredSize, desiredPixelSize, desiredFormat, options, bitmapRenderTarget);
}
/* Calls rt_CreateLayer for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateLayer(ID2D1DCRenderTarget *This, const D2D1_SIZE_F *size, ID2D1Layer **layer) {
  return rt_CreateLayer((ID2D1RenderTarget *)This, size, layer);
}
/* Calls rt_CreateMesh for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_CreateMesh(ID2D1DCRenderTarget *This, ID2D1Mesh **mesh) {
  return rt_CreateMesh((ID2D1RenderTarget *)This, mesh);
}
/* Calls rt_DrawLine for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawLine(ID2D1DCRenderTarget *This, D2D1_POINT_2F point0, D2D1_POINT_2F point1, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawLine((ID2D1RenderTarget *)This, point0, point1, brush, strokeWidth, strokeStyle);
}
/* Calls rt_DrawRectangle for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawRectangle(ID2D1DCRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRectangle((ID2D1RenderTarget *)This, rect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRectangle for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_FillRectangle(ID2D1DCRenderTarget *This, const D2D1_RECT_F *rect, ID2D1Brush *brush) {
  rt_FillRectangle((ID2D1RenderTarget *)This, rect, brush);
}
/* Calls rt_DrawRoundedRectangle for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawRoundedRectangle(ID2D1DCRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillRoundedRectangle for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_FillRoundedRectangle(ID2D1DCRenderTarget *This, const D2D1_ROUNDED_RECT *roundedRect, ID2D1Brush *brush) {
  rt_FillRoundedRectangle((ID2D1RenderTarget *)This, roundedRect, brush);
}
/* Calls rt_DrawEllipse for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawEllipse(ID2D1DCRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawEllipse((ID2D1RenderTarget *)This, ellipse, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillEllipse for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_FillEllipse(ID2D1DCRenderTarget *This, const D2D1_ELLIPSE *ellipse, ID2D1Brush *brush) {
  rt_FillEllipse((ID2D1RenderTarget *)This, ellipse, brush);
}
/* Calls rt_DrawGeometry for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawGeometry(ID2D1DCRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle) {
  rt_DrawGeometry((ID2D1RenderTarget *)This, geometry, brush, strokeWidth, strokeStyle);
}
/* Calls rt_FillGeometry for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_FillGeometry(ID2D1DCRenderTarget *This, ID2D1Geometry *geometry, ID2D1Brush *brush, ID2D1Brush *opacityBrush) {
  rt_FillGeometry((ID2D1RenderTarget *)This, geometry, brush, opacityBrush);
}
/* Calls rt_FillMesh for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_FillMesh(ID2D1DCRenderTarget *This, ID2D1Mesh *mesh, ID2D1Brush *brush) {
  rt_FillMesh((ID2D1RenderTarget *)This, mesh, brush);
}
/* Calls rt_FillOpacityMask for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_FillOpacityMask(ID2D1DCRenderTarget *This, ID2D1Bitmap *opacityMask, ID2D1Brush *brush, D2D1_OPACITY_MASK_CONTENT content, const D2D1_RECT_F *destinationRectangle, const D2D1_RECT_F *sourceRectangle) {
  rt_FillOpacityMask((ID2D1RenderTarget *)This, opacityMask, brush, content, destinationRectangle, sourceRectangle);
}
/* Calls rt_DrawBitmap for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawBitmap(ID2D1DCRenderTarget *This, ID2D1Bitmap *bitmap, const D2D1_RECT_F *destinationRectangle, FLOAT opacity, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode, const D2D1_RECT_F *sourceRectangle) {
  rt_DrawBitmap((ID2D1RenderTarget *)This, bitmap, destinationRectangle, opacity, interpolationMode, sourceRectangle);
}
/* Calls rt_DrawText for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawText(ID2D1DCRenderTarget *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, const D2D1_RECT_F *layoutRect, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawText((ID2D1RenderTarget *)This, string, stringLength, textFormat, layoutRect, defaultForegroundBrush, options, measuringMode);
}
/* Calls rt_DrawTextLayout for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawTextLayout(ID2D1DCRenderTarget *This, D2D1_POINT_2F origin, IDWriteTextLayout *textLayout, ID2D1Brush *defaultForegroundBrush, D2D1_DRAW_TEXT_OPTIONS options) {
  rt_DrawTextLayout((ID2D1RenderTarget *)This, origin, textLayout, defaultForegroundBrush, options);
}
/* Calls rt_DrawGlyphRun for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_DrawGlyphRun(ID2D1DCRenderTarget *This, D2D1_POINT_2F baselineOrigin, const DWRITE_GLYPH_RUN *glyphRun, ID2D1Brush *foregroundBrush, DWRITE_MEASURING_MODE measuringMode) {
  rt_DrawGlyphRun((ID2D1RenderTarget *)This, baselineOrigin, glyphRun, foregroundBrush, measuringMode);
}
/* Calls rt_SetTransform for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_SetTransform(ID2D1DCRenderTarget *This, const D2D1_MATRIX_3X2_F *transform) {
  rt_SetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_GetTransform for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_GetTransform(ID2D1DCRenderTarget *This, D2D1_MATRIX_3X2_F *transform) {
  rt_GetTransform((ID2D1RenderTarget *)This, transform);
}
/* Calls rt_SetAntialiasMode for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_SetAntialiasMode(ID2D1DCRenderTarget *This, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_SetAntialiasMode((ID2D1RenderTarget *)This, antialiasMode);
}
/* Calls rt_GetAntialiasMode for ID2D1DCRenderTarget. */
static D2D_METHOD D2D1_ANTIALIAS_MODE STDMETHODCALLTYPE rtdc_GetAntialiasMode(ID2D1DCRenderTarget *This) {
  return rt_GetAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextAntialiasMode for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_SetTextAntialiasMode(ID2D1DCRenderTarget *This, D2D1_TEXT_ANTIALIAS_MODE textAntialiasMode) {
  rt_SetTextAntialiasMode((ID2D1RenderTarget *)This, textAntialiasMode);
}
/* Calls rt_GetTextAntialiasMode for ID2D1DCRenderTarget. */
static D2D_METHOD D2D1_TEXT_ANTIALIAS_MODE STDMETHODCALLTYPE rtdc_GetTextAntialiasMode(ID2D1DCRenderTarget *This) {
  return rt_GetTextAntialiasMode((ID2D1RenderTarget *)This);
}
/* Calls rt_SetTextRenderingParams for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_SetTextRenderingParams(ID2D1DCRenderTarget *This, IDWriteRenderingParams *textRenderingParams) {
  rt_SetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_GetTextRenderingParams for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_GetTextRenderingParams(ID2D1DCRenderTarget *This, IDWriteRenderingParams **textRenderingParams) {
  rt_GetTextRenderingParams((ID2D1RenderTarget *)This, textRenderingParams);
}
/* Calls rt_SetTags for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_SetTags(ID2D1DCRenderTarget *This, D2D1_TAG tag1, D2D1_TAG tag2) {
  rt_SetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetTags for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_GetTags(ID2D1DCRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  rt_GetTags((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_PushLayer for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_PushLayer(ID2D1DCRenderTarget *This, const D2D1_LAYER_PARAMETERS *layerParameters, ID2D1Layer *layer) {
  rt_PushLayer((ID2D1RenderTarget *)This, layerParameters, layer);
}
/* Calls rt_PopLayer for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_PopLayer(ID2D1DCRenderTarget *This) {
  rt_PopLayer((ID2D1RenderTarget *)This);
}
/* Calls rt_Flush for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_Flush(ID2D1DCRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_Flush((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_SaveDrawingState for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_SaveDrawingState(ID2D1DCRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_SaveDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_RestoreDrawingState for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_RestoreDrawingState(ID2D1DCRenderTarget *This, ID2D1DrawingStateBlock *drawingStateBlock) {
  rt_RestoreDrawingState((ID2D1RenderTarget *)This, drawingStateBlock);
}
/* Calls rt_PushAxisAlignedClip for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_PushAxisAlignedClip(ID2D1DCRenderTarget *This, const D2D1_RECT_F *clipRect, D2D1_ANTIALIAS_MODE antialiasMode) {
  rt_PushAxisAlignedClip((ID2D1RenderTarget *)This, clipRect, antialiasMode);
}
/* Calls rt_PopAxisAlignedClip for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_PopAxisAlignedClip(ID2D1DCRenderTarget *This) {
  rt_PopAxisAlignedClip((ID2D1RenderTarget *)This);
}
/* Calls rt_Clear for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_Clear(ID2D1DCRenderTarget *This, const D2D1_COLOR_F *clearColor) {
  rt_Clear((ID2D1RenderTarget *)This, clearColor);
}
/* Calls rt_BeginDraw for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_BeginDraw(ID2D1DCRenderTarget *This) {
  rt_BeginDraw((ID2D1RenderTarget *)This);
}
/* Calls rt_EndDraw for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_EndDraw(ID2D1DCRenderTarget *This, D2D1_TAG *tag1, D2D1_TAG *tag2) {
  return rt_EndDraw((ID2D1RenderTarget *)This, tag1, tag2);
}
/* Calls rt_GetPixelFormat for ID2D1DCRenderTarget. */
static D2D_METHOD D2D1_PIXEL_FORMAT *STDMETHODCALLTYPE rtdc_GetPixelFormat(ID2D1DCRenderTarget *This, D2D1_PIXEL_FORMAT *__ret) {
  return rt_GetPixelFormat((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_SetDpi for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_SetDpi(ID2D1DCRenderTarget *This, FLOAT dpiX, FLOAT dpiY) {
  rt_SetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetDpi for ID2D1DCRenderTarget. */
static D2D_METHOD void STDMETHODCALLTYPE rtdc_GetDpi(ID2D1DCRenderTarget *This, FLOAT *dpiX, FLOAT *dpiY) {
  rt_GetDpi((ID2D1RenderTarget *)This, dpiX, dpiY);
}
/* Calls rt_GetSize for ID2D1DCRenderTarget. */
static D2D_METHOD D2D1_SIZE_F *STDMETHODCALLTYPE rtdc_GetSize(ID2D1DCRenderTarget *This, D2D1_SIZE_F *__ret) {
  return rt_GetSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetPixelSize for ID2D1DCRenderTarget. */
static D2D_METHOD D2D1_SIZE_U *STDMETHODCALLTYPE rtdc_GetPixelSize(ID2D1DCRenderTarget *This, D2D1_SIZE_U *__ret) {
  return rt_GetPixelSize((ID2D1RenderTarget *)This, __ret);
}
/* Calls rt_GetMaximumBitmapSize for ID2D1DCRenderTarget. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE rtdc_GetMaximumBitmapSize(ID2D1DCRenderTarget *This) {
  return rt_GetMaximumBitmapSize((ID2D1RenderTarget *)This);
}
/* Calls rt_IsSupported for ID2D1DCRenderTarget. */
static D2D_METHOD BOOL STDMETHODCALLTYPE rtdc_IsSupported(ID2D1DCRenderTarget *This, const D2D1_RENDER_TARGET_PROPERTIES *renderTargetProperties) {
  return rt_IsSupported((ID2D1RenderTarget *)This, renderTargetProperties);
}
/* Calls dcrt_BindDC for ID2D1DCRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtdc_BindDC(ID2D1DCRenderTarget *This, const HDC hDC, const RECT *pSubRect) {
  return dcrt_BindDC((ID2D1DCRenderTarget *)This, hDC, pSubRect);
}
static const ID2D1DCRenderTargetVtbl rtdc_vtbl = {
    rtdc_QueryInterface,
    rtdc_AddRef,
    rtdc_Release,
    rtdc_GetFactory,
    rtdc_CreateBitmap,
    rtdc_CreateBitmapFromWicBitmap,
    rtdc_CreateSharedBitmap,
    rtdc_CreateBitmapBrush,
    rtdc_CreateSolidColorBrush,
    rtdc_CreateGradientStopCollection,
    rtdc_CreateLinearGradientBrush,
    rtdc_CreateRadialGradientBrush,
    rtdc_CreateCompatibleRenderTarget,
    rtdc_CreateLayer,
    rtdc_CreateMesh,
    rtdc_DrawLine,
    rtdc_DrawRectangle,
    rtdc_FillRectangle,
    rtdc_DrawRoundedRectangle,
    rtdc_FillRoundedRectangle,
    rtdc_DrawEllipse,
    rtdc_FillEllipse,
    rtdc_DrawGeometry,
    rtdc_FillGeometry,
    rtdc_FillMesh,
    rtdc_FillOpacityMask,
    rtdc_DrawBitmap,
    rtdc_DrawText,
    rtdc_DrawTextLayout,
    rtdc_DrawGlyphRun,
    rtdc_SetTransform,
    rtdc_GetTransform,
    rtdc_SetAntialiasMode,
    rtdc_GetAntialiasMode,
    rtdc_SetTextAntialiasMode,
    rtdc_GetTextAntialiasMode,
    rtdc_SetTextRenderingParams,
    rtdc_GetTextRenderingParams,
    rtdc_SetTags,
    rtdc_GetTags,
    rtdc_PushLayer,
    rtdc_PopLayer,
    rtdc_Flush,
    rtdc_SaveDrawingState,
    rtdc_RestoreDrawingState,
    rtdc_PushAxisAlignedClip,
    rtdc_PopAxisAlignedClip,
    rtdc_Clear,
    rtdc_BeginDraw,
    rtdc_EndDraw,
    rtdc_GetPixelFormat,
    rtdc_SetDpi,
    rtdc_GetDpi,
    rtdc_GetSize,
    rtdc_GetPixelSize,
    rtdc_GetMaximumBitmapSize,
    rtdc_IsSupported,
    rtdc_BindDC,
};

/* Calls gdi_QueryInterface for ID2D1GdiInteropRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtgdi_QueryInterface(ID2D1GdiInteropRenderTarget *This, REFIID riid, void **ppvObject) {
  return gdi_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls gdi_AddRef for ID2D1GdiInteropRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtgdi_AddRef(ID2D1GdiInteropRenderTarget *This) {
  return gdi_AddRef((IUnknown *)This);
}
/* Calls gdi_Release for ID2D1GdiInteropRenderTarget. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rtgdi_Release(ID2D1GdiInteropRenderTarget *This) {
  return gdi_Release((IUnknown *)This);
}
/* Calls gdi_GetDC for ID2D1GdiInteropRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtgdi_GetDC(ID2D1GdiInteropRenderTarget *This, D2D1_DC_INITIALIZE_MODE mode, HDC *hdc) {
  return gdi_GetDC((ID2D1GdiInteropRenderTarget *)This, mode, hdc);
}
/* Calls gdi_ReleaseDC for ID2D1GdiInteropRenderTarget. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rtgdi_ReleaseDC(ID2D1GdiInteropRenderTarget *This, const RECT *update) {
  return gdi_ReleaseDC((ID2D1GdiInteropRenderTarget *)This, update);
}
static const ID2D1GdiInteropRenderTargetVtbl rtgdi_vtbl = {
    rtgdi_QueryInterface,
    rtgdi_AddRef,
    rtgdi_Release,
    rtgdi_GetDC,
    rtgdi_ReleaseDC,
};
