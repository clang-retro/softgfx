/* dw_int.h - the internal interface of softgfx DirectWrite.
 *
 * The parts:
 * - ttf.c: the TrueType font engine.
 * - dwfont.c: font files, the local file loader, file streams, font
 *   faces and localized strings.
 * - dwcoll.c: font collections, families, fonts and font lists, and
 *   the system font collection.
 * - dwlayout.c: text formats, text layouts, typography and the
 *   ellipsis trimming sign.
 * - dwfactory.c: the factory, rendering parameters and number
 *   substitutions.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DW_INT_H
#define SGFX_DW_INT_H

#ifndef COBJMACROS
#define COBJMACROS
#endif
#include "../../include/dwrite.h"
#include "d2d_int.h"
#include "ttf.h"

/* Strings of UTF-16 units (WCHAR). */

/* Gives the length of a string (NULL gives 0). */
UINT32 dw_wlen(const WCHAR *s);
/* Gives a copy of a string in new memory (NULL for NULL or no memory). */
WCHAR *dw_wdup(const WCHAR *s);
/* Gives a copy of n units of a string with a 0 at the end. */
WCHAR *dw_wndup(const WCHAR *s, UINT32 n);
/* Compares two strings without case for the ASCII letters. Gives 0
 * when they are the same. */
int dw_wcasecmp(const WCHAR *a, const WCHAR *b);
/* Copies a string to a buffer of size units. Gives E_NOT_SUFFICIENT_BUFFER
 * (and an empty string) when it does not fit. */
HRESULT dw_wcopy(WCHAR *dst, UINT32 size, const WCHAR *src);
/* Makes a UTF-16 string from a char string (UTF-8 or ASCII). */
WCHAR *dw_from_utf8(const char *s);
/* Makes a path for fopen from a UTF-16 path (UTF-8 on Unix, the ANSI
 * code page on Windows). Free the result with free. */
char *dw_path_from_wide(const WCHAR *s);

/* The local font file loader of softgfx (a static object). Its keys
 * are UTF-16 paths with the 0 at the end. */
IDWriteFontFileLoader *dw_local_loader(void);
/* Makes a font file that the local loader reads. */
HRESULT dw_file_from_path(const WCHAR *path, IDWriteFontFile **out);
/* Makes a font file of font data in memory that is never freed. */
HRESULT dw_file_from_memory(const void *data, UINT32 size, IDWriteFontFile **out);
/* Makes a font file with a loader and a key. */
HRESULT dw_file_create(IDWriteFontFileLoader *loader, const void *key, UINT32 size, IDWriteFontFile **out);

/* A font face of softgfx. */
typedef struct dw_face dw_face;

/* Makes a font face from font files (only the first file is used). */
HRESULT dw_face_create(DWRITE_FONT_FACE_TYPE type, UINT32 nfiles, IDWriteFontFile *const *files, UINT32 index,
                       DWRITE_FONT_SIMULATIONS sims, IDWriteFontFace **out);
/* Gives the font face of softgfx of an interface, or NULL. */
dw_face *dw_face_impl(IDWriteFontFace *f);
/* Gives the TrueType face of a font face of softgfx. */
const ttf_face *dw_face_ttf(dw_face *f);
/* Gives the outline of a glyph in font units with y down, or NULL for
 * an empty glyph. The face keeps the path. */
const d2d_path *dw_face_glyph(dw_face *f, UINT16 glyph);
/* Gives the simulations of a face. */
DWRITE_FONT_SIMULATIONS dw_face_sims(dw_face *f);

/* Makes localized strings. Each entry is a locale and a string. */
HRESULT dw_strings_create(UINT32 n, const WCHAR *const *locales, const WCHAR *const *strings,
                          IDWriteLocalizedStrings **out);
/* Gives the locale name of a Windows language ID (for example "en-us"
 * for 0x409), or NULL when it is not known. */
const char *dw_locale_of_lang(unsigned lang);

/* Collections (dwcoll.c). */

/* Gives the system font collection (with a reference). */
HRESULT dw_system_collection(IDWriteFontCollection **out);
/* Makes a collection from the font files of an enumerator. */
HRESULT dw_collection_from_enum(IDWriteFontFileEnumerator *e, IDWriteFontCollection **out);
/* Gives the font of a family name in a collection (or in the system
 * collection when coll is NULL) that is nearest to the weight, the
 * stretch and the style. When the family is not there, it uses a
 * family of the system with similar glyphs. Gives a face with a
 * reference, or NULL when the system has no fonts. */
IDWriteFontFace *dw_match_face(IDWriteFontCollection *coll, const WCHAR *family, DWRITE_FONT_WEIGHT w,
                               DWRITE_FONT_STRETCH st, DWRITE_FONT_STYLE sy);
/* Gives a face of a fallback family of the system that has the glyph
 * of a code point, or NULL. The result has a reference. */
IDWriteFontFace *dw_fallback_face(UINT32 cp, DWRITE_FONT_WEIGHT w, DWRITE_FONT_STRETCH st,
                                  DWRITE_FONT_STYLE sy);

/* Text formats and layouts (dwlayout.c). */

/* The properties of a text format. */
typedef struct dw_format_props {
  WCHAR *family;
  IDWriteFontCollection *coll;
  DWRITE_FONT_WEIGHT weight;
  DWRITE_FONT_STYLE style;
  DWRITE_FONT_STRETCH stretch;
  FLOAT size;
  WCHAR *locale;
  DWRITE_TEXT_ALIGNMENT text_align;
  DWRITE_PARAGRAPH_ALIGNMENT para_align;
  DWRITE_WORD_WRAPPING wrap;
  DWRITE_READING_DIRECTION reading;
  DWRITE_FLOW_DIRECTION flow;
  FLOAT tab;
  DWRITE_TRIMMING trim;
  IDWriteInlineObject *sign;
  DWRITE_LINE_SPACING_METHOD spacing_method;
  FLOAT spacing, baseline;
} dw_format_props;

/* Makes a text format. */
HRESULT dw_format_create(const WCHAR *family, IDWriteFontCollection *coll, DWRITE_FONT_WEIGHT w,
                         DWRITE_FONT_STYLE sy, DWRITE_FONT_STRETCH st, FLOAT size, const WCHAR *locale,
                         IDWriteTextFormat **out);
/* Makes a text layout. ppd is the number of pixels for each DIP for a
 * GDI-compatible layout, or 0. */
HRESULT dw_layout_create(const WCHAR *s, UINT32 len, IDWriteTextFormat *fmt, FLOAT w, FLOAT h, FLOAT ppd,
                         IDWriteTextLayout **out);
/* Makes a typography object. */
HRESULT dw_typography_create(IDWriteTypography **out);
/* Makes the ellipsis trimming sign of a text format. */
HRESULT dw_ellipsis_create(IDWriteTextFormat *fmt, IDWriteInlineObject **out);

/* The factory (dwfactory.c). */

/* Makes rendering parameters. */
HRESULT dw_params_create(FLOAT gamma, FLOAT contrast, FLOAT cleartype, DWRITE_PIXEL_GEOMETRY geom,
                         DWRITE_RENDERING_MODE mode, IDWriteRenderingParams **out);
/* Gives a factory of softgfx DirectWrite for the internal use of
 * Direct2D (DrawText). The factory has no reference for the caller. */
IDWriteFactory *dw_internal_factory(void);

#ifndef E_NOT_SUFFICIENT_BUFFER
#define E_NOT_SUFFICIENT_BUFFER ((HRESULT)0x8007007AL)
#endif
#ifndef E_UNEXPECTED
#define E_UNEXPECTED ((HRESULT)0x8000FFFFL)
#endif

#endif /* SGFX_DW_INT_H */
