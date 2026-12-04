/* dwrite_thunks_factory.h - the vtables of softgfx DirectWrite objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls rp_QueryInterface for IDWriteRenderingParams. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwparams_QueryInterface(IDWriteRenderingParams *This, REFIID riid, void **ppvObject) {
  return rp_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls rp_AddRef for IDWriteRenderingParams. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwparams_AddRef(IDWriteRenderingParams *This) {
  return rp_AddRef((IUnknown *)This);
}
/* Calls rp_Release for IDWriteRenderingParams. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwparams_Release(IDWriteRenderingParams *This) {
  return rp_Release((IUnknown *)This);
}
/* Calls rp_GetGamma for IDWriteRenderingParams. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwparams_GetGamma(IDWriteRenderingParams *This) {
  return rp_GetGamma((IDWriteRenderingParams *)This);
}
/* Calls rp_GetEnhancedContrast for IDWriteRenderingParams. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwparams_GetEnhancedContrast(IDWriteRenderingParams *This) {
  return rp_GetEnhancedContrast((IDWriteRenderingParams *)This);
}
/* Calls rp_GetClearTypeLevel for IDWriteRenderingParams. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwparams_GetClearTypeLevel(IDWriteRenderingParams *This) {
  return rp_GetClearTypeLevel((IDWriteRenderingParams *)This);
}
/* Calls rp_GetPixelGeometry for IDWriteRenderingParams. */
static D2D_METHOD DWRITE_PIXEL_GEOMETRY STDMETHODCALLTYPE dwparams_GetPixelGeometry(IDWriteRenderingParams *This) {
  return rp_GetPixelGeometry((IDWriteRenderingParams *)This);
}
/* Calls rp_GetRenderingMode for IDWriteRenderingParams. */
static D2D_METHOD DWRITE_RENDERING_MODE STDMETHODCALLTYPE dwparams_GetRenderingMode(IDWriteRenderingParams *This) {
  return rp_GetRenderingMode((IDWriteRenderingParams *)This);
}
static const IDWriteRenderingParamsVtbl dwparams_vtbl = {
    dwparams_QueryInterface,
    dwparams_AddRef,
    dwparams_Release,
    dwparams_GetGamma,
    dwparams_GetEnhancedContrast,
    dwparams_GetClearTypeLevel,
    dwparams_GetPixelGeometry,
    dwparams_GetRenderingMode,
};

/* Calls ns_QueryInterface for IDWriteNumberSubstitution. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwnumsub_QueryInterface(IDWriteNumberSubstitution *This, REFIID riid, void **ppvObject) {
  return ns_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls ns_AddRef for IDWriteNumberSubstitution. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwnumsub_AddRef(IDWriteNumberSubstitution *This) {
  return ns_AddRef((IUnknown *)This);
}
/* Calls ns_Release for IDWriteNumberSubstitution. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwnumsub_Release(IDWriteNumberSubstitution *This) {
  return ns_Release((IUnknown *)This);
}
static const IDWriteNumberSubstitutionVtbl dwnumsub_vtbl = {
    dwnumsub_QueryInterface,
    dwnumsub_AddRef,
    dwnumsub_Release,
};

/* Calls dwf_QueryInterface for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_QueryInterface(IDWriteFactory *This, REFIID riid, void **ppvObject) {
  return dwf_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls dwf_AddRef for IDWriteFactory. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfactory_AddRef(IDWriteFactory *This) {
  return dwf_AddRef((IUnknown *)This);
}
/* Calls dwf_Release for IDWriteFactory. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfactory_Release(IDWriteFactory *This) {
  return dwf_Release((IUnknown *)This);
}
/* Calls dwf_GetSystemFontCollection for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_GetSystemFontCollection(IDWriteFactory *This, IDWriteFontCollection **fontCollection, BOOL checkForUpdates) {
  return dwf_GetSystemFontCollection((IDWriteFactory *)This, fontCollection, checkForUpdates);
}
/* Calls dwf_CreateCustomFontCollection for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateCustomFontCollection(IDWriteFactory *This, IDWriteFontCollectionLoader *collectionLoader, const void *collectionKey, UINT32 collectionKeySize, IDWriteFontCollection **fontCollection) {
  return dwf_CreateCustomFontCollection((IDWriteFactory *)This, collectionLoader, collectionKey, collectionKeySize, fontCollection);
}
/* Calls dwf_RegisterFontCollectionLoader for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_RegisterFontCollectionLoader(IDWriteFactory *This, IDWriteFontCollectionLoader *fontCollectionLoader) {
  return dwf_RegisterFontCollectionLoader((IDWriteFactory *)This, fontCollectionLoader);
}
/* Calls dwf_UnregisterFontCollectionLoader for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_UnregisterFontCollectionLoader(IDWriteFactory *This, IDWriteFontCollectionLoader *fontCollectionLoader) {
  return dwf_UnregisterFontCollectionLoader((IDWriteFactory *)This, fontCollectionLoader);
}
/* Calls dwf_CreateFontFileReference for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateFontFileReference(IDWriteFactory *This, const WCHAR *filePath, const FILETIME *lastWriteTime, IDWriteFontFile **fontFile) {
  return dwf_CreateFontFileReference((IDWriteFactory *)This, filePath, lastWriteTime, fontFile);
}
/* Calls dwf_CreateCustomFontFileReference for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateCustomFontFileReference(IDWriteFactory *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileLoader *fontFileLoader, IDWriteFontFile **fontFile) {
  return dwf_CreateCustomFontFileReference((IDWriteFactory *)This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileLoader, fontFile);
}
/* Calls dwf_CreateFontFace for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateFontFace(IDWriteFactory *This, DWRITE_FONT_FACE_TYPE fontFaceType, UINT32 numberOfFiles, IDWriteFontFile *const *fontFiles, UINT32 faceIndex, DWRITE_FONT_SIMULATIONS fontFaceSimulationFlags, IDWriteFontFace **fontFace) {
  return dwf_CreateFontFace((IDWriteFactory *)This, fontFaceType, numberOfFiles, fontFiles, faceIndex, fontFaceSimulationFlags, fontFace);
}
/* Calls dwf_CreateRenderingParams for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateRenderingParams(IDWriteFactory *This, IDWriteRenderingParams **renderingParams) {
  return dwf_CreateRenderingParams((IDWriteFactory *)This, renderingParams);
}
/* Calls dwf_CreateMonitorRenderingParams for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateMonitorRenderingParams(IDWriteFactory *This, HMONITOR monitor, IDWriteRenderingParams **renderingParams) {
  return dwf_CreateMonitorRenderingParams((IDWriteFactory *)This, monitor, renderingParams);
}
/* Calls dwf_CreateCustomRenderingParams for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateCustomRenderingParams(IDWriteFactory *This, FLOAT gamma, FLOAT enhancedContrast, FLOAT clearTypeLevel, DWRITE_PIXEL_GEOMETRY pixelGeometry, DWRITE_RENDERING_MODE renderingMode, IDWriteRenderingParams **renderingParams) {
  return dwf_CreateCustomRenderingParams((IDWriteFactory *)This, gamma, enhancedContrast, clearTypeLevel, pixelGeometry, renderingMode, renderingParams);
}
/* Calls dwf_RegisterFontFileLoader for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_RegisterFontFileLoader(IDWriteFactory *This, IDWriteFontFileLoader *fontFileLoader) {
  return dwf_RegisterFontFileLoader((IDWriteFactory *)This, fontFileLoader);
}
/* Calls dwf_UnregisterFontFileLoader for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_UnregisterFontFileLoader(IDWriteFactory *This, IDWriteFontFileLoader *fontFileLoader) {
  return dwf_UnregisterFontFileLoader((IDWriteFactory *)This, fontFileLoader);
}
/* Calls dwf_CreateTextFormat for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateTextFormat(IDWriteFactory *This, const WCHAR *fontFamilyName, IDWriteFontCollection *fontCollection, DWRITE_FONT_WEIGHT fontWeight, DWRITE_FONT_STYLE fontStyle, DWRITE_FONT_STRETCH fontStretch, FLOAT fontSize, const WCHAR *localeName, IDWriteTextFormat **textFormat) {
  return dwf_CreateTextFormat((IDWriteFactory *)This, fontFamilyName, fontCollection, fontWeight, fontStyle, fontStretch, fontSize, localeName, textFormat);
}
/* Calls dwf_CreateTypography for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateTypography(IDWriteFactory *This, IDWriteTypography **typography) {
  return dwf_CreateTypography((IDWriteFactory *)This, typography);
}
/* Calls dwf_GetGdiInterop for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_GetGdiInterop(IDWriteFactory *This, IDWriteGdiInterop **gdiInterop) {
  return dwf_GetGdiInterop((IDWriteFactory *)This, gdiInterop);
}
/* Calls dwf_CreateTextLayout for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateTextLayout(IDWriteFactory *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, FLOAT maxWidth, FLOAT maxHeight, IDWriteTextLayout **textLayout) {
  return dwf_CreateTextLayout((IDWriteFactory *)This, string, stringLength, textFormat, maxWidth, maxHeight, textLayout);
}
/* Calls dwf_CreateGdiCompatibleTextLayout for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateGdiCompatibleTextLayout(IDWriteFactory *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, FLOAT layoutWidth, FLOAT layoutHeight, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, IDWriteTextLayout **textLayout) {
  return dwf_CreateGdiCompatibleTextLayout((IDWriteFactory *)This, string, stringLength, textFormat, layoutWidth, layoutHeight, pixelsPerDip, transform, useGdiNatural, textLayout);
}
/* Calls dwf_CreateEllipsisTrimmingSign for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateEllipsisTrimmingSign(IDWriteFactory *This, IDWriteTextFormat *textFormat, IDWriteInlineObject **trimmingSign) {
  return dwf_CreateEllipsisTrimmingSign((IDWriteFactory *)This, textFormat, trimmingSign);
}
/* Calls dwf_CreateTextAnalyzer for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateTextAnalyzer(IDWriteFactory *This, IDWriteTextAnalyzer **textAnalyzer) {
  return dwf_CreateTextAnalyzer((IDWriteFactory *)This, textAnalyzer);
}
/* Calls dwf_CreateNumberSubstitution for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateNumberSubstitution(IDWriteFactory *This, DWRITE_NUMBER_SUBSTITUTION_METHOD substitutionMethod, const WCHAR *localeName, BOOL ignoreUserOverride, IDWriteNumberSubstitution **numberSubstitution) {
  return dwf_CreateNumberSubstitution((IDWriteFactory *)This, substitutionMethod, localeName, ignoreUserOverride, numberSubstitution);
}
/* Calls dwf_CreateGlyphRunAnalysis for IDWriteFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfactory_CreateGlyphRunAnalysis(IDWriteFactory *This, const DWRITE_GLYPH_RUN *glyphRun, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, DWRITE_RENDERING_MODE renderingMode, DWRITE_MEASURING_MODE measuringMode, FLOAT baselineOriginX, FLOAT baselineOriginY, IDWriteGlyphRunAnalysis **glyphRunAnalysis) {
  return dwf_CreateGlyphRunAnalysis((IDWriteFactory *)This, glyphRun, pixelsPerDip, transform, renderingMode, measuringMode, baselineOriginX, baselineOriginY, glyphRunAnalysis);
}
static const IDWriteFactoryVtbl dwfactory_vtbl = {
    dwfactory_QueryInterface,
    dwfactory_AddRef,
    dwfactory_Release,
    dwfactory_GetSystemFontCollection,
    dwfactory_CreateCustomFontCollection,
    dwfactory_RegisterFontCollectionLoader,
    dwfactory_UnregisterFontCollectionLoader,
    dwfactory_CreateFontFileReference,
    dwfactory_CreateCustomFontFileReference,
    dwfactory_CreateFontFace,
    dwfactory_CreateRenderingParams,
    dwfactory_CreateMonitorRenderingParams,
    dwfactory_CreateCustomRenderingParams,
    dwfactory_RegisterFontFileLoader,
    dwfactory_UnregisterFontFileLoader,
    dwfactory_CreateTextFormat,
    dwfactory_CreateTypography,
    dwfactory_GetGdiInterop,
    dwfactory_CreateTextLayout,
    dwfactory_CreateGdiCompatibleTextLayout,
    dwfactory_CreateEllipsisTrimmingSign,
    dwfactory_CreateTextAnalyzer,
    dwfactory_CreateNumberSubstitution,
    dwfactory_CreateGlyphRunAnalysis,
};
