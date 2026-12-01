/* palette.c - IDirectDrawPalette and IDirectDrawClipper of softgfx.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "ddraw_int.h"

/* The IID of IUnknown: {00000000-0000-0000-C000-000000000046}. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives 1 when the two GUIDs are equal. */
int dd_guid_equal(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Gives the palette object of an interface pointer. */
#define PAL(p) ((dd_palette *)(void *)(p))

/* Gives the palette for IUnknown and IDirectDrawPalette. */
static HRESULT STDMETHODCALLTYPE pal_QueryInterface(IDirectDrawPalette FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  if (!ppv)
    return E_POINTER;
  if (dd_guid_equal((const GUID *)riid, &iid_unknown) ||
      dd_guid_equal((const GUID *)riid, &IID_IDirectDrawPalette)) {
    PAL(This)->ref++;
    *ppv = This;
    return DD_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE pal_AddRef(IDirectDrawPalette FAR *This) {
  return ++PAL(This)->ref;
}

/* Removes a reference. Frees the palette after the last one. */
static ULONG STDMETHODCALLTYPE pal_Release(IDirectDrawPalette FAR *This) {
  ULONG r = --PAL(This)->ref;
  if (r == 0)
    free(PAL(This));
  return r;
}

/* Gives the DDPCAPS_ flags of the palette. */
static HRESULT STDMETHODCALLTYPE pal_GetCaps(IDirectDrawPalette FAR *This, LPDWORD caps) {
  if (!caps)
    return DDERR_INVALIDPARAMS;
  *caps = PAL(This)->caps;
  return DD_OK;
}

/* Copies count entries from base to out. */
static HRESULT STDMETHODCALLTYPE pal_GetEntries(IDirectDrawPalette FAR *This, DWORD flags,
                                                DWORD base, DWORD count, LPPALETTEENTRY out) {
  dd_palette *p = PAL(This);
  DWORD i;
  (void)flags;
  if (!out || base >= (DWORD)p->count || count > (DWORD)p->count - base)
    return DDERR_INVALIDPARAMS;
  for (i = 0; i < count; i++) {
    out[i].peRed = p->entries[base + i].r;
    out[i].peGreen = p->entries[base + i].g;
    out[i].peBlue = p->entries[base + i].b;
    out[i].peFlags = p->entries[base + i].flags;
  }
  return DD_OK;
}

/* The palette is made by CreatePalette: gives DDERR_ALREADYINITIALIZED. */
static HRESULT STDMETHODCALLTYPE pal_Initialize(IDirectDrawPalette FAR *This, LPDIRECTDRAW dd,
                                                DWORD flags, LPPALETTEENTRY entries) {
  (void)This;
  (void)dd;
  (void)flags;
  (void)entries;
  return DDERR_ALREADYINITIALIZED;
}

/* Changes count entries from base. When the palette is on the primary
 * surface, shows the primary surface with the new colors. */
static HRESULT STDMETHODCALLTYPE pal_SetEntries(IDirectDrawPalette FAR *This, DWORD flags,
                                                DWORD base, DWORD count, LPPALETTEENTRY in) {
  dd_palette *p = PAL(This);
  DWORD i;
  (void)flags;
  if (!in || base >= (DWORD)p->count || count > (DWORD)p->count - base)
    return DDERR_INVALIDPARAMS;
  for (i = 0; i < count; i++) {
    p->entries[base + i].r = in[i].peRed;
    p->entries[base + i].g = in[i].peGreen;
    p->entries[base + i].b = in[i].peBlue;
    p->entries[base + i].flags = in[i].peFlags;
  }
  if (p->dd && p->dd->primary && p->dd->primary->pal == p)
    dd_present(p->dd);
  return DD_OK;
}

static const IDirectDrawPaletteVtbl pal_vtbl = {
    pal_QueryInterface, pal_AddRef,     pal_Release,   pal_GetCaps,
    pal_GetEntries,     pal_Initialize, pal_SetEntries,
};

/* Makes a palette object. */
HRESULT dd_palette_create(dd_object *dd, DWORD flags, const PALETTEENTRY *entries,
                          LPDIRECTDRAWPALETTE *out) {
  dd_palette *p;
  int n, i;
  if (!out)
    return DDERR_INVALIDPARAMS;
  *out = NULL;
  if (flags & DDPCAPS_8BIT)
    n = 256;
  else if (flags & DDPCAPS_4BIT)
    n = 16;
  else if (flags & DDPCAPS_2BIT)
    n = 4;
  else if (flags & DDPCAPS_1BIT)
    n = 2;
  else
    return DDERR_INVALIDPARAMS;
  p = (dd_palette *)calloc(1, sizeof(*p));
  if (!p)
    return DDERR_OUTOFMEMORY;
  p->iface.lpVtbl = (void *)&pal_vtbl; /* const in some headers only */
  p->ref = 1;
  p->dd = dd;
  p->caps = flags;
  p->count = n;
  if (entries) {
    for (i = 0; i < n; i++) {
      p->entries[i].r = entries[i].peRed;
      p->entries[i].g = entries[i].peGreen;
      p->entries[i].b = entries[i].peBlue;
      p->entries[i].flags = entries[i].peFlags;
    }
  }
  *out = &p->iface;
  return DD_OK;
}

/* Gives the clipper object of an interface pointer. */
#define CLIP(p) ((dd_clipper *)(void *)(p))

/* Gives the clipper for IUnknown and IDirectDrawClipper. */
static HRESULT STDMETHODCALLTYPE clip_QueryInterface(IDirectDrawClipper FAR *This, REFIID riid,
                                                     LPVOID FAR *ppv) {
  if (!ppv)
    return E_POINTER;
  if (dd_guid_equal((const GUID *)riid, &iid_unknown) ||
      dd_guid_equal((const GUID *)riid, &IID_IDirectDrawClipper)) {
    CLIP(This)->ref++;
    *ppv = This;
    return DD_OK;
  }
  *ppv = NULL;
  return E_NOINTERFACE;
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE clip_AddRef(IDirectDrawClipper FAR *This) {
  return ++CLIP(This)->ref;
}

/* Removes a reference. Frees the clipper after the last one. */
static ULONG STDMETHODCALLTYPE clip_Release(IDirectDrawClipper FAR *This) {
  ULONG r = --CLIP(This)->ref;
  if (r == 0) {
    free(CLIP(This)->list);
    free(CLIP(This));
  }
  return r;
}

/* Gives the clip list: the list of SetClipList, or the client area of
 * the window. */
static HRESULT STDMETHODCALLTYPE clip_GetClipList(IDirectDrawClipper FAR *This, LPRECT rect,
                                                  LPRGNDATA data, LPDWORD size) {
  dd_clipper *c = CLIP(This);
  DWORD need;
  (void)rect;
  if (!size)
    return DDERR_INVALIDPARAMS;
  if (c->list) {
    need = c->list->rdh.dwSize + c->list->rdh.nRgnSize;
    if (data && *size >= need)
      memcpy(data, c->list, (size_t)need);
    *size = need;
    return data && *size < need ? DDERR_REGIONTOOSMALL : DD_OK;
  }
  if (c->hwnd) {
    int w, h;
    RECT r;
    need = sizeof(RGNDATAHEADER) + sizeof(RECT);
    if (!data) {
      *size = need;
      return DD_OK;
    }
    if (*size < need)
      return DDERR_REGIONTOOSMALL;
    sgfx_plat_client_size((sgfx_hwnd)c->hwnd, &w, &h);
    r.left = 0;
    r.top = 0;
    r.right = w;
    r.bottom = h;
    data->rdh.dwSize = sizeof(RGNDATAHEADER);
    data->rdh.iType = RDH_RECTANGLES;
    data->rdh.nCount = 1;
    data->rdh.nRgnSize = sizeof(RECT);
    data->rdh.rcBound = r;
    memcpy(data->Buffer, &r, sizeof(r));
    *size = need;
    return DD_OK;
  }
  return DDERR_NOCLIPLIST;
}

/* Gives the window of the clipper. */
static HRESULT STDMETHODCALLTYPE clip_GetHWnd(IDirectDrawClipper FAR *This, HWND FAR *hwnd) {
  if (!hwnd)
    return DDERR_INVALIDPARAMS;
  *hwnd = CLIP(This)->hwnd;
  return DD_OK;
}

/* The clipper is made by CreateClipper: gives DDERR_ALREADYINITIALIZED. */
static HRESULT STDMETHODCALLTYPE clip_Initialize(IDirectDrawClipper FAR *This, LPDIRECTDRAW dd,
                                                 DWORD flags) {
  (void)This;
  (void)dd;
  (void)flags;
  return DDERR_ALREADYINITIALIZED;
}

/* Gives FALSE: the clip list of softgfx does not change by itself. */
static HRESULT STDMETHODCALLTYPE clip_IsClipListChanged(IDirectDrawClipper FAR *This,
                                                        BOOL FAR *changed) {
  (void)This;
  if (!changed)
    return DDERR_INVALIDPARAMS;
  *changed = FALSE;
  return DD_OK;
}

/* Keeps a copy of a clip list. A NULL list removes it. */
static HRESULT STDMETHODCALLTYPE clip_SetClipList(IDirectDrawClipper FAR *This, LPRGNDATA data,
                                                  DWORD flags) {
  dd_clipper *c = CLIP(This);
  RGNDATA *copy = NULL;
  (void)flags;
  if (c->hwnd)
    return DDERR_CLIPPERISUSINGHWND;
  if (data) {
    DWORD n = data->rdh.dwSize + data->rdh.nRgnSize;
    copy = (RGNDATA *)malloc((size_t)n);
    if (!copy)
      return DDERR_OUTOFMEMORY;
    memcpy(copy, data, (size_t)n);
  }
  free(c->list);
  c->list = copy;
  return DD_OK;
}

/* Sets the window of the clipper. */
static HRESULT STDMETHODCALLTYPE clip_SetHWnd(IDirectDrawClipper FAR *This, DWORD flags,
                                              HWND hwnd) {
  (void)flags;
  CLIP(This)->hwnd = hwnd;
  return DD_OK;
}

static const IDirectDrawClipperVtbl clip_vtbl = {
    clip_QueryInterface,    clip_AddRef,      clip_Release, clip_GetClipList, clip_GetHWnd,
    clip_Initialize,        clip_IsClipListChanged, clip_SetClipList, clip_SetHWnd,
};

/* Makes a clipper object. */
HRESULT dd_clipper_create(LPDIRECTDRAWCLIPPER *out) {
  dd_clipper *c;
  if (!out)
    return DDERR_INVALIDPARAMS;
  c = (dd_clipper *)calloc(1, sizeof(*c));
  if (!c) {
    *out = NULL;
    return DDERR_OUTOFMEMORY;
  }
  c->iface.lpVtbl = (void *)&clip_vtbl; /* const in some headers only */
  c->ref = 1;
  *out = &c->iface;
  return DD_OK;
}

/* Makes a clipper that no DirectDraw object owns. */
HRESULT WINAPI DirectDrawCreateClipper(DWORD dwFlags, LPDIRECTDRAWCLIPPER FAR *lplpDDClipper,
                                       IUnknown FAR *pUnkOuter) {
  (void)dwFlags;
  if (pUnkOuter)
    return CLASS_E_NOAGGREGATION;
  return dd_clipper_create(lplpDDClipper);
}
