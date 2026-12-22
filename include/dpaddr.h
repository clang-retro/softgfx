/* dpaddr.h - the addresses of DirectPlay 8, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectPlay 8 API reference.
 * It has IDirectPlay8Address and IDirectPlay8AddressIP. An address is
 * a service provider, a device, a list of components (a name, a type
 * and a value) and user data. Its URL form is
 *   x-directplay:/provider=%7BEBFE7BA0-628D-11D2-AE0F-006097B01411%7D;hostname=host;port=2302
 *
 * Make an address with DirectPlay8AddressCreate.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DPLAY8ADDR_H__
#define __DPLAY8ADDR_H__

#include "dplay.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The class and the interfaces. */
DEFINE_GUID(CLSID_DirectPlay8Address, 0x934A9523, 0xA3CA, 0x4BC5, 0xAD, 0xA0, 0xD6, 0xD9, 0x5D,
            0x97, 0x94, 0x21);
DEFINE_GUID(IID_IDirectPlay8Address, 0x83783300, 0x4063, 0x4C8A, 0x9D, 0xB3, 0x82, 0x83, 0x0A,
            0x7F, 0xEB, 0x31);
DEFINE_GUID(IID_IDirectPlay8AddressIP, 0xE5A0E990, 0x2BAD, 0x430B, 0x87, 0xDA, 0xA1, 0x42, 0xCF,
            0x75, 0xDE, 0x58);

/* The service providers of DirectPlay 8. softgfx has the TCP/IP
 * provider and a loopback provider (CLSID_DP8SP_SGFXLOOPBACK). */
DEFINE_GUID(CLSID_DP8SP_TCPIP, 0xEBFE7BA0, 0x628D, 0x11D2, 0xAE, 0x0F, 0x00, 0x60, 0x97, 0xB0, 0x14,
            0x11);
DEFINE_GUID(CLSID_DP8SP_IPX, 0x53934290, 0x628D, 0x11D2, 0xAE, 0x0F, 0x00, 0x60, 0x97, 0xB0, 0x14,
            0x11);
DEFINE_GUID(CLSID_DP8SP_MODEM, 0x6D4A3650, 0x628D, 0x11D2, 0xAE, 0x0F, 0x00, 0x60, 0x97, 0xB0, 0x14,
            0x11);
DEFINE_GUID(CLSID_DP8SP_SERIAL, 0x743B5D60, 0x628D, 0x11D2, 0xAE, 0x0F, 0x00, 0x60, 0x97, 0xB0,
            0x14, 0x11);
/* The loopback provider of softgfx: all the DirectPlay 8 objects of
 * one process. It is the same provider as DPSPGUID_SGFXLOOPBACK. */
#define CLSID_DP8SP_SGFXLOOPBACK DPSPGUID_SGFXLOOPBACK

typedef struct IDirectPlay8Address FAR *LPDIRECTPLAY8ADDRESS;
typedef struct IDirectPlay8Address FAR *PDIRECTPLAY8ADDRESS;
typedef struct IDirectPlay8AddressIP FAR *LPDIRECTPLAY8ADDRESSIP;
typedef struct IDirectPlay8AddressIP FAR *PDIRECTPLAY8ADDRESSIP;

/* A WCHAR string constant. WCHAR has 16 bits. Where the wide strings
 * of the compiler have 32 bits, the constants are u"" strings. Compile
 * with C11 or C++11 (or GCC), or define SGFX_SHORT_WCHAR and use
 * -fshort-wchar. */
#ifndef SGFX_WTEXT
#if defined(_WIN32) || (defined(__WCHAR_MAX__) && __WCHAR_MAX__ <= 0xFFFF) ||                     \
    defined(SGFX_SHORT_WCHAR)
#define SGFX_WTEXT(s) L##s
#elif (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L) ||                               \
    (defined(__cplusplus) && __cplusplus >= 201103L) || (defined(__GNUC__) && !defined(__clang__))
#define SGFX_WTEXT(s) ((const WCHAR *)(const void *)u##s)
#else
#define SGFX_WTEXT(s) L##s
#endif
#endif

/* The types of the component values. */
#define DPNA_DATATYPE_STRING 0x00000001      /* WCHAR string with its 0 */
#define DPNA_DATATYPE_DWORD 0x00000002
#define DPNA_DATATYPE_GUID 0x00000003
#define DPNA_DATATYPE_BINARY 0x00000004
#define DPNA_DATATYPE_STRING_ANSI 0x00000005 /* char string with its 0 */

/* The parts of a URL. */
#define DPNA_HEADER SGFX_WTEXT("x-directplay:/")
#define DPNA_HEADER_A "x-directplay:/"
#define DPNA_SEPARATOR_KEYVALUE ((WCHAR)'=')
#define DPNA_SEPARATOR_KEYVALUE_A '='
#define DPNA_SEPARATOR_USERDATA ((WCHAR)'#')
#define DPNA_SEPARATOR_USERDATA_A '#'
#define DPNA_SEPARATOR_COMPONENT ((WCHAR)';')
#define DPNA_SEPARATOR_COMPONENT_A ';'
#define DPNA_ESCAPECHAR ((WCHAR)'%')
#define DPNA_ESCAPECHAR_A '%'

/* The names of the components. */
#define DPNA_KEY_APPLICATION_INSTANCE SGFX_WTEXT("applicationinstance")
#define DPNA_KEY_APPLICATION_INSTANCE_A "applicationinstance"
#define DPNA_KEY_BAUD SGFX_WTEXT("baud")
#define DPNA_KEY_BAUD_A "baud"
#define DPNA_KEY_DEVICE SGFX_WTEXT("device")
#define DPNA_KEY_DEVICE_A "device"
#define DPNA_KEY_FLOWCONTROL SGFX_WTEXT("flowcontrol")
#define DPNA_KEY_FLOWCONTROL_A "flowcontrol"
#define DPNA_KEY_HOSTNAME SGFX_WTEXT("hostname")
#define DPNA_KEY_HOSTNAME_A "hostname"
#define DPNA_KEY_PARITY SGFX_WTEXT("parity")
#define DPNA_KEY_PARITY_A "parity"
#define DPNA_KEY_PHONENUMBER SGFX_WTEXT("phonenumber")
#define DPNA_KEY_PHONENUMBER_A "phonenumber"
#define DPNA_KEY_PORT SGFX_WTEXT("port")
#define DPNA_KEY_PORT_A "port"
#define DPNA_KEY_PROGRAM SGFX_WTEXT("program")
#define DPNA_KEY_PROGRAM_A "program"
#define DPNA_KEY_PROVIDER SGFX_WTEXT("provider")
#define DPNA_KEY_PROVIDER_A "provider"
#define DPNA_KEY_STOPBITS SGFX_WTEXT("stopbits")
#define DPNA_KEY_STOPBITS_A "stopbits"
#define DPNA_KEY_TRAVERSALMODE SGFX_WTEXT("traversalmode")
#define DPNA_KEY_TRAVERSALMODE_A "traversalmode"

/* The values of the provider component. */
#define DPNA_VALUE_TCPIPPROVIDER SGFX_WTEXT("IP")
#define DPNA_VALUE_TCPIPPROVIDER_A "IP"
#define DPNA_VALUE_IPXPROVIDER SGFX_WTEXT("IPX")
#define DPNA_VALUE_IPXPROVIDER_A "IPX"
#define DPNA_VALUE_MODEMPROVIDER SGFX_WTEXT("MODEM")
#define DPNA_VALUE_MODEMPROVIDER_A "MODEM"
#define DPNA_VALUE_SERIALPROVIDER SGFX_WTEXT("SERIAL")
#define DPNA_VALUE_SERIALPROVIDER_A "SERIAL"

/* The values of the traversal mode component (DirectX 9). */
#define DPNA_TRAVERSALMODE_NONE 0
#define DPNA_TRAVERSALMODE_PORTREQUIRED 1
#define DPNA_TRAVERSALMODE_PORTRECOMMENDED 2

/* The default port of DirectPlay 8 sessions. */
#define DPNA_DPNSVR_PORT 6073

/* The errors of the address methods (the DPNERR_ values of dplay8.h). */
#ifndef MAKE_DPNHRESULT
#define _DPN_FACILITY_CODE 0x015
#define _DPNHRESULT_BASE 0x8000
#define MAKE_DPNHRESULT(code) MAKE_HRESULT(1, _DPN_FACILITY_CODE, (code + _DPNHRESULT_BASE))
#endif

#undef INTERFACE
#define INTERFACE IDirectPlay8Address
DECLARE_INTERFACE_(IDirectPlay8Address, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(BuildFromURLW)(THIS_ WCHAR FAR * url) PURE;
  STDMETHOD(BuildFromURLA)(THIS_ CHAR FAR * url) PURE;
  STDMETHOD(Duplicate)(THIS_ PDIRECTPLAY8ADDRESS FAR * out) PURE;
  STDMETHOD(SetEqual)(THIS_ PDIRECTPLAY8ADDRESS other) PURE;
  STDMETHOD(IsEqual)(THIS_ PDIRECTPLAY8ADDRESS other) PURE;
  STDMETHOD(Clear)(THIS) PURE;
  STDMETHOD(GetURLW)(THIS_ WCHAR FAR * url, LPDWORD chars) PURE;
  STDMETHOD(GetURLA)(THIS_ CHAR FAR * url, LPDWORD chars) PURE;
  STDMETHOD(GetSP)(THIS_ GUID FAR * sp) PURE;
  STDMETHOD(GetUserData)(THIS_ LPVOID data, LPDWORD size) PURE;
  STDMETHOD(SetSP)(THIS_ const GUID FAR *sp) PURE;
  STDMETHOD(SetUserData)(THIS_ const void FAR *data, DWORD size) PURE;
  STDMETHOD(GetNumComponents)(THIS_ LPDWORD count) PURE;
  STDMETHOD(GetComponentByName)(THIS_ const WCHAR FAR *name, LPVOID value, LPDWORD size,
                                LPDWORD type) PURE;
  STDMETHOD(GetComponentByIndex)(THIS_ DWORD index, WCHAR FAR * name, LPDWORD name_chars,
                                 LPVOID value, LPDWORD size, LPDWORD type) PURE;
  STDMETHOD(AddComponent)(THIS_ const WCHAR FAR *name, const void FAR *value, DWORD size,
                          DWORD type) PURE;
  STDMETHOD(GetDevice)(THIS_ GUID FAR * device) PURE;
  STDMETHOD(SetDevice)(THIS_ const GUID FAR *device) PURE;
  STDMETHOD(BuildFromDirectPlay4Address)(THIS_ LPVOID address, DWORD size) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectPlay8AddressIP
DECLARE_INTERFACE_(IDirectPlay8AddressIP, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  /* The address is a struct sockaddr_in (16 bytes). */
  STDMETHOD(BuildFromSockAddr)(THIS_ const void FAR *sockaddr) PURE;
  STDMETHOD(BuildAddress)(THIS_ const WCHAR FAR *host, USHORT port) PURE;
  STDMETHOD(BuildLocalAddress)(THIS_ const GUID FAR *device, USHORT port) PURE;
  STDMETHOD(GetSockAddress)(THIS_ void FAR *sockaddr, LPDWORD size) PURE;
  STDMETHOD(GetLocalAddress)(THIS_ GUID FAR * device, USHORT FAR * port) PURE;
  STDMETHOD(GetAddress)(THIS_ WCHAR FAR * host, LPDWORD chars, USHORT FAR * port) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectPlay8Address_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8Address_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8Address_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8Address_BuildFromURLW(p, a) (p)->lpVtbl->BuildFromURLW(p, a)
#define IDirectPlay8Address_BuildFromURLA(p, a) (p)->lpVtbl->BuildFromURLA(p, a)
#define IDirectPlay8Address_Duplicate(p, a) (p)->lpVtbl->Duplicate(p, a)
#define IDirectPlay8Address_SetEqual(p, a) (p)->lpVtbl->SetEqual(p, a)
#define IDirectPlay8Address_IsEqual(p, a) (p)->lpVtbl->IsEqual(p, a)
#define IDirectPlay8Address_Clear(p) (p)->lpVtbl->Clear(p)
#define IDirectPlay8Address_GetURLW(p, a, b) (p)->lpVtbl->GetURLW(p, a, b)
#define IDirectPlay8Address_GetURLA(p, a, b) (p)->lpVtbl->GetURLA(p, a, b)
#define IDirectPlay8Address_GetSP(p, a) (p)->lpVtbl->GetSP(p, a)
#define IDirectPlay8Address_GetUserData(p, a, b) (p)->lpVtbl->GetUserData(p, a, b)
#define IDirectPlay8Address_SetSP(p, a) (p)->lpVtbl->SetSP(p, a)
#define IDirectPlay8Address_SetUserData(p, a, b) (p)->lpVtbl->SetUserData(p, a, b)
#define IDirectPlay8Address_GetNumComponents(p, a) (p)->lpVtbl->GetNumComponents(p, a)
#define IDirectPlay8Address_GetComponentByName(p, a, b, c, d)                                      \
  (p)->lpVtbl->GetComponentByName(p, a, b, c, d)
#define IDirectPlay8Address_GetComponentByIndex(p, a, b, c, d, e, f)                               \
  (p)->lpVtbl->GetComponentByIndex(p, a, b, c, d, e, f)
#define IDirectPlay8Address_AddComponent(p, a, b, c, d) (p)->lpVtbl->AddComponent(p, a, b, c, d)
#define IDirectPlay8Address_GetDevice(p, a) (p)->lpVtbl->GetDevice(p, a)
#define IDirectPlay8Address_SetDevice(p, a) (p)->lpVtbl->SetDevice(p, a)
#define IDirectPlay8Address_BuildFromDirectPlay4Address(p, a, b)                                   \
  (p)->lpVtbl->BuildFromDirectPlay4Address(p, a, b)
#define IDirectPlay8AddressIP_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8AddressIP_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8AddressIP_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8AddressIP_BuildFromSockAddr(p, a) (p)->lpVtbl->BuildFromSockAddr(p, a)
#define IDirectPlay8AddressIP_BuildAddress(p, a, b) (p)->lpVtbl->BuildAddress(p, a, b)
#define IDirectPlay8AddressIP_BuildLocalAddress(p, a, b) (p)->lpVtbl->BuildLocalAddress(p, a, b)
#define IDirectPlay8AddressIP_GetSockAddress(p, a, b) (p)->lpVtbl->GetSockAddress(p, a, b)
#define IDirectPlay8AddressIP_GetLocalAddress(p, a, b) (p)->lpVtbl->GetLocalAddress(p, a, b)
#define IDirectPlay8AddressIP_GetAddress(p, a, b, c) (p)->lpVtbl->GetAddress(p, a, b, c)
#endif

/* Makes an address object. riid is IID_IDirectPlay8Address or
 * IID_IDirectPlay8AddressIP. softgfx has no CoCreateInstance for it:
 * use this function. */
HRESULT WINAPI DirectPlay8AddressCreate(const GUID FAR *riid, LPVOID FAR *out, LPUNKNOWN outer);

#ifdef __cplusplus
}
#endif

#endif /* __DPLAY8ADDR_H__ */
