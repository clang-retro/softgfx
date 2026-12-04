/* dwrite.h - DirectWrite 1.0, the text interface of Windows 7.
 *
 * softgfx implements DirectWrite in software (libsgfx-d2d.a): a font
 * collection of the TrueType fonts of the system, a TrueType font
 * engine and a text layout. The vtables have the order of the Windows
 * interfaces.
 *
 * Some methods of IDWriteTextLayout have the same names as methods of
 * IDWriteTextFormat. In C, the vtable entries of the IDWriteTextLayout
 * methods have the prefix "IDWriteTextLayout_", and the macro
 * IDWriteTextLayout_GetFontWeight (for example) calls the method of
 * IDWriteTextLayout.
 *
 * The interface part of this file comes from tools/gen-d2d1.py. Do not
 * change it by hand: change the script and run it again.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DWRITE_H
#define SGFX_DWRITE_H

#include "dcommon.h"

#ifndef interface
#define interface struct
#endif

#ifndef SGFX_WINDOWS
/* The Windows types that DirectWrite uses and sgfx_win.h does not
 * declare. */
#ifndef _FILETIME_
#define _FILETIME_
typedef struct _FILETIME {
  DWORD dwLowDateTime;
  DWORD dwHighDateTime;
} FILETIME;
#endif
#ifndef LF_FACESIZE
#define LF_FACESIZE 32
typedef struct tagLOGFONTW {
  LONG lfHeight;
  LONG lfWidth;
  LONG lfEscapement;
  LONG lfOrientation;
  LONG lfWeight;
  BYTE lfItalic;
  BYTE lfUnderline;
  BYTE lfStrikeOut;
  BYTE lfCharSet;
  BYTE lfOutPrecision;
  BYTE lfClipPrecision;
  BYTE lfQuality;
  BYTE lfPitchAndFamily;
  WCHAR lfFaceName[LF_FACESIZE];
} LOGFONTW;
#endif
#ifndef SGFX_HMONITOR_DEFINED
#define SGFX_HMONITOR_DEFINED
typedef void *HMONITOR;
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* The interfaces of Direct2D that DirectWrite uses. */
#ifndef __ID2D1SimplifiedGeometrySink_FWD_DEFINED__
#define __ID2D1SimplifiedGeometrySink_FWD_DEFINED__
typedef interface ID2D1SimplifiedGeometrySink ID2D1SimplifiedGeometrySink;
#endif
typedef ID2D1SimplifiedGeometrySink IDWriteGeometrySink;

/* Makes a four-character OpenType tag. */
#define DWRITE_MAKE_OPENTYPE_TAG(a, b, c, d)                                                                   \
  (((UINT32)(BYTE)(d) << 24) | ((UINT32)(BYTE)(c) << 16) | ((UINT32)(BYTE)(b) << 8) | (UINT32)(BYTE)(a))

/* The largest alpha value of a glyph texture. */
#define DWRITE_ALPHA_MAX 255

/* The error codes of DirectWrite. */
#ifndef DWRITE_E_FILEFORMAT
#define DWRITE_E_FILEFORMAT ((HRESULT)0x88985000L)
#define DWRITE_E_UNEXPECTED ((HRESULT)0x88985001L)
#define DWRITE_E_NOFONT ((HRESULT)0x88985002L)
#define DWRITE_E_FILENOTFOUND ((HRESULT)0x88985003L)
#define DWRITE_E_FILEACCESS ((HRESULT)0x88985004L)
#define DWRITE_E_FONTCOLLECTIONOBSOLETE ((HRESULT)0x88985005L)
#define DWRITE_E_ALREADYREGISTERED ((HRESULT)0x88985006L)
#define DWRITE_E_CACHEFORMAT ((HRESULT)0x88985007L)
#define DWRITE_E_CACHEVERSION ((HRESULT)0x88985008L)
#define DWRITE_E_UNSUPPORTEDOPERATION ((HRESULT)0x88985009L)
#endif

/* The format of a font file. */
typedef enum DWRITE_FONT_FILE_TYPE {
  DWRITE_FONT_FILE_TYPE_UNKNOWN = 0,
  DWRITE_FONT_FILE_TYPE_CFF = 1,
  DWRITE_FONT_FILE_TYPE_TRUETYPE = 2,
  DWRITE_FONT_FILE_TYPE_TRUETYPE_COLLECTION = 3,
  DWRITE_FONT_FILE_TYPE_TYPE1_PFM = 4,
  DWRITE_FONT_FILE_TYPE_TYPE1_PFB = 5,
  DWRITE_FONT_FILE_TYPE_VECTOR = 6,
  DWRITE_FONT_FILE_TYPE_BITMAP = 7
} DWRITE_FONT_FILE_TYPE;

/* The format of a font face. */
typedef enum DWRITE_FONT_FACE_TYPE {
  DWRITE_FONT_FACE_TYPE_CFF = 0,
  DWRITE_FONT_FACE_TYPE_TRUETYPE = 1,
  DWRITE_FONT_FACE_TYPE_TRUETYPE_COLLECTION = 2,
  DWRITE_FONT_FACE_TYPE_TYPE1 = 3,
  DWRITE_FONT_FACE_TYPE_VECTOR = 4,
  DWRITE_FONT_FACE_TYPE_BITMAP = 5,
  DWRITE_FONT_FACE_TYPE_UNKNOWN = 6,
  DWRITE_FONT_FACE_TYPE_RAW_CFF = 7
} DWRITE_FONT_FACE_TYPE;

/* The simulations of a font face (flags). */
typedef enum DWRITE_FONT_SIMULATIONS {
  DWRITE_FONT_SIMULATIONS_NONE = 0,
  DWRITE_FONT_SIMULATIONS_BOLD = 1,
  DWRITE_FONT_SIMULATIONS_OBLIQUE = 2
} DWRITE_FONT_SIMULATIONS;

/* The weight of a font. */
typedef enum DWRITE_FONT_WEIGHT {
  DWRITE_FONT_WEIGHT_THIN = 100,
  DWRITE_FONT_WEIGHT_EXTRA_LIGHT = 200,
  DWRITE_FONT_WEIGHT_ULTRA_LIGHT = 200,
  DWRITE_FONT_WEIGHT_LIGHT = 300,
  DWRITE_FONT_WEIGHT_SEMI_LIGHT = 350,
  DWRITE_FONT_WEIGHT_NORMAL = 400,
  DWRITE_FONT_WEIGHT_REGULAR = 400,
  DWRITE_FONT_WEIGHT_MEDIUM = 500,
  DWRITE_FONT_WEIGHT_DEMI_BOLD = 600,
  DWRITE_FONT_WEIGHT_SEMI_BOLD = 600,
  DWRITE_FONT_WEIGHT_BOLD = 700,
  DWRITE_FONT_WEIGHT_EXTRA_BOLD = 800,
  DWRITE_FONT_WEIGHT_ULTRA_BOLD = 800,
  DWRITE_FONT_WEIGHT_BLACK = 900,
  DWRITE_FONT_WEIGHT_HEAVY = 900,
  DWRITE_FONT_WEIGHT_EXTRA_BLACK = 950,
  DWRITE_FONT_WEIGHT_ULTRA_BLACK = 950
} DWRITE_FONT_WEIGHT;

/* The width of a font. */
typedef enum DWRITE_FONT_STRETCH {
  DWRITE_FONT_STRETCH_UNDEFINED = 0,
  DWRITE_FONT_STRETCH_ULTRA_CONDENSED = 1,
  DWRITE_FONT_STRETCH_EXTRA_CONDENSED = 2,
  DWRITE_FONT_STRETCH_CONDENSED = 3,
  DWRITE_FONT_STRETCH_SEMI_CONDENSED = 4,
  DWRITE_FONT_STRETCH_NORMAL = 5,
  DWRITE_FONT_STRETCH_MEDIUM = 5,
  DWRITE_FONT_STRETCH_SEMI_EXPANDED = 6,
  DWRITE_FONT_STRETCH_EXPANDED = 7,
  DWRITE_FONT_STRETCH_EXTRA_EXPANDED = 8,
  DWRITE_FONT_STRETCH_ULTRA_EXPANDED = 9
} DWRITE_FONT_STRETCH;

/* The slope of a font. */
typedef enum DWRITE_FONT_STYLE {
  DWRITE_FONT_STYLE_NORMAL = 0,
  DWRITE_FONT_STYLE_OBLIQUE = 1,
  DWRITE_FONT_STYLE_ITALIC = 2
} DWRITE_FONT_STYLE;

/* The informational strings of a font (the name table). */
typedef enum DWRITE_INFORMATIONAL_STRING_ID {
  DWRITE_INFORMATIONAL_STRING_NONE = 0,
  DWRITE_INFORMATIONAL_STRING_COPYRIGHT_NOTICE = 1,
  DWRITE_INFORMATIONAL_STRING_VERSION_STRINGS = 2,
  DWRITE_INFORMATIONAL_STRING_TRADEMARK = 3,
  DWRITE_INFORMATIONAL_STRING_MANUFACTURER = 4,
  DWRITE_INFORMATIONAL_STRING_DESIGNER = 5,
  DWRITE_INFORMATIONAL_STRING_DESIGNER_URL = 6,
  DWRITE_INFORMATIONAL_STRING_DESCRIPTION = 7,
  DWRITE_INFORMATIONAL_STRING_FONT_VENDOR_URL = 8,
  DWRITE_INFORMATIONAL_STRING_LICENSE_DESCRIPTION = 9,
  DWRITE_INFORMATIONAL_STRING_LICENSE_INFO_URL = 10,
  DWRITE_INFORMATIONAL_STRING_WIN32_FAMILY_NAMES = 11,
  DWRITE_INFORMATIONAL_STRING_WIN32_SUBFAMILY_NAMES = 12,
  DWRITE_INFORMATIONAL_STRING_PREFERRED_FAMILY_NAMES = 13,
  DWRITE_INFORMATIONAL_STRING_PREFERRED_SUBFAMILY_NAMES = 14,
  DWRITE_INFORMATIONAL_STRING_SAMPLE_TEXT = 15
} DWRITE_INFORMATIONAL_STRING_ID;

/* The sharing of a factory. */
typedef enum DWRITE_FACTORY_TYPE {
  DWRITE_FACTORY_TYPE_SHARED = 0,
  DWRITE_FACTORY_TYPE_ISOLATED = 1
} DWRITE_FACTORY_TYPE;

/* The order of the subpixels of the display. */
typedef enum DWRITE_PIXEL_GEOMETRY {
  DWRITE_PIXEL_GEOMETRY_FLAT = 0,
  DWRITE_PIXEL_GEOMETRY_RGB = 1,
  DWRITE_PIXEL_GEOMETRY_BGR = 2
} DWRITE_PIXEL_GEOMETRY;

/* How glyphs are drawn. */
typedef enum DWRITE_RENDERING_MODE {
  DWRITE_RENDERING_MODE_DEFAULT = 0,
  DWRITE_RENDERING_MODE_ALIASED = 1,
  DWRITE_RENDERING_MODE_GDI_CLASSIC = 2,
  DWRITE_RENDERING_MODE_GDI_NATURAL = 3,
  DWRITE_RENDERING_MODE_NATURAL = 4,
  DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC = 5,
  DWRITE_RENDERING_MODE_OUTLINE = 6,
  DWRITE_RENDERING_MODE_CLEARTYPE_GDI_CLASSIC = 2,
  DWRITE_RENDERING_MODE_CLEARTYPE_GDI_NATURAL = 3,
  DWRITE_RENDERING_MODE_CLEARTYPE_NATURAL = 4,
  DWRITE_RENDERING_MODE_CLEARTYPE_NATURAL_SYMMETRIC = 5
} DWRITE_RENDERING_MODE;

/* The direction of the characters in a line. */
typedef enum DWRITE_READING_DIRECTION {
  DWRITE_READING_DIRECTION_LEFT_TO_RIGHT = 0,
  DWRITE_READING_DIRECTION_RIGHT_TO_LEFT = 1
} DWRITE_READING_DIRECTION;

/* The direction of the lines. */
typedef enum DWRITE_FLOW_DIRECTION {
  DWRITE_FLOW_DIRECTION_TOP_TO_BOTTOM = 0
} DWRITE_FLOW_DIRECTION;

/* The horizontal alignment of the lines. */
typedef enum DWRITE_TEXT_ALIGNMENT {
  DWRITE_TEXT_ALIGNMENT_LEADING = 0,
  DWRITE_TEXT_ALIGNMENT_TRAILING = 1,
  DWRITE_TEXT_ALIGNMENT_CENTER = 2
} DWRITE_TEXT_ALIGNMENT;

/* The vertical alignment of the paragraph. */
typedef enum DWRITE_PARAGRAPH_ALIGNMENT {
  DWRITE_PARAGRAPH_ALIGNMENT_NEAR = 0,
  DWRITE_PARAGRAPH_ALIGNMENT_FAR = 1,
  DWRITE_PARAGRAPH_ALIGNMENT_CENTER = 2
} DWRITE_PARAGRAPH_ALIGNMENT;

/* The line breaks at the maximum width. */
typedef enum DWRITE_WORD_WRAPPING {
  DWRITE_WORD_WRAPPING_WRAP = 0,
  DWRITE_WORD_WRAPPING_NO_WRAP = 1
} DWRITE_WORD_WRAPPING;

/* How the height of a line is set. */
typedef enum DWRITE_LINE_SPACING_METHOD {
  DWRITE_LINE_SPACING_METHOD_DEFAULT = 0,
  DWRITE_LINE_SPACING_METHOD_UNIFORM = 1
} DWRITE_LINE_SPACING_METHOD;

/* The unit of the text that trimming removes. */
typedef enum DWRITE_TRIMMING_GRANULARITY {
  DWRITE_TRIMMING_GRANULARITY_NONE = 0,
  DWRITE_TRIMMING_GRANULARITY_CHARACTER = 1,
  DWRITE_TRIMMING_GRANULARITY_WORD = 2
} DWRITE_TRIMMING_GRANULARITY;

/* An OpenType feature tag. */
typedef enum DWRITE_FONT_FEATURE_TAG {
  DWRITE_FONT_FEATURE_TAG_ALTERNATIVE_FRACTIONS = 0x63726661,     /* afrc */
  DWRITE_FONT_FEATURE_TAG_PETITE_CAPITALS_FROM_CAPITALS = 0x63703263, /* c2pc */
  DWRITE_FONT_FEATURE_TAG_SMALL_CAPITALS_FROM_CAPITALS = 0x63733263, /* c2sc */
  DWRITE_FONT_FEATURE_TAG_CONTEXTUAL_ALTERNATES = 0x746c6163,     /* calt */
  DWRITE_FONT_FEATURE_TAG_CASE_SENSITIVE_FORMS = 0x65736163,      /* case */
  DWRITE_FONT_FEATURE_TAG_GLYPH_COMPOSITION_DECOMPOSITION = 0x706d6363, /* ccmp */
  DWRITE_FONT_FEATURE_TAG_CONTEXTUAL_LIGATURES = 0x67696c63,      /* clig */
  DWRITE_FONT_FEATURE_TAG_CAPITAL_SPACING = 0x70737063,           /* cpsp */
  DWRITE_FONT_FEATURE_TAG_CONTEXTUAL_SWASH = 0x68777363,          /* cswh */
  DWRITE_FONT_FEATURE_TAG_CURSIVE_POSITIONING = 0x73727563,       /* curs */
  DWRITE_FONT_FEATURE_TAG_DEFAULT = 0x746c6664,                   /* dflt */
  DWRITE_FONT_FEATURE_TAG_DISCRETIONARY_LIGATURES = 0x67696c64,   /* dlig */
  DWRITE_FONT_FEATURE_TAG_EXPERT_FORMS = 0x74707865,              /* expt */
  DWRITE_FONT_FEATURE_TAG_FRACTIONS = 0x63617266,                 /* frac */
  DWRITE_FONT_FEATURE_TAG_FULL_WIDTH = 0x64697766,                /* fwid */
  DWRITE_FONT_FEATURE_TAG_HALF_FORMS = 0x666c6168,                /* half */
  DWRITE_FONT_FEATURE_TAG_HALANT_FORMS = 0x6e6c6168,              /* haln */
  DWRITE_FONT_FEATURE_TAG_ALTERNATE_HALF_WIDTH = 0x746c6168,      /* halt */
  DWRITE_FONT_FEATURE_TAG_HISTORICAL_FORMS = 0x74736968,          /* hist */
  DWRITE_FONT_FEATURE_TAG_HORIZONTAL_KANA_ALTERNATES = 0x616e6b68, /* hkna */
  DWRITE_FONT_FEATURE_TAG_HISTORICAL_LIGATURES = 0x67696c68,      /* hlig */
  DWRITE_FONT_FEATURE_TAG_HALF_WIDTH = 0x64697768,                /* hwid */
  DWRITE_FONT_FEATURE_TAG_HOJO_KANJI_FORMS = 0x6f6a6f68,          /* hojo */
  DWRITE_FONT_FEATURE_TAG_JIS04_FORMS = 0x3430706a,               /* jp04 */
  DWRITE_FONT_FEATURE_TAG_JIS78_FORMS = 0x3837706a,               /* jp78 */
  DWRITE_FONT_FEATURE_TAG_JIS83_FORMS = 0x3338706a,               /* jp83 */
  DWRITE_FONT_FEATURE_TAG_JIS90_FORMS = 0x3039706a,               /* jp90 */
  DWRITE_FONT_FEATURE_TAG_KERNING = 0x6e72656b,                   /* kern */
  DWRITE_FONT_FEATURE_TAG_STANDARD_LIGATURES = 0x6167696c,        /* liga */
  DWRITE_FONT_FEATURE_TAG_LINING_FIGURES = 0x6d756e6c,            /* lnum */
  DWRITE_FONT_FEATURE_TAG_LOCALIZED_FORMS = 0x6c636f6c,           /* locl */
  DWRITE_FONT_FEATURE_TAG_MARK_POSITIONING = 0x6b72616d,          /* mark */
  DWRITE_FONT_FEATURE_TAG_MATHEMATICAL_GREEK = 0x6b72676d,        /* mgrk */
  DWRITE_FONT_FEATURE_TAG_MARK_TO_MARK_POSITIONING = 0x6b6d6b6d,  /* mkmk */
  DWRITE_FONT_FEATURE_TAG_ALTERNATE_ANNOTATION_FORMS = 0x746c616e, /* nalt */
  DWRITE_FONT_FEATURE_TAG_NLC_KANJI_FORMS = 0x6b636c6e,           /* nlck */
  DWRITE_FONT_FEATURE_TAG_OLD_STYLE_FIGURES = 0x6d756e6f,         /* onum */
  DWRITE_FONT_FEATURE_TAG_ORDINALS = 0x6e64726f,                  /* ordn */
  DWRITE_FONT_FEATURE_TAG_PROPORTIONAL_ALTERNATE_WIDTH = 0x746c6170, /* palt */
  DWRITE_FONT_FEATURE_TAG_PETITE_CAPITALS = 0x70616370,           /* pcap */
  DWRITE_FONT_FEATURE_TAG_PROPORTIONAL_FIGURES = 0x6d756e70,      /* pnum */
  DWRITE_FONT_FEATURE_TAG_PROPORTIONAL_WIDTHS = 0x64697770,       /* pwid */
  DWRITE_FONT_FEATURE_TAG_QUARTER_WIDTHS = 0x64697771,            /* qwid */
  DWRITE_FONT_FEATURE_TAG_REQUIRED_LIGATURES = 0x67696c72,        /* rlig */
  DWRITE_FONT_FEATURE_TAG_RUBY_NOTATION_FORMS = 0x79627572,       /* ruby */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_ALTERNATES = 0x746c6173,      /* salt */
  DWRITE_FONT_FEATURE_TAG_SCIENTIFIC_INFERIORS = 0x666e6973,      /* sinf */
  DWRITE_FONT_FEATURE_TAG_SMALL_CAPITALS = 0x70636d73,            /* smcp */
  DWRITE_FONT_FEATURE_TAG_SIMPLIFIED_FORMS = 0x6c706d73,          /* smpl */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_1 = 0x31307373,           /* ss01 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_2 = 0x32307373,           /* ss02 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_3 = 0x33307373,           /* ss03 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_4 = 0x34307373,           /* ss04 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_5 = 0x35307373,           /* ss05 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_6 = 0x36307373,           /* ss06 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_7 = 0x37307373,           /* ss07 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_8 = 0x38307373,           /* ss08 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_9 = 0x39307373,           /* ss09 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_10 = 0x30317373,          /* ss10 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_11 = 0x31317373,          /* ss11 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_12 = 0x32317373,          /* ss12 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_13 = 0x33317373,          /* ss13 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_14 = 0x34317373,          /* ss14 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_15 = 0x35317373,          /* ss15 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_16 = 0x36317373,          /* ss16 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_17 = 0x37317373,          /* ss17 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_18 = 0x38317373,          /* ss18 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_19 = 0x39317373,          /* ss19 */
  DWRITE_FONT_FEATURE_TAG_STYLISTIC_SET_20 = 0x30327373,          /* ss20 */
  DWRITE_FONT_FEATURE_TAG_SUBSCRIPT = 0x73627573,                 /* subs */
  DWRITE_FONT_FEATURE_TAG_SUPERSCRIPT = 0x73707573,               /* sups */
  DWRITE_FONT_FEATURE_TAG_SWASH = 0x68737773,                     /* swsh */
  DWRITE_FONT_FEATURE_TAG_TITLING = 0x6c746974,                   /* titl */
  DWRITE_FONT_FEATURE_TAG_TRADITIONAL_NAME_FORMS = 0x6d616e74,    /* tnam */
  DWRITE_FONT_FEATURE_TAG_TABULAR_FIGURES = 0x6d756e74,           /* tnum */
  DWRITE_FONT_FEATURE_TAG_TRADITIONAL_FORMS = 0x64617274,         /* trad */
  DWRITE_FONT_FEATURE_TAG_THIRD_WIDTHS = 0x64697774,              /* twid */
  DWRITE_FONT_FEATURE_TAG_UNICASE = 0x63696e75,                   /* unic */
  DWRITE_FONT_FEATURE_TAG_SLASHED_ZERO = 0x6f72657a               /* zero */
} DWRITE_FONT_FEATURE_TAG;

/* The shapes of a script. */
typedef enum DWRITE_SCRIPT_SHAPES {
  DWRITE_SCRIPT_SHAPES_DEFAULT = 0,
  DWRITE_SCRIPT_SHAPES_NO_VISUAL = 1
} DWRITE_SCRIPT_SHAPES;

/* A line break condition. */
typedef enum DWRITE_BREAK_CONDITION {
  DWRITE_BREAK_CONDITION_NEUTRAL = 0,
  DWRITE_BREAK_CONDITION_CAN_BREAK = 1,
  DWRITE_BREAK_CONDITION_MAY_NOT_BREAK = 2,
  DWRITE_BREAK_CONDITION_MUST_BREAK = 3
} DWRITE_BREAK_CONDITION;

/* How digits change for a locale. */
typedef enum DWRITE_NUMBER_SUBSTITUTION_METHOD {
  DWRITE_NUMBER_SUBSTITUTION_METHOD_FROM_CULTURE = 0,
  DWRITE_NUMBER_SUBSTITUTION_METHOD_CONTEXTUAL = 1,
  DWRITE_NUMBER_SUBSTITUTION_METHOD_NONE = 2,
  DWRITE_NUMBER_SUBSTITUTION_METHOD_NATIONAL = 3,
  DWRITE_NUMBER_SUBSTITUTION_METHOD_TRADITIONAL = 4
} DWRITE_NUMBER_SUBSTITUTION_METHOD;

/* The type of a glyph texture. */
typedef enum DWRITE_TEXTURE_TYPE {
  DWRITE_TEXTURE_ALIASED_1x1 = 0,
  DWRITE_TEXTURE_CLEARTYPE_3x1 = 1
} DWRITE_TEXTURE_TYPE;

/* The metrics of a font, in design units. */
typedef struct DWRITE_FONT_METRICS {
  UINT16 designUnitsPerEm;
  UINT16 ascent;
  UINT16 descent;
  INT16 lineGap;
  UINT16 capHeight;
  UINT16 xHeight;
  INT16 underlinePosition;
  UINT16 underlineThickness;
  INT16 strikethroughPosition;
  UINT16 strikethroughThickness;
} DWRITE_FONT_METRICS;

/* The metrics of a glyph, in design units. */
typedef struct DWRITE_GLYPH_METRICS {
  INT32 leftSideBearing;
  UINT32 advanceWidth;
  INT32 rightSideBearing;
  INT32 topSideBearing;
  UINT32 advanceHeight;
  INT32 bottomSideBearing;
  INT32 verticalOriginY;
} DWRITE_GLYPH_METRICS;

/* The offset of a glyph from its usual position. */
typedef struct DWRITE_GLYPH_OFFSET {
  FLOAT advanceOffset;
  FLOAT ascenderOffset;
} DWRITE_GLYPH_OFFSET;

/* A 2D transform. */
typedef struct DWRITE_MATRIX {
  FLOAT m11;
  FLOAT m12;
  FLOAT m21;
  FLOAT m22;
  FLOAT dx;
  FLOAT dy;
} DWRITE_MATRIX;

/* A range of characters. */
typedef struct DWRITE_TEXT_RANGE {
  UINT32 startPosition;
  UINT32 length;
} DWRITE_TEXT_RANGE;

/* An OpenType feature and its parameter. */
typedef struct DWRITE_FONT_FEATURE {
  DWRITE_FONT_FEATURE_TAG nameTag;
  UINT32 parameter;
} DWRITE_FONT_FEATURE;

/* A list of OpenType features. */
typedef struct DWRITE_TYPOGRAPHIC_FEATURES {
  DWRITE_FONT_FEATURE *features;
  UINT32 featureCount;
} DWRITE_TYPOGRAPHIC_FEATURES;

/* The trimming of text that does not fit. */
typedef struct DWRITE_TRIMMING {
  DWRITE_TRIMMING_GRANULARITY granularity;
  UINT32 delimiter;
  UINT32 delimiterCount;
} DWRITE_TRIMMING;

/* Glyphs of one font face with one size. */
#ifndef SGFX_DWRITE_GLYPH_RUN_FWD
#define SGFX_DWRITE_GLYPH_RUN_FWD
typedef struct DWRITE_GLYPH_RUN DWRITE_GLYPH_RUN;
#endif
#ifndef __IDWriteFontFace_FWD_DEFINED__
#define __IDWriteFontFace_FWD_DEFINED__
typedef interface IDWriteFontFace IDWriteFontFace;
#endif
struct DWRITE_GLYPH_RUN {
  IDWriteFontFace *fontFace;
  FLOAT fontEmSize;
  UINT32 glyphCount;
  const UINT16 *glyphIndices;
  const FLOAT *glyphAdvances;
  const DWRITE_GLYPH_OFFSET *glyphOffsets;
  BOOL isSideways;
  UINT32 bidiLevel;
};

/* The characters of a glyph run. */
typedef struct DWRITE_GLYPH_RUN_DESCRIPTION {
  const WCHAR *localeName;
  const WCHAR *string;
  UINT32 stringLength;
  const UINT16 *clusterMap;
  UINT32 textPosition;
} DWRITE_GLYPH_RUN_DESCRIPTION;

/* An underline. */
typedef struct DWRITE_UNDERLINE {
  FLOAT width;
  FLOAT thickness;
  FLOAT offset;
  FLOAT runHeight;
  DWRITE_READING_DIRECTION readingDirection;
  DWRITE_FLOW_DIRECTION flowDirection;
  const WCHAR *localeName;
  DWRITE_MEASURING_MODE measuringMode;
} DWRITE_UNDERLINE;

/* A strikethrough. */
typedef struct DWRITE_STRIKETHROUGH {
  FLOAT width;
  FLOAT thickness;
  FLOAT offset;
  DWRITE_READING_DIRECTION readingDirection;
  DWRITE_FLOW_DIRECTION flowDirection;
  const WCHAR *localeName;
  DWRITE_MEASURING_MODE measuringMode;
} DWRITE_STRIKETHROUGH;

/* The metrics of a line. */
typedef struct DWRITE_LINE_METRICS {
  UINT32 length;
  UINT32 trailingWhitespaceLength;
  UINT32 newlineLength;
  FLOAT height;
  FLOAT baseline;
  BOOL isTrimmed;
} DWRITE_LINE_METRICS;

/* The metrics of a cluster (one or more characters). */
typedef struct DWRITE_CLUSTER_METRICS {
  FLOAT width;
  UINT16 length;
  UINT16 canWrapLineAfter : 1;
  UINT16 isWhitespace : 1;
  UINT16 isNewline : 1;
  UINT16 isSoftHyphen : 1;
  UINT16 isRightToLeft : 1;
  UINT16 padding : 11;
} DWRITE_CLUSTER_METRICS;

/* The metrics of a text layout. */
typedef struct DWRITE_TEXT_METRICS {
  FLOAT left;
  FLOAT top;
  FLOAT width;
  FLOAT widthIncludingTrailingWhitespace;
  FLOAT height;
  FLOAT layoutWidth;
  FLOAT layoutHeight;
  UINT32 maxBidiReorderingDepth;
  UINT32 lineCount;
} DWRITE_TEXT_METRICS;

/* The metrics of an inline object. */
typedef struct DWRITE_INLINE_OBJECT_METRICS {
  FLOAT width;
  FLOAT height;
  FLOAT baseline;
  BOOL supportsSideways;
} DWRITE_INLINE_OBJECT_METRICS;

/* How far the ink goes out of the layout box. */
typedef struct DWRITE_OVERHANG_METRICS {
  FLOAT left;
  FLOAT top;
  FLOAT right;
  FLOAT bottom;
} DWRITE_OVERHANG_METRICS;

/* The box of a hit-test result. */
typedef struct DWRITE_HIT_TEST_METRICS {
  UINT32 textPosition;
  UINT32 length;
  FLOAT left;
  FLOAT top;
  FLOAT width;
  FLOAT height;
  UINT32 bidiLevel;
  BOOL isText;
  BOOL isTrimmed;
} DWRITE_HIT_TEST_METRICS;

/* The script of a range of characters. */
typedef struct DWRITE_SCRIPT_ANALYSIS {
  UINT16 script;
  DWRITE_SCRIPT_SHAPES shapes;
} DWRITE_SCRIPT_ANALYSIS;

/* The break conditions of a character. */
typedef struct DWRITE_LINE_BREAKPOINT {
  UINT8 breakConditionBefore : 2;
  UINT8 breakConditionAfter : 2;
  UINT8 isWhitespace : 1;
  UINT8 isSoftHyphen : 1;
  UINT8 padding : 2;
} DWRITE_LINE_BREAKPOINT;

/* The shaping properties of a character. */
typedef struct DWRITE_SHAPING_TEXT_PROPERTIES {
  UINT16 isShapedAlone : 1;
  UINT16 reserved : 15;
} DWRITE_SHAPING_TEXT_PROPERTIES;

/* The shaping properties of a glyph. */
typedef struct DWRITE_SHAPING_GLYPH_PROPERTIES {
  UINT16 justification : 4;
  UINT16 isClusterStart : 1;
  UINT16 isDiacritic : 1;
  UINT16 isZeroWidthSpace : 1;
  UINT16 reserved : 9;
} DWRITE_SHAPING_GLYPH_PROPERTIES;

#ifdef __cplusplus
}
#endif

/* BEGIN GENERATED INTERFACES */
/* Forward declarations of the interfaces. */
#ifndef __IDWriteFontFileStream_FWD_DEFINED__
#define __IDWriteFontFileStream_FWD_DEFINED__
typedef interface IDWriteFontFileStream IDWriteFontFileStream;
#endif
#ifndef __IDWriteFontFileLoader_FWD_DEFINED__
#define __IDWriteFontFileLoader_FWD_DEFINED__
typedef interface IDWriteFontFileLoader IDWriteFontFileLoader;
#endif
#ifndef __IDWriteLocalFontFileLoader_FWD_DEFINED__
#define __IDWriteLocalFontFileLoader_FWD_DEFINED__
typedef interface IDWriteLocalFontFileLoader IDWriteLocalFontFileLoader;
#endif
#ifndef __IDWriteFontFile_FWD_DEFINED__
#define __IDWriteFontFile_FWD_DEFINED__
typedef interface IDWriteFontFile IDWriteFontFile;
#endif
#ifndef __IDWriteFontFileEnumerator_FWD_DEFINED__
#define __IDWriteFontFileEnumerator_FWD_DEFINED__
typedef interface IDWriteFontFileEnumerator IDWriteFontFileEnumerator;
#endif
#ifndef __IDWriteFontCollectionLoader_FWD_DEFINED__
#define __IDWriteFontCollectionLoader_FWD_DEFINED__
typedef interface IDWriteFontCollectionLoader IDWriteFontCollectionLoader;
#endif
#ifndef __IDWriteLocalizedStrings_FWD_DEFINED__
#define __IDWriteLocalizedStrings_FWD_DEFINED__
typedef interface IDWriteLocalizedStrings IDWriteLocalizedStrings;
#endif
#ifndef __IDWriteRenderingParams_FWD_DEFINED__
#define __IDWriteRenderingParams_FWD_DEFINED__
typedef interface IDWriteRenderingParams IDWriteRenderingParams;
#endif
#ifndef __IDWriteFontFace_FWD_DEFINED__
#define __IDWriteFontFace_FWD_DEFINED__
typedef interface IDWriteFontFace IDWriteFontFace;
#endif
#ifndef __IDWriteFont_FWD_DEFINED__
#define __IDWriteFont_FWD_DEFINED__
typedef interface IDWriteFont IDWriteFont;
#endif
#ifndef __IDWriteFontList_FWD_DEFINED__
#define __IDWriteFontList_FWD_DEFINED__
typedef interface IDWriteFontList IDWriteFontList;
#endif
#ifndef __IDWriteFontFamily_FWD_DEFINED__
#define __IDWriteFontFamily_FWD_DEFINED__
typedef interface IDWriteFontFamily IDWriteFontFamily;
#endif
#ifndef __IDWriteFontCollection_FWD_DEFINED__
#define __IDWriteFontCollection_FWD_DEFINED__
typedef interface IDWriteFontCollection IDWriteFontCollection;
#endif
#ifndef __IDWritePixelSnapping_FWD_DEFINED__
#define __IDWritePixelSnapping_FWD_DEFINED__
typedef interface IDWritePixelSnapping IDWritePixelSnapping;
#endif
#ifndef __IDWriteTextRenderer_FWD_DEFINED__
#define __IDWriteTextRenderer_FWD_DEFINED__
typedef interface IDWriteTextRenderer IDWriteTextRenderer;
#endif
#ifndef __IDWriteInlineObject_FWD_DEFINED__
#define __IDWriteInlineObject_FWD_DEFINED__
typedef interface IDWriteInlineObject IDWriteInlineObject;
#endif
#ifndef __IDWriteTextFormat_FWD_DEFINED__
#define __IDWriteTextFormat_FWD_DEFINED__
typedef interface IDWriteTextFormat IDWriteTextFormat;
#endif
#ifndef __IDWriteTypography_FWD_DEFINED__
#define __IDWriteTypography_FWD_DEFINED__
typedef interface IDWriteTypography IDWriteTypography;
#endif
#ifndef __IDWriteBitmapRenderTarget_FWD_DEFINED__
#define __IDWriteBitmapRenderTarget_FWD_DEFINED__
typedef interface IDWriteBitmapRenderTarget IDWriteBitmapRenderTarget;
#endif
#ifndef __IDWriteGdiInterop_FWD_DEFINED__
#define __IDWriteGdiInterop_FWD_DEFINED__
typedef interface IDWriteGdiInterop IDWriteGdiInterop;
#endif
#ifndef __IDWriteTextLayout_FWD_DEFINED__
#define __IDWriteTextLayout_FWD_DEFINED__
typedef interface IDWriteTextLayout IDWriteTextLayout;
#endif
#ifndef __IDWriteNumberSubstitution_FWD_DEFINED__
#define __IDWriteNumberSubstitution_FWD_DEFINED__
typedef interface IDWriteNumberSubstitution IDWriteNumberSubstitution;
#endif
#ifndef __IDWriteTextAnalysisSource_FWD_DEFINED__
#define __IDWriteTextAnalysisSource_FWD_DEFINED__
typedef interface IDWriteTextAnalysisSource IDWriteTextAnalysisSource;
#endif
#ifndef __IDWriteTextAnalysisSink_FWD_DEFINED__
#define __IDWriteTextAnalysisSink_FWD_DEFINED__
typedef interface IDWriteTextAnalysisSink IDWriteTextAnalysisSink;
#endif
#ifndef __IDWriteTextAnalyzer_FWD_DEFINED__
#define __IDWriteTextAnalyzer_FWD_DEFINED__
typedef interface IDWriteTextAnalyzer IDWriteTextAnalyzer;
#endif
#ifndef __IDWriteGlyphRunAnalysis_FWD_DEFINED__
#define __IDWriteGlyphRunAnalysis_FWD_DEFINED__
typedef interface IDWriteGlyphRunAnalysis IDWriteGlyphRunAnalysis;
#endif
#ifndef __IDWriteFactory_FWD_DEFINED__
#define __IDWriteFactory_FWD_DEFINED__
typedef interface IDWriteFactory IDWriteFactory;
#endif

#ifdef __cplusplus
extern "C" {
#endif
DEFINE_GUID(IID_IDWriteFontFileStream, 0x6d4865fe, 0x0ab8, 0x4d91, 0x8f, 0x62, 0x5d, 0xd6, 0xbe, 0x34, 0xa3, 0xe0);
DEFINE_GUID(IID_IDWriteFontFileLoader, 0x727cad4e, 0xd6af, 0x4c9e, 0x8a, 0x08, 0xd6, 0x95, 0xb1, 0x1c, 0xaa, 0x49);
DEFINE_GUID(IID_IDWriteLocalFontFileLoader, 0xb2d9f3ec, 0xc9fe, 0x4a11, 0xa2, 0xec, 0xd8, 0x62, 0x08, 0xf7, 0xc0, 0xa2);
DEFINE_GUID(IID_IDWriteFontFile, 0x739d886a, 0xcef5, 0x47dc, 0x87, 0x69, 0x1a, 0x8b, 0x41, 0xbe, 0xbb, 0xb0);
DEFINE_GUID(IID_IDWriteFontFileEnumerator, 0x72755049, 0x5ff7, 0x435d, 0x83, 0x48, 0x4b, 0xe9, 0x7c, 0xfa, 0x6c, 0x7c);
DEFINE_GUID(IID_IDWriteFontCollectionLoader, 0xcca920e4, 0x52f0, 0x492b, 0xbf, 0xa8, 0x29, 0xc7, 0x2e, 0xe0, 0xa4, 0x68);
DEFINE_GUID(IID_IDWriteLocalizedStrings, 0x08256209, 0x099a, 0x4b34, 0xb8, 0x6d, 0xc2, 0x2b, 0x11, 0x0e, 0x77, 0x71);
DEFINE_GUID(IID_IDWriteRenderingParams, 0x2f0da53a, 0x2add, 0x47cd, 0x82, 0xee, 0xd9, 0xec, 0x34, 0x68, 0x8e, 0x75);
DEFINE_GUID(IID_IDWriteFontFace, 0x5f49804d, 0x7024, 0x4d43, 0xbf, 0xa9, 0xd2, 0x59, 0x84, 0xf5, 0x38, 0x49);
DEFINE_GUID(IID_IDWriteFont, 0xacd16696, 0x8c14, 0x4f5d, 0x87, 0x7e, 0xfe, 0x3f, 0xc1, 0xd3, 0x27, 0x37);
DEFINE_GUID(IID_IDWriteFontList, 0x1a0d8438, 0x1d97, 0x4ec1, 0xae, 0xf9, 0xa2, 0xfb, 0x86, 0xed, 0x6a, 0xcb);
DEFINE_GUID(IID_IDWriteFontFamily, 0xda20d8ef, 0x812a, 0x4c43, 0x98, 0x02, 0x62, 0xec, 0x4a, 0xbd, 0x7a, 0xdd);
DEFINE_GUID(IID_IDWriteFontCollection, 0xa84cee02, 0x3eea, 0x4eee, 0xa8, 0x27, 0x87, 0xc1, 0xa0, 0x2a, 0x0f, 0xcc);
DEFINE_GUID(IID_IDWritePixelSnapping, 0xeaf3a2da, 0xecf4, 0x4d24, 0xb6, 0x44, 0xb3, 0x4f, 0x68, 0x42, 0x02, 0x4b);
DEFINE_GUID(IID_IDWriteTextRenderer, 0xef8a8135, 0x5cc6, 0x45fe, 0x88, 0x25, 0xc5, 0xa0, 0x72, 0x4e, 0xb8, 0x19);
DEFINE_GUID(IID_IDWriteInlineObject, 0x8339fde3, 0x106f, 0x47ab, 0x83, 0x73, 0x1c, 0x62, 0x95, 0xeb, 0x10, 0xb3);
DEFINE_GUID(IID_IDWriteTextFormat, 0x9c906818, 0x31d7, 0x4fd3, 0xa1, 0x51, 0x7c, 0x5e, 0x22, 0x5d, 0xb5, 0x5a);
DEFINE_GUID(IID_IDWriteTypography, 0x55f1112b, 0x1dc2, 0x4b3c, 0x95, 0x41, 0xf4, 0x68, 0x94, 0xed, 0x85, 0xb6);
DEFINE_GUID(IID_IDWriteBitmapRenderTarget, 0x5e5a32a3, 0x8dff, 0x4773, 0x9f, 0xf6, 0x06, 0x96, 0xea, 0xb7, 0x72, 0x67);
DEFINE_GUID(IID_IDWriteGdiInterop, 0x1edd9491, 0x9853, 0x4299, 0x89, 0x8f, 0x64, 0x32, 0x98, 0x3b, 0x6f, 0x3a);
DEFINE_GUID(IID_IDWriteTextLayout, 0x53737037, 0x6d14, 0x410b, 0x9b, 0xfe, 0x0b, 0x18, 0x2b, 0xb7, 0x09, 0x61);
DEFINE_GUID(IID_IDWriteNumberSubstitution, 0x14885cc9, 0xbab0, 0x4f90, 0xb6, 0xed, 0x5c, 0x36, 0x6a, 0x2c, 0xd0, 0x3d);
DEFINE_GUID(IID_IDWriteTextAnalysisSource, 0x688e1a58, 0x5094, 0x47c8, 0xad, 0xc8, 0xfb, 0xce, 0xa6, 0x0a, 0xe9, 0x2b);
DEFINE_GUID(IID_IDWriteTextAnalysisSink, 0x5810cd44, 0x0ca0, 0x4701, 0xb3, 0xfa, 0xbe, 0xc5, 0x18, 0x2a, 0xe4, 0xf6);
DEFINE_GUID(IID_IDWriteTextAnalyzer, 0xb7e6163e, 0x7f46, 0x43b4, 0x84, 0xb3, 0xe4, 0xe6, 0x24, 0x9c, 0x36, 0x5d);
DEFINE_GUID(IID_IDWriteGlyphRunAnalysis, 0x7d97dbf7, 0xe085, 0x42d4, 0x81, 0xe3, 0x6a, 0x88, 0x3b, 0xde, 0xd1, 0x18);
DEFINE_GUID(IID_IDWriteFactory, 0xb859ee5a, 0xd838, 0x4b5b, 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48);
#ifdef __cplusplus
}
#endif

/* IDWriteFontFileStream */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontFileStream : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE ReadFileFragment(const void **fragmentStart, UINT64 fileOffset, UINT64 fragmentSize, void **fragmentContext) = 0;
  virtual void STDMETHODCALLTYPE ReleaseFileFragment(void *fragmentContext) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFileSize(UINT64 *fileSize) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLastWriteTime(UINT64 *lastWriteTime) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontFileStream, 0x6d4865fe, 0x0ab8, 0x4d91, 0x8f, 0x62, 0x5d, 0xd6, 0xbe, 0x34, 0xa3, 0xe0)
#endif
#else
typedef struct IDWriteFontFileStreamVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontFileStream *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontFileStream *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontFileStream *This);
  /* IDWriteFontFileStream */
  HRESULT (STDMETHODCALLTYPE *ReadFileFragment)(IDWriteFontFileStream *This, const void **fragmentStart, UINT64 fileOffset, UINT64 fragmentSize, void **fragmentContext);
  void (STDMETHODCALLTYPE *ReleaseFileFragment)(IDWriteFontFileStream *This, void *fragmentContext);
  HRESULT (STDMETHODCALLTYPE *GetFileSize)(IDWriteFontFileStream *This, UINT64 *fileSize);
  HRESULT (STDMETHODCALLTYPE *GetLastWriteTime)(IDWriteFontFileStream *This, UINT64 *lastWriteTime);
} IDWriteFontFileStreamVtbl;
interface IDWriteFontFileStream {
  const IDWriteFontFileStreamVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontFileStream_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontFileStream_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontFileStream_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontFileStream_ReadFileFragment(This, fragmentStart, fileOffset, fragmentSize, fragmentContext) (This)->lpVtbl->ReadFileFragment(This, fragmentStart, fileOffset, fragmentSize, fragmentContext)
#define IDWriteFontFileStream_ReleaseFileFragment(This, fragmentContext) (This)->lpVtbl->ReleaseFileFragment(This, fragmentContext)
#define IDWriteFontFileStream_GetFileSize(This, fileSize) (This)->lpVtbl->GetFileSize(This, fileSize)
#define IDWriteFontFileStream_GetLastWriteTime(This, lastWriteTime) (This)->lpVtbl->GetLastWriteTime(This, lastWriteTime)
#endif
#endif

/* IDWriteFontFileLoader */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontFileLoader : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE CreateStreamFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileStream **fontFileStream) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontFileLoader, 0x727cad4e, 0xd6af, 0x4c9e, 0x8a, 0x08, 0xd6, 0x95, 0xb1, 0x1c, 0xaa, 0x49)
#endif
#else
typedef struct IDWriteFontFileLoaderVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontFileLoader *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontFileLoader *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontFileLoader *This);
  /* IDWriteFontFileLoader */
  HRESULT (STDMETHODCALLTYPE *CreateStreamFromKey)(IDWriteFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileStream **fontFileStream);
} IDWriteFontFileLoaderVtbl;
interface IDWriteFontFileLoader {
  const IDWriteFontFileLoaderVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontFileLoader_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontFileLoader_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontFileLoader_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontFileLoader_CreateStreamFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileStream) (This)->lpVtbl->CreateStreamFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileStream)
#endif
#endif

/* IDWriteLocalFontFileLoader */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteLocalFontFileLoader : public IDWriteFontFileLoader {
  virtual HRESULT STDMETHODCALLTYPE GetFilePathLengthFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, UINT32 *filePathLength) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFilePathFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, WCHAR *filePath, UINT32 filePathSize) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLastWriteTimeFromKey(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, FILETIME *lastWriteTime) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteLocalFontFileLoader, 0xb2d9f3ec, 0xc9fe, 0x4a11, 0xa2, 0xec, 0xd8, 0x62, 0x08, 0xf7, 0xc0, 0xa2)
#endif
#else
typedef struct IDWriteLocalFontFileLoaderVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteLocalFontFileLoader *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteLocalFontFileLoader *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteLocalFontFileLoader *This);
  /* IDWriteFontFileLoader */
  HRESULT (STDMETHODCALLTYPE *CreateStreamFromKey)(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileStream **fontFileStream);
  /* IDWriteLocalFontFileLoader */
  HRESULT (STDMETHODCALLTYPE *GetFilePathLengthFromKey)(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, UINT32 *filePathLength);
  HRESULT (STDMETHODCALLTYPE *GetFilePathFromKey)(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, WCHAR *filePath, UINT32 filePathSize);
  HRESULT (STDMETHODCALLTYPE *GetLastWriteTimeFromKey)(IDWriteLocalFontFileLoader *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, FILETIME *lastWriteTime);
} IDWriteLocalFontFileLoaderVtbl;
interface IDWriteLocalFontFileLoader {
  const IDWriteLocalFontFileLoaderVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteLocalFontFileLoader_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteLocalFontFileLoader_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteLocalFontFileLoader_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteLocalFontFileLoader_CreateStreamFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileStream) (This)->lpVtbl->CreateStreamFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileStream)
#define IDWriteLocalFontFileLoader_GetFilePathLengthFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, filePathLength) (This)->lpVtbl->GetFilePathLengthFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, filePathLength)
#define IDWriteLocalFontFileLoader_GetFilePathFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, filePath, filePathSize) (This)->lpVtbl->GetFilePathFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, filePath, filePathSize)
#define IDWriteLocalFontFileLoader_GetLastWriteTimeFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, lastWriteTime) (This)->lpVtbl->GetLastWriteTimeFromKey(This, fontFileReferenceKey, fontFileReferenceKeySize, lastWriteTime)
#endif
#endif

/* IDWriteFontFile */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontFile : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetReferenceKey(const void **fontFileReferenceKey, UINT32 *fontFileReferenceKeySize) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLoader(IDWriteFontFileLoader **fontFileLoader) = 0;
  virtual HRESULT STDMETHODCALLTYPE Analyze(BOOL *isSupportedFontType, DWRITE_FONT_FILE_TYPE *fontFileType, DWRITE_FONT_FACE_TYPE *fontFaceType, UINT32 *numberOfFaces) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontFile, 0x739d886a, 0xcef5, 0x47dc, 0x87, 0x69, 0x1a, 0x8b, 0x41, 0xbe, 0xbb, 0xb0)
#endif
#else
typedef struct IDWriteFontFileVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontFile *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontFile *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontFile *This);
  /* IDWriteFontFile */
  HRESULT (STDMETHODCALLTYPE *GetReferenceKey)(IDWriteFontFile *This, const void **fontFileReferenceKey, UINT32 *fontFileReferenceKeySize);
  HRESULT (STDMETHODCALLTYPE *GetLoader)(IDWriteFontFile *This, IDWriteFontFileLoader **fontFileLoader);
  HRESULT (STDMETHODCALLTYPE *Analyze)(IDWriteFontFile *This, BOOL *isSupportedFontType, DWRITE_FONT_FILE_TYPE *fontFileType, DWRITE_FONT_FACE_TYPE *fontFaceType, UINT32 *numberOfFaces);
} IDWriteFontFileVtbl;
interface IDWriteFontFile {
  const IDWriteFontFileVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontFile_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontFile_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontFile_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontFile_GetReferenceKey(This, fontFileReferenceKey, fontFileReferenceKeySize) (This)->lpVtbl->GetReferenceKey(This, fontFileReferenceKey, fontFileReferenceKeySize)
#define IDWriteFontFile_GetLoader(This, fontFileLoader) (This)->lpVtbl->GetLoader(This, fontFileLoader)
#define IDWriteFontFile_Analyze(This, isSupportedFontType, fontFileType, fontFaceType, numberOfFaces) (This)->lpVtbl->Analyze(This, isSupportedFontType, fontFileType, fontFaceType, numberOfFaces)
#endif
#endif

/* IDWriteFontFileEnumerator */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontFileEnumerator : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE MoveNext(BOOL *hasCurrentFile) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile **fontFile) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontFileEnumerator, 0x72755049, 0x5ff7, 0x435d, 0x83, 0x48, 0x4b, 0xe9, 0x7c, 0xfa, 0x6c, 0x7c)
#endif
#else
typedef struct IDWriteFontFileEnumeratorVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontFileEnumerator *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontFileEnumerator *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontFileEnumerator *This);
  /* IDWriteFontFileEnumerator */
  HRESULT (STDMETHODCALLTYPE *MoveNext)(IDWriteFontFileEnumerator *This, BOOL *hasCurrentFile);
  HRESULT (STDMETHODCALLTYPE *GetCurrentFontFile)(IDWriteFontFileEnumerator *This, IDWriteFontFile **fontFile);
} IDWriteFontFileEnumeratorVtbl;
interface IDWriteFontFileEnumerator {
  const IDWriteFontFileEnumeratorVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontFileEnumerator_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontFileEnumerator_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontFileEnumerator_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontFileEnumerator_MoveNext(This, hasCurrentFile) (This)->lpVtbl->MoveNext(This, hasCurrentFile)
#define IDWriteFontFileEnumerator_GetCurrentFontFile(This, fontFile) (This)->lpVtbl->GetCurrentFontFile(This, fontFile)
#endif
#endif

/* IDWriteFontCollectionLoader */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontCollectionLoader : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(IDWriteFactory *factory, const void *collectionKey, UINT32 collectionKeySize, IDWriteFontFileEnumerator **fontFileEnumerator) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontCollectionLoader, 0xcca920e4, 0x52f0, 0x492b, 0xbf, 0xa8, 0x29, 0xc7, 0x2e, 0xe0, 0xa4, 0x68)
#endif
#else
typedef struct IDWriteFontCollectionLoaderVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontCollectionLoader *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontCollectionLoader *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontCollectionLoader *This);
  /* IDWriteFontCollectionLoader */
  HRESULT (STDMETHODCALLTYPE *CreateEnumeratorFromKey)(IDWriteFontCollectionLoader *This, IDWriteFactory *factory, const void *collectionKey, UINT32 collectionKeySize, IDWriteFontFileEnumerator **fontFileEnumerator);
} IDWriteFontCollectionLoaderVtbl;
interface IDWriteFontCollectionLoader {
  const IDWriteFontCollectionLoaderVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontCollectionLoader_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontCollectionLoader_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontCollectionLoader_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontCollectionLoader_CreateEnumeratorFromKey(This, factory, collectionKey, collectionKeySize, fontFileEnumerator) (This)->lpVtbl->CreateEnumeratorFromKey(This, factory, collectionKey, collectionKeySize, fontFileEnumerator)
#endif
#endif

/* IDWriteLocalizedStrings */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteLocalizedStrings : public IUnknown {
  virtual UINT32 STDMETHODCALLTYPE GetCount() = 0;
  virtual HRESULT STDMETHODCALLTYPE FindLocaleName(const WCHAR *localeName, UINT32 *index, BOOL *exists) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLocaleNameLength(UINT32 index, UINT32 *length) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLocaleName(UINT32 index, WCHAR *localeName, UINT32 size) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetStringLength(UINT32 index, UINT32 *length) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetString(UINT32 index, WCHAR *stringBuffer, UINT32 size) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteLocalizedStrings, 0x08256209, 0x099a, 0x4b34, 0xb8, 0x6d, 0xc2, 0x2b, 0x11, 0x0e, 0x77, 0x71)
#endif
#else
typedef struct IDWriteLocalizedStringsVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteLocalizedStrings *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteLocalizedStrings *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteLocalizedStrings *This);
  /* IDWriteLocalizedStrings */
  UINT32 (STDMETHODCALLTYPE *GetCount)(IDWriteLocalizedStrings *This);
  HRESULT (STDMETHODCALLTYPE *FindLocaleName)(IDWriteLocalizedStrings *This, const WCHAR *localeName, UINT32 *index, BOOL *exists);
  HRESULT (STDMETHODCALLTYPE *GetLocaleNameLength)(IDWriteLocalizedStrings *This, UINT32 index, UINT32 *length);
  HRESULT (STDMETHODCALLTYPE *GetLocaleName)(IDWriteLocalizedStrings *This, UINT32 index, WCHAR *localeName, UINT32 size);
  HRESULT (STDMETHODCALLTYPE *GetStringLength)(IDWriteLocalizedStrings *This, UINT32 index, UINT32 *length);
  HRESULT (STDMETHODCALLTYPE *GetString)(IDWriteLocalizedStrings *This, UINT32 index, WCHAR *stringBuffer, UINT32 size);
} IDWriteLocalizedStringsVtbl;
interface IDWriteLocalizedStrings {
  const IDWriteLocalizedStringsVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteLocalizedStrings_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteLocalizedStrings_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteLocalizedStrings_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteLocalizedStrings_GetCount(This) (This)->lpVtbl->GetCount(This)
#define IDWriteLocalizedStrings_FindLocaleName(This, localeName, index, exists) (This)->lpVtbl->FindLocaleName(This, localeName, index, exists)
#define IDWriteLocalizedStrings_GetLocaleNameLength(This, index, length) (This)->lpVtbl->GetLocaleNameLength(This, index, length)
#define IDWriteLocalizedStrings_GetLocaleName(This, index, localeName, size) (This)->lpVtbl->GetLocaleName(This, index, localeName, size)
#define IDWriteLocalizedStrings_GetStringLength(This, index, length) (This)->lpVtbl->GetStringLength(This, index, length)
#define IDWriteLocalizedStrings_GetString(This, index, stringBuffer, size) (This)->lpVtbl->GetString(This, index, stringBuffer, size)
#endif
#endif

/* IDWriteRenderingParams */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteRenderingParams : public IUnknown {
  virtual FLOAT STDMETHODCALLTYPE GetGamma() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetEnhancedContrast() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetClearTypeLevel() = 0;
  virtual DWRITE_PIXEL_GEOMETRY STDMETHODCALLTYPE GetPixelGeometry() = 0;
  virtual DWRITE_RENDERING_MODE STDMETHODCALLTYPE GetRenderingMode() = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteRenderingParams, 0x2f0da53a, 0x2add, 0x47cd, 0x82, 0xee, 0xd9, 0xec, 0x34, 0x68, 0x8e, 0x75)
#endif
#else
typedef struct IDWriteRenderingParamsVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteRenderingParams *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteRenderingParams *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteRenderingParams *This);
  /* IDWriteRenderingParams */
  FLOAT (STDMETHODCALLTYPE *GetGamma)(IDWriteRenderingParams *This);
  FLOAT (STDMETHODCALLTYPE *GetEnhancedContrast)(IDWriteRenderingParams *This);
  FLOAT (STDMETHODCALLTYPE *GetClearTypeLevel)(IDWriteRenderingParams *This);
  DWRITE_PIXEL_GEOMETRY (STDMETHODCALLTYPE *GetPixelGeometry)(IDWriteRenderingParams *This);
  DWRITE_RENDERING_MODE (STDMETHODCALLTYPE *GetRenderingMode)(IDWriteRenderingParams *This);
} IDWriteRenderingParamsVtbl;
interface IDWriteRenderingParams {
  const IDWriteRenderingParamsVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteRenderingParams_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteRenderingParams_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteRenderingParams_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteRenderingParams_GetGamma(This) (This)->lpVtbl->GetGamma(This)
#define IDWriteRenderingParams_GetEnhancedContrast(This) (This)->lpVtbl->GetEnhancedContrast(This)
#define IDWriteRenderingParams_GetClearTypeLevel(This) (This)->lpVtbl->GetClearTypeLevel(This)
#define IDWriteRenderingParams_GetPixelGeometry(This) (This)->lpVtbl->GetPixelGeometry(This)
#define IDWriteRenderingParams_GetRenderingMode(This) (This)->lpVtbl->GetRenderingMode(This)
#endif
#endif

/* IDWriteFontFace */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontFace : public IUnknown {
  virtual DWRITE_FONT_FACE_TYPE STDMETHODCALLTYPE GetType() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFiles(UINT32 *numberOfFiles, IDWriteFontFile **fontFiles) = 0;
  virtual UINT32 STDMETHODCALLTYPE GetIndex() = 0;
  virtual DWRITE_FONT_SIMULATIONS STDMETHODCALLTYPE GetSimulations() = 0;
  virtual BOOL STDMETHODCALLTYPE IsSymbolFont() = 0;
  virtual void STDMETHODCALLTYPE GetMetrics(DWRITE_FONT_METRICS *fontFaceMetrics) = 0;
  virtual UINT16 STDMETHODCALLTYPE GetGlyphCount() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetDesignGlyphMetrics(const UINT16 *glyphIndices, UINT32 glyphCount, DWRITE_GLYPH_METRICS *glyphMetrics, BOOL isSideways = FALSE) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGlyphIndices(const UINT32 *codePoints, UINT32 codePointCount, UINT16 *glyphIndices) = 0;
  virtual HRESULT STDMETHODCALLTYPE TryGetFontTable(UINT32 openTypeTableTag, const void **tableData, UINT32 *tableSize, void **tableContext, BOOL *exists) = 0;
  virtual void STDMETHODCALLTYPE ReleaseFontTable(void *tableContext) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGlyphRunOutline(FLOAT emSize, const UINT16 *glyphIndices, const FLOAT *glyphAdvances, const DWRITE_GLYPH_OFFSET *glyphOffsets, UINT32 glyphCount, BOOL isSideways, BOOL isRightToLeft, IDWriteGeometrySink *geometrySink) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetRecommendedRenderingMode(FLOAT emSize, FLOAT pixelsPerDip, DWRITE_MEASURING_MODE measuringMode, IDWriteRenderingParams *renderingParams, DWRITE_RENDERING_MODE *renderingMode) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGdiCompatibleMetrics(FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, DWRITE_FONT_METRICS *fontFaceMetrics) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGdiCompatibleGlyphMetrics(FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, const UINT16 *glyphIndices, UINT32 glyphCount, DWRITE_GLYPH_METRICS *glyphMetrics, BOOL isSideways = FALSE) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontFace, 0x5f49804d, 0x7024, 0x4d43, 0xbf, 0xa9, 0xd2, 0x59, 0x84, 0xf5, 0x38, 0x49)
#endif
#else
typedef struct IDWriteFontFaceVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontFace *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontFace *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontFace *This);
  /* IDWriteFontFace */
  DWRITE_FONT_FACE_TYPE (STDMETHODCALLTYPE *GetType)(IDWriteFontFace *This);
  HRESULT (STDMETHODCALLTYPE *GetFiles)(IDWriteFontFace *This, UINT32 *numberOfFiles, IDWriteFontFile **fontFiles);
  UINT32 (STDMETHODCALLTYPE *GetIndex)(IDWriteFontFace *This);
  DWRITE_FONT_SIMULATIONS (STDMETHODCALLTYPE *GetSimulations)(IDWriteFontFace *This);
  BOOL (STDMETHODCALLTYPE *IsSymbolFont)(IDWriteFontFace *This);
  void (STDMETHODCALLTYPE *GetMetrics)(IDWriteFontFace *This, DWRITE_FONT_METRICS *fontFaceMetrics);
  UINT16 (STDMETHODCALLTYPE *GetGlyphCount)(IDWriteFontFace *This);
  HRESULT (STDMETHODCALLTYPE *GetDesignGlyphMetrics)(IDWriteFontFace *This, const UINT16 *glyphIndices, UINT32 glyphCount, DWRITE_GLYPH_METRICS *glyphMetrics, BOOL isSideways);
  HRESULT (STDMETHODCALLTYPE *GetGlyphIndices)(IDWriteFontFace *This, const UINT32 *codePoints, UINT32 codePointCount, UINT16 *glyphIndices);
  HRESULT (STDMETHODCALLTYPE *TryGetFontTable)(IDWriteFontFace *This, UINT32 openTypeTableTag, const void **tableData, UINT32 *tableSize, void **tableContext, BOOL *exists);
  void (STDMETHODCALLTYPE *ReleaseFontTable)(IDWriteFontFace *This, void *tableContext);
  HRESULT (STDMETHODCALLTYPE *GetGlyphRunOutline)(IDWriteFontFace *This, FLOAT emSize, const UINT16 *glyphIndices, const FLOAT *glyphAdvances, const DWRITE_GLYPH_OFFSET *glyphOffsets, UINT32 glyphCount, BOOL isSideways, BOOL isRightToLeft, IDWriteGeometrySink *geometrySink);
  HRESULT (STDMETHODCALLTYPE *GetRecommendedRenderingMode)(IDWriteFontFace *This, FLOAT emSize, FLOAT pixelsPerDip, DWRITE_MEASURING_MODE measuringMode, IDWriteRenderingParams *renderingParams, DWRITE_RENDERING_MODE *renderingMode);
  HRESULT (STDMETHODCALLTYPE *GetGdiCompatibleMetrics)(IDWriteFontFace *This, FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, DWRITE_FONT_METRICS *fontFaceMetrics);
  HRESULT (STDMETHODCALLTYPE *GetGdiCompatibleGlyphMetrics)(IDWriteFontFace *This, FLOAT emSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, const UINT16 *glyphIndices, UINT32 glyphCount, DWRITE_GLYPH_METRICS *glyphMetrics, BOOL isSideways);
} IDWriteFontFaceVtbl;
interface IDWriteFontFace {
  const IDWriteFontFaceVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontFace_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontFace_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontFace_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontFace_GetType(This) (This)->lpVtbl->GetType(This)
#define IDWriteFontFace_GetFiles(This, numberOfFiles, fontFiles) (This)->lpVtbl->GetFiles(This, numberOfFiles, fontFiles)
#define IDWriteFontFace_GetIndex(This) (This)->lpVtbl->GetIndex(This)
#define IDWriteFontFace_GetSimulations(This) (This)->lpVtbl->GetSimulations(This)
#define IDWriteFontFace_IsSymbolFont(This) (This)->lpVtbl->IsSymbolFont(This)
#define IDWriteFontFace_GetMetrics(This, fontFaceMetrics) (This)->lpVtbl->GetMetrics(This, fontFaceMetrics)
#define IDWriteFontFace_GetGlyphCount(This) (This)->lpVtbl->GetGlyphCount(This)
#define IDWriteFontFace_GetDesignGlyphMetrics(This, glyphIndices, glyphCount, glyphMetrics, isSideways) (This)->lpVtbl->GetDesignGlyphMetrics(This, glyphIndices, glyphCount, glyphMetrics, isSideways)
#define IDWriteFontFace_GetGlyphIndices(This, codePoints, codePointCount, glyphIndices) (This)->lpVtbl->GetGlyphIndices(This, codePoints, codePointCount, glyphIndices)
#define IDWriteFontFace_TryGetFontTable(This, openTypeTableTag, tableData, tableSize, tableContext, exists) (This)->lpVtbl->TryGetFontTable(This, openTypeTableTag, tableData, tableSize, tableContext, exists)
#define IDWriteFontFace_ReleaseFontTable(This, tableContext) (This)->lpVtbl->ReleaseFontTable(This, tableContext)
#define IDWriteFontFace_GetGlyphRunOutline(This, emSize, glyphIndices, glyphAdvances, glyphOffsets, glyphCount, isSideways, isRightToLeft, geometrySink) (This)->lpVtbl->GetGlyphRunOutline(This, emSize, glyphIndices, glyphAdvances, glyphOffsets, glyphCount, isSideways, isRightToLeft, geometrySink)
#define IDWriteFontFace_GetRecommendedRenderingMode(This, emSize, pixelsPerDip, measuringMode, renderingParams, renderingMode) (This)->lpVtbl->GetRecommendedRenderingMode(This, emSize, pixelsPerDip, measuringMode, renderingParams, renderingMode)
#define IDWriteFontFace_GetGdiCompatibleMetrics(This, emSize, pixelsPerDip, transform, fontFaceMetrics) (This)->lpVtbl->GetGdiCompatibleMetrics(This, emSize, pixelsPerDip, transform, fontFaceMetrics)
#define IDWriteFontFace_GetGdiCompatibleGlyphMetrics(This, emSize, pixelsPerDip, transform, useGdiNatural, glyphIndices, glyphCount, glyphMetrics, isSideways) (This)->lpVtbl->GetGdiCompatibleGlyphMetrics(This, emSize, pixelsPerDip, transform, useGdiNatural, glyphIndices, glyphCount, glyphMetrics, isSideways)
#endif
#endif

/* IDWriteFont */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFont : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetFontFamily(IDWriteFontFamily **fontFamily) = 0;
  virtual DWRITE_FONT_WEIGHT STDMETHODCALLTYPE GetWeight() = 0;
  virtual DWRITE_FONT_STRETCH STDMETHODCALLTYPE GetStretch() = 0;
  virtual DWRITE_FONT_STYLE STDMETHODCALLTYPE GetStyle() = 0;
  virtual BOOL STDMETHODCALLTYPE IsSymbolFont() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFaceNames(IDWriteLocalizedStrings **names) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetInformationalStrings(DWRITE_INFORMATIONAL_STRING_ID informationalStringID, IDWriteLocalizedStrings **informationalStrings, BOOL *exists) = 0;
  virtual DWRITE_FONT_SIMULATIONS STDMETHODCALLTYPE GetSimulations() = 0;
  virtual void STDMETHODCALLTYPE GetMetrics(DWRITE_FONT_METRICS *fontMetrics) = 0;
  virtual HRESULT STDMETHODCALLTYPE HasCharacter(UINT32 unicodeValue, BOOL *exists) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateFontFace(IDWriteFontFace **fontFace) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFont, 0xacd16696, 0x8c14, 0x4f5d, 0x87, 0x7e, 0xfe, 0x3f, 0xc1, 0xd3, 0x27, 0x37)
#endif
#else
typedef struct IDWriteFontVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFont *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFont *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFont *This);
  /* IDWriteFont */
  HRESULT (STDMETHODCALLTYPE *GetFontFamily)(IDWriteFont *This, IDWriteFontFamily **fontFamily);
  DWRITE_FONT_WEIGHT (STDMETHODCALLTYPE *GetWeight)(IDWriteFont *This);
  DWRITE_FONT_STRETCH (STDMETHODCALLTYPE *GetStretch)(IDWriteFont *This);
  DWRITE_FONT_STYLE (STDMETHODCALLTYPE *GetStyle)(IDWriteFont *This);
  BOOL (STDMETHODCALLTYPE *IsSymbolFont)(IDWriteFont *This);
  HRESULT (STDMETHODCALLTYPE *GetFaceNames)(IDWriteFont *This, IDWriteLocalizedStrings **names);
  HRESULT (STDMETHODCALLTYPE *GetInformationalStrings)(IDWriteFont *This, DWRITE_INFORMATIONAL_STRING_ID informationalStringID, IDWriteLocalizedStrings **informationalStrings, BOOL *exists);
  DWRITE_FONT_SIMULATIONS (STDMETHODCALLTYPE *GetSimulations)(IDWriteFont *This);
  void (STDMETHODCALLTYPE *GetMetrics)(IDWriteFont *This, DWRITE_FONT_METRICS *fontMetrics);
  HRESULT (STDMETHODCALLTYPE *HasCharacter)(IDWriteFont *This, UINT32 unicodeValue, BOOL *exists);
  HRESULT (STDMETHODCALLTYPE *CreateFontFace)(IDWriteFont *This, IDWriteFontFace **fontFace);
} IDWriteFontVtbl;
interface IDWriteFont {
  const IDWriteFontVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFont_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFont_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFont_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFont_GetFontFamily(This, fontFamily) (This)->lpVtbl->GetFontFamily(This, fontFamily)
#define IDWriteFont_GetWeight(This) (This)->lpVtbl->GetWeight(This)
#define IDWriteFont_GetStretch(This) (This)->lpVtbl->GetStretch(This)
#define IDWriteFont_GetStyle(This) (This)->lpVtbl->GetStyle(This)
#define IDWriteFont_IsSymbolFont(This) (This)->lpVtbl->IsSymbolFont(This)
#define IDWriteFont_GetFaceNames(This, names) (This)->lpVtbl->GetFaceNames(This, names)
#define IDWriteFont_GetInformationalStrings(This, informationalStringID, informationalStrings, exists) (This)->lpVtbl->GetInformationalStrings(This, informationalStringID, informationalStrings, exists)
#define IDWriteFont_GetSimulations(This) (This)->lpVtbl->GetSimulations(This)
#define IDWriteFont_GetMetrics(This, fontMetrics) (This)->lpVtbl->GetMetrics(This, fontMetrics)
#define IDWriteFont_HasCharacter(This, unicodeValue, exists) (This)->lpVtbl->HasCharacter(This, unicodeValue, exists)
#define IDWriteFont_CreateFontFace(This, fontFace) (This)->lpVtbl->CreateFontFace(This, fontFace)
#endif
#endif

/* IDWriteFontList */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontList : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetFontCollection(IDWriteFontCollection **fontCollection) = 0;
  virtual UINT32 STDMETHODCALLTYPE GetFontCount() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFont(UINT32 index, IDWriteFont **font) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontList, 0x1a0d8438, 0x1d97, 0x4ec1, 0xae, 0xf9, 0xa2, 0xfb, 0x86, 0xed, 0x6a, 0xcb)
#endif
#else
typedef struct IDWriteFontListVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontList *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontList *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontList *This);
  /* IDWriteFontList */
  HRESULT (STDMETHODCALLTYPE *GetFontCollection)(IDWriteFontList *This, IDWriteFontCollection **fontCollection);
  UINT32 (STDMETHODCALLTYPE *GetFontCount)(IDWriteFontList *This);
  HRESULT (STDMETHODCALLTYPE *GetFont)(IDWriteFontList *This, UINT32 index, IDWriteFont **font);
} IDWriteFontListVtbl;
interface IDWriteFontList {
  const IDWriteFontListVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontList_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontList_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontList_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontList_GetFontCollection(This, fontCollection) (This)->lpVtbl->GetFontCollection(This, fontCollection)
#define IDWriteFontList_GetFontCount(This) (This)->lpVtbl->GetFontCount(This)
#define IDWriteFontList_GetFont(This, index, font) (This)->lpVtbl->GetFont(This, index, font)
#endif
#endif

/* IDWriteFontFamily */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontFamily : public IDWriteFontList {
  virtual HRESULT STDMETHODCALLTYPE GetFamilyNames(IDWriteLocalizedStrings **names) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFirstMatchingFont(DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STRETCH stretch, DWRITE_FONT_STYLE style, IDWriteFont **matchingFont) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMatchingFonts(DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STRETCH stretch, DWRITE_FONT_STYLE style, IDWriteFontList **matchingFonts) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontFamily, 0xda20d8ef, 0x812a, 0x4c43, 0x98, 0x02, 0x62, 0xec, 0x4a, 0xbd, 0x7a, 0xdd)
#endif
#else
typedef struct IDWriteFontFamilyVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontFamily *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontFamily *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontFamily *This);
  /* IDWriteFontList */
  HRESULT (STDMETHODCALLTYPE *GetFontCollection)(IDWriteFontFamily *This, IDWriteFontCollection **fontCollection);
  UINT32 (STDMETHODCALLTYPE *GetFontCount)(IDWriteFontFamily *This);
  HRESULT (STDMETHODCALLTYPE *GetFont)(IDWriteFontFamily *This, UINT32 index, IDWriteFont **font);
  /* IDWriteFontFamily */
  HRESULT (STDMETHODCALLTYPE *GetFamilyNames)(IDWriteFontFamily *This, IDWriteLocalizedStrings **names);
  HRESULT (STDMETHODCALLTYPE *GetFirstMatchingFont)(IDWriteFontFamily *This, DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STRETCH stretch, DWRITE_FONT_STYLE style, IDWriteFont **matchingFont);
  HRESULT (STDMETHODCALLTYPE *GetMatchingFonts)(IDWriteFontFamily *This, DWRITE_FONT_WEIGHT weight, DWRITE_FONT_STRETCH stretch, DWRITE_FONT_STYLE style, IDWriteFontList **matchingFonts);
} IDWriteFontFamilyVtbl;
interface IDWriteFontFamily {
  const IDWriteFontFamilyVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontFamily_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontFamily_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontFamily_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontFamily_GetFontCollection(This, fontCollection) (This)->lpVtbl->GetFontCollection(This, fontCollection)
#define IDWriteFontFamily_GetFontCount(This) (This)->lpVtbl->GetFontCount(This)
#define IDWriteFontFamily_GetFont(This, index, font) (This)->lpVtbl->GetFont(This, index, font)
#define IDWriteFontFamily_GetFamilyNames(This, names) (This)->lpVtbl->GetFamilyNames(This, names)
#define IDWriteFontFamily_GetFirstMatchingFont(This, weight, stretch, style, matchingFont) (This)->lpVtbl->GetFirstMatchingFont(This, weight, stretch, style, matchingFont)
#define IDWriteFontFamily_GetMatchingFonts(This, weight, stretch, style, matchingFonts) (This)->lpVtbl->GetMatchingFonts(This, weight, stretch, style, matchingFonts)
#endif
#endif

/* IDWriteFontCollection */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFontCollection : public IUnknown {
  virtual UINT32 STDMETHODCALLTYPE GetFontFamilyCount() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontFamily(UINT32 index, IDWriteFontFamily **fontFamily) = 0;
  virtual HRESULT STDMETHODCALLTYPE FindFamilyName(const WCHAR *familyName, UINT32 *index, BOOL *exists) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontFromFontFace(IDWriteFontFace *fontFace, IDWriteFont **font) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFontCollection, 0xa84cee02, 0x3eea, 0x4eee, 0xa8, 0x27, 0x87, 0xc1, 0xa0, 0x2a, 0x0f, 0xcc)
#endif
#else
typedef struct IDWriteFontCollectionVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFontCollection *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFontCollection *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFontCollection *This);
  /* IDWriteFontCollection */
  UINT32 (STDMETHODCALLTYPE *GetFontFamilyCount)(IDWriteFontCollection *This);
  HRESULT (STDMETHODCALLTYPE *GetFontFamily)(IDWriteFontCollection *This, UINT32 index, IDWriteFontFamily **fontFamily);
  HRESULT (STDMETHODCALLTYPE *FindFamilyName)(IDWriteFontCollection *This, const WCHAR *familyName, UINT32 *index, BOOL *exists);
  HRESULT (STDMETHODCALLTYPE *GetFontFromFontFace)(IDWriteFontCollection *This, IDWriteFontFace *fontFace, IDWriteFont **font);
} IDWriteFontCollectionVtbl;
interface IDWriteFontCollection {
  const IDWriteFontCollectionVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFontCollection_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFontCollection_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFontCollection_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFontCollection_GetFontFamilyCount(This) (This)->lpVtbl->GetFontFamilyCount(This)
#define IDWriteFontCollection_GetFontFamily(This, index, fontFamily) (This)->lpVtbl->GetFontFamily(This, index, fontFamily)
#define IDWriteFontCollection_FindFamilyName(This, familyName, index, exists) (This)->lpVtbl->FindFamilyName(This, familyName, index, exists)
#define IDWriteFontCollection_GetFontFromFontFace(This, fontFace, font) (This)->lpVtbl->GetFontFromFontFace(This, fontFace, font)
#endif
#endif

/* IDWritePixelSnapping */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWritePixelSnapping : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void *clientDrawingContext, BOOL *isDisabled) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetCurrentTransform(void *clientDrawingContext, DWRITE_MATRIX *transform) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void *clientDrawingContext, FLOAT *pixelsPerDip) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWritePixelSnapping, 0xeaf3a2da, 0xecf4, 0x4d24, 0xb6, 0x44, 0xb3, 0x4f, 0x68, 0x42, 0x02, 0x4b)
#endif
#else
typedef struct IDWritePixelSnappingVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWritePixelSnapping *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWritePixelSnapping *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWritePixelSnapping *This);
  /* IDWritePixelSnapping */
  HRESULT (STDMETHODCALLTYPE *IsPixelSnappingDisabled)(IDWritePixelSnapping *This, void *clientDrawingContext, BOOL *isDisabled);
  HRESULT (STDMETHODCALLTYPE *GetCurrentTransform)(IDWritePixelSnapping *This, void *clientDrawingContext, DWRITE_MATRIX *transform);
  HRESULT (STDMETHODCALLTYPE *GetPixelsPerDip)(IDWritePixelSnapping *This, void *clientDrawingContext, FLOAT *pixelsPerDip);
} IDWritePixelSnappingVtbl;
interface IDWritePixelSnapping {
  const IDWritePixelSnappingVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWritePixelSnapping_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWritePixelSnapping_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWritePixelSnapping_Release(This) (This)->lpVtbl->Release(This)
#define IDWritePixelSnapping_IsPixelSnappingDisabled(This, clientDrawingContext, isDisabled) (This)->lpVtbl->IsPixelSnappingDisabled(This, clientDrawingContext, isDisabled)
#define IDWritePixelSnapping_GetCurrentTransform(This, clientDrawingContext, transform) (This)->lpVtbl->GetCurrentTransform(This, clientDrawingContext, transform)
#define IDWritePixelSnapping_GetPixelsPerDip(This, clientDrawingContext, pixelsPerDip) (This)->lpVtbl->GetPixelsPerDip(This, clientDrawingContext, pixelsPerDip)
#endif
#endif

/* IDWriteTextRenderer */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteTextRenderer : public IDWritePixelSnapping {
  virtual HRESULT STDMETHODCALLTYPE DrawGlyphRun(void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, DWRITE_MEASURING_MODE measuringMode, const DWRITE_GLYPH_RUN *glyphRun, const DWRITE_GLYPH_RUN_DESCRIPTION *glyphRunDescription, IUnknown *clientDrawingEffect) = 0;
  virtual HRESULT STDMETHODCALLTYPE DrawUnderline(void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, const DWRITE_UNDERLINE *underline, IUnknown *clientDrawingEffect) = 0;
  virtual HRESULT STDMETHODCALLTYPE DrawStrikethrough(void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, const DWRITE_STRIKETHROUGH *strikethrough, IUnknown *clientDrawingEffect) = 0;
  virtual HRESULT STDMETHODCALLTYPE DrawInlineObject(void *clientDrawingContext, FLOAT originX, FLOAT originY, IDWriteInlineObject *inlineObject, BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteTextRenderer, 0xef8a8135, 0x5cc6, 0x45fe, 0x88, 0x25, 0xc5, 0xa0, 0x72, 0x4e, 0xb8, 0x19)
#endif
#else
typedef struct IDWriteTextRendererVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteTextRenderer *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteTextRenderer *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteTextRenderer *This);
  /* IDWritePixelSnapping */
  HRESULT (STDMETHODCALLTYPE *IsPixelSnappingDisabled)(IDWriteTextRenderer *This, void *clientDrawingContext, BOOL *isDisabled);
  HRESULT (STDMETHODCALLTYPE *GetCurrentTransform)(IDWriteTextRenderer *This, void *clientDrawingContext, DWRITE_MATRIX *transform);
  HRESULT (STDMETHODCALLTYPE *GetPixelsPerDip)(IDWriteTextRenderer *This, void *clientDrawingContext, FLOAT *pixelsPerDip);
  /* IDWriteTextRenderer */
  HRESULT (STDMETHODCALLTYPE *DrawGlyphRun)(IDWriteTextRenderer *This, void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, DWRITE_MEASURING_MODE measuringMode, const DWRITE_GLYPH_RUN *glyphRun, const DWRITE_GLYPH_RUN_DESCRIPTION *glyphRunDescription, IUnknown *clientDrawingEffect);
  HRESULT (STDMETHODCALLTYPE *DrawUnderline)(IDWriteTextRenderer *This, void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, const DWRITE_UNDERLINE *underline, IUnknown *clientDrawingEffect);
  HRESULT (STDMETHODCALLTYPE *DrawStrikethrough)(IDWriteTextRenderer *This, void *clientDrawingContext, FLOAT baselineOriginX, FLOAT baselineOriginY, const DWRITE_STRIKETHROUGH *strikethrough, IUnknown *clientDrawingEffect);
  HRESULT (STDMETHODCALLTYPE *DrawInlineObject)(IDWriteTextRenderer *This, void *clientDrawingContext, FLOAT originX, FLOAT originY, IDWriteInlineObject *inlineObject, BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect);
} IDWriteTextRendererVtbl;
interface IDWriteTextRenderer {
  const IDWriteTextRendererVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteTextRenderer_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteTextRenderer_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteTextRenderer_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteTextRenderer_IsPixelSnappingDisabled(This, clientDrawingContext, isDisabled) (This)->lpVtbl->IsPixelSnappingDisabled(This, clientDrawingContext, isDisabled)
#define IDWriteTextRenderer_GetCurrentTransform(This, clientDrawingContext, transform) (This)->lpVtbl->GetCurrentTransform(This, clientDrawingContext, transform)
#define IDWriteTextRenderer_GetPixelsPerDip(This, clientDrawingContext, pixelsPerDip) (This)->lpVtbl->GetPixelsPerDip(This, clientDrawingContext, pixelsPerDip)
#define IDWriteTextRenderer_DrawGlyphRun(This, clientDrawingContext, baselineOriginX, baselineOriginY, measuringMode, glyphRun, glyphRunDescription, clientDrawingEffect) (This)->lpVtbl->DrawGlyphRun(This, clientDrawingContext, baselineOriginX, baselineOriginY, measuringMode, glyphRun, glyphRunDescription, clientDrawingEffect)
#define IDWriteTextRenderer_DrawUnderline(This, clientDrawingContext, baselineOriginX, baselineOriginY, underline, clientDrawingEffect) (This)->lpVtbl->DrawUnderline(This, clientDrawingContext, baselineOriginX, baselineOriginY, underline, clientDrawingEffect)
#define IDWriteTextRenderer_DrawStrikethrough(This, clientDrawingContext, baselineOriginX, baselineOriginY, strikethrough, clientDrawingEffect) (This)->lpVtbl->DrawStrikethrough(This, clientDrawingContext, baselineOriginX, baselineOriginY, strikethrough, clientDrawingEffect)
#define IDWriteTextRenderer_DrawInlineObject(This, clientDrawingContext, originX, originY, inlineObject, isSideways, isRightToLeft, clientDrawingEffect) (This)->lpVtbl->DrawInlineObject(This, clientDrawingContext, originX, originY, inlineObject, isSideways, isRightToLeft, clientDrawingEffect)
#endif
#endif

/* IDWriteInlineObject */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteInlineObject : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE Draw(void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY, BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMetrics(DWRITE_INLINE_OBJECT_METRICS *metrics) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetOverhangMetrics(DWRITE_OVERHANG_METRICS *overhangs) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetBreakConditions(DWRITE_BREAK_CONDITION *breakConditionBefore, DWRITE_BREAK_CONDITION *breakConditionAfter) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteInlineObject, 0x8339fde3, 0x106f, 0x47ab, 0x83, 0x73, 0x1c, 0x62, 0x95, 0xeb, 0x10, 0xb3)
#endif
#else
typedef struct IDWriteInlineObjectVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteInlineObject *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteInlineObject *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteInlineObject *This);
  /* IDWriteInlineObject */
  HRESULT (STDMETHODCALLTYPE *Draw)(IDWriteInlineObject *This, void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY, BOOL isSideways, BOOL isRightToLeft, IUnknown *clientDrawingEffect);
  HRESULT (STDMETHODCALLTYPE *GetMetrics)(IDWriteInlineObject *This, DWRITE_INLINE_OBJECT_METRICS *metrics);
  HRESULT (STDMETHODCALLTYPE *GetOverhangMetrics)(IDWriteInlineObject *This, DWRITE_OVERHANG_METRICS *overhangs);
  HRESULT (STDMETHODCALLTYPE *GetBreakConditions)(IDWriteInlineObject *This, DWRITE_BREAK_CONDITION *breakConditionBefore, DWRITE_BREAK_CONDITION *breakConditionAfter);
} IDWriteInlineObjectVtbl;
interface IDWriteInlineObject {
  const IDWriteInlineObjectVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteInlineObject_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteInlineObject_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteInlineObject_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteInlineObject_Draw(This, clientDrawingContext, renderer, originX, originY, isSideways, isRightToLeft, clientDrawingEffect) (This)->lpVtbl->Draw(This, clientDrawingContext, renderer, originX, originY, isSideways, isRightToLeft, clientDrawingEffect)
#define IDWriteInlineObject_GetMetrics(This, metrics) (This)->lpVtbl->GetMetrics(This, metrics)
#define IDWriteInlineObject_GetOverhangMetrics(This, overhangs) (This)->lpVtbl->GetOverhangMetrics(This, overhangs)
#define IDWriteInlineObject_GetBreakConditions(This, breakConditionBefore, breakConditionAfter) (This)->lpVtbl->GetBreakConditions(This, breakConditionBefore, breakConditionAfter)
#endif
#endif

/* IDWriteTextFormat */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteTextFormat : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE SetTextAlignment(DWRITE_TEXT_ALIGNMENT textAlignment) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetWordWrapping(DWRITE_WORD_WRAPPING wordWrapping) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetReadingDirection(DWRITE_READING_DIRECTION readingDirection) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetFlowDirection(DWRITE_FLOW_DIRECTION flowDirection) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetIncrementalTabStop(FLOAT incrementalTabStop) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetTrimming(const DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject *trimmingSign) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetLineSpacing(DWRITE_LINE_SPACING_METHOD lineSpacingMethod, FLOAT lineSpacing, FLOAT baseline) = 0;
  virtual DWRITE_TEXT_ALIGNMENT STDMETHODCALLTYPE GetTextAlignment() = 0;
  virtual DWRITE_PARAGRAPH_ALIGNMENT STDMETHODCALLTYPE GetParagraphAlignment() = 0;
  virtual DWRITE_WORD_WRAPPING STDMETHODCALLTYPE GetWordWrapping() = 0;
  virtual DWRITE_READING_DIRECTION STDMETHODCALLTYPE GetReadingDirection() = 0;
  virtual DWRITE_FLOW_DIRECTION STDMETHODCALLTYPE GetFlowDirection() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetIncrementalTabStop() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetTrimming(DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject **trimmingSign) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLineSpacing(DWRITE_LINE_SPACING_METHOD *lineSpacingMethod, FLOAT *lineSpacing, FLOAT *baseline) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontCollection(IDWriteFontCollection **fontCollection) = 0;
  virtual UINT32 STDMETHODCALLTYPE GetFontFamilyNameLength() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontFamilyName(WCHAR *fontFamilyName, UINT32 nameSize) = 0;
  virtual DWRITE_FONT_WEIGHT STDMETHODCALLTYPE GetFontWeight() = 0;
  virtual DWRITE_FONT_STYLE STDMETHODCALLTYPE GetFontStyle() = 0;
  virtual DWRITE_FONT_STRETCH STDMETHODCALLTYPE GetFontStretch() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetFontSize() = 0;
  virtual UINT32 STDMETHODCALLTYPE GetLocaleNameLength() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLocaleName(WCHAR *localeName, UINT32 nameSize) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteTextFormat, 0x9c906818, 0x31d7, 0x4fd3, 0xa1, 0x51, 0x7c, 0x5e, 0x22, 0x5d, 0xb5, 0x5a)
#endif
#else
typedef struct IDWriteTextFormatVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteTextFormat *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteTextFormat *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteTextFormat *This);
  /* IDWriteTextFormat */
  HRESULT (STDMETHODCALLTYPE *SetTextAlignment)(IDWriteTextFormat *This, DWRITE_TEXT_ALIGNMENT textAlignment);
  HRESULT (STDMETHODCALLTYPE *SetParagraphAlignment)(IDWriteTextFormat *This, DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment);
  HRESULT (STDMETHODCALLTYPE *SetWordWrapping)(IDWriteTextFormat *This, DWRITE_WORD_WRAPPING wordWrapping);
  HRESULT (STDMETHODCALLTYPE *SetReadingDirection)(IDWriteTextFormat *This, DWRITE_READING_DIRECTION readingDirection);
  HRESULT (STDMETHODCALLTYPE *SetFlowDirection)(IDWriteTextFormat *This, DWRITE_FLOW_DIRECTION flowDirection);
  HRESULT (STDMETHODCALLTYPE *SetIncrementalTabStop)(IDWriteTextFormat *This, FLOAT incrementalTabStop);
  HRESULT (STDMETHODCALLTYPE *SetTrimming)(IDWriteTextFormat *This, const DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject *trimmingSign);
  HRESULT (STDMETHODCALLTYPE *SetLineSpacing)(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD lineSpacingMethod, FLOAT lineSpacing, FLOAT baseline);
  DWRITE_TEXT_ALIGNMENT (STDMETHODCALLTYPE *GetTextAlignment)(IDWriteTextFormat *This);
  DWRITE_PARAGRAPH_ALIGNMENT (STDMETHODCALLTYPE *GetParagraphAlignment)(IDWriteTextFormat *This);
  DWRITE_WORD_WRAPPING (STDMETHODCALLTYPE *GetWordWrapping)(IDWriteTextFormat *This);
  DWRITE_READING_DIRECTION (STDMETHODCALLTYPE *GetReadingDirection)(IDWriteTextFormat *This);
  DWRITE_FLOW_DIRECTION (STDMETHODCALLTYPE *GetFlowDirection)(IDWriteTextFormat *This);
  FLOAT (STDMETHODCALLTYPE *GetIncrementalTabStop)(IDWriteTextFormat *This);
  HRESULT (STDMETHODCALLTYPE *GetTrimming)(IDWriteTextFormat *This, DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject **trimmingSign);
  HRESULT (STDMETHODCALLTYPE *GetLineSpacing)(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD *lineSpacingMethod, FLOAT *lineSpacing, FLOAT *baseline);
  HRESULT (STDMETHODCALLTYPE *GetFontCollection)(IDWriteTextFormat *This, IDWriteFontCollection **fontCollection);
  UINT32 (STDMETHODCALLTYPE *GetFontFamilyNameLength)(IDWriteTextFormat *This);
  HRESULT (STDMETHODCALLTYPE *GetFontFamilyName)(IDWriteTextFormat *This, WCHAR *fontFamilyName, UINT32 nameSize);
  DWRITE_FONT_WEIGHT (STDMETHODCALLTYPE *GetFontWeight)(IDWriteTextFormat *This);
  DWRITE_FONT_STYLE (STDMETHODCALLTYPE *GetFontStyle)(IDWriteTextFormat *This);
  DWRITE_FONT_STRETCH (STDMETHODCALLTYPE *GetFontStretch)(IDWriteTextFormat *This);
  FLOAT (STDMETHODCALLTYPE *GetFontSize)(IDWriteTextFormat *This);
  UINT32 (STDMETHODCALLTYPE *GetLocaleNameLength)(IDWriteTextFormat *This);
  HRESULT (STDMETHODCALLTYPE *GetLocaleName)(IDWriteTextFormat *This, WCHAR *localeName, UINT32 nameSize);
} IDWriteTextFormatVtbl;
interface IDWriteTextFormat {
  const IDWriteTextFormatVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteTextFormat_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteTextFormat_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteTextFormat_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteTextFormat_SetTextAlignment(This, textAlignment) (This)->lpVtbl->SetTextAlignment(This, textAlignment)
#define IDWriteTextFormat_SetParagraphAlignment(This, paragraphAlignment) (This)->lpVtbl->SetParagraphAlignment(This, paragraphAlignment)
#define IDWriteTextFormat_SetWordWrapping(This, wordWrapping) (This)->lpVtbl->SetWordWrapping(This, wordWrapping)
#define IDWriteTextFormat_SetReadingDirection(This, readingDirection) (This)->lpVtbl->SetReadingDirection(This, readingDirection)
#define IDWriteTextFormat_SetFlowDirection(This, flowDirection) (This)->lpVtbl->SetFlowDirection(This, flowDirection)
#define IDWriteTextFormat_SetIncrementalTabStop(This, incrementalTabStop) (This)->lpVtbl->SetIncrementalTabStop(This, incrementalTabStop)
#define IDWriteTextFormat_SetTrimming(This, trimmingOptions, trimmingSign) (This)->lpVtbl->SetTrimming(This, trimmingOptions, trimmingSign)
#define IDWriteTextFormat_SetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline) (This)->lpVtbl->SetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline)
#define IDWriteTextFormat_GetTextAlignment(This) (This)->lpVtbl->GetTextAlignment(This)
#define IDWriteTextFormat_GetParagraphAlignment(This) (This)->lpVtbl->GetParagraphAlignment(This)
#define IDWriteTextFormat_GetWordWrapping(This) (This)->lpVtbl->GetWordWrapping(This)
#define IDWriteTextFormat_GetReadingDirection(This) (This)->lpVtbl->GetReadingDirection(This)
#define IDWriteTextFormat_GetFlowDirection(This) (This)->lpVtbl->GetFlowDirection(This)
#define IDWriteTextFormat_GetIncrementalTabStop(This) (This)->lpVtbl->GetIncrementalTabStop(This)
#define IDWriteTextFormat_GetTrimming(This, trimmingOptions, trimmingSign) (This)->lpVtbl->GetTrimming(This, trimmingOptions, trimmingSign)
#define IDWriteTextFormat_GetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline) (This)->lpVtbl->GetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline)
#define IDWriteTextFormat_GetFontCollection(This, fontCollection) (This)->lpVtbl->GetFontCollection(This, fontCollection)
#define IDWriteTextFormat_GetFontFamilyNameLength(This) (This)->lpVtbl->GetFontFamilyNameLength(This)
#define IDWriteTextFormat_GetFontFamilyName(This, fontFamilyName, nameSize) (This)->lpVtbl->GetFontFamilyName(This, fontFamilyName, nameSize)
#define IDWriteTextFormat_GetFontWeight(This) (This)->lpVtbl->GetFontWeight(This)
#define IDWriteTextFormat_GetFontStyle(This) (This)->lpVtbl->GetFontStyle(This)
#define IDWriteTextFormat_GetFontStretch(This) (This)->lpVtbl->GetFontStretch(This)
#define IDWriteTextFormat_GetFontSize(This) (This)->lpVtbl->GetFontSize(This)
#define IDWriteTextFormat_GetLocaleNameLength(This) (This)->lpVtbl->GetLocaleNameLength(This)
#define IDWriteTextFormat_GetLocaleName(This, localeName, nameSize) (This)->lpVtbl->GetLocaleName(This, localeName, nameSize)
#endif
#endif

/* IDWriteTypography */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteTypography : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE AddFontFeature(DWRITE_FONT_FEATURE fontFeature) = 0;
  virtual UINT32 STDMETHODCALLTYPE GetFontFeatureCount() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontFeature(UINT32 fontFeatureIndex, DWRITE_FONT_FEATURE *fontFeature) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteTypography, 0x55f1112b, 0x1dc2, 0x4b3c, 0x95, 0x41, 0xf4, 0x68, 0x94, 0xed, 0x85, 0xb6)
#endif
#else
typedef struct IDWriteTypographyVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteTypography *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteTypography *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteTypography *This);
  /* IDWriteTypography */
  HRESULT (STDMETHODCALLTYPE *AddFontFeature)(IDWriteTypography *This, DWRITE_FONT_FEATURE fontFeature);
  UINT32 (STDMETHODCALLTYPE *GetFontFeatureCount)(IDWriteTypography *This);
  HRESULT (STDMETHODCALLTYPE *GetFontFeature)(IDWriteTypography *This, UINT32 fontFeatureIndex, DWRITE_FONT_FEATURE *fontFeature);
} IDWriteTypographyVtbl;
interface IDWriteTypography {
  const IDWriteTypographyVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteTypography_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteTypography_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteTypography_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteTypography_AddFontFeature(This, fontFeature) (This)->lpVtbl->AddFontFeature(This, fontFeature)
#define IDWriteTypography_GetFontFeatureCount(This) (This)->lpVtbl->GetFontFeatureCount(This)
#define IDWriteTypography_GetFontFeature(This, fontFeatureIndex, fontFeature) (This)->lpVtbl->GetFontFeature(This, fontFeatureIndex, fontFeature)
#endif
#endif

/* IDWriteBitmapRenderTarget */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteBitmapRenderTarget : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE DrawGlyphRun(FLOAT baselineOriginX, FLOAT baselineOriginY, DWRITE_MEASURING_MODE measuringMode, const DWRITE_GLYPH_RUN *glyphRun, IDWriteRenderingParams *renderingParams, COLORREF textColor, RECT *blackBoxRect = NULL) = 0;
  virtual HDC STDMETHODCALLTYPE GetMemoryDC() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetPixelsPerDip() = 0;
  virtual HRESULT STDMETHODCALLTYPE SetPixelsPerDip(FLOAT pixelsPerDip) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetCurrentTransform(DWRITE_MATRIX *transform) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetCurrentTransform(const DWRITE_MATRIX *transform) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetSize(SIZE *size) = 0;
  virtual HRESULT STDMETHODCALLTYPE Resize(UINT32 width, UINT32 height) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteBitmapRenderTarget, 0x5e5a32a3, 0x8dff, 0x4773, 0x9f, 0xf6, 0x06, 0x96, 0xea, 0xb7, 0x72, 0x67)
#endif
#else
typedef struct IDWriteBitmapRenderTargetVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteBitmapRenderTarget *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteBitmapRenderTarget *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteBitmapRenderTarget *This);
  /* IDWriteBitmapRenderTarget */
  HRESULT (STDMETHODCALLTYPE *DrawGlyphRun)(IDWriteBitmapRenderTarget *This, FLOAT baselineOriginX, FLOAT baselineOriginY, DWRITE_MEASURING_MODE measuringMode, const DWRITE_GLYPH_RUN *glyphRun, IDWriteRenderingParams *renderingParams, COLORREF textColor, RECT *blackBoxRect);
  HDC (STDMETHODCALLTYPE *GetMemoryDC)(IDWriteBitmapRenderTarget *This);
  FLOAT (STDMETHODCALLTYPE *GetPixelsPerDip)(IDWriteBitmapRenderTarget *This);
  HRESULT (STDMETHODCALLTYPE *SetPixelsPerDip)(IDWriteBitmapRenderTarget *This, FLOAT pixelsPerDip);
  HRESULT (STDMETHODCALLTYPE *GetCurrentTransform)(IDWriteBitmapRenderTarget *This, DWRITE_MATRIX *transform);
  HRESULT (STDMETHODCALLTYPE *SetCurrentTransform)(IDWriteBitmapRenderTarget *This, const DWRITE_MATRIX *transform);
  HRESULT (STDMETHODCALLTYPE *GetSize)(IDWriteBitmapRenderTarget *This, SIZE *size);
  HRESULT (STDMETHODCALLTYPE *Resize)(IDWriteBitmapRenderTarget *This, UINT32 width, UINT32 height);
} IDWriteBitmapRenderTargetVtbl;
interface IDWriteBitmapRenderTarget {
  const IDWriteBitmapRenderTargetVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteBitmapRenderTarget_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteBitmapRenderTarget_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteBitmapRenderTarget_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteBitmapRenderTarget_DrawGlyphRun(This, baselineOriginX, baselineOriginY, measuringMode, glyphRun, renderingParams, textColor, blackBoxRect) (This)->lpVtbl->DrawGlyphRun(This, baselineOriginX, baselineOriginY, measuringMode, glyphRun, renderingParams, textColor, blackBoxRect)
#define IDWriteBitmapRenderTarget_GetMemoryDC(This) (This)->lpVtbl->GetMemoryDC(This)
#define IDWriteBitmapRenderTarget_GetPixelsPerDip(This) (This)->lpVtbl->GetPixelsPerDip(This)
#define IDWriteBitmapRenderTarget_SetPixelsPerDip(This, pixelsPerDip) (This)->lpVtbl->SetPixelsPerDip(This, pixelsPerDip)
#define IDWriteBitmapRenderTarget_GetCurrentTransform(This, transform) (This)->lpVtbl->GetCurrentTransform(This, transform)
#define IDWriteBitmapRenderTarget_SetCurrentTransform(This, transform) (This)->lpVtbl->SetCurrentTransform(This, transform)
#define IDWriteBitmapRenderTarget_GetSize(This, size) (This)->lpVtbl->GetSize(This, size)
#define IDWriteBitmapRenderTarget_Resize(This, width, height) (This)->lpVtbl->Resize(This, width, height)
#endif
#endif

/* IDWriteGdiInterop */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteGdiInterop : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE CreateFontFromLOGFONT(const LOGFONTW *logFont, IDWriteFont **font) = 0;
  virtual HRESULT STDMETHODCALLTYPE ConvertFontToLOGFONT(IDWriteFont *font, LOGFONTW *logFont, BOOL *isSystemFont) = 0;
  virtual HRESULT STDMETHODCALLTYPE ConvertFontFaceToLOGFONT(IDWriteFontFace *font, LOGFONTW *logFont) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateFontFaceFromHdc(HDC hdc, IDWriteFontFace **fontFace) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapRenderTarget(HDC hdc, UINT32 width, UINT32 height, IDWriteBitmapRenderTarget **renderTarget) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteGdiInterop, 0x1edd9491, 0x9853, 0x4299, 0x89, 0x8f, 0x64, 0x32, 0x98, 0x3b, 0x6f, 0x3a)
#endif
#else
typedef struct IDWriteGdiInteropVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteGdiInterop *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteGdiInterop *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteGdiInterop *This);
  /* IDWriteGdiInterop */
  HRESULT (STDMETHODCALLTYPE *CreateFontFromLOGFONT)(IDWriteGdiInterop *This, const LOGFONTW *logFont, IDWriteFont **font);
  HRESULT (STDMETHODCALLTYPE *ConvertFontToLOGFONT)(IDWriteGdiInterop *This, IDWriteFont *font, LOGFONTW *logFont, BOOL *isSystemFont);
  HRESULT (STDMETHODCALLTYPE *ConvertFontFaceToLOGFONT)(IDWriteGdiInterop *This, IDWriteFontFace *font, LOGFONTW *logFont);
  HRESULT (STDMETHODCALLTYPE *CreateFontFaceFromHdc)(IDWriteGdiInterop *This, HDC hdc, IDWriteFontFace **fontFace);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapRenderTarget)(IDWriteGdiInterop *This, HDC hdc, UINT32 width, UINT32 height, IDWriteBitmapRenderTarget **renderTarget);
} IDWriteGdiInteropVtbl;
interface IDWriteGdiInterop {
  const IDWriteGdiInteropVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteGdiInterop_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteGdiInterop_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteGdiInterop_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteGdiInterop_CreateFontFromLOGFONT(This, logFont, font) (This)->lpVtbl->CreateFontFromLOGFONT(This, logFont, font)
#define IDWriteGdiInterop_ConvertFontToLOGFONT(This, font, logFont, isSystemFont) (This)->lpVtbl->ConvertFontToLOGFONT(This, font, logFont, isSystemFont)
#define IDWriteGdiInterop_ConvertFontFaceToLOGFONT(This, font, logFont) (This)->lpVtbl->ConvertFontFaceToLOGFONT(This, font, logFont)
#define IDWriteGdiInterop_CreateFontFaceFromHdc(This, hdc, fontFace) (This)->lpVtbl->CreateFontFaceFromHdc(This, hdc, fontFace)
#define IDWriteGdiInterop_CreateBitmapRenderTarget(This, hdc, width, height, renderTarget) (This)->lpVtbl->CreateBitmapRenderTarget(This, hdc, width, height, renderTarget)
#endif
#endif

/* IDWriteTextLayout */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteTextLayout : public IDWriteTextFormat {
  using IDWriteTextFormat::GetFontCollection;
  using IDWriteTextFormat::GetFontFamilyNameLength;
  using IDWriteTextFormat::GetFontFamilyName;
  using IDWriteTextFormat::GetFontWeight;
  using IDWriteTextFormat::GetFontStyle;
  using IDWriteTextFormat::GetFontStretch;
  using IDWriteTextFormat::GetFontSize;
  using IDWriteTextFormat::GetLocaleNameLength;
  using IDWriteTextFormat::GetLocaleName;
  virtual HRESULT STDMETHODCALLTYPE SetMaxWidth(FLOAT maxWidth) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetMaxHeight(FLOAT maxHeight) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetFontCollection(IDWriteFontCollection *fontCollection, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetFontFamilyName(const WCHAR *fontFamilyName, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetFontWeight(DWRITE_FONT_WEIGHT fontWeight, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetFontStyle(DWRITE_FONT_STYLE fontStyle, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetFontStretch(DWRITE_FONT_STRETCH fontStretch, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetFontSize(FLOAT fontSize, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetUnderline(BOOL hasUnderline, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetStrikethrough(BOOL hasStrikethrough, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetDrawingEffect(IUnknown *drawingEffect, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetInlineObject(IDWriteInlineObject *inlineObject, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetTypography(IDWriteTypography *typography, DWRITE_TEXT_RANGE textRange) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetLocaleName(const WCHAR *localeName, DWRITE_TEXT_RANGE textRange) = 0;
  virtual FLOAT STDMETHODCALLTYPE GetMaxWidth() = 0;
  virtual FLOAT STDMETHODCALLTYPE GetMaxHeight() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontCollection(UINT32 currentPosition, IDWriteFontCollection **fontCollection, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontFamilyNameLength(UINT32 currentPosition, UINT32 *nameLength, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontFamilyName(UINT32 currentPosition, WCHAR *fontFamilyName, UINT32 nameSize, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontWeight(UINT32 currentPosition, DWRITE_FONT_WEIGHT *fontWeight, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontStyle(UINT32 currentPosition, DWRITE_FONT_STYLE *fontStyle, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontStretch(UINT32 currentPosition, DWRITE_FONT_STRETCH *fontStretch, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFontSize(UINT32 currentPosition, FLOAT *fontSize, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetUnderline(UINT32 currentPosition, BOOL *hasUnderline, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetStrikethrough(UINT32 currentPosition, BOOL *hasStrikethrough, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetDrawingEffect(UINT32 currentPosition, IUnknown **drawingEffect, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetInlineObject(UINT32 currentPosition, IDWriteInlineObject **inlineObject, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetTypography(UINT32 currentPosition, IDWriteTypography **typography, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLocaleNameLength(UINT32 currentPosition, UINT32 *nameLength, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLocaleName(UINT32 currentPosition, WCHAR *localeName, UINT32 nameSize, DWRITE_TEXT_RANGE *textRange = NULL) = 0;
  virtual HRESULT STDMETHODCALLTYPE Draw(void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLineMetrics(DWRITE_LINE_METRICS *lineMetrics, UINT32 maxLineCount, UINT32 *actualLineCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMetrics(DWRITE_TEXT_METRICS *textMetrics) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetOverhangMetrics(DWRITE_OVERHANG_METRICS *overhangs) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetClusterMetrics(DWRITE_CLUSTER_METRICS *clusterMetrics, UINT32 maxClusterCount, UINT32 *actualClusterCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE DetermineMinWidth(FLOAT *minWidth) = 0;
  virtual HRESULT STDMETHODCALLTYPE HitTestPoint(FLOAT pointX, FLOAT pointY, BOOL *isTrailingHit, BOOL *isInside, DWRITE_HIT_TEST_METRICS *hitTestMetrics) = 0;
  virtual HRESULT STDMETHODCALLTYPE HitTestTextPosition(UINT32 textPosition, BOOL isTrailingHit, FLOAT *pointX, FLOAT *pointY, DWRITE_HIT_TEST_METRICS *hitTestMetrics) = 0;
  virtual HRESULT STDMETHODCALLTYPE HitTestTextRange(UINT32 textPosition, UINT32 textLength, FLOAT originX, FLOAT originY, DWRITE_HIT_TEST_METRICS *hitTestMetrics, UINT32 maxHitTestMetricsCount, UINT32 *actualHitTestMetricsCount) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteTextLayout, 0x53737037, 0x6d14, 0x410b, 0x9b, 0xfe, 0x0b, 0x18, 0x2b, 0xb7, 0x09, 0x61)
#endif
#else
typedef struct IDWriteTextLayoutVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteTextLayout *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteTextLayout *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteTextLayout *This);
  /* IDWriteTextFormat */
  HRESULT (STDMETHODCALLTYPE *SetTextAlignment)(IDWriteTextLayout *This, DWRITE_TEXT_ALIGNMENT textAlignment);
  HRESULT (STDMETHODCALLTYPE *SetParagraphAlignment)(IDWriteTextLayout *This, DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment);
  HRESULT (STDMETHODCALLTYPE *SetWordWrapping)(IDWriteTextLayout *This, DWRITE_WORD_WRAPPING wordWrapping);
  HRESULT (STDMETHODCALLTYPE *SetReadingDirection)(IDWriteTextLayout *This, DWRITE_READING_DIRECTION readingDirection);
  HRESULT (STDMETHODCALLTYPE *SetFlowDirection)(IDWriteTextLayout *This, DWRITE_FLOW_DIRECTION flowDirection);
  HRESULT (STDMETHODCALLTYPE *SetIncrementalTabStop)(IDWriteTextLayout *This, FLOAT incrementalTabStop);
  HRESULT (STDMETHODCALLTYPE *SetTrimming)(IDWriteTextLayout *This, const DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject *trimmingSign);
  HRESULT (STDMETHODCALLTYPE *SetLineSpacing)(IDWriteTextLayout *This, DWRITE_LINE_SPACING_METHOD lineSpacingMethod, FLOAT lineSpacing, FLOAT baseline);
  DWRITE_TEXT_ALIGNMENT (STDMETHODCALLTYPE *GetTextAlignment)(IDWriteTextLayout *This);
  DWRITE_PARAGRAPH_ALIGNMENT (STDMETHODCALLTYPE *GetParagraphAlignment)(IDWriteTextLayout *This);
  DWRITE_WORD_WRAPPING (STDMETHODCALLTYPE *GetWordWrapping)(IDWriteTextLayout *This);
  DWRITE_READING_DIRECTION (STDMETHODCALLTYPE *GetReadingDirection)(IDWriteTextLayout *This);
  DWRITE_FLOW_DIRECTION (STDMETHODCALLTYPE *GetFlowDirection)(IDWriteTextLayout *This);
  FLOAT (STDMETHODCALLTYPE *GetIncrementalTabStop)(IDWriteTextLayout *This);
  HRESULT (STDMETHODCALLTYPE *GetTrimming)(IDWriteTextLayout *This, DWRITE_TRIMMING *trimmingOptions, IDWriteInlineObject **trimmingSign);
  HRESULT (STDMETHODCALLTYPE *GetLineSpacing)(IDWriteTextLayout *This, DWRITE_LINE_SPACING_METHOD *lineSpacingMethod, FLOAT *lineSpacing, FLOAT *baseline);
  HRESULT (STDMETHODCALLTYPE *GetFontCollection)(IDWriteTextLayout *This, IDWriteFontCollection **fontCollection);
  UINT32 (STDMETHODCALLTYPE *GetFontFamilyNameLength)(IDWriteTextLayout *This);
  HRESULT (STDMETHODCALLTYPE *GetFontFamilyName)(IDWriteTextLayout *This, WCHAR *fontFamilyName, UINT32 nameSize);
  DWRITE_FONT_WEIGHT (STDMETHODCALLTYPE *GetFontWeight)(IDWriteTextLayout *This);
  DWRITE_FONT_STYLE (STDMETHODCALLTYPE *GetFontStyle)(IDWriteTextLayout *This);
  DWRITE_FONT_STRETCH (STDMETHODCALLTYPE *GetFontStretch)(IDWriteTextLayout *This);
  FLOAT (STDMETHODCALLTYPE *GetFontSize)(IDWriteTextLayout *This);
  UINT32 (STDMETHODCALLTYPE *GetLocaleNameLength)(IDWriteTextLayout *This);
  HRESULT (STDMETHODCALLTYPE *GetLocaleName)(IDWriteTextLayout *This, WCHAR *localeName, UINT32 nameSize);
  /* IDWriteTextLayout */
  HRESULT (STDMETHODCALLTYPE *SetMaxWidth)(IDWriteTextLayout *This, FLOAT maxWidth);
  HRESULT (STDMETHODCALLTYPE *SetMaxHeight)(IDWriteTextLayout *This, FLOAT maxHeight);
  HRESULT (STDMETHODCALLTYPE *SetFontCollection)(IDWriteTextLayout *This, IDWriteFontCollection *fontCollection, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetFontFamilyName)(IDWriteTextLayout *This, const WCHAR *fontFamilyName, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetFontWeight)(IDWriteTextLayout *This, DWRITE_FONT_WEIGHT fontWeight, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetFontStyle)(IDWriteTextLayout *This, DWRITE_FONT_STYLE fontStyle, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetFontStretch)(IDWriteTextLayout *This, DWRITE_FONT_STRETCH fontStretch, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetFontSize)(IDWriteTextLayout *This, FLOAT fontSize, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetUnderline)(IDWriteTextLayout *This, BOOL hasUnderline, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetStrikethrough)(IDWriteTextLayout *This, BOOL hasStrikethrough, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetDrawingEffect)(IDWriteTextLayout *This, IUnknown *drawingEffect, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetInlineObject)(IDWriteTextLayout *This, IDWriteInlineObject *inlineObject, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetTypography)(IDWriteTextLayout *This, IDWriteTypography *typography, DWRITE_TEXT_RANGE textRange);
  HRESULT (STDMETHODCALLTYPE *SetLocaleName)(IDWriteTextLayout *This, const WCHAR *localeName, DWRITE_TEXT_RANGE textRange);
  FLOAT (STDMETHODCALLTYPE *GetMaxWidth)(IDWriteTextLayout *This);
  FLOAT (STDMETHODCALLTYPE *GetMaxHeight)(IDWriteTextLayout *This);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetFontCollection)(IDWriteTextLayout *This, UINT32 currentPosition, IDWriteFontCollection **fontCollection, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetFontFamilyNameLength)(IDWriteTextLayout *This, UINT32 currentPosition, UINT32 *nameLength, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetFontFamilyName)(IDWriteTextLayout *This, UINT32 currentPosition, WCHAR *fontFamilyName, UINT32 nameSize, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetFontWeight)(IDWriteTextLayout *This, UINT32 currentPosition, DWRITE_FONT_WEIGHT *fontWeight, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetFontStyle)(IDWriteTextLayout *This, UINT32 currentPosition, DWRITE_FONT_STYLE *fontStyle, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetFontStretch)(IDWriteTextLayout *This, UINT32 currentPosition, DWRITE_FONT_STRETCH *fontStretch, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetFontSize)(IDWriteTextLayout *This, UINT32 currentPosition, FLOAT *fontSize, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *GetUnderline)(IDWriteTextLayout *This, UINT32 currentPosition, BOOL *hasUnderline, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *GetStrikethrough)(IDWriteTextLayout *This, UINT32 currentPosition, BOOL *hasStrikethrough, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *GetDrawingEffect)(IDWriteTextLayout *This, UINT32 currentPosition, IUnknown **drawingEffect, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *GetInlineObject)(IDWriteTextLayout *This, UINT32 currentPosition, IDWriteInlineObject **inlineObject, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *GetTypography)(IDWriteTextLayout *This, UINT32 currentPosition, IDWriteTypography **typography, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetLocaleNameLength)(IDWriteTextLayout *This, UINT32 currentPosition, UINT32 *nameLength, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *IDWriteTextLayout_GetLocaleName)(IDWriteTextLayout *This, UINT32 currentPosition, WCHAR *localeName, UINT32 nameSize, DWRITE_TEXT_RANGE *textRange);
  HRESULT (STDMETHODCALLTYPE *Draw)(IDWriteTextLayout *This, void *clientDrawingContext, IDWriteTextRenderer *renderer, FLOAT originX, FLOAT originY);
  HRESULT (STDMETHODCALLTYPE *GetLineMetrics)(IDWriteTextLayout *This, DWRITE_LINE_METRICS *lineMetrics, UINT32 maxLineCount, UINT32 *actualLineCount);
  HRESULT (STDMETHODCALLTYPE *GetMetrics)(IDWriteTextLayout *This, DWRITE_TEXT_METRICS *textMetrics);
  HRESULT (STDMETHODCALLTYPE *GetOverhangMetrics)(IDWriteTextLayout *This, DWRITE_OVERHANG_METRICS *overhangs);
  HRESULT (STDMETHODCALLTYPE *GetClusterMetrics)(IDWriteTextLayout *This, DWRITE_CLUSTER_METRICS *clusterMetrics, UINT32 maxClusterCount, UINT32 *actualClusterCount);
  HRESULT (STDMETHODCALLTYPE *DetermineMinWidth)(IDWriteTextLayout *This, FLOAT *minWidth);
  HRESULT (STDMETHODCALLTYPE *HitTestPoint)(IDWriteTextLayout *This, FLOAT pointX, FLOAT pointY, BOOL *isTrailingHit, BOOL *isInside, DWRITE_HIT_TEST_METRICS *hitTestMetrics);
  HRESULT (STDMETHODCALLTYPE *HitTestTextPosition)(IDWriteTextLayout *This, UINT32 textPosition, BOOL isTrailingHit, FLOAT *pointX, FLOAT *pointY, DWRITE_HIT_TEST_METRICS *hitTestMetrics);
  HRESULT (STDMETHODCALLTYPE *HitTestTextRange)(IDWriteTextLayout *This, UINT32 textPosition, UINT32 textLength, FLOAT originX, FLOAT originY, DWRITE_HIT_TEST_METRICS *hitTestMetrics, UINT32 maxHitTestMetricsCount, UINT32 *actualHitTestMetricsCount);
} IDWriteTextLayoutVtbl;
interface IDWriteTextLayout {
  const IDWriteTextLayoutVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteTextLayout_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteTextLayout_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteTextLayout_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteTextLayout_SetTextAlignment(This, textAlignment) (This)->lpVtbl->SetTextAlignment(This, textAlignment)
#define IDWriteTextLayout_SetParagraphAlignment(This, paragraphAlignment) (This)->lpVtbl->SetParagraphAlignment(This, paragraphAlignment)
#define IDWriteTextLayout_SetWordWrapping(This, wordWrapping) (This)->lpVtbl->SetWordWrapping(This, wordWrapping)
#define IDWriteTextLayout_SetReadingDirection(This, readingDirection) (This)->lpVtbl->SetReadingDirection(This, readingDirection)
#define IDWriteTextLayout_SetFlowDirection(This, flowDirection) (This)->lpVtbl->SetFlowDirection(This, flowDirection)
#define IDWriteTextLayout_SetIncrementalTabStop(This, incrementalTabStop) (This)->lpVtbl->SetIncrementalTabStop(This, incrementalTabStop)
#define IDWriteTextLayout_SetTrimming(This, trimmingOptions, trimmingSign) (This)->lpVtbl->SetTrimming(This, trimmingOptions, trimmingSign)
#define IDWriteTextLayout_SetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline) (This)->lpVtbl->SetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline)
#define IDWriteTextLayout_GetTextAlignment(This) (This)->lpVtbl->GetTextAlignment(This)
#define IDWriteTextLayout_GetParagraphAlignment(This) (This)->lpVtbl->GetParagraphAlignment(This)
#define IDWriteTextLayout_GetWordWrapping(This) (This)->lpVtbl->GetWordWrapping(This)
#define IDWriteTextLayout_GetReadingDirection(This) (This)->lpVtbl->GetReadingDirection(This)
#define IDWriteTextLayout_GetFlowDirection(This) (This)->lpVtbl->GetFlowDirection(This)
#define IDWriteTextLayout_GetIncrementalTabStop(This) (This)->lpVtbl->GetIncrementalTabStop(This)
#define IDWriteTextLayout_GetTrimming(This, trimmingOptions, trimmingSign) (This)->lpVtbl->GetTrimming(This, trimmingOptions, trimmingSign)
#define IDWriteTextLayout_GetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline) (This)->lpVtbl->GetLineSpacing(This, lineSpacingMethod, lineSpacing, baseline)
#define IDWriteTextLayout_SetMaxWidth(This, maxWidth) (This)->lpVtbl->SetMaxWidth(This, maxWidth)
#define IDWriteTextLayout_SetMaxHeight(This, maxHeight) (This)->lpVtbl->SetMaxHeight(This, maxHeight)
#define IDWriteTextLayout_SetFontCollection(This, fontCollection, textRange) (This)->lpVtbl->SetFontCollection(This, fontCollection, textRange)
#define IDWriteTextLayout_SetFontFamilyName(This, fontFamilyName, textRange) (This)->lpVtbl->SetFontFamilyName(This, fontFamilyName, textRange)
#define IDWriteTextLayout_SetFontWeight(This, fontWeight, textRange) (This)->lpVtbl->SetFontWeight(This, fontWeight, textRange)
#define IDWriteTextLayout_SetFontStyle(This, fontStyle, textRange) (This)->lpVtbl->SetFontStyle(This, fontStyle, textRange)
#define IDWriteTextLayout_SetFontStretch(This, fontStretch, textRange) (This)->lpVtbl->SetFontStretch(This, fontStretch, textRange)
#define IDWriteTextLayout_SetFontSize(This, fontSize, textRange) (This)->lpVtbl->SetFontSize(This, fontSize, textRange)
#define IDWriteTextLayout_SetUnderline(This, hasUnderline, textRange) (This)->lpVtbl->SetUnderline(This, hasUnderline, textRange)
#define IDWriteTextLayout_SetStrikethrough(This, hasStrikethrough, textRange) (This)->lpVtbl->SetStrikethrough(This, hasStrikethrough, textRange)
#define IDWriteTextLayout_SetDrawingEffect(This, drawingEffect, textRange) (This)->lpVtbl->SetDrawingEffect(This, drawingEffect, textRange)
#define IDWriteTextLayout_SetInlineObject(This, inlineObject, textRange) (This)->lpVtbl->SetInlineObject(This, inlineObject, textRange)
#define IDWriteTextLayout_SetTypography(This, typography, textRange) (This)->lpVtbl->SetTypography(This, typography, textRange)
#define IDWriteTextLayout_SetLocaleName(This, localeName, textRange) (This)->lpVtbl->SetLocaleName(This, localeName, textRange)
#define IDWriteTextLayout_GetMaxWidth(This) (This)->lpVtbl->GetMaxWidth(This)
#define IDWriteTextLayout_GetMaxHeight(This) (This)->lpVtbl->GetMaxHeight(This)
#define IDWriteTextLayout_GetFontCollection(This, currentPosition, fontCollection, textRange) (This)->lpVtbl->IDWriteTextLayout_GetFontCollection(This, currentPosition, fontCollection, textRange)
#define IDWriteTextLayout_GetFontFamilyNameLength(This, currentPosition, nameLength, textRange) (This)->lpVtbl->IDWriteTextLayout_GetFontFamilyNameLength(This, currentPosition, nameLength, textRange)
#define IDWriteTextLayout_GetFontFamilyName(This, currentPosition, fontFamilyName, nameSize, textRange) (This)->lpVtbl->IDWriteTextLayout_GetFontFamilyName(This, currentPosition, fontFamilyName, nameSize, textRange)
#define IDWriteTextLayout_GetFontWeight(This, currentPosition, fontWeight, textRange) (This)->lpVtbl->IDWriteTextLayout_GetFontWeight(This, currentPosition, fontWeight, textRange)
#define IDWriteTextLayout_GetFontStyle(This, currentPosition, fontStyle, textRange) (This)->lpVtbl->IDWriteTextLayout_GetFontStyle(This, currentPosition, fontStyle, textRange)
#define IDWriteTextLayout_GetFontStretch(This, currentPosition, fontStretch, textRange) (This)->lpVtbl->IDWriteTextLayout_GetFontStretch(This, currentPosition, fontStretch, textRange)
#define IDWriteTextLayout_GetFontSize(This, currentPosition, fontSize, textRange) (This)->lpVtbl->IDWriteTextLayout_GetFontSize(This, currentPosition, fontSize, textRange)
#define IDWriteTextLayout_GetUnderline(This, currentPosition, hasUnderline, textRange) (This)->lpVtbl->GetUnderline(This, currentPosition, hasUnderline, textRange)
#define IDWriteTextLayout_GetStrikethrough(This, currentPosition, hasStrikethrough, textRange) (This)->lpVtbl->GetStrikethrough(This, currentPosition, hasStrikethrough, textRange)
#define IDWriteTextLayout_GetDrawingEffect(This, currentPosition, drawingEffect, textRange) (This)->lpVtbl->GetDrawingEffect(This, currentPosition, drawingEffect, textRange)
#define IDWriteTextLayout_GetInlineObject(This, currentPosition, inlineObject, textRange) (This)->lpVtbl->GetInlineObject(This, currentPosition, inlineObject, textRange)
#define IDWriteTextLayout_GetTypography(This, currentPosition, typography, textRange) (This)->lpVtbl->GetTypography(This, currentPosition, typography, textRange)
#define IDWriteTextLayout_GetLocaleNameLength(This, currentPosition, nameLength, textRange) (This)->lpVtbl->IDWriteTextLayout_GetLocaleNameLength(This, currentPosition, nameLength, textRange)
#define IDWriteTextLayout_GetLocaleName(This, currentPosition, localeName, nameSize, textRange) (This)->lpVtbl->IDWriteTextLayout_GetLocaleName(This, currentPosition, localeName, nameSize, textRange)
#define IDWriteTextLayout_Draw(This, clientDrawingContext, renderer, originX, originY) (This)->lpVtbl->Draw(This, clientDrawingContext, renderer, originX, originY)
#define IDWriteTextLayout_GetLineMetrics(This, lineMetrics, maxLineCount, actualLineCount) (This)->lpVtbl->GetLineMetrics(This, lineMetrics, maxLineCount, actualLineCount)
#define IDWriteTextLayout_GetMetrics(This, textMetrics) (This)->lpVtbl->GetMetrics(This, textMetrics)
#define IDWriteTextLayout_GetOverhangMetrics(This, overhangs) (This)->lpVtbl->GetOverhangMetrics(This, overhangs)
#define IDWriteTextLayout_GetClusterMetrics(This, clusterMetrics, maxClusterCount, actualClusterCount) (This)->lpVtbl->GetClusterMetrics(This, clusterMetrics, maxClusterCount, actualClusterCount)
#define IDWriteTextLayout_DetermineMinWidth(This, minWidth) (This)->lpVtbl->DetermineMinWidth(This, minWidth)
#define IDWriteTextLayout_HitTestPoint(This, pointX, pointY, isTrailingHit, isInside, hitTestMetrics) (This)->lpVtbl->HitTestPoint(This, pointX, pointY, isTrailingHit, isInside, hitTestMetrics)
#define IDWriteTextLayout_HitTestTextPosition(This, textPosition, isTrailingHit, pointX, pointY, hitTestMetrics) (This)->lpVtbl->HitTestTextPosition(This, textPosition, isTrailingHit, pointX, pointY, hitTestMetrics)
#define IDWriteTextLayout_HitTestTextRange(This, textPosition, textLength, originX, originY, hitTestMetrics, maxHitTestMetricsCount, actualHitTestMetricsCount) (This)->lpVtbl->HitTestTextRange(This, textPosition, textLength, originX, originY, hitTestMetrics, maxHitTestMetricsCount, actualHitTestMetricsCount)
#endif
#endif

/* IDWriteNumberSubstitution */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteNumberSubstitution : public IUnknown {
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteNumberSubstitution, 0x14885cc9, 0xbab0, 0x4f90, 0xb6, 0xed, 0x5c, 0x36, 0x6a, 0x2c, 0xd0, 0x3d)
#endif
#else
typedef struct IDWriteNumberSubstitutionVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteNumberSubstitution *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteNumberSubstitution *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteNumberSubstitution *This);
  /* IDWriteNumberSubstitution */
} IDWriteNumberSubstitutionVtbl;
interface IDWriteNumberSubstitution {
  const IDWriteNumberSubstitutionVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteNumberSubstitution_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteNumberSubstitution_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteNumberSubstitution_Release(This) (This)->lpVtbl->Release(This)
#endif
#endif

/* IDWriteTextAnalysisSource */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteTextAnalysisSource : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetTextAtPosition(UINT32 textPosition, const WCHAR **textString, UINT32 *textLength) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetTextBeforePosition(UINT32 textPosition, const WCHAR **textString, UINT32 *textLength) = 0;
  virtual DWRITE_READING_DIRECTION STDMETHODCALLTYPE GetParagraphReadingDirection() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLocaleName(UINT32 textPosition, UINT32 *textLength, const WCHAR **localeName) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetNumberSubstitution(UINT32 textPosition, UINT32 *textLength, IDWriteNumberSubstitution **numberSubstitution) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteTextAnalysisSource, 0x688e1a58, 0x5094, 0x47c8, 0xad, 0xc8, 0xfb, 0xce, 0xa6, 0x0a, 0xe9, 0x2b)
#endif
#else
typedef struct IDWriteTextAnalysisSourceVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteTextAnalysisSource *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteTextAnalysisSource *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteTextAnalysisSource *This);
  /* IDWriteTextAnalysisSource */
  HRESULT (STDMETHODCALLTYPE *GetTextAtPosition)(IDWriteTextAnalysisSource *This, UINT32 textPosition, const WCHAR **textString, UINT32 *textLength);
  HRESULT (STDMETHODCALLTYPE *GetTextBeforePosition)(IDWriteTextAnalysisSource *This, UINT32 textPosition, const WCHAR **textString, UINT32 *textLength);
  DWRITE_READING_DIRECTION (STDMETHODCALLTYPE *GetParagraphReadingDirection)(IDWriteTextAnalysisSource *This);
  HRESULT (STDMETHODCALLTYPE *GetLocaleName)(IDWriteTextAnalysisSource *This, UINT32 textPosition, UINT32 *textLength, const WCHAR **localeName);
  HRESULT (STDMETHODCALLTYPE *GetNumberSubstitution)(IDWriteTextAnalysisSource *This, UINT32 textPosition, UINT32 *textLength, IDWriteNumberSubstitution **numberSubstitution);
} IDWriteTextAnalysisSourceVtbl;
interface IDWriteTextAnalysisSource {
  const IDWriteTextAnalysisSourceVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteTextAnalysisSource_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteTextAnalysisSource_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteTextAnalysisSource_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteTextAnalysisSource_GetTextAtPosition(This, textPosition, textString, textLength) (This)->lpVtbl->GetTextAtPosition(This, textPosition, textString, textLength)
#define IDWriteTextAnalysisSource_GetTextBeforePosition(This, textPosition, textString, textLength) (This)->lpVtbl->GetTextBeforePosition(This, textPosition, textString, textLength)
#define IDWriteTextAnalysisSource_GetParagraphReadingDirection(This) (This)->lpVtbl->GetParagraphReadingDirection(This)
#define IDWriteTextAnalysisSource_GetLocaleName(This, textPosition, textLength, localeName) (This)->lpVtbl->GetLocaleName(This, textPosition, textLength, localeName)
#define IDWriteTextAnalysisSource_GetNumberSubstitution(This, textPosition, textLength, numberSubstitution) (This)->lpVtbl->GetNumberSubstitution(This, textPosition, textLength, numberSubstitution)
#endif
#endif

/* IDWriteTextAnalysisSink */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteTextAnalysisSink : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE SetScriptAnalysis(UINT32 textPosition, UINT32 textLength, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetLineBreakpoints(UINT32 textPosition, UINT32 textLength, const DWRITE_LINE_BREAKPOINT *lineBreakpoints) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetBidiLevel(UINT32 textPosition, UINT32 textLength, UINT8 explicitLevel, UINT8 resolvedLevel) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetNumberSubstitution(UINT32 textPosition, UINT32 textLength, IDWriteNumberSubstitution *numberSubstitution) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteTextAnalysisSink, 0x5810cd44, 0x0ca0, 0x4701, 0xb3, 0xfa, 0xbe, 0xc5, 0x18, 0x2a, 0xe4, 0xf6)
#endif
#else
typedef struct IDWriteTextAnalysisSinkVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteTextAnalysisSink *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteTextAnalysisSink *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteTextAnalysisSink *This);
  /* IDWriteTextAnalysisSink */
  HRESULT (STDMETHODCALLTYPE *SetScriptAnalysis)(IDWriteTextAnalysisSink *This, UINT32 textPosition, UINT32 textLength, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis);
  HRESULT (STDMETHODCALLTYPE *SetLineBreakpoints)(IDWriteTextAnalysisSink *This, UINT32 textPosition, UINT32 textLength, const DWRITE_LINE_BREAKPOINT *lineBreakpoints);
  HRESULT (STDMETHODCALLTYPE *SetBidiLevel)(IDWriteTextAnalysisSink *This, UINT32 textPosition, UINT32 textLength, UINT8 explicitLevel, UINT8 resolvedLevel);
  HRESULT (STDMETHODCALLTYPE *SetNumberSubstitution)(IDWriteTextAnalysisSink *This, UINT32 textPosition, UINT32 textLength, IDWriteNumberSubstitution *numberSubstitution);
} IDWriteTextAnalysisSinkVtbl;
interface IDWriteTextAnalysisSink {
  const IDWriteTextAnalysisSinkVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteTextAnalysisSink_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteTextAnalysisSink_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteTextAnalysisSink_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteTextAnalysisSink_SetScriptAnalysis(This, textPosition, textLength, scriptAnalysis) (This)->lpVtbl->SetScriptAnalysis(This, textPosition, textLength, scriptAnalysis)
#define IDWriteTextAnalysisSink_SetLineBreakpoints(This, textPosition, textLength, lineBreakpoints) (This)->lpVtbl->SetLineBreakpoints(This, textPosition, textLength, lineBreakpoints)
#define IDWriteTextAnalysisSink_SetBidiLevel(This, textPosition, textLength, explicitLevel, resolvedLevel) (This)->lpVtbl->SetBidiLevel(This, textPosition, textLength, explicitLevel, resolvedLevel)
#define IDWriteTextAnalysisSink_SetNumberSubstitution(This, textPosition, textLength, numberSubstitution) (This)->lpVtbl->SetNumberSubstitution(This, textPosition, textLength, numberSubstitution)
#endif
#endif

/* IDWriteTextAnalyzer */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteTextAnalyzer : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE AnalyzeScript(IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink) = 0;
  virtual HRESULT STDMETHODCALLTYPE AnalyzeBidi(IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink) = 0;
  virtual HRESULT STDMETHODCALLTYPE AnalyzeNumberSubstitution(IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink) = 0;
  virtual HRESULT STDMETHODCALLTYPE AnalyzeLineBreakpoints(IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGlyphs(const WCHAR *textString, UINT32 textLength, IDWriteFontFace *fontFace, BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, const WCHAR *localeName, IDWriteNumberSubstitution *numberSubstitution, const DWRITE_TYPOGRAPHIC_FEATURES **features, const UINT32 *featureRangeLengths, UINT32 featureRanges, UINT32 maxGlyphCount, UINT16 *clusterMap, DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT16 *glyphIndices, DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 *actualGlyphCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGlyphPlacements(const WCHAR *textString, const UINT16 *clusterMap, DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT32 textLength, const UINT16 *glyphIndices, const DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 glyphCount, IDWriteFontFace *fontFace, FLOAT fontEmSize, BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, const WCHAR *localeName, const DWRITE_TYPOGRAPHIC_FEATURES **features, const UINT32 *featureRangeLengths, UINT32 featureRanges, FLOAT *glyphAdvances, DWRITE_GLYPH_OFFSET *glyphOffsets) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGdiCompatibleGlyphPlacements(const WCHAR *textString, const UINT16 *clusterMap, DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT32 textLength, const UINT16 *glyphIndices, const DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 glyphCount, IDWriteFontFace *fontFace, FLOAT fontEmSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, const WCHAR *localeName, const DWRITE_TYPOGRAPHIC_FEATURES **features, const UINT32 *featureRangeLengths, UINT32 featureRanges, FLOAT *glyphAdvances, DWRITE_GLYPH_OFFSET *glyphOffsets) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteTextAnalyzer, 0xb7e6163e, 0x7f46, 0x43b4, 0x84, 0xb3, 0xe4, 0xe6, 0x24, 0x9c, 0x36, 0x5d)
#endif
#else
typedef struct IDWriteTextAnalyzerVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteTextAnalyzer *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteTextAnalyzer *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteTextAnalyzer *This);
  /* IDWriteTextAnalyzer */
  HRESULT (STDMETHODCALLTYPE *AnalyzeScript)(IDWriteTextAnalyzer *This, IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink);
  HRESULT (STDMETHODCALLTYPE *AnalyzeBidi)(IDWriteTextAnalyzer *This, IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink);
  HRESULT (STDMETHODCALLTYPE *AnalyzeNumberSubstitution)(IDWriteTextAnalyzer *This, IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink);
  HRESULT (STDMETHODCALLTYPE *AnalyzeLineBreakpoints)(IDWriteTextAnalyzer *This, IDWriteTextAnalysisSource *analysisSource, UINT32 textPosition, UINT32 textLength, IDWriteTextAnalysisSink *analysisSink);
  HRESULT (STDMETHODCALLTYPE *GetGlyphs)(IDWriteTextAnalyzer *This, const WCHAR *textString, UINT32 textLength, IDWriteFontFace *fontFace, BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, const WCHAR *localeName, IDWriteNumberSubstitution *numberSubstitution, const DWRITE_TYPOGRAPHIC_FEATURES **features, const UINT32 *featureRangeLengths, UINT32 featureRanges, UINT32 maxGlyphCount, UINT16 *clusterMap, DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT16 *glyphIndices, DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 *actualGlyphCount);
  HRESULT (STDMETHODCALLTYPE *GetGlyphPlacements)(IDWriteTextAnalyzer *This, const WCHAR *textString, const UINT16 *clusterMap, DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT32 textLength, const UINT16 *glyphIndices, const DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 glyphCount, IDWriteFontFace *fontFace, FLOAT fontEmSize, BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, const WCHAR *localeName, const DWRITE_TYPOGRAPHIC_FEATURES **features, const UINT32 *featureRangeLengths, UINT32 featureRanges, FLOAT *glyphAdvances, DWRITE_GLYPH_OFFSET *glyphOffsets);
  HRESULT (STDMETHODCALLTYPE *GetGdiCompatibleGlyphPlacements)(IDWriteTextAnalyzer *This, const WCHAR *textString, const UINT16 *clusterMap, DWRITE_SHAPING_TEXT_PROPERTIES *textProps, UINT32 textLength, const UINT16 *glyphIndices, const DWRITE_SHAPING_GLYPH_PROPERTIES *glyphProps, UINT32 glyphCount, IDWriteFontFace *fontFace, FLOAT fontEmSize, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, BOOL isSideways, BOOL isRightToLeft, const DWRITE_SCRIPT_ANALYSIS *scriptAnalysis, const WCHAR *localeName, const DWRITE_TYPOGRAPHIC_FEATURES **features, const UINT32 *featureRangeLengths, UINT32 featureRanges, FLOAT *glyphAdvances, DWRITE_GLYPH_OFFSET *glyphOffsets);
} IDWriteTextAnalyzerVtbl;
interface IDWriteTextAnalyzer {
  const IDWriteTextAnalyzerVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteTextAnalyzer_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteTextAnalyzer_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteTextAnalyzer_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteTextAnalyzer_AnalyzeScript(This, analysisSource, textPosition, textLength, analysisSink) (This)->lpVtbl->AnalyzeScript(This, analysisSource, textPosition, textLength, analysisSink)
#define IDWriteTextAnalyzer_AnalyzeBidi(This, analysisSource, textPosition, textLength, analysisSink) (This)->lpVtbl->AnalyzeBidi(This, analysisSource, textPosition, textLength, analysisSink)
#define IDWriteTextAnalyzer_AnalyzeNumberSubstitution(This, analysisSource, textPosition, textLength, analysisSink) (This)->lpVtbl->AnalyzeNumberSubstitution(This, analysisSource, textPosition, textLength, analysisSink)
#define IDWriteTextAnalyzer_AnalyzeLineBreakpoints(This, analysisSource, textPosition, textLength, analysisSink) (This)->lpVtbl->AnalyzeLineBreakpoints(This, analysisSource, textPosition, textLength, analysisSink)
#define IDWriteTextAnalyzer_GetGlyphs(This, textString, textLength, fontFace, isSideways, isRightToLeft, scriptAnalysis, localeName, numberSubstitution, features, featureRangeLengths, featureRanges, maxGlyphCount, clusterMap, textProps, glyphIndices, glyphProps, actualGlyphCount) (This)->lpVtbl->GetGlyphs(This, textString, textLength, fontFace, isSideways, isRightToLeft, scriptAnalysis, localeName, numberSubstitution, features, featureRangeLengths, featureRanges, maxGlyphCount, clusterMap, textProps, glyphIndices, glyphProps, actualGlyphCount)
#define IDWriteTextAnalyzer_GetGlyphPlacements(This, textString, clusterMap, textProps, textLength, glyphIndices, glyphProps, glyphCount, fontFace, fontEmSize, isSideways, isRightToLeft, scriptAnalysis, localeName, features, featureRangeLengths, featureRanges, glyphAdvances, glyphOffsets) (This)->lpVtbl->GetGlyphPlacements(This, textString, clusterMap, textProps, textLength, glyphIndices, glyphProps, glyphCount, fontFace, fontEmSize, isSideways, isRightToLeft, scriptAnalysis, localeName, features, featureRangeLengths, featureRanges, glyphAdvances, glyphOffsets)
#define IDWriteTextAnalyzer_GetGdiCompatibleGlyphPlacements(This, textString, clusterMap, textProps, textLength, glyphIndices, glyphProps, glyphCount, fontFace, fontEmSize, pixelsPerDip, transform, useGdiNatural, isSideways, isRightToLeft, scriptAnalysis, localeName, features, featureRangeLengths, featureRanges, glyphAdvances, glyphOffsets) (This)->lpVtbl->GetGdiCompatibleGlyphPlacements(This, textString, clusterMap, textProps, textLength, glyphIndices, glyphProps, glyphCount, fontFace, fontEmSize, pixelsPerDip, transform, useGdiNatural, isSideways, isRightToLeft, scriptAnalysis, localeName, features, featureRangeLengths, featureRanges, glyphAdvances, glyphOffsets)
#endif
#endif

/* IDWriteGlyphRunAnalysis */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteGlyphRunAnalysis : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetAlphaTextureBounds(DWRITE_TEXTURE_TYPE textureType, RECT *textureBounds) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateAlphaTexture(DWRITE_TEXTURE_TYPE textureType, const RECT *textureBounds, BYTE *alphaValues, UINT32 bufferSize) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetAlphaBlendParams(IDWriteRenderingParams *renderingParams, FLOAT *blendGamma, FLOAT *blendEnhancedContrast, FLOAT *blendClearTypeLevel) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteGlyphRunAnalysis, 0x7d97dbf7, 0xe085, 0x42d4, 0x81, 0xe3, 0x6a, 0x88, 0x3b, 0xde, 0xd1, 0x18)
#endif
#else
typedef struct IDWriteGlyphRunAnalysisVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteGlyphRunAnalysis *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteGlyphRunAnalysis *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteGlyphRunAnalysis *This);
  /* IDWriteGlyphRunAnalysis */
  HRESULT (STDMETHODCALLTYPE *GetAlphaTextureBounds)(IDWriteGlyphRunAnalysis *This, DWRITE_TEXTURE_TYPE textureType, RECT *textureBounds);
  HRESULT (STDMETHODCALLTYPE *CreateAlphaTexture)(IDWriteGlyphRunAnalysis *This, DWRITE_TEXTURE_TYPE textureType, const RECT *textureBounds, BYTE *alphaValues, UINT32 bufferSize);
  HRESULT (STDMETHODCALLTYPE *GetAlphaBlendParams)(IDWriteGlyphRunAnalysis *This, IDWriteRenderingParams *renderingParams, FLOAT *blendGamma, FLOAT *blendEnhancedContrast, FLOAT *blendClearTypeLevel);
} IDWriteGlyphRunAnalysisVtbl;
interface IDWriteGlyphRunAnalysis {
  const IDWriteGlyphRunAnalysisVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteGlyphRunAnalysis_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteGlyphRunAnalysis_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteGlyphRunAnalysis_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteGlyphRunAnalysis_GetAlphaTextureBounds(This, textureType, textureBounds) (This)->lpVtbl->GetAlphaTextureBounds(This, textureType, textureBounds)
#define IDWriteGlyphRunAnalysis_CreateAlphaTexture(This, textureType, textureBounds, alphaValues, bufferSize) (This)->lpVtbl->CreateAlphaTexture(This, textureType, textureBounds, alphaValues, bufferSize)
#define IDWriteGlyphRunAnalysis_GetAlphaBlendParams(This, renderingParams, blendGamma, blendEnhancedContrast, blendClearTypeLevel) (This)->lpVtbl->GetAlphaBlendParams(This, renderingParams, blendGamma, blendEnhancedContrast, blendClearTypeLevel)
#endif
#endif

/* IDWriteFactory */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IDWriteFactory : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetSystemFontCollection(IDWriteFontCollection **fontCollection, BOOL checkForUpdates = FALSE) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateCustomFontCollection(IDWriteFontCollectionLoader *collectionLoader, const void *collectionKey, UINT32 collectionKeySize, IDWriteFontCollection **fontCollection) = 0;
  virtual HRESULT STDMETHODCALLTYPE RegisterFontCollectionLoader(IDWriteFontCollectionLoader *fontCollectionLoader) = 0;
  virtual HRESULT STDMETHODCALLTYPE UnregisterFontCollectionLoader(IDWriteFontCollectionLoader *fontCollectionLoader) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateFontFileReference(const WCHAR *filePath, const FILETIME *lastWriteTime, IDWriteFontFile **fontFile) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateCustomFontFileReference(const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileLoader *fontFileLoader, IDWriteFontFile **fontFile) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateFontFace(DWRITE_FONT_FACE_TYPE fontFaceType, UINT32 numberOfFiles, IDWriteFontFile *const *fontFiles, UINT32 faceIndex, DWRITE_FONT_SIMULATIONS fontFaceSimulationFlags, IDWriteFontFace **fontFace) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateRenderingParams(IDWriteRenderingParams **renderingParams) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateMonitorRenderingParams(HMONITOR monitor, IDWriteRenderingParams **renderingParams) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateCustomRenderingParams(FLOAT gamma, FLOAT enhancedContrast, FLOAT clearTypeLevel, DWRITE_PIXEL_GEOMETRY pixelGeometry, DWRITE_RENDERING_MODE renderingMode, IDWriteRenderingParams **renderingParams) = 0;
  virtual HRESULT STDMETHODCALLTYPE RegisterFontFileLoader(IDWriteFontFileLoader *fontFileLoader) = 0;
  virtual HRESULT STDMETHODCALLTYPE UnregisterFontFileLoader(IDWriteFontFileLoader *fontFileLoader) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateTextFormat(const WCHAR *fontFamilyName, IDWriteFontCollection *fontCollection, DWRITE_FONT_WEIGHT fontWeight, DWRITE_FONT_STYLE fontStyle, DWRITE_FONT_STRETCH fontStretch, FLOAT fontSize, const WCHAR *localeName, IDWriteTextFormat **textFormat) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateTypography(IDWriteTypography **typography) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGdiInterop(IDWriteGdiInterop **gdiInterop) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateTextLayout(const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, FLOAT maxWidth, FLOAT maxHeight, IDWriteTextLayout **textLayout) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateGdiCompatibleTextLayout(const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, FLOAT layoutWidth, FLOAT layoutHeight, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, IDWriteTextLayout **textLayout) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateEllipsisTrimmingSign(IDWriteTextFormat *textFormat, IDWriteInlineObject **trimmingSign) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateTextAnalyzer(IDWriteTextAnalyzer **textAnalyzer) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateNumberSubstitution(DWRITE_NUMBER_SUBSTITUTION_METHOD substitutionMethod, const WCHAR *localeName, BOOL ignoreUserOverride, IDWriteNumberSubstitution **numberSubstitution) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateGlyphRunAnalysis(const DWRITE_GLYPH_RUN *glyphRun, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, DWRITE_RENDERING_MODE renderingMode, DWRITE_MEASURING_MODE measuringMode, FLOAT baselineOriginX, FLOAT baselineOriginY, IDWriteGlyphRunAnalysis **glyphRunAnalysis) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IDWriteFactory, 0xb859ee5a, 0xd838, 0x4b5b, 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48)
#endif
#else
typedef struct IDWriteFactoryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IDWriteFactory *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IDWriteFactory *This);
  ULONG (STDMETHODCALLTYPE *Release)(IDWriteFactory *This);
  /* IDWriteFactory */
  HRESULT (STDMETHODCALLTYPE *GetSystemFontCollection)(IDWriteFactory *This, IDWriteFontCollection **fontCollection, BOOL checkForUpdates);
  HRESULT (STDMETHODCALLTYPE *CreateCustomFontCollection)(IDWriteFactory *This, IDWriteFontCollectionLoader *collectionLoader, const void *collectionKey, UINT32 collectionKeySize, IDWriteFontCollection **fontCollection);
  HRESULT (STDMETHODCALLTYPE *RegisterFontCollectionLoader)(IDWriteFactory *This, IDWriteFontCollectionLoader *fontCollectionLoader);
  HRESULT (STDMETHODCALLTYPE *UnregisterFontCollectionLoader)(IDWriteFactory *This, IDWriteFontCollectionLoader *fontCollectionLoader);
  HRESULT (STDMETHODCALLTYPE *CreateFontFileReference)(IDWriteFactory *This, const WCHAR *filePath, const FILETIME *lastWriteTime, IDWriteFontFile **fontFile);
  HRESULT (STDMETHODCALLTYPE *CreateCustomFontFileReference)(IDWriteFactory *This, const void *fontFileReferenceKey, UINT32 fontFileReferenceKeySize, IDWriteFontFileLoader *fontFileLoader, IDWriteFontFile **fontFile);
  HRESULT (STDMETHODCALLTYPE *CreateFontFace)(IDWriteFactory *This, DWRITE_FONT_FACE_TYPE fontFaceType, UINT32 numberOfFiles, IDWriteFontFile *const *fontFiles, UINT32 faceIndex, DWRITE_FONT_SIMULATIONS fontFaceSimulationFlags, IDWriteFontFace **fontFace);
  HRESULT (STDMETHODCALLTYPE *CreateRenderingParams)(IDWriteFactory *This, IDWriteRenderingParams **renderingParams);
  HRESULT (STDMETHODCALLTYPE *CreateMonitorRenderingParams)(IDWriteFactory *This, HMONITOR monitor, IDWriteRenderingParams **renderingParams);
  HRESULT (STDMETHODCALLTYPE *CreateCustomRenderingParams)(IDWriteFactory *This, FLOAT gamma, FLOAT enhancedContrast, FLOAT clearTypeLevel, DWRITE_PIXEL_GEOMETRY pixelGeometry, DWRITE_RENDERING_MODE renderingMode, IDWriteRenderingParams **renderingParams);
  HRESULT (STDMETHODCALLTYPE *RegisterFontFileLoader)(IDWriteFactory *This, IDWriteFontFileLoader *fontFileLoader);
  HRESULT (STDMETHODCALLTYPE *UnregisterFontFileLoader)(IDWriteFactory *This, IDWriteFontFileLoader *fontFileLoader);
  HRESULT (STDMETHODCALLTYPE *CreateTextFormat)(IDWriteFactory *This, const WCHAR *fontFamilyName, IDWriteFontCollection *fontCollection, DWRITE_FONT_WEIGHT fontWeight, DWRITE_FONT_STYLE fontStyle, DWRITE_FONT_STRETCH fontStretch, FLOAT fontSize, const WCHAR *localeName, IDWriteTextFormat **textFormat);
  HRESULT (STDMETHODCALLTYPE *CreateTypography)(IDWriteFactory *This, IDWriteTypography **typography);
  HRESULT (STDMETHODCALLTYPE *GetGdiInterop)(IDWriteFactory *This, IDWriteGdiInterop **gdiInterop);
  HRESULT (STDMETHODCALLTYPE *CreateTextLayout)(IDWriteFactory *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, FLOAT maxWidth, FLOAT maxHeight, IDWriteTextLayout **textLayout);
  HRESULT (STDMETHODCALLTYPE *CreateGdiCompatibleTextLayout)(IDWriteFactory *This, const WCHAR *string, UINT32 stringLength, IDWriteTextFormat *textFormat, FLOAT layoutWidth, FLOAT layoutHeight, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, BOOL useGdiNatural, IDWriteTextLayout **textLayout);
  HRESULT (STDMETHODCALLTYPE *CreateEllipsisTrimmingSign)(IDWriteFactory *This, IDWriteTextFormat *textFormat, IDWriteInlineObject **trimmingSign);
  HRESULT (STDMETHODCALLTYPE *CreateTextAnalyzer)(IDWriteFactory *This, IDWriteTextAnalyzer **textAnalyzer);
  HRESULT (STDMETHODCALLTYPE *CreateNumberSubstitution)(IDWriteFactory *This, DWRITE_NUMBER_SUBSTITUTION_METHOD substitutionMethod, const WCHAR *localeName, BOOL ignoreUserOverride, IDWriteNumberSubstitution **numberSubstitution);
  HRESULT (STDMETHODCALLTYPE *CreateGlyphRunAnalysis)(IDWriteFactory *This, const DWRITE_GLYPH_RUN *glyphRun, FLOAT pixelsPerDip, const DWRITE_MATRIX *transform, DWRITE_RENDERING_MODE renderingMode, DWRITE_MEASURING_MODE measuringMode, FLOAT baselineOriginX, FLOAT baselineOriginY, IDWriteGlyphRunAnalysis **glyphRunAnalysis);
} IDWriteFactoryVtbl;
interface IDWriteFactory {
  const IDWriteFactoryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IDWriteFactory_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IDWriteFactory_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IDWriteFactory_Release(This) (This)->lpVtbl->Release(This)
#define IDWriteFactory_GetSystemFontCollection(This, fontCollection, checkForUpdates) (This)->lpVtbl->GetSystemFontCollection(This, fontCollection, checkForUpdates)
#define IDWriteFactory_CreateCustomFontCollection(This, collectionLoader, collectionKey, collectionKeySize, fontCollection) (This)->lpVtbl->CreateCustomFontCollection(This, collectionLoader, collectionKey, collectionKeySize, fontCollection)
#define IDWriteFactory_RegisterFontCollectionLoader(This, fontCollectionLoader) (This)->lpVtbl->RegisterFontCollectionLoader(This, fontCollectionLoader)
#define IDWriteFactory_UnregisterFontCollectionLoader(This, fontCollectionLoader) (This)->lpVtbl->UnregisterFontCollectionLoader(This, fontCollectionLoader)
#define IDWriteFactory_CreateFontFileReference(This, filePath, lastWriteTime, fontFile) (This)->lpVtbl->CreateFontFileReference(This, filePath, lastWriteTime, fontFile)
#define IDWriteFactory_CreateCustomFontFileReference(This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileLoader, fontFile) (This)->lpVtbl->CreateCustomFontFileReference(This, fontFileReferenceKey, fontFileReferenceKeySize, fontFileLoader, fontFile)
#define IDWriteFactory_CreateFontFace(This, fontFaceType, numberOfFiles, fontFiles, faceIndex, fontFaceSimulationFlags, fontFace) (This)->lpVtbl->CreateFontFace(This, fontFaceType, numberOfFiles, fontFiles, faceIndex, fontFaceSimulationFlags, fontFace)
#define IDWriteFactory_CreateRenderingParams(This, renderingParams) (This)->lpVtbl->CreateRenderingParams(This, renderingParams)
#define IDWriteFactory_CreateMonitorRenderingParams(This, monitor, renderingParams) (This)->lpVtbl->CreateMonitorRenderingParams(This, monitor, renderingParams)
#define IDWriteFactory_CreateCustomRenderingParams(This, gamma, enhancedContrast, clearTypeLevel, pixelGeometry, renderingMode, renderingParams) (This)->lpVtbl->CreateCustomRenderingParams(This, gamma, enhancedContrast, clearTypeLevel, pixelGeometry, renderingMode, renderingParams)
#define IDWriteFactory_RegisterFontFileLoader(This, fontFileLoader) (This)->lpVtbl->RegisterFontFileLoader(This, fontFileLoader)
#define IDWriteFactory_UnregisterFontFileLoader(This, fontFileLoader) (This)->lpVtbl->UnregisterFontFileLoader(This, fontFileLoader)
#define IDWriteFactory_CreateTextFormat(This, fontFamilyName, fontCollection, fontWeight, fontStyle, fontStretch, fontSize, localeName, textFormat) (This)->lpVtbl->CreateTextFormat(This, fontFamilyName, fontCollection, fontWeight, fontStyle, fontStretch, fontSize, localeName, textFormat)
#define IDWriteFactory_CreateTypography(This, typography) (This)->lpVtbl->CreateTypography(This, typography)
#define IDWriteFactory_GetGdiInterop(This, gdiInterop) (This)->lpVtbl->GetGdiInterop(This, gdiInterop)
#define IDWriteFactory_CreateTextLayout(This, string, stringLength, textFormat, maxWidth, maxHeight, textLayout) (This)->lpVtbl->CreateTextLayout(This, string, stringLength, textFormat, maxWidth, maxHeight, textLayout)
#define IDWriteFactory_CreateGdiCompatibleTextLayout(This, string, stringLength, textFormat, layoutWidth, layoutHeight, pixelsPerDip, transform, useGdiNatural, textLayout) (This)->lpVtbl->CreateGdiCompatibleTextLayout(This, string, stringLength, textFormat, layoutWidth, layoutHeight, pixelsPerDip, transform, useGdiNatural, textLayout)
#define IDWriteFactory_CreateEllipsisTrimmingSign(This, textFormat, trimmingSign) (This)->lpVtbl->CreateEllipsisTrimmingSign(This, textFormat, trimmingSign)
#define IDWriteFactory_CreateTextAnalyzer(This, textAnalyzer) (This)->lpVtbl->CreateTextAnalyzer(This, textAnalyzer)
#define IDWriteFactory_CreateNumberSubstitution(This, substitutionMethod, localeName, ignoreUserOverride, numberSubstitution) (This)->lpVtbl->CreateNumberSubstitution(This, substitutionMethod, localeName, ignoreUserOverride, numberSubstitution)
#define IDWriteFactory_CreateGlyphRunAnalysis(This, glyphRun, pixelsPerDip, transform, renderingMode, measuringMode, baselineOriginX, baselineOriginY, glyphRunAnalysis) (This)->lpVtbl->CreateGlyphRunAnalysis(This, glyphRun, pixelsPerDip, transform, renderingMode, measuringMode, baselineOriginX, baselineOriginY, glyphRunAnalysis)
#endif
#endif

/* END GENERATED INTERFACES */

#ifdef __cplusplus
extern "C" {
#endif

/* The function of dwrite.dll. On Windows, softgfx does not define this
 * name, so that a program can also link dwrite.dll: use
 * SgfxDWriteCreateFactory of sgfx_d2d.h. On the other systems,
 * libsgfx-d2d.a defines it. */
HRESULT WINAPI DWriteCreateFactory(DWRITE_FACTORY_TYPE factoryType, REFIID iid, IUnknown **factory);

#ifdef __cplusplus
}
#endif

#endif /* SGFX_DWRITE_H */
