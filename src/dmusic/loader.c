/* loader.c - the loader (IDirectMusicLoader8 and IDirectMusicLoader).
 *
 * The loader makes segments (from Standard MIDI Files) and collections
 * (from DLS files). It reads a file, a memory block or a stream. It keeps
 * the objects that it loads in a cache, so a second GetObject of the same
 * file or GUID gives the same object.
 *
 * GUID_DefaultGMCollection gives an empty collection. A segment that
 * downloads from it downloads nothing, and the built-in instruments of
 * the synthesizer play the General MIDI patches. softgfx does not use
 * gm.dls.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

/* windows.h makes GetObject a macro (GetObjectA or GetObjectW). */
#undef GetObject
/* The Win16 IStream reads and writes huge pointers. */
#ifndef HUGEP
#define HUGEP
#endif

#define LOADER8(p) DM_CONTAINER(p, dm_loader, iface)
#define LOADER7(p) DM_CONTAINER(p, dm_loader, iface7)
#define MSTREAM(p) DM_CONTAINER(p, dm_mstream, iface)

/* The length of a path of the loader, with its NUL. */
#define PATH_LEN 260
/* The number of classes that can have a search directory. */
#define MAX_DIRS 4

/* The low 32 bits of a (U)LARGE_INTEGER. The Win16 headers in C99 have
 * no "u" member. */
#if defined(SGFX_WINDOWS) && !defined(_WIN32) &&                                                   \
    !(defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L)
#define LOW(x) (x).LowPart
#define HIGH(x) (x).HighPart
#else
#define LOW(x) (x).u.LowPart
#define HIGH(x) (x).u.HighPart
#endif

/* ---- A stream on a memory block ---- */

/* An IStream on a block of memory. It frees the block when it owns it. */
typedef struct dm_mstream {
  IStream iface;
  ULONG ref;
  BYTE *data;
  DWORD size, pos;
  int owns;
} dm_mstream;

static HRESULT STDMETHODCALLTYPE ms_QueryInterface(IStream FAR *This, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (!dm_guid_equal(iid, &dm_iid_unknown) && !dm_guid_equal(iid, &IID_IStream)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  MSTREAM(This)->ref++;
  *out = This;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE ms_AddRef(IStream FAR *This) { return ++MSTREAM(This)->ref; }

static ULONG STDMETHODCALLTYPE ms_Release(IStream FAR *This) {
  dm_mstream *m = MSTREAM(This);
  ULONG n = --m->ref;
  if (n)
    return n;
  if (m->owns)
    free(m->data);
  free(m);
  return 0;
}

static HRESULT STDMETHODCALLTYPE ms_Read(IStream FAR *This, void HUGEP *buf, ULONG cb,
                                         ULONG FAR *done) {
  dm_mstream *m = MSTREAM(This);
  ULONG n = cb < m->size - m->pos ? cb : m->size - m->pos;
  memcpy(buf, m->data + m->pos, n);
  m->pos += n;
  if (done)
    *done = n;
  return n == cb ? S_OK : S_FALSE;
}

static HRESULT STDMETHODCALLTYPE ms_Write(IStream FAR *This, const void HUGEP *buf, ULONG cb,
                                          ULONG FAR *done) {
  (void)This, (void)buf, (void)cb;
  if (done)
    *done = 0;
  return STG_E_ACCESSDENIED;
}

static HRESULT STDMETHODCALLTYPE ms_Seek(IStream FAR *This, LARGE_INTEGER move, DWORD origin,
                                         ULARGE_INTEGER FAR *pos) {
  dm_mstream *m = MSTREAM(This);
  long base = origin == STREAM_SEEK_SET   ? 0
              : origin == STREAM_SEEK_CUR ? (long)m->pos
                                          : (long)m->size;
  long to = base + (long)LOW(move);
  if (origin > STREAM_SEEK_END || to < 0 || to > (long)m->size)
    return STG_E_INVALIDFUNCTION;
  m->pos = (DWORD)to;
  if (pos) {
    LOW(*pos) = m->pos;
    HIGH(*pos) = 0;
  }
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ms_SetSize(IStream FAR *This, ULARGE_INTEGER size) {
  (void)This, (void)size;
  return STG_E_ACCESSDENIED;
}

static HRESULT STDMETHODCALLTYPE ms_CopyTo(IStream FAR *This, IStream FAR *to, ULARGE_INTEGER cb,
                                           ULARGE_INTEGER FAR *read, ULARGE_INTEGER FAR *written) {
  (void)This, (void)to, (void)cb, (void)read, (void)written;
  return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE ms_Commit(IStream FAR *This, DWORD flags) {
  (void)This, (void)flags;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ms_Revert(IStream FAR *This) {
  (void)This;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ms_LockRegion(IStream FAR *This, ULARGE_INTEGER off,
                                               ULARGE_INTEGER cb, DWORD type) {
  (void)This, (void)off, (void)cb, (void)type;
  return STG_E_INVALIDFUNCTION;
}

static HRESULT STDMETHODCALLTYPE ms_UnlockRegion(IStream FAR *This, ULARGE_INTEGER off,
                                                 ULARGE_INTEGER cb, DWORD type) {
  (void)This, (void)off, (void)cb, (void)type;
  return STG_E_INVALIDFUNCTION;
}

static HRESULT STDMETHODCALLTYPE ms_Stat(IStream FAR *This, STATSTG FAR *st, DWORD flags) {
  (void)flags;
  if (!st)
    return E_POINTER;
  memset(st, 0, sizeof(*st));
  st->type = 2; /* STGTY_STREAM */
  LOW(st->cbSize) = MSTREAM(This)->size;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ms_Clone(IStream FAR *This, IStream FAR *FAR *out) {
  (void)This;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

static const IStreamVtbl ms_vtbl = {
    ms_QueryInterface, ms_AddRef, ms_Release, ms_Read,       ms_Write,        ms_Seek, ms_SetSize,
    ms_CopyTo,         ms_Commit, ms_Revert,  ms_LockRegion, ms_UnlockRegion, ms_Stat, ms_Clone,
};

/* Makes a stream on a block. With owns, the stream frees the block. */
static IStream FAR *mstream(BYTE *data, DWORD size, int owns) {
  dm_mstream *m = (dm_mstream *)calloc(1, sizeof(*m));
  if (!m) {
    if (owns)
      free(data);
    return NULL;
  }
  m->iface.lpVtbl = (void *)&ms_vtbl;
  m->ref = 1;
  m->data = data;
  m->size = size;
  m->owns = owns;
  return &m->iface;
}

/* ---- The loader ---- */

/* An object of the cache, or a description that SetObject gave. */
typedef struct dm_entry {
  struct dm_entry *next;
  DMUS_OBJECTDESC desc;
  IUnknown FAR *obj; /* NULL until it is loaded */
} dm_entry;

/* The search directory of a class. */
typedef struct dm_dir {
  GUID cls;
  char path[PATH_LEN];
} dm_dir;

typedef struct dm_loader {
  IDirectMusicLoader8 iface;
  IDirectMusicLoader iface7;
  ULONG ref;
  dm_entry *entries;
  dm_dir dirs[MAX_DIRS];
  int ndirs;
  BOOL cache_off;
} dm_loader;

/* Copies a wide string to a byte string. Characters above 0xFF become '?'. */
static void narrow(char *dst, const WCHAR FAR *src, int n) {
  int i;
  for (i = 0; i < n - 1 && src[i]; i++)
    dst[i] = src[i] < 0x100 ? (char)src[i] : '?';
  dst[i] = 0;
}

/* Compares two wide strings, with no difference between the cases of ASCII letters. */
static int wide_equal(const WCHAR FAR *a, const WCHAR FAR *b) {
  for (;; a++, b++) {
    WCHAR x = *a >= 'A' && *a <= 'Z' ? (WCHAR)(*a + 32) : *a;
    WCHAR y = *b >= 'A' && *b <= 'Z' ? (WCHAR)(*b + 32) : *b;
    if (x != y)
      return 0;
    if (!x)
      return 1;
  }
}

/* Gives 1 when a cache entry agrees with a description. The object GUID
 * comes first, then the file name, then the name. */
static int matches(const dm_entry *e, const DMUS_OBJECTDESC *d) {
  DWORD v = d->dwValidData, ev = e->desc.dwValidData;
  if ((v & DMUS_OBJ_CLASS) && (ev & DMUS_OBJ_CLASS) &&
      !dm_guid_equal(&d->guidClass, &e->desc.guidClass))
    return 0;
  if (v & DMUS_OBJ_OBJECT)
    return (ev & DMUS_OBJ_OBJECT) && dm_guid_equal(&d->guidObject, &e->desc.guidObject);
  if (v & (DMUS_OBJ_FILENAME | DMUS_OBJ_FULLPATH))
    return (ev & (DMUS_OBJ_FILENAME | DMUS_OBJ_FULLPATH)) &&
           wide_equal(d->wszFileName, e->desc.wszFileName);
  if (v & DMUS_OBJ_NAME)
    return (ev & DMUS_OBJ_NAME) && wide_equal(d->wszName, e->desc.wszName);
  return 0;
}

static dm_entry *find(dm_loader *l, const DMUS_OBJECTDESC *d) {
  dm_entry *e;
  for (e = l->entries; e; e = e->next)
    if (matches(e, d))
      return e;
  return NULL;
}

/* Gives the search directory of a class, or "". */
static const char *dir_of(const dm_loader *l, REFGUID cls) {
  int i;
  for (i = 0; i < l->ndirs; i++)
    if (dm_guid_equal(&l->dirs[i].cls, cls))
      return l->dirs[i].path;
  for (i = 0; i < l->ndirs; i++)
    if (dm_guid_equal(&l->dirs[i].cls, &GUID_DirectMusicAllTypes))
      return l->dirs[i].path;
  return "";
}

/* Reads a whole file into a stream. */
static HRESULT file_stream(const char *path, IStream FAR *FAR *out) {
  FILE *f = fopen(path, "rb");
  BYTE *data = NULL;
  long size = 0;
  if (!f)
    return DMUS_E_LOADER_FAILEDOPEN;
  if (fseek(f, 0, SEEK_END) == 0)
    size = ftell(f);
  if (size > 0 && fseek(f, 0, SEEK_SET) == 0 && (data = (BYTE *)malloc((size_t)size)) != NULL &&
      fread(data, 1, (size_t)size, f) != (size_t)size) {
    free(data);
    data = NULL;
  }
  fclose(f);
  if (!data)
    return size > 0 ? E_OUTOFMEMORY : DMUS_E_LOADER_FAILEDOPEN;
  *out = mstream(data, (DWORD)size, 1);
  return *out ? S_OK : E_OUTOFMEMORY;
}

/* Gives the stream of a description: its stream, its memory or its file. */
static HRESULT open_desc(dm_loader *l, const DMUS_OBJECTDESC *d, IStream FAR *FAR *out) {
  char name[PATH_LEN], path[PATH_LEN * 2];
  *out = NULL;
  if ((d->dwValidData & DMUS_OBJ_STREAM) && d->pStream) {
    *out = d->pStream;
    d->pStream->lpVtbl->AddRef(d->pStream);
    return S_OK;
  }
  if ((d->dwValidData & DMUS_OBJ_MEMORY) && d->pbMemData) {
    *out = mstream(d->pbMemData, (DWORD)d->llMemLength, 0);
    return *out ? S_OK : E_OUTOFMEMORY;
  }
  if (!(d->dwValidData & (DMUS_OBJ_FILENAME | DMUS_OBJ_FULLPATH)))
    return DMUS_E_LOADER_NOFILENAME;
  narrow(name, d->wszFileName, PATH_LEN);
  if (d->dwValidData & DMUS_OBJ_FULLPATH) {
    strcpy(path, name);
  } else {
    const char *dir = dir_of(l, &d->guidClass);
    size_t n = strlen(dir);
    strcpy(path, dir);
    if (n && dir[n - 1] != '/' && dir[n - 1] != '\\')
      strcat(path, "/");
    strcat(path, name);
  }
  return file_stream(path, out);
}

/* Makes an object of a class and loads it from a stream (no stream: an
 * empty object). */
static HRESULT create(REFGUID cls, IStream FAR *st, IUnknown FAR *FAR *out) {
  IUnknown FAR *u = NULL;
  IPersistStream FAR *ps = NULL;
  HRESULT hr;
  if (dm_guid_equal(cls, &CLSID_DirectMusicSegment)) {
    dm_segment *s;
    if (FAILED(hr = dm_segment_create(&s)))
      return hr;
    u = (IUnknown FAR *)(void *)&s->iface;
  } else if (dm_guid_equal(cls, &CLSID_DirectMusicCollection)) {
    dm_collection *c;
    if (FAILED(hr = dm_collection_create(&c)))
      return hr;
    u = (IUnknown FAR *)(void *)&c->iface;
  } else {
    return DMUS_E_LOADER_NOCLASSID;
  }
  if (st) {
    hr = dm_query(u, &IID_IPersistStream, (void **)&ps);
    if (SUCCEEDED(hr)) {
      hr = ps->lpVtbl->Load(ps, st);
      ps->lpVtbl->Release(ps);
    }
    if (FAILED(hr)) {
      dm_release(u);
      return hr;
    }
  }
  *out = u;
  return S_OK;
}

/* Adds an entry for a description, or gives the entry that agrees with it. */
static dm_entry *entry_for(dm_loader *l, const DMUS_OBJECTDESC *d) {
  dm_entry *e = find(l, d);
  if (e)
    return e;
  if (!(e = (dm_entry *)calloc(1, sizeof(*e))))
    return NULL;
  memcpy(&e->desc, d, d->dwSize < sizeof(e->desc) ? d->dwSize : sizeof(e->desc));
  e->desc.dwSize = sizeof(e->desc);
  /* The loader does not keep the memory, the stream or the size of the caller. */
  e->desc.dwValidData &= ~(DWORD)(DMUS_OBJ_MEMORY | DMUS_OBJ_STREAM | DMUS_OBJ_LOADED);
  e->desc.pbMemData = NULL;
  e->desc.pStream = NULL;
  e->next = l->entries;
  l->entries = e;
  return e;
}

/* Releases the object of an entry. */
static void drop(dm_entry *e) {
  if (e->obj) {
    dm_release(e->obj);
    e->obj = NULL;
  }
  e->desc.dwValidData &= ~(DWORD)DMUS_OBJ_LOADED;
}

static HRESULT ld_QueryInterface(dm_loader *l, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (dm_guid_equal(iid, &dm_iid_unknown) || dm_guid_equal(iid, &IID_IDirectMusicLoader8))
    *out = &l->iface;
  else if (dm_guid_equal(iid, &IID_IDirectMusicLoader))
    *out = &l->iface7;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  l->ref++;
  return S_OK;
}

static ULONG ld_AddRef(dm_loader *l) { return ++l->ref; }

static ULONG ld_Release(dm_loader *l) {
  ULONG n = --l->ref;
  if (n)
    return n;
  while (l->entries) {
    dm_entry *e = l->entries;
    l->entries = e->next;
    drop(e);
    free(e);
  }
  free(l);
  return 0;
}

static HRESULT ld_GetObject(dm_loader *l, LPDMUS_OBJECTDESC d, REFIID iid, LPVOID FAR *out) {
  DMUS_OBJECTDESC want;
  IStream FAR *st = NULL;
  IUnknown FAR *obj = NULL;
  dm_entry *e;
  HRESULT hr;
  if (!d || !out)
    return E_POINTER;
  *out = NULL;
  memset(&want, 0, sizeof(want));
  memcpy(&want, d, d->dwSize && d->dwSize < sizeof(want) ? d->dwSize : sizeof(want));
  if ((want.dwValidData & DMUS_OBJ_OBJECT) &&
      dm_guid_equal(&want.guidObject, &GUID_DefaultGMCollection)) {
    want.dwValidData |= DMUS_OBJ_CLASS;
    want.guidClass = CLSID_DirectMusicCollection;
  }
  if (!(want.dwValidData & DMUS_OBJ_CLASS))
    return DMUS_E_LOADER_NOCLASSID;
  /* An object of the cache. */
  e = (want.dwValidData & (DMUS_OBJ_MEMORY | DMUS_OBJ_STREAM)) ? NULL : find(l, &want);
  if (e && e->obj)
    return dm_query(e->obj, iid, out);
  if (e && !(want.dwValidData & (DMUS_OBJ_FILENAME | DMUS_OBJ_FULLPATH)) &&
      (e->desc.dwValidData & (DMUS_OBJ_FILENAME | DMUS_OBJ_FULLPATH))) {
    /* SetObject gave the file of this GUID or name. */
    want.dwValidData |= e->desc.dwValidData & (DMUS_OBJ_FILENAME | DMUS_OBJ_FULLPATH);
    memcpy(want.wszFileName, e->desc.wszFileName, sizeof(want.wszFileName));
  }
  if ((want.dwValidData & DMUS_OBJ_OBJECT) &&
      dm_guid_equal(&want.guidObject, &GUID_DefaultGMCollection)) {
    hr = create(&want.guidClass, NULL, &obj);
  } else {
    if (FAILED(hr = open_desc(l, &want, &st)))
      return hr;
    hr = create(&want.guidClass, st, &obj);
    st->lpVtbl->Release(st);
  }
  if (FAILED(hr))
    return hr;
  hr = dm_query(obj, iid, out);
  if (SUCCEEDED(hr) && !l->cache_off && (e = entry_for(l, &want)) != NULL) {
    drop(e);
    e->obj = obj;
    e->desc.dwValidData |= DMUS_OBJ_LOADED;
    return hr;
  }
  dm_release(obj);
  return hr;
}

static HRESULT ld_SetObject(dm_loader *l, LPDMUS_OBJECTDESC d) {
  if (!d)
    return E_POINTER;
  if (!(d->dwValidData & DMUS_OBJ_CLASS))
    return DMUS_E_LOADER_NOCLASSID;
  return entry_for(l, d) ? S_OK : E_OUTOFMEMORY;
}

static HRESULT ld_SetSearchDirectory(dm_loader *l, REFGUID cls, WCHAR FAR *path, BOOL clear) {
  int i;
  if (!path)
    return E_POINTER;
  if (clear) {
    dm_entry **pp = &l->entries;
    while (*pp) {
      dm_entry *e = *pp;
      if (!e->obj && (dm_guid_equal(cls, &GUID_DirectMusicAllTypes) ||
                      dm_guid_equal(cls, &e->desc.guidClass))) {
        *pp = e->next;
        free(e);
      } else {
        pp = &e->next;
      }
    }
  }
  for (i = 0; i < l->ndirs && !dm_guid_equal(&l->dirs[i].cls, cls); i++)
    ;
  if (i == MAX_DIRS)
    return E_OUTOFMEMORY;
  if (i == l->ndirs)
    l->ndirs++;
  l->dirs[i].cls = *cls;
  narrow(l->dirs[i].path, path, PATH_LEN);
  return S_OK;
}

static HRESULT ld_ScanDirectory(dm_loader *l, REFGUID cls, WCHAR FAR *ext, WCHAR FAR *file) {
  (void)l, (void)cls, (void)ext, (void)file;
  /* The C library gives no portable way to list a directory. */
  return S_FALSE;
}

/* Gives the entry of a loaded object, or NULL. */
static dm_entry *entry_of(dm_loader *l, IUnknown FAR *obj) {
  void *id = dm_identity(obj);
  dm_entry *e;
  for (e = l->entries; e; e = e->next)
    if (e->obj && dm_identity(e->obj) == id)
      return e;
  return NULL;
}

static HRESULT ld_CacheObject(dm_loader *l, IDirectMusicObject FAR *obj) {
  DMUS_OBJECTDESC d;
  dm_entry *e;
  if (!obj)
    return E_POINTER;
  if (entry_of(l, (IUnknown FAR *)(void *)obj))
    return S_FALSE;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  if (FAILED(IDirectMusicObject_GetDescriptor(obj, &d)) || !(d.dwValidData & DMUS_OBJ_CLASS))
    return DMUS_E_LOADER_NOCLASSID;
  if (!(e = entry_for(l, &d)))
    return E_OUTOFMEMORY;
  drop(e);
  IDirectMusicObject_AddRef(obj);
  e->obj = (IUnknown FAR *)(void *)obj;
  e->desc.dwValidData |= DMUS_OBJ_LOADED;
  return S_OK;
}

static HRESULT ld_ReleaseObjectByUnknown(dm_loader *l, IUnknown FAR *obj) {
  dm_entry *e;
  if (!obj)
    return E_POINTER;
  if (!(e = entry_of(l, obj)))
    return S_FALSE;
  drop(e);
  return S_OK;
}

static HRESULT ld_ReleaseObject(dm_loader *l, IDirectMusicObject FAR *obj) {
  return ld_ReleaseObjectByUnknown(l, (IUnknown FAR *)(void *)obj);
}

static HRESULT ld_ClearCache(dm_loader *l, REFGUID cls) {
  dm_entry *e;
  for (e = l->entries; e; e = e->next)
    if (dm_guid_equal(cls, &GUID_DirectMusicAllTypes) || dm_guid_equal(cls, &e->desc.guidClass))
      drop(e);
  return S_OK;
}

static HRESULT ld_EnableCache(dm_loader *l, REFGUID cls, BOOL on) {
  BOOL was = !l->cache_off;
  /* One switch for all the classes. */
  if (!on)
    ld_ClearCache(l, cls);
  l->cache_off = !on;
  return was == on ? S_FALSE : S_OK;
}

static HRESULT ld_EnumObject(dm_loader *l, REFGUID cls, DWORD index, LPDMUS_OBJECTDESC d) {
  dm_entry *e;
  if (!d)
    return E_POINTER;
  for (e = l->entries; e; e = e->next)
    if (dm_guid_equal(cls, &GUID_DirectMusicAllTypes) || dm_guid_equal(cls, &e->desc.guidClass)) {
      if (!index--) {
        DWORD size = d->dwSize ? d->dwSize : sizeof(*d);
        memcpy(d, &e->desc, size < sizeof(*d) ? size : sizeof(*d));
        d->dwSize = size;
        return S_OK;
      }
    }
  return S_FALSE;
}

static void ld_CollectGarbage(dm_loader *l) { (void)l; }

static HRESULT ld_LoadObjectFromFile(dm_loader *l, REFGUID cls, REFIID iid, WCHAR FAR *path,
                                     void FAR *FAR *out) {
  DMUS_OBJECTDESC d;
  int i;
  if (!path || !out)
    return E_POINTER;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwValidData = DMUS_OBJ_CLASS | DMUS_OBJ_FILENAME | DMUS_OBJ_FULLPATH;
  d.guidClass = *cls;
  for (i = 0; i < DMUS_MAX_FILENAME - 1 && path[i]; i++)
    d.wszFileName[i] = path[i];
  /* A name with no directory is in the search directory. */
  for (i = 0; path[i]; i++)
    if (path[i] == '/' || path[i] == '\\' || path[i] == ':')
      break;
  if (!path[i])
    d.dwValidData &= ~(DWORD)DMUS_OBJ_FULLPATH;
  return ld_GetObject(l, &d, iid, out);
}

#define LOADER_METHODS(M)                                                                          \
  M(HRESULT, QueryInterface, (, REFIID a, LPVOID FAR * b), (, a, b))                               \
  M(ULONG, AddRef, (), ())                                                                         \
  M(ULONG, Release, (), ())                                                                        \
  M(HRESULT, GetObject, (, LPDMUS_OBJECTDESC a, REFIID b, LPVOID FAR * c), (, a, b, c))            \
  M(HRESULT, SetObject, (, LPDMUS_OBJECTDESC a), (, a))                                            \
  M(HRESULT, SetSearchDirectory, (, REFGUID a, WCHAR FAR * b, BOOL c), (, a, b, c))                \
  M(HRESULT, ScanDirectory, (, REFGUID a, WCHAR FAR * b, WCHAR FAR * c), (, a, b, c))              \
  M(HRESULT, CacheObject, (, IDirectMusicObject FAR * a), (, a))                                   \
  M(HRESULT, ReleaseObject, (, IDirectMusicObject FAR * a), (, a))                                 \
  M(HRESULT, ClearCache, (, REFGUID a), (, a))                                                     \
  M(HRESULT, EnableCache, (, REFGUID a, BOOL b), (, a, b))                                         \
  M(HRESULT, EnumObject, (, REFGUID a, DWORD b, LPDMUS_OBJECTDESC c), (, a, b, c))
#define LOADER8_METHODS(M)                                                                         \
  LOADER_METHODS(M)                                                                                \
  M(void, CollectGarbage, (), ())                                                                  \
  M(HRESULT, ReleaseObjectByUnknown, (, IUnknown FAR * a), (, a))                                  \
  M(HRESULT, LoadObjectFromFile, (, REFGUID a, REFIID b, WCHAR FAR * c, void FAR *FAR *d),         \
    (, a, b, c, d))

#define LD8_THUNK(ret, name, params, args)                                                         \
  DM_THUNK(IDirectMusicLoader8, ld8_, ld_, LOADER8, ret, name, params, args)
#define LD7_THUNK(ret, name, params, args)                                                         \
  DM_THUNK(IDirectMusicLoader, ld7_, ld_, LOADER7, ret, name, params, args)
#define LD8_ENTRY(ret, name, params, args) ld8_##name,
#define LD7_ENTRY(ret, name, params, args) ld7_##name,
LOADER8_METHODS(LD8_THUNK)
LOADER_METHODS(LD7_THUNK)
static const IDirectMusicLoader8Vtbl ld8_vtbl = {LOADER8_METHODS(LD8_ENTRY)};
static const IDirectMusicLoaderVtbl ld7_vtbl = {LOADER_METHODS(LD7_ENTRY)};

HRESULT dm_loader_create(REFIID iid, LPVOID FAR *out) {
  dm_loader *l = (dm_loader *)calloc(1, sizeof(*l));
  HRESULT hr;
  if (!l)
    return E_OUTOFMEMORY;
  l->iface.lpVtbl = (void *)&ld8_vtbl;
  l->iface7.lpVtbl = (void *)&ld7_vtbl;
  l->ref = 1;
  hr = ld_QueryInterface(l, iid, out);
  ld_Release(l);
  return hr;
}
