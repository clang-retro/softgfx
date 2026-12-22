/* dplay8.h - DirectPlay 8, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectPlay 8 API reference.
 * It has the types, the constants, the error codes, the messages and
 * the interfaces IDirectPlay8Peer, IDirectPlay8Client,
 * IDirectPlay8Server and IDirectPlay8ThreadPool (DirectX 9).
 *
 * Make an object with DirectPlay8Create. A program gets the events in
 * its message handler (PFNDPNMESSAGEHANDLER).
 *
 * The network protocol of softgfx is not the protocol of the DirectPlay
 * of Windows. Only softgfx programs can play together. See
 * docs/directplay8.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DIRECTPLAY8_H__
#define __DIRECTPLAY8_H__

#include "dpaddr.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The classes and the interfaces. */
DEFINE_GUID(CLSID_DirectPlay8Client, 0x743F1DC6, 0x5ABA, 0x429F, 0x8B, 0xDF, 0xC5, 0x4D, 0x03, 0x25,
            0x3D, 0xC2);
DEFINE_GUID(CLSID_DirectPlay8Server, 0xDA825E1B, 0x6830, 0x43D7, 0x83, 0x5D, 0x0B, 0x5A, 0xD8, 0x29,
            0x56, 0xA2);
DEFINE_GUID(CLSID_DirectPlay8Peer, 0x286F484D, 0x375E, 0x4458, 0xA2, 0x72, 0xB1, 0x38, 0xE2, 0xF8,
            0x0A, 0x6A);
DEFINE_GUID(CLSID_DirectPlay8ThreadPool, 0xFC47060E, 0x6153, 0x4B34, 0xB9, 0x75, 0x8E, 0x41, 0x21,
            0xEB, 0x7F, 0x3C);
DEFINE_GUID(IID_IDirectPlay8Client, 0x5102DACD, 0x241B, 0x11D3, 0xAE, 0xA7, 0x00, 0x60, 0x97, 0xB0,
            0x14, 0x11);
DEFINE_GUID(IID_IDirectPlay8Server, 0x5102DACE, 0x241B, 0x11D3, 0xAE, 0xA7, 0x00, 0x60, 0x97, 0xB0,
            0x14, 0x11);
DEFINE_GUID(IID_IDirectPlay8Peer, 0x5102DACF, 0x241B, 0x11D3, 0xAE, 0xA7, 0x00, 0x60, 0x97, 0xB0,
            0x14, 0x11);
DEFINE_GUID(IID_IDirectPlay8ThreadPool, 0x0D22EE73, 0x4A46, 0x4A0D, 0x89, 0xB2, 0x04, 0x5B, 0x4D,
            0x66, 0x64, 0x25);

typedef struct IDirectPlay8Peer FAR *LPDIRECTPLAY8PEER;
typedef struct IDirectPlay8Peer FAR *PDIRECTPLAY8PEER;
typedef struct IDirectPlay8Client FAR *LPDIRECTPLAY8CLIENT;
typedef struct IDirectPlay8Client FAR *PDIRECTPLAY8CLIENT;
typedef struct IDirectPlay8Server FAR *LPDIRECTPLAY8SERVER;
typedef struct IDirectPlay8Server FAR *PDIRECTPLAY8SERVER;
typedef struct IDirectPlay8ThreadPool FAR *LPDIRECTPLAY8THREADPOOL;
typedef struct IDirectPlay8ThreadPool FAR *PDIRECTPLAY8THREADPOOL;
struct IDirectPlay8LobbiedApplication;

/* The flags of RegisterLobby. */
#define DPNLOBBY_REGISTER 0x0001
#define DPNLOBBY_UNREGISTER 0x0002

/* Win32 headers have PVOID. */
#if !defined(_WIN32) && !defined(SGFX_PVOID_DEFINED)
#define SGFX_PVOID_DEFINED
typedef void FAR *PVOID;
#endif

/* A player or a group, and a handle of an operation or a buffer. */
typedef DWORD DPNID, FAR *PDPNID;
typedef DWORD DPNHANDLE, FAR *PDPNHANDLE;

/* All the players. */
#define DPNID_ALL_PLAYERS_GROUP 0

/* The message handler of the program. It gives DPN_OK, or
 * DPNSUCCESS_PENDING to keep a receive buffer (ReturnBuffer frees it). */
typedef HRESULT(FAR PASCAL *PFNDPNMESSAGEHANDLER)(PVOID context, DWORD id, PVOID msg);

/* ---- Errors ---- */
#define DPN_OK S_OK
#define DPNSUCCESS_EQUAL MAKE_HRESULT(0, _DPN_FACILITY_CODE, (0x5 + _DPNHRESULT_BASE))
#define DPNSUCCESS_NOPLAYERSINGROUP MAKE_HRESULT(0, _DPN_FACILITY_CODE, (0x8 + _DPNHRESULT_BASE))
#define DPNSUCCESS_NOTEQUAL MAKE_HRESULT(0, _DPN_FACILITY_CODE, (0x0A + _DPNHRESULT_BASE))
#define DPNSUCCESS_PENDING MAKE_HRESULT(0, _DPN_FACILITY_CODE, (0x0E + _DPNHRESULT_BASE))
#define DPNERR_ABORTED MAKE_DPNHRESULT(0x30)
#define DPNERR_ADDRESSING MAKE_DPNHRESULT(0x40)
#define DPNERR_ALREADYCLOSING MAKE_DPNHRESULT(0x50)
#define DPNERR_ALREADYCONNECTED MAKE_DPNHRESULT(0x60)
#define DPNERR_ALREADYDISCONNECTING MAKE_DPNHRESULT(0x70)
#define DPNERR_ALREADYINITIALIZED MAKE_DPNHRESULT(0x80)
#define DPNERR_ALREADYREGISTERED MAKE_DPNHRESULT(0x90)
#define DPNERR_BUFFERTOOSMALL MAKE_DPNHRESULT(0x100)
#define DPNERR_CANNOTCANCEL MAKE_DPNHRESULT(0x110)
#define DPNERR_CANTCREATEGROUP MAKE_DPNHRESULT(0x120)
#define DPNERR_CANTCREATEPLAYER MAKE_DPNHRESULT(0x130)
#define DPNERR_CANTLAUNCHAPPLICATION MAKE_DPNHRESULT(0x140)
#define DPNERR_CONNECTING MAKE_DPNHRESULT(0x150)
#define DPNERR_CONNECTIONLOST MAKE_DPNHRESULT(0x160)
#define DPNERR_CONVERSION MAKE_DPNHRESULT(0x170)
#define DPNERR_DATATOOLARGE MAKE_DPNHRESULT(0x175)
#define DPNERR_DOESNOTEXIST MAKE_DPNHRESULT(0x180)
#define DPNERR_DPNSVRNOTAVAILABLE MAKE_DPNHRESULT(0x185)
#define DPNERR_DUPLICATECOMMAND MAKE_DPNHRESULT(0x190)
#define DPNERR_ENDPOINTNOTRECEIVING MAKE_DPNHRESULT(0x200)
#define DPNERR_ENUMQUERYTOOLARGE MAKE_DPNHRESULT(0x210)
#define DPNERR_ENUMRESPONSETOOLARGE MAKE_DPNHRESULT(0x220)
#define DPNERR_EXCEPTION MAKE_DPNHRESULT(0x230)
#define DPNERR_GROUPNOTEMPTY MAKE_DPNHRESULT(0x240)
#define DPNERR_HOSTING MAKE_DPNHRESULT(0x250)
#define DPNERR_HOSTREJECTEDCONNECTION MAKE_DPNHRESULT(0x260)
#define DPNERR_HOSTTERMINATEDSESSION MAKE_DPNHRESULT(0x270)
#define DPNERR_INCOMPLETEADDRESS MAKE_DPNHRESULT(0x280)
#define DPNERR_INVALIDADDRESSFORMAT MAKE_DPNHRESULT(0x290)
#define DPNERR_INVALIDAPPLICATION MAKE_DPNHRESULT(0x300)
#define DPNERR_INVALIDCOMMAND MAKE_DPNHRESULT(0x310)
#define DPNERR_INVALIDDEVICEADDRESS MAKE_DPNHRESULT(0x320)
#define DPNERR_INVALIDENDPOINT MAKE_DPNHRESULT(0x330)
#define DPNERR_INVALIDFLAGS MAKE_DPNHRESULT(0x340)
#define DPNERR_INVALIDGROUP MAKE_DPNHRESULT(0x350)
#define DPNERR_INVALIDHANDLE MAKE_DPNHRESULT(0x360)
#define DPNERR_INVALIDHOSTADDRESS MAKE_DPNHRESULT(0x370)
#define DPNERR_INVALIDINSTANCE MAKE_DPNHRESULT(0x380)
#define DPNERR_INVALIDINTERFACE MAKE_DPNHRESULT(0x390)
#define DPNERR_INVALIDOBJECT MAKE_DPNHRESULT(0x400)
#define DPNERR_INVALIDPASSWORD MAKE_DPNHRESULT(0x410)
#define DPNERR_INVALIDPLAYER MAKE_DPNHRESULT(0x420)
#define DPNERR_INVALIDPRIORITY MAKE_DPNHRESULT(0x430)
#define DPNERR_INVALIDSTRING MAKE_DPNHRESULT(0x440)
#define DPNERR_INVALIDURL MAKE_DPNHRESULT(0x450)
#define DPNERR_INVALIDVERSION MAKE_DPNHRESULT(0x460)
#define DPNERR_NOCAPS MAKE_DPNHRESULT(0x470)
#define DPNERR_NOCONNECTION MAKE_DPNHRESULT(0x480)
#define DPNERR_NOHOSTPLAYER MAKE_DPNHRESULT(0x490)
#define DPNERR_NOMOREADDRESSCOMPONENTS MAKE_DPNHRESULT(0x500)
#define DPNERR_NORESPONSE MAKE_DPNHRESULT(0x510)
#define DPNERR_NOTALLOWED MAKE_DPNHRESULT(0x520)
#define DPNERR_NOTHOST MAKE_DPNHRESULT(0x530)
#define DPNERR_NOTREADY MAKE_DPNHRESULT(0x540)
#define DPNERR_NOTREGISTERED MAKE_DPNHRESULT(0x550)
#define DPNERR_PLAYERALREADYINGROUP MAKE_DPNHRESULT(0x560)
#define DPNERR_PLAYERLOST MAKE_DPNHRESULT(0x570)
#define DPNERR_PLAYERNOTINGROUP MAKE_DPNHRESULT(0x580)
#define DPNERR_PLAYERNOTREACHABLE MAKE_DPNHRESULT(0x590)
#define DPNERR_SENDTOOLARGE MAKE_DPNHRESULT(0x600)
#define DPNERR_SESSIONFULL MAKE_DPNHRESULT(0x610)
#define DPNERR_TABLEFULL MAKE_DPNHRESULT(0x620)
#define DPNERR_TIMEDOUT MAKE_DPNHRESULT(0x630)
#define DPNERR_UNINITIALIZED MAKE_DPNHRESULT(0x640)
#define DPNERR_USERCANCEL MAKE_DPNHRESULT(0x650)
#define DPNERR_GENERIC E_FAIL
#define DPNERR_INVALIDPARAM E_INVALIDARG
#define DPNERR_INVALIDPOINTER E_POINTER
#define DPNERR_NOINTERFACE E_NOINTERFACE
#define DPNERR_OUTOFMEMORY E_OUTOFMEMORY
#define DPNERR_PENDING DPNSUCCESS_PENDING
#define DPNERR_UNSUPPORTED E_NOTIMPL

/* ---- Message IDs ---- */
#define DPN_MSGID_OFFSET 0xFFFF0000UL
#define DPN_MSGID_ADD_PLAYER_TO_GROUP (DPN_MSGID_OFFSET | 0x0001)
#define DPN_MSGID_APPLICATION_DESC (DPN_MSGID_OFFSET | 0x0002)
#define DPN_MSGID_ASYNC_OP_COMPLETE (DPN_MSGID_OFFSET | 0x0003)
#define DPN_MSGID_CLIENT_INFO (DPN_MSGID_OFFSET | 0x0004)
#define DPN_MSGID_CONNECT_COMPLETE (DPN_MSGID_OFFSET | 0x0005)
#define DPN_MSGID_CREATE_GROUP (DPN_MSGID_OFFSET | 0x0006)
#define DPN_MSGID_CREATE_PLAYER (DPN_MSGID_OFFSET | 0x0007)
#define DPN_MSGID_DESTROY_GROUP (DPN_MSGID_OFFSET | 0x0008)
#define DPN_MSGID_DESTROY_PLAYER (DPN_MSGID_OFFSET | 0x0009)
#define DPN_MSGID_ENUM_HOSTS_QUERY (DPN_MSGID_OFFSET | 0x000A)
#define DPN_MSGID_ENUM_HOSTS_RESPONSE (DPN_MSGID_OFFSET | 0x000B)
#define DPN_MSGID_GROUP_INFO (DPN_MSGID_OFFSET | 0x000C)
#define DPN_MSGID_HOST_MIGRATE (DPN_MSGID_OFFSET | 0x000D)
#define DPN_MSGID_INDICATE_CONNECT (DPN_MSGID_OFFSET | 0x000E)
#define DPN_MSGID_INDICATED_CONNECT_ABORTED (DPN_MSGID_OFFSET | 0x000F)
#define DPN_MSGID_PEER_INFO (DPN_MSGID_OFFSET | 0x0010)
#define DPN_MSGID_RECEIVE (DPN_MSGID_OFFSET | 0x0011)
#define DPN_MSGID_REMOVE_PLAYER_FROM_GROUP (DPN_MSGID_OFFSET | 0x0012)
#define DPN_MSGID_RETURN_BUFFER (DPN_MSGID_OFFSET | 0x0013)
#define DPN_MSGID_SEND_COMPLETE (DPN_MSGID_OFFSET | 0x0014)
#define DPN_MSGID_SERVER_INFO (DPN_MSGID_OFFSET | 0x0015)
#define DPN_MSGID_TERMINATE_SESSION (DPN_MSGID_OFFSET | 0x0016)
#define DPN_MSGID_CREATE_THREAD (DPN_MSGID_OFFSET | 0x0017)
#define DPN_MSGID_DESTROY_THREAD (DPN_MSGID_OFFSET | 0x0018)
#define DPN_MSGID_NAT_RESOLVER_QUERY (DPN_MSGID_OFFSET | 0x0101)

/* ---- Flags ---- */
/* Each method with a _SYNC flag waits for the end of the operation. */
#define DPNOP_SYNC 0x80000000UL

#define DPNSEND_SYNC DPNOP_SYNC
#define DPNSEND_NOCOPY 0x0001
#define DPNSEND_NOCOMPLETE 0x0002
#define DPNSEND_COMPLETEONPROCESS 0x0004
#define DPNSEND_GUARANTEED 0x0008
#define DPNSEND_NONSEQUENTIAL 0x0010
#define DPNSEND_NOLOOPBACK 0x0020
#define DPNSEND_PRIORITY_LOW 0x0040
#define DPNSEND_PRIORITY_HIGH 0x0080
#define DPNSEND_COALESCE 0x0100

#define DPNRECEIVE_GUARANTEED 0x0001
#define DPNRECEIVE_COALESCED 0x0002

#define DPNENUMHOSTS_SYNC DPNOP_SYNC
#define DPNENUMHOSTS_OKTOQUERYFORADDRESSING 0x0001
#define DPNENUMHOSTS_NOBROADCASTFALLBACK 0x0002
#define DPNCONNECT_SYNC DPNOP_SYNC
#define DPNCONNECT_OKTOQUERYFORADDRESSING 0x0001
#define DPNHOST_OKTOQUERYFORADDRESSING 0x0001

#define DPNCANCEL_CONNECT 0x0001
#define DPNCANCEL_ENUM 0x0002
#define DPNCANCEL_SEND 0x0004
#define DPNCANCEL_ALL_OPERATIONS 0x8000
#define DPNCANCEL_PLAYER_SENDS 0x80000000UL
#define DPNCANCEL_PLAYER_SENDS_PRIORITY_HIGH (DPNCANCEL_PLAYER_SENDS | 0x00010000UL)
#define DPNCANCEL_PLAYER_SENDS_PRIORITY_NORMAL (DPNCANCEL_PLAYER_SENDS | 0x00020000UL)
#define DPNCANCEL_PLAYER_SENDS_PRIORITY_LOW (DPNCANCEL_PLAYER_SENDS | 0x00040000UL)

#define DPNCLOSE_IMMEDIATE 0x0001

#define DPNCREATEGROUP_SYNC DPNOP_SYNC
#define DPNDESTROYGROUP_SYNC DPNOP_SYNC
#define DPNADDPLAYERTOGROUP_SYNC DPNOP_SYNC
#define DPNREMOVEPLAYERFROMGROUP_SYNC DPNOP_SYNC
#define DPNSETGROUPINFO_SYNC DPNOP_SYNC
#define DPNSETPEERINFO_SYNC DPNOP_SYNC
#define DPNSETCLIENTINFO_SYNC DPNOP_SYNC
#define DPNSETSERVERINFO_SYNC DPNOP_SYNC

#define DPNENUM_PLAYERS 0x0001
#define DPNENUM_GROUPS 0x0010
#define DPNENUMSERVICEPROVIDERS_ALL 0x0001
#define DPNGETSENDQUEUEINFO_PRIORITY_NORMAL 0x0001
#define DPNGETSENDQUEUEINFO_PRIORITY_HIGH 0x0002
#define DPNGETSENDQUEUEINFO_PRIORITY_LOW 0x0004
#define DPNGETLOCALHOSTADDRESSES_COMBINED 0x0001

#define DPNINITIALIZE_DISABLEPARAMVAL 0x0001
#define DPNINITIALIZE_HINTLANSESSION 0x0002
#define DPNINITIALIZE_DISABLELINKTUNING 0x0004

/* The flags of DPN_APPLICATION_DESC. */
#define DPNSESSION_CLIENT_SERVER 0x0001
#define DPNSESSION_MIGRATE_HOST 0x0004
#define DPNSESSION_NODPNSVR 0x0040
#define DPNSESSION_REQUIREPASSWORD 0x0080
#define DPNSESSION_NOENUMS 0x0100
#define DPNSESSION_FAST_SIGNED 0x0200
#define DPNSESSION_FULL_SIGNED 0x0400

/* The flags of DPN_PLAYER_INFO and DPN_GROUP_INFO. */
#define DPNINFO_NAME 0x0001
#define DPNINFO_DATA 0x0002
#define DPNPLAYER_LOCAL 0x0002
#define DPNPLAYER_HOST 0x0004
#define DPNGROUP_AUTODESTRUCT 0x0001

/* The reasons of DPN_MSGID_DESTROY_PLAYER and DESTROY_GROUP. */
#define DPNDESTROYPLAYERREASON_NORMAL 0x0001
#define DPNDESTROYPLAYERREASON_CONNECTIONLOST 0x0002
#define DPNDESTROYPLAYERREASON_SESSIONTERMINATED 0x0003
#define DPNDESTROYPLAYERREASON_HOSTDESTROYEDPLAYER 0x0004
#define DPNDESTROYGROUPREASON_NORMAL 0x0001
#define DPNDESTROYGROUPREASON_AUTODESTRUCTED 0x0002
#define DPNDESTROYGROUPREASON_SESSIONTERMINATED 0x0003

/* The flags of DPN_CAPS and DPN_SP_CAPS. */
#define DPNSPCAPS_SUPPORTSDPNSRV 0x0001
#define DPNSPCAPS_SUPPORTSBROADCAST 0x0002
#define DPNSPCAPS_SUPPORTSALLADAPTERS 0x0004
#define DPNSPCAPS_SUPPORTSTHREADPOOL 0x0008
#define DPNSPCAPS_NETWORKSIMULATOR 0x0010
#define DPNSPINFO_NETWORKSIMULATORDEVICE 0x0001
#define DPNSPINFO_DEFAULTDEVICE 0x0002

/* ---- Structures ---- */

/* A part of a message to send. */
typedef struct _BUFFERDESC {
  DWORD dwBufferSize;
  BYTE FAR *pBufferData;
} BUFFERDESC, DPN_BUFFER_DESC, FAR *PBUFFERDESC, FAR *PDPN_BUFFER_DESC;

/* The description of a session. */
typedef struct _DPN_APPLICATION_DESC {
  DWORD dwSize;
  DWORD dwFlags; /* DPNSESSION_ */
  GUID guidInstance;
  GUID guidApplication;
  DWORD dwMaxPlayers; /* 0: no limit */
  DWORD dwCurrentPlayers;
  WCHAR FAR *pwszSessionName;
  WCHAR FAR *pwszPassword;
  PVOID pvReservedData;
  DWORD dwReservedDataSize;
  PVOID pvApplicationReservedData;
  DWORD dwApplicationReservedDataSize;
} DPN_APPLICATION_DESC, FAR *PDPN_APPLICATION_DESC;

typedef struct _DPN_PLAYER_INFO {
  DWORD dwSize;
  DWORD dwInfoFlags; /* DPNINFO_ */
  WCHAR FAR *pwszName;
  PVOID pvData;
  DWORD dwDataSize;
  DWORD dwPlayerFlags; /* DPNPLAYER_ */
} DPN_PLAYER_INFO, FAR *PDPN_PLAYER_INFO;

typedef struct _DPN_GROUP_INFO {
  DWORD dwSize;
  DWORD dwInfoFlags; /* DPNINFO_ */
  WCHAR FAR *pwszName;
  PVOID pvData;
  DWORD dwDataSize;
  DWORD dwGroupFlags; /* DPNGROUP_ */
} DPN_GROUP_INFO, FAR *PDPN_GROUP_INFO;

typedef struct _DPN_CAPS {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwConnectTimeout;
  DWORD dwConnectRetries;
  DWORD dwTimeoutUntilKeepAlive;
} DPN_CAPS, FAR *PDPN_CAPS;

typedef struct _DPN_CAPS_EX {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwConnectTimeout;
  DWORD dwConnectRetries;
  DWORD dwTimeoutUntilKeepAlive;
  DWORD dwMaxRecvMsgSize;
  DWORD dwNumSendRetries;
  DWORD dwMaxSendRetryInterval;
  DWORD dwDropThresholdRate;
  DWORD dwThrottleRate;
  DWORD dwNumHardDisconnectSends;
  DWORD dwMaxHardDisconnectPeriod;
} DPN_CAPS_EX, FAR *PDPN_CAPS_EX;

typedef struct _DPN_CONNECTION_INFO {
  DWORD dwSize;
  DWORD dwRoundTripLatencyMS;
  DWORD dwThroughputBPS;
  DWORD dwPeakThroughputBPS;
  DWORD dwBytesSentGuaranteed;
  DWORD dwPacketsSentGuaranteed;
  DWORD dwBytesSentNonGuaranteed;
  DWORD dwPacketsSentNonGuaranteed;
  DWORD dwBytesRetried;
  DWORD dwPacketsRetried;
  DWORD dwBytesDropped;
  DWORD dwPacketsDropped;
  DWORD dwMessagesTransmittedHighPriority;
  DWORD dwMessagesTimedOutHighPriority;
  DWORD dwMessagesTransmittedNormalPriority;
  DWORD dwMessagesTimedOutNormalPriority;
  DWORD dwMessagesTransmittedLowPriority;
  DWORD dwMessagesTimedOutLowPriority;
  DWORD dwBytesReceivedGuaranteed;
  DWORD dwPacketsReceivedGuaranteed;
  DWORD dwBytesReceivedNonGuaranteed;
  DWORD dwPacketsReceivedNonGuaranteed;
  DWORD dwMessagesReceived;
} DPN_CONNECTION_INFO, FAR *PDPN_CONNECTION_INFO;

typedef struct _DPN_SERVICE_PROVIDER_INFO {
  DWORD dwFlags;
  GUID guid;
  WCHAR FAR *pwszName;
  PVOID pvReserved;
  DWORD dwReserved;
} DPN_SERVICE_PROVIDER_INFO, FAR *PDPN_SERVICE_PROVIDER_INFO;

typedef struct _DPN_SP_CAPS {
  DWORD dwSize;
  DWORD dwFlags; /* DPNSPCAPS_ */
  DWORD dwNumThreads;
  DWORD dwDefaultEnumCount;
  DWORD dwDefaultEnumRetryInterval;
  DWORD dwDefaultEnumTimeout;
  DWORD dwMaxEnumPayloadSize;
  DWORD dwBuffersPerThread;
  DWORD dwSystemBufferSize;
} DPN_SP_CAPS, FAR *PDPN_SP_CAPS;

/* Security: softgfx has no secure sessions. These must be NULL. */
typedef struct _DPN_SECURITY_DESC {
  DWORD dwSize;
  DWORD dwFlags;
  PVOID pSD;
} DPN_SECURITY_DESC, FAR *PDPN_SECURITY_DESC;
typedef struct _DPN_SECURITY_CREDENTIALS {
  DWORD dwSize;
  DWORD dwFlags;
} DPN_SECURITY_CREDENTIALS, FAR *PDPN_SECURITY_CREDENTIALS;

/* ---- Messages ---- */

typedef struct _DPNMSG_ADD_PLAYER_TO_GROUP {
  DWORD dwSize;
  DPNID dpnidGroup;
  PVOID pvGroupContext;
  DPNID dpnidPlayer;
  PVOID pvPlayerContext;
} DPNMSG_ADD_PLAYER_TO_GROUP, FAR *PDPNMSG_ADD_PLAYER_TO_GROUP;
typedef DPNMSG_ADD_PLAYER_TO_GROUP DPNMSG_REMOVE_PLAYER_FROM_GROUP,
    FAR *PDPNMSG_REMOVE_PLAYER_FROM_GROUP;

typedef struct _DPNMSG_ASYNC_OP_COMPLETE {
  DWORD dwSize;
  DPNHANDLE hAsyncOp;
  PVOID pvUserContext;
  HRESULT hResultCode;
} DPNMSG_ASYNC_OP_COMPLETE, FAR *PDPNMSG_ASYNC_OP_COMPLETE;

typedef struct _DPNMSG_CLIENT_INFO {
  DWORD dwSize;
  DPNID dpnidClient;
  PVOID pvPlayerContext;
} DPNMSG_CLIENT_INFO, FAR *PDPNMSG_CLIENT_INFO;

typedef struct _DPNMSG_CONNECT_COMPLETE {
  DWORD dwSize;
  DPNHANDLE hAsyncOp;
  PVOID pvUserContext;
  HRESULT hResultCode;
  PVOID pvApplicationReplyData;
  DWORD dwApplicationReplyDataSize;
  DPNID dpnidLocal;
} DPNMSG_CONNECT_COMPLETE, FAR *PDPNMSG_CONNECT_COMPLETE;

typedef struct _DPNMSG_CREATE_GROUP {
  DWORD dwSize;
  DPNID dpnidGroup;
  DPNID dpnidOwner;
  PVOID pvGroupContext;
  PVOID pvOwnerContext;
} DPNMSG_CREATE_GROUP, FAR *PDPNMSG_CREATE_GROUP;

typedef struct _DPNMSG_CREATE_PLAYER {
  DWORD dwSize;
  DPNID dpnidPlayer;
  PVOID pvPlayerContext; /* the handler can set it */
} DPNMSG_CREATE_PLAYER, FAR *PDPNMSG_CREATE_PLAYER;

typedef struct _DPNMSG_DESTROY_GROUP {
  DWORD dwSize;
  DPNID dpnidGroup;
  PVOID pvGroupContext;
  DWORD dwReason;
} DPNMSG_DESTROY_GROUP, FAR *PDPNMSG_DESTROY_GROUP;

typedef struct _DPNMSG_DESTROY_PLAYER {
  DWORD dwSize;
  DPNID dpnidPlayer;
  PVOID pvPlayerContext;
  DWORD dwReason;
} DPNMSG_DESTROY_PLAYER, FAR *PDPNMSG_DESTROY_PLAYER;

typedef struct _DPNMSG_ENUM_HOSTS_QUERY {
  DWORD dwSize;
  IDirectPlay8Address FAR *pAddressSender;
  IDirectPlay8Address FAR *pAddressDevice;
  PVOID pvReceivedData;
  DWORD dwReceivedDataSize;
  DWORD dwMaxResponseDataSize;
  PVOID pvResponseData; /* the handler can set it */
  DWORD dwResponseDataSize;
  PVOID pvResponseContext;
} DPNMSG_ENUM_HOSTS_QUERY, FAR *PDPNMSG_ENUM_HOSTS_QUERY;

typedef struct _DPNMSG_ENUM_HOSTS_RESPONSE {
  DWORD dwSize;
  IDirectPlay8Address FAR *pAddressSender;
  IDirectPlay8Address FAR *pAddressDevice;
  const DPN_APPLICATION_DESC FAR *pApplicationDescription;
  PVOID pvResponseData;
  DWORD dwResponseDataSize;
  PVOID pvUserContext;
  DWORD dwRoundTripLatencyMS;
} DPNMSG_ENUM_HOSTS_RESPONSE, FAR *PDPNMSG_ENUM_HOSTS_RESPONSE;

typedef struct _DPNMSG_GROUP_INFO {
  DWORD dwSize;
  DPNID dpnidGroup;
  PVOID pvGroupContext;
} DPNMSG_GROUP_INFO, FAR *PDPNMSG_GROUP_INFO;

typedef struct _DPNMSG_HOST_MIGRATE {
  DWORD dwSize;
  DPNID dpnidNewHost;
  PVOID pvPlayerContext;
} DPNMSG_HOST_MIGRATE, FAR *PDPNMSG_HOST_MIGRATE;

typedef struct _DPNMSG_INDICATE_CONNECT {
  DWORD dwSize;
  PVOID pvUserConnectData;
  DWORD dwUserConnectDataSize;
  PVOID pvReplyData; /* the handler can set it */
  DWORD dwReplyDataSize;
  PVOID pvReplyContext;
  PVOID pvPlayerContext; /* the handler can set it */
  IDirectPlay8Address FAR *pAddressPlayer;
  IDirectPlay8Address FAR *pAddressDevice;
} DPNMSG_INDICATE_CONNECT, FAR *PDPNMSG_INDICATE_CONNECT;

typedef struct _DPNMSG_INDICATED_CONNECT_ABORTED {
  DWORD dwSize;
  PVOID pvPlayerContext;
} DPNMSG_INDICATED_CONNECT_ABORTED, FAR *PDPNMSG_INDICATED_CONNECT_ABORTED;

typedef struct _DPNMSG_PEER_INFO {
  DWORD dwSize;
  DPNID dpnidPeer;
  PVOID pvPlayerContext;
} DPNMSG_PEER_INFO, FAR *PDPNMSG_PEER_INFO;

typedef struct _DPNMSG_RECEIVE {
  DWORD dwSize;
  DPNID dpnidSender;
  PVOID pvPlayerContext;
  BYTE FAR *pReceiveData;
  DWORD dwReceiveDataSize;
  DPNHANDLE hBufferHandle;
  DWORD dwReceiveFlags; /* DPNRECEIVE_ */
} DPNMSG_RECEIVE, FAR *PDPNMSG_RECEIVE;

typedef struct _DPNMSG_RETURN_BUFFER {
  DWORD dwSize;
  HRESULT hResultCode;
  PVOID pvBuffer;
  PVOID pvUserContext;
} DPNMSG_RETURN_BUFFER, FAR *PDPNMSG_RETURN_BUFFER;

typedef struct _DPNMSG_SEND_COMPLETE {
  DWORD dwSize;
  DPNHANDLE hAsyncOp;
  PVOID pvUserContext;
  HRESULT hResultCode;
  DWORD dwSendTime;
  DWORD dwFirstFrameRTT;
  DWORD dwFirstFrameRetryCount;
} DPNMSG_SEND_COMPLETE, FAR *PDPNMSG_SEND_COMPLETE;

typedef struct _DPNMSG_SERVER_INFO {
  DWORD dwSize;
  DPNID dpnidServer;
  PVOID pvPlayerContext;
} DPNMSG_SERVER_INFO, FAR *PDPNMSG_SERVER_INFO;

typedef struct _DPNMSG_TERMINATE_SESSION {
  DWORD dwSize;
  HRESULT hResultCode;
  PVOID pvTerminateData;
  DWORD dwTerminateDataSize;
} DPNMSG_TERMINATE_SESSION, FAR *PDPNMSG_TERMINATE_SESSION;

typedef struct _DPNMSG_CREATE_THREAD {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwProcessorNum;
  PVOID pvUserContext;
} DPNMSG_CREATE_THREAD, FAR *PDPNMSG_CREATE_THREAD;

typedef struct _DPNMSG_DESTROY_THREAD {
  DWORD dwSize;
  DWORD dwProcessorNum;
  PVOID pvUserContext;
} DPNMSG_DESTROY_THREAD, FAR *PDPNMSG_DESTROY_THREAD;

/* ---- Interfaces ---- */

#undef INTERFACE
#define INTERFACE IDirectPlay8Peer
DECLARE_INTERFACE_(IDirectPlay8Peer, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ PVOID context, PFNDPNMESSAGEHANDLER handler, DWORD flags) PURE;
  STDMETHOD(EnumServiceProviders)
  (THIS_ const GUID FAR *sp, const GUID FAR *app, DPN_SERVICE_PROVIDER_INFO FAR *info, LPDWORD size,
   LPDWORD count, DWORD flags) PURE;
  STDMETHOD(CancelAsyncOperation)(THIS_ DPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(Connect)
  (THIS_ const DPN_APPLICATION_DESC FAR *desc, IDirectPlay8Address FAR *host,
   IDirectPlay8Address FAR *device, const DPN_SECURITY_DESC FAR *security,
   const DPN_SECURITY_CREDENTIALS FAR *credentials, const void FAR *data, DWORD size,
   PVOID player_context, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(SendTo)
  (THIS_ DPNID to, const DPN_BUFFER_DESC FAR *bufs, DWORD count, DWORD timeout, PVOID context,
   PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(GetSendQueueInfo)(THIS_ DPNID player, LPDWORD msgs, LPDWORD bytes, DWORD flags) PURE;
  STDMETHOD(Host)
  (THIS_ const DPN_APPLICATION_DESC FAR *desc, IDirectPlay8Address FAR *FAR *devices, DWORD count,
   const DPN_SECURITY_DESC FAR *security, const DPN_SECURITY_CREDENTIALS FAR *credentials,
   PVOID player_context, DWORD flags) PURE;
  STDMETHOD(GetApplicationDesc)
  (THIS_ DPN_APPLICATION_DESC FAR * desc, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(SetApplicationDesc)(THIS_ const DPN_APPLICATION_DESC FAR *desc, DWORD flags) PURE;
  STDMETHOD(CreateGroup)
  (THIS_ const DPN_GROUP_INFO FAR *info, PVOID group_context, PVOID context, PDPNHANDLE handle,
   DWORD flags) PURE;
  STDMETHOD(DestroyGroup)(THIS_ DPNID group, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(AddPlayerToGroup)
  (THIS_ DPNID group, DPNID player, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(RemovePlayerFromGroup)
  (THIS_ DPNID group, DPNID player, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(SetGroupInfo)
  (THIS_ DPNID group, DPN_GROUP_INFO FAR * info, PVOID context, PDPNHANDLE handle, DWORD flags)
      PURE;
  STDMETHOD(GetGroupInfo)
  (THIS_ DPNID group, DPN_GROUP_INFO FAR * info, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(EnumPlayersAndGroups)(THIS_ DPNID FAR * ids, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(EnumGroupMembers)(THIS_ DPNID group, DPNID FAR * ids, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(SetPeerInfo)
  (THIS_ const DPN_PLAYER_INFO FAR *info, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(GetPeerInfo)
  (THIS_ DPNID player, DPN_PLAYER_INFO FAR * info, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(GetPeerAddress)
  (THIS_ DPNID player, IDirectPlay8Address FAR * FAR * addr, DWORD flags) PURE;
  STDMETHOD(GetLocalHostAddresses)
  (THIS_ IDirectPlay8Address FAR * FAR * addrs, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(Close)(THIS_ DWORD flags) PURE;
  STDMETHOD(EnumHosts)
  (THIS_ DPN_APPLICATION_DESC FAR * desc, IDirectPlay8Address FAR * host,
   IDirectPlay8Address FAR * device, PVOID data, DWORD size, DWORD count, DWORD retry,
   DWORD timeout, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(DestroyPeer)(THIS_ DPNID player, const void FAR *data, DWORD size, DWORD flags) PURE;
  STDMETHOD(ReturnBuffer)(THIS_ DPNHANDLE buffer, DWORD flags) PURE;
  STDMETHOD(GetPlayerContext)(THIS_ DPNID player, PVOID FAR * context, DWORD flags) PURE;
  STDMETHOD(GetGroupContext)(THIS_ DPNID group, PVOID FAR * context, DWORD flags) PURE;
  STDMETHOD(GetCaps)(THIS_ DPN_CAPS FAR * caps, DWORD flags) PURE;
  STDMETHOD(SetCaps)(THIS_ const DPN_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(SetSPCaps)(THIS_ const GUID FAR *sp, const DPN_SP_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(GetSPCaps)(THIS_ const GUID FAR *sp, DPN_SP_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(GetConnectionInfo)
  (THIS_ DPNID player, DPN_CONNECTION_INFO FAR * info, DWORD flags) PURE;
  STDMETHOD(RegisterLobby)
  (THIS_ DPNHANDLE handle, struct IDirectPlay8LobbiedApplication FAR * lobby, DWORD flags) PURE;
  STDMETHOD(TerminateSession)(THIS_ PVOID data, DWORD size, DWORD flags) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectPlay8Client
DECLARE_INTERFACE_(IDirectPlay8Client, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ PVOID context, PFNDPNMESSAGEHANDLER handler, DWORD flags) PURE;
  STDMETHOD(EnumServiceProviders)
  (THIS_ const GUID FAR *sp, const GUID FAR *app, DPN_SERVICE_PROVIDER_INFO FAR *info, LPDWORD size,
   LPDWORD count, DWORD flags) PURE;
  STDMETHOD(EnumHosts)
  (THIS_ DPN_APPLICATION_DESC FAR * desc, IDirectPlay8Address FAR * host,
   IDirectPlay8Address FAR * device, PVOID data, DWORD size, DWORD count, DWORD retry,
   DWORD timeout, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(CancelAsyncOperation)(THIS_ DPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(Connect)
  (THIS_ const DPN_APPLICATION_DESC FAR *desc, IDirectPlay8Address FAR *host,
   IDirectPlay8Address FAR *device, const DPN_SECURITY_DESC FAR *security,
   const DPN_SECURITY_CREDENTIALS FAR *credentials, const void FAR *data, DWORD size, PVOID context,
   PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(Send)
  (THIS_ const DPN_BUFFER_DESC FAR *bufs, DWORD count, DWORD timeout, PVOID context,
   PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(GetSendQueueInfo)(THIS_ LPDWORD msgs, LPDWORD bytes, DWORD flags) PURE;
  STDMETHOD(GetApplicationDesc)
  (THIS_ DPN_APPLICATION_DESC FAR * desc, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(SetClientInfo)
  (THIS_ const DPN_PLAYER_INFO FAR *info, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(GetServerInfo)(THIS_ DPN_PLAYER_INFO FAR * info, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(GetServerAddress)(THIS_ IDirectPlay8Address FAR * FAR * addr, DWORD flags) PURE;
  STDMETHOD(Close)(THIS_ DWORD flags) PURE;
  STDMETHOD(ReturnBuffer)(THIS_ DPNHANDLE buffer, DWORD flags) PURE;
  STDMETHOD(GetCaps)(THIS_ DPN_CAPS FAR * caps, DWORD flags) PURE;
  STDMETHOD(SetCaps)(THIS_ const DPN_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(SetSPCaps)(THIS_ const GUID FAR *sp, const DPN_SP_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(GetSPCaps)(THIS_ const GUID FAR *sp, DPN_SP_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(GetConnectionInfo)(THIS_ DPN_CONNECTION_INFO FAR * info, DWORD flags) PURE;
  STDMETHOD(RegisterLobby)
  (THIS_ DPNHANDLE handle, struct IDirectPlay8LobbiedApplication FAR * lobby, DWORD flags) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectPlay8Server
DECLARE_INTERFACE_(IDirectPlay8Server, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ PVOID context, PFNDPNMESSAGEHANDLER handler, DWORD flags) PURE;
  STDMETHOD(EnumServiceProviders)
  (THIS_ const GUID FAR *sp, const GUID FAR *app, DPN_SERVICE_PROVIDER_INFO FAR *info, LPDWORD size,
   LPDWORD count, DWORD flags) PURE;
  STDMETHOD(CancelAsyncOperation)(THIS_ DPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(GetSendQueueInfo)(THIS_ DPNID player, LPDWORD msgs, LPDWORD bytes, DWORD flags) PURE;
  STDMETHOD(GetApplicationDesc)
  (THIS_ DPN_APPLICATION_DESC FAR * desc, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(SetServerInfo)
  (THIS_ const DPN_PLAYER_INFO FAR *info, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(GetClientInfo)
  (THIS_ DPNID player, DPN_PLAYER_INFO FAR * info, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(GetClientAddress)
  (THIS_ DPNID player, IDirectPlay8Address FAR * FAR * addr, DWORD flags) PURE;
  STDMETHOD(GetLocalHostAddresses)
  (THIS_ IDirectPlay8Address FAR * FAR * addrs, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(SetApplicationDesc)(THIS_ const DPN_APPLICATION_DESC FAR *desc, DWORD flags) PURE;
  STDMETHOD(Host)
  (THIS_ const DPN_APPLICATION_DESC FAR *desc, IDirectPlay8Address FAR *FAR *devices, DWORD count,
   const DPN_SECURITY_DESC FAR *security, const DPN_SECURITY_CREDENTIALS FAR *credentials,
   PVOID player_context, DWORD flags) PURE;
  STDMETHOD(SendTo)
  (THIS_ DPNID to, const DPN_BUFFER_DESC FAR *bufs, DWORD count, DWORD timeout, PVOID context,
   PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(CreateGroup)
  (THIS_ const DPN_GROUP_INFO FAR *info, PVOID group_context, PVOID context, PDPNHANDLE handle,
   DWORD flags) PURE;
  STDMETHOD(DestroyGroup)(THIS_ DPNID group, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(AddPlayerToGroup)
  (THIS_ DPNID group, DPNID player, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(RemovePlayerFromGroup)
  (THIS_ DPNID group, DPNID player, PVOID context, PDPNHANDLE handle, DWORD flags) PURE;
  STDMETHOD(SetGroupInfo)
  (THIS_ DPNID group, DPN_GROUP_INFO FAR * info, PVOID context, PDPNHANDLE handle, DWORD flags)
      PURE;
  STDMETHOD(GetGroupInfo)
  (THIS_ DPNID group, DPN_GROUP_INFO FAR * info, LPDWORD size, DWORD flags) PURE;
  STDMETHOD(EnumPlayersAndGroups)(THIS_ DPNID FAR * ids, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(EnumGroupMembers)(THIS_ DPNID group, DPNID FAR * ids, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(Close)(THIS_ DWORD flags) PURE;
  STDMETHOD(DestroyClient)(THIS_ DPNID player, const void FAR *data, DWORD size, DWORD flags) PURE;
  STDMETHOD(ReturnBuffer)(THIS_ DPNHANDLE buffer, DWORD flags) PURE;
  STDMETHOD(GetPlayerContext)(THIS_ DPNID player, PVOID FAR * context, DWORD flags) PURE;
  STDMETHOD(GetGroupContext)(THIS_ DPNID group, PVOID FAR * context, DWORD flags) PURE;
  STDMETHOD(GetCaps)(THIS_ DPN_CAPS FAR * caps, DWORD flags) PURE;
  STDMETHOD(SetCaps)(THIS_ const DPN_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(SetSPCaps)(THIS_ const GUID FAR *sp, const DPN_SP_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(GetSPCaps)(THIS_ const GUID FAR *sp, DPN_SP_CAPS FAR *caps, DWORD flags) PURE;
  STDMETHOD(GetConnectionInfo)
  (THIS_ DPNID player, DPN_CONNECTION_INFO FAR * info, DWORD flags) PURE;
  STDMETHOD(RegisterLobby)
  (THIS_ DPNHANDLE handle, struct IDirectPlay8LobbiedApplication FAR * lobby, DWORD flags) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectPlay8ThreadPool
DECLARE_INTERFACE_(IDirectPlay8ThreadPool, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ PVOID context, PFNDPNMESSAGEHANDLER handler, DWORD flags) PURE;
  STDMETHOD(Close)(THIS_ DWORD flags) PURE;
  STDMETHOD(GetThreadCount)(THIS_ DWORD processor, LPDWORD count, DWORD flags) PURE;
  STDMETHOD(SetThreadCount)(THIS_ DWORD processor, DWORD count, DWORD flags) PURE;
  STDMETHOD(DoWork)(THIS_ DWORD time_slice, DWORD flags) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectPlay8Peer_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8Peer_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8Peer_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8Peer_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectPlay8Peer_EnumServiceProviders(p, a, b, c, d, e, f)                                 \
  (p)->lpVtbl->EnumServiceProviders(p, a, b, c, d, e, f)
#define IDirectPlay8Peer_CancelAsyncOperation(p, a, b) (p)->lpVtbl->CancelAsyncOperation(p, a, b)
#define IDirectPlay8Peer_Connect(p, a, b, c, d, e, f, g, h, i, j, k)                               \
  (p)->lpVtbl->Connect(p, a, b, c, d, e, f, g, h, i, j, k)
#define IDirectPlay8Peer_SendTo(p, a, b, c, d, e, f, g) (p)->lpVtbl->SendTo(p, a, b, c, d, e, f, g)
#define IDirectPlay8Peer_GetSendQueueInfo(p, a, b, c, d)                                           \
  (p)->lpVtbl->GetSendQueueInfo(p, a, b, c, d)
#define IDirectPlay8Peer_Host(p, a, b, c, d, e, f, g) (p)->lpVtbl->Host(p, a, b, c, d, e, f, g)
#define IDirectPlay8Peer_GetApplicationDesc(p, a, b, c) (p)->lpVtbl->GetApplicationDesc(p, a, b, c)
#define IDirectPlay8Peer_SetApplicationDesc(p, a, b) (p)->lpVtbl->SetApplicationDesc(p, a, b)
#define IDirectPlay8Peer_CreateGroup(p, a, b, c, d, e) (p)->lpVtbl->CreateGroup(p, a, b, c, d, e)
#define IDirectPlay8Peer_DestroyGroup(p, a, b, c, d) (p)->lpVtbl->DestroyGroup(p, a, b, c, d)
#define IDirectPlay8Peer_AddPlayerToGroup(p, a, b, c, d, e)                                        \
  (p)->lpVtbl->AddPlayerToGroup(p, a, b, c, d, e)
#define IDirectPlay8Peer_RemovePlayerFromGroup(p, a, b, c, d, e)                                   \
  (p)->lpVtbl->RemovePlayerFromGroup(p, a, b, c, d, e)
#define IDirectPlay8Peer_SetGroupInfo(p, a, b, c, d, e) (p)->lpVtbl->SetGroupInfo(p, a, b, c, d, e)
#define IDirectPlay8Peer_GetGroupInfo(p, a, b, c, d) (p)->lpVtbl->GetGroupInfo(p, a, b, c, d)
#define IDirectPlay8Peer_EnumPlayersAndGroups(p, a, b, c)                                          \
  (p)->lpVtbl->EnumPlayersAndGroups(p, a, b, c)
#define IDirectPlay8Peer_EnumGroupMembers(p, a, b, c, d)                                           \
  (p)->lpVtbl->EnumGroupMembers(p, a, b, c, d)
#define IDirectPlay8Peer_SetPeerInfo(p, a, b, c, d) (p)->lpVtbl->SetPeerInfo(p, a, b, c, d)
#define IDirectPlay8Peer_GetPeerInfo(p, a, b, c, d) (p)->lpVtbl->GetPeerInfo(p, a, b, c, d)
#define IDirectPlay8Peer_GetPeerAddress(p, a, b, c) (p)->lpVtbl->GetPeerAddress(p, a, b, c)
#define IDirectPlay8Peer_GetLocalHostAddresses(p, a, b, c)                                         \
  (p)->lpVtbl->GetLocalHostAddresses(p, a, b, c)
#define IDirectPlay8Peer_Close(p, a) (p)->lpVtbl->Close(p, a)
#define IDirectPlay8Peer_EnumHosts(p, a, b, c, d, e, f, g, h, i, j, k)                             \
  (p)->lpVtbl->EnumHosts(p, a, b, c, d, e, f, g, h, i, j, k)
#define IDirectPlay8Peer_DestroyPeer(p, a, b, c, d) (p)->lpVtbl->DestroyPeer(p, a, b, c, d)
#define IDirectPlay8Peer_ReturnBuffer(p, a, b) (p)->lpVtbl->ReturnBuffer(p, a, b)
#define IDirectPlay8Peer_GetPlayerContext(p, a, b, c) (p)->lpVtbl->GetPlayerContext(p, a, b, c)
#define IDirectPlay8Peer_GetGroupContext(p, a, b, c) (p)->lpVtbl->GetGroupContext(p, a, b, c)
#define IDirectPlay8Peer_GetCaps(p, a, b) (p)->lpVtbl->GetCaps(p, a, b)
#define IDirectPlay8Peer_SetCaps(p, a, b) (p)->lpVtbl->SetCaps(p, a, b)
#define IDirectPlay8Peer_SetSPCaps(p, a, b, c) (p)->lpVtbl->SetSPCaps(p, a, b, c)
#define IDirectPlay8Peer_GetSPCaps(p, a, b, c) (p)->lpVtbl->GetSPCaps(p, a, b, c)
#define IDirectPlay8Peer_GetConnectionInfo(p, a, b, c) (p)->lpVtbl->GetConnectionInfo(p, a, b, c)
#define IDirectPlay8Peer_RegisterLobby(p, a, b, c) (p)->lpVtbl->RegisterLobby(p, a, b, c)
#define IDirectPlay8Peer_TerminateSession(p, a, b, c) (p)->lpVtbl->TerminateSession(p, a, b, c)
#define IDirectPlay8Client_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8Client_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8Client_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8Client_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectPlay8Client_EnumServiceProviders(p, a, b, c, d, e, f)                               \
  (p)->lpVtbl->EnumServiceProviders(p, a, b, c, d, e, f)
#define IDirectPlay8Client_EnumHosts(p, a, b, c, d, e, f, g, h, i, j, k)                           \
  (p)->lpVtbl->EnumHosts(p, a, b, c, d, e, f, g, h, i, j, k)
#define IDirectPlay8Client_CancelAsyncOperation(p, a, b) (p)->lpVtbl->CancelAsyncOperation(p, a, b)
#define IDirectPlay8Client_Connect(p, a, b, c, d, e, f, g, h, i, j)                                \
  (p)->lpVtbl->Connect(p, a, b, c, d, e, f, g, h, i, j)
#define IDirectPlay8Client_Send(p, a, b, c, d, e, f) (p)->lpVtbl->Send(p, a, b, c, d, e, f)
#define IDirectPlay8Client_GetSendQueueInfo(p, a, b, c) (p)->lpVtbl->GetSendQueueInfo(p, a, b, c)
#define IDirectPlay8Client_GetApplicationDesc(p, a, b, c)                                          \
  (p)->lpVtbl->GetApplicationDesc(p, a, b, c)
#define IDirectPlay8Client_SetClientInfo(p, a, b, c, d) (p)->lpVtbl->SetClientInfo(p, a, b, c, d)
#define IDirectPlay8Client_GetServerInfo(p, a, b, c) (p)->lpVtbl->GetServerInfo(p, a, b, c)
#define IDirectPlay8Client_GetServerAddress(p, a, b) (p)->lpVtbl->GetServerAddress(p, a, b)
#define IDirectPlay8Client_Close(p, a) (p)->lpVtbl->Close(p, a)
#define IDirectPlay8Client_ReturnBuffer(p, a, b) (p)->lpVtbl->ReturnBuffer(p, a, b)
#define IDirectPlay8Client_GetCaps(p, a, b) (p)->lpVtbl->GetCaps(p, a, b)
#define IDirectPlay8Client_SetCaps(p, a, b) (p)->lpVtbl->SetCaps(p, a, b)
#define IDirectPlay8Client_SetSPCaps(p, a, b, c) (p)->lpVtbl->SetSPCaps(p, a, b, c)
#define IDirectPlay8Client_GetSPCaps(p, a, b, c) (p)->lpVtbl->GetSPCaps(p, a, b, c)
#define IDirectPlay8Client_GetConnectionInfo(p, a, b) (p)->lpVtbl->GetConnectionInfo(p, a, b)
#define IDirectPlay8Client_RegisterLobby(p, a, b, c) (p)->lpVtbl->RegisterLobby(p, a, b, c)
#define IDirectPlay8Server_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8Server_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8Server_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8Server_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectPlay8Server_EnumServiceProviders(p, a, b, c, d, e, f)                               \
  (p)->lpVtbl->EnumServiceProviders(p, a, b, c, d, e, f)
#define IDirectPlay8Server_CancelAsyncOperation(p, a, b) (p)->lpVtbl->CancelAsyncOperation(p, a, b)
#define IDirectPlay8Server_GetSendQueueInfo(p, a, b, c, d)                                         \
  (p)->lpVtbl->GetSendQueueInfo(p, a, b, c, d)
#define IDirectPlay8Server_GetApplicationDesc(p, a, b, c)                                          \
  (p)->lpVtbl->GetApplicationDesc(p, a, b, c)
#define IDirectPlay8Server_SetServerInfo(p, a, b, c, d) (p)->lpVtbl->SetServerInfo(p, a, b, c, d)
#define IDirectPlay8Server_GetClientInfo(p, a, b, c, d) (p)->lpVtbl->GetClientInfo(p, a, b, c, d)
#define IDirectPlay8Server_GetClientAddress(p, a, b, c) (p)->lpVtbl->GetClientAddress(p, a, b, c)
#define IDirectPlay8Server_GetLocalHostAddresses(p, a, b, c)                                       \
  (p)->lpVtbl->GetLocalHostAddresses(p, a, b, c)
#define IDirectPlay8Server_SetApplicationDesc(p, a, b) (p)->lpVtbl->SetApplicationDesc(p, a, b)
#define IDirectPlay8Server_Host(p, a, b, c, d, e, f, g) (p)->lpVtbl->Host(p, a, b, c, d, e, f, g)
#define IDirectPlay8Server_SendTo(p, a, b, c, d, e, f, g)                                          \
  (p)->lpVtbl->SendTo(p, a, b, c, d, e, f, g)
#define IDirectPlay8Server_CreateGroup(p, a, b, c, d, e) (p)->lpVtbl->CreateGroup(p, a, b, c, d, e)
#define IDirectPlay8Server_DestroyGroup(p, a, b, c, d) (p)->lpVtbl->DestroyGroup(p, a, b, c, d)
#define IDirectPlay8Server_AddPlayerToGroup(p, a, b, c, d, e)                                      \
  (p)->lpVtbl->AddPlayerToGroup(p, a, b, c, d, e)
#define IDirectPlay8Server_RemovePlayerFromGroup(p, a, b, c, d, e)                                 \
  (p)->lpVtbl->RemovePlayerFromGroup(p, a, b, c, d, e)
#define IDirectPlay8Server_SetGroupInfo(p, a, b, c, d, e)                                          \
  (p)->lpVtbl->SetGroupInfo(p, a, b, c, d, e)
#define IDirectPlay8Server_GetGroupInfo(p, a, b, c, d) (p)->lpVtbl->GetGroupInfo(p, a, b, c, d)
#define IDirectPlay8Server_EnumPlayersAndGroups(p, a, b, c)                                        \
  (p)->lpVtbl->EnumPlayersAndGroups(p, a, b, c)
#define IDirectPlay8Server_EnumGroupMembers(p, a, b, c, d)                                         \
  (p)->lpVtbl->EnumGroupMembers(p, a, b, c, d)
#define IDirectPlay8Server_Close(p, a) (p)->lpVtbl->Close(p, a)
#define IDirectPlay8Server_DestroyClient(p, a, b, c, d) (p)->lpVtbl->DestroyClient(p, a, b, c, d)
#define IDirectPlay8Server_ReturnBuffer(p, a, b) (p)->lpVtbl->ReturnBuffer(p, a, b)
#define IDirectPlay8Server_GetPlayerContext(p, a, b, c) (p)->lpVtbl->GetPlayerContext(p, a, b, c)
#define IDirectPlay8Server_GetGroupContext(p, a, b, c) (p)->lpVtbl->GetGroupContext(p, a, b, c)
#define IDirectPlay8Server_GetCaps(p, a, b) (p)->lpVtbl->GetCaps(p, a, b)
#define IDirectPlay8Server_SetCaps(p, a, b) (p)->lpVtbl->SetCaps(p, a, b)
#define IDirectPlay8Server_SetSPCaps(p, a, b, c) (p)->lpVtbl->SetSPCaps(p, a, b, c)
#define IDirectPlay8Server_GetSPCaps(p, a, b, c) (p)->lpVtbl->GetSPCaps(p, a, b, c)
#define IDirectPlay8Server_GetConnectionInfo(p, a, b, c) (p)->lpVtbl->GetConnectionInfo(p, a, b, c)
#define IDirectPlay8Server_RegisterLobby(p, a, b, c) (p)->lpVtbl->RegisterLobby(p, a, b, c)
#define IDirectPlay8ThreadPool_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlay8ThreadPool_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlay8ThreadPool_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlay8ThreadPool_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectPlay8ThreadPool_Close(p, a) (p)->lpVtbl->Close(p, a)
#define IDirectPlay8ThreadPool_GetThreadCount(p, a, b, c) (p)->lpVtbl->GetThreadCount(p, a, b, c)
#define IDirectPlay8ThreadPool_SetThreadCount(p, a, b, c) (p)->lpVtbl->SetThreadCount(p, a, b, c)
#define IDirectPlay8ThreadPool_DoWork(p, a, b) (p)->lpVtbl->DoWork(p, a, b)
#endif

/* Makes a DirectPlay 8 object. iid is IID_IDirectPlay8Peer,
 * IID_IDirectPlay8Client, IID_IDirectPlay8Server,
 * IID_IDirectPlay8ThreadPool, IID_IDirectPlay8Address or
 * IID_IDirectPlay8AddressIP. outer must be NULL. */
HRESULT WINAPI DirectPlay8Create(const GUID FAR *iid, LPVOID FAR *out, LPUNKNOWN outer);

#ifdef __cplusplus
}
#endif

#endif /* __DIRECTPLAY8_H__ */
