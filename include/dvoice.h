/* dvoice.h - DirectPlay Voice of DirectX 8 and DirectX 9 for softgfx:
 * IDirectPlayVoiceClient, IDirectPlayVoiceServer and
 * IDirectPlayVoiceTest.
 *
 * A clean-room header written from the published DirectPlay Voice API
 * reference. The voice objects use a DirectPlay 8 object (dplay8.h) as
 * the transport and DirectSound (dsound.h) for the sound.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DVOICE_INCLUDED__
#define __DVOICE_INCLUDED__

#include "dplay8.h"
#include "dsound.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Class and interface IDs ---- */

DEFINE_GUID(CLSID_DirectPlayVoiceClient, 0xB9F3EB85, 0xB781, 0x4AC1, 0x8D, 0x90, 0x93, 0xA0, 0x5E,
            0xE3, 0x7D, 0x7D);
DEFINE_GUID(CLSID_DirectPlayVoiceServer, 0xD3F5B8E6, 0x9B78, 0x4A4C, 0x94, 0xEA, 0xCA, 0x23, 0x97,
            0xB6, 0x63, 0xD3);
DEFINE_GUID(CLSID_DirectPlayVoiceTest, 0x0F0F094B, 0xB01C, 0x4091, 0xA1, 0x4D, 0xDD, 0x0C, 0xD8,
            0x07, 0x71, 0x1A);
DEFINE_GUID(IID_IDirectPlayVoiceClient, 0x1DFDC8EA, 0xBCF7, 0x41D6, 0xB2, 0x95, 0xAB, 0x64, 0xB3,
            0xB2, 0x33, 0x06);
DEFINE_GUID(IID_IDirectPlayVoiceServer, 0xFAA1C173, 0x0468, 0x43B6, 0x8A, 0x2A, 0xEA, 0x8A, 0x4F,
            0x20, 0x76, 0xC9);
DEFINE_GUID(IID_IDirectPlayVoiceTest, 0xD26AF734, 0x208B, 0x41DA, 0x82, 0x24, 0xE0, 0xCE, 0x79,
            0x81, 0x0B, 0xE1);

/* The compression types. softgfx encodes DPVCTGUID_NONE (PCM) and
 * DPVCTGUID_ADPCM; the other GUIDs select its ADPCM codec. */
DEFINE_GUID(DPVCTGUID_TRUESPEECH, 0xD7954361, 0x5A0B, 0x11D3, 0x9B, 0xE4, 0x52, 0x54, 0x00, 0xD9,
            0x85, 0xE7);
DEFINE_GUID(DPVCTGUID_GSM, 0x24768C60, 0x5A0D, 0x11D3, 0x9B, 0xE4, 0x52, 0x54, 0x00, 0xD9, 0x85,
            0xE7);
DEFINE_GUID(DPVCTGUID_NONE, 0x8DE12FD4, 0x7CB3, 0x48CE, 0xA7, 0xE8, 0x9C, 0x47, 0xA2, 0x2E, 0x8A,
            0xC5);
DEFINE_GUID(DPVCTGUID_ADPCM, 0x699B52C1, 0xA885, 0x46A8, 0xA3, 0x08, 0x97, 0x17, 0x24, 0x19, 0xAD,
            0xC7);
DEFINE_GUID(DPVCTGUID_SC03, 0x7D82A29B, 0x2242, 0x4F82, 0x8F, 0x39, 0x5D, 0x11, 0x53, 0xDF, 0x3E,
            0x41);
DEFINE_GUID(DPVCTGUID_SC06, 0x53DEF900, 0x7168, 0x4633, 0xB4, 0x7F, 0xD1, 0x43, 0x91, 0x6A, 0x13,
            0xC7);
DEFINE_GUID(DPVCTGUID_VR12, 0xFE44A9FE, 0x8ED4, 0x48BF, 0x9D, 0x66, 0x1B, 0x1A, 0xDF, 0xF9, 0xFF,
            0x6D);
#define DPVCTGUID_DEFAULT DPVCTGUID_SC03

/* ---- Types ---- */

typedef DWORD DVID, FAR *LPDVID, FAR *PDVID;

typedef struct IDirectPlayVoiceClient FAR *LPDIRECTPLAYVOICECLIENT;
typedef struct IDirectPlayVoiceClient FAR *PDIRECTPLAYVOICECLIENT;
typedef struct IDirectPlayVoiceServer FAR *LPDIRECTPLAYVOICESERVER;
typedef struct IDirectPlayVoiceServer FAR *PDIRECTPLAYVOICESERVER;
typedef struct IDirectPlayVoiceTest FAR *LPDIRECTPLAYVOICETEST;
typedef struct IDirectPlayVoiceTest FAR *PDIRECTPLAYVOICETEST;

/* The message handler of a voice object. */
typedef HRESULT(FAR PASCAL *PDVMESSAGEHANDLER)(PVOID pvUserContext, DWORD dwMessageType,
                                                LPVOID lpMessage);
typedef PDVMESSAGEHANDLER LPDVMESSAGEHANDLER;

/* ---- Result codes ---- */

#define _FACDPV 0x15
#define MAKE_DVHRESULT(code) MAKE_HRESULT(1, _FACDPV, code)

#define DV_OK S_OK
#define DV_FULLDUPLEX MAKE_HRESULT(0, _FACDPV, 0x0005)
#define DV_HALFDUPLEX MAKE_HRESULT(0, _FACDPV, 0x000A)
#define DV_PENDING MAKE_HRESULT(0, _FACDPV, 0x0010)

#define DVERR_BUFFERTOOSMALL MAKE_DVHRESULT(0x001E)
#define DVERR_EXCEPTION MAKE_DVHRESULT(0x004A)
#define DVERR_GENERIC E_FAIL
#define DVERR_INVALIDFLAGS MAKE_DVHRESULT(0x0078)
#define DVERR_INVALIDOBJECT MAKE_DVHRESULT(0x0082)
#define DVERR_INVALIDPARAM E_INVALIDARG
#define DVERR_INVALIDPLAYER MAKE_DVHRESULT(0x0087)
#define DVERR_INVALIDGROUP MAKE_DVHRESULT(0x0091)
#define DVERR_INVALIDHANDLE MAKE_DVHRESULT(0x0096)
#define DVERR_OUTOFMEMORY E_OUTOFMEMORY
#define DVERR_PENDING DV_PENDING
#define DVERR_NOTSUPPORTED E_NOTIMPL
#define DVERR_NOINTERFACE E_NOINTERFACE
#define DVERR_SESSIONLOST MAKE_DVHRESULT(0x012C)
#define DVERR_NOVOICESESSION MAKE_DVHRESULT(0x012E)
#define DVERR_CONNECTIONLOST MAKE_DVHRESULT(0x0168)
#define DVERR_NOTINITIALIZED MAKE_DVHRESULT(0x0169)
#define DVERR_CONNECTED MAKE_DVHRESULT(0x016A)
#define DVERR_NOTCONNECTED MAKE_DVHRESULT(0x016B)
#define DVERR_CONNECTABORTING MAKE_DVHRESULT(0x016E)
#define DVERR_NOTALLOWED MAKE_DVHRESULT(0x016F)
#define DVERR_INVALIDTARGET MAKE_DVHRESULT(0x0170)
#define DVERR_TRANSPORTNOTHOST MAKE_DVHRESULT(0x0171)
#define DVERR_COMPRESSIONNOTSUPPORTED MAKE_DVHRESULT(0x0172)
#define DVERR_ALREADYPENDING MAKE_DVHRESULT(0x0173)
#define DVERR_SOUNDINITFAILURE MAKE_DVHRESULT(0x0174)
#define DVERR_TIMEOUT MAKE_DVHRESULT(0x0175)
#define DVERR_CONNECTABORTED MAKE_DVHRESULT(0x0176)
#define DVERR_NO3DSOUND MAKE_DVHRESULT(0x0177)
#define DVERR_ALREADYBUFFERED MAKE_DVHRESULT(0x0178)
#define DVERR_NOTBUFFERED MAKE_DVHRESULT(0x0179)
#define DVERR_HOSTING MAKE_DVHRESULT(0x017A)
#define DVERR_NOTHOSTING MAKE_DVHRESULT(0x017B)
#define DVERR_INVALIDDEVICE MAKE_DVHRESULT(0x017C)
#define DVERR_RECORDSYSTEMERROR MAKE_DVHRESULT(0x017D)
#define DVERR_PLAYBACKSYSTEMERROR MAKE_DVHRESULT(0x017E)
#define DVERR_SENDERROR MAKE_DVHRESULT(0x017F)
#define DVERR_USERCANCEL MAKE_DVHRESULT(0x0180)
#define DVERR_RUNSETUP MAKE_DVHRESULT(0x0183)
#define DVERR_INCOMPATIBLEVERSION MAKE_DVHRESULT(0x0184)
#define DVERR_INITIALIZED MAKE_DVHRESULT(0x0187)
#define DVERR_INVALIDPOINTER E_POINTER
#define DVERR_NOTRANSPORT MAKE_DVHRESULT(0x0188)
#define DVERR_NOCALLBACK MAKE_DVHRESULT(0x0189)
#define DVERR_TRANSPORTNOTINIT MAKE_DVHRESULT(0x018A)
#define DVERR_TRANSPORTNOSESSION MAKE_DVHRESULT(0x018B)
#define DVERR_TRANSPORTNOPLAYER MAKE_DVHRESULT(0x018C)
#define DVERR_USERBACK MAKE_DVHRESULT(0x018D)
#define DVERR_NORECVOLAVAILABLE MAKE_DVHRESULT(0x018E)
#define DVERR_INVALIDBUFFER MAKE_DVHRESULT(0x018F)
#define DVERR_LOCKEDBUFFER MAKE_DVHRESULT(0x0190)

/* ---- Constants ---- */

#define DVID_SYS 0
#define DVID_SERVERPLAYER 1
#define DVID_ALLPLAYERS 0
#define DVID_REMAINING 2

#define DVSESSIONTYPE_PEER 0x00000001
#define DVSESSIONTYPE_MIXING 0x00000002
#define DVSESSIONTYPE_FORWARDING 0x00000003
#define DVSESSIONTYPE_ECHO 0x00000004

#define DVSESSION_NOHOSTMIGRATION 0x00000001
#define DVSESSION_SERVERCONTROLTARGET 0x00000002

#define DVCLIENTCONFIG_RECORDMUTE 0x00000001
#define DVCLIENTCONFIG_PLAYBACKMUTE 0x00000002
#define DVCLIENTCONFIG_MANUALVOICEACTIVATED 0x00000004
#define DVCLIENTCONFIG_AUTORECORDVOLUME 0x00000008
#define DVCLIENTCONFIG_MUTEGLOBAL 0x00000010
#define DVCLIENTCONFIG_AUTOVOICEACTIVATED 0x00000000
#define DVCLIENTCONFIG_ECHOSUPPRESSION 0x08000000

#define DVSOUNDCONFIG_AUTOSELECT 0x00000001
#define DVSOUNDCONFIG_HALFDUPLEX 0x00000002
#define DVSOUNDCONFIG_NORMALMODE 0x00000004
#define DVSOUNDCONFIG_SETCONVERSIONQUALITY 0x00000008
#define DVSOUNDCONFIG_NORECVOLAVAILABLE 0x00000010
#define DVSOUNDCONFIG_NOFOCUS 0x20000000
#define DVSOUNDCONFIG_STRICTFOCUS 0x40000000
#define DVSOUNDCONFIG_TESTMODE 0x80000000

#define DVPLAYERCAPS_HALFDUPLEX 0x00000001
#define DVPLAYERCAPS_LOCAL 0x00000002

#define DVFLAGS_SYNC 0x00000001
#define DVFLAGS_QUERYONLY 0x00000002
#define DVFLAGS_NOQUERY 0x00000004
#define DVFLAGS_NOHOSTMIGRATE 0x00000008
#define DVFLAGS_ALLOWBACK 0x00000010

#define DVTHRESHOLD_DEFAULT 0xFFFFFFFF
#define DVTHRESHOLD_MIN 0x00000000
#define DVTHRESHOLD_MAX 0x00000063
#define DVTHRESHOLD_UNUSED 0xFFFFFFFE

#define DVBUFFERQUALITY_DEFAULT 0x00000000
#define DVBUFFERQUALITY_MIN 0x00000001
#define DVBUFFERQUALITY_MAX 0x0000000F
#define DVBUFFERAGGRESSIVENESS_DEFAULT 0x00000000
#define DVBUFFERAGGRESSIVENESS_MIN 0x00000001
#define DVBUFFERAGGRESSIVENESS_MAX 0x0000000F

#define DVNOTIFYPERIOD_MINPERIOD 20
#define DVRECORDVOLUME_LAST 0x00000001
#define DVPLAYBACKVOLUME_DEFAULT DSBVOLUME_MAX
#define DVINPUTLEVEL_MIN 0x00000000
#define DVINPUTLEVEL_MAX 0x00000063
#define DVOUTPUTLEVEL_MIN 0x00000000
#define DVOUTPUTLEVEL_MAX 0x00000063

/* The messages of the message handler. */
#define DVMSGID_BASE 0x0000
#define DVMSGID_CREATEVOICEPLAYER (DVMSGID_BASE + 0x0001)
#define DVMSGID_DELETEVOICEPLAYER (DVMSGID_BASE + 0x0002)
#define DVMSGID_SESSIONLOST (DVMSGID_BASE + 0x0003)
#define DVMSGID_PLAYERVOICESTART (DVMSGID_BASE + 0x0004)
#define DVMSGID_PLAYERVOICESTOP (DVMSGID_BASE + 0x0005)
#define DVMSGID_RECORDSTART (DVMSGID_BASE + 0x0006)
#define DVMSGID_RECORDSTOP (DVMSGID_BASE + 0x0007)
#define DVMSGID_CONNECTRESULT (DVMSGID_BASE + 0x0008)
#define DVMSGID_DISCONNECTRESULT (DVMSGID_BASE + 0x0009)
#define DVMSGID_INPUTLEVEL (DVMSGID_BASE + 0x000A)
#define DVMSGID_OUTPUTLEVEL (DVMSGID_BASE + 0x000B)
#define DVMSGID_HOSTMIGRATED (DVMSGID_BASE + 0x000C)
#define DVMSGID_SETTARGETS (DVMSGID_BASE + 0x000D)
#define DVMSGID_PLAYEROUTPUTLEVEL (DVMSGID_BASE + 0x000E)
#define DVMSGID_LOSTFOCUS (DVMSGID_BASE + 0x0010)
#define DVMSGID_GAINFOCUS (DVMSGID_BASE + 0x0011)
#define DVMSGID_LOCALHOSTSETUP (DVMSGID_BASE + 0x0012)
#define DVMSGID_MAXBASE DVMSGID_LOCALHOSTSETUP
#define DVMSGID_MINBASE DVMSGID_CREATEVOICEPLAYER

/* ---- Structures ---- */

typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
} DVCAPS, FAR *LPDVCAPS, FAR *PDVCAPS;

typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  LONG lRecordVolume;
  LONG lPlaybackVolume;
  DWORD dwThreshold;
  DWORD dwBufferQuality;
  DWORD dwBufferAggressiveness;
  DWORD dwNotifyPeriod;
} DVCLIENTCONFIG, FAR *LPDVCLIENTCONFIG, FAR *PDVCLIENTCONFIG;

typedef struct {
  DWORD dwSize;
  GUID guidType;
  LPWSTR lpszName;
  LPWSTR lpszDescription;
  DWORD dwFlags;
  DWORD dwMaxBitsPerSecond;
} DVCOMPRESSIONINFO, FAR *LPDVCOMPRESSIONINFO, FAR *PDVCOMPRESSIONINFO;

typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwSessionType;
  GUID guidCT;
  DWORD dwBufferQuality;
  DWORD dwBufferAggressiveness;
} DVSESSIONDESC, FAR *LPDVSESSIONDESC, FAR *PDVSESSIONDESC;

typedef struct {
  DWORD dwSize;
  DWORD dwFlags;
  GUID guidPlaybackDevice;
  LPDIRECTSOUND lpdsPlaybackDevice;
  GUID guidCaptureDevice;
  LPDIRECTSOUNDCAPTURE lpdsCaptureDevice;
  HWND hwndAppWindow;
  LPDIRECTSOUNDBUFFER lpdsMainBuffer;
  DWORD dwMainBufferFlags;
  DWORD dwMainBufferPriority;
} DVSOUNDDEVICECONFIG, FAR *LPDVSOUNDDEVICECONFIG, FAR *PDVSOUNDDEVICECONFIG;

/* ---- The messages ---- */

typedef struct {
  DWORD dwSize;
  HRESULT hrResult;
} DVMSG_CONNECTRESULT, FAR *LPDVMSG_CONNECTRESULT, FAR *PDVMSG_CONNECTRESULT;

typedef struct {
  DWORD dwSize;
  DVID dvidPlayer;
  DWORD dwFlags;
  PVOID pvPlayerContext;
} DVMSG_CREATEVOICEPLAYER, FAR *LPDVMSG_CREATEVOICEPLAYER, FAR *PDVMSG_CREATEVOICEPLAYER;

typedef struct {
  DWORD dwSize;
  DVID dvidPlayer;
  PVOID pvPlayerContext;
} DVMSG_DELETEVOICEPLAYER, FAR *LPDVMSG_DELETEVOICEPLAYER, FAR *PDVMSG_DELETEVOICEPLAYER;

typedef struct {
  DWORD dwSize;
  HRESULT hrResult;
} DVMSG_DISCONNECTRESULT, FAR *LPDVMSG_DISCONNECTRESULT, FAR *PDVMSG_DISCONNECTRESULT;

typedef struct {
  DWORD dwSize;
  DVID dvidNewHostID;
  LPDIRECTPLAYVOICESERVER pdvServerInterface;
} DVMSG_HOSTMIGRATED, FAR *LPDVMSG_HOSTMIGRATED, FAR *PDVMSG_HOSTMIGRATED;

typedef struct {
  DWORD dwSize;
  DWORD dwPeakLevel;
  LONG lRecordVolume;
  PVOID pvLocalPlayerContext;
} DVMSG_INPUTLEVEL, FAR *LPDVMSG_INPUTLEVEL, FAR *PDVMSG_INPUTLEVEL;

typedef struct {
  DWORD dwSize;
  DWORD dwPeakLevel;
  LONG lOutputVolume;
  PVOID pvLocalPlayerContext;
} DVMSG_OUTPUTLEVEL, FAR *LPDVMSG_OUTPUTLEVEL, FAR *PDVMSG_OUTPUTLEVEL;

typedef struct {
  DWORD dwSize;
  DVID dvidSourcePlayerID;
  DWORD dwPeakLevel;
  PVOID pvPlayerContext;
} DVMSG_PLAYEROUTPUTLEVEL, FAR *LPDVMSG_PLAYEROUTPUTLEVEL, FAR *PDVMSG_PLAYEROUTPUTLEVEL;

typedef struct {
  DWORD dwSize;
  DVID dvidSourcePlayerID;
  PVOID pvPlayerContext;
} DVMSG_PLAYERVOICESTART, FAR *LPDVMSG_PLAYERVOICESTART, FAR *PDVMSG_PLAYERVOICESTART;

typedef struct {
  DWORD dwSize;
  DVID dvidSourcePlayerID;
  PVOID pvPlayerContext;
} DVMSG_PLAYERVOICESTOP, FAR *LPDVMSG_PLAYERVOICESTOP, FAR *PDVMSG_PLAYERVOICESTOP;

typedef struct {
  DWORD dwSize;
  DWORD dwPeakLevel;
  PVOID pvLocalPlayerContext;
} DVMSG_RECORDSTART, FAR *LPDVMSG_RECORDSTART, FAR *PDVMSG_RECORDSTART;

typedef struct {
  DWORD dwSize;
  DWORD dwPeakLevel;
  PVOID pvLocalPlayerContext;
} DVMSG_RECORDSTOP, FAR *LPDVMSG_RECORDSTOP, FAR *PDVMSG_RECORDSTOP;

typedef struct {
  DWORD dwSize;
  HRESULT hrResult;
} DVMSG_SESSIONLOST, FAR *LPDVMSG_SESSIONLOST, FAR *PDVMSG_SESSIONLOST;

typedef struct {
  DWORD dwSize;
  DWORD dwNumTargets;
  PDVID pdvidTargets;
} DVMSG_SETTARGETS, FAR *LPDVMSG_SETTARGETS, FAR *PDVMSG_SETTARGETS;

typedef struct {
  DWORD dwSize;
  PVOID pvContext;
  PDVMESSAGEHANDLER pMessageHandler;
} DVMSG_LOCALHOSTSETUP, FAR *LPDVMSG_LOCALHOSTSETUP, FAR *PDVMSG_LOCALHOSTSETUP;

typedef struct {
  DWORD dwSize;
} DVMSG_LOSTFOCUS, DVMSG_GAINFOCUS, FAR *LPDVMSG_LOSTFOCUS, FAR *PDVMSG_LOSTFOCUS,
    FAR *LPDVMSG_GAINFOCUS, FAR *PDVMSG_GAINFOCUS;

/* ---- Interfaces ---- */

#undef INTERFACE
#define INTERFACE IDirectPlayVoiceClient
DECLARE_INTERFACE_(IDirectPlayVoiceClient, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ LPUNKNOWN, PDVMESSAGEHANDLER, PVOID, LPDWORD, DWORD) PURE;
  STDMETHOD(Connect)(THIS_ PDVSOUNDDEVICECONFIG, PDVCLIENTCONFIG, DWORD) PURE;
  STDMETHOD(Disconnect)(THIS_ DWORD) PURE;
  STDMETHOD(GetSessionDesc)(THIS_ PDVSESSIONDESC) PURE;
  STDMETHOD(GetClientConfig)(THIS_ PDVCLIENTCONFIG) PURE;
  STDMETHOD(SetClientConfig)(THIS_ PDVCLIENTCONFIG) PURE;
  STDMETHOD(GetCaps)(THIS_ PDVCAPS) PURE;
  STDMETHOD(GetCompressionTypes)(THIS_ LPVOID, LPDWORD, LPDWORD, DWORD) PURE;
  STDMETHOD(SetTransmitTargets)(THIS_ PDVID, DWORD, DWORD) PURE;
  STDMETHOD(GetTransmitTargets)(THIS_ PDVID, LPDWORD, DWORD) PURE;
  STDMETHOD(Create3DSoundBuffer)(THIS_ DVID, LPDIRECTSOUNDBUFFER, DWORD, DWORD,
                                 LPDIRECTSOUND3DBUFFER FAR *) PURE;
  STDMETHOD(Delete3DSoundBuffer)(THIS_ DVID, LPDIRECTSOUND3DBUFFER FAR *) PURE;
  STDMETHOD(SetNotifyMask)(THIS_ LPDWORD, DWORD) PURE;
  STDMETHOD(GetSoundDeviceConfig)(THIS_ PDVSOUNDDEVICECONFIG, LPDWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectPlayVoiceServer
DECLARE_INTERFACE_(IDirectPlayVoiceServer, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ LPUNKNOWN, PDVMESSAGEHANDLER, PVOID, LPDWORD, DWORD) PURE;
  STDMETHOD(StartSession)(THIS_ PDVSESSIONDESC, DWORD) PURE;
  STDMETHOD(StopSession)(THIS_ DWORD) PURE;
  STDMETHOD(GetSessionDesc)(THIS_ PDVSESSIONDESC) PURE;
  STDMETHOD(SetSessionDesc)(THIS_ PDVSESSIONDESC) PURE;
  STDMETHOD(GetCaps)(THIS_ PDVCAPS) PURE;
  STDMETHOD(GetCompressionTypes)(THIS_ LPVOID, LPDWORD, LPDWORD, DWORD) PURE;
  STDMETHOD(SetTransmitTargets)(THIS_ DVID, PDVID, DWORD, DWORD) PURE;
  STDMETHOD(GetTransmitTargets)(THIS_ DVID, PDVID, LPDWORD, DWORD) PURE;
  STDMETHOD(SetNotifyMask)(THIS_ LPDWORD, DWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectPlayVoiceTest
DECLARE_INTERFACE_(IDirectPlayVoiceTest, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CheckAudioSetup)(THIS_ const GUID FAR *, const GUID FAR *, HWND, DWORD) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectPlayVoiceClient_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlayVoiceClient_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlayVoiceClient_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlayVoiceClient_Initialize(p, a, b, c, d, e) (p)->lpVtbl->Initialize(p, a, b, c, d, e)
#define IDirectPlayVoiceClient_Connect(p, a, b, c) (p)->lpVtbl->Connect(p, a, b, c)
#define IDirectPlayVoiceClient_Disconnect(p, a) (p)->lpVtbl->Disconnect(p, a)
#define IDirectPlayVoiceClient_GetSessionDesc(p, a) (p)->lpVtbl->GetSessionDesc(p, a)
#define IDirectPlayVoiceClient_GetClientConfig(p, a) (p)->lpVtbl->GetClientConfig(p, a)
#define IDirectPlayVoiceClient_SetClientConfig(p, a) (p)->lpVtbl->SetClientConfig(p, a)
#define IDirectPlayVoiceClient_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectPlayVoiceClient_GetCompressionTypes(p, a, b, c, d)                                  \
  (p)->lpVtbl->GetCompressionTypes(p, a, b, c, d)
#define IDirectPlayVoiceClient_SetTransmitTargets(p, a, b, c)                                      \
  (p)->lpVtbl->SetTransmitTargets(p, a, b, c)
#define IDirectPlayVoiceClient_GetTransmitTargets(p, a, b, c)                                      \
  (p)->lpVtbl->GetTransmitTargets(p, a, b, c)
#define IDirectPlayVoiceClient_Create3DSoundBuffer(p, a, b, c, d, e)                               \
  (p)->lpVtbl->Create3DSoundBuffer(p, a, b, c, d, e)
#define IDirectPlayVoiceClient_Delete3DSoundBuffer(p, a, b) (p)->lpVtbl->Delete3DSoundBuffer(p, a, b)
#define IDirectPlayVoiceClient_SetNotifyMask(p, a, b) (p)->lpVtbl->SetNotifyMask(p, a, b)
#define IDirectPlayVoiceClient_GetSoundDeviceConfig(p, a, b)                                       \
  (p)->lpVtbl->GetSoundDeviceConfig(p, a, b)
#define IDirectPlayVoiceServer_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlayVoiceServer_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlayVoiceServer_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlayVoiceServer_Initialize(p, a, b, c, d, e) (p)->lpVtbl->Initialize(p, a, b, c, d, e)
#define IDirectPlayVoiceServer_StartSession(p, a, b) (p)->lpVtbl->StartSession(p, a, b)
#define IDirectPlayVoiceServer_StopSession(p, a) (p)->lpVtbl->StopSession(p, a)
#define IDirectPlayVoiceServer_GetSessionDesc(p, a) (p)->lpVtbl->GetSessionDesc(p, a)
#define IDirectPlayVoiceServer_SetSessionDesc(p, a) (p)->lpVtbl->SetSessionDesc(p, a)
#define IDirectPlayVoiceServer_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectPlayVoiceServer_GetCompressionTypes(p, a, b, c, d)                                  \
  (p)->lpVtbl->GetCompressionTypes(p, a, b, c, d)
#define IDirectPlayVoiceServer_SetTransmitTargets(p, a, b, c, d)                                   \
  (p)->lpVtbl->SetTransmitTargets(p, a, b, c, d)
#define IDirectPlayVoiceServer_GetTransmitTargets(p, a, b, c, d)                                   \
  (p)->lpVtbl->GetTransmitTargets(p, a, b, c, d)
#define IDirectPlayVoiceServer_SetNotifyMask(p, a, b) (p)->lpVtbl->SetNotifyMask(p, a, b)
#define IDirectPlayVoiceTest_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectPlayVoiceTest_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectPlayVoiceTest_Release(p) (p)->lpVtbl->Release(p)
#define IDirectPlayVoiceTest_CheckAudioSetup(p, a, b, c, d) (p)->lpVtbl->CheckAudioSetup(p, a, b, c, d)
#endif

/* softgfx has no COM registry: DirectPlayVoiceCreate (of DirectX 8.0)
 * makes a voice object from its interface ID. */
HRESULT WINAPI DirectPlayVoiceCreate(const GUID FAR *iid, void FAR *FAR *out, IUnknown FAR *outer);

#ifdef __cplusplus
}
#endif

#endif /* __DVOICE_INCLUDED__ */
