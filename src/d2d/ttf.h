/* ttf.h - the TrueType font engine of softgfx DirectWrite.
 *
 * The engine reads TrueType (glyf) fonts and TrueType collections
 * from memory: the table directory, the character map (cmap), the
 * horizontal metrics (hhea, hmtx), the names (name), the OS/2 values
 * and the outlines of the glyphs (loca, glyf), with composite glyphs.
 * It does not read CFF outlines and does not use the hinting
 * instructions.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_TTF_H
#define SGFX_TTF_H

#include <stddef.h>
#include <stdint.h>

/* The tables that the engine uses. */
enum {
  TTF_HEAD,
  TTF_HHEA,
  TTF_HMTX,
  TTF_MAXP,
  TTF_CMAP,
  TTF_LOCA,
  TTF_GLYF,
  TTF_NAME,
  TTF_OS2,
  TTF_POST,
  TTF_CFF,
  TTF_VHEA,
  TTF_VMTX,
  TTF_NTABLES
};

/* A font face: pointers to its tables and the values of the header
 * tables. The memory of the tables belongs to the caller. */
typedef struct ttf_face {
  const uint8_t *tab[TTF_NTABLES];
  uint32_t len[TTF_NTABLES];
  uint16_t units_per_em;
  int16_t loca_long; /* indexToLocFormat */
  uint16_t num_glyphs;
  uint16_t num_hmetrics;
  int16_t hhea_ascender, hhea_descender, hhea_line_gap;
  const uint8_t *cmap; /* the subtable that the engine uses, or NULL */
  uint32_t cmap_len;
  int cmap_symbol;     /* 1 for a symbol character map (3, 0) */
} ttf_face;

/* The table directory of a face in a file: the offset and the length
 * of each table in the file. */
typedef struct ttf_dir {
  uint32_t off[TTF_NTABLES];
  uint32_t len[TTF_NTABLES];
} ttf_dir;

/* Gives the number of faces in a font file from its first bytes (at
 * least 12), or 0 when it is not a TrueType file or collection. */
uint32_t ttf_face_count(const uint8_t *data, size_t size);

/* Gives the offset of the table directory of face index in a file,
 * from the first bytes of the file. Gives 0 when there is no such
 * face (a valid offset is never 0 in a collection; for a single font
 * the offset is 0 and index must be 0: the function gives 1 as a
 * special value, refer to ttf_dir_offset_ok). */
int ttf_dir_offset(const uint8_t *data, size_t size, uint32_t index, uint32_t *offset);

/* Reads a table directory at the start of data (data is the directory
 * and the table records, at least 12 + 16 * numTables bytes). size is
 * the size of the whole file, for the checks. Gives 0 when it is not
 * valid. */
int ttf_read_dir(const uint8_t *data, size_t avail, size_t size, ttf_dir *dir);

/* Gives the number of bytes of a table directory from its first 12
 * bytes. */
size_t ttf_dir_size(const uint8_t *data);

/* Opens a face. Each table pointer can be NULL when the face does not
 * have the table. Gives 0 when the face is not usable (no head, hhea,
 * maxp; no glyf and no CFF). */
int ttf_open(ttf_face *f);

/* Opens face index of a font file in memory. Gives 0 on failure. */
int ttf_open_memory(ttf_face *f, const uint8_t *data, size_t size, uint32_t index);

/* Gives the glyph of a Unicode code point (0 when the font does not
 * have it). */
uint16_t ttf_glyph(const ttf_face *f, uint32_t cp);

/* Gives the advance width and the left side bearing of a glyph, in
 * font units. */
void ttf_hmetrics(const ttf_face *f, uint16_t glyph, uint16_t *advance, int16_t *lsb);

/* Gives the advance height and the top side bearing of a glyph (from
 * vhea and vmtx, or from the ascender and the descender). */
void ttf_vmetrics(const ttf_face *f, uint16_t glyph, uint16_t *advance, int16_t *tsb);

/* Gives the bounding box of a glyph in font units. Gives 0 for an
 * empty glyph. */
int ttf_glyph_box(const ttf_face *f, uint16_t glyph, int16_t box[4]);

/* The receiver of an outline. The points are in font units, with y up. */
typedef struct ttf_sink {
  void (*move)(void *ctx, float x, float y);
  void (*line)(void *ctx, float x, float y);
  void (*quad)(void *ctx, float cx, float cy, float x, float y);
  void (*close)(void *ctx);
  void *ctx;
} ttf_sink;

/* Sends the outline of a glyph to a sink. Each contour starts with
 * move and ends with close. Gives 0 when the outline is not valid. */
int ttf_outline(const ttf_face *f, uint16_t glyph, const ttf_sink *sink);

/* The values of the OS/2 and head tables that DirectWrite uses. */
typedef struct ttf_style {
  int weight;   /* 1 to 1000 */
  int stretch;  /* 1 to 9 */
  int style;    /* 0 normal, 1 oblique, 2 italic */
  int symbol;
} ttf_style;

/* Gives the weight, the stretch and the style of a face. */
void ttf_get_style(const ttf_face *f, ttf_style *s);

/* The metrics of a face, in font units, as DWRITE_FONT_METRICS. */
typedef struct ttf_metrics {
  int units_per_em;
  int ascent, descent, line_gap;
  int cap_height, x_height;
  int underline_pos, underline_size;
  int strike_pos, strike_size;
} ttf_metrics;

/* Gives the metrics of a face. */
void ttf_get_metrics(const ttf_face *f, ttf_metrics *m);

/* Gives a name of the face (a name ID of the name table) in UTF-16.
 * lang is a Windows language ID (0x409 for English) or 0 for the
 * first one. Writes at most cap units with a 0 at the end, and gives
 * the length (without the 0), or -1 when the name is not there. */
int ttf_name(const ttf_face *f, int id, int lang, uint16_t *out, int cap);

/* Gives the Windows language IDs of a name: writes at most cap IDs and
 * gives the number of IDs. A name in the Macintosh encoding gives 0x409. */
int ttf_name_langs(const ttf_face *f, int id, uint16_t *langs, int cap);

/* Gives the big-endian value at p. */
static inline uint16_t ttf_u16(const uint8_t *p) {
  return (uint16_t)((p[0] << 8) | p[1]);
}

/* Gives the big-endian value at p. */
static inline uint32_t ttf_u32(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* Gives the 4-character tag of a table as DWRITE_MAKE_OPENTYPE_TAG
 * makes it (the first character in the low byte). */
uint32_t ttf_tag_of(int table);

#endif /* SGFX_TTF_H */
