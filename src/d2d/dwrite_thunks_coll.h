/* dwrite_thunks_coll.h - the vtables of softgfx DirectWrite objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls fn_QueryInterface for IDWriteFont. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfont_QueryInterface(IDWriteFont *This, REFIID riid, void **ppvObject) {
  return fn_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls fn_AddRef for IDWriteFont. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfont_AddRef(IDWriteFont *This) {
  return fn_AddRef((IUnknown *)This);
}
/* Calls fn_Release for IDWriteFont. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfont_Release(IDWriteFont *This) {
  return fn_Release((IUnknown *)This);
}
/* Calls fn_GetFontFamily for IDWriteFont. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfont_GetFontFamily(IDWriteFont *This, IDWriteFontFamily **fontFamily) {
  return fn_GetFontFamily((IDWriteFont *)This, fontFamily);
}
/* Calls fn_GetWeight for IDWriteFont. */
static D2D_METHOD DWRITE_FONT_WEIGHT STDMETHODCALLTYPE dwfont_GetWeight(IDWriteFont *This) {
  return fn_GetWeight((IDWriteFont *)This);
}
/* Calls fn_GetStretch for IDWriteFont. */
static D2D_METHOD DWRITE_FONT_STRETCH STDMETHODCALLTYPE dwfont_GetStretch(IDWriteFont *This) {
  return fn_GetStretch((IDWriteFont *)This);
}
/* Calls fn_GetStyle for IDWriteFont. */
static D2D_METHOD DWRITE_FONT_STYLE STDMETHODCALLTYPE dwfont_GetStyle(IDWriteFont *This) {
  return fn_GetStyle((IDWriteFont *)This);
}
/* Calls fn_IsSymbolFont for IDWriteFont. */
static D2D_METHOD BOOL STDMETHODCALLTYPE dwfont_IsSymbolFont(IDWriteFont *This) {
  return fn_IsSymbolFont((IDWriteFont *)This);
}
/* Calls fn_GetFaceNames for IDWriteFont. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfont_GetFaceNames(IDWriteFont *This, IDWriteLocalizedStrings **names) {
  return fn_GetFaceNames((IDWriteFont *)This, names);
}
/* Calls fn_GetInformationalStrings for IDWriteFont. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfont_GetInformationalStrings(IDWriteFont *This, DWRITE_INFORMATIONAL_STRING_ID informationalStringID, IDWriteLocalizedStrings **informationalStrings, BOOL *exists) {
  return fn_GetInformationalStrings((IDWriteFont *)This, informationalStringID, informationalStrings, exists);
}
/* Calls fn_GetSimulations for IDWriteFont. */
static D2D_METHOD DWRITE_FONT_SIMULATIONS STDMETHODCALLTYPE dwfont_GetSimulations(IDWriteFont *This) {
  return fn_GetSimulations((IDWriteFont *)This);
}
/* Calls fn_GetMetrics for IDWriteFont. */
static D2D_METHOD void STDMETHODCALLTYPE dwfont_GetMetrics(IDWriteFont *This, DWRITE_FONT_METRICS *fontMetrics) {
  fn_GetMetrics((IDWriteFont *)This, fontMetrics);
}
/* Calls fn_HasCharacter for IDWriteFont. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfont_HasCharacter(IDWriteFont *This, UINT32 unicodeValue, BOOL *exists) {
  return fn_HasCharacter((IDWriteFont *)This, unicodeValue, exists);
}
/* Calls fn_CreateFontFace for IDWriteFont. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfont_CreateFontFace(IDWriteFont *This, IDWriteFontFace **fontFace) {
  return fn_CreateFontFace((IDWriteFont *)This, fontFace);
}
static const IDWriteFontVtbl dwfont_vtbl = {
    dwfont_QueryInterface,
    dwfont_AddRef,
    dwfont_Release,
    dwfont_GetFontFamily,
    dwfont_GetWeight,
    dwfont_GetStretch,
    dwfont_GetStyle,
    dwfont_IsSymbolFont,
    dwfont_GetFaceNames,
    dwfont_GetInformationalStrings,
    dwfont_GetSimulations,
    dwfont_GetMetrics,
    dwfont_HasCharacter,
    dwfont_CreateFontFace,
};

/* Calls fl_QueryInterface for IDWriteFontList. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlist_QueryInterface(IDWriteFontList *This, REFIID riid, void **ppvObject) {
  return fl_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls fl_AddRef for IDWriteFontList. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwlist_AddRef(IDWriteFontList *This) {
  return fl_AddRef((IUnknown *)This);
}
/* Calls fl_Release for IDWriteFontList. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwlist_Release(IDWriteFontList *This) {
  return fl_Release((IUnknown *)This);
}
/* Calls fl_GetFontCollection for IDWriteFontList. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlist_GetFontCollection(IDWriteFontList *This, IDWriteFontCollection **fontCollection) {
  return fl_GetFontCollection((IDWriteFontList *)This, fontCollection);
}
/* Calls fl_GetFontCount for IDWriteFontList. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwlist_GetFontCount(IDWriteFontList *This) {
  return fl_GetFontCount((IDWriteFontList *)This);
}
/* Calls fl_GetFont for IDWriteFontList. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlist_GetFont(IDWriteFontList *This, UINT32 index, IDWriteFont **font) {
  return fl_GetFont((IDWriteFontList *)This, index, font);
}
static const IDWriteFontListVtbl dwlist_vtbl = {
    dwlist_QueryInterface,
    dwlist_AddRef,
    dwlist_Release,
    dwlist_GetFontCollection,
    dwlist_GetFontCount,
    dwlist_GetFont,
};

/* Calls fam_QueryInterface for IDWriteFontFamily. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfamily_QueryInterface(IDWriteFontFamily *This, REFIID riid, void **ppvObject) {
  return fam_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls fam_AddRef for IDWriteFontFamily. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfamily_AddRef(IDWriteFontFamily *This) {
  return fam_AddRef((IUnknown *)This);
}
/* Calls fam_Release for IDWriteFontFamily. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwfamily_Release(IDWriteFontFamily *This) {
  return fam_Release((IUnknown *)This);
}
/* Calls fam_GetFontCollection for IDWriteFontFamily. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfamily_GetFontCollection(IDWriteFontFamily *This, IDWriteFontCollection **fontCollection) {
  return fam_GetFontCollection((IDWriteFontList *)This, fontCollection);
}
/* Calls fam_GetFontCount for IDWriteFontFamily. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwfamily_GetFontCount(IDWriteFontFamily *This) {
  return fam_GetFontCount((IDWriteFontList *)This);
}
/* Calls fam_GetFont for IDWriteFontFamily. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfamily_GetFont(IDWriteFontFamily *This, UINT32 index, IDWriteFont **font) {
  return fam_GetFont((IDWriteFontList *)This, index, font);
}
/* Calls fam_GetFamilyNames for IDWriteFontFamily. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfamily_GetFamilyNames(IDWriteFontFamily *This, IDWriteLocalizedStrings **names) {
  return fam_GetFamilyNames((IDWriteFontFamily *)This, names);
}
/* Calls fam_GetFirstMatchingFont for IDWriteFontFamily. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfamily_GetFirstMatchingFont(IDWriteFontFamily *This, DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STRETCH stretch, DWRITE_FONT_STYLE style, IDWriteFont **matchingFont) {
  return fam_GetFirstMatchingFont((IDWriteFontFamily *)This, weight, stretch, style, matchingFont);
}
/* Calls fam_GetMatchingFonts for IDWriteFontFamily. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwfamily_GetMatchingFonts(IDWriteFontFamily *This, DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STRETCH stretch, DWRITE_FONT_STYLE style, IDWriteFontList **matchingFonts) {
  return fam_GetMatchingFonts((IDWriteFontFamily *)This, weight, stretch, style, matchingFonts);
}
static const IDWriteFontFamilyVtbl dwfamily_vtbl = {
    dwfamily_QueryInterface,
    dwfamily_AddRef,
    dwfamily_Release,
    dwfamily_GetFontCollection,
    dwfamily_GetFontCount,
    dwfamily_GetFont,
    dwfamily_GetFamilyNames,
    dwfamily_GetFirstMatchingFont,
    dwfamily_GetMatchingFonts,
};

/* Calls col_QueryInterface for IDWriteFontCollection. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwcoll_QueryInterface(IDWriteFontCollection *This, REFIID riid, void **ppvObject) {
  return col_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls col_AddRef for IDWriteFontCollection. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwcoll_AddRef(IDWriteFontCollection *This) {
  return col_AddRef((IUnknown *)This);
}
/* Calls col_Release for IDWriteFontCollection. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwcoll_Release(IDWriteFontCollection *This) {
  return col_Release((IUnknown *)This);
}
/* Calls col_GetFontFamilyCount for IDWriteFontCollection. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwcoll_GetFontFamilyCount(IDWriteFontCollection *This) {
  return col_GetFontFamilyCount((IDWriteFontCollection *)This);
}
/* Calls col_GetFontFamily for IDWriteFontCollection. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwcoll_GetFontFamily(IDWriteFontCollection *This, UINT32 index, IDWriteFontFamily **fontFamily) {
  return col_GetFontFamily((IDWriteFontCollection *)This, index, fontFamily);
}
/* Calls col_FindFamilyName for IDWriteFontCollection. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwcoll_FindFamilyName(IDWriteFontCollection *This, const WCHAR *familyName, UINT32 *index, BOOL *exists) {
  return col_FindFamilyName((IDWriteFontCollection *)This, familyName, index, exists);
}
/* Calls col_GetFontFromFontFace for IDWriteFontCollection. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwcoll_GetFontFromFontFace(IDWriteFontCollection *This, IDWriteFontFace *fontFace, IDWriteFont **font) {
  return col_GetFontFromFontFace((IDWriteFontCollection *)This, fontFace, font);
}
static const IDWriteFontCollectionVtbl dwcoll_vtbl = {
    dwcoll_QueryInterface,
    dwcoll_AddRef,
    dwcoll_Release,
    dwcoll_GetFontFamilyCount,
    dwcoll_GetFontFamily,
    dwcoll_FindFamilyName,
    dwcoll_GetFontFromFontFace,
};
