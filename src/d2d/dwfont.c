/* dwfont.c - font files, file streams, font faces and localized strings
 * of softgfx DirectWrite.
 *
 * A font file is a loader and a key. The local loader of softgfx reads
 * a file of the system: its key is the UTF-16 path. A font face reads
 * all the data of its file through a stream, and the TrueType engine
 * (ttf.c) reads the tables from that memory.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "dw_int.h"

/* Strings. */

/* Gives the length of a string. */
UINT32 dw_wlen(const WCHAR *s) {
  UINT32 n = 0;
  if (s)
    while (s[n])
      n++;
  return n;
}

/* Gives a copy of n units of a string with a 0 at the end. */
WCHAR *dw_wndup(const WCHAR *s, UINT32 n) {
  WCHAR *d = (WCHAR *)malloc(((size_t)n + 1) * sizeof(WCHAR));
  if (!d)
    return NULL;
  if (n)
    memcpy(d, s, (size_t)n * sizeof(WCHAR));
  d[n] = 0;
  return d;
}

/* Gives a copy of a string. */
WCHAR *dw_wdup(const WCHAR *s) {
  return s ? dw_wndup(s, dw_wlen(s)) : NULL;
}

/* Gives the lower case of an ASCII letter. */
static WCHAR lower(WCHAR c) {
  return (WCHAR)(c >= 'A' && c <= 'Z' ? c + 32 : c);
}

/* Compares two strings without case. */
int dw_wcasecmp(const WCHAR *a, const WCHAR *b) {
  if (!a || !b)
    return a != b;
  while (*a && lower(*a) == lower(*b)) {
    a++;
    b++;
  }
  return (int)lower(*a) - (int)lower(*b);
}

/* Copies a string to a buffer. */
HRESULT dw_wcopy(WCHAR *dst, UINT32 size, const WCHAR *src) {
  UINT32 n = dw_wlen(src);
  if (!dst || size == 0)
    return E_NOT_SUFFICIENT_BUFFER;
  if (n >= size) {
    dst[0] = 0;
    return E_NOT_SUFFICIENT_BUFFER;
  }
  if (n)
    memcpy(dst, src, (size_t)n * sizeof(WCHAR));
  dst[n] = 0;
  return S_OK;
}

/* Makes a UTF-16 string from a UTF-8 string. Bytes that are not
 * valid UTF-8 become the same code points (Latin-1). */
WCHAR *dw_from_utf8(const char *s) {
  size_t n = strlen(s), i = 0, k = 0;
  WCHAR *d = (WCHAR *)malloc((n * 2 + 1) * sizeof(WCHAR));
  const unsigned char *u = (const unsigned char *)s;
  if (!d)
    return NULL;
  while (i < n) {
    uint32_t c = u[i];
    int more = 0;
    if (c >= 0xF0 && c < 0xF8)
      more = 3;
    else if (c >= 0xE0)
      more = 2;
    else if (c >= 0xC0)
      more = 1;
    if (c >= 0x80 && more && i + (size_t)more < n + 0) {
      int j, ok = 1;
      uint32_t v = c & (0x3Fu >> more);
      for (j = 1; j <= more; j++) {
        if ((u[i + j] & 0xC0) != 0x80)
          ok = 0;
        v = (v << 6) | (u[i + j] & 0x3F);
      }
      if (ok) {
        i += (size_t)more + 1;
        if (v >= 0x10000) {
          v -= 0x10000;
          d[k++] = (WCHAR)(0xD800 + (v >> 10));
          d[k++] = (WCHAR)(0xDC00 + (v & 0x3FF));
        } else
          d[k++] = (WCHAR)v;
        continue;
      }
    }
    d[k++] = (WCHAR)c;
    i++;
  }
  d[k] = 0;
  return d;
}

/* Makes a path for fopen from a UTF-16 path. */
char *dw_path_from_wide(const WCHAR *s) {
  UINT32 n = dw_wlen(s), i;
  char *d;
#ifdef SGFX_WINDOWS
  int m = WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)s, (int)n, NULL, 0, NULL, NULL);
  d = (char *)malloc((size_t)m + 1);
  if (!d)
    return NULL;
  WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)s, (int)n, d, m, NULL, NULL);
  d[m] = 0;
  (void)i;
#else
  size_t k = 0;
  d = (char *)malloc((size_t)n * 3 + 1);
  if (!d)
    return NULL;
  for (i = 0; i < n; i++) {
    uint32_t c = s[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && s[i + 1] >= 0xDC00 && s[i + 1] < 0xE000) {
      c = 0x10000 + ((c - 0xD800) << 10) + (s[i + 1] - 0xDC00u);
      i++;
    }
    if (c < 0x80)
      d[k++] = (char)c;
    else if (c < 0x800) {
      d[k++] = (char)(0xC0 | (c >> 6));
      d[k++] = (char)(0x80 | (c & 0x3F));
    } else if (c < 0x10000) {
      d[k++] = (char)(0xE0 | (c >> 12));
      d[k++] = (char)(0x80 | ((c >> 6) & 0x3F));
      d[k++] = (char)(0x80 | (c & 0x3F));
    } else {
      d[k++] = (char)(0xF0 | (c >> 18));
      d[k++] = (char)(0x80 | ((c >> 12) & 0x3F));
      d[k++] = (char)(0x80 | ((c >> 6) & 0x3F));
      d[k++] = (char)(0x80 | (c & 0x3F));
    }
  }
  d[k] = 0;
#endif
  return d;
}

/* The objects of this file use the generated vtables. */
static const IDWriteFontFileStreamVtbl dwstream_vtbl;
static const IDWriteLocalFontFileLoaderVtbl dwloader_vtbl;
static const IDWriteFontFileLoaderVtbl dwmemloader_vtbl;
static const IDWriteFontFileVtbl dwfile_vtbl;
static const IDWriteLocalizedStringsVtbl dwstrings_vtbl;
static const IDWriteFontFaceVtbl dwface_vtbl;

/* File streams. */

/* A stream of a file in memory. */
typedef struct dw_stream {
  const IDWriteFontFileStreamVtbl *lpVtbl;
  LONG ref;
  uint8_t *data;
  uint8_t *owned; /* the memory that Release frees, or NULL */
  UINT64 size;
  UINT64 mtime;
} dw_stream;

/* Gives the stream interfaces. */
static HRESULT fs_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontFileStream, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_stream *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG fs_AddRef(IUnknown *This) {
  return (ULONG)++((dw_stream *)This)->ref;
}

/* Removes a reference; frees the stream at 0. */
static ULONG fs_Release(IUnknown *This) {
  dw_stream *s = (dw_stream *)This;
  LONG r = --s->ref;
  if (r == 0) {
    free(s->owned);
    free(s);
  }
  return (ULONG)r;
}

/* Gives a pointer to a part of the file. */
static HRESULT fs_ReadFileFragment(IDWriteFontFileStream *This, const void **start, UINT64 off,
                                              UINT64 size, void **ctx) {
  dw_stream *s = (dw_stream *)This;
  if (!start || !ctx)
    return E_INVALIDARG;
  *ctx = NULL;
  if (off > s->size || size > s->size - off) {
    *start = NULL;
    return E_FAIL;
  }
  *start = s->data + off;
  return S_OK;
}

/* Releases a part of the file: nothing to do. */
static void fs_ReleaseFileFragment(IDWriteFontFileStream *This, void *ctx) {
  (void)This;
  (void)ctx;
}

/* Gives the size of the file. */
static HRESULT fs_GetFileSize(IDWriteFontFileStream *This, UINT64 *size) {
  if (!size)
    return E_INVALIDARG;
  *size = ((dw_stream *)This)->size;
  return S_OK;
}

/* Gives the time of the last change of the file. */
static HRESULT fs_GetLastWriteTime(IDWriteFontFileStream *This, UINT64 *t) {
  if (!t)
    return E_INVALIDARG;
  *t = ((dw_stream *)This)->mtime;
  return S_OK;
}

/* Gives the time of the last change of a file as a FILETIME value (100
 * ns units from 1601), or 0. */
static UINT64 file_time(const char *path) {
  struct stat st;
  if (stat(path, &st) != 0)
    return 0;
  return ((UINT64)st.st_mtime + 11644473600ull) * 10000000ull;
}

/* Reads all of a file into a new stream. */
static HRESULT stream_from_path(const char *path, IDWriteFontFileStream **out) {
  FILE *fp = fopen(path, "rb");
  dw_stream *s;
  long n;
  *out = NULL;
  if (!fp)
    return DWRITE_E_FILENOTFOUND;
  if (fseek(fp, 0, SEEK_END) != 0 || (n = ftell(fp)) < 0 || fseek(fp, 0, SEEK_SET) != 0) {
    fclose(fp);
    return DWRITE_E_FILEACCESS;
  }
  s = (dw_stream *)calloc(1, sizeof(*s));
  if (!s || !(s->data = (uint8_t *)malloc((size_t)n + 1))) {
    free(s);
    fclose(fp);
    return E_OUTOFMEMORY;
  }
  if (fread(s->data, 1, (size_t)n, fp) != (size_t)n) {
    free(s->data);
    free(s);
    fclose(fp);
    return DWRITE_E_FILEACCESS;
  }
  fclose(fp);
  s->lpVtbl = &dwstream_vtbl;
  s->ref = 1;
  s->owned = s->data;
  s->size = (UINT64)n;
  s->mtime = file_time(path);
  *out = (IDWriteFontFileStream *)s;
  return S_OK;
}

/* The local font file loader: one static object. */

static struct {
  const IDWriteLocalFontFileLoaderVtbl *lpVtbl;
} local_loader = {&dwloader_vtbl};

/* Gives the local loader. */
IDWriteFontFileLoader *dw_local_loader(void) {
  return (IDWriteFontFileLoader *)&local_loader;
}

/* Gives the loader interfaces. */
static HRESULT lfl_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontFileLoader, &IID_IDWriteLocalFontFileLoader, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  return S_OK;
}

/* The static loader has no reference count. */
static ULONG lfl_AddRef(IUnknown *This) {
  (void)This;
  return 2;
}

/* The static loader has no reference count. */
static ULONG lfl_Release(IUnknown *This) {
  (void)This;
  return 1;
}

/* Gives the path of a key, or NULL when the key is not valid. */
static const WCHAR *key_path(const void *key, UINT32 size) {
  const WCHAR *w = (const WCHAR *)key;
  if (!key || size < sizeof(WCHAR) * 2 || size % sizeof(WCHAR) || w[size / sizeof(WCHAR) - 1] != 0)
    return NULL;
  return w;
}

/* Makes a stream for a key. */
static HRESULT lfl_CreateStreamFromKey(IDWriteFontFileLoader *This, const void *key, UINT32 size,
                                                  IDWriteFontFileStream **out) {
  const WCHAR *w = key_path(key, size);
  char *path;
  HRESULT hr;
  (void)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!w)
    return E_INVALIDARG;
  path = dw_path_from_wide(w);
  if (!path)
    return E_OUTOFMEMORY;
  hr = stream_from_path(path, out);
  free(path);
  return hr;
}

/* Gives the length of the path of a key. */
static HRESULT lfl_GetFilePathLengthFromKey(IDWriteLocalFontFileLoader *This, const void *key,
                                                       UINT32 size, UINT32 *len) {
  const WCHAR *w = key_path(key, size);
  (void)This;
  if (!len)
    return E_INVALIDARG;
  *len = 0;
  if (!w)
    return E_INVALIDARG;
  *len = dw_wlen(w);
  return S_OK;
}

/* Gives the path of a key. */
static HRESULT lfl_GetFilePathFromKey(IDWriteLocalFontFileLoader *This, const void *key, UINT32 size,
                                                 WCHAR *path, UINT32 cap) {
  const WCHAR *w = key_path(key, size);
  (void)This;
  if (!w)
    return E_INVALIDARG;
  return dw_wcopy(path, cap, w);
}

/* Gives the time of the last change of the file of a key. */
static HRESULT lfl_GetLastWriteTimeFromKey(IDWriteLocalFontFileLoader *This, const void *key,
                                                      UINT32 size, FILETIME *t) {
  const WCHAR *w = key_path(key, size);
  char *path;
  UINT64 v;
  (void)This;
  if (!t || !w)
    return E_INVALIDARG;
  path = dw_path_from_wide(w);
  if (!path)
    return E_OUTOFMEMORY;
  v = file_time(path);
  free(path);
  t->dwLowDateTime = (DWORD)v;
  t->dwHighDateTime = (DWORD)(v >> 32);
  return v ? S_OK : DWRITE_E_FILENOTFOUND;
}

/* The memory font file loader: one static object. Its key is a
 * dw_mem_key: a pointer to font data that is never freed, and its size.
 * The system collection uses it for the fonts that it gets from GDI. */

typedef struct dw_mem_key {
  const uint8_t *data;
  UINT32 size;
} dw_mem_key;

static struct {
  const IDWriteFontFileLoaderVtbl *lpVtbl;
} mem_loader = {&dwmemloader_vtbl};

/* Gives the loader interfaces. */
static HRESULT mfl_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontFileLoader, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  return S_OK;
}

/* The static loader has no reference count. */
static ULONG mfl_AddRef(IUnknown *This) {
  (void)This;
  return 2;
}

/* The static loader has no reference count. */
static ULONG mfl_Release(IUnknown *This) {
  (void)This;
  return 1;
}

/* Makes a stream that shows the memory of a key. The stream does not
 * own the memory. */
static HRESULT mfl_CreateStreamFromKey(IDWriteFontFileLoader *This, const void *key, UINT32 size,
                                       IDWriteFontFileStream **out) {
  dw_mem_key k;
  dw_stream *s;
  (void)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!key || size != sizeof(k))
    return E_INVALIDARG;
  memcpy(&k, key, sizeof(k));
  s = (dw_stream *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = &dwstream_vtbl;
  s->ref = 1;
  s->data = (uint8_t *)k.data;
  s->size = k.size;
  *out = (IDWriteFontFileStream *)s;
  return S_OK;
}

/* Makes a font file of font data in memory. The memory must stay
 * until the end of the program. */
HRESULT dw_file_from_memory(const void *data, UINT32 size, IDWriteFontFile **out) {
  dw_mem_key k;
  memset(&k, 0, sizeof(k));
  k.data = (const uint8_t *)data;
  k.size = size;
  return dw_file_create((IDWriteFontFileLoader *)&mem_loader, &k, (UINT32)sizeof(k), out);
}

/* Font files. */

/* A font file: a loader and a key. */
typedef struct dw_file {
  const IDWriteFontFileVtbl *lpVtbl;
  LONG ref;
  IDWriteFontFileLoader *loader;
  void *key;
  UINT32 key_size;
} dw_file;

/* Makes a font file with a loader and a key. */
HRESULT dw_file_create(IDWriteFontFileLoader *loader, const void *key, UINT32 size, IDWriteFontFile **out) {
  dw_file *f;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!loader || (!key && size))
    return E_INVALIDARG;
  f = (dw_file *)calloc(1, sizeof(*f));
  if (!f || (size && !(f->key = malloc(size)))) {
    free(f);
    return E_OUTOFMEMORY;
  }
  if (size)
    memcpy(f->key, key, size);
  f->lpVtbl = &dwfile_vtbl;
  f->ref = 1;
  f->loader = loader;
  f->key_size = size;
  IDWriteFontFileLoader_AddRef(loader);
  *out = (IDWriteFontFile *)f;
  return S_OK;
}

/* Makes a font file that the local loader reads. */
HRESULT dw_file_from_path(const WCHAR *path, IDWriteFontFile **out) {
  return dw_file_create(dw_local_loader(), path, (dw_wlen(path) + 1) * (UINT32)sizeof(WCHAR), out);
}

/* Gives the font file interfaces. */
static HRESULT ff_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontFile, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_file *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG ff_AddRef(IUnknown *This) {
  return (ULONG)++((dw_file *)This)->ref;
}

/* Removes a reference; frees the file object at 0. */
static ULONG ff_Release(IUnknown *This) {
  dw_file *f = (dw_file *)This;
  LONG r = --f->ref;
  if (r == 0) {
    IDWriteFontFileLoader_Release(f->loader);
    free(f->key);
    free(f);
  }
  return (ULONG)r;
}

/* Gives the key. */
static HRESULT ff_GetReferenceKey(IDWriteFontFile *This, const void **key, UINT32 *size) {
  dw_file *f = (dw_file *)This;
  if (!key || !size)
    return E_INVALIDARG;
  *key = f->key;
  *size = f->key_size;
  return S_OK;
}

/* Gives the loader. */
static HRESULT ff_GetLoader(IDWriteFontFile *This, IDWriteFontFileLoader **loader) {
  dw_file *f = (dw_file *)This;
  if (!loader)
    return E_INVALIDARG;
  *loader = f->loader;
  IDWriteFontFileLoader_AddRef(f->loader);
  return S_OK;
}

/* Opens the stream of any font file. */
static HRESULT file_stream(IDWriteFontFile *file, IDWriteFontFileStream **out) {
  IDWriteFontFileLoader *loader = NULL;
  const void *key = NULL;
  UINT32 size = 0;
  HRESULT hr;
  *out = NULL;
  hr = IDWriteFontFile_GetReferenceKey(file, &key, &size);
  if (FAILED(hr))
    return hr;
  hr = IDWriteFontFile_GetLoader(file, &loader);
  if (FAILED(hr))
    return hr;
  hr = IDWriteFontFileLoader_CreateStreamFromKey(loader, key, size, out);
  IDWriteFontFileLoader_Release(loader);
  return hr;
}

/* Tells the format of the file and its number of faces. */
static HRESULT ff_Analyze(IDWriteFontFile *This, BOOL *supported, DWRITE_FONT_FILE_TYPE *ftype,
                                     DWRITE_FONT_FACE_TYPE *ctype, UINT32 *nfaces) {
  IDWriteFontFileStream *s = NULL;
  const void *p = NULL;
  void *ctx = NULL;
  UINT64 size = 0;
  HRESULT hr;
  uint32_t n = 0;
  if (!supported || !ftype || !nfaces)
    return E_INVALIDARG;
  *supported = FALSE;
  *ftype = DWRITE_FONT_FILE_TYPE_UNKNOWN;
  if (ctype)
    *ctype = DWRITE_FONT_FACE_TYPE_UNKNOWN;
  *nfaces = 0;
  hr = file_stream(This, &s);
  if (FAILED(hr))
    return hr;
  if (SUCCEEDED(IDWriteFontFileStream_GetFileSize(s, &size)) && size >= 12 &&
      SUCCEEDED(IDWriteFontFileStream_ReadFileFragment(s, &p, 0, 12, &ctx))) {
    const uint8_t *b = (const uint8_t *)p;
    uint32_t v = ttf_u32(b), count = ttf_u32(b + 8);
    IDWriteFontFileStream_ReleaseFileFragment(s, ctx);
    if (v == 0x74746366u) { /* ttcf: a collection */
      n = count && count <= 4096 && 12 + (UINT64)count * 4 <= size ? count : 0;
      *ftype = DWRITE_FONT_FILE_TYPE_TRUETYPE_COLLECTION;
      if (ctype)
        *ctype = DWRITE_FONT_FACE_TYPE_TRUETYPE_COLLECTION;
    } else if (v == 0x4F54544Fu) { /* OTTO: CFF outlines */
      n = 1;
      *ftype = DWRITE_FONT_FILE_TYPE_CFF;
      if (ctype)
        *ctype = DWRITE_FONT_FACE_TYPE_CFF;
    } else if (v == 0x00010000u || v == 0x74727565u) {
      n = 1;
      *ftype = DWRITE_FONT_FILE_TYPE_TRUETYPE;
      if (ctype)
        *ctype = DWRITE_FONT_FACE_TYPE_TRUETYPE;
    }
  }
  IDWriteFontFileStream_Release(s);
  /* The engine draws only TrueType outlines. */
  *supported = n && *ftype != DWRITE_FONT_FILE_TYPE_CFF;
  *nfaces = n;
  return S_OK;
}

/* Localized strings. */

/* Localized strings: pairs of a locale name and a string. */
typedef struct dw_strings {
  const IDWriteLocalizedStringsVtbl *lpVtbl;
  LONG ref;
  UINT32 n;
  WCHAR **locale;
  WCHAR **str;
} dw_strings;

/* Makes localized strings. */
HRESULT dw_strings_create(UINT32 n, const WCHAR *const *locales, const WCHAR *const *strings,
                          IDWriteLocalizedStrings **out) {
  dw_strings *s = (dw_strings *)calloc(1, sizeof(*s));
  UINT32 i;
  *out = NULL;
  if (!s)
    return E_OUTOFMEMORY;
  s->lpVtbl = &dwstrings_vtbl;
  s->ref = 1;
  s->locale = (WCHAR **)calloc(n + 1, sizeof(WCHAR *));
  s->str = (WCHAR **)calloc(n + 1, sizeof(WCHAR *));
  if (!s->locale || !s->str) {
    free(s->locale);
    free(s->str);
    free(s);
    return E_OUTOFMEMORY;
  }
  for (i = 0; i < n; i++) {
    s->locale[i] = dw_wdup(locales[i]);
    s->str[i] = dw_wdup(strings[i]);
    if (!s->locale[i] || !s->str[i]) {
      s->n = i + 1;
      IDWriteLocalizedStrings_Release((IDWriteLocalizedStrings *)s);
      return E_OUTOFMEMORY;
    }
  }
  s->n = n;
  *out = (IDWriteLocalizedStrings *)s;
  return S_OK;
}

/* Gives the interfaces of the strings. */
static HRESULT ls_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteLocalizedStrings, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_strings *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG ls_AddRef(IUnknown *This) {
  return (ULONG)++((dw_strings *)This)->ref;
}

/* Removes a reference; frees the strings at 0. */
static ULONG ls_Release(IUnknown *This) {
  dw_strings *s = (dw_strings *)This;
  LONG r = --s->ref;
  UINT32 i;
  if (r == 0) {
    for (i = 0; i < s->n; i++) {
      free(s->locale[i]);
      free(s->str[i]);
    }
    free(s->locale);
    free(s->str);
    free(s);
  }
  return (ULONG)r;
}

/* Gives the number of strings. */
static UINT32 ls_GetCount(IDWriteLocalizedStrings *This) {
  return ((dw_strings *)This)->n;
}

/* Finds the string of a locale. */
static HRESULT ls_FindLocaleName(IDWriteLocalizedStrings *This, const WCHAR *name, UINT32 *index,
                                            BOOL *exists) {
  dw_strings *s = (dw_strings *)This;
  UINT32 i;
  if (!index || !exists || !name)
    return E_INVALIDARG;
  *index = UINT32_MAX;
  *exists = FALSE;
  for (i = 0; i < s->n; i++)
    if (!dw_wcasecmp(s->locale[i], name)) {
      *index = i;
      *exists = TRUE;
      break;
    }
  return S_OK;
}

/* Gives the length of a locale name. */
static HRESULT ls_GetLocaleNameLength(IDWriteLocalizedStrings *This, UINT32 i, UINT32 *len) {
  dw_strings *s = (dw_strings *)This;
  if (!len)
    return E_INVALIDARG;
  if (i >= s->n) {
    *len = 0;
    return E_FAIL;
  }
  *len = dw_wlen(s->locale[i]);
  return S_OK;
}

/* Gives a locale name. */
static HRESULT ls_GetLocaleName(IDWriteLocalizedStrings *This, UINT32 i, WCHAR *buf, UINT32 size) {
  dw_strings *s = (dw_strings *)This;
  if (i >= s->n) {
    if (buf && size)
      buf[0] = 0;
    return E_FAIL;
  }
  return dw_wcopy(buf, size, s->locale[i]);
}

/* Gives the length of a string. */
static HRESULT ls_GetStringLength(IDWriteLocalizedStrings *This, UINT32 i, UINT32 *len) {
  dw_strings *s = (dw_strings *)This;
  if (!len)
    return E_INVALIDARG;
  if (i >= s->n) {
    *len = 0;
    return E_FAIL;
  }
  *len = dw_wlen(s->str[i]);
  return S_OK;
}

/* Gives a string. */
static HRESULT ls_GetString(IDWriteLocalizedStrings *This, UINT32 i, WCHAR *buf, UINT32 size) {
  dw_strings *s = (dw_strings *)This;
  if (i >= s->n) {
    if (buf && size)
      buf[0] = 0;
    return E_FAIL;
  }
  return dw_wcopy(buf, size, s->str[i]);
}

/* The locale names of the Windows language IDs that fonts use most. */
static const struct {
  unsigned short lang;
  const char *name;
} langs[] = {
    {0x0409, "en-us"}, {0x0809, "en-gb"}, {0x0407, "de-de"}, {0x040C, "fr-fr"}, {0x0410, "it-it"},
    {0x0C0A, "es-es"}, {0x040A, "es-es"}, {0x0416, "pt-br"}, {0x0816, "pt-pt"}, {0x0413, "nl-nl"},
    {0x041D, "sv-se"}, {0x0406, "da-dk"}, {0x0414, "nb-no"}, {0x040B, "fi-fi"}, {0x0415, "pl-pl"},
    {0x0405, "cs-cz"}, {0x040E, "hu-hu"}, {0x0419, "ru-ru"}, {0x0422, "uk-ua"}, {0x0408, "el-gr"},
    {0x041F, "tr-tr"}, {0x040D, "he-il"}, {0x0401, "ar-sa"}, {0x041E, "th-th"}, {0x042A, "vi-vn"},
    {0x0411, "ja-jp"}, {0x0412, "ko-kr"}, {0x0804, "zh-cn"}, {0x0404, "zh-tw"}, {0x0C04, "zh-hk"},
    {0x1004, "zh-sg"}, {0x1404, "zh-mo"}, {0x0439, "hi-in"},
};

/* Gives the locale name of a Windows language ID. */
const char *dw_locale_of_lang(unsigned lang) {
  size_t i;
  for (i = 0; i < sizeof(langs) / sizeof(langs[0]); i++)
    if (langs[i].lang == lang)
      return langs[i].name;
  return NULL;
}

/* Font faces. */

struct dw_face {
  const IDWriteFontFaceVtbl *lpVtbl;
  LONG ref;
  IDWriteFontFile *file;
  IDWriteFontFileStream *stream;
  void *frag;
  const uint8_t *data;
  size_t size;
  UINT32 index;
  DWRITE_FONT_SIMULATIONS sims;
  DWRITE_FONT_FACE_TYPE type;
  ttf_face tt;
  ttf_metrics m;
  int symbol;
  d2d_path **glyphs; /* the outlines that were made, for each glyph */
  unsigned char *made;
};

/* Gives the font face of softgfx of an interface. */
dw_face *dw_face_impl(IDWriteFontFace *f) {
  return f && ((dw_face *)f)->lpVtbl == &dwface_vtbl ? (dw_face *)f : NULL;
}

/* Gives the TrueType face. */
const ttf_face *dw_face_ttf(dw_face *f) {
  return &f->tt;
}

/* Gives the simulations. */
DWRITE_FONT_SIMULATIONS dw_face_sims(dw_face *f) {
  return f->sims;
}

/* Makes a font face. */
HRESULT dw_face_create(DWRITE_FONT_FACE_TYPE type, UINT32 nfiles, IDWriteFontFile *const *files, UINT32 index,
                       DWRITE_FONT_SIMULATIONS sims, IDWriteFontFace **out) {
  dw_face *f;
  UINT64 size = 0;
  const void *p = NULL;
  HRESULT hr;
  ttf_style st;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!nfiles || !files || !files[0])
    return E_INVALIDARG;
  if (type != DWRITE_FONT_FACE_TYPE_TRUETYPE && type != DWRITE_FONT_FACE_TYPE_TRUETYPE_COLLECTION)
    return DWRITE_E_FILEFORMAT;
  if (sims & ~(DWRITE_FONT_SIMULATIONS_BOLD | DWRITE_FONT_SIMULATIONS_OBLIQUE))
    return E_INVALIDARG;
  f = (dw_face *)calloc(1, sizeof(*f));
  if (!f)
    return E_OUTOFMEMORY;
  f->lpVtbl = &dwface_vtbl;
  f->ref = 1;
  f->file = files[0];
  IDWriteFontFile_AddRef(f->file);
  f->index = index;
  f->sims = sims;
  f->type = type;
  hr = file_stream(f->file, &f->stream);
  if (SUCCEEDED(hr))
    hr = IDWriteFontFileStream_GetFileSize(f->stream, &size);
  if (SUCCEEDED(hr) && (size < 12 || size > (UINT64)0x7FFFFFFF))
    hr = DWRITE_E_FILEFORMAT;
  if (SUCCEEDED(hr))
    hr = IDWriteFontFileStream_ReadFileFragment(f->stream, &p, 0, size, &f->frag);
  if (SUCCEEDED(hr)) {
    f->data = (const uint8_t *)p;
    f->size = (size_t)size;
    if (!ttf_open_memory(&f->tt, f->data, f->size, index) || !f->tt.tab[TTF_GLYF])
      hr = DWRITE_E_FILEFORMAT;
  }
  if (FAILED(hr)) {
    IDWriteFontFace_Release((IDWriteFontFace *)f);
    return hr;
  }
  ttf_get_metrics(&f->tt, &f->m);
  ttf_get_style(&f->tt, &st);
  f->symbol = st.symbol;
  *out = (IDWriteFontFace *)f;
  return S_OK;
}

/* Gives the interfaces of a face. */
static HRESULT fc_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IDWriteFontFace, NULL};
  if (!ppv)
    return E_POINTER;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((dw_face *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG fc_AddRef(IUnknown *This) {
  return (ULONG)++((dw_face *)This)->ref;
}

/* Removes a reference; frees the face at 0. */
static ULONG fc_Release(IUnknown *This) {
  dw_face *f = (dw_face *)This;
  LONG r = --f->ref;
  if (r == 0) {
    if (f->glyphs) {
      UINT32 i;
      for (i = 0; i < f->tt.num_glyphs; i++)
        if (f->glyphs[i]) {
          d2d_path_free(f->glyphs[i]);
          free(f->glyphs[i]);
        }
    }
    free(f->glyphs);
    free(f->made);
    if (f->stream) {
      if (f->data)
        IDWriteFontFileStream_ReleaseFileFragment(f->stream, f->frag);
      IDWriteFontFileStream_Release(f->stream);
    }
    if (f->file)
      IDWriteFontFile_Release(f->file);
    free(f);
  }
  return (ULONG)r;
}

/* Gives the type. */
static DWRITE_FONT_FACE_TYPE fc_GetType(IDWriteFontFace *This) {
  return ((dw_face *)This)->type;
}

/* Gives the files (one file). */
static HRESULT fc_GetFiles(IDWriteFontFace *This, UINT32 *n, IDWriteFontFile **files) {
  dw_face *f = (dw_face *)This;
  if (!n)
    return E_INVALIDARG;
  if (files) {
    if (*n < 1)
      return E_INVALIDARG;
    files[0] = f->file;
    IDWriteFontFile_AddRef(f->file);
  }
  *n = 1;
  return S_OK;
}

/* Gives the index of the face in its file. */
static UINT32 fc_GetIndex(IDWriteFontFace *This) {
  return ((dw_face *)This)->index;
}

/* Gives the simulations. */
static DWRITE_FONT_SIMULATIONS fc_GetSimulations(IDWriteFontFace *This) {
  return ((dw_face *)This)->sims;
}

/* Tells if the face is a symbol font. */
static BOOL fc_IsSymbolFont(IDWriteFontFace *This) {
  return ((dw_face *)This)->symbol;
}

/* Copies the metrics of the engine to DWRITE_FONT_METRICS. */
static void face_metrics(dw_face *f, DWRITE_FONT_METRICS *m) {
  m->designUnitsPerEm = (UINT16)f->m.units_per_em;
  m->ascent = (UINT16)f->m.ascent;
  m->descent = (UINT16)f->m.descent;
  m->lineGap = (INT16)f->m.line_gap;
  m->capHeight = (UINT16)f->m.cap_height;
  m->xHeight = (UINT16)f->m.x_height;
  m->underlinePosition = (INT16)f->m.underline_pos;
  m->underlineThickness = (UINT16)f->m.underline_size;
  m->strikethroughPosition = (INT16)f->m.strike_pos;
  m->strikethroughThickness = (UINT16)f->m.strike_size;
}

/* Gives the metrics. */
static void fc_GetMetrics(IDWriteFontFace *This, DWRITE_FONT_METRICS *m) {
  if (m)
    face_metrics((dw_face *)This, m);
}

/* Gives the number of glyphs. */
static UINT16 fc_GetGlyphCount(IDWriteFontFace *This) {
  return ((dw_face *)This)->tt.num_glyphs;
}

/* Gives the design metrics of one glyph. */
static void glyph_metrics(dw_face *f, UINT16 g, DWRITE_GLYPH_METRICS *gm) {
  uint16_t adv, vadv;
  int16_t lsb, tsb, box[4];
  ttf_hmetrics(&f->tt, g, &adv, &lsb);
  ttf_vmetrics(&f->tt, g, &vadv, &tsb);
  memset(gm, 0, sizeof(*gm));
  gm->advanceWidth = adv;
  gm->advanceHeight = vadv;
  gm->verticalOriginY = f->m.ascent;
  if (ttf_glyph_box(&f->tt, g, box)) {
    gm->leftSideBearing = lsb;
    gm->rightSideBearing = (INT32)adv - (lsb + box[2] - box[0]);
    gm->topSideBearing = tsb;
    gm->bottomSideBearing = (INT32)vadv - (tsb + box[3] - box[1]);
  } else {
    gm->leftSideBearing = 0;
    gm->rightSideBearing = (INT32)adv;
    gm->topSideBearing = 0;
    gm->bottomSideBearing = (INT32)vadv;
  }
  if (f->sims & DWRITE_FONT_SIMULATIONS_BOLD) {
    INT32 extra = f->m.units_per_em / 32;
    gm->advanceWidth += (UINT32)extra;
    gm->rightSideBearing += extra;
  }
}

/* Gives the design metrics of glyphs. */
static HRESULT fc_GetDesignGlyphMetrics(IDWriteFontFace *This, const UINT16 *glyphs, UINT32 n,
                                                   DWRITE_GLYPH_METRICS *gm, BOOL sideways) {
  dw_face *f = (dw_face *)This;
  UINT32 i;
  (void)sideways;
  if (!glyphs || !gm)
    return E_INVALIDARG;
  for (i = 0; i < n; i++) {
    if (glyphs[i] >= f->tt.num_glyphs)
      return E_INVALIDARG;
    glyph_metrics(f, glyphs[i], &gm[i]);
  }
  return S_OK;
}

/* Gives the glyphs of code points. */
static HRESULT fc_GetGlyphIndices(IDWriteFontFace *This, const UINT32 *cps, UINT32 n, UINT16 *glyphs) {
  dw_face *f = (dw_face *)This;
  UINT32 i;
  if (!cps || !glyphs)
    return E_INVALIDARG;
  for (i = 0; i < n; i++)
    glyphs[i] = ttf_glyph(&f->tt, cps[i]);
  return S_OK;
}

/* Gives the data of a table of the face. */
static HRESULT fc_TryGetFontTable(IDWriteFontFace *This, UINT32 tag, const void **data, UINT32 *size,
                                             void **ctx, BOOL *exists) {
  dw_face *f = (dw_face *)This;
  uint32_t off;
  if (!data || !size || !ctx || !exists)
    return E_INVALIDARG;
  *data = NULL;
  *size = 0;
  *ctx = NULL;
  *exists = FALSE;
  if (ttf_dir_offset(f->data, f->size, f->index, &off) && off <= f->size - 12) {
    const uint8_t *d = f->data + off;
    unsigned n = ttf_u16(d + 4), i;
    if (ttf_dir_size(d) <= f->size - off)
      for (i = 0; i < n; i++) {
        const uint8_t *r = d + 12 + i * 16;
        uint32_t t = (uint32_t)r[0] | ((uint32_t)r[1] << 8) | ((uint32_t)r[2] << 16) | ((uint32_t)r[3] << 24);
        uint32_t to = ttf_u32(r + 8), tl = ttf_u32(r + 12);
        if (t == tag && to <= f->size && tl <= f->size - to) {
          *data = f->data + to;
          *size = tl;
          *exists = TRUE;
          break;
        }
      }
  }
  return S_OK;
}

/* Releases a table: nothing to do. */
static void fc_ReleaseFontTable(IDWriteFontFace *This, void *ctx) {
  (void)This;
  (void)ctx;
}

/* The receiver that changes TrueType contours to a path with y down. */
typedef struct glyph_build {
  d2d_path *p;
  float slant; /* the oblique simulation */
} glyph_build;

/* Gives a point of the path from a point of the font. */
static d2d_pt font_pt(const glyph_build *b, float x, float y) {
  d2d_pt p;
  p.x = x + b->slant * y;
  p.y = -y;
  return p;
}

/* Starts a contour. */
static void gb_move(void *ctx, float x, float y) {
  glyph_build *b = (glyph_build *)ctx;
  d2d_path_begin(b->p, font_pt(b, x, y), 0);
}

/* Adds a line. */
static void gb_line(void *ctx, float x, float y) {
  glyph_build *b = (glyph_build *)ctx;
  d2d_path_line(b->p, font_pt(b, x, y), 0);
}

/* Adds a quadratic curve. */
static void gb_quad(void *ctx, float cx, float cy, float x, float y) {
  glyph_build *b = (glyph_build *)ctx;
  d2d_path_quad(b->p, font_pt(b, cx, cy), font_pt(b, x, y), 0);
}

/* Ends a contour. */
static void gb_close(void *ctx) {
  glyph_build *b = (glyph_build *)ctx;
  d2d_path_end(b->p, 1);
}

/* Gives the outline of a glyph in font units with y down. */
const d2d_path *dw_face_glyph(dw_face *f, UINT16 glyph) {
  d2d_path *p;
  glyph_build b;
  ttf_sink s;
  if (glyph >= f->tt.num_glyphs)
    return NULL;
  if (!f->glyphs) {
    f->glyphs = (d2d_path **)calloc(f->tt.num_glyphs, sizeof(d2d_path *));
    f->made = (unsigned char *)calloc(f->tt.num_glyphs, 1);
    if (!f->glyphs || !f->made) {
      free(f->glyphs);
      free(f->made);
      f->glyphs = NULL;
      f->made = NULL;
      return NULL;
    }
  }
  if (f->made[glyph])
    return f->glyphs[glyph];
  f->made[glyph] = 1;
  p = (d2d_path *)calloc(1, sizeof(*p));
  if (!p)
    return NULL;
  p->fill_mode = D2D1_FILL_MODE_WINDING;
  b.p = p;
  b.slant = (f->sims & DWRITE_FONT_SIMULATIONS_OBLIQUE) ? 0.3639702f : 0.0f;
  s.move = gb_move;
  s.line = gb_line;
  s.quad = gb_quad;
  s.close = gb_close;
  s.ctx = &b;
  if (!ttf_outline(&f->tt, glyph, &s) || p->error || p->nfig == 0) {
    d2d_path_free(p);
    free(p);
    return NULL;
  }
  f->glyphs[glyph] = p;
  return p;
}

/* Sends the figures of a path, scaled and moved, to a sink. */
static void path_to_sink(const d2d_path *p, float sx, float sy, float dx, float dy, ID2D1SimplifiedGeometrySink *sink) {
  long i, k;
  for (i = 0; i < p->nfig; i++) {
    const d2d_fig *fg = &p->figs[i];
    D2D1_POINT_2F st;
    st.x = fg->start.x * sx + dx;
    st.y = fg->start.y * sy + dy;
    ID2D1SimplifiedGeometrySink_BeginFigure(sink, st, D2D1_FIGURE_BEGIN_FILLED);
    for (k = 0; k < fg->nseg; k++) {
      const d2d_seg *sg = &p->segs[fg->first + k];
      if (sg->type == D2D_SEG_LINE) {
        D2D1_POINT_2F q;
        q.x = sg->p[0].x * sx + dx;
        q.y = sg->p[0].y * sy + dy;
        ID2D1SimplifiedGeometrySink_AddLines(sink, &q, 1);
      } else {
        D2D1_BEZIER_SEGMENT bz;
        bz.point1.x = sg->p[0].x * sx + dx;
        bz.point1.y = sg->p[0].y * sy + dy;
        bz.point2.x = sg->p[1].x * sx + dx;
        bz.point2.y = sg->p[1].y * sy + dy;
        bz.point3.x = sg->p[2].x * sx + dx;
        bz.point3.y = sg->p[2].y * sy + dy;
        ID2D1SimplifiedGeometrySink_AddBeziers(sink, &bz, 1);
      }
    }
    ID2D1SimplifiedGeometrySink_EndFigure(sink, D2D1_FIGURE_END_CLOSED);
  }
}

/* Gives the advance of a glyph in font units, with the simulations. */
static float design_advance(dw_face *f, UINT16 g) {
  DWRITE_GLYPH_METRICS gm;
  glyph_metrics(f, g, &gm);
  return (float)gm.advanceWidth;
}

/* Sends the outlines of a glyph run to a geometry sink. */
static HRESULT fc_GetGlyphRunOutline(IDWriteFontFace *This, FLOAT em, const UINT16 *glyphs,
                                                const FLOAT *advances, const DWRITE_GLYPH_OFFSET *offsets,
                                                UINT32 n, BOOL sideways, BOOL rtl, IDWriteGeometrySink *sink) {
  dw_face *f = (dw_face *)This;
  float scale = em / f->tt.units_per_em, x = 0;
  UINT32 i;
  (void)sideways;
  if (!sink || (n && !glyphs))
    return E_INVALIDARG;
  ID2D1SimplifiedGeometrySink_SetFillMode(sink, D2D1_FILL_MODE_WINDING);
  for (i = 0; i < n; i++) {
    const d2d_path *p = dw_face_glyph(f, glyphs[i]);
    float adv = advances ? advances[i] : design_advance(f, glyphs[i]) * scale;
    float gx, gy = 0;
    if (rtl)
      x -= adv;
    gx = x;
    if (offsets) {
      gx += rtl ? -offsets[i].advanceOffset : offsets[i].advanceOffset;
      gy -= offsets[i].ascenderOffset;
    }
    if (p)
      path_to_sink(p, scale, scale, gx, gy, sink);
    if (!rtl)
      x += adv;
  }
  return S_OK;
}

/* Gives the recommended rendering mode. */
static HRESULT fc_GetRecommendedRenderingMode(IDWriteFontFace *This, FLOAT em, FLOAT ppd,
                                                         DWRITE_MEASURING_MODE mm, IDWriteRenderingParams *params,
                                                         DWRITE_RENDERING_MODE *mode) {
  (void)This;
  (void)params;
  if (!mode)
    return E_INVALIDARG;
  if (mm == DWRITE_MEASURING_MODE_GDI_CLASSIC)
    *mode = DWRITE_RENDERING_MODE_GDI_CLASSIC;
  else if (mm == DWRITE_MEASURING_MODE_GDI_NATURAL)
    *mode = DWRITE_RENDERING_MODE_GDI_NATURAL;
  else if (em * ppd >= 100.0f)
    *mode = DWRITE_RENDERING_MODE_OUTLINE;
  else
    *mode = DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC;
  return S_OK;
}

/* Gives the metrics for GDI: the design metrics. */
static HRESULT fc_GetGdiCompatibleMetrics(IDWriteFontFace *This, FLOAT em, FLOAT ppd,
                                                     const DWRITE_MATRIX *m, DWRITE_FONT_METRICS *out) {
  (void)em;
  (void)ppd;
  (void)m;
  if (!out)
    return E_INVALIDARG;
  face_metrics((dw_face *)This, out);
  return S_OK;
}

/* Gives the glyph metrics for GDI: the advances are whole pixels. */
static HRESULT fc_GetGdiCompatibleGlyphMetrics(IDWriteFontFace *This, FLOAT em, FLOAT ppd,
                                                          const DWRITE_MATRIX *m, BOOL natural, const UINT16 *glyphs,
                                                          UINT32 n, DWRITE_GLYPH_METRICS *gm, BOOL sideways) {
  dw_face *f = (dw_face *)This;
  float px = em * (ppd > 0 ? ppd : 1) * (m ? m->m22 : 1);
  HRESULT hr = fc_GetDesignGlyphMetrics(This, glyphs, n, gm, sideways);
  UINT32 i;
  (void)natural;
  if (FAILED(hr) || px <= 0)
    return hr;
  for (i = 0; i < n; i++) {
    float pixels = (float)gm[i].advanceWidth * px / f->tt.units_per_em;
    float whole = (float)(long)(pixels + 0.5f);
    gm[i].advanceWidth = (UINT32)(whole * f->tt.units_per_em / px + 0.5f);
  }
  return S_OK;
}

#include "dwrite_thunks_font.h"
