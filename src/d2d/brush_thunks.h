/* brush_thunks.h - the vtables of softgfx Direct2D objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls br_QueryInterface for ID2D1SolidColorBrush. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE solid_QueryInterface(ID2D1SolidColorBrush *This, REFIID riid, void **ppvObject) {
  return br_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls br_AddRef for ID2D1SolidColorBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE solid_AddRef(ID2D1SolidColorBrush *This) {
  return br_AddRef((IUnknown *)This);
}
/* Calls br_Release for ID2D1SolidColorBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE solid_Release(ID2D1SolidColorBrush *This) {
  return br_Release((IUnknown *)This);
}
/* Calls br_GetFactory for ID2D1SolidColorBrush. */
static D2D_METHOD void STDMETHODCALLTYPE solid_GetFactory(ID2D1SolidColorBrush *This, ID2D1Factory **factory) {
  br_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls br_SetOpacity for ID2D1SolidColorBrush. */
static D2D_METHOD void STDMETHODCALLTYPE solid_SetOpacity(ID2D1SolidColorBrush *This, FLOAT opacity) {
  br_SetOpacity((ID2D1Brush *)This, opacity);
}
/* Calls br_SetTransform for ID2D1SolidColorBrush. */
static D2D_METHOD void STDMETHODCALLTYPE solid_SetTransform(ID2D1SolidColorBrush *This, const D2D1_MATRIX_3X2_F *transform) {
  br_SetTransform((ID2D1Brush *)This, transform);
}
/* Calls br_GetOpacity for ID2D1SolidColorBrush. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE solid_GetOpacity(ID2D1SolidColorBrush *This) {
  return br_GetOpacity((ID2D1Brush *)This);
}
/* Calls br_GetTransform for ID2D1SolidColorBrush. */
static D2D_METHOD void STDMETHODCALLTYPE solid_GetTransform(ID2D1SolidColorBrush *This, D2D1_MATRIX_3X2_F *transform) {
  br_GetTransform((ID2D1Brush *)This, transform);
}
/* Calls sb_SetColor for ID2D1SolidColorBrush. */
static D2D_METHOD void STDMETHODCALLTYPE solid_SetColor(ID2D1SolidColorBrush *This, const D2D1_COLOR_F *color) {
  sb_SetColor((ID2D1SolidColorBrush *)This, color);
}
/* Calls sb_GetColor for ID2D1SolidColorBrush. */
static D2D_METHOD D2D1_COLOR_F *STDMETHODCALLTYPE solid_GetColor(ID2D1SolidColorBrush *This, D2D1_COLOR_F *__ret) {
  return sb_GetColor((ID2D1SolidColorBrush *)This, __ret);
}
static const ID2D1SolidColorBrushVtbl solid_vtbl = {
    solid_QueryInterface,
    solid_AddRef,
    solid_Release,
    solid_GetFactory,
    solid_SetOpacity,
    solid_SetTransform,
    solid_GetOpacity,
    solid_GetTransform,
    solid_SetColor,
    solid_GetColor,
};

/* Calls br_QueryInterface for ID2D1LinearGradientBrush. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE linear_QueryInterface(ID2D1LinearGradientBrush *This, REFIID riid, void **ppvObject) {
  return br_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls br_AddRef for ID2D1LinearGradientBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE linear_AddRef(ID2D1LinearGradientBrush *This) {
  return br_AddRef((IUnknown *)This);
}
/* Calls br_Release for ID2D1LinearGradientBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE linear_Release(ID2D1LinearGradientBrush *This) {
  return br_Release((IUnknown *)This);
}
/* Calls br_GetFactory for ID2D1LinearGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE linear_GetFactory(ID2D1LinearGradientBrush *This, ID2D1Factory **factory) {
  br_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls br_SetOpacity for ID2D1LinearGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE linear_SetOpacity(ID2D1LinearGradientBrush *This, FLOAT opacity) {
  br_SetOpacity((ID2D1Brush *)This, opacity);
}
/* Calls br_SetTransform for ID2D1LinearGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE linear_SetTransform(ID2D1LinearGradientBrush *This, const D2D1_MATRIX_3X2_F *transform) {
  br_SetTransform((ID2D1Brush *)This, transform);
}
/* Calls br_GetOpacity for ID2D1LinearGradientBrush. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE linear_GetOpacity(ID2D1LinearGradientBrush *This) {
  return br_GetOpacity((ID2D1Brush *)This);
}
/* Calls br_GetTransform for ID2D1LinearGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE linear_GetTransform(ID2D1LinearGradientBrush *This, D2D1_MATRIX_3X2_F *transform) {
  br_GetTransform((ID2D1Brush *)This, transform);
}
/* Calls lb_SetStartPoint for ID2D1LinearGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE linear_SetStartPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F startPoint) {
  lb_SetStartPoint((ID2D1LinearGradientBrush *)This, startPoint);
}
/* Calls lb_SetEndPoint for ID2D1LinearGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE linear_SetEndPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F endPoint) {
  lb_SetEndPoint((ID2D1LinearGradientBrush *)This, endPoint);
}
/* Calls lb_GetStartPoint for ID2D1LinearGradientBrush. */
static D2D_METHOD D2D1_POINT_2F *STDMETHODCALLTYPE linear_GetStartPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F *__ret) {
  return lb_GetStartPoint((ID2D1LinearGradientBrush *)This, __ret);
}
/* Calls lb_GetEndPoint for ID2D1LinearGradientBrush. */
static D2D_METHOD D2D1_POINT_2F *STDMETHODCALLTYPE linear_GetEndPoint(ID2D1LinearGradientBrush *This, D2D1_POINT_2F *__ret) {
  return lb_GetEndPoint((ID2D1LinearGradientBrush *)This, __ret);
}
/* Calls lb_GetGradientStopCollection for ID2D1LinearGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE linear_GetGradientStopCollection(ID2D1LinearGradientBrush *This, ID2D1GradientStopCollection **gradientStopCollection) {
  lb_GetGradientStopCollection((ID2D1LinearGradientBrush *)This, gradientStopCollection);
}
static const ID2D1LinearGradientBrushVtbl linear_vtbl = {
    linear_QueryInterface,
    linear_AddRef,
    linear_Release,
    linear_GetFactory,
    linear_SetOpacity,
    linear_SetTransform,
    linear_GetOpacity,
    linear_GetTransform,
    linear_SetStartPoint,
    linear_SetEndPoint,
    linear_GetStartPoint,
    linear_GetEndPoint,
    linear_GetGradientStopCollection,
};

/* Calls br_QueryInterface for ID2D1RadialGradientBrush. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE radial_QueryInterface(ID2D1RadialGradientBrush *This, REFIID riid, void **ppvObject) {
  return br_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls br_AddRef for ID2D1RadialGradientBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE radial_AddRef(ID2D1RadialGradientBrush *This) {
  return br_AddRef((IUnknown *)This);
}
/* Calls br_Release for ID2D1RadialGradientBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE radial_Release(ID2D1RadialGradientBrush *This) {
  return br_Release((IUnknown *)This);
}
/* Calls br_GetFactory for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_GetFactory(ID2D1RadialGradientBrush *This, ID2D1Factory **factory) {
  br_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls br_SetOpacity for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_SetOpacity(ID2D1RadialGradientBrush *This, FLOAT opacity) {
  br_SetOpacity((ID2D1Brush *)This, opacity);
}
/* Calls br_SetTransform for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_SetTransform(ID2D1RadialGradientBrush *This, const D2D1_MATRIX_3X2_F *transform) {
  br_SetTransform((ID2D1Brush *)This, transform);
}
/* Calls br_GetOpacity for ID2D1RadialGradientBrush. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE radial_GetOpacity(ID2D1RadialGradientBrush *This) {
  return br_GetOpacity((ID2D1Brush *)This);
}
/* Calls br_GetTransform for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_GetTransform(ID2D1RadialGradientBrush *This, D2D1_MATRIX_3X2_F *transform) {
  br_GetTransform((ID2D1Brush *)This, transform);
}
/* Calls rb_SetCenter for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_SetCenter(ID2D1RadialGradientBrush *This, D2D1_POINT_2F center) {
  rb_SetCenter((ID2D1RadialGradientBrush *)This, center);
}
/* Calls rb_SetGradientOriginOffset for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_SetGradientOriginOffset(ID2D1RadialGradientBrush *This, D2D1_POINT_2F gradientOriginOffset) {
  rb_SetGradientOriginOffset((ID2D1RadialGradientBrush *)This, gradientOriginOffset);
}
/* Calls rb_SetRadiusX for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_SetRadiusX(ID2D1RadialGradientBrush *This, FLOAT radiusX) {
  rb_SetRadiusX((ID2D1RadialGradientBrush *)This, radiusX);
}
/* Calls rb_SetRadiusY for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_SetRadiusY(ID2D1RadialGradientBrush *This, FLOAT radiusY) {
  rb_SetRadiusY((ID2D1RadialGradientBrush *)This, radiusY);
}
/* Calls rb_GetCenter for ID2D1RadialGradientBrush. */
static D2D_METHOD D2D1_POINT_2F *STDMETHODCALLTYPE radial_GetCenter(ID2D1RadialGradientBrush *This, D2D1_POINT_2F *__ret) {
  return rb_GetCenter((ID2D1RadialGradientBrush *)This, __ret);
}
/* Calls rb_GetGradientOriginOffset for ID2D1RadialGradientBrush. */
static D2D_METHOD D2D1_POINT_2F *STDMETHODCALLTYPE radial_GetGradientOriginOffset(ID2D1RadialGradientBrush *This, D2D1_POINT_2F *__ret) {
  return rb_GetGradientOriginOffset((ID2D1RadialGradientBrush *)This, __ret);
}
/* Calls rb_GetRadiusX for ID2D1RadialGradientBrush. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE radial_GetRadiusX(ID2D1RadialGradientBrush *This) {
  return rb_GetRadiusX((ID2D1RadialGradientBrush *)This);
}
/* Calls rb_GetRadiusY for ID2D1RadialGradientBrush. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE radial_GetRadiusY(ID2D1RadialGradientBrush *This) {
  return rb_GetRadiusY((ID2D1RadialGradientBrush *)This);
}
/* Calls rb_GetGradientStopCollection for ID2D1RadialGradientBrush. */
static D2D_METHOD void STDMETHODCALLTYPE radial_GetGradientStopCollection(ID2D1RadialGradientBrush *This, ID2D1GradientStopCollection **gradientStopCollection) {
  rb_GetGradientStopCollection((ID2D1RadialGradientBrush *)This, gradientStopCollection);
}
static const ID2D1RadialGradientBrushVtbl radial_vtbl = {
    radial_QueryInterface,
    radial_AddRef,
    radial_Release,
    radial_GetFactory,
    radial_SetOpacity,
    radial_SetTransform,
    radial_GetOpacity,
    radial_GetTransform,
    radial_SetCenter,
    radial_SetGradientOriginOffset,
    radial_SetRadiusX,
    radial_SetRadiusY,
    radial_GetCenter,
    radial_GetGradientOriginOffset,
    radial_GetRadiusX,
    radial_GetRadiusY,
    radial_GetGradientStopCollection,
};

/* Calls br_QueryInterface for ID2D1BitmapBrush. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE bmpbr_QueryInterface(ID2D1BitmapBrush *This, REFIID riid, void **ppvObject) {
  return br_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls br_AddRef for ID2D1BitmapBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE bmpbr_AddRef(ID2D1BitmapBrush *This) {
  return br_AddRef((IUnknown *)This);
}
/* Calls br_Release for ID2D1BitmapBrush. */
static D2D_METHOD ULONG STDMETHODCALLTYPE bmpbr_Release(ID2D1BitmapBrush *This) {
  return br_Release((IUnknown *)This);
}
/* Calls br_GetFactory for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_GetFactory(ID2D1BitmapBrush *This, ID2D1Factory **factory) {
  br_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls br_SetOpacity for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_SetOpacity(ID2D1BitmapBrush *This, FLOAT opacity) {
  br_SetOpacity((ID2D1Brush *)This, opacity);
}
/* Calls br_SetTransform for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_SetTransform(ID2D1BitmapBrush *This, const D2D1_MATRIX_3X2_F *transform) {
  br_SetTransform((ID2D1Brush *)This, transform);
}
/* Calls br_GetOpacity for ID2D1BitmapBrush. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE bmpbr_GetOpacity(ID2D1BitmapBrush *This) {
  return br_GetOpacity((ID2D1Brush *)This);
}
/* Calls br_GetTransform for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_GetTransform(ID2D1BitmapBrush *This, D2D1_MATRIX_3X2_F *transform) {
  br_GetTransform((ID2D1Brush *)This, transform);
}
/* Calls bb_SetExtendModeX for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_SetExtendModeX(ID2D1BitmapBrush *This, D2D1_EXTEND_MODE extendModeX) {
  bb_SetExtendModeX((ID2D1BitmapBrush *)This, extendModeX);
}
/* Calls bb_SetExtendModeY for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_SetExtendModeY(ID2D1BitmapBrush *This, D2D1_EXTEND_MODE extendModeY) {
  bb_SetExtendModeY((ID2D1BitmapBrush *)This, extendModeY);
}
/* Calls bb_SetInterpolationMode for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_SetInterpolationMode(ID2D1BitmapBrush *This, D2D1_BITMAP_INTERPOLATION_MODE interpolationMode) {
  bb_SetInterpolationMode((ID2D1BitmapBrush *)This, interpolationMode);
}
/* Calls bb_SetBitmap for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_SetBitmap(ID2D1BitmapBrush *This, ID2D1Bitmap *bitmap) {
  bb_SetBitmap((ID2D1BitmapBrush *)This, bitmap);
}
/* Calls bb_GetExtendModeX for ID2D1BitmapBrush. */
static D2D_METHOD D2D1_EXTEND_MODE STDMETHODCALLTYPE bmpbr_GetExtendModeX(ID2D1BitmapBrush *This) {
  return bb_GetExtendModeX((ID2D1BitmapBrush *)This);
}
/* Calls bb_GetExtendModeY for ID2D1BitmapBrush. */
static D2D_METHOD D2D1_EXTEND_MODE STDMETHODCALLTYPE bmpbr_GetExtendModeY(ID2D1BitmapBrush *This) {
  return bb_GetExtendModeY((ID2D1BitmapBrush *)This);
}
/* Calls bb_GetInterpolationMode for ID2D1BitmapBrush. */
static D2D_METHOD D2D1_BITMAP_INTERPOLATION_MODE STDMETHODCALLTYPE bmpbr_GetInterpolationMode(ID2D1BitmapBrush *This) {
  return bb_GetInterpolationMode((ID2D1BitmapBrush *)This);
}
/* Calls bb_GetBitmap for ID2D1BitmapBrush. */
static D2D_METHOD void STDMETHODCALLTYPE bmpbr_GetBitmap(ID2D1BitmapBrush *This, ID2D1Bitmap **bitmap) {
  bb_GetBitmap((ID2D1BitmapBrush *)This, bitmap);
}
static const ID2D1BitmapBrushVtbl bmpbr_vtbl = {
    bmpbr_QueryInterface,
    bmpbr_AddRef,
    bmpbr_Release,
    bmpbr_GetFactory,
    bmpbr_SetOpacity,
    bmpbr_SetTransform,
    bmpbr_GetOpacity,
    bmpbr_GetTransform,
    bmpbr_SetExtendModeX,
    bmpbr_SetExtendModeY,
    bmpbr_SetInterpolationMode,
    bmpbr_SetBitmap,
    bmpbr_GetExtendModeX,
    bmpbr_GetExtendModeY,
    bmpbr_GetInterpolationMode,
    bmpbr_GetBitmap,
};
