/* dplobby.h - the DirectPlay lobby of DirectX 3 to 7, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published DirectPlay API reference. It
 * has the interfaces IDirectPlayLobby, IDirectPlayLobby2 and
 * IDirectPlayLobby3 (each in the ANSI (A) and the Unicode version), the
 * address types and the structures of the lobby.
 *
 * softgfx has no lobby server. The functions for DirectPlay addresses
 * (CreateAddress, CreateCompoundAddress, EnumAddress and
 * EnumAddressTypes) operate. A program that asks for its connection
 * settings gets DPERR_NOTLOBBIED. See docs/directplay.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DPLOBBY_INCLUDED__
#define __DPLOBBY_INCLUDED__

#include "dplay.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The class ID and the interface IDs. */
DEFINE_GUID(CLSID_DirectPlayLobby, 0x2FE8F810, 0xB2A5, 0x11D0, 0xA7, 0x87, 0x00, 0x00, 0xF8, 0x03,
            0xAB, 0xFC);
DEFINE_GUID(IID_IDirectPlayLobby, 0xAF465C71, 0x9588, 0x11CF, 0xA0, 0x20, 0x00, 0xAA, 0x00, 0x61,
            0x57, 0xAC);
DEFINE_GUID(IID_IDirectPlayLobbyA, 0x26C66A70, 0xB367, 0x11CF, 0xA0, 0x24, 0x00, 0xAA, 0x00, 0x61,
            0x57, 0xAC);
DEFINE_GUID(IID_IDirectPlayLobby2, 0x0194C220, 0xA303, 0x11D0, 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05,
            0x42, 0x5E);
DEFINE_GUID(IID_IDirectPlayLobby2A, 0x1BB4AF80, 0xA303, 0x11D0, 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05,
            0x42, 0x5E);
DEFINE_GUID(IID_IDirectPlayLobby3, 0x2DB72490, 0x652C, 0x11D1, 0xA7, 0xA8, 0x00, 0x00, 0xF8, 0x03,
            0xAB, 0xFC);
DEFINE_GUID(IID_IDirectPlayLobby3A, 0x2DB72491, 0x652C, 0x11D1, 0xA7, 0xA8, 0x00, 0x00, 0xF8, 0x03,
            0xAB, 0xFC);

/* The types of the elements of a DirectPlay address. */
/* A DWORD: the size of the full address. */
DEFINE_GUID(DPAID_TotalSize, 0x1318F560, 0x912C, 0x11D0, 0x9D, 0xAA, 0x00, 0xA0, 0xC9, 0x0A, 0x43,
            0xCB);
/* A GUID: the service provider. */
DEFINE_GUID(DPAID_ServiceProvider, 0x07D916C0, 0xE0AF, 0x11CF, 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05,
            0x42, 0x5E);
/* A GUID: the lobby provider. */
DEFINE_GUID(DPAID_LobbyProvider, 0x59B95640, 0x9667, 0x11D0, 0xA7, 0x7D, 0x00, 0x00, 0xF8, 0x03,
            0xAB, 0xFC);
/* A string: a telephone number. */
DEFINE_GUID(DPAID_Phone, 0x78EC89A0, 0xE0AF, 0x11CF, 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);
DEFINE_GUID(DPAID_PhoneW, 0xBA5A7A70, 0x9DBF, 0x11D0, 0x9C, 0xC1, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);
/* A string: the name of a modem. */
DEFINE_GUID(DPAID_Modem, 0xF6DCC200, 0xA2FE, 0x11D0, 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);
DEFINE_GUID(DPAID_ModemW, 0x01FD92E0, 0xA2FF, 0x11D0, 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);
/* A string: the name or the dotted address of a computer. */
DEFINE_GUID(DPAID_INet, 0xC4A54DA0, 0xE0AF, 0x11CF, 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E);
DEFINE_GUID(DPAID_INetW, 0xE63232A0, 0x9DBF, 0x11D0, 0x9C, 0xC1, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);
/* A WORD: the port of the session. */
DEFINE_GUID(DPAID_INetPort, 0xE4524541, 0x8EA5, 0x11D1, 0x8A, 0x96, 0x00, 0x60, 0x97, 0xB0, 0x14,
            0x11);
/* A DPCOMPORTADDRESS: the settings of a serial port. */
DEFINE_GUID(DPAID_ComPort, 0xF2F0CE00, 0xE0AF, 0x11CF, 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);

/* IDirectPlayLobby, IDirectPlayLobby2 and IDirectPlayLobby3 (A and
 * Unicode) are one C type: the methods of each interface are the first
 * methods of the next. Use only the methods of the interface that you
 * have. */
typedef struct IDirectPlayLobby3 IDirectPlayLobby, IDirectPlayLobbyA, IDirectPlayLobby2,
    IDirectPlayLobby2A, IDirectPlayLobby3A;
typedef struct IDirectPlayLobby3 FAR *LPDIRECTPLAYLOBBY;
typedef struct IDirectPlayLobby3 FAR *LPDIRECTPLAYLOBBYA;
typedef struct IDirectPlayLobby3 FAR *LPDIRECTPLAYLOBBY2;
typedef struct IDirectPlayLobby3 FAR *LPDIRECTPLAYLOBBY2A;
typedef struct IDirectPlayLobby3 FAR *LPDIRECTPLAYLOBBY3;
typedef struct IDirectPlayLobby3 FAR *LPDIRECTPLAYLOBBY3A;

/* An element for CreateCompoundAddress. */
typedef struct {
  GUID guidDataType;
  DWORD dwDataSize;
  LPVOID lpData;
} DPCOMPOUNDADDRESSELEMENT, FAR *LPDPCOMPOUNDADDRESSELEMENT;
typedef const DPCOMPOUNDADDRESSELEMENT FAR *LPCDPCOMPOUNDADDRESSELEMENT;

/* The settings of a serial port (DPAID_ComPort). */
typedef struct {
  DWORD dwComPort;
  DWORD dwBaudRate;
  DWORD dwStopBits;
  DWORD dwParity;
  DWORD dwFlowControl;
} DPCOMPORTADDRESS, FAR *LPDPCOMPORTADDRESS;

/* An application of EnumLocalApplications. */
typedef struct {
  DWORD dwSize;
  GUID guidApplication;
  union {
    LPSTR lpszAppNameA;
    LPWSTR lpszAppName;
  } SGFX_U1;
} DPLAPPINFO, FAR *LPDPLAPPINFO;
typedef const DPLAPPINFO FAR *LPCDPLAPPINFO;

/* An application for RegisterApplication. */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  union {
    LPSTR lpszApplicationNameA;
    LPWSTR lpszApplicationName;
  } SGFX_U1;
  GUID guidApplication;
  union {
    LPSTR lpszFilenameA;
    LPWSTR lpszFilename;
  } SGFX_U2;
  union {
    LPSTR lpszCommandLineA;
    LPWSTR lpszCommandLine;
  } SGFX_U3;
  union {
    LPSTR lpszPathA;
    LPWSTR lpszPath;
  } SGFX_U4;
  union {
    LPSTR lpszCurrentDirectoryA;
    LPWSTR lpszCurrentDirectory;
  } SGFX_U5;
  LPSTR lpszDescriptionA;
  LPWSTR lpszDescriptionW;
} DPAPPLICATIONDESC, FAR *LPDPAPPLICATIONDESC;

/* DPLCONNECTION.dwFlags. */
#define DPLCONNECTION_CREATESESSION DPOPEN_CREATE
#define DPLCONNECTION_JOINSESSION DPOPEN_JOIN

/* The messages of a lobby. */
#define DPLMSG_SYSTEM 0x00000001
#define DPLMSG_STANDARD 0x00000002
#define DPLSYS_CONNECTIONSETTINGSREAD 0x00000001
#define DPLSYS_DPLAYCONNECTFAILED 0x00000002
#define DPLSYS_DPLAYCONNECTSUCCEEDED 0x00000003
#define DPLSYS_APPTERMINATED 0x00000004
#define DPLSYS_SETPROPERTY 0x00000005
#define DPLSYS_SETPROPERTYRESPONSE 0x00000006
#define DPLSYS_GETPROPERTY 0x00000007
#define DPLSYS_GETPROPERTYRESPONSE 0x00000008
#define DPLSYS_NEWSESSIONHOST 0x00000009
#define DPLSYS_NEWCONNECTIONSETTINGS 0x0000000A

/* WaitForConnectionSettings. */
#define DPLWAIT_CANCEL 0x00000001

/* The callbacks. */
/* EnumAddress: one call for each element of an address. */
typedef BOOL(FAR PASCAL *LPDPENUMADDRESSCALLBACK)(REFGUID guidDataType, DWORD dwDataSize,
                                                  LPCVOID lpData, LPVOID lpContext);
/* EnumAddressTypes: one call for each address type of a provider. */
typedef BOOL(FAR PASCAL *LPDPLENUMADDRESSTYPESCALLBACK)(REFGUID guidDataType, LPVOID lpContext,
                                                        DWORD dwFlags);
/* EnumLocalApplications: one call for each registered application. */
typedef BOOL(FAR PASCAL *LPDPLENUMLOCALAPPLICATIONSCALLBACK)(LPCDPLAPPINFO lpAppInfo,
                                                             LPVOID lpContext, DWORD dwFlags);

/* The interface. */
#define SGFX_DPL1_METHODS                                                                          \
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;                          \
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;                                                            \
  STDMETHOD_(ULONG, Release)(THIS) PURE;                                                           \
  STDMETHOD(Connect)(THIS_ DWORD dwFlags, LPDIRECTPLAY2 FAR * lplpDP, IUnknown FAR * pUnk) PURE;   \
  STDMETHOD(CreateAddress)                                                                         \
  (THIS_ REFGUID guidSP, REFGUID guidDataType, LPCVOID lpData, DWORD dwDataSize, LPVOID lpAddress, \
   LPDWORD lpdwAddressSize) PURE;                                                                  \
  STDMETHOD(EnumAddress)                                                                           \
  (THIS_ LPDPENUMADDRESSCALLBACK lpEnumAddressCallback, LPCVOID lpAddress, DWORD dwAddressSize,    \
   LPVOID lpContext) PURE;                                                                         \
  STDMETHOD(EnumAddressTypes)                                                                      \
  (THIS_ LPDPLENUMADDRESSTYPESCALLBACK lpEnumAddressTypeCallback, REFGUID guidSP,                  \
   LPVOID lpContext, DWORD dwFlags) PURE;                                                          \
  STDMETHOD(EnumLocalApplications)                                                                 \
  (THIS_ LPDPLENUMLOCALAPPLICATIONSCALLBACK lpEnumLocalAppCallback, LPVOID lpContext,              \
   DWORD dwFlags) PURE;                                                                            \
  STDMETHOD(GetConnectionSettings)(THIS_ DWORD dwAppID, LPVOID lpData, LPDWORD lpdwDataSize) PURE; \
  STDMETHOD(ReceiveLobbyMessage)                                                                   \
  (THIS_ DWORD dwFlags, DWORD dwAppID, LPDWORD lpdwMessageFlags, LPVOID lpData,                    \
   LPDWORD lpdwDataSize) PURE;                                                                     \
  STDMETHOD(RunApplication)                                                                        \
  (THIS_ DWORD dwFlags, LPDWORD lpdwAppID, LPDPLCONNECTION lpConn, HANDLE hReceiveEvent) PURE;     \
  STDMETHOD(SendLobbyMessage)                                                                      \
  (THIS_ DWORD dwFlags, DWORD dwAppID, LPVOID lpData, DWORD dwDataSize) PURE;                      \
  STDMETHOD(SetConnectionSettings)                                                                 \
  (THIS_ DWORD dwFlags, DWORD dwAppID, LPDPLCONNECTION lpConn) PURE;                               \
  STDMETHOD(SetLobbyMessageEvent)(THIS_ DWORD dwFlags, DWORD dwAppID, HANDLE hReceiveEvent) PURE;
#define SGFX_DPL2_METHODS                                                                          \
  STDMETHOD(CreateCompoundAddress)                                                                 \
  (THIS_ LPCDPCOMPOUNDADDRESSELEMENT lpElements, DWORD dwElementCount, LPVOID lpAddress,           \
   LPDWORD lpdwAddressSize) PURE;
#define SGFX_DPL3_METHODS                                                                          \
  STDMETHOD(ConnectEx)                                                                             \
  (THIS_ DWORD dwFlags, REFIID riid, LPVOID FAR * lplpDP, IUnknown FAR * pUnk) PURE;               \
  STDMETHOD(RegisterApplication)(THIS_ DWORD dwFlags, LPVOID lpAppDesc) PURE;                      \
  STDMETHOD(UnregisterApplication)(THIS_ DWORD dwFlags, REFGUID guidApplication) PURE;             \
  STDMETHOD(WaitForConnectionSettings)(THIS_ DWORD dwFlags) PURE;

#undef INTERFACE
#define INTERFACE IDirectPlayLobby3
DECLARE_INTERFACE_(IDirectPlayLobby3,
                   IUnknown){SGFX_DPL1_METHODS SGFX_DPL2_METHODS SGFX_DPL3_METHODS};
#undef INTERFACE
typedef struct IDirectPlayLobby3Vtbl IDirectPlayLobbyVtbl, IDirectPlayLobby2Vtbl;

/* The macros of the methods. */
#define IDirectPlayLobby_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlayLobby_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlayLobby_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlayLobby_Connect(p, a, b, c) (p)->lpVtbl->Connect(p, a, b, c)
#define IDirectPlayLobby_CreateAddress(p, a, b, c, d, e, f)                                        \
  (p)->lpVtbl->CreateAddress(p, a, b, c, d, e, f)
#define IDirectPlayLobby_EnumAddress(p, a, b, c, d) (p)->lpVtbl->EnumAddress(p, a, b, c, d)
#define IDirectPlayLobby_EnumAddressTypes(p, a, b, c, d)                                           \
  (p)->lpVtbl->EnumAddressTypes(p, a, b, c, d)
#define IDirectPlayLobby_EnumLocalApplications(p, a, b, c)                                         \
  (p)->lpVtbl->EnumLocalApplications(p, a, b, c)
#define IDirectPlayLobby_GetConnectionSettings(p, a, b, c)                                         \
  (p)->lpVtbl->GetConnectionSettings(p, a, b, c)
#define IDirectPlayLobby_ReceiveLobbyMessage(p, a, b, c, d, e)                                     \
  (p)->lpVtbl->ReceiveLobbyMessage(p, a, b, c, d, e)
#define IDirectPlayLobby_RunApplication(p, a, b, c, d) (p)->lpVtbl->RunApplication(p, a, b, c, d)
#define IDirectPlayLobby_SendLobbyMessage(p, a, b, c, d)                                           \
  (p)->lpVtbl->SendLobbyMessage(p, a, b, c, d)
#define IDirectPlayLobby_SetConnectionSettings(p, a, b, c)                                         \
  (p)->lpVtbl->SetConnectionSettings(p, a, b, c)
#define IDirectPlayLobby_SetLobbyMessageEvent(p, a, b, c)                                          \
  (p)->lpVtbl->SetLobbyMessageEvent(p, a, b, c)
#define IDirectPlayLobby_CreateCompoundAddress(p, a, b, c, d)                                      \
  (p)->lpVtbl->CreateCompoundAddress(p, a, b, c, d)
#define IDirectPlayLobby_ConnectEx(p, a, b, c, d) (p)->lpVtbl->ConnectEx(p, a, b, c, d)
#define IDirectPlayLobby_RegisterApplication(p, a, b) (p)->lpVtbl->RegisterApplication(p, a, b)
#define IDirectPlayLobby_UnregisterApplication(p, a, b) (p)->lpVtbl->UnregisterApplication(p, a, b)
#define IDirectPlayLobby_WaitForConnectionSettings(p, a)                                           \
  (p)->lpVtbl->WaitForConnectionSettings(p, a)

/* Makes a lobby object. lpGUIDDSP, lpData and dwDataSize must be NULL,
 * NULL and 0. */
HRESULT WINAPI DirectPlayLobbyCreateA(LPGUID lpGUIDDSP, LPDIRECTPLAYLOBBYA FAR *lplpDPL,
                                      IUnknown FAR *lpUnk, LPVOID lpData, DWORD dwDataSize);
/* The Unicode version of DirectPlayLobbyCreateA. */
HRESULT WINAPI DirectPlayLobbyCreateW(LPGUID lpGUIDDSP, LPDIRECTPLAYLOBBY FAR *lplpDPL,
                                      IUnknown FAR *lpUnk, LPVOID lpData, DWORD dwDataSize);
#ifdef UNICODE
#define DirectPlayLobbyCreate DirectPlayLobbyCreateW
#else
#define DirectPlayLobbyCreate DirectPlayLobbyCreateA
#endif

#ifdef __cplusplus
}
#endif

#endif /* __DPLOBBY_INCLUDED__ */
