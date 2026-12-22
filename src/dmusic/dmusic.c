/* dmusic.c - the DirectMusic object (IDirectMusic, IDirectMusic2 and
 * IDirectMusic8) and SgfxDirectMusicCreate.
 *
 * The object has one port, the software synthesizer of softgfx, and one
 * master clock, the system clock. An external master clock
 * (SetExternalMasterClock) replaces the system clock for the ports.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

#ifndef CLASS_E_CLASSNOTAVAILABLE
#define CLASS_E_CLASSNOTAVAILABLE ((HRESULT)0x80040111L)
#endif

#define OBJ(p) DM_CONTAINER(p, dm_object, iface)

/* The time function of the master clock. */
static REFERENCE_TIME master_now(dm_clock *c) {
  (void)c;
  return dm_master_time();
}

static HRESULT STDMETHODCALLTYPE dm_QueryInterface(IDirectMusic8 FAR *This, REFIID iid,
                                                   LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (dm_guid_equal(iid, &IID_IDirectMusic))
    *out = &OBJ(This)->iface7;
  else if (dm_guid_equal(iid, &dm_iid_unknown) || dm_guid_equal(iid, &IID_IDirectMusic2) ||
           dm_guid_equal(iid, &IID_IDirectMusic8))
    *out = This;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  OBJ(This)->ref++;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE dm_AddRef(IDirectMusic8 FAR *This) { return ++OBJ(This)->ref; }

static ULONG STDMETHODCALLTYPE dm_Release(IDirectMusic8 FAR *This) {
  dm_object *o = OBJ(This);
  ULONG n = --o->ref;
  if (n)
    return n;
  if (o->ds)
    IDirectSound_Release(o->ds);
  if (o->external)
    IReferenceClock_Release(o->external);
  IReferenceClock_Release(&o->master->iface);
  free(o);
  return 0;
}

static HRESULT STDMETHODCALLTYPE dm_EnumPort(IDirectMusic8 FAR *This, DWORD index,
                                             LPDMUS_PORTCAPS caps) {
  (void)This;
  if (!caps)
    return E_POINTER;
  if (caps->dwSize != sizeof(*caps))
    return E_INVALIDARG;
  if (index)
    return S_FALSE;
  dm_port_caps(caps);
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE dm_CreateMusicBuffer(IDirectMusic8 FAR *This,
                                                      LPDMUS_BUFFERDESC desc,
                                                      LPDIRECTMUSICBUFFER FAR *out,
                                                      LPUNKNOWN outer) {
  (void)This;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  return dm_buffer_create(desc, out);
}

static HRESULT STDMETHODCALLTYPE dm_CreatePort(IDirectMusic8 FAR *This, REFCLSID cls,
                                               LPDMUS_PORTPARAMS params, LPDIRECTMUSICPORT FAR *out,
                                               LPUNKNOWN outer) {
  static const GUID null_guid = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};
  dm_port *p;
  HRESULT hr;
  if (!cls || !params || !out)
    return E_POINTER;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (params->dwSize != sizeof(DMUS_PORTPARAMS7) && params->dwSize != sizeof(DMUS_PORTPARAMS8))
    return E_INVALIDARG;
  if (!dm_guid_equal(cls, &null_guid) && !dm_guid_equal(cls, &GUID_SgfxSynthPort))
    return E_NOINTERFACE;
  dm_enter();
  hr = dm_port_create(OBJ(This), params, params->dwSize, &p);
  if (SUCCEEDED(hr)) {
    /* Give back the values that the port uses. */
    DWORD size = params->dwSize;
    memcpy(params, &p->params, size);
    params->dwSize = size;
    *out = &p->iface;
  }
  return dm_leave(hr);
}

/* Fills the information of the system clock. */
static void clock_info(DMUS_CLOCKINFO *info) {
  static const char name[] = "System Clock";
  DWORD size = info->dwSize;
  int i;
  memset(info, 0, size);
  info->dwSize = size;
  info->ctType = DMUS_CLOCK_SYSTEM;
  info->guidClock = GUID_SgfxSysClock;
  for (i = 0; name[i]; i++)
    info->wszDescription[i] = (WCHAR)name[i];
  if (size == sizeof(DMUS_CLOCKINFO8))
    info->dwFlags = DMUS_CLOCKF_GLOBAL;
}

static HRESULT STDMETHODCALLTYPE dm_EnumMasterClock(IDirectMusic8 FAR *This, DWORD index,
                                                    LPDMUS_CLOCKINFO info) {
  (void)This;
  if (!info)
    return E_POINTER;
  if (info->dwSize != sizeof(DMUS_CLOCKINFO7) && info->dwSize != sizeof(DMUS_CLOCKINFO8))
    return E_INVALIDARG;
  if (index)
    return S_FALSE;
  clock_info(info);
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE dm_GetMasterClock(IDirectMusic8 FAR *This, LPGUID guid,
                                                   IReferenceClock FAR *FAR *out) {
  dm_object *o = OBJ(This);
  IReferenceClock *c = o->external ? o->external : &o->master->iface;
  if (guid)
    *guid = GUID_SgfxSysClock;
  if (out) {
    IReferenceClock_AddRef(c);
    *out = c;
  }
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE dm_SetMasterClock(IDirectMusic8 FAR *This, REFGUID guid) {
  (void)This;
  if (!guid)
    return E_POINTER;
  return dm_guid_equal(guid, &GUID_SgfxSysClock) ? S_OK : E_INVALIDARG;
}

static HRESULT STDMETHODCALLTYPE dm_Activate(IDirectMusic8 FAR *This, BOOL on) {
  (void)This, (void)on;
  /* Each port is active from its own Activate. */
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE dm_GetDefaultPort(IDirectMusic8 FAR *This, LPGUID guid) {
  (void)This;
  if (!guid)
    return E_POINTER;
  *guid = GUID_SgfxSynthPort;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE dm_SetDirectSound(IDirectMusic8 FAR *This, LPDIRECTSOUND ds,
                                                   HWND hwnd) {
  dm_object *o = OBJ(This);
  (void)hwnd;
  dm_enter();
  if (o->ds)
    IDirectSound_Release(o->ds);
  o->ds = ds;
  if (ds)
    IDirectSound_AddRef(ds);
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE dm_SetExternalMasterClock(IDirectMusic8 FAR *This,
                                                           IReferenceClock FAR *clock) {
  dm_object *o = OBJ(This);
  if (!clock)
    return E_POINTER;
  dm_enter();
  IReferenceClock_AddRef(clock);
  if (o->external)
    IReferenceClock_Release(o->external);
  o->external = clock;
  return dm_leave(S_OK);
}

static const IDirectMusic8Vtbl dmusic_vtbl = {
    dm_QueryInterface,         dm_AddRef,     dm_Release,         dm_EnumPort,
    dm_CreateMusicBuffer,      dm_CreatePort, dm_EnumMasterClock, dm_GetMasterClock,
    dm_SetMasterClock,         dm_Activate,   dm_GetDefaultPort,  dm_SetDirectSound,
    dm_SetExternalMasterClock,
};

/* The methods of IDirectMusic call the methods of IDirectMusic8: the
 * thunks keep the types of the functions correct. */
#define I7(p) (&DM_CONTAINER(p, dm_object, iface7)->iface)

static HRESULT STDMETHODCALLTYPE dm7_QueryInterface(IDirectMusic FAR *This, REFIID iid,
                                                    LPVOID FAR *out) {
  return dm_QueryInterface(I7(This), iid, out);
}
static ULONG STDMETHODCALLTYPE dm7_AddRef(IDirectMusic FAR *This) { return dm_AddRef(I7(This)); }
static ULONG STDMETHODCALLTYPE dm7_Release(IDirectMusic FAR *This) { return dm_Release(I7(This)); }
static HRESULT STDMETHODCALLTYPE dm7_EnumPort(IDirectMusic FAR *This, DWORD i, LPDMUS_PORTCAPS c) {
  return dm_EnumPort(I7(This), i, c);
}
static HRESULT STDMETHODCALLTYPE dm7_CreateMusicBuffer(IDirectMusic FAR *This, LPDMUS_BUFFERDESC d,
                                                       LPDIRECTMUSICBUFFER FAR *b, LPUNKNOWN o) {
  return dm_CreateMusicBuffer(I7(This), d, b, o);
}
static HRESULT STDMETHODCALLTYPE dm7_CreatePort(IDirectMusic FAR *This, REFCLSID c,
                                                LPDMUS_PORTPARAMS p, LPDIRECTMUSICPORT FAR *out,
                                                LPUNKNOWN o) {
  return dm_CreatePort(I7(This), c, p, out, o);
}
static HRESULT STDMETHODCALLTYPE dm7_EnumMasterClock(IDirectMusic FAR *This, DWORD i,
                                                     LPDMUS_CLOCKINFO c) {
  return dm_EnumMasterClock(I7(This), i, c);
}
static HRESULT STDMETHODCALLTYPE dm7_GetMasterClock(IDirectMusic FAR *This, LPGUID g,
                                                    IReferenceClock FAR *FAR *c) {
  return dm_GetMasterClock(I7(This), g, c);
}
static HRESULT STDMETHODCALLTYPE dm7_SetMasterClock(IDirectMusic FAR *This, REFGUID g) {
  return dm_SetMasterClock(I7(This), g);
}
static HRESULT STDMETHODCALLTYPE dm7_Activate(IDirectMusic FAR *This, BOOL on) {
  return dm_Activate(I7(This), on);
}
static HRESULT STDMETHODCALLTYPE dm7_GetDefaultPort(IDirectMusic FAR *This, LPGUID g) {
  return dm_GetDefaultPort(I7(This), g);
}
static HRESULT STDMETHODCALLTYPE dm7_SetDirectSound(IDirectMusic FAR *This, LPDIRECTSOUND ds,
                                                    HWND hwnd) {
  return dm_SetDirectSound(I7(This), ds, hwnd);
}

static const IDirectMusicVtbl dmusic7_vtbl = {
    dm7_QueryInterface,    dm7_AddRef,     dm7_Release,         dm7_EnumPort,
    dm7_CreateMusicBuffer, dm7_CreatePort, dm7_EnumMasterClock, dm7_GetMasterClock,
    dm7_SetMasterClock,    dm7_Activate,   dm7_GetDefaultPort,  dm7_SetDirectSound,
};

HRESULT WINAPI SgfxDirectMusicCreate(REFCLSID clsid, REFIID iid, LPVOID FAR *out) {
  dm_object *o;
  HRESULT hr;
  if (!clsid || !iid || !out)
    return E_POINTER;
  *out = NULL;
  if (dm_guid_equal(clsid, &CLSID_DirectMusicCollection)) {
    dm_collection *c;
    if (FAILED(hr = dm_collection_create(&c)))
      return hr;
    hr = IDirectMusicCollection_QueryInterface(&c->iface, iid, out);
    IDirectMusicCollection_Release(&c->iface);
    return hr;
  }
  if (dm_guid_equal(clsid, &CLSID_DirectMusicLoader))
    return dm_loader_create(iid, out);
  if (dm_guid_equal(clsid, &CLSID_DirectMusicPerformance))
    return dm_perf_create(iid, out);
  if (dm_guid_equal(clsid, &CLSID_DirectMusicSegment)) {
    dm_segment *s;
    if (FAILED(hr = dm_segment_create(&s)))
      return hr;
    hr = IDirectMusicSegment8_QueryInterface(&s->iface, iid, out);
    IDirectMusicSegment8_Release(&s->iface);
    return hr;
  }
  if (!dm_guid_equal(clsid, &CLSID_DirectMusic))
    return CLASS_E_CLASSNOTAVAILABLE;
  o = (dm_object *)calloc(1, sizeof(*o));
  if (!o)
    return E_OUTOFMEMORY;
  o->master = dm_clock_new(master_now, NULL);
  if (!o->master) {
    free(o);
    return E_OUTOFMEMORY;
  }
  o->iface.lpVtbl = (void *)&dmusic_vtbl; /* const in some headers only */
  o->iface7.lpVtbl = (void *)&dmusic7_vtbl;
  o->ref = 1;
  hr = dm_QueryInterface(&o->iface, iid, out);
  dm_Release(&o->iface);
  return hr;
}

/* The IUnknown methods of dm_call. */
enum { DM_QI, DM_ADDREF, DM_RELEASE };

/* Calls an IUnknown method (op) of an object. */
static long dm_call(IUnknown FAR *u, int op, REFIID iid, LPVOID FAR *out) {
  dm_segment *s;
  dm_segstate *st;
  dm_collection *c;
  IDirectMusicPerformance8 FAR *p;
  IDirectMusicAudioPath FAR *a;
#define DM_CALL(x)                                                                                 \
  return op == DM_QI       ? (long)(x)->lpVtbl->QueryInterface(x, iid, out)                        \
         : op == DM_ADDREF ? (long)(x)->lpVtbl->AddRef(x)                                          \
                           : (long)(x)->lpVtbl->Release(x)
  if ((s = dm_segment_of(u)) != NULL)
    DM_CALL(&s->iface);
  if ((st = dm_segstate_of(u)) != NULL)
    DM_CALL(&st->iface);
  if ((c = dm_collection_of(u)) != NULL)
    DM_CALL(&c->iface);
  if ((p = dm_perf_iface(u)) != NULL)
    DM_CALL(p);
  if ((a = dm_apath_iface(u)) != NULL)
    DM_CALL(a);
  DM_CALL(u);
#undef DM_CALL
}

HRESULT dm_query(IUnknown FAR *u, REFIID iid, LPVOID FAR *out) {
  if (!u)
    return E_POINTER;
  return (HRESULT)dm_call(u, DM_QI, iid, out);
}

ULONG dm_addref(IUnknown FAR *u) { return (ULONG)dm_call(u, DM_ADDREF, NULL, NULL); }

ULONG dm_release(IUnknown FAR *u) { return (ULONG)dm_call(u, DM_RELEASE, NULL, NULL); }

void *dm_identity(IUnknown FAR *u) {
  void *o;
  if ((o = dm_segment_of(u)) != NULL || (o = dm_segstate_of(u)) != NULL ||
      (o = dm_collection_of(u)) != NULL || (o = dm_perf_iface(u)) != NULL ||
      (o = dm_apath_iface(u)) != NULL)
    return o;
  return u;
}
