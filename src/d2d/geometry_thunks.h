/* geometry_thunks.h - the vtables of softgfx Direct2D objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls geom_QueryInterface for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_QueryInterface(ID2D1RectangleGeometry *This, REFIID riid, void **ppvObject) {
  return geom_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls geom_AddRef for ID2D1RectangleGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rect_AddRef(ID2D1RectangleGeometry *This) {
  return geom_AddRef((IUnknown *)This);
}
/* Calls geom_Release for ID2D1RectangleGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rect_Release(ID2D1RectangleGeometry *This) {
  return geom_Release((IUnknown *)This);
}
/* Calls geom_GetFactory for ID2D1RectangleGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE rect_GetFactory(ID2D1RectangleGeometry *This, ID2D1Factory **factory) {
  geom_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls geom_GetBounds for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_GetBounds(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds) {
  return geom_GetBounds((ID2D1Geometry *)This, worldTransform, bounds);
}
/* Calls geom_GetWidenedBounds for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_GetWidenedBounds(ID2D1RectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds) {
  return geom_GetWidenedBounds((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds);
}
/* Calls geom_StrokeContainsPoint for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_StrokeContainsPoint(ID2D1RectangleGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_StrokeContainsPoint((ID2D1Geometry *)This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_FillContainsPoint for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_FillContainsPoint(ID2D1RectangleGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_FillContainsPoint((ID2D1Geometry *)This, point, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_CompareWithGeometry for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_CompareWithGeometry(ID2D1RectangleGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation) {
  return geom_CompareWithGeometry((ID2D1Geometry *)This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation);
}
/* Calls geom_Simplify for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_Simplify(ID2D1RectangleGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Simplify((ID2D1Geometry *)This, simplificationOption, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Tessellate for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_Tessellate(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink) {
  return geom_Tessellate((ID2D1Geometry *)This, worldTransform, flatteningTolerance, tessellationSink);
}
/* Calls geom_CombineWithGeometry for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_CombineWithGeometry(ID2D1RectangleGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_CombineWithGeometry((ID2D1Geometry *)This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Outline for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_Outline(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Outline((ID2D1Geometry *)This, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_ComputeArea for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_ComputeArea(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area) {
  return geom_ComputeArea((ID2D1Geometry *)This, worldTransform, flatteningTolerance, area);
}
/* Calls geom_ComputeLength for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_ComputeLength(ID2D1RectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length) {
  return geom_ComputeLength((ID2D1Geometry *)This, worldTransform, flatteningTolerance, length);
}
/* Calls geom_ComputePointAtLength for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_ComputePointAtLength(ID2D1RectangleGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector) {
  return geom_ComputePointAtLength((ID2D1Geometry *)This, length, worldTransform, flatteningTolerance, point, unitTangentVector);
}
/* Calls geom_Widen for ID2D1RectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rect_Widen(ID2D1RectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Widen((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls rg_GetRect for ID2D1RectangleGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE rect_GetRect(ID2D1RectangleGeometry *This, D2D1_RECT_F *rect) {
  rg_GetRect((ID2D1RectangleGeometry *)This, rect);
}
static const ID2D1RectangleGeometryVtbl rect_vtbl = {
    rect_QueryInterface,
    rect_AddRef,
    rect_Release,
    rect_GetFactory,
    rect_GetBounds,
    rect_GetWidenedBounds,
    rect_StrokeContainsPoint,
    rect_FillContainsPoint,
    rect_CompareWithGeometry,
    rect_Simplify,
    rect_Tessellate,
    rect_CombineWithGeometry,
    rect_Outline,
    rect_ComputeArea,
    rect_ComputeLength,
    rect_ComputePointAtLength,
    rect_Widen,
    rect_GetRect,
};

/* Calls geom_QueryInterface for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_QueryInterface(ID2D1RoundedRectangleGeometry *This, REFIID riid, void **ppvObject) {
  return geom_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls geom_AddRef for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rrect_AddRef(ID2D1RoundedRectangleGeometry *This) {
  return geom_AddRef((IUnknown *)This);
}
/* Calls geom_Release for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE rrect_Release(ID2D1RoundedRectangleGeometry *This) {
  return geom_Release((IUnknown *)This);
}
/* Calls geom_GetFactory for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE rrect_GetFactory(ID2D1RoundedRectangleGeometry *This, ID2D1Factory **factory) {
  geom_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls geom_GetBounds for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_GetBounds(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds) {
  return geom_GetBounds((ID2D1Geometry *)This, worldTransform, bounds);
}
/* Calls geom_GetWidenedBounds for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_GetWidenedBounds(ID2D1RoundedRectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds) {
  return geom_GetWidenedBounds((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds);
}
/* Calls geom_StrokeContainsPoint for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_StrokeContainsPoint(ID2D1RoundedRectangleGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_StrokeContainsPoint((ID2D1Geometry *)This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_FillContainsPoint for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_FillContainsPoint(ID2D1RoundedRectangleGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_FillContainsPoint((ID2D1Geometry *)This, point, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_CompareWithGeometry for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_CompareWithGeometry(ID2D1RoundedRectangleGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation) {
  return geom_CompareWithGeometry((ID2D1Geometry *)This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation);
}
/* Calls geom_Simplify for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_Simplify(ID2D1RoundedRectangleGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Simplify((ID2D1Geometry *)This, simplificationOption, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Tessellate for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_Tessellate(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink) {
  return geom_Tessellate((ID2D1Geometry *)This, worldTransform, flatteningTolerance, tessellationSink);
}
/* Calls geom_CombineWithGeometry for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_CombineWithGeometry(ID2D1RoundedRectangleGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_CombineWithGeometry((ID2D1Geometry *)This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Outline for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_Outline(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Outline((ID2D1Geometry *)This, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_ComputeArea for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_ComputeArea(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area) {
  return geom_ComputeArea((ID2D1Geometry *)This, worldTransform, flatteningTolerance, area);
}
/* Calls geom_ComputeLength for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_ComputeLength(ID2D1RoundedRectangleGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length) {
  return geom_ComputeLength((ID2D1Geometry *)This, worldTransform, flatteningTolerance, length);
}
/* Calls geom_ComputePointAtLength for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_ComputePointAtLength(ID2D1RoundedRectangleGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector) {
  return geom_ComputePointAtLength((ID2D1Geometry *)This, length, worldTransform, flatteningTolerance, point, unitTangentVector);
}
/* Calls geom_Widen for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE rrect_Widen(ID2D1RoundedRectangleGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Widen((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls rrg_GetRoundedRect for ID2D1RoundedRectangleGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE rrect_GetRoundedRect(ID2D1RoundedRectangleGeometry *This, D2D1_ROUNDED_RECT *roundedRect) {
  rrg_GetRoundedRect((ID2D1RoundedRectangleGeometry *)This, roundedRect);
}
static const ID2D1RoundedRectangleGeometryVtbl rrect_vtbl = {
    rrect_QueryInterface,
    rrect_AddRef,
    rrect_Release,
    rrect_GetFactory,
    rrect_GetBounds,
    rrect_GetWidenedBounds,
    rrect_StrokeContainsPoint,
    rrect_FillContainsPoint,
    rrect_CompareWithGeometry,
    rrect_Simplify,
    rrect_Tessellate,
    rrect_CombineWithGeometry,
    rrect_Outline,
    rrect_ComputeArea,
    rrect_ComputeLength,
    rrect_ComputePointAtLength,
    rrect_Widen,
    rrect_GetRoundedRect,
};

/* Calls geom_QueryInterface for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_QueryInterface(ID2D1EllipseGeometry *This, REFIID riid, void **ppvObject) {
  return geom_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls geom_AddRef for ID2D1EllipseGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ellipse_AddRef(ID2D1EllipseGeometry *This) {
  return geom_AddRef((IUnknown *)This);
}
/* Calls geom_Release for ID2D1EllipseGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE ellipse_Release(ID2D1EllipseGeometry *This) {
  return geom_Release((IUnknown *)This);
}
/* Calls geom_GetFactory for ID2D1EllipseGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE ellipse_GetFactory(ID2D1EllipseGeometry *This, ID2D1Factory **factory) {
  geom_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls geom_GetBounds for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_GetBounds(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds) {
  return geom_GetBounds((ID2D1Geometry *)This, worldTransform, bounds);
}
/* Calls geom_GetWidenedBounds for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_GetWidenedBounds(ID2D1EllipseGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds) {
  return geom_GetWidenedBounds((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds);
}
/* Calls geom_StrokeContainsPoint for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_StrokeContainsPoint(ID2D1EllipseGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_StrokeContainsPoint((ID2D1Geometry *)This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_FillContainsPoint for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_FillContainsPoint(ID2D1EllipseGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_FillContainsPoint((ID2D1Geometry *)This, point, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_CompareWithGeometry for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_CompareWithGeometry(ID2D1EllipseGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation) {
  return geom_CompareWithGeometry((ID2D1Geometry *)This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation);
}
/* Calls geom_Simplify for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_Simplify(ID2D1EllipseGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Simplify((ID2D1Geometry *)This, simplificationOption, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Tessellate for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_Tessellate(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink) {
  return geom_Tessellate((ID2D1Geometry *)This, worldTransform, flatteningTolerance, tessellationSink);
}
/* Calls geom_CombineWithGeometry for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_CombineWithGeometry(ID2D1EllipseGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_CombineWithGeometry((ID2D1Geometry *)This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Outline for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_Outline(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Outline((ID2D1Geometry *)This, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_ComputeArea for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_ComputeArea(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area) {
  return geom_ComputeArea((ID2D1Geometry *)This, worldTransform, flatteningTolerance, area);
}
/* Calls geom_ComputeLength for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_ComputeLength(ID2D1EllipseGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length) {
  return geom_ComputeLength((ID2D1Geometry *)This, worldTransform, flatteningTolerance, length);
}
/* Calls geom_ComputePointAtLength for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_ComputePointAtLength(ID2D1EllipseGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector) {
  return geom_ComputePointAtLength((ID2D1Geometry *)This, length, worldTransform, flatteningTolerance, point, unitTangentVector);
}
/* Calls geom_Widen for ID2D1EllipseGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE ellipse_Widen(ID2D1EllipseGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Widen((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls eg_GetEllipse for ID2D1EllipseGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE ellipse_GetEllipse(ID2D1EllipseGeometry *This, D2D1_ELLIPSE *ellipse) {
  eg_GetEllipse((ID2D1EllipseGeometry *)This, ellipse);
}
static const ID2D1EllipseGeometryVtbl ellipse_vtbl = {
    ellipse_QueryInterface,
    ellipse_AddRef,
    ellipse_Release,
    ellipse_GetFactory,
    ellipse_GetBounds,
    ellipse_GetWidenedBounds,
    ellipse_StrokeContainsPoint,
    ellipse_FillContainsPoint,
    ellipse_CompareWithGeometry,
    ellipse_Simplify,
    ellipse_Tessellate,
    ellipse_CombineWithGeometry,
    ellipse_Outline,
    ellipse_ComputeArea,
    ellipse_ComputeLength,
    ellipse_ComputePointAtLength,
    ellipse_Widen,
    ellipse_GetEllipse,
};

/* Calls geom_QueryInterface for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_QueryInterface(ID2D1GeometryGroup *This, REFIID riid, void **ppvObject) {
  return geom_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls geom_AddRef for ID2D1GeometryGroup. */
static D2D_METHOD ULONG STDMETHODCALLTYPE group_AddRef(ID2D1GeometryGroup *This) {
  return geom_AddRef((IUnknown *)This);
}
/* Calls geom_Release for ID2D1GeometryGroup. */
static D2D_METHOD ULONG STDMETHODCALLTYPE group_Release(ID2D1GeometryGroup *This) {
  return geom_Release((IUnknown *)This);
}
/* Calls geom_GetFactory for ID2D1GeometryGroup. */
static D2D_METHOD void STDMETHODCALLTYPE group_GetFactory(ID2D1GeometryGroup *This, ID2D1Factory **factory) {
  geom_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls geom_GetBounds for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_GetBounds(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds) {
  return geom_GetBounds((ID2D1Geometry *)This, worldTransform, bounds);
}
/* Calls geom_GetWidenedBounds for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_GetWidenedBounds(ID2D1GeometryGroup *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds) {
  return geom_GetWidenedBounds((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds);
}
/* Calls geom_StrokeContainsPoint for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_StrokeContainsPoint(ID2D1GeometryGroup *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_StrokeContainsPoint((ID2D1Geometry *)This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_FillContainsPoint for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_FillContainsPoint(ID2D1GeometryGroup *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_FillContainsPoint((ID2D1Geometry *)This, point, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_CompareWithGeometry for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_CompareWithGeometry(ID2D1GeometryGroup *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation) {
  return geom_CompareWithGeometry((ID2D1Geometry *)This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation);
}
/* Calls geom_Simplify for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_Simplify(ID2D1GeometryGroup *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Simplify((ID2D1Geometry *)This, simplificationOption, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Tessellate for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_Tessellate(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink) {
  return geom_Tessellate((ID2D1Geometry *)This, worldTransform, flatteningTolerance, tessellationSink);
}
/* Calls geom_CombineWithGeometry for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_CombineWithGeometry(ID2D1GeometryGroup *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_CombineWithGeometry((ID2D1Geometry *)This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Outline for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_Outline(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Outline((ID2D1Geometry *)This, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_ComputeArea for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_ComputeArea(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area) {
  return geom_ComputeArea((ID2D1Geometry *)This, worldTransform, flatteningTolerance, area);
}
/* Calls geom_ComputeLength for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_ComputeLength(ID2D1GeometryGroup *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length) {
  return geom_ComputeLength((ID2D1Geometry *)This, worldTransform, flatteningTolerance, length);
}
/* Calls geom_ComputePointAtLength for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_ComputePointAtLength(ID2D1GeometryGroup *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector) {
  return geom_ComputePointAtLength((ID2D1Geometry *)This, length, worldTransform, flatteningTolerance, point, unitTangentVector);
}
/* Calls geom_Widen for ID2D1GeometryGroup. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE group_Widen(ID2D1GeometryGroup *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Widen((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls gg_GetFillMode for ID2D1GeometryGroup. */
static D2D_METHOD D2D1_FILL_MODE STDMETHODCALLTYPE group_GetFillMode(ID2D1GeometryGroup *This) {
  return gg_GetFillMode((ID2D1GeometryGroup *)This);
}
/* Calls gg_GetSourceGeometryCount for ID2D1GeometryGroup. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE group_GetSourceGeometryCount(ID2D1GeometryGroup *This) {
  return gg_GetSourceGeometryCount((ID2D1GeometryGroup *)This);
}
/* Calls gg_GetSourceGeometries for ID2D1GeometryGroup. */
static D2D_METHOD void STDMETHODCALLTYPE group_GetSourceGeometries(ID2D1GeometryGroup *This, ID2D1Geometry **geometries, UINT32 geometriesCount) {
  gg_GetSourceGeometries((ID2D1GeometryGroup *)This, geometries, geometriesCount);
}
static const ID2D1GeometryGroupVtbl group_vtbl = {
    group_QueryInterface,
    group_AddRef,
    group_Release,
    group_GetFactory,
    group_GetBounds,
    group_GetWidenedBounds,
    group_StrokeContainsPoint,
    group_FillContainsPoint,
    group_CompareWithGeometry,
    group_Simplify,
    group_Tessellate,
    group_CombineWithGeometry,
    group_Outline,
    group_ComputeArea,
    group_ComputeLength,
    group_ComputePointAtLength,
    group_Widen,
    group_GetFillMode,
    group_GetSourceGeometryCount,
    group_GetSourceGeometries,
};

/* Calls geom_QueryInterface for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_QueryInterface(ID2D1TransformedGeometry *This, REFIID riid, void **ppvObject) {
  return geom_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls geom_AddRef for ID2D1TransformedGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE transformed_AddRef(ID2D1TransformedGeometry *This) {
  return geom_AddRef((IUnknown *)This);
}
/* Calls geom_Release for ID2D1TransformedGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE transformed_Release(ID2D1TransformedGeometry *This) {
  return geom_Release((IUnknown *)This);
}
/* Calls geom_GetFactory for ID2D1TransformedGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE transformed_GetFactory(ID2D1TransformedGeometry *This, ID2D1Factory **factory) {
  geom_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls geom_GetBounds for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_GetBounds(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds) {
  return geom_GetBounds((ID2D1Geometry *)This, worldTransform, bounds);
}
/* Calls geom_GetWidenedBounds for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_GetWidenedBounds(ID2D1TransformedGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds) {
  return geom_GetWidenedBounds((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds);
}
/* Calls geom_StrokeContainsPoint for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_StrokeContainsPoint(ID2D1TransformedGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_StrokeContainsPoint((ID2D1Geometry *)This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_FillContainsPoint for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_FillContainsPoint(ID2D1TransformedGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_FillContainsPoint((ID2D1Geometry *)This, point, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_CompareWithGeometry for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_CompareWithGeometry(ID2D1TransformedGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation) {
  return geom_CompareWithGeometry((ID2D1Geometry *)This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation);
}
/* Calls geom_Simplify for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_Simplify(ID2D1TransformedGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Simplify((ID2D1Geometry *)This, simplificationOption, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Tessellate for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_Tessellate(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink) {
  return geom_Tessellate((ID2D1Geometry *)This, worldTransform, flatteningTolerance, tessellationSink);
}
/* Calls geom_CombineWithGeometry for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_CombineWithGeometry(ID2D1TransformedGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_CombineWithGeometry((ID2D1Geometry *)This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Outline for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_Outline(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Outline((ID2D1Geometry *)This, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_ComputeArea for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_ComputeArea(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area) {
  return geom_ComputeArea((ID2D1Geometry *)This, worldTransform, flatteningTolerance, area);
}
/* Calls geom_ComputeLength for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_ComputeLength(ID2D1TransformedGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length) {
  return geom_ComputeLength((ID2D1Geometry *)This, worldTransform, flatteningTolerance, length);
}
/* Calls geom_ComputePointAtLength for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_ComputePointAtLength(ID2D1TransformedGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector) {
  return geom_ComputePointAtLength((ID2D1Geometry *)This, length, worldTransform, flatteningTolerance, point, unitTangentVector);
}
/* Calls geom_Widen for ID2D1TransformedGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE transformed_Widen(ID2D1TransformedGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Widen((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls tg_GetSourceGeometry for ID2D1TransformedGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE transformed_GetSourceGeometry(ID2D1TransformedGeometry *This, ID2D1Geometry **sourceGeometry) {
  tg_GetSourceGeometry((ID2D1TransformedGeometry *)This, sourceGeometry);
}
/* Calls tg_GetTransform for ID2D1TransformedGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE transformed_GetTransform(ID2D1TransformedGeometry *This, D2D1_MATRIX_3X2_F *transform) {
  tg_GetTransform((ID2D1TransformedGeometry *)This, transform);
}
static const ID2D1TransformedGeometryVtbl transformed_vtbl = {
    transformed_QueryInterface,
    transformed_AddRef,
    transformed_Release,
    transformed_GetFactory,
    transformed_GetBounds,
    transformed_GetWidenedBounds,
    transformed_StrokeContainsPoint,
    transformed_FillContainsPoint,
    transformed_CompareWithGeometry,
    transformed_Simplify,
    transformed_Tessellate,
    transformed_CombineWithGeometry,
    transformed_Outline,
    transformed_ComputeArea,
    transformed_ComputeLength,
    transformed_ComputePointAtLength,
    transformed_Widen,
    transformed_GetSourceGeometry,
    transformed_GetTransform,
};

/* Calls geom_QueryInterface for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_QueryInterface(ID2D1PathGeometry *This, REFIID riid, void **ppvObject) {
  return geom_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls geom_AddRef for ID2D1PathGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE pathg_AddRef(ID2D1PathGeometry *This) {
  return geom_AddRef((IUnknown *)This);
}
/* Calls geom_Release for ID2D1PathGeometry. */
static D2D_METHOD ULONG STDMETHODCALLTYPE pathg_Release(ID2D1PathGeometry *This) {
  return geom_Release((IUnknown *)This);
}
/* Calls geom_GetFactory for ID2D1PathGeometry. */
static D2D_METHOD void STDMETHODCALLTYPE pathg_GetFactory(ID2D1PathGeometry *This, ID2D1Factory **factory) {
  geom_GetFactory((ID2D1Resource *)This, factory);
}
/* Calls geom_GetBounds for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_GetBounds(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, D2D1_RECT_F *bounds) {
  return geom_GetBounds((ID2D1Geometry *)This, worldTransform, bounds);
}
/* Calls geom_GetWidenedBounds for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_GetWidenedBounds(ID2D1PathGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_RECT_F *bounds) {
  return geom_GetWidenedBounds((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, bounds);
}
/* Calls geom_StrokeContainsPoint for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_StrokeContainsPoint(ID2D1PathGeometry *This, D2D1_POINT_2F point, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_StrokeContainsPoint((ID2D1Geometry *)This, point, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_FillContainsPoint for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_FillContainsPoint(ID2D1PathGeometry *This, D2D1_POINT_2F point, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, BOOL *contains) {
  return geom_FillContainsPoint((ID2D1Geometry *)This, point, worldTransform, flatteningTolerance, contains);
}
/* Calls geom_CompareWithGeometry for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_CompareWithGeometry(ID2D1PathGeometry *This, ID2D1Geometry *inputGeometry, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, D2D1_GEOMETRY_RELATION *relation) {
  return geom_CompareWithGeometry((ID2D1Geometry *)This, inputGeometry, inputGeometryTransform, flatteningTolerance, relation);
}
/* Calls geom_Simplify for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_Simplify(ID2D1PathGeometry *This, D2D1_GEOMETRY_SIMPLIFICATION_OPTION simplificationOption, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Simplify((ID2D1Geometry *)This, simplificationOption, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Tessellate for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_Tessellate(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1TessellationSink *tessellationSink) {
  return geom_Tessellate((ID2D1Geometry *)This, worldTransform, flatteningTolerance, tessellationSink);
}
/* Calls geom_CombineWithGeometry for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_CombineWithGeometry(ID2D1PathGeometry *This, ID2D1Geometry *inputGeometry, D2D1_COMBINE_MODE combineMode, const D2D1_MATRIX_3X2_F *inputGeometryTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_CombineWithGeometry((ID2D1Geometry *)This, inputGeometry, combineMode, inputGeometryTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_Outline for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_Outline(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Outline((ID2D1Geometry *)This, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls geom_ComputeArea for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_ComputeArea(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *area) {
  return geom_ComputeArea((ID2D1Geometry *)This, worldTransform, flatteningTolerance, area);
}
/* Calls geom_ComputeLength for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_ComputeLength(ID2D1PathGeometry *This, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, FLOAT *length) {
  return geom_ComputeLength((ID2D1Geometry *)This, worldTransform, flatteningTolerance, length);
}
/* Calls geom_ComputePointAtLength for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_ComputePointAtLength(ID2D1PathGeometry *This, FLOAT length, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, D2D1_POINT_2F *point, D2D1_POINT_2F *unitTangentVector) {
  return geom_ComputePointAtLength((ID2D1Geometry *)This, length, worldTransform, flatteningTolerance, point, unitTangentVector);
}
/* Calls geom_Widen for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_Widen(ID2D1PathGeometry *This, FLOAT strokeWidth, ID2D1StrokeStyle *strokeStyle, const D2D1_MATRIX_3X2_F *worldTransform, FLOAT flatteningTolerance, ID2D1SimplifiedGeometrySink *geometrySink) {
  return geom_Widen((ID2D1Geometry *)This, strokeWidth, strokeStyle, worldTransform, flatteningTolerance, geometrySink);
}
/* Calls pg_Open for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_Open(ID2D1PathGeometry *This, ID2D1GeometrySink **geometrySink) {
  return pg_Open((ID2D1PathGeometry *)This, geometrySink);
}
/* Calls pg_Stream for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_Stream(ID2D1PathGeometry *This, ID2D1GeometrySink *geometrySink) {
  return pg_Stream((ID2D1PathGeometry *)This, geometrySink);
}
/* Calls pg_GetSegmentCount for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_GetSegmentCount(ID2D1PathGeometry *This, UINT32 *count) {
  return pg_GetSegmentCount((ID2D1PathGeometry *)This, count);
}
/* Calls pg_GetFigureCount for ID2D1PathGeometry. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE pathg_GetFigureCount(ID2D1PathGeometry *This, UINT32 *count) {
  return pg_GetFigureCount((ID2D1PathGeometry *)This, count);
}
static const ID2D1PathGeometryVtbl pathg_vtbl = {
    pathg_QueryInterface,
    pathg_AddRef,
    pathg_Release,
    pathg_GetFactory,
    pathg_GetBounds,
    pathg_GetWidenedBounds,
    pathg_StrokeContainsPoint,
    pathg_FillContainsPoint,
    pathg_CompareWithGeometry,
    pathg_Simplify,
    pathg_Tessellate,
    pathg_CombineWithGeometry,
    pathg_Outline,
    pathg_ComputeArea,
    pathg_ComputeLength,
    pathg_ComputePointAtLength,
    pathg_Widen,
    pathg_Open,
    pathg_Stream,
    pathg_GetSegmentCount,
    pathg_GetFigureCount,
};

/* Calls sink_QueryInterface for ID2D1GeometrySink. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE gsink_QueryInterface(ID2D1GeometrySink *This, REFIID riid, void **ppvObject) {
  return sink_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls sink_AddRef for ID2D1GeometrySink. */
static D2D_METHOD ULONG STDMETHODCALLTYPE gsink_AddRef(ID2D1GeometrySink *This) {
  return sink_AddRef((IUnknown *)This);
}
/* Calls sink_Release for ID2D1GeometrySink. */
static D2D_METHOD ULONG STDMETHODCALLTYPE gsink_Release(ID2D1GeometrySink *This) {
  return sink_Release((IUnknown *)This);
}
/* Calls sink_SetFillMode for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_SetFillMode(ID2D1GeometrySink *This, D2D1_FILL_MODE fillMode) {
  sink_SetFillMode((ID2D1SimplifiedGeometrySink *)This, fillMode);
}
/* Calls sink_SetSegmentFlags for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_SetSegmentFlags(ID2D1GeometrySink *This, D2D1_PATH_SEGMENT vertexFlags) {
  sink_SetSegmentFlags((ID2D1SimplifiedGeometrySink *)This, vertexFlags);
}
/* Calls sink_BeginFigure for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_BeginFigure(ID2D1GeometrySink *This, D2D1_POINT_2F startPoint, D2D1_FIGURE_BEGIN figureBegin) {
  sink_BeginFigure((ID2D1SimplifiedGeometrySink *)This, startPoint, figureBegin);
}
/* Calls sink_AddLines for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_AddLines(ID2D1GeometrySink *This, const D2D1_POINT_2F *points, UINT32 pointsCount) {
  sink_AddLines((ID2D1SimplifiedGeometrySink *)This, points, pointsCount);
}
/* Calls sink_AddBeziers for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_AddBeziers(ID2D1GeometrySink *This, const D2D1_BEZIER_SEGMENT *beziers, UINT32 beziersCount) {
  sink_AddBeziers((ID2D1SimplifiedGeometrySink *)This, beziers, beziersCount);
}
/* Calls sink_EndFigure for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_EndFigure(ID2D1GeometrySink *This, D2D1_FIGURE_END figureEnd) {
  sink_EndFigure((ID2D1SimplifiedGeometrySink *)This, figureEnd);
}
/* Calls sink_Close for ID2D1GeometrySink. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE gsink_Close(ID2D1GeometrySink *This) {
  return sink_Close((ID2D1SimplifiedGeometrySink *)This);
}
/* Calls sink_AddLine for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_AddLine(ID2D1GeometrySink *This, D2D1_POINT_2F point) {
  sink_AddLine((ID2D1GeometrySink *)This, point);
}
/* Calls sink_AddBezier for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_AddBezier(ID2D1GeometrySink *This, const D2D1_BEZIER_SEGMENT *bezier) {
  sink_AddBezier((ID2D1GeometrySink *)This, bezier);
}
/* Calls sink_AddQuadraticBezier for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_AddQuadraticBezier(ID2D1GeometrySink *This, const D2D1_QUADRATIC_BEZIER_SEGMENT *bezier) {
  sink_AddQuadraticBezier((ID2D1GeometrySink *)This, bezier);
}
/* Calls sink_AddQuadraticBeziers for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_AddQuadraticBeziers(ID2D1GeometrySink *This, const D2D1_QUADRATIC_BEZIER_SEGMENT *beziers, UINT32 beziersCount) {
  sink_AddQuadraticBeziers((ID2D1GeometrySink *)This, beziers, beziersCount);
}
/* Calls sink_AddArc for ID2D1GeometrySink. */
static D2D_METHOD void STDMETHODCALLTYPE gsink_AddArc(ID2D1GeometrySink *This, const D2D1_ARC_SEGMENT *arc) {
  sink_AddArc((ID2D1GeometrySink *)This, arc);
}
static const ID2D1GeometrySinkVtbl gsink_vtbl = {
    gsink_QueryInterface,
    gsink_AddRef,
    gsink_Release,
    gsink_SetFillMode,
    gsink_SetSegmentFlags,
    gsink_BeginFigure,
    gsink_AddLines,
    gsink_AddBeziers,
    gsink_EndFigure,
    gsink_Close,
    gsink_AddLine,
    gsink_AddBezier,
    gsink_AddQuadraticBezier,
    gsink_AddQuadraticBeziers,
    gsink_AddArc,
};
