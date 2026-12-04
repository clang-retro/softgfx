/* dwrite_thunks_layout.h - the vtables of softgfx DirectWrite objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls tf_QueryInterface for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_QueryInterface(IDWriteTextFormat *This, REFIID riid, void **ppvObject) {
  return tf_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls tf_AddRef for IDWriteTextFormat. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwformat_AddRef(IDWriteTextFormat *This) {
  return tf_AddRef((IUnknown *)This);
}
/* Calls tf_Release for IDWriteTextFormat. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwformat_Release(IDWriteTextFormat *This) {
  return tf_Release((IUnknown *)This);
}
/* Calls tf_SetTextAlignment for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetTextAlignment(IDWriteTextFormat *This, DWRITE_TEXT_ALIGNMENT textAlignment) {
  return tf_SetTextAlignment((IDWriteTextFormat *)This, textAlignment);
}
/* Calls tf_SetParagraphAlignment for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetParagraphAlignment(IDWriteTextFormat *This, DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment) {
  return tf_SetParagraphAlignment((IDWriteTextFormat *)This, paragraphAlignment);
}
/* Calls tf_SetWordWrapping for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetWordWrapping(IDWriteTextFormat *This, DWRITE_WORD_WRAPPING wordWrapping) {
  return tf_SetWordWrapping((IDWriteTextFormat *)This, wordWrapping);
}
/* Calls tf_SetReadingDirection for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetReadingDirection(IDWriteTextFormat *This, DWRITE_READING_DIRECTION readingDirection) {
  return tf_SetReadingDirection((IDWriteTextFormat *)This, readingDirection);
}
/* Calls tf_SetFlowDirection for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetFlowDirection(IDWriteTextFormat *This, DWRITE_FLOW_DIRECTION flowDirection) {
  return tf_SetFlowDirection((IDWriteTextFormat *)This, flowDirection);
}
/* Calls tf_SetIncrementalTabStop for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetIncrementalTabStop(IDWriteTextFormat *This, FLOAT incrementalTabStop) {
  return tf_SetIncrementalTabStop((IDWriteTextFormat *)This, incrementalTabStop);
}
/* Calls tf_SetTrimming for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetTrimming(IDWriteTextFormat *This, const DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject *trimmingSign) {
  return tf_SetTrimming((IDWriteTextFormat *)This, trimmingOptions, trimmingSign);
}
/* Calls tf_SetLineSpacing for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_SetLineSpacing(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD lineSpacingMethod, FLOAT lineSpacing, FLOAT baseline) {
  return tf_SetLineSpacing((IDWriteTextFormat *)This, lineSpacingMethod, lineSpacing, baseline);
}
/* Calls tf_GetTextAlignment for IDWriteTextFormat. */
static D2D_METHOD DWRITE_TEXT_ALIGNMENT STDMETHODCALLTYPE dwformat_GetTextAlignment(IDWriteTextFormat *This) {
  return tf_GetTextAlignment((IDWriteTextFormat *)This);
}
/* Calls tf_GetParagraphAlignment for IDWriteTextFormat. */
static D2D_METHOD DWRITE_PARAGRAPH_ALIGNMENT STDMETHODCALLTYPE dwformat_GetParagraphAlignment(IDWriteTextFormat *This) {
  return tf_GetParagraphAlignment((IDWriteTextFormat *)This);
}
/* Calls tf_GetWordWrapping for IDWriteTextFormat. */
static D2D_METHOD DWRITE_WORD_WRAPPING STDMETHODCALLTYPE dwformat_GetWordWrapping(IDWriteTextFormat *This) {
  return tf_GetWordWrapping((IDWriteTextFormat *)This);
}
/* Calls tf_GetReadingDirection for IDWriteTextFormat. */
static D2D_METHOD DWRITE_READING_DIRECTION STDMETHODCALLTYPE dwformat_GetReadingDirection(IDWriteTextFormat *This) {
  return tf_GetReadingDirection((IDWriteTextFormat *)This);
}
/* Calls tf_GetFlowDirection for IDWriteTextFormat. */
static D2D_METHOD DWRITE_FLOW_DIRECTION STDMETHODCALLTYPE dwformat_GetFlowDirection(IDWriteTextFormat *This) {
  return tf_GetFlowDirection((IDWriteTextFormat *)This);
}
/* Calls tf_GetIncrementalTabStop for IDWriteTextFormat. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwformat_GetIncrementalTabStop(IDWriteTextFormat *This) {
  return tf_GetIncrementalTabStop((IDWriteTextFormat *)This);
}
/* Calls tf_GetTrimming for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_GetTrimming(IDWriteTextFormat *This, DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject **trimmingSign) {
  return tf_GetTrimming((IDWriteTextFormat *)This, trimmingOptions, trimmingSign);
}
/* Calls tf_GetLineSpacing for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_GetLineSpacing(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD *lineSpacingMethod, FLOAT *lineSpacing, FLOAT *baseline) {
  return tf_GetLineSpacing((IDWriteTextFormat *)This, lineSpacingMethod, lineSpacing, baseline);
}
/* Calls tf_GetFontCollection for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_GetFontCollection(IDWriteTextFormat *This, IDWriteFontCollection **fontCollection) {
  return tf_GetFontCollection((IDWriteTextFormat *)This, fontCollection);
}
/* Calls tf_GetFontFamilyNameLength for IDWriteTextFormat. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwformat_GetFontFamilyNameLength(IDWriteTextFormat *This) {
  return tf_GetFontFamilyNameLength((IDWriteTextFormat *)This);
}
/* Calls tf_GetFontFamilyName for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_GetFontFamilyName(IDWriteTextFormat *This, WCHAR *fontFamilyName, UINT32 nameSize) {
  return tf_GetFontFamilyName((IDWriteTextFormat *)This, fontFamilyName, nameSize);
}
/* Calls tf_GetFontWeight for IDWriteTextFormat. */
static D2D_METHOD DWRITE_FONT_WEIGHT STDMETHODCALLTYPE dwformat_GetFontWeight(IDWriteTextFormat *This) {
  return tf_GetFontWeight((IDWriteTextFormat *)This);
}
/* Calls tf_GetFontStyle for IDWriteTextFormat. */
static D2D_METHOD DWRITE_FONT_STYLE STDMETHODCALLTYPE dwformat_GetFontStyle(IDWriteTextFormat *This) {
  return tf_GetFontStyle((IDWriteTextFormat *)This);
}
/* Calls tf_GetFontStretch for IDWriteTextFormat. */
static D2D_METHOD DWRITE_FONT_STRETCH STDMETHODCALLTYPE dwformat_GetFontStretch(IDWriteTextFormat *This) {
  return tf_GetFontStretch((IDWriteTextFormat *)This);
}
/* Calls tf_GetFontSize for IDWriteTextFormat. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwformat_GetFontSize(IDWriteTextFormat *This) {
  return tf_GetFontSize((IDWriteTextFormat *)This);
}
/* Calls tf_GetLocaleNameLength for IDWriteTextFormat. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwformat_GetLocaleNameLength(IDWriteTextFormat *This) {
  return tf_GetLocaleNameLength((IDWriteTextFormat *)This);
}
/* Calls tf_GetLocaleName for IDWriteTextFormat. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwformat_GetLocaleName(IDWriteTextFormat *This, WCHAR *localeName, UINT32 nameSize) {
  return tf_GetLocaleName((IDWriteTextFormat *)This, localeName, nameSize);
}
static const IDWriteTextFormatVtbl dwformat_vtbl = {
    dwformat_QueryInterface,
    dwformat_AddRef,
    dwformat_Release,
    dwformat_SetTextAlignment,
    dwformat_SetParagraphAlignment,
    dwformat_SetWordWrapping,
    dwformat_SetReadingDirection,
    dwformat_SetFlowDirection,
    dwformat_SetIncrementalTabStop,
    dwformat_SetTrimming,
    dwformat_SetLineSpacing,
    dwformat_GetTextAlignment,
    dwformat_GetParagraphAlignment,
    dwformat_GetWordWrapping,
    dwformat_GetReadingDirection,
    dwformat_GetFlowDirection,
    dwformat_GetIncrementalTabStop,
    dwformat_GetTrimming,
    dwformat_GetLineSpacing,
    dwformat_GetFontCollection,
    dwformat_GetFontFamilyNameLength,
    dwformat_GetFontFamilyName,
    dwformat_GetFontWeight,
    dwformat_GetFontStyle,
    dwformat_GetFontStretch,
    dwformat_GetFontSize,
    dwformat_GetLocaleNameLength,
    dwformat_GetLocaleName,
};

/* Calls tl_QueryInterface for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_QueryInterface(IDWriteTextLayout *This, REFIID riid, void **ppvObject) {
  return tl_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls tl_AddRef for IDWriteTextLayout. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwlayout_AddRef(IDWriteTextLayout *This) {
  return tl_AddRef((IUnknown *)This);
}
/* Calls tl_Release for IDWriteTextLayout. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwlayout_Release(IDWriteTextLayout *This) {
  return tl_Release((IUnknown *)This);
}
/* Calls tl_SetTextAlignment for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetTextAlignment(IDWriteTextLayout *This, DWRITE_TEXT_ALIGNMENT textAlignment) {
  return tl_SetTextAlignment((IDWriteTextFormat *)This, textAlignment);
}
/* Calls tl_SetParagraphAlignment for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetParagraphAlignment(IDWriteTextLayout *This, DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment) {
  return tl_SetParagraphAlignment((IDWriteTextFormat *)This, paragraphAlignment);
}
/* Calls tl_SetWordWrapping for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetWordWrapping(IDWriteTextLayout *This, DWRITE_WORD_WRAPPING wordWrapping) {
  return tl_SetWordWrapping((IDWriteTextFormat *)This, wordWrapping);
}
/* Calls tl_SetReadingDirection for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetReadingDirection(IDWriteTextLayout *This, DWRITE_READING_DIRECTION readingDirection) {
  return tl_SetReadingDirection((IDWriteTextFormat *)This, readingDirection);
}
/* Calls tl_SetFlowDirection for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetFlowDirection(IDWriteTextLayout *This, DWRITE_FLOW_DIRECTION flowDirection) {
  return tl_SetFlowDirection((IDWriteTextFormat *)This, flowDirection);
}
/* Calls tl_SetIncrementalTabStop for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetIncrementalTabStop(IDWriteTextLayout *This, FLOAT incrementalTabStop) {
  return tl_SetIncrementalTabStop((IDWriteTextFormat *)This, incrementalTabStop);
}
/* Calls tl_SetTrimming for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetTrimming(IDWriteTextLayout *This, const DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject *trimmingSign) {
  return tl_SetTrimming((IDWriteTextFormat *)This, trimmingOptions, trimmingSign);
}
/* Calls tl_SetLineSpacing for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetLineSpacing(IDWriteTextLayout *This, DWRITE_LINE_SPACING_METHOD lineSpacingMethod, FLOAT lineSpacing, FLOAT baseline) {
  return tl_SetLineSpacing((IDWriteTextFormat *)This, lineSpacingMethod, lineSpacing, baseline);
}
/* Calls tl_GetTextAlignment for IDWriteTextLayout. */
static D2D_METHOD DWRITE_TEXT_ALIGNMENT STDMETHODCALLTYPE dwlayout_GetTextAlignment(IDWriteTextLayout *This) {
  return tl_GetTextAlignment((IDWriteTextFormat *)This);
}
/* Calls tl_GetParagraphAlignment for IDWriteTextLayout. */
static D2D_METHOD DWRITE_PARAGRAPH_ALIGNMENT STDMETHODCALLTYPE dwlayout_GetParagraphAlignment(IDWriteTextLayout *This) {
  return tl_GetParagraphAlignment((IDWriteTextFormat *)This);
}
/* Calls tl_GetWordWrapping for IDWriteTextLayout. */
static D2D_METHOD DWRITE_WORD_WRAPPING STDMETHODCALLTYPE dwlayout_GetWordWrapping(IDWriteTextLayout *This) {
  return tl_GetWordWrapping((IDWriteTextFormat *)This);
}
/* Calls tl_GetReadingDirection for IDWriteTextLayout. */
static D2D_METHOD DWRITE_READING_DIRECTION STDMETHODCALLTYPE dwlayout_GetReadingDirection(IDWriteTextLayout *This) {
  return tl_GetReadingDirection((IDWriteTextFormat *)This);
}
/* Calls tl_GetFlowDirection for IDWriteTextLayout. */
static D2D_METHOD DWRITE_FLOW_DIRECTION STDMETHODCALLTYPE dwlayout_GetFlowDirection(IDWriteTextLayout *This) {
  return tl_GetFlowDirection((IDWriteTextFormat *)This);
}
/* Calls tl_GetIncrementalTabStop for IDWriteTextLayout. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwlayout_GetIncrementalTabStop(IDWriteTextLayout *This) {
  return tl_GetIncrementalTabStop((IDWriteTextFormat *)This);
}
/* Calls tl_GetTrimming for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetTrimming(IDWriteTextLayout *This, DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject **trimmingSign) {
  return tl_GetTrimming((IDWriteTextFormat *)This, trimmingOptions, trimmingSign);
}
/* Calls tl_GetLineSpacing for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetLineSpacing(IDWriteTextLayout *This, DWRITE_LINE_SPACING_METHOD *lineSpacingMethod, FLOAT *lineSpacing, FLOAT *baseline) {
  return tl_GetLineSpacing((IDWriteTextFormat *)This, lineSpacingMethod, lineSpacing, baseline);
}
/* Calls tl_GetFontCollection for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetFontCollection(IDWriteTextLayout *This, IDWriteFontCollection **fontCollection) {
  return tl_GetFontCollection((IDWriteTextFormat *)This, fontCollection);
}
/* Calls tl_GetFontFamilyNameLength for IDWriteTextLayout. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwlayout_GetFontFamilyNameLength(IDWriteTextLayout *This) {
  return tl_GetFontFamilyNameLength((IDWriteTextFormat *)This);
}
/* Calls tl_GetFontFamilyName for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetFontFamilyName(IDWriteTextLayout *This, WCHAR *fontFamilyName, UINT32 nameSize) {
  return tl_GetFontFamilyName((IDWriteTextFormat *)This, fontFamilyName, nameSize);
}
/* Calls tl_GetFontWeight for IDWriteTextLayout. */
static D2D_METHOD DWRITE_FONT_WEIGHT STDMETHODCALLTYPE dwlayout_GetFontWeight(IDWriteTextLayout *This) {
  return tl_GetFontWeight((IDWriteTextFormat *)This);
}
/* Calls tl_GetFontStyle for IDWriteTextLayout. */
static D2D_METHOD DWRITE_FONT_STYLE STDMETHODCALLTYPE dwlayout_GetFontStyle(IDWriteTextLayout *This) {
  return tl_GetFontStyle((IDWriteTextFormat *)This);
}
/* Calls tl_GetFontStretch for IDWriteTextLayout. */
static D2D_METHOD DWRITE_FONT_STRETCH STDMETHODCALLTYPE dwlayout_GetFontStretch(IDWriteTextLayout *This) {
  return tl_GetFontStretch((IDWriteTextFormat *)This);
}
/* Calls tl_GetFontSize for IDWriteTextLayout. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwlayout_GetFontSize(IDWriteTextLayout *This) {
  return tl_GetFontSize((IDWriteTextFormat *)This);
}
/* Calls tl_GetLocaleNameLength for IDWriteTextLayout. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwlayout_GetLocaleNameLength(IDWriteTextLayout *This) {
  return tl_GetLocaleNameLength((IDWriteTextFormat *)This);
}
/* Calls tl_GetLocaleName for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetLocaleName(IDWriteTextLayout *This, WCHAR *localeName, UINT32 nameSize) {
  return tl_GetLocaleName((IDWriteTextFormat *)This, localeName, nameSize);
}
/* Calls tl_SetMaxWidth for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetMaxWidth(IDWriteTextLayout *This, FLOAT maxWidth) {
  return tl_SetMaxWidth((IDWriteTextLayout *)This, maxWidth);
}
/* Calls tl_SetMaxHeight for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetMaxHeight(IDWriteTextLayout *This, FLOAT maxHeight) {
  return tl_SetMaxHeight((IDWriteTextLayout *)This, maxHeight);
}
/* Calls tl_SetFontCollection for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetFontCollection(IDWriteTextLayout *This, IDWriteFontCollection *fontCollection, DWRITE_TEXT_RANGE textRange) {
  return tl_SetFontCollection((IDWriteTextLayout *)This, fontCollection, textRange);
}
/* Calls tl_SetFontFamilyName for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetFontFamilyName(IDWriteTextLayout *This, const WCHAR *fontFamilyName, DWRITE_TEXT_RANGE textRange) {
  return tl_SetFontFamilyName((IDWriteTextLayout *)This, fontFamilyName, textRange);
}
/* Calls tl_SetFontWeight for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetFontWeight(IDWriteTextLayout *This, DWRITE_FONT_WEIGHT fontWeight, DWRITE_TEXT_RANGE textRange) {
  return tl_SetFontWeight((IDWriteTextLayout *)This, fontWeight, textRange);
}
/* Calls tl_SetFontStyle for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetFontStyle(IDWriteTextLayout *This, DWRITE_FONT_STYLE fontStyle, DWRITE_TEXT_RANGE textRange) {
  return tl_SetFontStyle((IDWriteTextLayout *)This, fontStyle, textRange);
}
/* Calls tl_SetFontStretch for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetFontStretch(IDWriteTextLayout *This, DWRITE_FONT_STRETCH fontStretch, DWRITE_TEXT_RANGE textRange) {
  return tl_SetFontStretch((IDWriteTextLayout *)This, fontStretch, textRange);
}
/* Calls tl_SetFontSize for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetFontSize(IDWriteTextLayout *This, FLOAT fontSize, DWRITE_TEXT_RANGE textRange) {
  return tl_SetFontSize((IDWriteTextLayout *)This, fontSize, textRange);
}
/* Calls tl_SetUnderline for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetUnderline(IDWriteTextLayout *This, BOOL hasUnderline, DWRITE_TEXT_RANGE textRange) {
  return tl_SetUnderline((IDWriteTextLayout *)This, hasUnderline, textRange);
}
/* Calls tl_SetStrikethrough for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetStrikethrough(IDWriteTextLayout *This, BOOL hasStrikethrough, DWRITE_TEXT_RANGE textRange) {
  return tl_SetStrikethrough((IDWriteTextLayout *)This, hasStrikethrough, textRange);
}
/* Calls tl_SetDrawingEffect for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetDrawingEffect(IDWriteTextLayout *This, IUnknown *drawingEffect, DWRITE_TEXT_RANGE textRange) {
  return tl_SetDrawingEffect((IDWriteTextLayout *)This, drawingEffect, textRange);
}
/* Calls tl_SetInlineObject for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetInlineObject(IDWriteTextLayout *This, IDWriteInlineObject *inlineObject, DWRITE_TEXT_RANGE textRange) {
  return tl_SetInlineObject((IDWriteTextLayout *)This, inlineObject, textRange);
}
/* Calls tl_SetTypography for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetTypography(IDWriteTextLayout *This, IDWriteTypography *typography, DWRITE_TEXT_RANGE textRange) {
  return tl_SetTypography((IDWriteTextLayout *)This, typography, textRange);
}
/* Calls tl_SetLocaleName for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_SetLocaleName(IDWriteTextLayout *This, const WCHAR *localeName, DWRITE_TEXT_RANGE textRange) {
  return tl_SetLocaleName((IDWriteTextLayout *)This, localeName, textRange);
}
/* Calls tl_GetMaxWidth for IDWriteTextLayout. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwlayout_GetMaxWidth(IDWriteTextLayout *This) {
  return tl_GetMaxWidth((IDWriteTextLayout *)This);
}
/* Calls tl_GetMaxHeight for IDWriteTextLayout. */
static D2D_METHOD FLOAT STDMETHODCALLTYPE dwlayout_GetMaxHeight(IDWriteTextLayout *This) {
  return tl_GetMaxHeight((IDWriteTextLayout *)This);
}
/* Calls tl_GetFontCollectionAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetFontCollection(IDWriteTextLayout *This, UINT32 currentPosition, IDWriteFontCollection **fontCollection, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetFontCollectionAt((IDWriteTextLayout *)This, currentPosition, fontCollection, textRange);
}
/* Calls tl_GetFontFamilyNameLengthAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetFontFamilyNameLength(IDWriteTextLayout *This, UINT32 currentPosition, UINT32 *nameLength, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetFontFamilyNameLengthAt((IDWriteTextLayout *)This, currentPosition, nameLength, textRange);
}
/* Calls tl_GetFontFamilyNameAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetFontFamilyName(IDWriteTextLayout *This, UINT32 currentPosition, WCHAR *fontFamilyName, UINT32 nameSize, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetFontFamilyNameAt((IDWriteTextLayout *)This, currentPosition, fontFamilyName, nameSize, textRange);
}
/* Calls tl_GetFontWeightAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetFontWeight(IDWriteTextLayout *This, UINT32 currentPosition, DWRITE_FONT_WEIGHT *fontWeight, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetFontWeightAt((IDWriteTextLayout *)This, currentPosition, fontWeight, textRange);
}
/* Calls tl_GetFontStyleAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetFontStyle(IDWriteTextLayout *This, UINT32 currentPosition, DWRITE_FONT_STYLE *fontStyle, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetFontStyleAt((IDWriteTextLayout *)This, currentPosition, fontStyle, textRange);
}
/* Calls tl_GetFontStretchAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetFontStretch(IDWriteTextLayout *This, UINT32 currentPosition, DWRITE_FONT_STRETCH *fontStretch, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetFontStretchAt((IDWriteTextLayout *)This, currentPosition, fontStretch, textRange);
}
/* Calls tl_GetFontSizeAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetFontSize(IDWriteTextLayout *This, UINT32 currentPosition, FLOAT *fontSize, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetFontSizeAt((IDWriteTextLayout *)This, currentPosition, fontSize, textRange);
}
/* Calls tl_GetUnderline for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetUnderline(IDWriteTextLayout *This, UINT32 currentPosition, BOOL *hasUnderline, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetUnderline((IDWriteTextLayout *)This, currentPosition, hasUnderline, textRange);
}
/* Calls tl_GetStrikethrough for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetStrikethrough(IDWriteTextLayout *This, UINT32 currentPosition, BOOL *hasStrikethrough, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetStrikethrough((IDWriteTextLayout *)This, currentPosition, hasStrikethrough, textRange);
}
/* Calls tl_GetDrawingEffect for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetDrawingEffect(IDWriteTextLayout *This, UINT32 currentPosition, IUnknown **drawingEffect, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetDrawingEffect((IDWriteTextLayout *)This, currentPosition, drawingEffect, textRange);
}
/* Calls tl_GetInlineObject for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetInlineObject(IDWriteTextLayout *This, UINT32 currentPosition, IDWriteInlineObject **inlineObject, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetInlineObject((IDWriteTextLayout *)This, currentPosition, inlineObject, textRange);
}
/* Calls tl_GetTypography for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetTypography(IDWriteTextLayout *This, UINT32 currentPosition, IDWriteTypography **typography, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetTypography((IDWriteTextLayout *)This, currentPosition, typography, textRange);
}
/* Calls tl_GetLocaleNameLengthAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetLocaleNameLength(IDWriteTextLayout *This, UINT32 currentPosition, UINT32 *nameLength, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetLocaleNameLengthAt((IDWriteTextLayout *)This, currentPosition, nameLength, textRange);
}
/* Calls tl_GetLocaleNameAt for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_IDWriteTextLayout_GetLocaleName(IDWriteTextLayout *This, UINT32 currentPosition, WCHAR *localeName, UINT32 nameSize, DWRITE_TEXT_RANGE *textRange) {
  return tl_GetLocaleNameAt((IDWriteTextLayout *)This, currentPosition, localeName, nameSize, textRange);
}
/* Calls tl_Draw for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_Draw(IDWriteTextLayout *This, void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY) {
  return tl_Draw((IDWriteTextLayout *)This, clientDrawingContext, renderer, originX, originY);
}
/* Calls tl_GetLineMetrics for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetLineMetrics(IDWriteTextLayout *This, DWRITE_LINE_METRICS *lineMetrics, UINT32 maxLineCount, UINT32 *actualLineCount) {
  return tl_GetLineMetrics((IDWriteTextLayout *)This, lineMetrics, maxLineCount, actualLineCount);
}
/* Calls tl_GetMetrics for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetMetrics(IDWriteTextLayout *This, DWRITE_TEXT_METRICS *textMetrics) {
  return tl_GetMetrics((IDWriteTextLayout *)This, textMetrics);
}
/* Calls tl_GetOverhangMetrics for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetOverhangMetrics(IDWriteTextLayout *This, DWRITE_OVERHANG_METRICS *overhangs) {
  return tl_GetOverhangMetrics((IDWriteTextLayout *)This, overhangs);
}
/* Calls tl_GetClusterMetrics for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_GetClusterMetrics(IDWriteTextLayout *This, DWRITE_CLUSTER_METRICS *clusterMetrics, UINT32 maxClusterCount, UINT32 *actualClusterCount) {
  return tl_GetClusterMetrics((IDWriteTextLayout *)This, clusterMetrics, maxClusterCount, actualClusterCount);
}
/* Calls tl_DetermineMinWidth for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_DetermineMinWidth(IDWriteTextLayout *This, FLOAT *minWidth) {
  return tl_DetermineMinWidth((IDWriteTextLayout *)This, minWidth);
}
/* Calls tl_HitTestPoint for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_HitTestPoint(IDWriteTextLayout *This, FLOAT pointX, FLOAT pointY, BOOL *isTrailingHit, BOOL *isInside, DWRITE_HIT_TEST_METRICS *hitTestMetrics) {
  return tl_HitTestPoint((IDWriteTextLayout *)This, pointX, pointY, isTrailingHit, isInside, hitTestMetrics);
}
/* Calls tl_HitTestTextPosition for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_HitTestTextPosition(IDWriteTextLayout *This, UINT32 textPosition, BOOL isTrailingHit, FLOAT *pointX, FLOAT *pointY, DWRITE_HIT_TEST_METRICS *hitTestMetrics) {
  return tl_HitTestTextPosition((IDWriteTextLayout *)This, textPosition, isTrailingHit, pointX, pointY, hitTestMetrics);
}
/* Calls tl_HitTestTextRange for IDWriteTextLayout. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwlayout_HitTestTextRange(IDWriteTextLayout *This, UINT32 textPosition, UINT32 textLength, FLOAT originX, FLOAT originY, DWRITE_HIT_TEST_METRICS *hitTestMetrics, UINT32 maxHitTestMetricsCount, UINT32 *actualHitTestMetricsCount) {
  return tl_HitTestTextRange((IDWriteTextLayout *)This, textPosition, textLength, originX, originY, hitTestMetrics, maxHitTestMetricsCount, actualHitTestMetricsCount);
}
static const IDWriteTextLayoutVtbl dwlayout_vtbl = {
    dwlayout_QueryInterface,
    dwlayout_AddRef,
    dwlayout_Release,
    dwlayout_SetTextAlignment,
    dwlayout_SetParagraphAlignment,
    dwlayout_SetWordWrapping,
    dwlayout_SetReadingDirection,
    dwlayout_SetFlowDirection,
    dwlayout_SetIncrementalTabStop,
    dwlayout_SetTrimming,
    dwlayout_SetLineSpacing,
    dwlayout_GetTextAlignment,
    dwlayout_GetParagraphAlignment,
    dwlayout_GetWordWrapping,
    dwlayout_GetReadingDirection,
    dwlayout_GetFlowDirection,
    dwlayout_GetIncrementalTabStop,
    dwlayout_GetTrimming,
    dwlayout_GetLineSpacing,
    dwlayout_GetFontCollection,
    dwlayout_GetFontFamilyNameLength,
    dwlayout_GetFontFamilyName,
    dwlayout_GetFontWeight,
    dwlayout_GetFontStyle,
    dwlayout_GetFontStretch,
    dwlayout_GetFontSize,
    dwlayout_GetLocaleNameLength,
    dwlayout_GetLocaleName,
    dwlayout_SetMaxWidth,
    dwlayout_SetMaxHeight,
    dwlayout_SetFontCollection,
    dwlayout_SetFontFamilyName,
    dwlayout_SetFontWeight,
    dwlayout_SetFontStyle,
    dwlayout_SetFontStretch,
    dwlayout_SetFontSize,
    dwlayout_SetUnderline,
    dwlayout_SetStrikethrough,
    dwlayout_SetDrawingEffect,
    dwlayout_SetInlineObject,
    dwlayout_SetTypography,
    dwlayout_SetLocaleName,
    dwlayout_GetMaxWidth,
    dwlayout_GetMaxHeight,
    dwlayout_IDWriteTextLayout_GetFontCollection,
    dwlayout_IDWriteTextLayout_GetFontFamilyNameLength,
    dwlayout_IDWriteTextLayout_GetFontFamilyName,
    dwlayout_IDWriteTextLayout_GetFontWeight,
    dwlayout_IDWriteTextLayout_GetFontStyle,
    dwlayout_IDWriteTextLayout_GetFontStretch,
    dwlayout_IDWriteTextLayout_GetFontSize,
    dwlayout_GetUnderline,
    dwlayout_GetStrikethrough,
    dwlayout_GetDrawingEffect,
    dwlayout_GetInlineObject,
    dwlayout_GetTypography,
    dwlayout_IDWriteTextLayout_GetLocaleNameLength,
    dwlayout_IDWriteTextLayout_GetLocaleName,
    dwlayout_Draw,
    dwlayout_GetLineMetrics,
    dwlayout_GetMetrics,
    dwlayout_GetOverhangMetrics,
    dwlayout_GetClusterMetrics,
    dwlayout_DetermineMinWidth,
    dwlayout_HitTestPoint,
    dwlayout_HitTestTextPosition,
    dwlayout_HitTestTextRange,
};

/* Calls ty_QueryInterface for IDWriteTypography. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwtypo_QueryInterface(IDWriteTypography *This, REFIID riid, void **ppvObject) {
  return ty_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls ty_AddRef for IDWriteTypography. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwtypo_AddRef(IDWriteTypography *This) {
  return ty_AddRef((IUnknown *)This);
}
/* Calls ty_Release for IDWriteTypography. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwtypo_Release(IDWriteTypography *This) {
  return ty_Release((IUnknown *)This);
}
/* Calls ty_AddFontFeature for IDWriteTypography. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwtypo_AddFontFeature(IDWriteTypography *This, DWRITE_FONT_FEATURE fontFeature) {
  return ty_AddFontFeature((IDWriteTypography *)This, fontFeature);
}
/* Calls ty_GetFontFeatureCount for IDWriteTypography. */
static D2D_METHOD UINT32 STDMETHODCALLTYPE dwtypo_GetFontFeatureCount(IDWriteTypography *This) {
  return ty_GetFontFeatureCount((IDWriteTypography *)This);
}
/* Calls ty_GetFontFeature for IDWriteTypography. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwtypo_GetFontFeature(IDWriteTypography *This, UINT32 fontFeatureIndex, DWRITE_FONT_FEATURE *fontFeature) {
  return ty_GetFontFeature((IDWriteTypography *)This, fontFeatureIndex, fontFeature);
}
static const IDWriteTypographyVtbl dwtypo_vtbl = {
    dwtypo_QueryInterface,
    dwtypo_AddRef,
    dwtypo_Release,
    dwtypo_AddFontFeature,
    dwtypo_GetFontFeatureCount,
    dwtypo_GetFontFeature,
};

/* Calls el_QueryInterface for IDWriteInlineObject. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwinline_QueryInterface(IDWriteInlineObject *This, REFIID riid, void **ppvObject) {
  return el_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls el_AddRef for IDWriteInlineObject. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwinline_AddRef(IDWriteInlineObject *This) {
  return el_AddRef((IUnknown *)This);
}
/* Calls el_Release for IDWriteInlineObject. */
static D2D_METHOD ULONG STDMETHODCALLTYPE dwinline_Release(IDWriteInlineObject *This) {
  return el_Release((IUnknown *)This);
}
/* Calls el_Draw for IDWriteInlineObject. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwinline_Draw(IDWriteInlineObject *This, void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY, BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect) {
  return el_Draw((IDWriteInlineObject *)This, clientDrawingContext, renderer, originX, originY, isSideways, isRightToLeft, clientDrawingEffect);
}
/* Calls el_GetMetrics for IDWriteInlineObject. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwinline_GetMetrics(IDWriteInlineObject *This, DWRITE_INLINE_OBJECT_METRICS *metrics) {
  return el_GetMetrics((IDWriteInlineObject *)This, metrics);
}
/* Calls el_GetOverhangMetrics for IDWriteInlineObject. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwinline_GetOverhangMetrics(IDWriteInlineObject *This, DWRITE_OVERHANG_METRICS *overhangs) {
  return el_GetOverhangMetrics((IDWriteInlineObject *)This, overhangs);
}
/* Calls el_GetBreakConditions for IDWriteInlineObject. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE dwinline_GetBreakConditions(IDWriteInlineObject *This, DWRITE_BREAK_CONDITION *breakConditionBefore, DWRITE_BREAK_CONDITION *breakConditionAfter) {
  return el_GetBreakConditions((IDWriteInlineObject *)This, breakConditionBefore, breakConditionAfter);
}
static const IDWriteInlineObjectVtbl dwinline_vtbl = {
    dwinline_QueryInterface,
    dwinline_AddRef,
    dwinline_Release,
    dwinline_Draw,
    dwinline_GetMetrics,
    dwinline_GetOverhangMetrics,
    dwinline_GetBreakConditions,
};
