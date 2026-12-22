/* dmusicc.h - the core of DirectMusic, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectMusic API reference. It
 * has the types, the constants and the interfaces IDirectMusic,
 * IDirectMusic8, IDirectMusic2, IDirectMusicBuffer, IDirectMusicPort,
 * IDirectMusicThru, IDirectMusicPortDownload,
 * IDirectMusicDownload, IDirectMusicInstrument,
 * IDirectMusicDownloadedInstrument, IDirectMusicCollection and
 * IReferenceClock.
 *
 * softgfx has no CoCreateInstance for DirectMusic. Use
 * SgfxDirectMusicCreate with the class ID. See docs/directmusic.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _DMUSICC_
#define _DMUSICC_

#include "dls1.h"
#include "dmdls.h"
#include "dmerror.h"
#include "dmusbuff.h"
#include "dsound.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DMUS_MAX_DESCRIPTION 128
#define DMUS_MAX_DRIVER 128


typedef struct IDirectMusic FAR *LPDIRECTMUSIC;
typedef struct IDirectMusic8 FAR *LPDIRECTMUSIC8;
typedef struct IDirectMusicBuffer FAR *LPDIRECTMUSICBUFFER;
typedef struct IDirectMusicPort FAR *LPDIRECTMUSICPORT;
typedef struct IDirectMusicThru FAR *LPDIRECTMUSICTHRU;
typedef struct IDirectMusicPortDownload FAR *LPDIRECTMUSICPORTDOWNLOAD;
typedef struct IDirectMusicDownload FAR *LPDIRECTMUSICDOWNLOAD;
typedef struct IDirectMusicInstrument FAR *LPDIRECTMUSICINSTRUMENT;
typedef struct IDirectMusicDownloadedInstrument FAR *LPDIRECTMUSICDOWNLOADEDINSTRUMENT;
typedef struct IDirectMusicCollection FAR *LPDIRECTMUSICCOLLECTION;
typedef struct IReferenceClock FAR *LPREFERENCECLOCK;
typedef struct IDirectMusicBuffer FAR *PDIRECTMUSICBUFFER;
typedef struct IDirectMusicPort FAR *PDIRECTMUSICPORT;

/* Windows 3.x has no Unicode types. */
#if defined(SGFX_WINDOWS) && !defined(_WIN32) && !defined(SGFX_WCHAR_DEFINED)
#define SGFX_WCHAR_DEFINED
typedef unsigned short WCHAR;
typedef WCHAR FAR *LPWSTR;
typedef const WCHAR FAR *LPCWSTR;
#endif
#if !defined(_WIN32) && !defined(SGFX_OVERLAPPED_DEFINED)
#define SGFX_OVERLAPPED_DEFINED
typedef struct _OVERLAPPED FAR *LPOVERLAPPED;
#endif

/* ---- Class IDs and interface IDs ---- */

DEFINE_GUID(CLSID_DirectMusic, 0x636B9F10, 0x0C7D, 0x11D1, 0x95, 0xB2, 0x00, 0x20, 0xAF, 0xDC, 0x74,
            0x21);
DEFINE_GUID(CLSID_DirectMusicCollection, 0x480FF4B0, 0x28B2, 0x11D1, 0xBE, 0xF7, 0x00, 0xC0, 0x4F,
            0xBF, 0x8F, 0xEF);
DEFINE_GUID(CLSID_DirectMusicSynth, 0x58C2B4D0, 0x46E7, 0x11D1, 0x89, 0xAC, 0x00, 0xA0, 0xC9, 0x05,
            0x41, 0x29);

DEFINE_GUID(IID_IDirectMusic, 0x6536115A, 0x7B2D, 0x11D2, 0xBA, 0x18, 0x00, 0x00, 0xF8, 0x75, 0xAC,
            0x12);
DEFINE_GUID(IID_IDirectMusic2, 0x6FC2CAE1, 0xBC78, 0x11D2, 0xAF, 0xA6, 0x00, 0xAA, 0x00, 0x24, 0xD8,
            0xB6);
DEFINE_GUID(IID_IDirectMusic8, 0x2D3629F7, 0x813D, 0x4939, 0x85, 0x08, 0xF0, 0x5C, 0x6B, 0x75, 0xFD,
            0x97);
DEFINE_GUID(IID_IDirectMusicBuffer, 0xD2AC2878, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicPort, 0x08F2D8C9, 0x37C2, 0x11D2, 0xB9, 0xF9, 0x00, 0x00, 0xF8, 0x75,
            0xAC, 0x12);
DEFINE_GUID(IID_IDirectMusicThru, 0xCED153E7, 0x3606, 0x11D2, 0xB9, 0xF9, 0x00, 0x00, 0xF8, 0x75,
            0xAC, 0x12);
DEFINE_GUID(IID_IDirectMusicPortDownload, 0xD2AC287A, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicDownload, 0xD2AC287B, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicCollection, 0xD2AC287C, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicInstrument, 0xD2AC287D, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicDownloadedInstrument, 0xD2AC287E, 0xB39B, 0x11D1, 0x87, 0x04, 0x00,
            0x60, 0x08, 0x93, 0xB1, 0xBD);
DEFINE_GUID(IID_IReferenceClock, 0x56A86897, 0x0AD4, 0x11CE, 0xB0, 0x3A, 0x00, 0x20, 0xAF, 0x0B,
            0xA7, 0x70);

/* The format of the events in a buffer (GUID_NULL means the same). */
DEFINE_GUID(KSDATAFORMAT_SUBTYPE_DIRECTMUSIC, 0x1D262760, 0xE957, 0x11CF, 0xA5, 0xD6, 0x28, 0xDB,
            0x04, 0xC1, 0x00, 0x00);
/* The master clock of softgfx: the system clock. */
DEFINE_GUID(GUID_SgfxSysClock, 0x5F1C3A21, 0x7B6E, 0x4E2A, 0x9D, 0x41, 0x73, 0x6F, 0x66, 0x74, 0x67,
            0x78);
/* The port of softgfx: its software synthesizer. */
DEFINE_GUID(GUID_SgfxSynthPort, 0x5F1C3A20, 0x7B6E, 0x4E2A, 0x9D, 0x41, 0x73, 0x6F, 0x66, 0x74,
            0x67, 0x78);

/* ---- Ports ---- */

#define DMUS_EFFECT_NONE 0x00000000
#define DMUS_EFFECT_REVERB 0x00000001
#define DMUS_EFFECT_CHORUS 0x00000002
#define DMUS_EFFECT_DELAY 0x00000004

#define DMUS_PC_INPUTCLASS 0
#define DMUS_PC_OUTPUTCLASS 1

#define DMUS_PC_DLS 0x00000001
#define DMUS_PC_EXTERNAL 0x00000002
#define DMUS_PC_SOFTWARESYNTH 0x00000004
#define DMUS_PC_MEMORYSIZEFIXED 0x00000008
#define DMUS_PC_GMINHARDWARE 0x00000010
#define DMUS_PC_GSINHARDWARE 0x00000020
#define DMUS_PC_REVERB 0x00000040
#define DMUS_PC_DIRECTSOUND 0x00000080
#define DMUS_PC_SHAREABLE 0x00000100
#define DMUS_PC_DLS2 0x00000200
#define DMUS_PC_AUDIOPATH 0x00000400
#define DMUS_PC_WAVE 0x00000800
#define DMUS_PC_XGINHARDWARE 0x00001000
#define DMUS_PC_SYSTEMMEMORY 0x7FFFFFFF

#define DMUS_PORT_WINMM_DRIVER 0
#define DMUS_PORT_USER_MODE_SYNTH 1
#define DMUS_PORT_KERNEL_MODE 2

typedef struct _DMUS_PORTCAPS {
  DWORD dwSize;
  DWORD dwFlags;
  GUID guidPort;
  DWORD dwClass;
  DWORD dwType;
  DWORD dwMemorySize;
  DWORD dwMaxChannelGroups;
  DWORD dwMaxVoices;
  DWORD dwMaxAudioChannels;
  DWORD dwEffectFlags;
  WCHAR wszDescription[DMUS_MAX_DESCRIPTION];
} DMUS_PORTCAPS, FAR *LPDMUS_PORTCAPS;

#define DMUS_PORTPARAMS_VOICES 0x00000001
#define DMUS_PORTPARAMS_CHANNELGROUPS 0x00000002
#define DMUS_PORTPARAMS_AUDIOCHANNELS 0x00000004
#define DMUS_PORTPARAMS_SAMPLERATE 0x00000008
#define DMUS_PORTPARAMS_EFFECTS 0x00000020
#define DMUS_PORTPARAMS_SHARE 0x00000040
#define DMUS_PORTPARAMS_FEATURES 0x00000080

#define DMUS_PORT_FEATURE_AUDIOPATH 0x00000001
#define DMUS_PORT_FEATURE_STREAMING 0x00000002

typedef struct _DMUS_PORTPARAMS {
  DWORD dwSize;
  DWORD dwValidParams;
  DWORD dwVoices;
  DWORD dwChannelGroups;
  DWORD dwAudioChannels;
  DWORD dwSampleRate;
  DWORD dwEffectFlags;
  BOOL fShare;
} DMUS_PORTPARAMS7;

typedef struct _DMUS_PORTPARAMS8 {
  DWORD dwSize;
  DWORD dwValidParams;
  DWORD dwVoices;
  DWORD dwChannelGroups;
  DWORD dwAudioChannels;
  DWORD dwSampleRate;
  DWORD dwEffectFlags;
  BOOL fShare;
  DWORD dwFeatures;
} DMUS_PORTPARAMS8;

typedef DMUS_PORTPARAMS8 DMUS_PORTPARAMS;
typedef DMUS_PORTPARAMS FAR *LPDMUS_PORTPARAMS;

#define DMUS_SYNTHSTATS_VOICES (1 << 0)
#define DMUS_SYNTHSTATS_TOTAL_CPU (1 << 1)
#define DMUS_SYNTHSTATS_CPU_PER_VOICE (1 << 2)
#define DMUS_SYNTHSTATS_LOST_NOTES (1 << 3)
#define DMUS_SYNTHSTATS_PEAK_VOLUME (1 << 4)
#define DMUS_SYNTHSTATS_FREE_MEMORY (1 << 5)
#define DMUS_SYNTHSTATS_SYSTEMMEMORY DMUS_PC_SYSTEMMEMORY

typedef struct _DMUS_SYNTHSTATS {
  DWORD dwSize;
  DWORD dwValidStats;
  DWORD dwVoices;
  DWORD dwTotalCPU;
  DWORD dwCPUPerVoice;
  DWORD dwLostNotes;
  DWORD dwFreeMemory;
  LONG lPeakVolume;
} DMUS_SYNTHSTATS, FAR *LPDMUS_SYNTHSTATS;

typedef struct _DMUS_SYNTHSTATS8 {
  DWORD dwSize;
  DWORD dwValidStats;
  DWORD dwVoices;
  DWORD dwTotalCPU;
  DWORD dwCPUPerVoice;
  DWORD dwLostNotes;
  DWORD dwFreeMemory;
  LONG lPeakVolume;
  DWORD dwSynthMemUse;
} DMUS_SYNTHSTATS8, FAR *LPDMUS_SYNTHSTATS8;

/* The channel priorities. */
#define DAUD_CRITICAL_VOICE_PRIORITY 0xF0000000UL
#define DAUD_HIGH_VOICE_PRIORITY 0xC0000000UL
#define DAUD_STANDARD_VOICE_PRIORITY 0x80000000UL
#define DAUD_LOW_VOICE_PRIORITY 0x40000000UL
#define DAUD_PERSIST_VOICE_PRIORITY 0x10000000UL
#define DAUD_CHAN1_VOICE_PRIORITY_OFFSET 0x0000000EUL
#define DAUD_CHAN10_VOICE_PRIORITY_OFFSET 0x0000000FUL
#define DAUD_CHAN16_VOICE_PRIORITY_OFFSET 0x00000000UL

/* ---- Buffers ---- */

typedef struct _DMUS_BUFFERDESC {
  DWORD dwSize;
  DWORD dwFlags;
  GUID guidBufferFormat;
  DWORD cbBuffer;
} DMUS_BUFFERDESC, FAR *LPDMUS_BUFFERDESC;

/* ---- Clocks ---- */

typedef enum { DMUS_CLOCK_SYSTEM = 0, DMUS_CLOCK_WAVE = 1 } DMUS_CLOCKTYPE;

#define DMUS_CLOCKF_GLOBAL 0x00000001

typedef struct _DMUS_CLOCKINFO7 {
  DWORD dwSize;
  DMUS_CLOCKTYPE ctType;
  GUID guidClock;
  WCHAR wszDescription[DMUS_MAX_DESCRIPTION];
} DMUS_CLOCKINFO7, FAR *LPDMUS_CLOCKINFO7;

typedef struct _DMUS_CLOCKINFO8 {
  DWORD dwSize;
  DMUS_CLOCKTYPE ctType;
  GUID guidClock;
  WCHAR wszDescription[DMUS_MAX_DESCRIPTION];
  DWORD dwFlags;
} DMUS_CLOCKINFO8, FAR *LPDMUS_CLOCKINFO8;

typedef DMUS_CLOCKINFO8 DMUS_CLOCKINFO;
typedef DMUS_CLOCKINFO FAR *LPDMUS_CLOCKINFO;

/* ---- Interfaces ---- */

#ifndef __IReferenceClock_INTERFACE_DEFINED__
#define __IReferenceClock_INTERFACE_DEFINED__
#undef INTERFACE
#define INTERFACE IReferenceClock
DECLARE_INTERFACE_(IReferenceClock, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetTime)(THIS_ REFERENCE_TIME FAR * pTime) PURE;
  STDMETHOD(AdviseTime)
  (THIS_ REFERENCE_TIME baseTime, REFERENCE_TIME streamTime, HANDLE hEvent,
   DWORD FAR * pdwAdviseCookie) PURE;
  STDMETHOD(AdvisePeriodic)
  (THIS_ REFERENCE_TIME startTime, REFERENCE_TIME periodTime, HANDLE hSemaphore,
   DWORD FAR * pdwAdviseCookie) PURE;
  STDMETHOD(Unadvise)(THIS_ DWORD dwAdviseCookie) PURE;
};
#undef INTERFACE
#endif

#undef INTERFACE
#define INTERFACE IDirectMusic
DECLARE_INTERFACE_(IDirectMusic, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(EnumPort)(THIS_ DWORD dwIndex, LPDMUS_PORTCAPS pPortCaps) PURE;
  STDMETHOD(CreateMusicBuffer)
  (THIS_ LPDMUS_BUFFERDESC pBufferDesc, LPDIRECTMUSICBUFFER FAR * ppBuffer, LPUNKNOWN pUnkOuter)
      PURE;
  STDMETHOD(CreatePort)
  (THIS_ REFCLSID rclsidPort, LPDMUS_PORTPARAMS pPortParams, LPDIRECTMUSICPORT FAR * ppPort,
   LPUNKNOWN pUnkOuter) PURE;
  STDMETHOD(EnumMasterClock)(THIS_ DWORD dwIndex, LPDMUS_CLOCKINFO lpClockInfo) PURE;
  STDMETHOD(GetMasterClock)
  (THIS_ LPGUID pguidClock, IReferenceClock FAR * FAR * ppReferenceClock) PURE;
  STDMETHOD(SetMasterClock)(THIS_ REFGUID rguidClock) PURE;
  STDMETHOD(Activate)(THIS_ BOOL fEnable) PURE;
  STDMETHOD(GetDefaultPort)(THIS_ LPGUID pguidPort) PURE;
  STDMETHOD(SetDirectSound)(THIS_ LPDIRECTSOUND pDirectSound, HWND hWnd) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusic8
DECLARE_INTERFACE_(IDirectMusic8, IDirectMusic) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(EnumPort)(THIS_ DWORD dwIndex, LPDMUS_PORTCAPS pPortCaps) PURE;
  STDMETHOD(CreateMusicBuffer)
  (THIS_ LPDMUS_BUFFERDESC pBufferDesc, LPDIRECTMUSICBUFFER FAR * ppBuffer, LPUNKNOWN pUnkOuter)
      PURE;
  STDMETHOD(CreatePort)
  (THIS_ REFCLSID rclsidPort, LPDMUS_PORTPARAMS pPortParams, LPDIRECTMUSICPORT FAR * ppPort,
   LPUNKNOWN pUnkOuter) PURE;
  STDMETHOD(EnumMasterClock)(THIS_ DWORD dwIndex, LPDMUS_CLOCKINFO lpClockInfo) PURE;
  STDMETHOD(GetMasterClock)
  (THIS_ LPGUID pguidClock, IReferenceClock FAR * FAR * ppReferenceClock) PURE;
  STDMETHOD(SetMasterClock)(THIS_ REFGUID rguidClock) PURE;
  STDMETHOD(Activate)(THIS_ BOOL fEnable) PURE;
  STDMETHOD(GetDefaultPort)(THIS_ LPGUID pguidPort) PURE;
  STDMETHOD(SetDirectSound)(THIS_ LPDIRECTSOUND pDirectSound, HWND hWnd) PURE;
  STDMETHOD(SetExternalMasterClock)(THIS_ IReferenceClock FAR * pClock) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicBuffer
DECLARE_INTERFACE_(IDirectMusicBuffer, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Flush)(THIS) PURE;
  STDMETHOD(TotalTime)(THIS_ LPREFERENCE_TIME prtTime) PURE;
  STDMETHOD(PackStructured)
  (THIS_ REFERENCE_TIME rt, DWORD dwChannelGroup, DWORD dwChannelMessage) PURE;
  STDMETHOD(PackUnstructured)
  (THIS_ REFERENCE_TIME rt, DWORD dwChannelGroup, DWORD cb, LPBYTE lpb) PURE;
  STDMETHOD(ResetReadPtr)(THIS) PURE;
  STDMETHOD(GetNextEvent)
  (THIS_ LPREFERENCE_TIME prt, LPDWORD pdwChannelGroup, LPDWORD pdwLength, LPBYTE FAR * ppData)
      PURE;
  STDMETHOD(GetRawBufferPtr)(THIS_ LPBYTE FAR * ppData) PURE;
  STDMETHOD(GetStartTime)(THIS_ LPREFERENCE_TIME prt) PURE;
  STDMETHOD(GetUsedBytes)(THIS_ LPDWORD pcb) PURE;
  STDMETHOD(GetMaxBytes)(THIS_ LPDWORD pcb) PURE;
  STDMETHOD(GetBufferFormat)(THIS_ LPGUID pGuidFormat) PURE;
  STDMETHOD(SetStartTime)(THIS_ REFERENCE_TIME rt) PURE;
  STDMETHOD(SetUsedBytes)(THIS_ DWORD cb) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicInstrument
DECLARE_INTERFACE_(IDirectMusicInstrument, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetPatch)(THIS_ DWORD FAR * pdwPatch) PURE;
  STDMETHOD(SetPatch)(THIS_ DWORD dwPatch) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicDownloadedInstrument
DECLARE_INTERFACE_(IDirectMusicDownloadedInstrument, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicCollection
DECLARE_INTERFACE_(IDirectMusicCollection, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetInstrument)
  (THIS_ DWORD dwPatch, IDirectMusicInstrument FAR * FAR * ppInstrument) PURE;
  STDMETHOD(EnumInstrument)
  (THIS_ DWORD dwIndex, DWORD FAR * pdwPatch, LPWSTR pwszName, DWORD dwNameLen) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicDownload
DECLARE_INTERFACE_(IDirectMusicDownload, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetBuffer)(THIS_ void FAR *FAR *ppvBuffer, DWORD FAR *pdwSize) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicPortDownload
DECLARE_INTERFACE_(IDirectMusicPortDownload, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetBuffer)(THIS_ DWORD dwDLId, IDirectMusicDownload FAR * FAR * ppIDMDownload) PURE;
  STDMETHOD(AllocateBuffer)
  (THIS_ DWORD dwSize, IDirectMusicDownload FAR * FAR * ppIDMDownload) PURE;
  STDMETHOD(GetDLId)(THIS_ DWORD FAR * pdwStartDLId, DWORD dwCount) PURE;
  STDMETHOD(GetAppend)(THIS_ DWORD FAR * pdwAppend) PURE;
  STDMETHOD(Download)(THIS_ IDirectMusicDownload FAR * pIDMDownload) PURE;
  STDMETHOD(Unload)(THIS_ IDirectMusicDownload FAR * pIDMDownload) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicPort
DECLARE_INTERFACE_(IDirectMusicPort, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(PlayBuffer)(THIS_ LPDIRECTMUSICBUFFER pBuffer) PURE;
  STDMETHOD(SetReadNotificationHandle)(THIS_ HANDLE hEvent) PURE;
  STDMETHOD(Read)(THIS_ LPDIRECTMUSICBUFFER pBuffer) PURE;
  STDMETHOD(DownloadInstrument)
  (THIS_ IDirectMusicInstrument FAR * pInstrument,
   IDirectMusicDownloadedInstrument FAR * FAR * ppDownloadedInstrument,
   DMUS_NOTERANGE FAR * pNoteRanges, DWORD dwNumNoteRanges) PURE;
  STDMETHOD(UnloadInstrument)
  (THIS_ IDirectMusicDownloadedInstrument FAR * pDownloadedInstrument) PURE;
  STDMETHOD(GetLatencyClock)(THIS_ IReferenceClock FAR * FAR * ppClock) PURE;
  STDMETHOD(GetRunningStats)(THIS_ LPDMUS_SYNTHSTATS pStats) PURE;
  STDMETHOD(Compact)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDMUS_PORTCAPS pPortCaps) PURE;
  STDMETHOD(DeviceIoControl)
  (THIS_ DWORD dwIoControlCode, LPVOID lpInBuffer, DWORD nInBufferSize, LPVOID lpOutBuffer,
   DWORD nOutBufferSize, LPDWORD lpBytesReturned, LPOVERLAPPED lpOverlapped) PURE;
  STDMETHOD(SetNumChannelGroups)(THIS_ DWORD dwChannelGroups) PURE;
  STDMETHOD(GetNumChannelGroups)(THIS_ LPDWORD pdwChannelGroups) PURE;
  STDMETHOD(Activate)(THIS_ BOOL fActive) PURE;
  STDMETHOD(SetChannelPriority)(THIS_ DWORD dwChannelGroup, DWORD dwChannel, DWORD dwPriority) PURE;
  STDMETHOD(GetChannelPriority)
  (THIS_ DWORD dwChannelGroup, DWORD dwChannel, LPDWORD pdwPriority) PURE;
  STDMETHOD(SetDirectSound)
  (THIS_ LPDIRECTSOUND pDirectSound, LPDIRECTSOUNDBUFFER pDirectSoundBuffer) PURE;
  STDMETHOD(GetFormat)
  (THIS_ LPWAVEFORMATEX pWaveFormatEx, LPDWORD pdwWaveFormatExSize, LPDWORD pdwBufferSize) PURE;
};
#undef INTERFACE

#undef INTERFACE
#define INTERFACE IDirectMusicThru
DECLARE_INTERFACE_(IDirectMusicThru, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(ThruChannel)
  (THIS_ DWORD dwSourceChannelGroup, DWORD dwSourceChannel, DWORD dwDestinationChannelGroup,
   DWORD dwDestinationChannel, LPDIRECTMUSICPORT pDestinationPort) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IReferenceClock_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IReferenceClock_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IReferenceClock_Release(p) (p)->lpVtbl->Release(p)
#define IReferenceClock_GetTime(p, a) (p)->lpVtbl->GetTime(p, a)
#define IReferenceClock_AdviseTime(p, a, b, c, d) (p)->lpVtbl->AdviseTime(p, a, b, c, d)
#define IReferenceClock_AdvisePeriodic(p, a, b, c, d) (p)->lpVtbl->AdvisePeriodic(p, a, b, c, d)
#define IReferenceClock_Unadvise(p, a) (p)->lpVtbl->Unadvise(p, a)

#define IDirectMusic_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusic_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusic_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusic_EnumPort(p, a, b) (p)->lpVtbl->EnumPort(p, a, b)
#define IDirectMusic_CreateMusicBuffer(p, a, b, c) (p)->lpVtbl->CreateMusicBuffer(p, a, b, c)
#define IDirectMusic_CreatePort(p, a, b, c, d) (p)->lpVtbl->CreatePort(p, a, b, c, d)
#define IDirectMusic_EnumMasterClock(p, a, b) (p)->lpVtbl->EnumMasterClock(p, a, b)
#define IDirectMusic_GetMasterClock(p, a, b) (p)->lpVtbl->GetMasterClock(p, a, b)
#define IDirectMusic_SetMasterClock(p, a) (p)->lpVtbl->SetMasterClock(p, a)
#define IDirectMusic_Activate(p, a) (p)->lpVtbl->Activate(p, a)
#define IDirectMusic_GetDefaultPort(p, a) (p)->lpVtbl->GetDefaultPort(p, a)
#define IDirectMusic_SetDirectSound(p, a, b) (p)->lpVtbl->SetDirectSound(p, a, b)

#define IDirectMusic8_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusic8_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusic8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusic8_EnumPort(p, a, b) (p)->lpVtbl->EnumPort(p, a, b)
#define IDirectMusic8_CreateMusicBuffer(p, a, b, c) (p)->lpVtbl->CreateMusicBuffer(p, a, b, c)
#define IDirectMusic8_CreatePort(p, a, b, c, d) (p)->lpVtbl->CreatePort(p, a, b, c, d)
#define IDirectMusic8_EnumMasterClock(p, a, b) (p)->lpVtbl->EnumMasterClock(p, a, b)
#define IDirectMusic8_GetMasterClock(p, a, b) (p)->lpVtbl->GetMasterClock(p, a, b)
#define IDirectMusic8_SetMasterClock(p, a) (p)->lpVtbl->SetMasterClock(p, a)
#define IDirectMusic8_Activate(p, a) (p)->lpVtbl->Activate(p, a)
#define IDirectMusic8_GetDefaultPort(p, a) (p)->lpVtbl->GetDefaultPort(p, a)
#define IDirectMusic8_SetDirectSound(p, a, b) (p)->lpVtbl->SetDirectSound(p, a, b)
#define IDirectMusic8_SetExternalMasterClock(p, a) (p)->lpVtbl->SetExternalMasterClock(p, a)

#define IDirectMusicBuffer_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicBuffer_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicBuffer_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicBuffer_Flush(p) (p)->lpVtbl->Flush(p)
#define IDirectMusicBuffer_TotalTime(p, a) (p)->lpVtbl->TotalTime(p, a)
#define IDirectMusicBuffer_PackStructured(p, a, b, c) (p)->lpVtbl->PackStructured(p, a, b, c)
#define IDirectMusicBuffer_PackUnstructured(p, a, b, c, d)                                         \
  (p)->lpVtbl->PackUnstructured(p, a, b, c, d)
#define IDirectMusicBuffer_ResetReadPtr(p) (p)->lpVtbl->ResetReadPtr(p)
#define IDirectMusicBuffer_GetNextEvent(p, a, b, c, d) (p)->lpVtbl->GetNextEvent(p, a, b, c, d)
#define IDirectMusicBuffer_GetRawBufferPtr(p, a) (p)->lpVtbl->GetRawBufferPtr(p, a)
#define IDirectMusicBuffer_GetStartTime(p, a) (p)->lpVtbl->GetStartTime(p, a)
#define IDirectMusicBuffer_GetUsedBytes(p, a) (p)->lpVtbl->GetUsedBytes(p, a)
#define IDirectMusicBuffer_GetMaxBytes(p, a) (p)->lpVtbl->GetMaxBytes(p, a)
#define IDirectMusicBuffer_GetBufferFormat(p, a) (p)->lpVtbl->GetBufferFormat(p, a)
#define IDirectMusicBuffer_SetStartTime(p, a) (p)->lpVtbl->SetStartTime(p, a)
#define IDirectMusicBuffer_SetUsedBytes(p, a) (p)->lpVtbl->SetUsedBytes(p, a)

#define IDirectMusicInstrument_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicInstrument_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicInstrument_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicInstrument_GetPatch(p, a) (p)->lpVtbl->GetPatch(p, a)
#define IDirectMusicInstrument_SetPatch(p, a) (p)->lpVtbl->SetPatch(p, a)

#define IDirectMusicDownloadedInstrument_QueryInterface(p, a, b)                                   \
  (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicDownloadedInstrument_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicDownloadedInstrument_Release(p) (p)->lpVtbl->Release(p)

#define IDirectMusicCollection_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicCollection_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicCollection_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicCollection_GetInstrument(p, a, b) (p)->lpVtbl->GetInstrument(p, a, b)
#define IDirectMusicCollection_EnumInstrument(p, a, b, c, d)                                       \
  (p)->lpVtbl->EnumInstrument(p, a, b, c, d)

#define IDirectMusicDownload_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicDownload_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicDownload_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicDownload_GetBuffer(p, a, b) (p)->lpVtbl->GetBuffer(p, a, b)

#define IDirectMusicPortDownload_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicPortDownload_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicPortDownload_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicPortDownload_GetBuffer(p, a, b) (p)->lpVtbl->GetBuffer(p, a, b)
#define IDirectMusicPortDownload_AllocateBuffer(p, a, b) (p)->lpVtbl->AllocateBuffer(p, a, b)
#define IDirectMusicPortDownload_GetDLId(p, a, b) (p)->lpVtbl->GetDLId(p, a, b)
#define IDirectMusicPortDownload_GetAppend(p, a) (p)->lpVtbl->GetAppend(p, a)
#define IDirectMusicPortDownload_Download(p, a) (p)->lpVtbl->Download(p, a)
#define IDirectMusicPortDownload_Unload(p, a) (p)->lpVtbl->Unload(p, a)

#define IDirectMusicPort_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicPort_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicPort_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicPort_PlayBuffer(p, a) (p)->lpVtbl->PlayBuffer(p, a)
#define IDirectMusicPort_SetReadNotificationHandle(p, a)                                           \
  (p)->lpVtbl->SetReadNotificationHandle(p, a)
#define IDirectMusicPort_Read(p, a) (p)->lpVtbl->Read(p, a)
#define IDirectMusicPort_DownloadInstrument(p, a, b, c, d)                                         \
  (p)->lpVtbl->DownloadInstrument(p, a, b, c, d)
#define IDirectMusicPort_UnloadInstrument(p, a) (p)->lpVtbl->UnloadInstrument(p, a)
#define IDirectMusicPort_GetLatencyClock(p, a) (p)->lpVtbl->GetLatencyClock(p, a)
#define IDirectMusicPort_GetRunningStats(p, a) (p)->lpVtbl->GetRunningStats(p, a)
#define IDirectMusicPort_Compact(p) (p)->lpVtbl->Compact(p)
#define IDirectMusicPort_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectMusicPort_DeviceIoControl(p, a, b, c, d, e, f, g)                                   \
  (p)->lpVtbl->DeviceIoControl(p, a, b, c, d, e, f, g)
#define IDirectMusicPort_SetNumChannelGroups(p, a) (p)->lpVtbl->SetNumChannelGroups(p, a)
#define IDirectMusicPort_GetNumChannelGroups(p, a) (p)->lpVtbl->GetNumChannelGroups(p, a)
#define IDirectMusicPort_Activate(p, a) (p)->lpVtbl->Activate(p, a)
#define IDirectMusicPort_SetChannelPriority(p, a, b, c) (p)->lpVtbl->SetChannelPriority(p, a, b, c)
#define IDirectMusicPort_GetChannelPriority(p, a, b, c) (p)->lpVtbl->GetChannelPriority(p, a, b, c)
#define IDirectMusicPort_SetDirectSound(p, a, b) (p)->lpVtbl->SetDirectSound(p, a, b)
#define IDirectMusicPort_GetFormat(p, a, b, c) (p)->lpVtbl->GetFormat(p, a, b, c)

#define IDirectMusicThru_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicThru_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicThru_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicThru_ThruChannel(p, a, b, c, d, e) (p)->lpVtbl->ThruChannel(p, a, b, c, d, e)
#endif

/* Makes an object of DirectMusic: CLSID_DirectMusic (IDirectMusic or
 * IDirectMusic8). It has the same result as CoCreateInstance, but it
 * does not use COM. */
HRESULT WINAPI SgfxDirectMusicCreate(REFCLSID clsid, REFIID iid, LPVOID FAR *out);

#ifdef __cplusplus
}
#endif

#endif /* _DMUSICC_ */
