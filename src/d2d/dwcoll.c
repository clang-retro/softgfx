/* dwcoll.c - font collections, families, fonts and font lists of
 * softgfx DirectWrite, and the system font collection.
 *
 * The system font collection has the TrueType fonts of the folders of
 * the system:
 * - Windows: the Fonts folder of the Windows folder, then the TrueType
 *   fonts that GDI knows and that are not in that folder (GDI gives
 *   their data through GetFontData). Wine keeps its own fonts out of
 *   the Fonts folder, and Windows 10 can install fonts for one user.
 * - Unix and Mac OS X: the usual font folders (for example
 *   /usr/share/fonts and ~/.fonts), with their subfolders.
 * - DOS: C:\FONTS.
 * The environment variable SGFX_FONTS adds folders (separated by ';' on
 * Windows and DOS, and by ':' on the other systems).
 *
 * A family groups the fonts with the same typographic family name (or
 * the family name when there is no typographic name).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dw_int.h"

#ifndef SGFX_WINDOWS
#include <dirent.h>
#include <sys/stat.h>
#endif

static const IDWriteFontVtbl dwfont_vtbl;
static const IDWriteFontListVtbl dwlist_vtbl;
static const IDWriteFontFamilyVtbl dwfamily_vtbl;
static const IDWriteFontCollectionVtbl dwcoll_vtbl;

/* One font of a collection. */
typedef struct dw_entry {
  IDWriteFontFile *file;
  UINT32 index;
  DWRITE_FONT_FACE_TYPE type;
  DWRITE_FONT_WEIGHT weight;
  DWRITE_FONT_STRETCH stretch;
  DWRITE_FONT_STYLE style;
  int symbol;
  WCHAR *face_name;
  IDWriteFontFace *faces[4]; /* for each simulation, made when used */
} dw_entry;

/* A family of a collection. */
typedef struct dw_fam {
  UINT32 nnames;
  WCHAR **locales;
  WCHAR **names; /* names[0] is the English name */
  dw_entry *fonts;
  UINT32 nfont, cap;
} dw_fam;

/* A font collection. */
typedef struct dw_coll {
  const IDWriteFontCollectionVtbl *lpVtbl;
  LONG ref;
  dw_fam *fams;
  UINT32 nfam, cap;
} dw_coll;

/* A font of a family (IDWriteFont). */
typedef struct dw_font {
  const IDWriteFontVtbl *lpVtbl;
  LONG ref;
  dw_coll *coll;
  UINT32 fam, idx;
  DWRITE_FONT_SIMULATIONS sims;
} dw_font;

/* A list of fonts of a family (IDWriteFontList), or a family
 * (IDWriteFontFamily: all the fonts of the family). */
typedef struct dw_list {
  const void *lpVtbl;
  LONG ref;
  dw_coll *coll;
  UINT32 fam;
  UINT32 n;
  UINT32 *idx;
  DWRITE_FONT_SIMULATIONS *sims;
} dw_list;

/* Making collections. */

/* Makes an empty collection. */
static dw_coll *coll_new(void) {
  dw_coll *c = (dw_coll *)calloc(1, sizeof(*c));
  if (c) {
    c->lpVtbl = &dwcoll_vtbl;
    c->ref = 1;
  }
  return c;
}

/* Finds a family by its English name. Gives its index or -1. */
static long find_family(const dw_coll *c, const WCHAR *name) {
  UINT32 i, k;
  for (i = 0; i < c->nfam; i++)
    for (k = 0; k < c->fams[i].nnames; k++)
      if (!dw_wcasecmp(c->fams[i].names[k], name))
        return (long)i;
  return -1;
}

/* Adds a family with names (names[0] is English). Gives its index or -1. */
static long add_family(dw_coll *c, UINT32 n, WCHAR **locales, WCHAR **names) {
  dw_fam *f;
  if (c->nfam == c->cap) {
    UINT32 cap = c->cap ? c->cap * 2 : 32;
    dw_fam *nf = (dw_fam *)realloc(c->fams, cap * sizeof(dw_fam));
    if (!nf)
      return -1;
    c->fams = nf;
    c->cap = cap;
  }
  f = &c->fams[c->nfam];
  memset(f, 0, sizeof(*f));
  f->nnames = n;
  f->locales = locales;
  f->names = names;
  return (long)c->nfam++;
}

/* Reads a name of a face in English, or NULL. */
static WCHAR *face_name(const ttf_face *t, int id) {
  uint16_t buf[256];
  int n = ttf_name(t, id, 0x409, buf, 256);
  return n > 0 ? dw_wndup((const WCHAR *)buf, (UINT32)n) : NULL;
}

/* Adds a face to a collection from its tables (name, OS/2 and head are
 * used). The collection keeps a reference to file. */
static void add_face(dw_coll *c, const ttf_face *t, IDWriteFontFile *file, UINT32 index, DWRITE_FONT_FACE_TYPE type) {
  int id = 16, sub = 17;
  WCHAR *fam = face_name(t, 16), *fname;
  long fi;
  dw_fam *f;
  dw_entry *e;
  ttf_style st;
  UINT32 k;
  if (!fam) {
    id = 1;
    sub = 2;
    fam = face_name(t, 1);
  }
  if (!fam)
    return;
  fname = face_name(t, sub);
  if (!fname && sub == 17)
    fname = face_name(t, 2);
  if (!fname)
    fname = dw_from_utf8("Regular");
  ttf_get_style(t, &st);
  fi = find_family(c, fam);
  if (fi < 0) {
    /* The localized names of the family. */
    uint16_t lg[32], buf[256];
    int nl = ttf_name_langs(t, id, lg, 32), i;
    WCHAR **locs = (WCHAR **)calloc((size_t)nl + 2, sizeof(WCHAR *));
    WCHAR **names = (WCHAR **)calloc((size_t)nl + 2, sizeof(WCHAR *));
    UINT32 n = 0;
    if (!locs || !names) {
      free(locs);
      free(names);
      free(fam);
      free(fname);
      return;
    }
    locs[n] = dw_from_utf8("en-us");
    names[n++] = fam;
    for (i = 0; i < nl; i++) {
      const char *loc = dw_locale_of_lang(lg[i]);
      int len;
      if (!loc || lg[i] == 0x409)
        continue;
      len = ttf_name(t, id, lg[i], buf, 256);
      if (len <= 0)
        continue;
      locs[n] = dw_from_utf8(loc);
      names[n++] = dw_wndup((const WCHAR *)buf, (UINT32)len);
    }
    fi = add_family(c, n, locs, names);
    if (fi < 0) {
      for (k = 0; k < n; k++) {
        free(locs[k]);
        free(names[k]);
      }
      free(locs);
      free(names);
      free(fname);
      return;
    }
  } else
    free(fam);
  f = &c->fams[fi];
  /* The same weight, stretch and style: keep the first font. */
  for (k = 0; k < f->nfont; k++)
    if ((int)f->fonts[k].weight == st.weight && (int)f->fonts[k].stretch == st.stretch &&
        (int)f->fonts[k].style == st.style) {
      free(fname);
      return;
    }
  if (f->nfont == f->cap) {
    UINT32 cap = f->cap ? f->cap * 2 : 4;
    dw_entry *ne = (dw_entry *)realloc(f->fonts, cap * sizeof(dw_entry));
    if (!ne) {
      free(fname);
      return;
    }
    f->fonts = ne;
    f->cap = cap;
  }
  e = &f->fonts[f->nfont++];
  memset(e, 0, sizeof(*e));
  e->file = file;
  IDWriteFontFile_AddRef(file);
  e->index = index;
  e->type = type;
  e->weight = (DWRITE_FONT_WEIGHT)st.weight;
  e->stretch = (DWRITE_FONT_STRETCH)st.stretch;
  e->style = (DWRITE_FONT_STYLE)st.style;
  e->symbol = st.symbol;
  e->face_name = fname;
}

/* Adds all the faces of a font file in memory. */
static void add_file_memory(dw_coll *c, IDWriteFontFile *file, const uint8_t *data, size_t size) {
  uint32_t n = ttf_face_count(data, size), i;
  for (i = 0; i < n; i++) {
    ttf_face t;
    if (ttf_open_memory(&t, data, size, i) && t.tab[TTF_GLYF])
      add_face(c, &t, file, i,
               n > 1 || ttf_u32(data) == 0x74746366u ? DWRITE_FONT_FACE_TYPE_TRUETYPE_COLLECTION
                                                      : DWRITE_FONT_FACE_TYPE_TRUETYPE);
  }
}

/* Reads len bytes at off of a file into new memory. */
static uint8_t *read_at(FILE *fp, uint32_t off, uint32_t len) {
  uint8_t *b;
  if (!len || len > 0x1000000)
    return NULL;
  b = (uint8_t *)malloc(len);
  if (!b)
    return NULL;
  if (fseek(fp, (long)off, SEEK_SET) != 0 || fread(b, 1, len, fp) != len) {
    free(b);
    return NULL;
  }
  return b;
}

/* Adds the faces of a font file of the system. Only the table
 * directory and the tables head, hhea, maxp, name and OS/2 are read. */
static void add_system_file(dw_coll *c, const char *path) {
  FILE *fp = fopen(path, "rb");
  uint8_t head[12], *offs = NULL;
  uint32_t n, i;
  long size;
  IDWriteFontFile *file = NULL;
  WCHAR *wpath;
  if (!fp)
    return;
  if (fseek(fp, 0, SEEK_END) != 0 || (size = ftell(fp)) < 12 || fseek(fp, 0, SEEK_SET) != 0 ||
      fread(head, 1, 12, fp) != 12) {
    fclose(fp);
    return;
  }
  n = ttf_u32(head) == 0x74746366u ? ttf_u32(head + 8) : 1;
  if (!n || n > 256 || (ttf_u32(head) != 0x74746366u && !ttf_face_count(head, 12))) {
    fclose(fp);
    return;
  }
  if (ttf_u32(head) == 0x74746366u && !(offs = read_at(fp, 12, n * 4))) {
    fclose(fp);
    return;
  }
#ifdef SGFX_WINDOWS
  {
    int m = MultiByteToWideChar(CP_ACP, 0, path, -1, NULL, 0);
    wpath = (WCHAR *)malloc((size_t)(m > 0 ? m : 1) * sizeof(WCHAR));
    if (wpath)
      MultiByteToWideChar(CP_ACP, 0, path, -1, (LPWSTR)wpath, m);
  }
#else
  wpath = dw_from_utf8(path);
#endif
  if (!wpath || FAILED(dw_file_from_path(wpath, &file))) {
    free(wpath);
    free(offs);
    fclose(fp);
    return;
  }
  free(wpath);
  for (i = 0; i < n; i++) {
    uint32_t off = offs ? ttf_u32(offs + i * 4) : 0;
    uint8_t dh[12], *dir;
    ttf_dir d;
    ttf_face t;
    uint8_t *tabs[TTF_NTABLES];
    int k, need[] = {TTF_HEAD, TTF_HHEA, TTF_MAXP, TTF_NAME, TTF_OS2};
    if (fseek(fp, (long)off, SEEK_SET) != 0 || fread(dh, 1, 12, fp) != 12)
      continue;
    dir = read_at(fp, off, (uint32_t)ttf_dir_size(dh));
    if (!dir)
      continue;
    if (!ttf_read_dir(dir, ttf_dir_size(dh), (size_t)size, &d) || !d.len[TTF_GLYF] || !d.len[TTF_LOCA]) {
      free(dir);
      continue;
    }
    free(dir);
    memset(&t, 0, sizeof(t));
    memset(tabs, 0, sizeof(tabs));
    for (k = 0; k < (int)(sizeof(need) / sizeof(need[0])); k++) {
      int tb = need[k];
      tabs[tb] = read_at(fp, d.off[tb], d.len[tb]);
      t.tab[tb] = tabs[tb];
      t.len[tb] = tabs[tb] ? d.len[tb] : 0;
    }
    if (t.tab[TTF_HEAD] && t.tab[TTF_HHEA] && t.tab[TTF_MAXP] && t.tab[TTF_NAME])
      add_face(c, &t, file, i, offs ? DWRITE_FONT_FACE_TYPE_TRUETYPE_COLLECTION : DWRITE_FONT_FACE_TYPE_TRUETYPE);
    for (k = 0; k < TTF_NTABLES; k++)
      free(tabs[k]);
  }
  IDWriteFontFile_Release(file);
  free(offs);
  fclose(fp);
}

/* Tells if a file name ends with a font extension. */
static int font_name(const char *name) {
  size_t n = strlen(name);
  const char *e;
  if (n < 5)
    return 0;
  e = name + n - 4;
  return e[0] == '.' && (e[1] | 32) == 't' && (e[2] | 32) == 't' && ((e[3] | 32) == 'f' || (e[3] | 32) == 'c');
}

/* Adds the fonts of a folder and its subfolders. */
static void scan_dir(dw_coll *c, const char *dir, int depth) {
  size_t dl = strlen(dir);
  char *path;
  if (depth > 6 || !dl)
    return;
#ifdef SGFX_WINDOWS
  {
    WIN32_FIND_DATAA fd;
    HANDLE h;
    char *pat = (char *)malloc(dl + 3);
    if (!pat)
      return;
    memcpy(pat, dir, dl);
    strcpy(pat + dl, "\\*");
    h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h == INVALID_HANDLE_VALUE)
      return;
    do {
      if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, ".."))
        continue;
      path = (char *)malloc(dl + strlen(fd.cFileName) + 2);
      if (!path)
        break;
      sprintf(path, "%s\\%s", dir, fd.cFileName);
      if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        scan_dir(c, path, depth + 1);
      else if (font_name(fd.cFileName))
        add_system_file(c, path);
      free(path);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
  }
#else
  {
    DIR *d = opendir(dir);
    struct dirent *e;
    if (!d)
      return;
    while ((e = readdir(d)) != NULL) {
      struct stat st;
      if (e->d_name[0] == '.')
        continue;
      path = (char *)malloc(dl + strlen(e->d_name) + 2);
      if (!path)
        break;
#ifdef __MSDOS__
      sprintf(path, "%s\\%s", dir, e->d_name);
#else
      sprintf(path, "%s/%s", dir, e->d_name);
#endif
      if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode))
          scan_dir(c, path, depth + 1);
        else if (font_name(e->d_name))
          add_system_file(c, path);
      }
      free(path);
    }
    closedir(d);
  }
#endif
}

/* Adds the folders of a list (SGFX_FONTS). */
static void scan_list(dw_coll *c, const char *list) {
#if defined(SGFX_WINDOWS) || defined(__MSDOS__)
  const char sep = ';';
#else
  const char sep = ':';
#endif
  while (list && *list) {
    const char *e = strchr(list, sep);
    size_t n = e ? (size_t)(e - list) : strlen(list);
    char *d = (char *)malloc(n + 1);
    if (!d)
      return;
    memcpy(d, list, n);
    d[n] = 0;
    scan_dir(c, d, 0);
    free(d);
    list = e ? e + 1 : NULL;
  }
}

#if !defined(SGFX_WINDOWS) && !defined(__MSDOS__)
/* Adds a folder in the home folder. */
static void scan_home(dw_coll *c, const char *sub) {
  const char *home = getenv("HOME");
  char *d;
  if (!home || !*home)
    return;
  d = (char *)malloc(strlen(home) + strlen(sub) + 2);
  if (!d)
    return;
  sprintf(d, "%s/%s", home, sub);
  scan_dir(c, d, 0);
  free(d);
}
#endif

#ifdef SGFX_WINDOWS
/* The GDI fonts. */

/* The names of the TrueType families that GDI knows. */
typedef struct gdi_names {
  char (*name)[LF_FACESIZE];
  size_t n, cap;
} gdi_names;

/* The font data that the collection got from GDI. The data is never
 * freed, because the system collection is never freed. */
typedef struct gdi_blob {
  uint8_t *data;
  DWORD size;
} gdi_blob;

static gdi_blob *gdi_blobs;
static size_t gdi_nblobs;

/* Adds the name of a TrueType family that EnumFontFamiliesExA gives. */
static int CALLBACK gdi_family(const LOGFONTA *lf, const TEXTMETRICA *tm, DWORD type, LPARAM lp) {
  gdi_names *g = (gdi_names *)lp;
  size_t i;
  (void)tm;
  if (!(type & TRUETYPE_FONTTYPE) || lf->lfFaceName[0] == '@' || !lf->lfFaceName[0])
    return 1;
  for (i = 0; i < g->n; i++)
    if (!strcmp(g->name[i], lf->lfFaceName))
      return 1;
  if (g->n == g->cap) {
    size_t cap = g->cap ? g->cap * 2 : 64;
    char(*p)[LF_FACESIZE] = (char(*)[LF_FACESIZE])realloc(g->name, cap * LF_FACESIZE);
    if (!p)
      return 0;
    g->name = p;
    g->cap = cap;
  }
  memcpy(g->name[g->n], lf->lfFaceName, LF_FACESIZE);
  g->name[g->n][LF_FACESIZE - 1] = 0;
  g->n++;
  return 1;
}

/* Reads the font file of the font that is selected into a DC (the
 * whole collection for a font of a .ttc file) and adds its faces,
 * unless the collection already has the same data. */
static void gdi_add_selected(dw_coll *c, HDC dc) {
  static const DWORD ttcf = 0x66637474u; /* the tag 'ttcf' */
  DWORD table = ttcf, size = GetFontData(dc, ttcf, 0, NULL, 0);
  uint8_t *data;
  IDWriteFontFile *file = NULL;
  gdi_blob *nb;
  size_t i;
  if (size == GDI_ERROR || size == 0) {
    table = 0;
    size = GetFontData(dc, 0, 0, NULL, 0);
  }
  if (size == GDI_ERROR || size < 12 || size > 0x4000000u)
    return;
  data = (uint8_t *)malloc(size);
  if (!data)
    return;
  if (GetFontData(dc, table, 0, data, size) != size) {
    free(data);
    return;
  }
  for (i = 0; i < gdi_nblobs; i++)
    if (gdi_blobs[i].size == size && !memcmp(gdi_blobs[i].data, data, size)) {
      free(data);
      return;
    }
  nb = (gdi_blob *)realloc(gdi_blobs, (gdi_nblobs + 1) * sizeof(*nb));
  if (!nb || FAILED(dw_file_from_memory(data, size, &file))) {
    if (nb)
      gdi_blobs = nb;
    free(data);
    return;
  }
  gdi_blobs = nb;
  gdi_blobs[gdi_nblobs].data = data;
  gdi_blobs[gdi_nblobs].size = size;
  gdi_nblobs++;
  add_file_memory(c, file, data, size);
  IDWriteFontFile_Release(file);
}

/* Adds the TrueType fonts that GDI knows and that the collection does
 * not have yet. For each family, it reads the regular, bold, italic
 * and bold italic fonts. When GDI gives the same file for two of them,
 * the file is added one time. */
static void scan_gdi(dw_coll *c) {
  gdi_names g;
  LOGFONTA lf;
  HDC dc = CreateCompatibleDC(NULL);
  size_t i;
  int k;
  if (!dc)
    return;
  memset(&g, 0, sizeof(g));
  memset(&lf, 0, sizeof(lf));
  lf.lfCharSet = DEFAULT_CHARSET;
  EnumFontFamiliesExA(dc, &lf, (FONTENUMPROCA)gdi_family, (LPARAM)&g, 0);
  for (i = 0; i < g.n; i++) {
    WCHAR wname[LF_FACESIZE];
    if (!MultiByteToWideChar(CP_ACP, 0, g.name[i], -1, (LPWSTR)wname, LF_FACESIZE))
      continue;
    if (find_family(c, wname) >= 0)
      continue;
    for (k = 0; k < 4; k++) {
      HFONT f, old;
      char face[LF_FACESIZE];
      memset(&lf, 0, sizeof(lf));
      lf.lfHeight = -16;
      lf.lfWeight = (k & 1) ? FW_BOLD : FW_NORMAL;
      lf.lfItalic = (BYTE)((k & 2) ? 1 : 0);
      lf.lfCharSet = DEFAULT_CHARSET;
      lf.lfOutPrecision = OUT_TT_ONLY_PRECIS;
      memcpy(lf.lfFaceName, g.name[i], LF_FACESIZE);
      f = CreateFontIndirectA(&lf);
      if (!f)
        continue;
      old = (HFONT)SelectObject(dc, f);
      /* GDI can give a different font when it has no font of the name. */
      if (GetTextFaceA(dc, LF_FACESIZE, face) && !strcmp(face, g.name[i]))
        gdi_add_selected(c, dc);
      SelectObject(dc, old);
      DeleteObject(f);
    }
  }
  free(g.name);
  DeleteDC(dc);
}
#endif

/* The system collection. */
static dw_coll *system_coll;

/* Gives the system collection. */
HRESULT dw_system_collection(IDWriteFontCollection **out) {
  if (!system_coll) {
    dw_coll *c = coll_new();
    if (!c)
      return E_OUTOFMEMORY;
    scan_list(c, getenv("SGFX_FONTS"));
#ifdef SGFX_WINDOWS
    {
      char win[MAX_PATH + 8];
      UINT n = GetWindowsDirectoryA(win, MAX_PATH);
      if (n && n < MAX_PATH) {
        strcpy(win + n, "\\Fonts");
        scan_dir(c, win, 0);
      }
      scan_gdi(c);
    }
#elif defined(__MSDOS__)
    scan_dir(c, "C:\\FONTS", 0);
#else
    {
      static const char *const dirs[] = {
          "/usr/share/fonts", "/usr/local/share/fonts", "/usr/X11R6/lib/X11/fonts/TTF",
          "/usr/X11R6/lib/X11/fonts/truetype", "/usr/lib/X11/fonts/TrueType", "/usr/openwin/lib/X11/fonts/TrueType",
          "/usr/pkg/share/fonts", "/Library/Fonts", "/System/Library/Fonts", NULL};
      int i;
      for (i = 0; dirs[i]; i++)
        scan_dir(c, dirs[i], 0);
      scan_home(c, ".fonts");
      scan_home(c, ".local/share/fonts");
      scan_home(c, "Library/Fonts");
    }
#endif
    system_coll = c; /* the static reference: the collection is never freed */
  }
  system_coll->ref++;
  *out = (IDWriteFontCollection *)system_coll;
  return S_OK;
}

/* Makes a collection from the font files of an enumerator. */
HRESULT dw_collection_from_enum(IDWriteFontFileEnumerator *en, IDWriteFontCollection **out) {
  dw_coll *c = coll_new();
  BOOL more = FALSE;
  *out = NULL;
  if (!c)
    return E_OUTOFMEMORY;
  while (SUCCEEDED(IDWriteFontFileEnumerator_MoveNext(en, &more)) && more) {
    IDWriteFontFile *file = NULL;
    IDWriteFontFileLoader *loader = NULL;
    IDWriteFontFileStream *s = NULL;
    const void *key = NULL, *p = NULL;
    void *ctx = NULL;
    UINT32 ks = 0;
    UINT64 size = 0;
    if (FAILED(IDWriteFontFileEnumerator_GetCurrentFontFile(en, &file)) || !file)
      continue;
    if (SUCCEEDED(IDWriteFontFile_GetReferenceKey(file, &key, &ks)) &&
        SUCCEEDED(IDWriteFontFile_GetLoader(file, &loader)) &&
        SUCCEEDED(IDWriteFontFileLoader_CreateStreamFromKey(loader, key, ks, &s)) &&
        SUCCEEDED(IDWriteFontFileStream_GetFileSize(s, &size)) && size >= 12 && size < 0x7FFFFFFF &&
        SUCCEEDED(IDWriteFontFileStream_ReadFileFragment(s, &p, 0, size, &ctx))) {
      add_file_memory(c, file, (const uint8_t *)p, (size_t)size);
      IDWriteFontFileStream_ReleaseFileFragment(s, ctx);
    }
    if (s)
      IDWriteFontFileStream_Release(s);
    if (loader)
      IDWriteFontFileLoader_Release(loader);
    IDWriteFontFile_Release(file);
  }
  *out = (IDWriteFontCollection *)c;
  return S_OK;
}

/* Font matching. */

/* Gives the distance of a stretch to the requested stretch. */
static int stretch_dist(int have, int want) {
  int d = have - want;
  if (want <= 5)
    return d <= 0 ? -d : 100 + d;
  return d >= 0 ? d : 100 - d;
}

/* Gives the distance of a style to the requested style. */
static int style_dist(int have, int want) {
  static const int order[3][3] = {{0, 1, 2}, /* normal: normal, oblique, italic */
                                  {2, 0, 1}, /* oblique: oblique, italic, normal */
                                  {2, 1, 0}}; /* italic: italic, oblique, normal */
  if (want < 0 || want > 2 || have < 0 || have > 2)
    return 3;
  return order[want][have];
}

/* Gives the distance of a weight to the requested weight (the rules of
 * CSS). */
static int weight_dist(int have, int want) {
  if (have == want)
    return 0;
  if (want >= 400 && want <= 500) {
    if (have > want && have <= 500)
      return have - want;
    if (have < want)
      return 1000 + want - have;
    return 2000 + have - want;
  }
  if (want < 400)
    return have < want ? want - have : 1000 + have - want;
  return have > want ? have - want : 1000 + want - have;
}

/* Gives 1 when font a fits the request better than font b. */
static int better(const dw_entry *a, const dw_entry *b, int w, int st, int sy) {
  int da = stretch_dist(a->stretch, st), db = stretch_dist(b->stretch, st);
  if (da != db)
    return da < db;
  da = style_dist(a->style, sy);
  db = style_dist(b->style, sy);
  if (da != db)
    return da < db;
  return weight_dist(a->weight, w) < weight_dist(b->weight, w);
}

/* Gives the simulations that make a font look like the request. */
static DWRITE_FONT_SIMULATIONS sims_for(const dw_entry *e, int w, int sy) {
  int s = 0;
  if (w >= 600 && e->weight < 500)
    s |= DWRITE_FONT_SIMULATIONS_BOLD;
  if (sy != DWRITE_FONT_STYLE_NORMAL && e->style == DWRITE_FONT_STYLE_NORMAL)
    s |= DWRITE_FONT_SIMULATIONS_OBLIQUE;
  return (DWRITE_FONT_SIMULATIONS)s;
}

/* Makes a font object. */
static HRESULT font_new(dw_coll *c, UINT32 fam, UINT32 idx, DWRITE_FONT_SIMULATIONS sims, IDWriteFont **out) {
  dw_font *f = (dw_font *)calloc(1, sizeof(*f));
  *out = NULL;
  if (!f)
    return E_OUTOFMEMORY;
  f->lpVtbl = &dwfont_vtbl;
  f->ref = 1;
  f->coll = c;
  c->ref++;
  f->fam = fam;
  f->idx = idx;
  f->sims = sims;
  *out = (IDWriteFont *)f;
  return S_OK;
}

/* Makes a list or a family object. */
static dw_list *list_new(dw_coll *c, UINT32 fam, UINT32 n, const void *vtbl) {
  dw_list *l = (dw_list *)calloc(1, sizeof(*l));
  if (!l)
    return NULL;
  l->idx = (UINT32 *)calloc(n + 1, sizeof(UINT32));
  l->sims = (DWRITE_FONT_SIMULATIONS *)calloc(n + 1, sizeof(DWRITE_FONT_SIMULATIONS));
  if (!l->idx || !l->sims) {
    free(l->idx);
    free(l->sims);
    free(l);
    return NULL;
  }
  l->lpVtbl = vtbl;
  l->ref = 1;
  l->coll = c;
  c->ref++;
  l->fam = fam;
  l->n = n;
  return l;
}

/* Gives the face of a font entry with simulations (made on use). */
static HRESULT entry_face(dw_entry *e, DWRITE_FONT_SIMULATIONS sims, IDWriteFontFace **out) {
  int k = (int)sims & 3;
  *out = NULL;
  if (!e->faces[k]) {
    HRESULT hr = dw_face_create(e->type, 1, &e->file, e->index, sims, &e->faces[k]);
    if (FAILED(hr))
      return hr;
  }
  *out = e->faces[k];
  IDWriteFontFace_AddRef(*out);
  return S_OK;
}

/* The families of the systems that can replace a family that is not
 * there: sans-serif (the default), serif and monospace. */
static const char *const sans_subst[] = {"Segoe UI", "Tahoma", "Arial", "Liberation Sans", "DejaVu Sans",
                                         "Verdana", "Noto Sans", "FreeSans", "Bitstream Vera Sans", "Helvetica",
                                         "Nimbus Sans", "Nimbus Sans L", "Lucida Grande", "Geneva", NULL};
static const char *const serif_names[] = {"Times New Roman", "Times", "Georgia", "Cambria", "Garamond",
                                          "Book Antiqua", "serif", NULL};
static const char *const serif_subst[] = {"Times New Roman", "Liberation Serif", "DejaVu Serif", "Noto Serif",
                                          "FreeSerif", "Nimbus Roman", "Nimbus Roman No9 L", "Times",
                                          "Bitstream Vera Serif", NULL};
static const char *const mono_names[] = {"Courier New", "Courier", "Consolas", "Lucida Console", "Fixedsys",
                                         "Terminal", "monospace", NULL};
static const char *const mono_subst[] = {"Courier New", "Consolas", "Liberation Mono", "DejaVu Sans Mono",
                                         "Noto Sans Mono", "FreeMono", "Nimbus Mono PS", "Nimbus Mono L",
                                         "Courier", "Bitstream Vera Sans Mono", "Menlo", "Monaco", NULL};
static const char *const fallback_names[] = {
    "Segoe UI Symbol", "Arial Unicode MS", "DejaVu Sans", "Noto Sans", "Noto Sans CJK SC", "Noto Sans CJK JP",
    "WenQuanYi Zen Hei", "WenQuanYi Micro Hei", "Droid Sans Fallback", "Microsoft YaHei", "SimSun", "MS Gothic",
    "MS UI Gothic", "Malgun Gothic", "Gulim", "FreeSans", "FreeSerif", "Symbol", NULL};

/* Tells if a name is in a list of names. */
static int name_in(const WCHAR *name, const char *const *list) {
  for (; *list; list++) {
    WCHAR *w = dw_from_utf8(*list);
    int same = w && !dw_wcasecmp(w, name);
    free(w);
    if (same)
      return 1;
  }
  return 0;
}

/* Finds the first family of a list in a collection. */
static IDWriteFontFamily *family_of_list(IDWriteFontCollection *c, const char *const *list) {
  for (; *list; list++) {
    WCHAR *w = dw_from_utf8(*list);
    UINT32 i = 0;
    BOOL exists = FALSE;
    IDWriteFontFamily *f = NULL;
    if (w && SUCCEEDED(IDWriteFontCollection_FindFamilyName(c, w, &i, &exists)) && exists &&
        SUCCEEDED(IDWriteFontCollection_GetFontFamily(c, i, &f)) && f) {
      free(w);
      return f;
    }
    free(w);
  }
  return NULL;
}

/* Gives the face of the font of a family nearest to a request. */
static IDWriteFontFace *family_face(IDWriteFontFamily *fam, DWRITE_FONT_WEIGHT w, DWRITE_FONT_STRETCH st,
                                    DWRITE_FONT_STYLE sy) {
  IDWriteFont *font = NULL;
  IDWriteFontFace *face = NULL;
  if (SUCCEEDED(IDWriteFontFamily_GetFirstMatchingFont(fam, w, st, sy, &font)) && font) {
    if (FAILED(IDWriteFont_CreateFontFace(font, &face)))
      face = NULL;
    IDWriteFont_Release(font);
  }
  return face;
}

/* Gives the font face nearest to a request. */
IDWriteFontFace *dw_match_face(IDWriteFontCollection *coll, const WCHAR *family, DWRITE_FONT_WEIGHT w,
                               DWRITE_FONT_STRETCH st, DWRITE_FONT_STYLE sy) {
  IDWriteFontCollection *sys = NULL, *c = coll;
  IDWriteFontFamily *fam = NULL;
  IDWriteFontFace *face = NULL;
  UINT32 i = 0;
  BOOL exists = FALSE;
  if (FAILED(dw_system_collection(&sys)))
    return NULL;
  if (!c)
    c = sys;
  if (family && SUCCEEDED(IDWriteFontCollection_FindFamilyName(c, family, &i, &exists)) && exists)
    IDWriteFontCollection_GetFontFamily(c, i, &fam);
  if (!fam && c != sys && family && SUCCEEDED(IDWriteFontCollection_FindFamilyName(sys, family, &i, &exists)) &&
      exists)
    IDWriteFontCollection_GetFontFamily(sys, i, &fam);
  if (!fam && family) {
    if (name_in(family, mono_names))
      fam = family_of_list(sys, mono_subst);
    else if (name_in(family, serif_names))
      fam = family_of_list(sys, serif_subst);
  }
  if (!fam)
    fam = family_of_list(sys, sans_subst);
  if (!fam && IDWriteFontCollection_GetFontFamilyCount(sys) > 0)
    IDWriteFontCollection_GetFontFamily(sys, 0, &fam);
  if (fam) {
    face = family_face(fam, w, st, sy);
    IDWriteFontFamily_Release(fam);
  }
  IDWriteFontCollection_Release(sys);
  return face;
}

/* Gives a fallback face with the glyph of a code point. */
IDWriteFontFace *dw_fallback_face(UINT32 cp, DWRITE_FONT_WEIGHT w, DWRITE_FONT_STRETCH st, DWRITE_FONT_STYLE sy) {
  IDWriteFontCollection *sys = NULL;
  IDWriteFontFace *face = NULL;
  const char *const *n;
  if (FAILED(dw_system_collection(&sys)))
    return NULL;
  for (n = fallback_names; *n && !face; n++) {
    const char *one[2];
    IDWriteFontFamily *fam;
    one[0] = *n;
    one[1] = NULL;
    fam = family_of_list(sys, one);
    if (fam) {
      UINT16 g = 0;
      face = family_face(fam, w, st, sy);
      IDWriteFontFamily_Release(fam);
      if (face && (FAILED(IDWriteFontFace_GetGlyphIndices(face, &cp, 1, &g)) || !g)) {
        IDWriteFontFace_Release(face);
        face = NULL;
      }
    }
  }
  IDWriteFontCollection_Release(sys);
  return face;
}

/* The collection object. */

/* Gives the interfaces of a collection. */
static HRESULT col_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontCollection, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_coll *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG col_AddRef(IUnknown *This) {
  return (ULONG)++((dw_coll *)This)->ref;
}

/* Removes a reference; frees the collection at 0. */
static ULONG col_Release(IUnknown *This) {
  dw_coll *c = (dw_coll *)This;
  LONG r = --c->ref;
  UINT32 i, k, s;
  if (r == 0) {
    for (i = 0; i < c->nfam; i++) {
      dw_fam *f = &c->fams[i];
      for (k = 0; k < f->nnames; k++) {
        free(f->locales[k]);
        free(f->names[k]);
      }
      free(f->locales);
      free(f->names);
      for (k = 0; k < f->nfont; k++) {
        for (s = 0; s < 4; s++)
          if (f->fonts[k].faces[s])
            IDWriteFontFace_Release(f->fonts[k].faces[s]);
        IDWriteFontFile_Release(f->fonts[k].file);
        free(f->fonts[k].face_name);
      }
      free(f->fonts);
    }
    free(c->fams);
    free(c);
  }
  return (ULONG)r;
}

/* Gives the number of families. */
static UINT32 col_GetFontFamilyCount(IDWriteFontCollection *This) {
  return ((dw_coll *)This)->nfam;
}

/* Makes the family object of a family. */
static HRESULT family_new(dw_coll *c, UINT32 fam, IDWriteFontFamily **out) {
  dw_list *l;
  UINT32 i;
  *out = NULL;
  l = list_new(c, fam, c->fams[fam].nfont, &dwfamily_vtbl);
  if (!l)
    return E_OUTOFMEMORY;
  for (i = 0; i < l->n; i++)
    l->idx[i] = i;
  *out = (IDWriteFontFamily *)l;
  return S_OK;
}

/* Gives a family. */
static HRESULT col_GetFontFamily(IDWriteFontCollection *This, UINT32 i, IDWriteFontFamily **out) {
  dw_coll *c = (dw_coll *)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (i >= c->nfam)
    return E_FAIL;
  return family_new(c, i, out);
}

/* Finds a family by a name in any language. */
static HRESULT col_FindFamilyName(IDWriteFontCollection *This, const WCHAR *name, UINT32 *index, BOOL *exists) {
  long i;
  if (!name || !index || !exists)
    return E_INVALIDARG;
  i = find_family((dw_coll *)This, name);
  *exists = i >= 0;
  *index = i >= 0 ? (UINT32)i : UINT32_MAX;
  return S_OK;
}

/* Tells if two font files are the same file. */
static int same_file(IDWriteFontFile *a, IDWriteFontFile *b) {
  const void *ka = NULL, *kb = NULL;
  UINT32 sa = 0, sb = 0;
  IDWriteFontFileLoader *la = NULL, *lb = NULL;
  int same;
  if (a == b)
    return 1;
  if (FAILED(IDWriteFontFile_GetReferenceKey(a, &ka, &sa)) || FAILED(IDWriteFontFile_GetReferenceKey(b, &kb, &sb)))
    return 0;
  if (sa != sb || (sa && memcmp(ka, kb, sa)))
    return 0;
  IDWriteFontFile_GetLoader(a, &la);
  IDWriteFontFile_GetLoader(b, &lb);
  same = la == lb;
  if (la)
    IDWriteFontFileLoader_Release(la);
  if (lb)
    IDWriteFontFileLoader_Release(lb);
  return same;
}

/* Gives the font of a font face. */
static HRESULT col_GetFontFromFontFace(IDWriteFontCollection *This, IDWriteFontFace *face, IDWriteFont **out) {
  dw_coll *c = (dw_coll *)This;
  IDWriteFontFile *file = NULL;
  UINT32 n = 1, i, k, index;
  if (!face || !out)
    return E_INVALIDARG;
  *out = NULL;
  if (FAILED(IDWriteFontFace_GetFiles(face, &n, &file)) || !file)
    return DWRITE_E_NOFONT;
  index = IDWriteFontFace_GetIndex(face);
  for (i = 0; i < c->nfam; i++)
    for (k = 0; k < c->fams[i].nfont; k++) {
      dw_entry *e = &c->fams[i].fonts[k];
      if (e->index == index && same_file(e->file, file)) {
        IDWriteFontFile_Release(file);
        return font_new(c, i, k, IDWriteFontFace_GetSimulations(face), out);
      }
    }
  IDWriteFontFile_Release(file);
  return DWRITE_E_NOFONT;
}

/* Font lists and families. */

/* Gives the interfaces of a list. */
static HRESULT fl_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontList, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_list *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG fl_AddRef(IUnknown *This) {
  return (ULONG)++((dw_list *)This)->ref;
}

/* Removes a reference; frees the list at 0. */
static ULONG fl_Release(IUnknown *This) {
  dw_list *l = (dw_list *)This;
  LONG r = --l->ref;
  if (r == 0) {
    col_Release((IUnknown *)l->coll);
    free(l->idx);
    free(l->sims);
    free(l);
  }
  return (ULONG)r;
}

/* Gives the collection. */
static HRESULT fl_GetFontCollection(IDWriteFontList *This, IDWriteFontCollection **out) {
  dw_list *l = (dw_list *)This;
  if (!out)
    return E_INVALIDARG;
  *out = (IDWriteFontCollection *)l->coll;
  l->coll->ref++;
  return S_OK;
}

/* Gives the number of fonts. */
static UINT32 fl_GetFontCount(IDWriteFontList *This) {
  return ((dw_list *)This)->n;
}

/* Gives a font. */
static HRESULT fl_GetFont(IDWriteFontList *This, UINT32 i, IDWriteFont **out) {
  dw_list *l = (dw_list *)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (i >= l->n)
    return E_INVALIDARG;
  return font_new(l->coll, l->fam, l->idx[i], l->sims[i], out);
}

/* Gives the interfaces of a family. */
static HRESULT fam_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontList, &IID_IDWriteFontFamily, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_list *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG fam_AddRef(IUnknown *This) {
  return fl_AddRef(This);
}

/* Removes a reference. */
static ULONG fam_Release(IUnknown *This) {
  return fl_Release(This);
}

/* Gives the collection. */
static HRESULT fam_GetFontCollection(IDWriteFontList *This, IDWriteFontCollection **out) {
  return fl_GetFontCollection(This, out);
}

/* Gives the number of fonts. */
static UINT32 fam_GetFontCount(IDWriteFontList *This) {
  return fl_GetFontCount(This);
}

/* Gives a font. */
static HRESULT fam_GetFont(IDWriteFontList *This, UINT32 i, IDWriteFont **out) {
  return fl_GetFont(This, i, out);
}

/* Gives the names of the family. */
static HRESULT fam_GetFamilyNames(IDWriteFontFamily *This, IDWriteLocalizedStrings **out) {
  dw_list *l = (dw_list *)This;
  dw_fam *f = &l->coll->fams[l->fam];
  if (!out)
    return E_INVALIDARG;
  return dw_strings_create(f->nnames, (const WCHAR *const *)f->locales, (const WCHAR *const *)f->names, out);
}

/* Sorts the fonts of a family by how well they fit a request. */
static void sort_matches(dw_fam *f, UINT32 *idx, UINT32 n, int w, int st, int sy) {
  UINT32 i, j;
  for (i = 1; i < n; i++) {
    UINT32 v = idx[i];
    for (j = i; j > 0 && better(&f->fonts[v], &f->fonts[idx[j - 1]], w, st, sy); j--)
      idx[j] = idx[j - 1];
    idx[j] = v;
  }
}

/* Gives the font that fits a request best. */
static HRESULT fam_GetFirstMatchingFont(IDWriteFontFamily *This, DWRITE_FONT_WEIGHT w, DWRITE_FONT_STRETCH st,
                                        DWRITE_FONT_STYLE sy, IDWriteFont **out) {
  dw_list *l = (dw_list *)This;
  dw_fam *f = &l->coll->fams[l->fam];
  UINT32 best = 0, i;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!f->nfont)
    return DWRITE_E_NOFONT;
  for (i = 1; i < f->nfont; i++)
    if (better(&f->fonts[i], &f->fonts[best], w, st, sy))
      best = i;
  return font_new(l->coll, l->fam, best, sims_for(&f->fonts[best], w, sy), out);
}

/* Gives the fonts of the family in the order of how well they fit. */
static HRESULT fam_GetMatchingFonts(IDWriteFontFamily *This, DWRITE_FONT_WEIGHT w, DWRITE_FONT_STRETCH st,
                                    DWRITE_FONT_STYLE sy, IDWriteFontList **out) {
  dw_list *l = (dw_list *)This, *r;
  dw_fam *f = &l->coll->fams[l->fam];
  UINT32 i;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  r = list_new(l->coll, l->fam, f->nfont, &dwlist_vtbl);
  if (!r)
    return E_OUTOFMEMORY;
  for (i = 0; i < f->nfont; i++)
    r->idx[i] = i;
  sort_matches(f, r->idx, r->n, w, st, sy);
  for (i = 0; i < r->n; i++)
    r->sims[i] = sims_for(&f->fonts[r->idx[i]], w, sy);
  *out = (IDWriteFontList *)r;
  return S_OK;
}

/* Fonts. */

/* Gives the entry of a font. */
static dw_entry *font_entry(dw_font *f) {
  return &f->coll->fams[f->fam].fonts[f->idx];
}

/* Gives the interfaces of a font. */
static HRESULT fn_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFont, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_font *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG fn_AddRef(IUnknown *This) {
  return (ULONG)++((dw_font *)This)->ref;
}

/* Removes a reference; frees the font object at 0. */
static ULONG fn_Release(IUnknown *This) {
  dw_font *f = (dw_font *)This;
  LONG r = --f->ref;
  if (r == 0) {
    col_Release((IUnknown *)f->coll);
    free(f);
  }
  return (ULONG)r;
}

/* Gives the family. */
static HRESULT fn_GetFontFamily(IDWriteFont *This, IDWriteFontFamily **out) {
  dw_font *f = (dw_font *)This;
  if (!out)
    return E_INVALIDARG;
  return family_new(f->coll, f->fam, out);
}

/* Gives the weight. */
static DWRITE_FONT_WEIGHT fn_GetWeight(IDWriteFont *This) {
  return font_entry((dw_font *)This)->weight;
}

/* Gives the stretch. */
static DWRITE_FONT_STRETCH fn_GetStretch(IDWriteFont *This) {
  return font_entry((dw_font *)This)->stretch;
}

/* Gives the style (an oblique simulation gives oblique). */
static DWRITE_FONT_STYLE fn_GetStyle(IDWriteFont *This) {
  dw_font *f = (dw_font *)This;
  if (f->sims & DWRITE_FONT_SIMULATIONS_OBLIQUE)
    return DWRITE_FONT_STYLE_OBLIQUE;
  return font_entry(f)->style;
}

/* Tells if the font is a symbol font. */
static BOOL fn_IsSymbolFont(IDWriteFont *This) {
  return font_entry((dw_font *)This)->symbol;
}

/* Gives the names of the face. */
static HRESULT fn_GetFaceNames(IDWriteFont *This, IDWriteLocalizedStrings **out) {
  dw_entry *e = font_entry((dw_font *)This);
  WCHAR *loc = dw_from_utf8("en-us");
  const WCHAR *locs[1], *names[1];
  HRESULT hr;
  if (!out) {
    free(loc);
    return E_INVALIDARG;
  }
  locs[0] = loc;
  names[0] = e->face_name;
  hr = loc ? dw_strings_create(1, locs, names, out) : E_OUTOFMEMORY;
  free(loc);
  return hr;
}

/* Gives the name ID of an informational string. */
static int info_name_id(DWRITE_INFORMATIONAL_STRING_ID id) {
  static const signed char ids[] = {-1, 0, 5, 7, 8, 9, 12, 10, 11, 13, 14, 1, 2, 16, 17, 19};
  return (unsigned)id < sizeof(ids) ? ids[id] : -1;
}

/* Gives an informational string of the font (all the languages). */
static HRESULT fn_GetInformationalStrings(IDWriteFont *This, DWRITE_INFORMATIONAL_STRING_ID id,
                                          IDWriteLocalizedStrings **out, BOOL *exists) {
  dw_font *f = (dw_font *)This;
  IDWriteFontFace *face = NULL;
  int nid = info_name_id(id), nl, i;
  uint16_t lg[32], buf[512];
  WCHAR *locs[33], *strs[33];
  UINT32 n = 0;
  HRESULT hr;
  if (!out || !exists)
    return E_INVALIDARG;
  *out = NULL;
  *exists = FALSE;
  if (nid < 0)
    return S_OK;
  hr = entry_face(font_entry(f), DWRITE_FONT_SIMULATIONS_NONE, &face);
  if (FAILED(hr))
    return hr;
  nl = ttf_name_langs(dw_face_ttf(dw_face_impl(face)), nid, lg, 32);
  for (i = 0; i < nl; i++) {
    const char *loc = dw_locale_of_lang(lg[i]);
    int len = ttf_name(dw_face_ttf(dw_face_impl(face)), nid, lg[i], buf, 512);
    if (!loc || len < 0)
      continue;
    locs[n] = dw_from_utf8(loc);
    strs[n++] = dw_wndup((const WCHAR *)buf, (UINT32)len);
  }
  IDWriteFontFace_Release(face);
  if (n) {
    hr = dw_strings_create(n, (const WCHAR *const *)locs, (const WCHAR *const *)strs, out);
    *exists = SUCCEEDED(hr);
  }
  for (i = 0; i < (int)n; i++) {
    free(locs[i]);
    free(strs[i]);
  }
  return hr;
}

/* Gives the simulations. */
static DWRITE_FONT_SIMULATIONS fn_GetSimulations(IDWriteFont *This) {
  return ((dw_font *)This)->sims;
}

/* Gives the metrics. */
static void fn_GetMetrics(IDWriteFont *This, DWRITE_FONT_METRICS *m) {
  IDWriteFontFace *face = NULL;
  if (!m)
    return;
  memset(m, 0, sizeof(*m));
  if (SUCCEEDED(entry_face(font_entry((dw_font *)This), DWRITE_FONT_SIMULATIONS_NONE, &face))) {
    IDWriteFontFace_GetMetrics(face, m);
    IDWriteFontFace_Release(face);
  }
}

/* Tells if the font has the glyph of a character. */
static HRESULT fn_HasCharacter(IDWriteFont *This, UINT32 cp, BOOL *exists) {
  IDWriteFontFace *face = NULL;
  UINT16 g = 0;
  HRESULT hr;
  if (!exists)
    return E_INVALIDARG;
  *exists = FALSE;
  hr = entry_face(font_entry((dw_font *)This), DWRITE_FONT_SIMULATIONS_NONE, &face);
  if (FAILED(hr))
    return hr;
  IDWriteFontFace_GetGlyphIndices(face, &cp, 1, &g);
  IDWriteFontFace_Release(face);
  *exists = g != 0;
  return S_OK;
}

/* Gives the face of the font. */
static HRESULT fn_CreateFontFace(IDWriteFont *This, IDWriteFontFace **out) {
  dw_font *f = (dw_font *)This;
  if (!out)
    return E_INVALIDARG;
  return entry_face(font_entry(f), f->sims, out);
}

#include "dwrite_thunks_coll.h"
