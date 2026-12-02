/* lobby.c - the lobby object and the DirectPlay addresses.
 *
 * A DirectPlay address is a list of elements. Each element is a
 * DPADDRESS (the GUID of the data type and the size of the data, in
 * the byte order of the computer) and its data. softgfx writes
 * DPAID_TotalSize first and DPAID_ServiceProvider second.
 *
 * softgfx has no lobby server: the methods for the connection settings
 * and the lobby messages give DPERR_NOTLOBBIED.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dplay_int.h"

/* An interface of a lobby object. */
typedef struct dpl_if {
  IDirectPlayLobby3 iface;
  struct dpl_object *dpl;
  int wide;
} dpl_if;

/* A lobby object. */
typedef struct dpl_object {
  dpl_if ia, iw;
  ULONG ref;
} dpl_object;

/* IUnknown. */
static const GUID dpl_iid_unknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Writes one element at p. Gives the next byte. */
static unsigned char *put_elem(unsigned char *p, const GUID *type, const void *data, DWORD n) {
  DPADDRESS a;
  a.guidDataType = *type;
  a.dwDataSize = n;
  memcpy(p, &a, sizeof(a));
  if (n)
    memcpy(p + sizeof(a), data, (size_t)n);
  return p + sizeof(a) + n;
}

/* Writes a DirectPlay address: DPAID_TotalSize, DPAID_ServiceProvider
 * (when sp is not NULL) and the elements el (without the elements of
 * the type DPAID_TotalSize). */
HRESULT dp_address_make(const GUID *sp, const DPCOMPOUNDADDRESSELEMENT *el, DWORD n, LPVOID out,
                        LPDWORD size) {
  DWORD total = (DWORD)sizeof(DPADDRESS) + 4, i;
  unsigned char *p;
  if (!size)
    return DPERR_INVALIDPARAMS;
  if (sp)
    total += (DWORD)sizeof(DPADDRESS) + (DWORD)sizeof(GUID);
  for (i = 0; i < n; i++) {
    if (el[i].dwDataSize && !el[i].lpData)
      return DPERR_INVALIDPARAMS;
    if (!dp_guid_equal(&el[i].guidDataType, &DPAID_TotalSize))
      total += (DWORD)sizeof(DPADDRESS) + el[i].dwDataSize;
  }
  if (!out || *size < total) {
    *size = total;
    return DPERR_BUFFERTOOSMALL;
  }
  p = put_elem((unsigned char *)out, &DPAID_TotalSize, &total, 4);
  if (sp)
    p = put_elem(p, &DPAID_ServiceProvider, sp, sizeof(GUID));
  for (i = 0; i < n; i++)
    if (!dp_guid_equal(&el[i].guidDataType, &DPAID_TotalSize))
      p = put_elem(p, &el[i].guidDataType, el[i].lpData, el[i].dwDataSize);
  *size = total;
  return DP_OK;
}

/* Calls cb for each element of an address. */
HRESULT dpl_enum_address(LPDPENUMADDRESSCALLBACK cb, LPCVOID addr, DWORD size, LPVOID ctx) {
  const unsigned char *b = (const unsigned char *)addr;
  DWORD pos = 0;
  if (!cb || !addr)
    return DPERR_INVALIDPARAMS;
  while (pos + sizeof(DPADDRESS) <= size) {
    DPADDRESS a;
    memcpy(&a, b + pos, sizeof(a));
    pos += sizeof(a);
    if (a.dwDataSize > size - pos)
      return DPERR_INVALIDPARAMS;
    if (!cb(&a.guidDataType, a.dwDataSize, b + pos, ctx))
      break;
    pos += a.dwDataSize;
  }
  return DP_OK;
}

/* Gives the object of an interface pointer. */
static dpl_object *dpl_of(void *iface) {
  return ((dpl_if *)iface)->dpl;
}

/* QueryInterface. */
static HRESULT STDMETHODCALLTYPE dpl_QueryInterface(IDirectPlayLobby3 *This, REFIID riid,
                                                    LPVOID FAR *out) {
  dpl_object *dpl = dpl_of(This);
  if (!out)
    return DPERR_INVALIDPARAMS;
  *out = NULL;
  if (dp_guid_equal(riid, &dpl_iid_unknown))
    *out = This;
  else if (dp_guid_equal(riid, &IID_IDirectPlayLobbyA) ||
           dp_guid_equal(riid, &IID_IDirectPlayLobby2A) ||
           dp_guid_equal(riid, &IID_IDirectPlayLobby3A))
    *out = &dpl->ia;
  else if (dp_guid_equal(riid, &IID_IDirectPlayLobby) ||
           dp_guid_equal(riid, &IID_IDirectPlayLobby2) ||
           dp_guid_equal(riid, &IID_IDirectPlayLobby3))
    *out = &dpl->iw;
  else
    return E_NOINTERFACE;
  dpl->ref++;
  return DP_OK;
}

/* AddRef. */
static ULONG STDMETHODCALLTYPE dpl_AddRef(IDirectPlayLobby3 *This) {
  return ++dpl_of(This)->ref;
}

/* Release. */
static ULONG STDMETHODCALLTYPE dpl_Release(IDirectPlayLobby3 *This) {
  dpl_object *dpl = dpl_of(This);
  ULONG r = --dpl->ref;
  if (!r)
    free(dpl);
  return r;
}

/* Connect: the program was not started by a lobby. */
static HRESULT STDMETHODCALLTYPE dpl_Connect(IDirectPlayLobby3 *This, DWORD flags,
                                             LPDIRECTPLAY2 FAR *out, IUnknown FAR *outer) {
  (void)This, (void)flags;
  if (out)
    *out = NULL;
  return outer ? CLASS_E_NOAGGREGATION : DPERR_NOTLOBBIED;
}

/* CreateAddress: an address with the service provider and one element. */
static HRESULT STDMETHODCALLTYPE dpl_CreateAddress(IDirectPlayLobby3 *This, REFGUID sp,
                                                   REFGUID type, LPCVOID data, DWORD n, LPVOID addr,
                                                   LPDWORD size) {
  DPCOMPOUNDADDRESSELEMENT el;
  (void)This;
  if (!sp || !type)
    return DPERR_INVALIDPARAMS;
  el.guidDataType = *type;
  el.dwDataSize = n;
  el.lpData = (LPVOID)data;
  return dp_address_make(sp, &el, 1, addr, size);
}

/* EnumAddress. */
static HRESULT STDMETHODCALLTYPE dpl_EnumAddress(IDirectPlayLobby3 *This,
                                                 LPDPENUMADDRESSCALLBACK cb, LPCVOID addr,
                                                 DWORD size, LPVOID ctx) {
  (void)This;
  return dpl_enum_address(cb, addr, size, ctx);
}

/* EnumAddressTypes: the elements that a service provider reads. */
static HRESULT STDMETHODCALLTYPE dpl_EnumAddressTypes(IDirectPlayLobby3 *This,
                                                      LPDPLENUMADDRESSTYPESCALLBACK cb, REFGUID sp,
                                                      LPVOID ctx, DWORD flags) {
  const dp_sp_ops *ops;
  (void)This;
  if (!cb || !sp)
    return DPERR_INVALIDPARAMS;
  if (flags)
    return DPERR_INVALIDFLAGS;
  ops = dp_sp_find(sp);
  if (!ops)
    return DPERR_UNAVAILABLE;
  if (dp_guid_equal(sp, &DPSPGUID_TCPIP)) {
    if (cb(&DPAID_INet, ctx, 0))
      cb(&DPAID_INetPort, ctx, 0);
  }
  return DP_OK;
}

/* EnumLocalApplications: softgfx has no registered applications. */
static HRESULT STDMETHODCALLTYPE dpl_EnumLocalApplications(IDirectPlayLobby3 *This,
                                                           LPDPLENUMLOCALAPPLICATIONSCALLBACK cb,
                                                           LPVOID ctx, DWORD flags) {
  (void)This, (void)ctx;
  if (!cb)
    return DPERR_INVALIDPARAMS;
  return flags ? DPERR_INVALIDFLAGS : DP_OK;
}

/* GetConnectionSettings: the program was not started by a lobby. */
static HRESULT STDMETHODCALLTYPE dpl_GetConnectionSettings(IDirectPlayLobby3 *This, DWORD app,
                                                           LPVOID data, LPDWORD size) {
  (void)This, (void)app, (void)data;
  return size ? DPERR_NOTLOBBIED : DPERR_INVALIDPARAMS;
}

/* ReceiveLobbyMessage. */
static HRESULT STDMETHODCALLTYPE dpl_ReceiveLobbyMessage(IDirectPlayLobby3 *This, DWORD flags,
                                                         DWORD app, LPDWORD msgflags, LPVOID data,
                                                         LPDWORD size) {
  (void)This, (void)flags, (void)app, (void)msgflags, (void)data, (void)size;
  return DPERR_NOTLOBBIED;
}

/* RunApplication: softgfx has no registered applications. */
static HRESULT STDMETHODCALLTYPE dpl_RunApplication(IDirectPlayLobby3 *This, DWORD flags,
                                                    LPDWORD app, LPDPLCONNECTION conn,
                                                    HANDLE event) {
  (void)This, (void)flags, (void)app, (void)conn, (void)event;
  return DPERR_UNKNOWNAPPLICATION;
}

/* SendLobbyMessage. */
static HRESULT STDMETHODCALLTYPE dpl_SendLobbyMessage(IDirectPlayLobby3 *This, DWORD flags,
                                                      DWORD app, LPVOID data, DWORD size) {
  (void)This, (void)flags, (void)app, (void)data, (void)size;
  return DPERR_NOTLOBBIED;
}

/* SetConnectionSettings. */
static HRESULT STDMETHODCALLTYPE dpl_SetConnectionSettings(IDirectPlayLobby3 *This, DWORD flags,
                                                           DWORD app, LPDPLCONNECTION conn) {
  (void)This, (void)flags, (void)app, (void)conn;
  return DPERR_NOTLOBBIED;
}

/* SetLobbyMessageEvent. */
static HRESULT STDMETHODCALLTYPE dpl_SetLobbyMessageEvent(IDirectPlayLobby3 *This, DWORD flags,
                                                          DWORD app, HANDLE event) {
  (void)This, (void)flags, (void)app, (void)event;
  return DPERR_NOTLOBBIED;
}

/* CreateCompoundAddress: an address with the elements of the caller. */
static HRESULT STDMETHODCALLTYPE dpl_CreateCompoundAddress(IDirectPlayLobby3 *This,
                                                           LPCDPCOMPOUNDADDRESSELEMENT el, DWORD n,
                                                           LPVOID addr, LPDWORD size) {
  (void)This;
  if (!el || !n)
    return DPERR_INVALIDPARAMS;
  return dp_address_make(NULL, el, n, addr, size);
}

/* ConnectEx: the program was not started by a lobby. */
static HRESULT STDMETHODCALLTYPE dpl_ConnectEx(IDirectPlayLobby3 *This, DWORD flags, REFIID riid,
                                               LPVOID FAR *out, IUnknown FAR *outer) {
  (void)This, (void)flags, (void)riid;
  if (out)
    *out = NULL;
  return outer ? CLASS_E_NOAGGREGATION : DPERR_NOTLOBBIED;
}

/* RegisterApplication: softgfx keeps no registry of applications. */
static HRESULT STDMETHODCALLTYPE dpl_RegisterApplication(IDirectPlayLobby3 *This, DWORD flags,
                                                         LPVOID desc) {
  (void)This;
  if (!desc)
    return DPERR_INVALIDPARAMS;
  return flags ? DPERR_INVALIDFLAGS : DP_OK;
}

/* UnregisterApplication. */
static HRESULT STDMETHODCALLTYPE dpl_UnregisterApplication(IDirectPlayLobby3 *This, DWORD flags,
                                                           REFGUID app) {
  (void)This, (void)app;
  return flags ? DPERR_INVALIDFLAGS : DP_OK;
}

/* WaitForConnectionSettings. */
static HRESULT STDMETHODCALLTYPE dpl_WaitForConnectionSettings(IDirectPlayLobby3 *This,
                                                               DWORD flags) {
  (void)This, (void)flags;
  return DPERR_NOTLOBBIED;
}

static const IDirectPlayLobby3Vtbl dpl_vtbl = {
    dpl_QueryInterface,
    dpl_AddRef,
    dpl_Release,
    dpl_Connect,
    dpl_CreateAddress,
    dpl_EnumAddress,
    dpl_EnumAddressTypes,
    dpl_EnumLocalApplications,
    dpl_GetConnectionSettings,
    dpl_ReceiveLobbyMessage,
    dpl_RunApplication,
    dpl_SendLobbyMessage,
    dpl_SetConnectionSettings,
    dpl_SetLobbyMessageEvent,
    dpl_CreateCompoundAddress,
    dpl_ConnectEx,
    dpl_RegisterApplication,
    dpl_UnregisterApplication,
    dpl_WaitForConnectionSettings,
};

/* Makes a lobby object. Gives its ANSI or its Unicode interface. */
static HRESULT dpl_create(LPGUID dsp, void **out, IUnknown FAR *outer, LPVOID data, DWORD size,
                          int wide) {
  dpl_object *dpl;
  if (!out)
    return DPERR_INVALIDPARAMS;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (dsp || data || size)
    return DPERR_INVALIDPARAMS;
  dpl = (dpl_object *)calloc(1, sizeof(*dpl));
  if (!dpl)
    return DPERR_OUTOFMEMORY;
  dpl->ia.iface.lpVtbl = (void *)&dpl_vtbl; /* const in some headers only */
  dpl->ia.dpl = dpl;
  dpl->iw.iface.lpVtbl = (void *)&dpl_vtbl; /* const in some headers only */
  dpl->iw.dpl = dpl;
  dpl->iw.wide = 1;
  dpl->ref = 1;
  *out = wide ? &dpl->iw : &dpl->ia;
  return DP_OK;
}

/* Makes a lobby object with the ANSI interface. */
HRESULT WINAPI DirectPlayLobbyCreateA(LPGUID dsp, LPDIRECTPLAYLOBBYA FAR *out, IUnknown FAR *outer,
                                      LPVOID data, DWORD size) {
  return dpl_create(dsp, (void **)out, outer, data, size, 0);
}

/* Makes a lobby object with the Unicode interface. */
HRESULT WINAPI DirectPlayLobbyCreateW(LPGUID dsp, LPDIRECTPLAYLOBBY FAR *out, IUnknown FAR *outer,
                                      LPVOID data, DWORD size) {
  return dpl_create(dsp, (void **)out, outer, data, size, 1);
}
