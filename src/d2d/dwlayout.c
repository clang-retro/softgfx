/* dwlayout.c - text formats, text layouts, typography and the ellipsis
 * trimming sign of softgfx DirectWrite.
 *
 * The layout is simple: each character (or surrogate pair) is one
 * cluster with one glyph. There is no shaping (no ligatures, no
 * kerning, no complex scripts) and no bidirectional reordering. The
 * layout breaks lines after white space, after hyphens and between
 * ideographs, and in a word that is wider than the line. A character
 * that the font does not have comes from a fallback font of the system.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "dw_int.h"

static const IDWriteTextFormatVtbl dwformat_vtbl;
static const IDWriteTextLayoutVtbl dwlayout_vtbl;
static const IDWriteTypographyVtbl dwtypo_vtbl;
static const IDWriteInlineObjectVtbl dwinline_vtbl;

/* Format properties. */

/* An empty UTF-16 string. */
static const WCHAR dw_empty_w[1] = {0};

/* Sets the properties of a new format. */
static HRESULT props_init(dw_format_props *p, const WCHAR *family, IDWriteFontCollection *coll,
                          DWRITE_FONT_WEIGHT w, DWRITE_FONT_STYLE sy, DWRITE_FONT_STRETCH st, FLOAT size,
                          const WCHAR *locale) {
  memset(p, 0, sizeof(*p));
  p->family = dw_wdup(family);
  p->locale = dw_wdup(locale ? locale : dw_empty_w);
  if (!p->family || !p->locale) {
    free(p->family);
    free(p->locale);
    return E_OUTOFMEMORY;
  }
  p->coll = coll;
  if (coll)
    IDWriteFontCollection_AddRef(coll);
  p->weight = w;
  p->style = sy;
  p->stretch = st;
  p->size = size;
  p->tab = 4.0f * size;
  return S_OK;
}

/* Frees the properties of a format. */
static void props_free(dw_format_props *p) {
  free(p->family);
  free(p->locale);
  if (p->coll)
    IDWriteFontCollection_Release(p->coll);
  if (p->sign)
    IDWriteInlineObject_Release(p->sign);
  memset(p, 0, sizeof(*p));
}

/* Gives the properties of a text format of softgfx, or NULL. */
static const dw_format_props *format_props(IDWriteTextFormat *f);

/* Reads the properties of any text format (of softgfx or not). */
static HRESULT props_from_format(dw_format_props *p, IDWriteTextFormat *f) {
  const dw_format_props *q = format_props(f);
  memset(p, 0, sizeof(*p));
  if (q) {
    *p = *q;
    p->family = dw_wdup(q->family);
    p->locale = dw_wdup(q->locale);
    if (!p->family || !p->locale) {
      free(p->family);
      free(p->locale);
      return E_OUTOFMEMORY;
    }
    if (p->coll)
      IDWriteFontCollection_AddRef(p->coll);
    if (p->sign)
      IDWriteInlineObject_AddRef(p->sign);
    return S_OK;
  }
  {
    UINT32 n = IDWriteTextFormat_GetFontFamilyNameLength(f) + 1, m = IDWriteTextFormat_GetLocaleNameLength(f) + 1;
    p->family = (WCHAR *)calloc(n, sizeof(WCHAR));
    p->locale = (WCHAR *)calloc(m, sizeof(WCHAR));
    if (!p->family || !p->locale) {
      free(p->family);
      free(p->locale);
      return E_OUTOFMEMORY;
    }
    IDWriteTextFormat_GetFontFamilyName(f, p->family, n);
    IDWriteTextFormat_GetLocaleName(f, p->locale, m);
    if (FAILED(IDWriteTextFormat_GetFontCollection(f, &p->coll)))
      p->coll = NULL;
    p->weight = IDWriteTextFormat_GetFontWeight(f);
    p->style = IDWriteTextFormat_GetFontStyle(f);
    p->stretch = IDWriteTextFormat_GetFontStretch(f);
    p->size = IDWriteTextFormat_GetFontSize(f);
    p->text_align = IDWriteTextFormat_GetTextAlignment(f);
    p->para_align = IDWriteTextFormat_GetParagraphAlignment(f);
    p->wrap = IDWriteTextFormat_GetWordWrapping(f);
    p->reading = IDWriteTextFormat_GetReadingDirection(f);
    p->flow = IDWriteTextFormat_GetFlowDirection(f);
    p->tab = IDWriteTextFormat_GetIncrementalTabStop(f);
    if (FAILED(IDWriteTextFormat_GetTrimming(f, &p->trim, &p->sign))) {
      memset(&p->trim, 0, sizeof(p->trim));
      p->sign = NULL;
    }
    if (FAILED(IDWriteTextFormat_GetLineSpacing(f, &p->spacing_method, &p->spacing, &p->baseline)))
      p->spacing_method = DWRITE_LINE_SPACING_METHOD_DEFAULT;
  }
  return S_OK;
}

/* The setters and getters of the format properties. The text format
 * and the text layout use them. */

/* Sets the text alignment. */
static HRESULT p_set_text_align(dw_format_props *p, DWRITE_TEXT_ALIGNMENT v) {
  if ((unsigned)v > DWRITE_TEXT_ALIGNMENT_CENTER)
    return E_INVALIDARG;
  p->text_align = v;
  return S_OK;
}

/* Sets the paragraph alignment. */
static HRESULT p_set_para_align(dw_format_props *p, DWRITE_PARAGRAPH_ALIGNMENT v) {
  if ((unsigned)v > DWRITE_PARAGRAPH_ALIGNMENT_CENTER)
    return E_INVALIDARG;
  p->para_align = v;
  return S_OK;
}

/* Sets the word wrapping. */
static HRESULT p_set_wrap(dw_format_props *p, DWRITE_WORD_WRAPPING v) {
  if ((unsigned)v > DWRITE_WORD_WRAPPING_NO_WRAP)
    return E_INVALIDARG;
  p->wrap = v;
  return S_OK;
}

/* Sets the reading direction. */
static HRESULT p_set_reading(dw_format_props *p, DWRITE_READING_DIRECTION v) {
  if ((unsigned)v > DWRITE_READING_DIRECTION_RIGHT_TO_LEFT)
    return E_INVALIDARG;
  p->reading = v;
  return S_OK;
}

/* Sets the flow direction. */
static HRESULT p_set_flow(dw_format_props *p, DWRITE_FLOW_DIRECTION v) {
  if ((unsigned)v > DWRITE_FLOW_DIRECTION_TOP_TO_BOTTOM)
    return E_INVALIDARG;
  p->flow = v;
  return S_OK;
}

/* Sets the incremental tab stop. */
static HRESULT p_set_tab(dw_format_props *p, FLOAT v) {
  if (!(v > 0))
    return E_INVALIDARG;
  p->tab = v;
  return S_OK;
}

/* Sets the trimming. */
static HRESULT p_set_trimming(dw_format_props *p, const DWRITE_TRIMMING *t, IDWriteInlineObject *sign) {
  if (!t || (unsigned)t->granularity > DWRITE_TRIMMING_GRANULARITY_WORD)
    return E_INVALIDARG;
  p->trim = *t;
  if (sign)
    IDWriteInlineObject_AddRef(sign);
  if (p->sign)
    IDWriteInlineObject_Release(p->sign);
  p->sign = sign;
  return S_OK;
}

/* Sets the line spacing. */
static HRESULT p_set_spacing(dw_format_props *p, DWRITE_LINE_SPACING_METHOD m, FLOAT spacing, FLOAT baseline) {
  if ((unsigned)m > DWRITE_LINE_SPACING_METHOD_UNIFORM || spacing < 0 || baseline < 0)
    return E_INVALIDARG;
  p->spacing_method = m;
  p->spacing = spacing;
  p->baseline = baseline;
  return S_OK;
}

/* Gives the trimming. */
static HRESULT p_get_trimming(const dw_format_props *p, DWRITE_TRIMMING *t, IDWriteInlineObject **sign) {
  if (!t || !sign)
    return E_INVALIDARG;
  *t = p->trim;
  *sign = p->sign;
  if (p->sign)
    IDWriteInlineObject_AddRef(p->sign);
  return S_OK;
}

/* Gives the line spacing. */
static HRESULT p_get_spacing(const dw_format_props *p, DWRITE_LINE_SPACING_METHOD *m, FLOAT *spacing,
                             FLOAT *baseline) {
  if (!m || !spacing || !baseline)
    return E_INVALIDARG;
  *m = p->spacing_method;
  *spacing = p->spacing;
  *baseline = p->baseline;
  return S_OK;
}

/* Gives the font collection (the system collection when there is none). */
static HRESULT p_get_collection(const dw_format_props *p, IDWriteFontCollection **c) {
  if (!c)
    return E_INVALIDARG;
  if (p->coll) {
    *c = p->coll;
    IDWriteFontCollection_AddRef(p->coll);
    return S_OK;
  }
  return dw_system_collection(c);
}

/* Text formats. */

/* A text format. */
typedef struct dw_format {
  const IDWriteTextFormatVtbl *lpVtbl;
  LONG ref;
  dw_format_props p;
} dw_format;

/* Makes a text format. */
HRESULT dw_format_create(const WCHAR *family, IDWriteFontCollection *coll, DWRITE_FONT_WEIGHT w,
                         DWRITE_FONT_STYLE sy, DWRITE_FONT_STRETCH st, FLOAT size, const WCHAR *locale,
                         IDWriteTextFormat **out) {
  dw_format *f;
  HRESULT hr;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!family || !(size > 0) || (unsigned)sy > DWRITE_FONT_STYLE_ITALIC || (int)w < 1 || (int)w > 999 ||
      (int)st < 1 || (int)st > 9)
    return E_INVALIDARG;
  f = (dw_format *)calloc(1, sizeof(*f));
  if (!f)
    return E_OUTOFMEMORY;
  hr = props_init(&f->p, family, coll, w, sy, st, size, locale);
  if (FAILED(hr)) {
    free(f);
    return hr;
  }
  f->lpVtbl = &dwformat_vtbl;
  f->ref = 1;
  *out = (IDWriteTextFormat *)f;
  return S_OK;
}

/* A text layout (defined below). */
typedef struct dw_layout dw_layout;

/* Gives the properties of a format of softgfx. */
static const dw_format_props *format_props(IDWriteTextFormat *f);

/* Gives the interfaces of a format. */
static HRESULT tf_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteTextFormat, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_format *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG tf_AddRef(IUnknown *This) {
  return (ULONG)++((dw_format *)This)->ref;
}

/* Removes a reference; frees the format at 0. */
static ULONG tf_Release(IUnknown *This) {
  dw_format *f = (dw_format *)This;
  LONG r = --f->ref;
  if (r == 0) {
    props_free(&f->p);
    free(f);
  }
  return (ULONG)r;
}

#define FP(This) (&((dw_format *)(This))->p)

/* Sets the text alignment. */
static HRESULT tf_SetTextAlignment(IDWriteTextFormat *This, DWRITE_TEXT_ALIGNMENT v) {
  return p_set_text_align(FP(This), v);
}

/* Sets the paragraph alignment. */
static HRESULT tf_SetParagraphAlignment(IDWriteTextFormat *This, DWRITE_PARAGRAPH_ALIGNMENT v) {
  return p_set_para_align(FP(This), v);
}

/* Sets the word wrapping. */
static HRESULT tf_SetWordWrapping(IDWriteTextFormat *This, DWRITE_WORD_WRAPPING v) {
  return p_set_wrap(FP(This), v);
}

/* Sets the reading direction. */
static HRESULT tf_SetReadingDirection(IDWriteTextFormat *This, DWRITE_READING_DIRECTION v) {
  return p_set_reading(FP(This), v);
}

/* Sets the flow direction. */
static HRESULT tf_SetFlowDirection(IDWriteTextFormat *This, DWRITE_FLOW_DIRECTION v) {
  return p_set_flow(FP(This), v);
}

/* Sets the incremental tab stop. */
static HRESULT tf_SetIncrementalTabStop(IDWriteTextFormat *This, FLOAT v) {
  return p_set_tab(FP(This), v);
}

/* Sets the trimming. */
static HRESULT tf_SetTrimming(IDWriteTextFormat *This, const DWRITE_TRIMMING *t, IDWriteInlineObject *sign) {
  return p_set_trimming(FP(This), t, sign);
}

/* Sets the line spacing. */
static HRESULT tf_SetLineSpacing(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD m, FLOAT s, FLOAT b) {
  return p_set_spacing(FP(This), m, s, b);
}

/* Gives the text alignment. */
static DWRITE_TEXT_ALIGNMENT tf_GetTextAlignment(IDWriteTextFormat *This) {
  return FP(This)->text_align;
}

/* Gives the paragraph alignment. */
static DWRITE_PARAGRAPH_ALIGNMENT tf_GetParagraphAlignment(IDWriteTextFormat *This) {
  return FP(This)->para_align;
}

/* Gives the word wrapping. */
static DWRITE_WORD_WRAPPING tf_GetWordWrapping(IDWriteTextFormat *This) {
  return FP(This)->wrap;
}

/* Gives the reading direction. */
static DWRITE_READING_DIRECTION tf_GetReadingDirection(IDWriteTextFormat *This) {
  return FP(This)->reading;
}

/* Gives the flow direction. */
static DWRITE_FLOW_DIRECTION tf_GetFlowDirection(IDWriteTextFormat *This) {
  return FP(This)->flow;
}

/* Gives the incremental tab stop. */
static FLOAT tf_GetIncrementalTabStop(IDWriteTextFormat *This) {
  return FP(This)->tab;
}

/* Gives the trimming. */
static HRESULT tf_GetTrimming(IDWriteTextFormat *This, DWRITE_TRIMMING *t, IDWriteInlineObject **sign) {
  return p_get_trimming(FP(This), t, sign);
}

/* Gives the line spacing. */
static HRESULT tf_GetLineSpacing(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD *m, FLOAT *s, FLOAT *b) {
  return p_get_spacing(FP(This), m, s, b);
}

/* Gives the font collection. */
static HRESULT tf_GetFontCollection(IDWriteTextFormat *This, IDWriteFontCollection **c) {
  return p_get_collection(FP(This), c);
}

/* Gives the length of the family name. */
static UINT32 tf_GetFontFamilyNameLength(IDWriteTextFormat *This) {
  return dw_wlen(FP(This)->family);
}

/* Gives the family name. */
static HRESULT tf_GetFontFamilyName(IDWriteTextFormat *This, WCHAR *buf, UINT32 size) {
  return dw_wcopy(buf, size, FP(This)->family);
}

/* Gives the weight. */
static DWRITE_FONT_WEIGHT tf_GetFontWeight(IDWriteTextFormat *This) {
  return FP(This)->weight;
}

/* Gives the style. */
static DWRITE_FONT_STYLE tf_GetFontStyle(IDWriteTextFormat *This) {
  return FP(This)->style;
}

/* Gives the stretch. */
static DWRITE_FONT_STRETCH tf_GetFontStretch(IDWriteTextFormat *This) {
  return FP(This)->stretch;
}

/* Gives the size. */
static FLOAT tf_GetFontSize(IDWriteTextFormat *This) {
  return FP(This)->size;
}

/* Gives the length of the locale name. */
static UINT32 tf_GetLocaleNameLength(IDWriteTextFormat *This) {
  return dw_wlen(FP(This)->locale);
}

/* Gives the locale name. */
static HRESULT tf_GetLocaleName(IDWriteTextFormat *This, WCHAR *buf, UINT32 size) {
  return dw_wcopy(buf, size, FP(This)->locale);
}

/* Text layouts. */

/* The properties of one character of a layout. */
typedef struct dw_attr {
  const WCHAR *family;
  const WCHAR *locale;
  IDWriteFontCollection *coll;
  DWRITE_FONT_WEIGHT weight;
  DWRITE_FONT_STYLE style;
  DWRITE_FONT_STRETCH stretch;
  FLOAT size;
  BOOL underline, strike;
  IUnknown *effect;
  IDWriteInlineObject *inl;
  IDWriteTypography *typo;
} dw_attr;

/* The kinds of clusters. */
enum { CL_TEXT, CL_SPACE, CL_NEWLINE, CL_TAB, CL_INLINE, CL_ZERO };

/* A cluster: one character (or a surrogate pair, or an inline object). */
typedef struct dw_cluster {
  UINT32 pos, len;
  UINT32 cp;
  float width;
  int face; /* the index in the faces of the layout, or -1 */
  UINT16 glyph;
  unsigned char kind;
  unsigned char brk; /* 1 when a line can break after the cluster */
} dw_cluster;

/* A line of a layout. */
typedef struct dw_line {
  UINT32 first, count; /* clusters */
  UINT32 shown;        /* the clusters that are drawn (after trimming) */
  float x, y, width, full_width, height, baseline;
  UINT32 length, trailing, newline;
  int trimmed, hidden;
  float sign_x;
} dw_line;

/* A font face of a layout and the properties that selected it. */
typedef struct dw_lface {
  const WCHAR *family;
  IDWriteFontCollection *coll;
  DWRITE_FONT_WEIGHT weight;
  DWRITE_FONT_STYLE style;
  DWRITE_FONT_STRETCH stretch;
  UINT32 fallback_cp; /* 0 for a face of a family; else a fallback face */
  IDWriteFontFace *face;
  DWRITE_FONT_METRICS m;
} dw_lface;

struct dw_layout {
  const IDWriteTextLayoutVtbl *lpVtbl;
  LONG ref;
  dw_format_props p;
  WCHAR *text;
  UINT32 len;
  FLOAT maxw, maxh;
  FLOAT ppd; /* pixels for each DIP for a GDI-compatible layout, or 0 */
  dw_attr *attr;
  dw_attr def; /* the properties of the format */
  /* Objects and strings that the attributes use, freed at the end. */
  IUnknown **keep;
  UINT32 nkeep, capkeep;
  WCHAR **strs;
  UINT32 nstrs, capstrs;
  /* The result of the layout. */
  int dirty;
  dw_cluster *cl;
  UINT32 ncl;
  dw_line *lines;
  UINT32 nline;
  dw_lface *faces;
  UINT32 nface, capface;
  float top, total_height;
};

/* Gives the properties of a format of softgfx (a format or a layout). */
static const dw_format_props *format_props(IDWriteTextFormat *f) {
  if (!f)
    return NULL;
  if (((dw_format *)f)->lpVtbl == &dwformat_vtbl)
    return &((dw_format *)f)->p;
  if (((dw_layout *)f)->lpVtbl == &dwlayout_vtbl)
    return &((dw_layout *)f)->p;
  return NULL;
}

/* Keeps a reference to an object for the life of the layout. */
static int keep_object(dw_layout *l, IUnknown *o) {
  if (!o)
    return 1;
  if (l->nkeep == l->capkeep) {
    UINT32 cap = l->capkeep ? l->capkeep * 2 : 8;
    IUnknown **n = (IUnknown **)realloc(l->keep, cap * sizeof(IUnknown *));
    if (!n)
      return 0;
    l->keep = n;
    l->capkeep = cap;
  }
  o->lpVtbl->AddRef(o);
  l->keep[l->nkeep++] = o;
  return 1;
}

/* Keeps a copy of a string for the life of the layout. */
static const WCHAR *keep_string(dw_layout *l, const WCHAR *s) {
  WCHAR *d;
  UINT32 i;
  for (i = 0; i < l->nstrs; i++)
    if (!dw_wcasecmp(l->strs[i], s) && dw_wlen(l->strs[i]) == dw_wlen(s))
      return l->strs[i];
  if (l->nstrs == l->capstrs) {
    UINT32 cap = l->capstrs ? l->capstrs * 2 : 8;
    WCHAR **n = (WCHAR **)realloc(l->strs, cap * sizeof(WCHAR *));
    if (!n)
      return NULL;
    l->strs = n;
    l->capstrs = cap;
  }
  d = dw_wdup(s);
  if (!d)
    return NULL;
  l->strs[l->nstrs++] = d;
  return d;
}

/* Frees the result of the layout. */
static void layout_clear(dw_layout *l) {
  UINT32 i;
  free(l->cl);
  free(l->lines);
  for (i = 0; i < l->nface; i++)
    IDWriteFontFace_Release(l->faces[i].face);
  free(l->faces);
  l->cl = NULL;
  l->lines = NULL;
  l->faces = NULL;
  l->ncl = l->nline = l->nface = l->capface = 0;
  l->dirty = 1;
}

/* Gives the index of the face for a cluster with attributes a, or -1.
 * cp is the code point (0 for the face of the family). */
static int layout_face(dw_layout *l, const dw_attr *a, UINT32 cp) {
  UINT32 i;
  IDWriteFontFace *face;
  dw_lface *f;
  for (i = 0; i < l->nface; i++) {
    f = &l->faces[i];
    if (f->family == a->family && f->coll == a->coll && f->weight == a->weight && f->style == a->style &&
        f->stretch == a->stretch && f->fallback_cp == cp)
      return (int)i;
  }
  face = cp ? dw_fallback_face(cp, a->weight, a->stretch, a->style)
            : dw_match_face(a->coll, a->family, a->weight, a->stretch, a->style);
  if (!face)
    return -1;
  if (l->nface == l->capface) {
    UINT32 cap = l->capface ? l->capface * 2 : 4;
    dw_lface *n = (dw_lface *)realloc(l->faces, cap * sizeof(dw_lface));
    if (!n) {
      IDWriteFontFace_Release(face);
      return -1;
    }
    l->faces = n;
    l->capface = cap;
  }
  f = &l->faces[l->nface];
  f->family = a->family;
  f->coll = a->coll;
  f->weight = a->weight;
  f->style = a->style;
  f->stretch = a->stretch;
  f->fallback_cp = cp;
  f->face = face;
  IDWriteFontFace_GetMetrics(face, &f->m);
  if (!f->m.designUnitsPerEm)
    f->m.designUnitsPerEm = 1000;
  return (int)l->nface++;
}

/* Gives the scale from font units to DIPs. */
static float face_scale(const dw_layout *l, int face, float size) {
  return face >= 0 ? size / l->faces[face].m.designUnitsPerEm : 0;
}

/* Rounds a length to whole pixels in a GDI-compatible layout. */
static float snap(const dw_layout *l, float v) {
  if (l->ppd <= 0)
    return v;
  return (float)floor(v * l->ppd + 0.5) / l->ppd;
}

/* Tells if a code point is white space where a line can break. */
static int is_space(UINT32 c) {
  return c == ' ' || c == 0x1680 || (c >= 0x2000 && c <= 0x200A && c != 0x2007) || c == 0x205F || c == 0x3000;
}

/* Tells if a code point is an ideograph or a kana (a line can break
 * before and after it). */
static int is_ideograph(UINT32 c) {
  return (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF) ||
         (c >= 0xFF00 && c <= 0xFFEF) || (c >= 0x20000 && c <= 0x2FFFF);
}

/* Tells if a code point has no glyph and no width. */
static int is_zero_width(UINT32 c) {
  return c < 0x20 || c == 0x7F || (c >= 0x200B && c <= 0x200F) || c == 0x2060 || c == 0xFEFF || c == 0xAD;
}

/* Adds a cluster. */
static dw_cluster *add_cluster(dw_layout *l, UINT32 *cap) {
  if (l->ncl == *cap) {
    UINT32 c = *cap ? *cap * 2 : 64;
    dw_cluster *n = (dw_cluster *)realloc(l->cl, c * sizeof(dw_cluster));
    if (!n)
      return NULL;
    l->cl = n;
    *cap = c;
  }
  memset(&l->cl[l->ncl], 0, sizeof(dw_cluster));
  return &l->cl[l->ncl++];
}

/* Makes the clusters of the text: their glyphs and their widths. */
static int make_clusters(dw_layout *l) {
  UINT32 i = 0, cap = 0;
  while (i < l->len) {
    const dw_attr *a = &l->attr[i];
    dw_cluster *c = add_cluster(l, &cap);
    UINT32 cp = l->text[i];
    if (!c)
      return 0;
    c->pos = i;
    c->len = 1;
    c->face = -1;
    if (a->inl) {
      DWRITE_INLINE_OBJECT_METRICS im;
      while (i + c->len < l->len && l->attr[i + c->len].inl == a->inl)
        c->len++;
      c->kind = CL_INLINE;
      memset(&im, 0, sizeof(im));
      IDWriteInlineObject_GetMetrics(a->inl, &im);
      c->width = im.width;
      c->brk = 1;
      i += c->len;
      continue;
    }
    if (cp >= 0xD800 && cp < 0xDC00 && i + 1 < l->len && l->text[i + 1] >= 0xDC00 && l->text[i + 1] < 0xE000) {
      cp = 0x10000 + ((cp - 0xD800) << 10) + (l->text[i + 1] - 0xDC00u);
      c->len = 2;
    }
    c->cp = cp;
    if (cp == '\r' && i + 1 < l->len && l->text[i + 1] == '\n') {
      c->len = 2;
      c->kind = CL_NEWLINE;
    } else if (cp == '\r' || cp == '\n' || cp == 0x0B || cp == 0x0C || cp == 0x85 || cp == 0x2028 || cp == 0x2029)
      c->kind = CL_NEWLINE;
    else if (cp == '\t')
      c->kind = CL_TAB;
    else if (is_space(cp))
      c->kind = CL_SPACE;
    else if (is_zero_width(cp))
      c->kind = CL_ZERO;
    else
      c->kind = CL_TEXT;
    c->face = layout_face(l, a, 0);
    if (c->face >= 0 && c->kind != CL_NEWLINE && c->kind != CL_ZERO) {
      IDWriteFontFace *face = l->faces[c->face].face;
      UINT32 q = c->kind == CL_TAB ? ' ' : cp;
      UINT16 g = 0;
      DWRITE_GLYPH_METRICS gm;
      IDWriteFontFace_GetGlyphIndices(face, &q, 1, &g);
      if (!g && c->kind == CL_TEXT) {
        int fb = layout_face(l, a, cp);
        if (fb >= 0) {
          c->face = fb;
          face = l->faces[fb].face;
          IDWriteFontFace_GetGlyphIndices(face, &q, 1, &g);
        }
      }
      c->glyph = g;
      memset(&gm, 0, sizeof(gm));
      if (SUCCEEDED(IDWriteFontFace_GetDesignGlyphMetrics(face, &g, 1, &gm, FALSE)))
        c->width = snap(l, (float)gm.advanceWidth * face_scale(l, c->face, a->size));
    }
    i += c->len;
  }
  /* The break opportunities. */
  for (i = 0; i < l->ncl; i++) {
    dw_cluster *c = &l->cl[i], *n = i + 1 < l->ncl ? &l->cl[i + 1] : NULL;
    if (c->kind == CL_NEWLINE || c->kind == CL_INLINE)
      c->brk = 1;
    else if (!n)
      c->brk = 1;
    else if ((c->kind == CL_SPACE || c->kind == CL_TAB) && n->kind != CL_SPACE && n->kind != CL_TAB)
      c->brk = 1;
    else if (c->cp == 0x200B)
      c->brk = 1;
    else if ((c->cp == '-' || c->cp == 0x2010) && n->kind == CL_TEXT && i > 0 && l->cl[i - 1].kind == CL_TEXT)
      c->brk = 1;
    else if (c->kind == CL_TEXT && n->kind == CL_TEXT && (is_ideograph(c->cp) || is_ideograph(n->cp)))
      c->brk = 1;
    else if (n->kind == CL_INLINE)
      c->brk = 1;
  }
  return 1;
}

/* Gives the width of a cluster at a position x from the line start. */
static float cluster_width(const dw_layout *l, const dw_cluster *c, float x) {
  if (c->kind == CL_TAB) {
    float t = l->p.tab > 0 ? l->p.tab : 1;
    return (float)(floor(x / t + 1e-4) + 1) * t - x;
  }
  return c->width;
}

/* Adds a line. */
static dw_line *add_line(dw_layout *l, UINT32 *cap) {
  if (l->nline == *cap) {
    UINT32 c = *cap ? *cap * 2 : 8;
    dw_line *n = (dw_line *)realloc(l->lines, c * sizeof(dw_line));
    if (!n)
      return NULL;
    l->lines = n;
    *cap = c;
  }
  memset(&l->lines[l->nline], 0, sizeof(dw_line));
  return &l->lines[l->nline++];
}

/* Gives the ascent, the descent and the line gap of a cluster. */
static void cluster_vmetrics(dw_layout *l, const dw_cluster *c, float *asc, float *desc, float *gap) {
  const dw_attr *a = &l->attr[c->pos < l->len ? c->pos : 0];
  *asc = *desc = *gap = 0;
  if (c->kind == CL_INLINE) {
    DWRITE_INLINE_OBJECT_METRICS im;
    memset(&im, 0, sizeof(im));
    IDWriteInlineObject_GetMetrics(a->inl, &im);
    *asc = im.baseline;
    *desc = im.height - im.baseline;
    return;
  }
  if (c->face >= 0) {
    const DWRITE_FONT_METRICS *m = &l->faces[c->face].m;
    float s = face_scale(l, c->face, a->size);
    *asc = snap(l, m->ascent * s);
    *desc = snap(l, m->descent * s);
    *gap = snap(l, m->lineGap * s);
  }
}

/* Sets the height and the baseline of a line from its clusters. dflt is
 * a cluster for the metrics of an empty line. */
static void line_vmetrics(dw_layout *l, dw_line *ln, const dw_cluster *dflt) {
  float asc = 0, desc = 0, gap = 0, a, d, g;
  UINT32 k;
  int any = 0;
  for (k = 0; k < ln->count; k++) {
    const dw_cluster *c = &l->cl[ln->first + k];
    if (c->kind == CL_NEWLINE && ln->count > 1)
      continue;
    cluster_vmetrics(l, c, &a, &d, &g);
    if (a > asc)
      asc = a;
    if (d > desc)
      desc = d;
    if (g > gap)
      gap = g;
    any = 1;
  }
  if (!any && dflt) {
    cluster_vmetrics(l, dflt, &asc, &desc, &gap);
  }
  if (l->p.spacing_method == DWRITE_LINE_SPACING_METHOD_UNIFORM) {
    ln->height = l->p.spacing;
    ln->baseline = l->p.baseline;
  } else {
    ln->height = asc + desc + gap;
    ln->baseline = asc;
  }
}

/* Gives the widths of the clusters of a line: with and without the
 * white space at the end. */
static void line_widths(dw_layout *l, dw_line *ln, UINT32 count) {
  float x = 0, w = 0;
  UINT32 k, trail = 0;
  for (k = 0; k < count; k++) {
    const dw_cluster *c = &l->cl[ln->first + k];
    x += cluster_width(l, c, x);
    if (c->kind == CL_SPACE || c->kind == CL_TAB || c->kind == CL_NEWLINE || c->kind == CL_ZERO)
      trail += c->kind == CL_NEWLINE ? 0 : c->len;
    else {
      w = x;
      trail = 0;
    }
  }
  ln->width = w;
  ln->full_width = x;
  ln->trailing = trail;
}

/* Gives the width of the trimming sign. */
static float sign_width(dw_layout *l) {
  DWRITE_INLINE_OBJECT_METRICS im;
  if (!l->p.sign)
    return 0;
  memset(&im, 0, sizeof(im));
  IDWriteInlineObject_GetMetrics(l->p.sign, &im);
  return im.width;
}

/* Trims a line to fit the maximum width with the trimming sign. */
static void trim_line(dw_layout *l, dw_line *ln, int force) {
  float sw = sign_width(l), x;
  UINT32 n = ln->shown, k;
  if (!force && ln->width <= l->maxw + 1e-3f)
    return;
  while (n > 0) {
    float w = 0;
    x = 0;
    for (k = 0; k < n; k++) {
      const dw_cluster *c = &l->cl[ln->first + k];
      x += cluster_width(l, c, x);
      if (c->kind == CL_TEXT || c->kind == CL_INLINE)
        w = x;
    }
    if (w + sw <= l->maxw + 1e-3f || n == 0)
      break;
    n--;
    if (l->p.trim.granularity == DWRITE_TRIMMING_GRANULARITY_WORD) {
      /* Back to the end of a word. */
      while (n > 0 && !l->cl[ln->first + n - 1].brk)
        n--;
    }
  }
  /* Remove the white space at the end of what is kept. */
  while (n > 0 && l->cl[ln->first + n - 1].kind != CL_TEXT && l->cl[ln->first + n - 1].kind != CL_INLINE)
    n--;
  ln->shown = n;
  ln->trimmed = 1;
  x = 0;
  for (k = 0; k < n; k++)
    x += cluster_width(l, &l->cl[ln->first + k], x);
  ln->sign_x = x;
  ln->width = x + sw;
}

/* Makes the lines of the layout. */
static int make_lines(dw_layout *l) {
  UINT32 cap = 0, start = 0, k;
  dw_line *ln;
  float y = 0;
  dw_cluster dflt;
  int wrap = l->p.wrap == DWRITE_WORD_WRAPPING_WRAP;
  /* A cluster with the font of the format, for empty lines. */
  memset(&dflt, 0, sizeof(dflt));
  dflt.kind = CL_NEWLINE;
  dflt.face = layout_face(l, &l->def, 0);
  while (start < l->ncl) {
    float x = 0;
    long last_brk = -1;
    UINT32 end = l->ncl - 1;
    for (k = start; k < l->ncl; k++) {
      const dw_cluster *c = &l->cl[k];
      float w;
      if (c->kind == CL_NEWLINE) {
        end = k;
        break;
      }
      w = cluster_width(l, c, x);
      if (wrap && (c->kind == CL_TEXT || c->kind == CL_INLINE) && x + w > l->maxw + 1e-3f && k > start) {
        end = last_brk >= (long)start ? (UINT32)last_brk : k - 1;
        break;
      }
      x += w;
      if (c->brk)
        last_brk = (long)k;
    }
    ln = add_line(l, &cap);
    if (!ln)
      return 0;
    ln->first = start;
    ln->count = end - start + 1;
    ln->shown = ln->count;
    start = end + 1;
  }
  /* An empty text, or a text that ends with a new line: one more line. */
  if (l->ncl == 0 || l->cl[l->ncl - 1].kind == CL_NEWLINE) {
    ln = add_line(l, &cap);
    if (!ln)
      return 0;
    ln->first = l->ncl;
    ln->count = 0;
    ln->shown = 0;
  }
  /* The sizes and the positions. */
  for (k = 0; k < l->nline; k++) {
    UINT32 j;
    ln = &l->lines[k];
    line_widths(l, ln, ln->count);
    line_vmetrics(l, ln, ln->count ? NULL : (l->ncl ? &l->cl[l->ncl - 1] : &dflt));
    if (!ln->count && l->ncl && l->cl[l->ncl - 1].face < 0)
      line_vmetrics(l, ln, &dflt);
    ln->length = 0;
    ln->newline = 0;
    for (j = 0; j < ln->count; j++) {
      const dw_cluster *c = &l->cl[ln->first + j];
      ln->length += c->len;
      if (c->kind == CL_NEWLINE)
        ln->newline = c->len;
    }
    ln->y = y;
    y += ln->height;
  }
  l->total_height = y;
  /* Trimming. */
  if (l->p.trim.granularity != DWRITE_TRIMMING_GRANULARITY_NONE) {
    for (k = 0; k < l->nline; k++)
      trim_line(l, &l->lines[k], 0);
    if (y > l->maxh + 1e-3f) {
      UINT32 last = 0;
      for (k = 0; k < l->nline; k++)
        if (l->lines[k].y + l->lines[k].height <= l->maxh + 1e-3f)
          last = k;
      for (k = last + 1; k < l->nline; k++)
        l->lines[k].hidden = 1;
      if (last + 1 < l->nline && !l->lines[last].trimmed) {
        /* More text follows: show the sign at the end of the last line. */
        ln = &l->lines[last];
        line_widths(l, ln, ln->shown);
        if (ln->width + sign_width(l) > l->maxw)
          trim_line(l, ln, 1);
        else {
          ln->trimmed = 1;
          ln->sign_x = ln->width;
          while (ln->shown > 0 && l->cl[ln->first + ln->shown - 1].kind != CL_TEXT &&
                 l->cl[ln->first + ln->shown - 1].kind != CL_INLINE)
            ln->shown--;
          ln->width += sign_width(l);
        }
      }
    }
  }
  /* The alignments. */
  {
    DWRITE_TEXT_ALIGNMENT ta = l->p.text_align;
    if (l->p.reading == DWRITE_READING_DIRECTION_RIGHT_TO_LEFT && ta != DWRITE_TEXT_ALIGNMENT_CENTER)
      ta = ta == DWRITE_TEXT_ALIGNMENT_LEADING ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING;
    for (k = 0; k < l->nline; k++) {
      ln = &l->lines[k];
      if (ta == DWRITE_TEXT_ALIGNMENT_TRAILING)
        ln->x = l->maxw - ln->width;
      else if (ta == DWRITE_TEXT_ALIGNMENT_CENTER)
        ln->x = (l->maxw - ln->width) / 2;
      else
        ln->x = 0;
      ln->x = snap(l, ln->x);
    }
    if (l->p.para_align == DWRITE_PARAGRAPH_ALIGNMENT_FAR)
      l->top = l->maxh - l->total_height;
    else if (l->p.para_align == DWRITE_PARAGRAPH_ALIGNMENT_CENTER)
      l->top = (l->maxh - l->total_height) / 2;
    else
      l->top = 0;
    l->top = snap(l, l->top);
  }
  return 1;
}

/* Makes the layout when the text or the properties changed. */
static HRESULT layout_update(dw_layout *l) {
  if (!l->dirty)
    return S_OK;
  layout_clear(l);
  if (!make_clusters(l) || !make_lines(l)) {
    layout_clear(l);
    return E_OUTOFMEMORY;
  }
  l->dirty = 0;
  return S_OK;
}

/* Makes a text layout. */
HRESULT dw_layout_create(const WCHAR *s, UINT32 len, IDWriteTextFormat *fmt, FLOAT w, FLOAT h, FLOAT ppd,
                         IDWriteTextLayout **out) {
  dw_layout *l;
  HRESULT hr;
  UINT32 i;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!fmt || (!s && len))
    return E_INVALIDARG;
  l = (dw_layout *)calloc(1, sizeof(*l));
  if (!l)
    return E_OUTOFMEMORY;
  l->lpVtbl = &dwlayout_vtbl;
  l->ref = 1;
  l->dirty = 1;
  hr = props_from_format(&l->p, fmt);
  if (FAILED(hr)) {
    free(l);
    return hr;
  }
  l->text = dw_wndup(s, len);
  l->len = len;
  l->maxw = w < 0 ? 0 : w;
  l->maxh = h < 0 ? 0 : h;
  l->ppd = ppd;
  l->attr = (dw_attr *)calloc((size_t)len + 1, sizeof(dw_attr));
  l->def.family = l->text ? keep_string(l, l->p.family) : NULL;
  l->def.locale = l->def.family ? keep_string(l, l->p.locale) : NULL;
  if (!l->text || !l->attr || !l->def.family || !l->def.locale) {
    IDWriteTextLayout_Release((IDWriteTextLayout *)l);
    return E_OUTOFMEMORY;
  }
  l->def.coll = l->p.coll;
  l->def.weight = l->p.weight;
  l->def.style = l->p.style;
  l->def.stretch = l->p.stretch;
  l->def.size = l->p.size;
  for (i = 0; i < len; i++)
    l->attr[i] = l->def;
  *out = (IDWriteTextLayout *)l;
  return S_OK;
}

/* Gives the interfaces of a layout. */
static HRESULT tl_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteTextFormat, &IID_IDWriteTextLayout, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_layout *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG tl_AddRef(IUnknown *This) {
  return (ULONG)++((dw_layout *)This)->ref;
}

/* Removes a reference; frees the layout at 0. */
static ULONG tl_Release(IUnknown *This) {
  dw_layout *l = (dw_layout *)This;
  LONG r = --l->ref;
  UINT32 i;
  if (r == 0) {
    layout_clear(l);
    for (i = 0; i < l->nkeep; i++)
      l->keep[i]->lpVtbl->Release(l->keep[i]);
    free(l->keep);
    for (i = 0; i < l->nstrs; i++)
      free(l->strs[i]);
    free(l->strs);
    free(l->attr);
    free(l->text);
    props_free(&l->p);
    free(l);
  }
  return (ULONG)r;
}

#define LP(This) (&((dw_layout *)(This))->p)

/* Marks a layout as changed after a change of a format property. */
static HRESULT changed(IDWriteTextFormat *This, HRESULT hr) {
  if (SUCCEEDED(hr))
    ((dw_layout *)This)->dirty = 1;
  return hr;
}

/* Sets the text alignment. */
static HRESULT tl_SetTextAlignment(IDWriteTextFormat *This, DWRITE_TEXT_ALIGNMENT v) {
  return changed(This, p_set_text_align(LP(This), v));
}

/* Sets the paragraph alignment. */
static HRESULT tl_SetParagraphAlignment(IDWriteTextFormat *This, DWRITE_PARAGRAPH_ALIGNMENT v) {
  return changed(This, p_set_para_align(LP(This), v));
}

/* Sets the word wrapping. */
static HRESULT tl_SetWordWrapping(IDWriteTextFormat *This, DWRITE_WORD_WRAPPING v) {
  return changed(This, p_set_wrap(LP(This), v));
}

/* Sets the reading direction. */
static HRESULT tl_SetReadingDirection(IDWriteTextFormat *This, DWRITE_READING_DIRECTION v) {
  return changed(This, p_set_reading(LP(This), v));
}

/* Sets the flow direction. */
static HRESULT tl_SetFlowDirection(IDWriteTextFormat *This, DWRITE_FLOW_DIRECTION v) {
  return changed(This, p_set_flow(LP(This), v));
}

/* Sets the incremental tab stop. */
static HRESULT tl_SetIncrementalTabStop(IDWriteTextFormat *This, FLOAT v) {
  return changed(This, p_set_tab(LP(This), v));
}

/* Sets the trimming. */
static HRESULT tl_SetTrimming(IDWriteTextFormat *This, const DWRITE_TRIMMING *t, IDWriteInlineObject *sign) {
  return changed(This, p_set_trimming(LP(This), t, sign));
}

/* Sets the line spacing. */
static HRESULT tl_SetLineSpacing(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD m, FLOAT s, FLOAT b) {
  return changed(This, p_set_spacing(LP(This), m, s, b));
}

/* Gives the text alignment. */
static DWRITE_TEXT_ALIGNMENT tl_GetTextAlignment(IDWriteTextFormat *This) {
  return LP(This)->text_align;
}

/* Gives the paragraph alignment. */
static DWRITE_PARAGRAPH_ALIGNMENT tl_GetParagraphAlignment(IDWriteTextFormat *This) {
  return LP(This)->para_align;
}

/* Gives the word wrapping. */
static DWRITE_WORD_WRAPPING tl_GetWordWrapping(IDWriteTextFormat *This) {
  return LP(This)->wrap;
}

/* Gives the reading direction. */
static DWRITE_READING_DIRECTION tl_GetReadingDirection(IDWriteTextFormat *This) {
  return LP(This)->reading;
}

/* Gives the flow direction. */
static DWRITE_FLOW_DIRECTION tl_GetFlowDirection(IDWriteTextFormat *This) {
  return LP(This)->flow;
}

/* Gives the incremental tab stop. */
static FLOAT tl_GetIncrementalTabStop(IDWriteTextFormat *This) {
  return LP(This)->tab;
}

/* Gives the trimming. */
static HRESULT tl_GetTrimming(IDWriteTextFormat *This, DWRITE_TRIMMING *t, IDWriteInlineObject **sign) {
  return p_get_trimming(LP(This), t, sign);
}

/* Gives the line spacing. */
static HRESULT tl_GetLineSpacing(IDWriteTextFormat *This, DWRITE_LINE_SPACING_METHOD *m, FLOAT *s, FLOAT *b) {
  return p_get_spacing(LP(This), m, s, b);
}

/* Gives the attributes at position 0 (the properties of the format for
 * an empty text). */
static const dw_attr *first_attr(IDWriteTextFormat *This) {
  dw_layout *l = (dw_layout *)This;
  return l->len ? &l->attr[0] : &l->def;
}

/* Gives the font collection at position 0. */
static HRESULT tl_GetFontCollection(IDWriteTextFormat *This, IDWriteFontCollection **c) {
  const dw_attr *a = first_attr(This);
  if (!c)
    return E_INVALIDARG;
  if (a->coll) {
    *c = a->coll;
    IDWriteFontCollection_AddRef(a->coll);
    return S_OK;
  }
  return dw_system_collection(c);
}

/* Gives the length of the family name at position 0. */
static UINT32 tl_GetFontFamilyNameLength(IDWriteTextFormat *This) {
  return dw_wlen(first_attr(This)->family);
}

/* Gives the family name at position 0. */
static HRESULT tl_GetFontFamilyName(IDWriteTextFormat *This, WCHAR *buf, UINT32 size) {
  return dw_wcopy(buf, size, first_attr(This)->family);
}

/* Gives the weight at position 0. */
static DWRITE_FONT_WEIGHT tl_GetFontWeight(IDWriteTextFormat *This) {
  return first_attr(This)->weight;
}

/* Gives the style at position 0. */
static DWRITE_FONT_STYLE tl_GetFontStyle(IDWriteTextFormat *This) {
  return first_attr(This)->style;
}

/* Gives the stretch at position 0. */
static DWRITE_FONT_STRETCH tl_GetFontStretch(IDWriteTextFormat *This) {
  return first_attr(This)->stretch;
}

/* Gives the size at position 0. */
static FLOAT tl_GetFontSize(IDWriteTextFormat *This) {
  return first_attr(This)->size;
}

/* Gives the length of the locale name at position 0. */
static UINT32 tl_GetLocaleNameLength(IDWriteTextFormat *This) {
  return dw_wlen(first_attr(This)->locale);
}

/* Gives the locale name at position 0. */
static HRESULT tl_GetLocaleName(IDWriteTextFormat *This, WCHAR *buf, UINT32 size) {
  return dw_wcopy(buf, size, first_attr(This)->locale);
}

/* Sets the maximum width. */
static HRESULT tl_SetMaxWidth(IDWriteTextLayout *This, FLOAT w) {
  dw_layout *l = (dw_layout *)This;
  if (!(w >= 0))
    return E_INVALIDARG;
  l->maxw = w;
  l->dirty = 1;
  return S_OK;
}

/* Sets the maximum height. */
static HRESULT tl_SetMaxHeight(IDWriteTextLayout *This, FLOAT h) {
  dw_layout *l = (dw_layout *)This;
  if (!(h >= 0))
    return E_INVALIDARG;
  l->maxh = h;
  l->dirty = 1;
  return S_OK;
}

/* The attributes that the setters change. */
enum { A_COLL, A_FAMILY, A_WEIGHT, A_STYLE, A_STRETCH, A_SIZE, A_UNDER, A_STRIKE, A_EFFECT, A_INLINE, A_TYPO,
       A_LOCALE };

/* Gives 1 when attribute k of a and b is the same. */
static int attr_same(const dw_attr *a, const dw_attr *b, int k) {
  switch (k) {
  case A_COLL:
    return a->coll == b->coll;
  case A_FAMILY:
    return a->family == b->family;
  case A_WEIGHT:
    return a->weight == b->weight;
  case A_STYLE:
    return a->style == b->style;
  case A_STRETCH:
    return a->stretch == b->stretch;
  case A_SIZE:
    return a->size == b->size;
  case A_UNDER:
    return a->underline == b->underline;
  case A_STRIKE:
    return a->strike == b->strike;
  case A_EFFECT:
    return a->effect == b->effect;
  case A_INLINE:
    return a->inl == b->inl;
  case A_TYPO:
    return a->typo == b->typo;
  default:
    return a->locale == b->locale;
  }
}

/* Sets attribute k (from v) on a range. */
static HRESULT set_range(dw_layout *l, DWRITE_TEXT_RANGE r, int k, const dw_attr *v) {
  UINT32 i, end;
  if (r.startPosition >= l->len || !r.length)
    return S_OK;
  end = r.length > l->len - r.startPosition ? l->len : r.startPosition + r.length;
  for (i = r.startPosition; i < end; i++) {
    dw_attr *a = &l->attr[i];
    switch (k) {
    case A_COLL:
      a->coll = v->coll;
      break;
    case A_FAMILY:
      a->family = v->family;
      break;
    case A_WEIGHT:
      a->weight = v->weight;
      break;
    case A_STYLE:
      a->style = v->style;
      break;
    case A_STRETCH:
      a->stretch = v->stretch;
      break;
    case A_SIZE:
      a->size = v->size;
      break;
    case A_UNDER:
      a->underline = v->underline;
      break;
    case A_STRIKE:
      a->strike = v->strike;
      break;
    case A_EFFECT:
      a->effect = v->effect;
      break;
    case A_INLINE:
      a->inl = v->inl;
      break;
    case A_TYPO:
      a->typo = v->typo;
      break;
    default:
      a->locale = v->locale;
    }
  }
  l->dirty = 1;
  return S_OK;
}

/* Gives the attributes at a position and the range where attribute k
 * has the same value. */
static const dw_attr *get_range(dw_layout *l, UINT32 pos, int k, DWRITE_TEXT_RANGE *r) {
  UINT32 s, e;
  if (pos >= l->len) {
    if (r) {
      r->startPosition = l->len;
      r->length = UINT32_MAX - l->len;
    }
    return &l->def;
  }
  s = pos;
  e = pos + 1;
  while (s > 0 && attr_same(&l->attr[s - 1], &l->attr[pos], k))
    s--;
  while (e < l->len && attr_same(&l->attr[e], &l->attr[pos], k))
    e++;
  if (r) {
    r->startPosition = s;
    r->length = e - s;
  }
  return &l->attr[pos];
}

/* Sets the collection of a range. */
static HRESULT tl_SetFontCollection(IDWriteTextLayout *This, IDWriteFontCollection *c, DWRITE_TEXT_RANGE r) {
  dw_layout *l = (dw_layout *)This;
  dw_attr v;
  if (!keep_object(l, (IUnknown *)c))
    return E_OUTOFMEMORY;
  v.coll = c;
  return set_range(l, r, A_COLL, &v);
}

/* Sets the family name of a range. */
static HRESULT tl_SetFontFamilyName(IDWriteTextLayout *This, const WCHAR *name, DWRITE_TEXT_RANGE r) {
  dw_layout *l = (dw_layout *)This;
  dw_attr v;
  if (!name)
    return E_INVALIDARG;
  v.family = keep_string(l, name);
  if (!v.family)
    return E_OUTOFMEMORY;
  return set_range(l, r, A_FAMILY, &v);
}

/* Sets the weight of a range. */
static HRESULT tl_SetFontWeight(IDWriteTextLayout *This, DWRITE_FONT_WEIGHT w, DWRITE_TEXT_RANGE r) {
  dw_attr v;
  if ((int)w < 1 || (int)w > 999)
    return E_INVALIDARG;
  v.weight = w;
  return set_range((dw_layout *)This, r, A_WEIGHT, &v);
}

/* Sets the style of a range. */
static HRESULT tl_SetFontStyle(IDWriteTextLayout *This, DWRITE_FONT_STYLE s, DWRITE_TEXT_RANGE r) {
  dw_attr v;
  if ((unsigned)s > DWRITE_FONT_STYLE_ITALIC)
    return E_INVALIDARG;
  v.style = s;
  return set_range((dw_layout *)This, r, A_STYLE, &v);
}

/* Sets the stretch of a range. */
static HRESULT tl_SetFontStretch(IDWriteTextLayout *This, DWRITE_FONT_STRETCH s, DWRITE_TEXT_RANGE r) {
  dw_attr v;
  if ((int)s < 1 || (int)s > 9)
    return E_INVALIDARG;
  v.stretch = s;
  return set_range((dw_layout *)This, r, A_STRETCH, &v);
}

/* Sets the size of a range. */
static HRESULT tl_SetFontSize(IDWriteTextLayout *This, FLOAT size, DWRITE_TEXT_RANGE r) {
  dw_attr v;
  if (!(size > 0))
    return E_INVALIDARG;
  v.size = size;
  return set_range((dw_layout *)This, r, A_SIZE, &v);
}

/* Sets the underline of a range. */
static HRESULT tl_SetUnderline(IDWriteTextLayout *This, BOOL on, DWRITE_TEXT_RANGE r) {
  dw_attr v;
  v.underline = on != 0;
  return set_range((dw_layout *)This, r, A_UNDER, &v);
}

/* Sets the strikethrough of a range. */
static HRESULT tl_SetStrikethrough(IDWriteTextLayout *This, BOOL on, DWRITE_TEXT_RANGE r) {
  dw_attr v;
  v.strike = on != 0;
  return set_range((dw_layout *)This, r, A_STRIKE, &v);
}

/* Sets the drawing effect of a range. */
static HRESULT tl_SetDrawingEffect(IDWriteTextLayout *This, IUnknown *e, DWRITE_TEXT_RANGE r) {
  dw_layout *l = (dw_layout *)This;
  dw_attr v;
  if (!keep_object(l, e))
    return E_OUTOFMEMORY;
  v.effect = e;
  return set_range(l, r, A_EFFECT, &v);
}

/* Sets the inline object of a range. */
static HRESULT tl_SetInlineObject(IDWriteTextLayout *This, IDWriteInlineObject *o, DWRITE_TEXT_RANGE r) {
  dw_layout *l = (dw_layout *)This;
  dw_attr v;
  if (!keep_object(l, (IUnknown *)o))
    return E_OUTOFMEMORY;
  v.inl = o;
  return set_range(l, r, A_INLINE, &v);
}

/* Sets the typography of a range. */
static HRESULT tl_SetTypography(IDWriteTextLayout *This, IDWriteTypography *t, DWRITE_TEXT_RANGE r) {
  dw_layout *l = (dw_layout *)This;
  dw_attr v;
  if (!keep_object(l, (IUnknown *)t))
    return E_OUTOFMEMORY;
  v.typo = t;
  return set_range(l, r, A_TYPO, &v);
}

/* Sets the locale of a range. */
static HRESULT tl_SetLocaleName(IDWriteTextLayout *This, const WCHAR *name, DWRITE_TEXT_RANGE r) {
  dw_layout *l = (dw_layout *)This;
  dw_attr v;
  if (!name)
    return E_INVALIDARG;
  v.locale = keep_string(l, name);
  if (!v.locale)
    return E_OUTOFMEMORY;
  return set_range(l, r, A_LOCALE, &v);
}

/* Gives the maximum width. */
static FLOAT tl_GetMaxWidth(IDWriteTextLayout *This) {
  return ((dw_layout *)This)->maxw;
}

/* Gives the maximum height. */
static FLOAT tl_GetMaxHeight(IDWriteTextLayout *This) {
  return ((dw_layout *)This)->maxh;
}

/* Gives the collection at a position. */
static HRESULT tl_GetFontCollectionAt(IDWriteTextLayout *This, UINT32 pos, IDWriteFontCollection **c,
                                      DWRITE_TEXT_RANGE *r) {
  const dw_attr *a = get_range((dw_layout *)This, pos, A_COLL, r);
  if (!c)
    return E_INVALIDARG;
  if (a->coll) {
    *c = a->coll;
    IDWriteFontCollection_AddRef(a->coll);
    return S_OK;
  }
  return dw_system_collection(c);
}

/* Gives the length of the family name at a position. */
static HRESULT tl_GetFontFamilyNameLengthAt(IDWriteTextLayout *This, UINT32 pos, UINT32 *n, DWRITE_TEXT_RANGE *r) {
  if (!n)
    return E_INVALIDARG;
  *n = dw_wlen(get_range((dw_layout *)This, pos, A_FAMILY, r)->family);
  return S_OK;
}

/* Gives the family name at a position. */
static HRESULT tl_GetFontFamilyNameAt(IDWriteTextLayout *This, UINT32 pos, WCHAR *buf, UINT32 size,
                                      DWRITE_TEXT_RANGE *r) {
  return dw_wcopy(buf, size, get_range((dw_layout *)This, pos, A_FAMILY, r)->family);
}

/* Gives the weight at a position. */
static HRESULT tl_GetFontWeightAt(IDWriteTextLayout *This, UINT32 pos, DWRITE_FONT_WEIGHT *w, DWRITE_TEXT_RANGE *r) {
  if (!w)
    return E_INVALIDARG;
  *w = get_range((dw_layout *)This, pos, A_WEIGHT, r)->weight;
  return S_OK;
}

/* Gives the style at a position. */
static HRESULT tl_GetFontStyleAt(IDWriteTextLayout *This, UINT32 pos, DWRITE_FONT_STYLE *s, DWRITE_TEXT_RANGE *r) {
  if (!s)
    return E_INVALIDARG;
  *s = get_range((dw_layout *)This, pos, A_STYLE, r)->style;
  return S_OK;
}

/* Gives the stretch at a position. */
static HRESULT tl_GetFontStretchAt(IDWriteTextLayout *This, UINT32 pos, DWRITE_FONT_STRETCH *s,
                                   DWRITE_TEXT_RANGE *r) {
  if (!s)
    return E_INVALIDARG;
  *s = get_range((dw_layout *)This, pos, A_STRETCH, r)->stretch;
  return S_OK;
}

/* Gives the size at a position. */
static HRESULT tl_GetFontSizeAt(IDWriteTextLayout *This, UINT32 pos, FLOAT *s, DWRITE_TEXT_RANGE *r) {
  if (!s)
    return E_INVALIDARG;
  *s = get_range((dw_layout *)This, pos, A_SIZE, r)->size;
  return S_OK;
}

/* Gives the underline at a position. */
static HRESULT tl_GetUnderline(IDWriteTextLayout *This, UINT32 pos, BOOL *on, DWRITE_TEXT_RANGE *r) {
  if (!on)
    return E_INVALIDARG;
  *on = get_range((dw_layout *)This, pos, A_UNDER, r)->underline;
  return S_OK;
}

/* Gives the strikethrough at a position. */
static HRESULT tl_GetStrikethrough(IDWriteTextLayout *This, UINT32 pos, BOOL *on, DWRITE_TEXT_RANGE *r) {
  if (!on)
    return E_INVALIDARG;
  *on = get_range((dw_layout *)This, pos, A_STRIKE, r)->strike;
  return S_OK;
}

/* Gives the drawing effect at a position. */
static HRESULT tl_GetDrawingEffect(IDWriteTextLayout *This, UINT32 pos, IUnknown **e, DWRITE_TEXT_RANGE *r) {
  if (!e)
    return E_INVALIDARG;
  *e = get_range((dw_layout *)This, pos, A_EFFECT, r)->effect;
  if (*e)
    (*e)->lpVtbl->AddRef(*e);
  return S_OK;
}

/* Gives the inline object at a position. */
static HRESULT tl_GetInlineObject(IDWriteTextLayout *This, UINT32 pos, IDWriteInlineObject **o, DWRITE_TEXT_RANGE *r) {
  if (!o)
    return E_INVALIDARG;
  *o = get_range((dw_layout *)This, pos, A_INLINE, r)->inl;
  if (*o)
    IDWriteInlineObject_AddRef(*o);
  return S_OK;
}

/* Gives the typography at a position. */
static HRESULT tl_GetTypography(IDWriteTextLayout *This, UINT32 pos, IDWriteTypography **t, DWRITE_TEXT_RANGE *r) {
  if (!t)
    return E_INVALIDARG;
  *t = get_range((dw_layout *)This, pos, A_TYPO, r)->typo;
  if (*t)
    IDWriteTypography_AddRef(*t);
  return S_OK;
}

/* Gives the length of the locale name at a position. */
static HRESULT tl_GetLocaleNameLengthAt(IDWriteTextLayout *This, UINT32 pos, UINT32 *n, DWRITE_TEXT_RANGE *r) {
  if (!n)
    return E_INVALIDARG;
  *n = dw_wlen(get_range((dw_layout *)This, pos, A_LOCALE, r)->locale);
  return S_OK;
}

/* Gives the locale name at a position. */
static HRESULT tl_GetLocaleNameAt(IDWriteTextLayout *This, UINT32 pos, WCHAR *buf, UINT32 size,
                                  DWRITE_TEXT_RANGE *r) {
  return dw_wcopy(buf, size, get_range((dw_layout *)This, pos, A_LOCALE, r)->locale);
}

/* Drawing. */

/* The data of a call of Draw. */
typedef struct draw_ctx {
  dw_layout *l;
  void *ctx;
  IDWriteTextRenderer *r;
  float ox, oy;
  int snap;
  float ppd, m22, dy;
} draw_ctx;

/* Gives a baseline position with pixel snapping. */
static float snap_y(const draw_ctx *d, float y) {
  float dev;
  if (!d->snap || d->m22 == 0)
    return y;
  dev = (y * d->m22 + d->dy) * d->ppd;
  dev = (float)floor(dev + 0.5);
  return (dev / d->ppd - d->dy) / d->m22;
}

/* Draws the glyphs of clusters [a, b) of a line as runs. */
static void draw_runs(draw_ctx *d, const dw_line *ln, UINT32 a, UINT32 b, float x0, float base) {
  dw_layout *l = d->l;
  UINT16 *glyphs = (UINT16 *)malloc(((size_t)(b - a) + 1) * sizeof(UINT16));
  FLOAT *adv = (FLOAT *)malloc(((size_t)(b - a) + 1) * sizeof(FLOAT));
  UINT16 *cmap = (UINT16 *)malloc(((size_t)l->len + 1) * sizeof(UINT16));
  float x = x0, lx = 0;
  UINT32 k = a;
  (void)ln;
  if (!glyphs || !adv || !cmap) {
    free(glyphs);
    free(adv);
    free(cmap);
    return;
  }
  {
    /* The x of cluster a from the start of the line. */
    UINT32 q;
    lx = 0;
    for (q = ln->first; q < a; q++)
      lx += cluster_width(l, &l->cl[q], lx);
  }
  while (k < b) {
    const dw_cluster *c = &l->cl[k];
    const dw_attr *at = &l->attr[c->pos];
    UINT32 e = k, n = 0, i;
    float run_x = x, w = 0;
    if (c->kind == CL_NEWLINE || c->kind == CL_ZERO) {
      k++;
      continue;
    }
    if (c->kind == CL_INLINE) {
      DWRITE_INLINE_OBJECT_METRICS im;
      float cw = cluster_width(l, c, lx);
      memset(&im, 0, sizeof(im));
      IDWriteInlineObject_GetMetrics(at->inl, &im);
      IDWriteTextRenderer_DrawInlineObject(d->r, d->ctx, x, base - im.baseline, at->inl, FALSE,
                                           l->p.reading == DWRITE_READING_DIRECTION_RIGHT_TO_LEFT, at->effect);
      x += cw;
      lx += cw;
      k++;
      continue;
    }
    /* A run: the same face, size, effect, underline and strikethrough. */
    while (e < b) {
      const dw_cluster *q = &l->cl[e];
      const dw_attr *qa = &l->attr[q->pos];
      float cw;
      if (q->kind == CL_NEWLINE || q->kind == CL_ZERO || q->kind == CL_INLINE || q->face != c->face ||
          qa->size != at->size || qa->effect != at->effect || qa->underline != at->underline ||
          qa->strike != at->strike)
        break;
      cw = cluster_width(l, q, lx);
      glyphs[n] = q->glyph;
      adv[n] = cw;
      for (i = 0; i < q->len && q->pos + i < l->len; i++)
        cmap[q->pos - c->pos + i] = (UINT16)n;
      n++;
      w += cw;
      lx += cw;
      e++;
    }
    if (n && c->face >= 0) {
      DWRITE_GLYPH_RUN run;
      DWRITE_GLYPH_RUN_DESCRIPTION desc;
      const DWRITE_FONT_METRICS *m = &l->faces[c->face].m;
      float s = face_scale(l, c->face, at->size);
      UINT32 tlen = l->cl[e - 1].pos + l->cl[e - 1].len - c->pos;
      memset(&run, 0, sizeof(run));
      run.fontFace = l->faces[c->face].face;
      run.fontEmSize = at->size;
      run.glyphCount = n;
      run.glyphIndices = glyphs;
      run.glyphAdvances = adv;
      run.bidiLevel = l->p.reading == DWRITE_READING_DIRECTION_RIGHT_TO_LEFT ? 1 : 0;
      desc.localeName = at->locale;
      desc.string = l->text + c->pos;
      desc.stringLength = tlen;
      desc.clusterMap = cmap;
      desc.textPosition = c->pos;
      IDWriteTextRenderer_DrawGlyphRun(d->r, d->ctx, run_x, base, l->ppd > 0 ? DWRITE_MEASURING_MODE_GDI_CLASSIC
                                                                                : DWRITE_MEASURING_MODE_NATURAL,
                                       &run, &desc, at->effect);
      if (at->underline) {
        DWRITE_UNDERLINE u;
        memset(&u, 0, sizeof(u));
        u.width = w;
        u.thickness = m->underlineThickness * s;
        u.offset = -m->underlinePosition * s;
        u.runHeight = (m->ascent + m->descent) * s;
        u.readingDirection = l->p.reading;
        u.flowDirection = l->p.flow;
        u.localeName = at->locale;
        u.measuringMode = DWRITE_MEASURING_MODE_NATURAL;
        IDWriteTextRenderer_DrawUnderline(d->r, d->ctx, run_x, base, &u, at->effect);
      }
      if (at->strike) {
        DWRITE_STRIKETHROUGH st;
        memset(&st, 0, sizeof(st));
        st.width = w;
        st.thickness = m->strikethroughThickness * s;
        st.offset = -m->strikethroughPosition * s;
        st.readingDirection = l->p.reading;
        st.flowDirection = l->p.flow;
        st.localeName = at->locale;
        st.measuringMode = DWRITE_MEASURING_MODE_NATURAL;
        IDWriteTextRenderer_DrawStrikethrough(d->r, d->ctx, run_x, base, &st, at->effect);
      }
    }
    if (e == k)
      e++; /* a cluster without a face */
    x = run_x + w;
    k = e;
  }
  free(glyphs);
  free(adv);
  free(cmap);
}

/* Draws the layout with a renderer. */
static HRESULT tl_Draw(IDWriteTextLayout *This, void *ctx, IDWriteTextRenderer *r, FLOAT ox, FLOAT oy) {
  dw_layout *l = (dw_layout *)This;
  draw_ctx d;
  BOOL disabled = TRUE;
  DWRITE_MATRIX m;
  UINT32 k;
  HRESULT hr;
  if (!r)
    return E_INVALIDARG;
  hr = layout_update(l);
  if (FAILED(hr))
    return hr;
  memset(&d, 0, sizeof(d));
  d.l = l;
  d.ctx = ctx;
  d.r = r;
  d.ox = ox;
  d.oy = oy;
  if (SUCCEEDED(IDWriteTextRenderer_IsPixelSnappingDisabled(r, ctx, &disabled)) && !disabled &&
      SUCCEEDED(IDWriteTextRenderer_GetCurrentTransform(r, ctx, &m)) && m.m12 == 0 && m.m21 == 0 &&
      SUCCEEDED(IDWriteTextRenderer_GetPixelsPerDip(r, ctx, &d.ppd)) && d.ppd > 0) {
    d.snap = 1;
    d.m22 = m.m22;
    d.dy = m.dy / d.ppd;
  }
  for (k = 0; k < l->nline; k++) {
    const dw_line *ln = &l->lines[k];
    float base = snap_y(&d, oy + l->top + ln->y + ln->baseline), x0 = ox + ln->x;
    if (ln->hidden)
      continue;
    draw_runs(&d, ln, ln->first, ln->first + ln->shown, x0, base);
    if (ln->trimmed && l->p.sign) {
      DWRITE_INLINE_OBJECT_METRICS im;
      IUnknown *eff = NULL;
      UINT32 at = ln->first + (ln->shown ? ln->shown - 1 : 0);
      memset(&im, 0, sizeof(im));
      IDWriteInlineObject_GetMetrics(l->p.sign, &im);
      if (at < l->ncl)
        eff = l->attr[l->cl[at].pos].effect;
      IDWriteTextRenderer_DrawInlineObject(r, ctx, x0 + ln->sign_x, base - im.baseline, l->p.sign, FALSE, FALSE,
                                           eff);
    }
  }
  return S_OK;
}

/* Gives the metrics of the lines. */
static HRESULT tl_GetLineMetrics(IDWriteTextLayout *This, DWRITE_LINE_METRICS *out, UINT32 max, UINT32 *count) {
  dw_layout *l = (dw_layout *)This;
  HRESULT hr = layout_update(l);
  UINT32 k;
  if (FAILED(hr))
    return hr;
  if (!count)
    return E_INVALIDARG;
  *count = l->nline;
  if (max < l->nline || !out)
    return E_NOT_SUFFICIENT_BUFFER;
  for (k = 0; k < l->nline; k++) {
    const dw_line *ln = &l->lines[k];
    out[k].length = ln->length;
    out[k].trailingWhitespaceLength = ln->trailing + ln->newline;
    out[k].newlineLength = ln->newline;
    out[k].height = ln->height;
    out[k].baseline = ln->baseline;
    out[k].isTrimmed = ln->trimmed;
  }
  return S_OK;
}

/* Gives the metrics of the layout. */
static HRESULT tl_GetMetrics(IDWriteTextLayout *This, DWRITE_TEXT_METRICS *m) {
  dw_layout *l = (dw_layout *)This;
  HRESULT hr = layout_update(l);
  float left = 0, right = 0, fright = 0;
  UINT32 k;
  int first = 1;
  if (FAILED(hr))
    return hr;
  if (!m)
    return E_INVALIDARG;
  for (k = 0; k < l->nline; k++) {
    const dw_line *ln = &l->lines[k];
    if (first || ln->x < left)
      left = ln->x;
    if (first || ln->x + ln->width > right)
      right = ln->x + ln->width;
    if (first || ln->x + ln->full_width > fright)
      fright = ln->x + ln->full_width;
    first = 0;
  }
  m->left = left;
  m->top = l->top;
  m->width = right - left;
  m->widthIncludingTrailingWhitespace = fright - left;
  m->height = l->total_height;
  m->layoutWidth = l->maxw;
  m->layoutHeight = l->maxh;
  m->maxBidiReorderingDepth = 1;
  m->lineCount = l->nline;
  return S_OK;
}

/* Gives how far the text goes out of the layout box. */
static HRESULT tl_GetOverhangMetrics(IDWriteTextLayout *This, DWRITE_OVERHANG_METRICS *o) {
  DWRITE_TEXT_METRICS m;
  HRESULT hr;
  if (!o)
    return E_INVALIDARG;
  hr = tl_GetMetrics(This, &m);
  if (FAILED(hr))
    return hr;
  o->left = -m.left;
  o->top = -m.top;
  o->right = m.left + m.width - m.layoutWidth;
  o->bottom = m.top + m.height - m.layoutHeight;
  return S_OK;
}

/* Gives the metrics of the clusters. */
static HRESULT tl_GetClusterMetrics(IDWriteTextLayout *This, DWRITE_CLUSTER_METRICS *out, UINT32 max,
                                    UINT32 *count) {
  dw_layout *l = (dw_layout *)This;
  HRESULT hr = layout_update(l);
  UINT32 k, i;
  if (FAILED(hr))
    return hr;
  if (!count)
    return E_INVALIDARG;
  *count = l->ncl;
  if (max < l->ncl || !out)
    return E_NOT_SUFFICIENT_BUFFER;
  for (k = 0; k < l->nline; k++) {
    const dw_line *ln = &l->lines[k];
    float x = 0;
    for (i = 0; i < ln->count; i++) {
      const dw_cluster *c = &l->cl[ln->first + i];
      DWRITE_CLUSTER_METRICS *cm = &out[ln->first + i];
      memset(cm, 0, sizeof(*cm));
      cm->width = cluster_width(l, c, x);
      x += cm->width;
      cm->length = (UINT16)c->len;
      cm->canWrapLineAfter = c->brk;
      cm->isWhitespace = c->kind == CL_SPACE || c->kind == CL_TAB || c->kind == CL_NEWLINE;
      cm->isNewline = c->kind == CL_NEWLINE;
      cm->isSoftHyphen = c->cp == 0xAD;
    }
  }
  return S_OK;
}

/* Gives the smallest width without a break in a word. */
static HRESULT tl_DetermineMinWidth(IDWriteTextLayout *This, FLOAT *minw) {
  dw_layout *l = (dw_layout *)This;
  HRESULT hr = layout_update(l);
  float w = 0, word = 0;
  UINT32 k;
  if (FAILED(hr))
    return hr;
  if (!minw)
    return E_INVALIDARG;
  for (k = 0; k < l->ncl; k++) {
    const dw_cluster *c = &l->cl[k];
    if (c->kind == CL_TEXT || c->kind == CL_INLINE) {
      word += c->width;
      if (word > w)
        w = word;
    }
    if (c->brk)
      word = 0;
  }
  *minw = w;
  return S_OK;
}

/* Finds the line and the x of a cluster. Gives the line index. */
static UINT32 cluster_line(const dw_layout *l, UINT32 ci, float *x) {
  UINT32 k, i;
  for (k = 0; k < l->nline; k++) {
    const dw_line *ln = &l->lines[k];
    if (ci >= ln->first && ci < ln->first + ln->count) {
      float lx = 0;
      for (i = ln->first; i < ci; i++)
        lx += cluster_width(l, &l->cl[i], lx);
      *x = ln->x + lx;
      return k;
    }
  }
  *x = l->nline ? l->lines[l->nline - 1].x + l->lines[l->nline - 1].full_width : 0;
  return l->nline ? l->nline - 1 : 0;
}

/* Finds the cluster of a text position (l->ncl at the end). */
static UINT32 cluster_at(const dw_layout *l, UINT32 pos) {
  UINT32 k;
  for (k = 0; k < l->ncl; k++)
    if (pos < l->cl[k].pos + l->cl[k].len)
      return k;
  return l->ncl;
}

/* Fills hit-test metrics for a cluster. */
static void hit_metrics(const dw_layout *l, UINT32 ci, DWRITE_HIT_TEST_METRICS *h) {
  float x;
  UINT32 li = cluster_line(l, ci, &x);
  const dw_line *ln = l->nline ? &l->lines[li] : NULL;
  memset(h, 0, sizeof(*h));
  h->left = x;
  h->top = l->top + (ln ? ln->y : 0);
  h->height = ln ? ln->height : 0;
  h->bidiLevel = l->p.reading == DWRITE_READING_DIRECTION_RIGHT_TO_LEFT;
  if (ci < l->ncl) {
    const dw_cluster *c = &l->cl[ci];
    float lx = x - (ln ? ln->x : 0);
    h->textPosition = c->pos;
    h->length = c->len;
    h->width = cluster_width(l, c, lx);
    h->isText = c->kind != CL_INLINE;
    h->isTrimmed = ln && ln->trimmed && ci >= ln->first + ln->shown;
  } else {
    h->textPosition = l->len;
    h->length = 0;
    h->isText = TRUE;
  }
}

/* Finds the text position at a point. */
static HRESULT tl_HitTestPoint(IDWriteTextLayout *This, FLOAT px, FLOAT py, BOOL *trailing, BOOL *inside,
                               DWRITE_HIT_TEST_METRICS *h) {
  dw_layout *l = (dw_layout *)This;
  HRESULT hr = layout_update(l);
  UINT32 k, li = 0, ci;
  const dw_line *ln;
  float x;
  if (FAILED(hr))
    return hr;
  if (!trailing || !inside || !h)
    return E_INVALIDARG;
  *inside = FALSE;
  *trailing = FALSE;
  for (k = 0; k < l->nline; k++)
    if (py >= l->top + l->lines[k].y)
      li = k;
  ln = &l->lines[li];
  x = ln->x;
  ci = ln->first;
  if (py >= l->top && py < l->top + l->total_height)
    *inside = TRUE;
  if (px < ln->x) {
    *inside = FALSE;
  } else {
    float lx = 0;
    UINT32 last = ln->count ? ln->first + ln->count - 1 : ln->first;
    for (ci = ln->first; ci < ln->first + ln->count; ci++) {
      const dw_cluster *c = &l->cl[ci];
      float w = cluster_width(l, c, lx);
      if (c->kind == CL_NEWLINE)
        break;
      if (px < x + w) {
        *trailing = px >= x + w / 2;
        break;
      }
      x += w;
      lx += w;
    }
    if (ci >= ln->first + ln->count || (ci < l->ncl && l->cl[ci].kind == CL_NEWLINE)) {
      /* After the end of the line: the trailing side of the last cluster. */
      *inside = FALSE;
      if (ln->count && l->cl[last].kind == CL_NEWLINE && last > ln->first)
        ci = last - 1;
      else if (ln->count && l->cl[last].kind != CL_NEWLINE)
        ci = last;
      else
        ci = ln->first;
      *trailing = ln->count && !(ln->count == 1 && l->cl[last].kind == CL_NEWLINE);
    }
  }
  hit_metrics(l, ci < l->ncl ? ci : l->ncl, h);
  return S_OK;
}

/* Gives the point of a text position. */
static HRESULT tl_HitTestTextPosition(IDWriteTextLayout *This, UINT32 pos, BOOL trailing, FLOAT *px, FLOAT *py,
                                      DWRITE_HIT_TEST_METRICS *h) {
  dw_layout *l = (dw_layout *)This;
  HRESULT hr = layout_update(l);
  UINT32 ci;
  if (FAILED(hr))
    return hr;
  if (!px || !py || !h)
    return E_INVALIDARG;
  if (pos >= l->len && l->len) {
    ci = l->ncl - 1;
    trailing = TRUE;
  } else
    ci = cluster_at(l, pos);
  hit_metrics(l, ci, h);
  *px = h->left + (trailing ? h->width : 0);
  *py = h->top;
  return S_OK;
}

/* Gives the boxes of a range of text, one for each line. */
static HRESULT tl_HitTestTextRange(IDWriteTextLayout *This, UINT32 pos, UINT32 len, FLOAT ox, FLOAT oy,
                                   DWRITE_HIT_TEST_METRICS *out, UINT32 max, UINT32 *count) {
  dw_layout *l = (dw_layout *)This;
  HRESULT hr = layout_update(l);
  UINT32 k, n = 0, end;
  if (FAILED(hr))
    return hr;
  if (!count)
    return E_INVALIDARG;
  end = len > l->len ? l->len : pos + len;
  if (end > l->len)
    end = l->len;
  for (k = 0; k < l->nline; k++) {
    const dw_line *ln = &l->lines[k];
    UINT32 i, a = UINT32_MAX, b = 0;
    float x = 0, xa = 0, xb = 0;
    for (i = ln->first; i < ln->first + ln->count; i++) {
      const dw_cluster *c = &l->cl[i];
      float w = cluster_width(l, c, x);
      if (c->pos + c->len > pos && c->pos < end) {
        if (a == UINT32_MAX) {
          a = c->pos;
          xa = x;
        }
        b = c->pos + c->len;
        xb = x + (c->kind == CL_NEWLINE ? 0 : w);
      }
      x += w;
    }
    if (a == UINT32_MAX)
      continue;
    if (out && n < max) {
      DWRITE_HIT_TEST_METRICS *h = &out[n];
      memset(h, 0, sizeof(*h));
      h->textPosition = a;
      h->length = b - a;
      h->left = ox + ln->x + xa;
      h->top = oy + l->top + ln->y;
      h->width = xb - xa;
      h->height = ln->height;
      h->bidiLevel = l->p.reading == DWRITE_READING_DIRECTION_RIGHT_TO_LEFT;
      h->isText = TRUE;
      h->isTrimmed = ln->trimmed;
    }
    n++;
  }
  *count = n;
  return out && n <= max ? S_OK : (n ? E_NOT_SUFFICIENT_BUFFER : S_OK);
}

/* Typography. */

/* A list of font features. */
typedef struct dw_typo {
  const IDWriteTypographyVtbl *lpVtbl;
  LONG ref;
  DWRITE_FONT_FEATURE *f;
  UINT32 n, cap;
} dw_typo;

/* Makes a typography object. */
HRESULT dw_typography_create(IDWriteTypography **out) {
  dw_typo *t;
  if (!out)
    return E_INVALIDARG;
  t = (dw_typo *)calloc(1, sizeof(*t));
  *out = NULL;
  if (!t)
    return E_OUTOFMEMORY;
  t->lpVtbl = &dwtypo_vtbl;
  t->ref = 1;
  *out = (IDWriteTypography *)t;
  return S_OK;
}

/* Gives the interfaces of a typography object. */
static HRESULT ty_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteTypography, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_typo *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG ty_AddRef(IUnknown *This) {
  return (ULONG)++((dw_typo *)This)->ref;
}

/* Removes a reference; frees the object at 0. */
static ULONG ty_Release(IUnknown *This) {
  dw_typo *t = (dw_typo *)This;
  LONG r = --t->ref;
  if (r == 0) {
    free(t->f);
    free(t);
  }
  return (ULONG)r;
}

/* Adds a feature. */
static HRESULT ty_AddFontFeature(IDWriteTypography *This, DWRITE_FONT_FEATURE f) {
  dw_typo *t = (dw_typo *)This;
  if (t->n == t->cap) {
    UINT32 cap = t->cap ? t->cap * 2 : 4;
    DWRITE_FONT_FEATURE *n = (DWRITE_FONT_FEATURE *)realloc(t->f, cap * sizeof(*n));
    if (!n)
      return E_OUTOFMEMORY;
    t->f = n;
    t->cap = cap;
  }
  t->f[t->n++] = f;
  return S_OK;
}

/* Gives the number of features. */
static UINT32 ty_GetFontFeatureCount(IDWriteTypography *This) {
  return ((dw_typo *)This)->n;
}

/* Gives a feature. */
static HRESULT ty_GetFontFeature(IDWriteTypography *This, UINT32 i, DWRITE_FONT_FEATURE *f) {
  dw_typo *t = (dw_typo *)This;
  if (!f)
    return E_INVALIDARG;
  if (i >= t->n)
    return E_INVALIDARG;
  *f = t->f[i];
  return S_OK;
}

/* The ellipsis trimming sign. */

/* An inline object that draws "..." with the font of a format. */
typedef struct dw_ellipsis {
  const IDWriteInlineObjectVtbl *lpVtbl;
  LONG ref;
  IDWriteFontFace *face;
  FLOAT size;
  UINT16 glyphs[3];
  FLOAT adv[3];
  UINT32 n;
  float width, asc, desc;
} dw_ellipsis;

/* Makes the ellipsis trimming sign of a format. */
HRESULT dw_ellipsis_create(IDWriteTextFormat *fmt, IDWriteInlineObject **out) {
  dw_format_props p;
  dw_ellipsis *e;
  DWRITE_FONT_METRICS m;
  HRESULT hr;
  UINT32 cp = 0x2026, i;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!fmt)
    return E_INVALIDARG;
  hr = props_from_format(&p, fmt);
  if (FAILED(hr))
    return hr;
  e = (dw_ellipsis *)calloc(1, sizeof(*e));
  if (!e) {
    props_free(&p);
    return E_OUTOFMEMORY;
  }
  e->lpVtbl = &dwinline_vtbl;
  e->ref = 1;
  e->size = p.size;
  e->face = dw_match_face(p.coll, p.family, p.weight, p.stretch, p.style);
  props_free(&p);
  if (e->face) {
    DWRITE_GLYPH_METRICS gm;
    float s;
    IDWriteFontFace_GetMetrics(e->face, &m);
    s = m.designUnitsPerEm ? e->size / m.designUnitsPerEm : 0;
    e->asc = m.ascent * s;
    e->desc = m.descent * s;
    IDWriteFontFace_GetGlyphIndices(e->face, &cp, 1, &e->glyphs[0]);
    e->n = 1;
    if (!e->glyphs[0]) {
      cp = '.';
      IDWriteFontFace_GetGlyphIndices(e->face, &cp, 1, &e->glyphs[0]);
      e->glyphs[1] = e->glyphs[2] = e->glyphs[0];
      e->n = 3;
    }
    for (i = 0; i < e->n; i++) {
      memset(&gm, 0, sizeof(gm));
      IDWriteFontFace_GetDesignGlyphMetrics(e->face, &e->glyphs[i], 1, &gm, FALSE);
      e->adv[i] = gm.advanceWidth * s;
      e->width += e->adv[i];
    }
  }
  *out = (IDWriteInlineObject *)e;
  return S_OK;
}

/* Gives the interfaces of the sign. */
static HRESULT el_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteInlineObject, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_ellipsis *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG el_AddRef(IUnknown *This) {
  return (ULONG)++((dw_ellipsis *)This)->ref;
}

/* Removes a reference; frees the sign at 0. */
static ULONG el_Release(IUnknown *This) {
  dw_ellipsis *e = (dw_ellipsis *)This;
  LONG r = --e->ref;
  if (r == 0) {
    if (e->face)
      IDWriteFontFace_Release(e->face);
    free(e);
  }
  return (ULONG)r;
}

/* Draws the sign with a renderer. */
static HRESULT el_Draw(IDWriteInlineObject *This, void *ctx, IDWriteTextRenderer *r, FLOAT x, FLOAT y, BOOL sideways,
                       BOOL rtl, IUnknown *effect) {
  dw_ellipsis *e = (dw_ellipsis *)This;
  DWRITE_GLYPH_RUN run;
  (void)sideways;
  if (!r)
    return E_INVALIDARG;
  if (!e->face)
    return S_OK;
  memset(&run, 0, sizeof(run));
  run.fontFace = e->face;
  run.fontEmSize = e->size;
  run.glyphCount = e->n;
  run.glyphIndices = e->glyphs;
  run.glyphAdvances = e->adv;
  run.bidiLevel = rtl ? 1 : 0;
  return IDWriteTextRenderer_DrawGlyphRun(r, ctx, x, y + e->asc, DWRITE_MEASURING_MODE_NATURAL, &run, NULL, effect);
}

/* Gives the size of the sign. */
static HRESULT el_GetMetrics(IDWriteInlineObject *This, DWRITE_INLINE_OBJECT_METRICS *m) {
  dw_ellipsis *e = (dw_ellipsis *)This;
  if (!m)
    return E_INVALIDARG;
  m->width = e->width;
  m->height = e->asc + e->desc;
  m->baseline = e->asc;
  m->supportsSideways = FALSE;
  return S_OK;
}

/* Gives the overhangs of the sign: none. */
static HRESULT el_GetOverhangMetrics(IDWriteInlineObject *This, DWRITE_OVERHANG_METRICS *o) {
  (void)This;
  if (!o)
    return E_INVALIDARG;
  memset(o, 0, sizeof(*o));
  return S_OK;
}

/* Gives the break conditions of the sign. */
static HRESULT el_GetBreakConditions(IDWriteInlineObject *This, DWRITE_BREAK_CONDITION *before,
                                     DWRITE_BREAK_CONDITION *after) {
  (void)This;
  if (!before || !after)
    return E_INVALIDARG;
  *before = DWRITE_BREAK_CONDITION_NEUTRAL;
  *after = DWRITE_BREAK_CONDITION_NEUTRAL;
  return S_OK;
}

#include "dwrite_thunks_layout.h"
