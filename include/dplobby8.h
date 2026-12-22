/* dplobby8.h - the lobby of DirectPlay 8, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectPlay 8 API reference.
 * It has the types, the constants, the messages and the interfaces
 * IDirectPlay8LobbyClient and IDirectPlay8LobbiedApplication.
 *
 * Make an object with DirectPlay8LobbyCreate. The lobby client and the
 * lobbied application must be in the same process: softgfx does not
 * start programs. See docs/directplay8.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DPLOBBY8_H__
#define __DPLOBBY8_H__

#include "dplay8.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The classes and the interfaces. */
DEFINE_GUID(CLSID_DirectPlay8LobbiedApplication, 0x667955AD, 0x6B3B, 0x43CA, 0xB9, 0x49, 0xBC, 0x69,
            0xB5, 0xBA, 0xFF, 0x7F);
DEFINE_GUID(CLSID_DirectPlay8LobbyClient, 0x3B2B6775, 0x70B6, 0x45AF, 0x8D, 0xEA, 0xA2, 0x09, 0xC6,
            0x95, 0x59, 0xF3);
DEFINE_GUID(IID_IDirectPlay8LobbiedApplication, 0x819074A3, 0x016C, 0x11D3, 0xAE, 0x14, 0x00, 0x60,
            0x97, 0xB0, 0x14, 0x11);
DEFINE_GUID(IID_IDirectPlay8LobbyClient, 0x819074A2, 0x016C, 0x11D3, 0xAE, 0x14, 0x00, 0x60, 0x97,
            0xB0, 0x14, 0x11);

typedef struct IDirectPlay8LobbiedApplication FAR *PDIRECTPLAY8LOBBIEDAPPLICATION;
typedef struct IDirectPlay8LobbyClient FAR *PDIRECTPLAY8LOBBYCLIENT;

/* The messages. */
#define DPL_MSGID_LOBBY 0x8000
#define DPL_MSGID_RECEIVE (0x0001 | DPL_MSGID_LOBBY)
#define DPL_MSGID_CONNECT (0x0002 | DPL_MSGID_LOBBY)
#define DPL_MSGID_DISCONNECT (0x0003 | DPL_MSGID_LOBBY)
#define DPL_MSGID_SESSION_STATUS (0x0004 | DPL_MSGID_LOBBY)
#define DPL_MSGID_CONNECTION_SETTINGS (0x0005 | DPL_MSGID_LOBBY)

/* All the connections of an object (Send and ReleaseApplication). */
#define DPLHANDLE_ALLCONNECTIONS 0xFFFFFFFFUL

/* The status of a session (UpdateStatus). */
#define DPLSESSION_CONNECTED 0x0001
#define DPLSESSION_COULDNOTCONNECT 0x0002
#define DPLSESSION_DISCONNECTED 0x0003
#define DPLSESSION_TERMINATED 0x0004
#define DPLSESSION_HOSTMIGRATED 0x0005
#define DPLSESSION_HOSTMIGRATEDHERE 0x0006

/* The flags. */
#define DPLINITIALIZE_DISABLEPARAMVAL 0x0001
#define DPLAVAILABLE_ALLOWMULTIPLECONNECT 0x0001
#define DPLCONNECT_LAUNCHNEW 0x0001
#define DPLCONNECT_LAUNCHNOTFOUND 0x0002
#define DPLCONNECTSETTINGS_HOST 0x0001
#define DPLINFO_NAME DPNINFO_NAME

/* The settings of a connection. */
typedef struct _DPL_CONNECTION_SETTINGS {
  DWORD dwSize;
  DWORD dwFlags; /* DPLCONNECTSETTINGS_ */
  DPN_APPLICATION_DESC dpnAppDesc;
  IDirectPlay8Address FAR *pdp8HostAddress;
  IDirectPlay8Address FAR *FAR *ppdp8DeviceAddresses;
  DWORD cNumDeviceAddresses;
  WCHAR FAR *pwszPlayerName;
} DPL_CONNECTION_SETTINGS, FAR *PDPL_CONNECTION_SETTINGS;

/* The argument of ConnectApplication. */
typedef struct _DPL_CONNECT_INFO {
  DWORD dwSize;
  DWORD dwFlags; /* DPLCONNECT_ */
  GUID guidApplication;
  PDPL_CONNECTION_SETTINGS pdplConnectionSettings;
  PVOID pvLobbyConnectData;
  DWORD dwLobbyConnectDataSize;
} DPL_CONNECT_INFO, FAR *PDPL_CONNECT_INFO;

/* A program for RegisterProgram. */
typedef struct _DPL_PROGRAM_DESC {
  DWORD dwSize;
  DWORD dwFlags;
  GUID guidApplication;
  WCHAR FAR *pwszApplicationName;
  WCHAR FAR *pwszCommandLine;
  WCHAR FAR *pwszCurrentDirectory;
  WCHAR FAR *pwszDescription;
  WCHAR FAR *pwszExecutableFilename;
  WCHAR FAR *pwszExecutablePath;
  WCHAR FAR *pwszLauncherFilename;
  WCHAR FAR *pwszLauncherPath;
} DPL_PROGRAM_DESC, FAR *PDPL_PROGRAM_DESC;

/* A program of EnumLocalPrograms. */
typedef struct _DPL_APPLICATION_INFO {
  GUID guidApplication;
  WCHAR FAR *pwszApplicationName;
  DWORD dwNumRunning;
  DWORD dwNumWaiting;
  DWORD dwFlags;
} DPL_APPLICATION_INFO, FAR *PDPL_APPLICATION_INFO;

typedef struct _DPL_MESSAGE_CONNECT {
  DWORD dwSize;
  DPNHANDLE hConnectId;
  PDPL_CONNECTION_SETTINGS pdplConnectionSettings;
  PVOID pvLobbyConnectData;
  DWORD dwLobbyConnectDataSize;
  PVOID pvConnectionContext; /* the handler can set it */
} DPL_MESSAGE_CONNECT, FAR *PDPL_MESSAGE_CONNECT;

typedef struct _DPL_MESSAGE_CONNECTION_SETTINGS {
  DWORD dwSize;
  DPNHANDLE hSender;
  PDPL_CONNECTION_SETTINGS pdplConnectionSettings;
  PVOID pvConnectionContext;
} DPL_MESSAGE_CONNECTION_SETTINGS, FAR *PDPL_MESSAGE_CONNECTION_SETTINGS;

typedef struct _DPL_MESSAGE_DISCONNECT {
  DWORD dwSize;
  DPNHANDLE hDisconnectId;
  HRESULT hrReason;
  PVOID pvConnectionContext;
} DPL_MESSAGE_DISCONNECT, FAR *PDPL_MESSAGE_DISCONNECT;

typedef struct _DPL_MESSAGE_RECEIVE {
  DWORD dwSize;
  DPNHANDLE hSender;
  BYTE FAR *pBuffer;
  DWORD dwBufferSize;
  PVOID pvConnectionContext;
} DPL_MESSAGE_RECEIVE, FAR *PDPL_MESSAGE_RECEIVE;

typedef struct _DPL_MESSAGE_SESSION_STATUS {
  DWORD dwSize;
  DPNHANDLE hSender;
  DWORD dwStatus; /* DPLSESSION_ */
  PVOID pvConnectionContext;
} DPL_MESSAGE_SESSION_STATUS, FAR *PDPL_MESSAGE_SESSION_STATUS;

/* ---- Interfaces ---- */

#undef INTERFACE
#define INTERFACE IDirectPlay8LobbyClient
DECLARE_INTERFACE_(IDirectPlay8LobbyClient, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ PVOID context, PFNDPNMESSAGEHANDLER handler, DWORD flags) PURE;
  STDMETHOD(EnumLocalPrograms)
  (THIS_ GUID FAR * app, BYTE FAR * data, LPDWORD size, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(ConnectApplication)
  (THIS_ DPL_CONNECT_INFO FAR * info, PVOID context, DPNHANDLE FAR * app, DWORD timeout,
   DWORD flags) PURE;
  STDMETHOD(Send)(THIS_ DPNHANDLE conn, BYTE FAR * data, DWORD size, DWORD flags) PURE;
  STDMETHOD(ReleaseApplication)(THIS_ DPNHANDLE conn, DWORD flags) PURE;
  STDMETHOD(Close)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetConnectionSettings)
  (THIS_ DPNHANDLE conn, DPL_CONNECTION_SETTINGS FAR * settings, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(SetConnectionSettings)
  (THIS_ DPNHANDLE conn, const DPL_CONNECTION_SETTINGS FAR *settings, DWORD flags) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectPlay8LobbiedApplication
DECLARE_INTERFACE_(IDirectPlay8LobbiedApplication, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)
  (THIS_ PVOID context, PFNDPNMESSAGEHANDLER handler, DPNHANDLE FAR * conn, DWORD flags) PURE;
  STDMETHOD(RegisterProgram)(THIS_ PDPL_PROGRAM_DESC desc, DWORD flags) PURE;
  STDMETHOD(UnRegisterProgram)(THIS_ GUID FAR * app, DWORD flags) PURE;
  STDMETHOD(Send)(THIS_ DPNHANDLE conn, BYTE FAR * data, DWORD size, DWORD flags) PURE;
  STDMETHOD(SetAppAvailable)(THIS_ BOOL available, DWORD flags) PURE;
  STDMETHOD(UpdateStatus)(THIS_ DPNHANDLE conn, DWORD status, DWORD flags) PURE;
  STDMETHOD(Close)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetConnectionSettings)
  (THIS_ DPNHANDLE conn, DPL_CONNECTION_SETTINGS FAR * settings, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(SetConnectionSettings)
  (THIS_ DPNHANDLE conn, const DPL_CONNECTION_SETTINGS FAR *settings, DWORD flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectPlay8LobbyClient_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8LobbyClient_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8LobbyClient_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8LobbyClient_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectPlay8LobbyClient_EnumLocalPrograms(p, a, b, c, d, e)                                \
  (p)->lpVtbl->EnumLocalPrograms(p, a, b, c, d, e)
#define IDirectPlay8LobbyClient_ConnectApplication(p, a, b, c, d, e)                               \
  (p)->lpVtbl->ConnectApplication(p, a, b, c, d, e)
#define IDirectPlay8LobbyClient_Send(p, a, b, c, d) (p)->lpVtbl->Send(p, a, b, c, d)
#define IDirectPlay8LobbyClient_ReleaseApplication(p, a, b) (p)->lpVtbl->ReleaseApplication(p, a, b)
#define IDirectPlay8LobbyClient_Close(p, a) (p)->lpVtbl->Close(p, a)
#define IDirectPlay8LobbyClient_GetConnectionSettings(p, a, b, c, d)                               \
  (p)->lpVtbl->GetConnectionSettings(p, a, b, c, d)
#define IDirectPlay8LobbyClient_SetConnectionSettings(p, a, b, c)                                  \
  (p)->lpVtbl->SetConnectionSettings(p, a, b, c)
#define IDirectPlay8LobbiedApplication_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8LobbiedApplication_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8LobbiedApplication_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8LobbiedApplication_Initialize(p, a, b, c, d)                                   \
  (p)->lpVtbl->Initialize(p, a, b, c, d)
#define IDirectPlay8LobbiedApplication_RegisterProgram(p, a, b)                                    \
  (p)->lpVtbl->RegisterProgram(p, a, b)
#define IDirectPlay8LobbiedApplication_UnRegisterProgram(p, a, b)                                  \
  (p)->lpVtbl->UnRegisterProgram(p, a, b)
#define IDirectPlay8LobbiedApplication_Send(p, a, b, c, d) (p)->lpVtbl->Send(p, a, b, c, d)
#define IDirectPlay8LobbiedApplication_SetAppAvailable(p, a, b)                                    \
  (p)->lpVtbl->SetAppAvailable(p, a, b)
#define IDirectPlay8LobbiedApplication_UpdateStatus(p, a, b, c)                                    \
  (p)->lpVtbl->UpdateStatus(p, a, b, c)
#define IDirectPlay8LobbiedApplication_Close(p, a) (p)->lpVtbl->Close(p, a)
#define IDirectPlay8LobbiedApplication_GetConnectionSettings(p, a, b, c, d)                        \
  (p)->lpVtbl->GetConnectionSettings(p, a, b, c, d)
#define IDirectPlay8LobbiedApplication_SetConnectionSettings(p, a, b, c)                           \
  (p)->lpVtbl->SetConnectionSettings(p, a, b, c)
#endif

/* Makes a lobby object. iid is IID_IDirectPlay8LobbyClient or
 * IID_IDirectPlay8LobbiedApplication. outer must be NULL. */
HRESULT WINAPI DirectPlay8LobbyCreate(const GUID FAR *iid, LPVOID FAR *out, LPUNKNOWN outer);

#ifdef __cplusplus
}
#endif

#endif /* __DPLOBBY8_H__ */
