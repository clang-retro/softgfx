/* dwrite_thunks_font.h - the vtables of softgfx DirectWrite objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls fs_QueryInterface for IDWriteFontFileStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstream_QueryInterface(IDWriteFontFileStream *This, REFIID riid, void **ppvObject) {
  return fs_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls fs_AddRef for IDWriteFontFileStream. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwstream_AddRef(IDWriteFontFileStream *This) {
  return fs_AddRef((IUnknown *)This);
}
/* Calls fs_Release for IDWriteFontFileStream. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwstream_Release(IDWriteFontFileStream *This) {
  return fs_Release((IUnknown *)This);
}
/* Calls fs_ReadFileFragment for IDWriteFontFileStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstream_ReadFileFragment(IDWriteFontFileStream *This, const void **fragmentStart, UINT64 fileOffset, UINT64 fragmentSize, void **fragmentContext) {
  return fs_ReadFileFragment((IDWriteFontFileStream *)This, fragmentStart, fileOffset, fragmentSize, fragmentContext);
}
/* Calls fs_ReleaseFileFragment for IDWriteFontFileStream. */
static D2D_METHOD void STDMETHODCALLTYPE dwstream_ReleaseFileFragment(IDWriteFontFileStream *This, void *fragmentContext) {
  fs_ReleaseFileFragment((IDWriteFontFileStream *)This, fragmentContext);
}
/* Calls fs_GetFileSize for IDWriteFontFileStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstream_GetFileSize(IDWriteFontFileStream *This, UINT64 *fileSize) {
  return fs_GetFileSize((IDWriteFontFileStream *)This, fileSize);
}
/* Calls fs_GetLastWriteTime for IDWriteFontFileStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstream_GetLastWriteTime(IDWriteFontFileStream *This, UINT64 *lastWriteTime) {
  return fs_GetLastWriteTime((IDWriteFontFileStream *)This, lastWriteTime);
}
static const IDWriteFontFileStreamVtbl dwstream_vtbl = {
    dwstream_QueryInterface,
    dwstream_AddRef,
    dwstream_Release,
    dwstream_ReadFileFragment,
    dwstream_ReleaseFileFragment,
    dwstream_GetFileSize,
    dwstream_GetLastWriteTime,
};

/* Calls lfl_QueryInterface for IDWriteLocalFontFileLoader. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwloader_QueryInterface(IDWriteLocalFontFileLoader *This, REFIID riid, void **ppvObject) {
  return lfl_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls lfl_AddRef for IDWriteLocalFontFileLoader. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwloader_AddRef(IDWriteLocalFontFileLoader *This) {
  return lfl_AddRef((IUnknown *)This);
}
/* Calls lfl_Release for IDWriteLocalFontFileLoader. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwloader_Release(IDWriteLocalFontFileLoader *This) {
  return lfl_Release((IUnknown *)This);
}
/* Calls lfl_CreateStreamFromKey for IDWriteLocalFontFileLoader. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwloader_CreateStreamFromKey(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileStream **fontFileStream) {
  return lfl_CreateStreamFromKey((IDWriteFontFileLoader *)This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileStream);
}
/* Calls lfl_GetFilePathLengthFromKey for IDWriteLocalFontFileLoader. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwloader_GetFilePathLengthFromKey(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, UINT32 *filePathLength) {
  return lfl_GetFilePathLengthFromKey((IDWriteLocalFontFileLoader *)This, fontFileReferenceKey, fontFileReferenceKeySize, filePathLength);
}
/* Calls lfl_GetFilePathFromKey for IDWriteLocalFontFileLoader. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwloader_GetFilePathFromKey(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, WCHAR *filePath, UINT32 filePathSize) {
  return lfl_GetFilePathFromKey((IDWriteLocalFontFileLoader *)This, fontFileReferenceKey, fontFileReferenceKeySize, filePath, filePathSize);
}
/* Calls lfl_GetLastWriteTimeFromKey for IDWriteLocalFontFileLoader. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwloader_GetLastWriteTimeFromKey(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, FILETIME *lastWriteTime) {
  return lfl_GetLastWriteTimeFromKey((IDWriteLocalFontFileLoader *)This, fontFileReferenceKey, fontFileReferenceKeySize, lastWriteTime);
}
static const IDWriteLocalFontFileLoaderVtbl dwloader_vtbl = {
    dwloader_QueryInterface,
    dwloader_AddRef,
    dwloader_Release,
    dwloader_CreateStreamFromKey,
    dwloader_GetFilePathLengthFromKey,
    dwloader_GetFilePathFromKey,
    dwloader_GetLastWriteTimeFromKey,
};

/* Calls mfl_QueryInterface for IDWriteFontFileLoader. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwmemloader_QueryInterface(IDWriteFontFileLoader *This, REFIID riid, void **ppvObject) {
  return mfl_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls mfl_AddRef for IDWriteFontFileLoader. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwmemloader_AddRef(IDWriteFontFileLoader *This) {
  return mfl_AddRef((IUnknown *)This);
}
/* Calls mfl_Release for IDWriteFontFileLoader. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwmemloader_Release(IDWriteFontFileLoader *This) {
  return mfl_Release((IUnknown *)This);
}
/* Calls mfl_CreateStreamFromKey for IDWriteFontFileLoader. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwmemloader_CreateStreamFromKey(IDWriteFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileStream **fontFileStream) {
  return mfl_CreateStreamFromKey((IDWriteFontFileLoader *)This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileStream);
}
static const IDWriteFontFileLoaderVtbl dwmemloader_vtbl = {
    dwmemloader_QueryInterface,
    dwmemloader_AddRef,
    dwmemloader_Release,
    dwmemloader_CreateStreamFromKey,
};

/* Calls ff_QueryInterface for IDWriteFontFile. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfile_QueryInterface(IDWriteFontFile *This, REFIID riid, void **ppvObject) {
  return ff_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls ff_AddRef for IDWriteFontFile. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfile_AddRef(IDWriteFontFile *This) {
  return ff_AddRef((IUnknown *)This);
}
/* Calls ff_Release for IDWriteFontFile. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfile_Release(IDWriteFontFile *This) {
  return ff_Release((IUnknown *)This);
}
/* Calls ff_GetReferenceKey for IDWriteFontFile. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfile_GetReferenceKey(IDWriteFontFile *This, const void **fontFileReferenceKey, UINT32 *fontFileReferenceKeySize) {
  return ff_GetReferenceKey((IDWriteFontFile *)This, fontFileReferenceKey, fontFileReferenceKeySize);
}
/* Calls ff_GetLoader for IDWriteFontFile. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfile_GetLoader(IDWriteFontFile *This, IDWriteFontFileLoader **fontFileLoader) {
  return ff_GetLoader((IDWriteFontFile *)This, fontFileLoader);
}
/* Calls ff_Analyze for IDWriteFontFile. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfile_Analyze(IDWriteFontFile *This, BOOL *isSupportedFontType, DWRITE_FONT_FILE_TYPE *fontFileType, DWRITE_FONT_FACE_TYPE *fontFaceType, UINT32 *numberOfFaces) {
  return ff_Analyze((IDWriteFontFile *)This, isSupportedFontType, fontFileType, fontFaceType, numberOfFaces);
}
static const IDWriteFontFileVtbl dwfile_vtbl = {
    dwfile_QueryInterface,
    dwfile_AddRef,
    dwfile_Release,
    dwfile_GetReferenceKey,
    dwfile_GetLoader,
    dwfile_Analyze,
};

/* Calls ls_QueryInterface for IDWriteLocalizedStrings. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstrings_QueryInterface(IDWriteLocalizedStrings *This, REFIID riid, void **ppvObject) {
  return ls_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls ls_AddRef for IDWriteLocalizedStrings. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwstrings_AddRef(IDWriteLocalizedStrings *This) {
  return ls_AddRef((IUnknown *)This);
}
/* Calls ls_Release for IDWriteLocalizedStrings. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwstrings_Release(IDWriteLocalizedStrings *This) {
  return ls_Release((IUnknown *)This);
}
/* Calls ls_GetCount for IDWriteLocalizedStrings. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwstrings_GetCount(IDWriteLocalizedStrings *This) {
  return ls_GetCount((IDWriteLocalizedStrings *)This);
}
/* Calls ls_FindLocaleName for IDWriteLocalizedStrings. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstrings_FindLocaleName(IDWriteLocalizedStrings *This, const WCHAR *localeName, UINT32 *index, BOOL *exists) {
  return ls_FindLocaleName((IDWriteLocalizedStrings *)This, localeName, index, exists);
}
/* Calls ls_GetLocaleNameLength for IDWriteLocalizedStrings. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstrings_GetLocaleNameLength(IDWriteLocalizedStrings *This, UINT32 index, UINT32 *length) {
  return ls_GetLocaleNameLength((IDWriteLocalizedStrings *)This, index, length);
}
/* Calls ls_GetLocaleName for IDWriteLocalizedStrings. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstrings_GetLocaleName(IDWriteLocalizedStrings *This, UINT32 index, WCHAR *localeName, UINT32 size) {
  return ls_GetLocaleName((IDWriteLocalizedStrings *)This, index, localeName, size);
}
/* Calls ls_GetStringLength for IDWriteLocalizedStrings. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstrings_GetStringLength(IDWriteLocalizedStrings *This, UINT32 index, UINT32 *length) {
  return ls_GetStringLength((IDWriteLocalizedStrings *)This, index, length);
}
/* Calls ls_GetString for IDWriteLocalizedStrings. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwstrings_GetString(IDWriteLocalizedStrings *This, UINT32 index, WCHAR *stringBuffer, UINT32 size) {
  return ls_GetString((IDWriteLocalizedStrings *)This, index, stringBuffer, size);
}
static const IDWriteLocalizedStringsVtbl dwstrings_vtbl = {
    dwstrings_QueryInterface,
    dwstrings_AddRef,
    dwstrings_Release,
    dwstrings_GetCount,
    dwstrings_FindLocaleName,
    dwstrings_GetLocaleNameLength,
    dwstrings_GetLocaleName,
    dwstrings_GetStringLength,
    dwstrings_GetString,
};

/* Calls fc_QueryInterface for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_QueryInterface(IDWriteFontFace *This, REFIID riid, void **ppvObject) {
  return fc_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls fc_AddRef for IDWriteFontFace. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwface_AddRef(IDWriteFontFace *This) {
  return fc_AddRef((IUnknown *)This);
}
/* Calls fc_Release for IDWriteFontFace. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwface_Release(IDWriteFontFace *This) {
  return fc_Release((IUnknown *)This);
}
/* Calls fc_GetType for IDWriteFontFace. */
static D2D_METHOD DWRITE_FONT_FACE_TYPE STDMETHODCALLTYPE dwface_GetType(IDWriteFontFace *This) {
  return fc_GetType((IDWriteFontFace *)This);
}
/* Calls fc_GetFiles for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_GetFiles(IDWriteFontFace *This, UINT32 *numberOfFiles, IDWriteFontFile **fontFiles) {
  return fc_GetFiles((IDWriteFontFace *)This, numberOfFiles, fontFiles);
}
/* Calls fc_GetIndex for IDWriteFontFace. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwface_GetIndex(IDWriteFontFace *This) {
  return fc_GetIndex((IDWriteFontFace *)This);
}
/* Calls fc_GetSimulations for IDWriteFontFace. */
static D2D_METHOD DWRITE_FONT_SIMULATIONS STDMETHODCALLTYPE dwface_GetSimulations(IDWriteFontFace *This) {
  return fc_GetSimulations((IDWriteFontFace *)This);
}
/* Calls fc_IsSymbolFont for IDWriteFontFace. */
static D2D_METHOD BOOL STDMETHODCALLTYPE dwface_IsSymbolFont(IDWriteFontFace *This) {
  return fc_IsSymbolFont((IDWriteFontFace *)This);
}
/* Calls fc_GetMetrics for IDWriteFontFace. */
static D2D_METHOD void STDMETHODCALLTYPE dwface_GetMetrics(IDWriteFontFace *This, DWRITE_FONT_METRICS *fontFaceMetrics) {
  fc_GetMetrics((IDWriteFontFace *)This, fontFaceMetrics);
}
/* Calls fc_GetGlyphCount for IDWriteFontFace. */
static D2D_METHOD UINT16 STDMETHODCALLTYPE dwface_GetGlyphCount(IDWriteFontFace *This) {
  return fc_GetGlyphCount((IDWriteFontFace *)This);
}
/* Calls fc_GetDesignGlyphMetrics for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_GetDesignGlyphMetrics(IDWriteFontFace *This, const UINT16 *glyphIndices, UINT32 glyphCount, DWRITE_GLYPH_METRICS *glyphMetrics, BOOL isSideways) {
  return fc_GetDesignGlyphMetrics((IDWriteFontFace *)This, glyphIndices, glyphCount, glyphMetrics, isSideways);
}
/* Calls fc_GetGlyphIndices for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_GetGlyphIndices(IDWriteFontFace *This, const UINT32 *codePoints, UINT32 codePointCount, UINT16 *glyphIndices) {
  return fc_GetGlyphIndices((IDWriteFontFace *)This, codePoints, codePointCount, glyphIndices);
}
/* Calls fc_TryGetFontTable for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_TryGetFontTable(IDWriteFontFace *This, UINT32 openTypeTableTag, const void **tableData, UINT32 *tableSize, void **tableContext, BOOL *exists) {
  return fc_TryGetFontTable((IDWriteFontFace *)This, openTypeTableTag, tableData, tableSize, tableContext, exists);
}
/* Calls fc_ReleaseFontTable for IDWriteFontFace. */
static D2D_METHOD void STDMETHODCALLTYPE dwface_ReleaseFontTable(IDWriteFontFace *This, void *tableContext) {
  fc_ReleaseFontTable((IDWriteFontFace *)This, tableContext);
}
/* Calls fc_GetGlyphRunOutline for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_GetGlyphRunOutline(IDWriteFontFace *This, FLOAT emSize, const UINT16 *glyphIndices, const FLOAT *glyphAdvances, const DWRITE_GLYPH_OFFSET *glyphOffsets, UINT32 glyphCount, BOOL isSideways, BOOL isRightToLeft, IDWriteGeometrySink *geometrySink) {
  return fc_GetGlyphRunOutline((IDWriteFontFace *)This, emSize, glyphIndices, glyphAdvances, glyphOffsets, glyphCount, isSideways, isRightToLeft, geometrySink);
}
/* Calls fc_GetRecommendedRenderingMode for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_GetRecommendedRenderingMode(IDWriteFontFace *This, FLOAT emSize, FLOAT pixelsPerDip, DWRITE_MEASURING_MODE measuringMode, IDWriteRenderingParams *renderingParams, DWRITE_RENDERING_MODE *renderingMode) {
  return fc_GetRecommendedRenderingMode((IDWriteFontFace *)This, emSize, pixelsPerDip, measuringMode, renderingParams, renderingMode);
}
/* Calls fc_GetGdiCompatibleMetrics for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_GetGdiCompatibleMetrics(IDWriteFontFace *This, FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, DWRITE_FONT_METRICS *fontFaceMetrics) {
  return fc_GetGdiCompatibleMetrics((IDWriteFontFace *)This, emSize, pixelsPerDip, transform, fontFaceMetrics);
}
/* Calls fc_GetGdiCompatibleGlyphMetrics for IDWriteFontFace. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwface_GetGdiCompatibleGlyphMetrics(IDWriteFontFace *This, FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, const UINT16 *glyphIndices, UINT32 glyphCount, DWRITE_GLYPH_METRICS *glyphMetrics, BOOL isSideways) {
  return fc_GetGdiCompatibleGlyphMetrics((IDWriteFontFace *)This, emSize, pixelsPerDip, transform, useGdiNatural, glyphIndices, glyphCount, glyphMetrics, isSideways);
}
static const IDWriteFontFaceVtbl dwface_vtbl = {
    dwface_QueryInterface,
    dwface_AddRef,
    dwface_Release,
    dwface_GetType,
    dwface_GetFiles,
    dwface_GetIndex,
    dwface_GetSimulations,
    dwface_IsSymbolFont,
    dwface_GetMetrics,
    dwface_GetGlyphCount,
    dwface_GetDesignGlyphMetrics,
    dwface_GetGlyphIndices,
    dwface_TryGetFontTable,
    dwface_ReleaseFontTable,
    dwface_GetGlyphRunOutline,
    dwface_GetRecommendedRenderingMode,
    dwface_GetGdiCompatibleMetrics,
    dwface_GetGdiCompatibleGlyphMetrics,
};
