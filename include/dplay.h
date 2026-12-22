/* dplay.h - DirectPlay of DirectX 3 to 7, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectPlay API reference. It
 * has the types, the constants, the error codes, the system messages
 * and the interfaces IDirectPlay, IDirectPlay2, IDirectPlay3 and
 * IDirectPlay4, each in the ANSI (A) and the Unicode version.
 *
 * In C, call a method through the table of the object:
 *   dp->lpVtbl->Open(dp, &desc, DPOPEN_CREATE);
 * The IDirectPlay4_Open(dp, ...) macros do the same.
 *
 * The network protocol of softgfx is not the protocol of the DirectPlay
 * of Windows. Only softgfx programs can play together. See
 * docs/directplay.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DPLAY_INCLUDED__
#define __DPLAY_INCLUDED__

#include "sgfx_win.h"

#if defined(_WIN32)
#include <objbase.h>
#elif defined(SGFX_WINDOWS)
#include <compobj.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* The unions of the structures have no name in C11 and C++. With
 * NONAMELESSUNION, they have the names u1 to u5. */
#ifndef SGFX_U1
#ifdef NONAMELESSUNION
#define SGFX_U1 u1
#define SGFX_U2 u2
#define SGFX_U3 u3
#define SGFX_U4 u4
#define SGFX_U5 u5
#else
#define SGFX_U1
#define SGFX_U2
#define SGFX_U3
#define SGFX_U4
#define SGFX_U5
#endif
#endif

/* Windows 3.x has no Unicode types. */
#if defined(SGFX_WINDOWS) && !defined(_WIN32) && !defined(SGFX_WCHAR_DEFINED)
#define SGFX_WCHAR_DEFINED
typedef unsigned short WCHAR;
typedef WCHAR FAR *LPWSTR;
typedef const WCHAR FAR *LPCWSTR;
#endif

/* Win32 headers have LPCGUID. */
#if !defined(_WIN32) && !defined(SGFX_LPCGUID_DEFINED)
#define SGFX_LPCGUID_DEFINED
typedef const GUID FAR *LPCGUID;
#endif

#ifndef MAKE_HRESULT
#define MAKE_HRESULT(sev, fac, code)                                                               \
  ((HRESULT)(((unsigned long)(sev) << 31) | ((unsigned long)(fac) << 16) | ((unsigned long)(code))))
#endif
#ifndef E_PENDING
#define E_PENDING ((HRESULT)0x8000000AL)
#endif

/* The class ID and the interface IDs. */
DEFINE_GUID(CLSID_DirectPlay, 0xD1EB6D20, 0x8923, 0x11D0, 0x9D, 0x97, 0x00, 0xA0, 0xC9, 0x0A, 0x43,
            0xCB);
DEFINE_GUID(IID_IDirectPlay, 0x5454E9A0, 0xDB65, 0x11CE, 0x92, 0x1C, 0x00, 0xAA, 0x00, 0x6C, 0x49,
            0x72);
DEFINE_GUID(IID_IDirectPlay2, 0x2B74F7C0, 0x9154, 0x11CF, 0xA9, 0xCD, 0x00, 0xAA, 0x00, 0x68, 0x86,
            0xE3);
DEFINE_GUID(IID_IDirectPlay2A, 0x9D460580, 0xA822, 0x11CF, 0x96, 0x0C, 0x00, 0x80, 0xC7, 0x53, 0x4E,
            0x82);
DEFINE_GUID(IID_IDirectPlay3, 0x133EFE40, 0x32DC, 0x11D0, 0x9C, 0xFB, 0x00, 0xA0, 0xC9, 0x0A, 0x43,
            0xCB);
DEFINE_GUID(IID_IDirectPlay3A, 0x133EFE41, 0x32DC, 0x11D0, 0x9C, 0xFB, 0x00, 0xA0, 0xC9, 0x0A, 0x43,
            0xCB);
DEFINE_GUID(IID_IDirectPlay4, 0x0AB1C530, 0x4745, 0x11D1, 0xA7, 0xA1, 0x00, 0x00, 0xF8, 0x03, 0xAB,
            0xFC);
DEFINE_GUID(IID_IDirectPlay4A, 0x0AB1C531, 0x4745, 0x11D1, 0xA7, 0xA1, 0x00, 0x00, 0xF8, 0x03, 0xAB,
            0xFC);

/* The service providers. softgfx has TCP/IP (where the system has
 * sockets) and a loopback provider in memory (DPSPGUID_SGFXLOOPBACK).
 * It has no IPX, modem or serial provider. */
DEFINE_GUID(DPSPGUID_IPX, 0x685BC400, 0x9D2C, 0x11CF, 0xA9, 0xCD, 0x00, 0xAA, 0x00, 0x68, 0x86,
            0xE3);
DEFINE_GUID(DPSPGUID_TCPIP, 0x36E95EE0, 0x8577, 0x11CF, 0x96, 0x0C, 0x00, 0x80, 0xC7, 0x53, 0x4E,
            0x82);
DEFINE_GUID(DPSPGUID_SERIAL, 0x0F1D6860, 0x88D9, 0x11CF, 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);
DEFINE_GUID(DPSPGUID_MODEM, 0x44EAA760, 0xCB68, 0x11CF, 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42,
            0x5E);
/* The loopback provider of softgfx: all the DirectPlay objects of one
 * process are on one network in memory. */
DEFINE_GUID(DPSPGUID_SGFXLOOPBACK, 0x5F7E3A11, 0x8C2B, 0x4D61, 0x9A, 0x47, 0x53, 0x47, 0x46, 0x58,
            0x44, 0x50);

/* IDirectPlay2, IDirectPlay3 and IDirectPlay4 (A and Unicode) are one
 * C type: the methods of IDirectPlay2 are the first methods of
 * IDirectPlay3, and the methods of IDirectPlay3 are the first methods
 * of IDirectPlay4. Use only the methods of the interface that you
 * have. */
typedef struct IDirectPlay FAR *LPDIRECTPLAY;
typedef struct IDirectPlay4 IDirectPlay2, IDirectPlay2A, IDirectPlay3, IDirectPlay3A, IDirectPlay4A;
typedef struct IDirectPlay4 FAR *LPDIRECTPLAY2;
typedef struct IDirectPlay4 FAR *LPDIRECTPLAY2A;
typedef struct IDirectPlay4 FAR *LPDIRECTPLAY3;
typedef struct IDirectPlay4 FAR *LPDIRECTPLAY3A;
typedef struct IDirectPlay4 FAR *LPDIRECTPLAY4;
typedef struct IDirectPlay4 FAR *LPDIRECTPLAY4A;

/* The result codes. */
#define _FACDP 0x877
#define MAKE_DPHRESULT(code) MAKE_HRESULT(1, _FACDP, code)
#define DP_OK S_OK
#define DPERR_ALREADYINITIALIZED MAKE_DPHRESULT(5)
#define DPERR_ACCESSDENIED MAKE_DPHRESULT(10)
#define DPERR_ACTIVEPLAYERS MAKE_DPHRESULT(20)
#define DPERR_BUFFERTOOSMALL MAKE_DPHRESULT(30)
#define DPERR_CANTADDPLAYER MAKE_DPHRESULT(40)
#define DPERR_CANTCREATEGROUP MAKE_DPHRESULT(50)
#define DPERR_CANTCREATEPLAYER MAKE_DPHRESULT(60)
#define DPERR_CANTCREATESESSION MAKE_DPHRESULT(70)
#define DPERR_CAPSNOTAVAILABLEYET MAKE_DPHRESULT(80)
#define DPERR_EXCEPTION MAKE_DPHRESULT(90)
#define DPERR_GENERIC E_FAIL
#define DPERR_INVALIDFLAGS MAKE_DPHRESULT(120)
#define DPERR_INVALIDOBJECT MAKE_DPHRESULT(130)
#define DPERR_INVALIDPARAM E_INVALIDARG
#define DPERR_INVALIDPARAMS DPERR_INVALIDPARAM
#define DPERR_INVALIDPLAYER MAKE_DPHRESULT(150)
#define DPERR_INVALIDGROUP MAKE_DPHRESULT(155)
#define DPERR_NOCAPS MAKE_DPHRESULT(160)
#define DPERR_NOCONNECTION MAKE_DPHRESULT(170)
#define DPERR_NOMEMORY E_OUTOFMEMORY
#define DPERR_OUTOFMEMORY DPERR_NOMEMORY
#define DPERR_NOMESSAGES MAKE_DPHRESULT(190)
#define DPERR_NONAMESERVERFOUND MAKE_DPHRESULT(200)
#define DPERR_NOPLAYERS MAKE_DPHRESULT(210)
#define DPERR_NOSESSIONS MAKE_DPHRESULT(220)
#define DPERR_PENDING E_PENDING
#define DPERR_SENDTOOBIG MAKE_DPHRESULT(230)
#define DPERR_TIMEOUT MAKE_DPHRESULT(240)
#define DPERR_UNAVAILABLE MAKE_DPHRESULT(250)
#define DPERR_UNSUPPORTED E_NOTIMPL
#define DPERR_BUSY MAKE_DPHRESULT(270)
#define DPERR_USERCANCEL MAKE_DPHRESULT(280)
#define DPERR_NOINTERFACE E_NOINTERFACE
#define DPERR_CANNOTCREATESERVER MAKE_DPHRESULT(290)
#define DPERR_PLAYERLOST MAKE_DPHRESULT(300)
#define DPERR_SESSIONLOST MAKE_DPHRESULT(310)
#define DPERR_UNINITIALIZED MAKE_DPHRESULT(320)
#define DPERR_NONEWPLAYERS MAKE_DPHRESULT(330)
#define DPERR_INVALIDPASSWORD MAKE_DPHRESULT(340)
#define DPERR_CONNECTING MAKE_DPHRESULT(350)
#define DPERR_CONNECTIONLOST MAKE_DPHRESULT(360)
#define DPERR_UNKNOWNMESSAGE MAKE_DPHRESULT(370)
#define DPERR_CANCELFAILED MAKE_DPHRESULT(380)
#define DPERR_INVALIDPRIORITY MAKE_DPHRESULT(390)
#define DPERR_NOTHANDLED MAKE_DPHRESULT(400)
#define DPERR_CANCELLED MAKE_DPHRESULT(410)
#define DPERR_ABORTED MAKE_DPHRESULT(420)
#define DPERR_BUFFERTOOLARGE MAKE_DPHRESULT(1000)
#define DPERR_CANTCREATEPROCESS MAKE_DPHRESULT(1010)
#define DPERR_APPNOTSTARTED MAKE_DPHRESULT(1020)
#define DPERR_INVALIDINTERFACE MAKE_DPHRESULT(1030)
#define DPERR_NOSERVICEPROVIDER MAKE_DPHRESULT(1040)
#define DPERR_UNKNOWNAPPLICATION MAKE_DPHRESULT(1050)
#define DPERR_NOTLOBBIED MAKE_DPHRESULT(1070)
#define DPERR_SERVICEPROVIDERLOADED MAKE_DPHRESULT(1080)
#define DPERR_ALREADYREGISTERED MAKE_DPHRESULT(1090)
#define DPERR_NOTREGISTERED MAKE_DPHRESULT(1100)
#define DPERR_AUTHENTICATIONFAILED MAKE_DPHRESULT(2000)
#define DPERR_CANTLOADSSPI MAKE_DPHRESULT(2010)
#define DPERR_ENCRYPTIONFAILED MAKE_DPHRESULT(2020)
#define DPERR_SIGNFAILED MAKE_DPHRESULT(2030)
#define DPERR_CANTLOADSECURITYPACKAGE MAKE_DPHRESULT(2040)
#define DPERR_ENCRYPTIONNOTSUPPORTED MAKE_DPHRESULT(2050)
#define DPERR_CANTLOADCAPI MAKE_DPHRESULT(2060)
#define DPERR_NOTLOGGEDIN MAKE_DPHRESULT(2070)
#define DPERR_LOGONDENIED MAKE_DPHRESULT(2080)

/* The ID of a player or a group. */
typedef DWORD DPID, FAR *LPDPID;
#define DPID_SYSMSG 0
#define DPID_ALLPLAYERS 0
#define DPID_SERVERPLAYER 1
#define DPID_RESERVEDRANGE 100
#define DPID_UNKNOWN 0xFFFFFFFF

/* The capabilities (DPCAPS). */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwMaxBufferSize;
  DWORD dwMaxQueueSize;
  DWORD dwMaxPlayers;
  DWORD dwHundredBaud;
  DWORD dwLatency;
  DWORD dwMaxLocalPlayers;
  DWORD dwHeaderLength;
  DWORD dwTimeout;
} DPCAPS, FAR *LPDPCAPS;

#define DPCAPS_ISHOST 0x00000002
#define DPCAPS_GROUPOPTIMIZED 0x00000008
#define DPCAPS_KEEPALIVEOPTIMIZED 0x00000010
#define DPCAPS_GUARANTEEDOPTIMIZED 0x00000020
#define DPCAPS_GUARANTEEDSUPPORTED 0x00000040
#define DPCAPS_SIGNINGSUPPORTED 0x00000080
#define DPCAPS_ENCRYPTIONSUPPORTED 0x00000100
#define DPPLAYERCAPS_LOCAL 0x00000800
#define DPCAPS_ASYNCCANCELSUPPORTED 0x00001000
#define DPCAPS_ASYNCCANCELALLSUPPORTED 0x00002000
#define DPCAPS_SENDTIMEOUTSUPPORTED 0x00004000
#define DPCAPS_SENDPRIORITYSUPPORTED 0x00008000
#define DPCAPS_ASYNCSUPPORTED 0x00010000

/* The description of a session. */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  GUID guidInstance;
  GUID guidApplication;
  DWORD dwMaxPlayers;
  DWORD dwCurrentPlayers;
  union {
    LPWSTR lpszSessionName;
    LPSTR lpszSessionNameA;
  } SGFX_U1;
  union {
    LPWSTR lpszPassword;
    LPSTR lpszPasswordA;
  } SGFX_U2;
  DWORD dwReserved1;
  DWORD dwReserved2;
  DWORD dwUser1;
  DWORD dwUser2;
  DWORD dwUser3;
  DWORD dwUser4;
} DPSESSIONDESC2, FAR *LPDPSESSIONDESC2;
typedef const DPSESSIONDESC2 FAR *LPCDPSESSIONDESC2;

#define DPSESSION_NEWPLAYERSDISABLED 0x00000001
#define DPSESSION_MIGRATEHOST 0x00000004
#define DPSESSION_NOMESSAGEID 0x00000008
#define DPSESSION_JOINDISABLED 0x00000020
#define DPSESSION_KEEPALIVE 0x00000040
#define DPSESSION_NODATAMESSAGES 0x00000080
#define DPSESSION_SECURESERVER 0x00000100
#define DPSESSION_PRIVATE 0x00000200
#define DPSESSION_PASSWORDREQUIRED 0x00000400
#define DPSESSION_MULTICASTSERVER 0x00000800
#define DPSESSION_CLIENTSERVER 0x00001000
#define DPSESSION_DIRECTPLAYPROTOCOL 0x00002000
#define DPSESSION_NOPRESERVEORDER 0x00004000
#define DPSESSION_OPTIMIZELATENCY 0x00008000

/* The name of a player or a group. */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  union {
    LPWSTR lpszShortName;
    LPSTR lpszShortNameA;
  } SGFX_U1;
  union {
    LPWSTR lpszLongName;
    LPSTR lpszLongNameA;
  } SGFX_U2;
} DPNAME, FAR *LPDPNAME;
typedef const DPNAME FAR *LPCDPNAME;

/* The credentials and the security description of a secure session.
 * softgfx has no secure sessions. */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  union {
    LPWSTR lpszUsername;
    LPSTR lpszUsernameA;
  } SGFX_U1;
  union {
    LPWSTR lpszPassword;
    LPSTR lpszPasswordA;
  } SGFX_U2;
  union {
    LPWSTR lpszDomain;
    LPSTR lpszDomainA;
  } SGFX_U3;
} DPCREDENTIALS, FAR *LPDPCREDENTIALS;
typedef const DPCREDENTIALS FAR *LPCDPCREDENTIALS;

typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  union {
    LPWSTR lpszSSPIProvider;
    LPSTR lpszSSPIProviderA;
  } SGFX_U1;
  union {
    LPWSTR lpszCAPIProvider;
    LPSTR lpszCAPIProviderA;
  } SGFX_U2;
  DWORD dwCAPIProviderType;
  DWORD dwEncryptionAlgorithm;
} DPSECURITYDESC, FAR *LPDPSECURITYDESC;
typedef const DPSECURITYDESC FAR *LPCDPSECURITYDESC;

typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  union {
    LPWSTR lpszAccountID;
    LPSTR lpszAccountIDA;
  } SGFX_U1;
} DPACCOUNTDESC, FAR *LPDPACCOUNTDESC;

/* A chat message. */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  union {
    LPWSTR lpszMessage;
    LPSTR lpszMessageA;
  } SGFX_U1;
} DPCHAT, FAR *LPDPCHAT;

/* The connection settings of a lobby (dplobby.h has the flags). */
typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  LPDPSESSIONDESC2 lpSessionDesc;
  LPDPNAME lpPlayerName;
  GUID guidSP;
  LPVOID lpAddress;
  DWORD dwAddressSize;
} DPLCONNECTION, FAR *LPDPLCONNECTION;

/* An element of a DirectPlay address. */
typedef struct {
  GUID guidDataType;
  DWORD dwDataSize;
} DPADDRESS, FAR *LPDPADDRESS;

/* Open. */
#define DPOPEN_JOIN 0x00000001
#define DPOPEN_CREATE 0x00000002
#define DPOPEN_RETURNSTATUS DPENUMSESSIONS_RETURNSTATUS

/* EnumSessions. */
#define DPENUMSESSIONS_AVAILABLE 0x00000001
#define DPENUMSESSIONS_ALL 0x00000002
#define DPENUMSESSIONS_ASYNC 0x00000010
#define DPENUMSESSIONS_STOPASYNC 0x00000020
#define DPENUMSESSIONS_PASSWORDREQUIRED 0x00000040
#define DPENUMSESSIONS_RETURNSTATUS 0x00000080
/* The flag of the last call of an EnumSessions callback. */
#define DPESC_TIMEDOUT 0x00000001

/* EnumPlayers and EnumGroups. */
#define DPENUMPLAYERS_ALL 0x00000000
#define DPENUMPLAYERS_LOCAL 0x00000008
#define DPENUMPLAYERS_REMOTE 0x00000010
#define DPENUMPLAYERS_GROUP 0x00000020
#define DPENUMPLAYERS_SESSION 0x00000080
#define DPENUMPLAYERS_SERVERPLAYER 0x00000100
#define DPENUMPLAYERS_SPECTATOR 0x00000200
#define DPENUMPLAYERS_OWNER 0x00002000
#define DPENUMGROUPS_ALL DPENUMPLAYERS_ALL
#define DPENUMGROUPS_LOCAL DPENUMPLAYERS_LOCAL
#define DPENUMGROUPS_REMOTE DPENUMPLAYERS_REMOTE
#define DPENUMGROUPS_SESSION DPENUMPLAYERS_SESSION
#define DPENUMGROUPS_SHORTCUT 0x00000400
#define DPENUMGROUPS_STAGINGAREA 0x00000800
#define DPENUMGROUPS_HIDDEN 0x00001000

/* The type of the object of an enumeration callback. */
#define DPPLAYERTYPE_GROUP 0x00000000
#define DPPLAYERTYPE_PLAYER 0x00000001

/* The flags of players and groups. */
#define DPPLAYER_SERVERPLAYER DPENUMPLAYERS_SERVERPLAYER
#define DPPLAYER_SPECTATOR DPENUMPLAYERS_SPECTATOR
#define DPPLAYER_LOCAL DPENUMPLAYERS_LOCAL
#define DPPLAYER_OWNER DPENUMPLAYERS_OWNER
#define DPGROUP_STAGINGAREA DPENUMGROUPS_STAGINGAREA
#define DPGROUP_LOCAL DPENUMGROUPS_LOCAL
#define DPGROUP_HIDDEN DPENUMGROUPS_HIDDEN

/* Send and SendEx. */
#define DPSEND_GUARANTEED 0x00000001
#define DPSEND_HIGHPRIORITY 0x00000008
#define DPSEND_OPENSTREAM 0x00000008
#define DPSEND_CLOSESTREAM 0x00000010
#define DPSEND_SIGNED 0x00000020
#define DPSEND_ENCRYPTED 0x00000040
#define DPSEND_LOBBYSYSTEMMESSAGE 0x00000080
#define DPSEND_ASYNC 0x00000200
#define DPSEND_NOSENDCOMPLETEMSG 0x00000400
#define DPSEND_MAX_PRI 0x0000FFFF
#define DPSEND_MAX_PRIORITY DPSEND_MAX_PRI

/* Receive. */
#define DPRECEIVE_ALL 0x00000001
#define DPRECEIVE_TOPLAYER 0x00000002
#define DPRECEIVE_FROMPLAYER 0x00000004
#define DPRECEIVE_PEEK 0x00000008

/* GetPlayerData, SetPlayerData, GetCaps and GetMessageQueue. */
#define DPGET_REMOTE 0x00000000
#define DPGET_LOCAL 0x00000001
#define DPSET_REMOTE 0x00000000
#define DPSET_LOCAL 0x00000001
#define DPSET_GUARANTEED 0x00000002
#define DPGETCAPS_GUARANTEED 0x00000001
#define DPMESSAGEQUEUE_SEND 0x00000001
#define DPMESSAGEQUEUE_RECEIVE 0x00000002
#define DPCANCELSEND_ALL 0x00000001

/* EnumConnections. */
#define DPCONNECTION_DIRECTPLAY 0x00000001
#define DPCONNECTION_DIRECTPLAYLOBBY 0x00000002

/* GetPlayerAccount and SecureOpen. */
#define DPLOGIN_SECURE 0x00000001

/* The system messages (DPMSG_GENERIC.dwType). */
#define DPSYS_CREATEPLAYERORGROUP 0x0003
#define DPSYS_DESTROYPLAYERORGROUP 0x0005
#define DPSYS_ADDPLAYERTOGROUP 0x0007
#define DPSYS_DELETEPLAYERFROMGROUP 0x0021
#define DPSYS_SESSIONLOST 0x0031
#define DPSYS_HOST 0x0101
#define DPSYS_SETPLAYERORGROUPDATA 0x0102
#define DPSYS_SETPLAYERORGROUPNAME 0x0103
#define DPSYS_SETSESSIONDESC 0x0104
#define DPSYS_ADDGROUPTOGROUP 0x0105
#define DPSYS_DELETEGROUPFROMGROUP 0x0106
#define DPSYS_SECUREMESSAGE 0x0107
#define DPSYS_STARTSESSION 0x0108
#define DPSYS_CHAT 0x0109
#define DPSYS_SETGROUPOWNER 0x010A
#define DPSYS_SENDCOMPLETE 0x010D

typedef struct {
  DWORD dwType;
} DPMSG_GENERIC, FAR *LPDPMSG_GENERIC;

typedef struct {
  DWORD dwType;
  DWORD dwPlayerType;
  DPID dpId;
  DWORD dwCurrentPlayers;
  LPVOID lpData;
  DWORD dwDataSize;
  DPNAME dpnName;
  DPID dpIdParent;
  DWORD dwFlags;
} DPMSG_CREATEPLAYERORGROUP, FAR *LPDPMSG_CREATEPLAYERORGROUP;

typedef struct {
  DWORD dwType;
  DWORD dwPlayerType;
  DPID dpId;
  LPVOID lpLocalData;
  DWORD dwLocalDataSize;
  LPVOID lpRemoteData;
  DWORD dwRemoteDataSize;
  DPNAME dpnName;
  DPID dpIdParent;
  DWORD dwFlags;
} DPMSG_DESTROYPLAYERORGROUP, FAR *LPDPMSG_DESTROYPLAYERORGROUP;

typedef struct {
  DWORD dwType;
  DPID dpIdGroup;
  DPID dpIdPlayer;
} DPMSG_ADDPLAYERTOGROUP, FAR *LPDPMSG_ADDPLAYERTOGROUP;
typedef DPMSG_ADDPLAYERTOGROUP DPMSG_DELETEPLAYERFROMGROUP;
typedef DPMSG_DELETEPLAYERFROMGROUP FAR *LPDPMSG_DELETEPLAYERFROMGROUP;

typedef struct {
  DWORD dwType;
  DPID dpIdParentGroup;
  DPID dpIdGroup;
} DPMSG_ADDGROUPTOGROUP, FAR *LPDPMSG_ADDGROUPTOGROUP;
typedef DPMSG_ADDGROUPTOGROUP DPMSG_DELETEGROUPFROMGROUP;
typedef DPMSG_DELETEGROUPFROMGROUP FAR *LPDPMSG_DELETEGROUPFROMGROUP;

typedef struct {
  DWORD dwType;
  DWORD dwPlayerType;
  DPID dpId;
  LPVOID lpData;
  DWORD dwDataSize;
} DPMSG_SETPLAYERORGROUPDATA, FAR *LPDPMSG_SETPLAYERORGROUPDATA;

typedef struct {
  DWORD dwType;
  DWORD dwPlayerType;
  DPID dpId;
  DPNAME dpnName;
} DPMSG_SETPLAYERORGROUPNAME, FAR *LPDPMSG_SETPLAYERORGROUPNAME;

typedef struct {
  DWORD dwType;
  DPSESSIONDESC2 dpDesc;
} DPMSG_SETSESSIONDESC, FAR *LPDPMSG_SETSESSIONDESC;

typedef DPMSG_GENERIC DPMSG_HOST, FAR *LPDPMSG_HOST;

typedef struct {
  DWORD dwType;
} DPMSG_SESSIONLOST, FAR *LPDPMSG_SESSIONLOST;

typedef struct {
  DWORD dwType;
  DWORD dwFlags;
  DPID dpIdFrom;
  LPVOID lpData;
  DWORD dwDataSize;
} DPMSG_SECUREMESSAGE, FAR *LPDPMSG_SECUREMESSAGE;

typedef struct {
  DWORD dwType;
  LPDPLCONNECTION lpConn;
} DPMSG_STARTSESSION, FAR *LPDPMSG_STARTSESSION;

typedef struct {
  DWORD dwType;
  DWORD dwFlags;
  DPID idFromPlayer;
  DPID idToPlayer;
  DPID idToGroup;
  LPDPCHAT lpChat;
} DPMSG_CHAT, FAR *LPDPMSG_CHAT;

typedef struct {
  DWORD dwType;
  DPID idGroup;
  DPID idNewOwner;
  DPID idOldOwner;
} DPMSG_SETGROUPOWNER, FAR *LPDPMSG_SETGROUPOWNER;

typedef struct {
  DWORD dwType;
  DPID idFrom;
  DPID idTo;
  DWORD dwFlags;
  DWORD dwPriority;
  DWORD dwTimeout;
  LPVOID lpvContext;
  DWORD dwMsgID;
  HRESULT hr;
  DWORD dwSendTime;
} DPMSG_SENDCOMPLETE, FAR *LPDPMSG_SENDCOMPLETE;

/* The callbacks. */
/* DirectPlayEnumerate: one call for each service provider. */
typedef BOOL(FAR PASCAL *LPDPENUMDPCALLBACKA)(LPGUID lpguidSP, LPSTR lpSPName, DWORD dwMajorVersion,
                                              DWORD dwMinorVersion, LPVOID lpContext);
typedef BOOL(FAR PASCAL *LPDPENUMDPCALLBACK)(LPGUID lpguidSP, LPWSTR lpSPName, DWORD dwMajorVersion,
                                             DWORD dwMinorVersion, LPVOID lpContext);
/* EnumSessions: one call for each session, and a last call with
 * DPESC_TIMEDOUT. Give TRUE in the last call to search again for
 * *lpdwTimeOut milliseconds. */
typedef BOOL(FAR PASCAL *LPDPENUMSESSIONSCALLBACK2)(LPCDPSESSIONDESC2 lpThisSD, LPDWORD lpdwTimeOut,
                                                    DWORD dwFlags, LPVOID lpContext);
/* EnumPlayers, EnumGroups and the other enumerations of players and
 * groups. */
typedef BOOL(FAR PASCAL *LPDPENUMPLAYERSCALLBACK2)(DPID dpId, DWORD dwPlayerType, LPCDPNAME lpName,
                                                   DWORD dwFlags, LPVOID lpContext);
/* EnumConnections: one call for each connection. lpConnection is a
 * DirectPlay address for InitializeConnection. */
typedef BOOL(FAR PASCAL *LPDPENUMCONNECTIONSCALLBACK)(LPCGUID lpguidSP, LPVOID lpConnection,
                                                      DWORD dwConnectionSize, LPCDPNAME lpName,
                                                      DWORD dwFlags, LPVOID lpContext);

/* The types of the interface of DirectPlay 1 (DirectX 1 and 2). */
#define DPSESSIONNAMELEN 32
#define DPPASSWORDLEN 16
#define DPUSERRESERVED 16
#define DPLONGNAMELEN 52
#define DPSHORTNAMELEN 20
/* IDirectPlay::Open: the dwFlags of the DPSESSIONDESC. */
#define DPOPEN_OPENSESSION DPOPEN_JOIN
#define DPOPEN_CREATESESSION DPOPEN_CREATE
/* IDirectPlay::EnumSessions and EnumPlayers: the list of the last
 * enumeration. */
#define DPENUMSESSIONS_PREVIOUS 0x00000004
#define DPENUMPLAYERS_PREVIOUS 0x00000004
/* The system messages of IDirectPlay. */
#define DPSYS_ADDPLAYER 0x0003
#define DPSYS_DELETEPLAYER 0x0005
#define DPSYS_DELETEPLAYERFROMGRP DPSYS_DELETEPLAYERFROMGROUP

/* The session description of IDirectPlay. guidSession is the GUID of
 * the application. dwSession identifies the session. */
typedef struct {
  DWORD dwSize;
  GUID guidSession;
  DWORD dwSession;
  DWORD dwMaxPlayers;
  DWORD dwCurrentPlayers;
  DWORD dwFlags;
  char szSessionName[DPSESSIONNAMELEN];
  char szUserField[DPUSERRESERVED];
  DWORD dwReserved1;
  char szPassword[DPPASSWORDLEN];
  DWORD dwReserved2;
  DWORD dwUser1;
  DWORD dwUser2;
  DWORD dwUser3;
  DWORD dwUser4;
} DPSESSIONDESC, FAR *LPDPSESSIONDESC;

typedef struct {
  DWORD dwType;
  DWORD dwPlayerType;
  DPID dpId;
  char szLongName[DPLONGNAMELEN];
  char szShortName[DPSHORTNAMELEN];
  DWORD dwCurrentPlayers;
} DPMSG_ADDPLAYER, FAR *LPDPMSG_ADDPLAYER;

typedef struct {
  DWORD dwType;
  DPID dpId;
} DPMSG_DELETEPLAYER, FAR *LPDPMSG_DELETEPLAYER;

typedef struct {
  DWORD dwType;
  DPID dpIdGroup;
  DPID dpIdPlayer;
} DPMSG_GROUPADD, DPMSG_GROUPDELETE, FAR *LPDPMSG_GROUPADD, FAR *LPDPMSG_GROUPDELETE;

/* IDirectPlay::EnumSessions: one call for each session. */
typedef BOOL(FAR PASCAL *LPDPENUMSESSIONSCALLBACK)(LPDPSESSIONDESC lpDPSessionDesc,
                                                   LPVOID lpContext, LPDWORD lpdwTimeOut,
                                                   DWORD dwFlags);
/* IDirectPlay::EnumPlayers, EnumGroups and EnumGroupPlayers. */
typedef BOOL(FAR PASCAL *LPDPENUMPLAYERSCALLBACK)(DPID dpId, LPSTR lpFriendlyName,
                                                  LPSTR lpFormalName, DWORD dwFlags,
                                                  LPVOID lpContext);

/* The interface of DirectPlay 1. It operates on the same object as the
 * later interfaces. */
#undef INTERFACE
#define INTERFACE IDirectPlay
DECLARE_INTERFACE_(IDirectPlay, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(AddPlayerToGroup)(THIS_ DPID, DPID) PURE;
  STDMETHOD(Close)(THIS) PURE;
  STDMETHOD(CreatePlayer)(THIS_ LPDPID, LPSTR, LPSTR, HANDLE FAR *) PURE;
  STDMETHOD(CreateGroup)(THIS_ LPDPID, LPSTR, LPSTR) PURE;
  STDMETHOD(DeletePlayerFromGroup)(THIS_ DPID, DPID) PURE;
  STDMETHOD(DestroyPlayer)(THIS_ DPID) PURE;
  STDMETHOD(DestroyGroup)(THIS_ DPID) PURE;
  STDMETHOD(EnableNewPlayers)(THIS_ BOOL) PURE;
  STDMETHOD(EnumGroupPlayers)(THIS_ DPID, LPVOID, LPVOID, DWORD) PURE;
  STDMETHOD(EnumGroups)(THIS_ DWORD, LPVOID, LPVOID, DWORD) PURE;
  STDMETHOD(EnumPlayers)(THIS_ DWORD, LPVOID, LPVOID, DWORD) PURE;
  STDMETHOD(EnumSessions)(THIS_ LPVOID, DWORD, LPVOID, LPVOID, DWORD) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDPCAPS) PURE;
  STDMETHOD(GetMessageCount)(THIS_ DPID, LPDWORD) PURE;
  STDMETHOD(GetPlayerCaps)(THIS_ DPID, LPDPCAPS) PURE;
  STDMETHOD(GetPlayerName)(THIS_ DPID, LPSTR, LPDWORD, LPSTR, LPDWORD) PURE;
  STDMETHOD(Initialize)(THIS_ LPGUID) PURE;
  STDMETHOD(Open)(THIS_ LPVOID) PURE;
  STDMETHOD(Receive)(THIS_ LPDPID, LPDPID, DWORD, LPVOID, LPDWORD) PURE;
  STDMETHOD(SaveSession)(THIS_ LPSTR) PURE;
  STDMETHOD(Send)(THIS_ DPID, DPID, DWORD, LPVOID, DWORD) PURE;
  STDMETHOD(SetPlayerName)(THIS_ DPID, LPSTR, LPSTR) PURE;
};

/* The interface of DirectPlay 3 to 7. The A and the Unicode versions
 * have the same methods; their strings are LPSTR or LPWSTR. */
#undef INTERFACE
#define INTERFACE IDirectPlay4
#define SGFX_DP2_METHODS                                                                           \
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;                          \
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;                                                            \
  STDMETHOD_(ULONG, Release)(THIS) PURE;                                                           \
  STDMETHOD(AddPlayerToGroup)(THIS_ DPID idGroup, DPID idPlayer) PURE;                             \
  STDMETHOD(Close)(THIS) PURE;                                                                     \
  STDMETHOD(CreateGroup)                                                                           \
  (THIS_ LPDPID lpidGroup, LPDPNAME lpGroupName, LPVOID lpData, DWORD dwDataSize, DWORD dwFlags)   \
      PURE;                                                                                        \
  STDMETHOD(CreatePlayer)                                                                          \
  (THIS_ LPDPID lpidPlayer, LPDPNAME lpPlayerName, HANDLE hEvent, LPVOID lpData, DWORD dwDataSize, \
   DWORD dwFlags) PURE;                                                                            \
  STDMETHOD(DeletePlayerFromGroup)(THIS_ DPID idGroup, DPID idPlayer) PURE;                        \
  STDMETHOD(DestroyGroup)(THIS_ DPID idGroup) PURE;                                                \
  STDMETHOD(DestroyPlayer)(THIS_ DPID idPlayer) PURE;                                              \
  STDMETHOD(EnumGroupPlayers)                                                                      \
  (THIS_ DPID idGroup, LPGUID lpguidInstance, LPDPENUMPLAYERSCALLBACK2 lpEnumPlayersCallback2,     \
   LPVOID lpContext, DWORD dwFlags) PURE;                                                          \
  STDMETHOD(EnumGroups)                                                                            \
  (THIS_ LPGUID lpguidInstance, LPDPENUMPLAYERSCALLBACK2 lpEnumPlayersCallback2, LPVOID lpContext, \
   DWORD dwFlags) PURE;                                                                            \
  STDMETHOD(EnumPlayers)                                                                           \
  (THIS_ LPGUID lpguidInstance, LPDPENUMPLAYERSCALLBACK2 lpEnumPlayersCallback2, LPVOID lpContext, \
   DWORD dwFlags) PURE;                                                                            \
  STDMETHOD(EnumSessions)                                                                          \
  (THIS_ LPDPSESSIONDESC2 lpsd, DWORD dwTimeout,                                                   \
   LPDPENUMSESSIONSCALLBACK2 lpEnumSessionsCallback2, LPVOID lpContext, DWORD dwFlags) PURE;       \
  STDMETHOD(GetCaps)(THIS_ LPDPCAPS lpDPCaps, DWORD dwFlags) PURE;                                 \
  STDMETHOD(GetGroupData)                                                                          \
  (THIS_ DPID idGroup, LPVOID lpData, LPDWORD lpdwDataSize, DWORD dwFlags) PURE;                   \
  STDMETHOD(GetGroupName)(THIS_ DPID idGroup, LPVOID lpData, LPDWORD lpdwDataSize) PURE;           \
  STDMETHOD(GetMessageCount)(THIS_ DPID idPlayer, LPDWORD lpdwCount) PURE;                         \
  STDMETHOD(GetPlayerAddress)(THIS_ DPID idPlayer, LPVOID lpData, LPDWORD lpdwDataSize) PURE;      \
  STDMETHOD(GetPlayerCaps)(THIS_ DPID idPlayer, LPDPCAPS lpPlayerCaps, DWORD dwFlags) PURE;        \
  STDMETHOD(GetPlayerData)                                                                         \
  (THIS_ DPID idPlayer, LPVOID lpData, LPDWORD lpdwDataSize, DWORD dwFlags) PURE;                  \
  STDMETHOD(GetPlayerName)(THIS_ DPID idPlayer, LPVOID lpData, LPDWORD lpdwDataSize) PURE;         \
  STDMETHOD(GetSessionDesc)(THIS_ LPVOID lpData, LPDWORD lpdwDataSize) PURE;                       \
  STDMETHOD(Initialize)(THIS_ LPGUID lpGUID) PURE;                                                 \
  STDMETHOD(Open)(THIS_ LPDPSESSIONDESC2 lpsd, DWORD dwFlags) PURE;                                \
  STDMETHOD(Receive)                                                                               \
  (THIS_ LPDPID lpidFrom, LPDPID lpidTo, DWORD dwFlags, LPVOID lpData, LPDWORD lpdwDataSize) PURE; \
  STDMETHOD(Send)                                                                                  \
  (THIS_ DPID idFrom, DPID idTo, DWORD dwFlags, LPVOID lpData, DWORD dwDataSize) PURE;             \
  STDMETHOD(SetGroupData)                                                                          \
  (THIS_ DPID idGroup, LPVOID lpData, DWORD dwDataSize, DWORD dwFlags) PURE;                       \
  STDMETHOD(SetGroupName)(THIS_ DPID idGroup, LPDPNAME lpGroupName, DWORD dwFlags) PURE;           \
  STDMETHOD(SetPlayerData)                                                                         \
  (THIS_ DPID idPlayer, LPVOID lpData, DWORD dwDataSize, DWORD dwFlags) PURE;                      \
  STDMETHOD(SetPlayerName)(THIS_ DPID idPlayer, LPDPNAME lpPlayerName, DWORD dwFlags) PURE;        \
  STDMETHOD(SetSessionDesc)(THIS_ LPDPSESSIONDESC2 lpSessDesc, DWORD dwFlags) PURE;
#define SGFX_DP3_METHODS                                                                           \
  STDMETHOD(AddGroupToGroup)(THIS_ DPID idParentGroup, DPID idGroup) PURE;                         \
  STDMETHOD(CreateGroupInGroup)                                                                    \
  (THIS_ DPID idParentGroup, LPDPID lpidGroup, LPDPNAME lpGroupName, LPVOID lpData,                \
   DWORD dwDataSize, DWORD dwFlags) PURE;                                                          \
  STDMETHOD(DeleteGroupFromGroup)(THIS_ DPID idParentGroup, DPID idGroup) PURE;                    \
  STDMETHOD(EnumConnections)                                                                       \
  (THIS_ LPCGUID lpguidApplication, LPDPENUMCONNECTIONSCALLBACK lpEnumCallback, LPVOID lpContext,  \
   DWORD dwFlags) PURE;                                                                            \
  STDMETHOD(EnumGroupsInGroup)                                                                     \
  (THIS_ DPID idGroup, LPGUID lpguidInstance, LPDPENUMPLAYERSCALLBACK2 lpEnumCallback,             \
   LPVOID lpContext, DWORD dwFlags) PURE;                                                          \
  STDMETHOD(GetGroupConnectionSettings)                                                            \
  (THIS_ DWORD dwFlags, DPID idGroup, LPVOID lpData, LPDWORD lpdwDataSize) PURE;                   \
  STDMETHOD(InitializeConnection)(THIS_ LPVOID lpConnection, DWORD dwFlags) PURE;                  \
  STDMETHOD(SecureOpen)                                                                            \
  (THIS_ LPCDPSESSIONDESC2 lpsd, DWORD dwFlags, LPCDPSECURITYDESC lpSecurity,                      \
   LPCDPCREDENTIALS lpCredentials) PURE;                                                           \
  STDMETHOD(SendChatMessage)                                                                       \
  (THIS_ DPID idFrom, DPID idTo, DWORD dwFlags, LPDPCHAT lpChatMessage) PURE;                      \
  STDMETHOD(SetGroupConnectionSettings)                                                            \
  (THIS_ DWORD dwFlags, DPID idGroup, LPDPLCONNECTION lpConnection) PURE;                          \
  STDMETHOD(StartSession)(THIS_ DWORD dwFlags, DPID idGroup) PURE;                                 \
  STDMETHOD(GetGroupFlags)(THIS_ DPID idGroup, LPDWORD lpdwFlags) PURE;                            \
  STDMETHOD(GetGroupParent)(THIS_ DPID idGroup, LPDPID lpidParent) PURE;                           \
  STDMETHOD(GetPlayerAccount)                                                                      \
  (THIS_ DPID idPlayer, DWORD dwFlags, LPVOID lpData, LPDWORD lpdwDataSize) PURE;                  \
  STDMETHOD(GetPlayerFlags)(THIS_ DPID idPlayer, LPDWORD lpdwFlags) PURE;
#define SGFX_DP4_METHODS                                                                           \
  STDMETHOD(GetGroupOwner)(THIS_ DPID idGroup, LPDPID lpidOwner) PURE;                             \
  STDMETHOD(SetGroupOwner)(THIS_ DPID idGroup, DPID idOwner) PURE;                                 \
  STDMETHOD(SendEx)                                                                                \
  (THIS_ DPID idFrom, DPID idTo, DWORD dwFlags, LPVOID lpData, DWORD dwDataSize, DWORD dwPriority, \
   DWORD dwTimeout, LPVOID lpContext, LPDWORD lpdwMsgID) PURE;                                     \
  STDMETHOD(GetMessageQueue)                                                                       \
  (THIS_ DPID idFrom, DPID idTo, DWORD dwFlags, LPDWORD lpdwNumMsgs, LPDWORD lpdwNumBytes) PURE;   \
  STDMETHOD(CancelMessage)(THIS_ DWORD dwMsgID, DWORD dwFlags) PURE;                               \
  STDMETHOD(CancelPriority)(THIS_ DWORD dwMinPriority, DWORD dwMaxPriority, DWORD dwFlags) PURE;

DECLARE_INTERFACE_(IDirectPlay4, IUnknown){SGFX_DP2_METHODS SGFX_DP3_METHODS SGFX_DP4_METHODS};
#undef INTERFACE
typedef struct IDirectPlay4Vtbl IDirectPlay2Vtbl, IDirectPlay3Vtbl;

/* The macros of the methods. */
#define IDirectPlay_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay_AddPlayerToGroup(p, a, b) (p)->lpVtbl->AddPlayerToGroup(p, a, b)
#define IDirectPlay_Close(p) (p)->lpVtbl->Close(p)
#define IDirectPlay_CreatePlayer(p, a, b, c, d) (p)->lpVtbl->CreatePlayer(p, a, b, c, d)
#define IDirectPlay_CreateGroup(p, a, b, c) (p)->lpVtbl->CreateGroup(p, a, b, c)
#define IDirectPlay_DeletePlayerFromGroup(p, a, b) (p)->lpVtbl->DeletePlayerFromGroup(p, a, b)
#define IDirectPlay_DestroyPlayer(p, a) (p)->lpVtbl->DestroyPlayer(p, a)
#define IDirectPlay_DestroyGroup(p, a) (p)->lpVtbl->DestroyGroup(p, a)
#define IDirectPlay_EnableNewPlayers(p, a) (p)->lpVtbl->EnableNewPlayers(p, a)
#define IDirectPlay_EnumGroupPlayers(p, a, b, c, d) (p)->lpVtbl->EnumGroupPlayers(p, a, b, c, d)
#define IDirectPlay_EnumGroups(p, a, b, c, d) (p)->lpVtbl->EnumGroups(p, a, b, c, d)
#define IDirectPlay_EnumPlayers(p, a, b, c, d) (p)->lpVtbl->EnumPlayers(p, a, b, c, d)
#define IDirectPlay_EnumSessions(p, a, b, c, d, e) (p)->lpVtbl->EnumSessions(p, a, b, c, d, e)
#define IDirectPlay_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectPlay_GetMessageCount(p, a, b) (p)->lpVtbl->GetMessageCount(p, a, b)
#define IDirectPlay_GetPlayerCaps(p, a, b) (p)->lpVtbl->GetPlayerCaps(p, a, b)
#define IDirectPlay_GetPlayerName(p, a, b, c, d, e) (p)->lpVtbl->GetPlayerName(p, a, b, c, d, e)
#define IDirectPlay_Initialize(p, a) (p)->lpVtbl->Initialize(p, a)
#define IDirectPlay_Open(p, a) (p)->lpVtbl->Open(p, a)
#define IDirectPlay_Receive(p, a, b, c, d, e) (p)->lpVtbl->Receive(p, a, b, c, d, e)
#define IDirectPlay_SaveSession(p, a) (p)->lpVtbl->SaveSession(p, a)
#define IDirectPlay_Send(p, a, b, c, d, e) (p)->lpVtbl->Send(p, a, b, c, d, e)
#define IDirectPlay_SetPlayerName(p, a, b, c) (p)->lpVtbl->SetPlayerName(p, a, b, c)

#define IDirectPlay2_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay2_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay2_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay2_AddPlayerToGroup(p, a, b) (p)->lpVtbl->AddPlayerToGroup(p, a, b)
#define IDirectPlay2_Close(p) (p)->lpVtbl->Close(p)
#define IDirectPlay2_CreateGroup(p, a, b, c, d, e) (p)->lpVtbl->CreateGroup(p, a, b, c, d, e)
#define IDirectPlay2_CreatePlayer(p, a, b, c, d, e, f)                                             \
  (p)->lpVtbl->CreatePlayer(p, a, b, c, d, e, f)
#define IDirectPlay2_DeletePlayerFromGroup(p, a, b) (p)->lpVtbl->DeletePlayerFromGroup(p, a, b)
#define IDirectPlay2_DestroyGroup(p, a) (p)->lpVtbl->DestroyGroup(p, a)
#define IDirectPlay2_DestroyPlayer(p, a) (p)->lpVtbl->DestroyPlayer(p, a)
#define IDirectPlay2_EnumGroupPlayers(p, a, b, c, d, e)                                            \
  (p)->lpVtbl->EnumGroupPlayers(p, a, b, c, d, e)
#define IDirectPlay2_EnumGroups(p, a, b, c, d) (p)->lpVtbl->EnumGroups(p, a, b, c, d)
#define IDirectPlay2_EnumPlayers(p, a, b, c, d) (p)->lpVtbl->EnumPlayers(p, a, b, c, d)
#define IDirectPlay2_EnumSessions(p, a, b, c, d, e) (p)->lpVtbl->EnumSessions(p, a, b, c, d, e)
#define IDirectPlay2_GetCaps(p, a, b) (p)->lpVtbl->GetCaps(p, a, b)
#define IDirectPlay2_GetGroupData(p, a, b, c, d) (p)->lpVtbl->GetGroupData(p, a, b, c, d)
#define IDirectPlay2_GetGroupName(p, a, b, c) (p)->lpVtbl->GetGroupName(p, a, b, c)
#define IDirectPlay2_GetMessageCount(p, a, b) (p)->lpVtbl->GetMessageCount(p, a, b)
#define IDirectPlay2_GetPlayerAddress(p, a, b, c) (p)->lpVtbl->GetPlayerAddress(p, a, b, c)
#define IDirectPlay2_GetPlayerCaps(p, a, b, c) (p)->lpVtbl->GetPlayerCaps(p, a, b, c)
#define IDirectPlay2_GetPlayerData(p, a, b, c, d) (p)->lpVtbl->GetPlayerData(p, a, b, c, d)
#define IDirectPlay2_GetPlayerName(p, a, b, c) (p)->lpVtbl->GetPlayerName(p, a, b, c)
#define IDirectPlay2_GetSessionDesc(p, a, b) (p)->lpVtbl->GetSessionDesc(p, a, b)
#define IDirectPlay2_Initialize(p, a) (p)->lpVtbl->Initialize(p, a)
#define IDirectPlay2_Open(p, a, b) (p)->lpVtbl->Open(p, a, b)
#define IDirectPlay2_Receive(p, a, b, c, d, e) (p)->lpVtbl->Receive(p, a, b, c, d, e)
#define IDirectPlay2_Send(p, a, b, c, d, e) (p)->lpVtbl->Send(p, a, b, c, d, e)
#define IDirectPlay2_SetGroupData(p, a, b, c, d) (p)->lpVtbl->SetGroupData(p, a, b, c, d)
#define IDirectPlay2_SetGroupName(p, a, b, c) (p)->lpVtbl->SetGroupName(p, a, b, c)
#define IDirectPlay2_SetPlayerData(p, a, b, c, d) (p)->lpVtbl->SetPlayerData(p, a, b, c, d)
#define IDirectPlay2_SetPlayerName(p, a, b, c) (p)->lpVtbl->SetPlayerName(p, a, b, c)
#define IDirectPlay2_SetSessionDesc(p, a, b) (p)->lpVtbl->SetSessionDesc(p, a, b)

#define IDirectPlay3_QueryInterface IDirectPlay2_QueryInterface
#define IDirectPlay3_AddRef IDirectPlay2_AddRef
#define IDirectPlay3_Release IDirectPlay2_Release
#define IDirectPlay3_AddPlayerToGroup IDirectPlay2_AddPlayerToGroup
#define IDirectPlay3_Close IDirectPlay2_Close
#define IDirectPlay3_CreateGroup IDirectPlay2_CreateGroup
#define IDirectPlay3_CreatePlayer IDirectPlay2_CreatePlayer
#define IDirectPlay3_DeletePlayerFromGroup IDirectPlay2_DeletePlayerFromGroup
#define IDirectPlay3_DestroyGroup IDirectPlay2_DestroyGroup
#define IDirectPlay3_DestroyPlayer IDirectPlay2_DestroyPlayer
#define IDirectPlay3_EnumGroupPlayers IDirectPlay2_EnumGroupPlayers
#define IDirectPlay3_EnumGroups IDirectPlay2_EnumGroups
#define IDirectPlay3_EnumPlayers IDirectPlay2_EnumPlayers
#define IDirectPlay3_EnumSessions IDirectPlay2_EnumSessions
#define IDirectPlay3_GetCaps IDirectPlay2_GetCaps
#define IDirectPlay3_GetGroupData IDirectPlay2_GetGroupData
#define IDirectPlay3_GetGroupName IDirectPlay2_GetGroupName
#define IDirectPlay3_GetMessageCount IDirectPlay2_GetMessageCount
#define IDirectPlay3_GetPlayerAddress IDirectPlay2_GetPlayerAddress
#define IDirectPlay3_GetPlayerCaps IDirectPlay2_GetPlayerCaps
#define IDirectPlay3_GetPlayerData IDirectPlay2_GetPlayerData
#define IDirectPlay3_GetPlayerName IDirectPlay2_GetPlayerName
#define IDirectPlay3_GetSessionDesc IDirectPlay2_GetSessionDesc
#define IDirectPlay3_Initialize IDirectPlay2_Initialize
#define IDirectPlay3_Open IDirectPlay2_Open
#define IDirectPlay3_Receive IDirectPlay2_Receive
#define IDirectPlay3_Send IDirectPlay2_Send
#define IDirectPlay3_SetGroupData IDirectPlay2_SetGroupData
#define IDirectPlay3_SetGroupName IDirectPlay2_SetGroupName
#define IDirectPlay3_SetPlayerData IDirectPlay2_SetPlayerData
#define IDirectPlay3_SetPlayerName IDirectPlay2_SetPlayerName
#define IDirectPlay3_SetSessionDesc IDirectPlay2_SetSessionDesc
#define IDirectPlay3_AddGroupToGroup(p, a, b) (p)->lpVtbl->AddGroupToGroup(p, a, b)
#define IDirectPlay3_CreateGroupInGroup(p, a, b, c, d, e, f)                                       \
  (p)->lpVtbl->CreateGroupInGroup(p, a, b, c, d, e, f)
#define IDirectPlay3_DeleteGroupFromGroup(p, a, b) (p)->lpVtbl->DeleteGroupFromGroup(p, a, b)
#define IDirectPlay3_EnumConnections(p, a, b, c, d) (p)->lpVtbl->EnumConnections(p, a, b, c, d)
#define IDirectPlay3_EnumGroupsInGroup(p, a, b, c, d, e)                                           \
  (p)->lpVtbl->EnumGroupsInGroup(p, a, b, c, d, e)
#define IDirectPlay3_GetGroupConnectionSettings(p, a, b, c, d)                                     \
  (p)->lpVtbl->GetGroupConnectionSettings(p, a, b, c, d)
#define IDirectPlay3_InitializeConnection(p, a, b) (p)->lpVtbl->InitializeConnection(p, a, b)
#define IDirectPlay3_SecureOpen(p, a, b, c, d) (p)->lpVtbl->SecureOpen(p, a, b, c, d)
#define IDirectPlay3_SendChatMessage(p, a, b, c, d) (p)->lpVtbl->SendChatMessage(p, a, b, c, d)
#define IDirectPlay3_SetGroupConnectionSettings(p, a, b, c)                                        \
  (p)->lpVtbl->SetGroupConnectionSettings(p, a, b, c)
#define IDirectPlay3_StartSession(p, a, b) (p)->lpVtbl->StartSession(p, a, b)
#define IDirectPlay3_GetGroupFlags(p, a, b) (p)->lpVtbl->GetGroupFlags(p, a, b)
#define IDirectPlay3_GetGroupParent(p, a, b) (p)->lpVtbl->GetGroupParent(p, a, b)
#define IDirectPlay3_GetPlayerAccount(p, a, b, c, d) (p)->lpVtbl->GetPlayerAccount(p, a, b, c, d)
#define IDirectPlay3_GetPlayerFlags(p, a, b) (p)->lpVtbl->GetPlayerFlags(p, a, b)

#define IDirectPlay4_QueryInterface IDirectPlay2_QueryInterface
#define IDirectPlay4_AddRef IDirectPlay2_AddRef
#define IDirectPlay4_Release IDirectPlay2_Release
#define IDirectPlay4_AddPlayerToGroup IDirectPlay2_AddPlayerToGroup
#define IDirectPlay4_Close IDirectPlay2_Close
#define IDirectPlay4_CreateGroup IDirectPlay2_CreateGroup
#define IDirectPlay4_CreatePlayer IDirectPlay2_CreatePlayer
#define IDirectPlay4_DeletePlayerFromGroup IDirectPlay2_DeletePlayerFromGroup
#define IDirectPlay4_DestroyGroup IDirectPlay2_DestroyGroup
#define IDirectPlay4_DestroyPlayer IDirectPlay2_DestroyPlayer
#define IDirectPlay4_EnumGroupPlayers IDirectPlay2_EnumGroupPlayers
#define IDirectPlay4_EnumGroups IDirectPlay2_EnumGroups
#define IDirectPlay4_EnumPlayers IDirectPlay2_EnumPlayers
#define IDirectPlay4_EnumSessions IDirectPlay2_EnumSessions
#define IDirectPlay4_GetCaps IDirectPlay2_GetCaps
#define IDirectPlay4_GetGroupData IDirectPlay2_GetGroupData
#define IDirectPlay4_GetGroupName IDirectPlay2_GetGroupName
#define IDirectPlay4_GetMessageCount IDirectPlay2_GetMessageCount
#define IDirectPlay4_GetPlayerAddress IDirectPlay2_GetPlayerAddress
#define IDirectPlay4_GetPlayerCaps IDirectPlay2_GetPlayerCaps
#define IDirectPlay4_GetPlayerData IDirectPlay2_GetPlayerData
#define IDirectPlay4_GetPlayerName IDirectPlay2_GetPlayerName
#define IDirectPlay4_GetSessionDesc IDirectPlay2_GetSessionDesc
#define IDirectPlay4_Initialize IDirectPlay2_Initialize
#define IDirectPlay4_Open IDirectPlay2_Open
#define IDirectPlay4_Receive IDirectPlay2_Receive
#define IDirectPlay4_Send IDirectPlay2_Send
#define IDirectPlay4_SetGroupData IDirectPlay2_SetGroupData
#define IDirectPlay4_SetGroupName IDirectPlay2_SetGroupName
#define IDirectPlay4_SetPlayerData IDirectPlay2_SetPlayerData
#define IDirectPlay4_SetPlayerName IDirectPlay2_SetPlayerName
#define IDirectPlay4_SetSessionDesc IDirectPlay2_SetSessionDesc
#define IDirectPlay4_AddGroupToGroup IDirectPlay3_AddGroupToGroup
#define IDirectPlay4_CreateGroupInGroup IDirectPlay3_CreateGroupInGroup
#define IDirectPlay4_DeleteGroupFromGroup IDirectPlay3_DeleteGroupFromGroup
#define IDirectPlay4_EnumConnections IDirectPlay3_EnumConnections
#define IDirectPlay4_EnumGroupsInGroup IDirectPlay3_EnumGroupsInGroup
#define IDirectPlay4_GetGroupConnectionSettings IDirectPlay3_GetGroupConnectionSettings
#define IDirectPlay4_InitializeConnection IDirectPlay3_InitializeConnection
#define IDirectPlay4_SecureOpen IDirectPlay3_SecureOpen
#define IDirectPlay4_SendChatMessage IDirectPlay3_SendChatMessage
#define IDirectPlay4_SetGroupConnectionSettings IDirectPlay3_SetGroupConnectionSettings
#define IDirectPlay4_StartSession IDirectPlay3_StartSession
#define IDirectPlay4_GetGroupFlags IDirectPlay3_GetGroupFlags
#define IDirectPlay4_GetGroupParent IDirectPlay3_GetGroupParent
#define IDirectPlay4_GetPlayerAccount IDirectPlay3_GetPlayerAccount
#define IDirectPlay4_GetPlayerFlags IDirectPlay3_GetPlayerFlags
#define IDirectPlay4_GetGroupOwner(p, a, b) (p)->lpVtbl->GetGroupOwner(p, a, b)
#define IDirectPlay4_SetGroupOwner(p, a, b) (p)->lpVtbl->SetGroupOwner(p, a, b)
#define IDirectPlay4_SendEx(p, a, b, c, d, e, f, g, h, i)                                          \
  (p)->lpVtbl->SendEx(p, a, b, c, d, e, f, g, h, i)
#define IDirectPlay4_GetMessageQueue(p, a, b, c, d, e)                                             \
  (p)->lpVtbl->GetMessageQueue(p, a, b, c, d, e)
#define IDirectPlay4_CancelMessage(p, a, b) (p)->lpVtbl->CancelMessage(p, a, b)
#define IDirectPlay4_CancelPriority(p, a, b, c) (p)->lpVtbl->CancelPriority(p, a, b, c)

/* Makes a DirectPlay object. lpGUIDSP is a service provider of
 * DirectPlayEnumerate, or NULL (then call InitializeConnection of
 * IDirectPlay3 or IDirectPlay4). The object gives IDirectPlay; call
 * QueryInterface for IDirectPlay2A, IDirectPlay3A or IDirectPlay4A. */
HRESULT WINAPI DirectPlayCreate(LPGUID lpGUIDSP, LPDIRECTPLAY FAR *lplpDP, IUnknown FAR *pUnk);
/* Calls lpEnumDPCallback for each service provider. */
HRESULT WINAPI DirectPlayEnumerateA(LPDPENUMDPCALLBACKA lpEnumDPCallback, LPVOID lpContext);
/* The Unicode version of DirectPlayEnumerateA. */
HRESULT WINAPI DirectPlayEnumerateW(LPDPENUMDPCALLBACK lpEnumDPCallback, LPVOID lpContext);
#ifdef UNICODE
#define DirectPlayEnumerate DirectPlayEnumerateW
#else
#define DirectPlayEnumerate DirectPlayEnumerateA
#endif

#ifdef __cplusplus
}
#endif

#endif /* __DPLAY_INCLUDED__ */
