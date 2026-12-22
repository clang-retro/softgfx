/* dsound.h - DirectSound of DirectX 3, 5, 7 and 8, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectSound API reference. It
 * has the types, the constants, the error codes and the interfaces
 * IDirectSound, IDirectSoundBuffer, IDirectSound3DListener,
 * IDirectSound3DBuffer, IDirectSoundNotify, IDirectSoundCapture,
 * IDirectSoundCaptureBuffer, IKsPropertySet, IDirectSound8,
 * IDirectSoundBuffer8 and the interfaces of the nine standard effects
 * (IDirectSoundFXGargle to IDirectSoundFXWavesReverb).
 *
 * In C, call a method through the table of the object:
 *   ds->lpVtbl->CreateSoundBuffer(ds, &desc, &buf, NULL);
 * The IDirectSound_CreateSoundBuffer(ds, ...) macros do the same.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DSOUND_INCLUDED__
#define __DSOUND_INCLUDED__

#include "sgfx_win.h"

#if defined(_WIN32)
#include <objbase.h>
#include <mmsystem.h>
#elif defined(SGFX_WINDOWS)
#include <compobj.h>
#include <mmsystem.h>
#endif

#include "d3dtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DIRECTSOUND_VERSION
#define DIRECTSOUND_VERSION 0x0700
#endif

/* The format of a sound: PCM with 8 bits (unsigned) or 16 bits (signed)
 * for each sample. Windows 3.1 and the systems that are not Windows do
 * not have this structure in their headers. */
#ifndef _WAVEFORMATEX_
#define _WAVEFORMATEX_
#pragma pack(push, 1)
typedef struct tWAVEFORMATEX {
  WORD wFormatTag;
  WORD nChannels;
  DWORD nSamplesPerSec;
  DWORD nAvgBytesPerSec;
  WORD nBlockAlign;
  WORD wBitsPerSample;
  WORD cbSize;
} WAVEFORMATEX, *PWAVEFORMATEX, FAR *LPWAVEFORMATEX;
#pragma pack(pop)
#endif
typedef const WAVEFORMATEX FAR *LPCWAVEFORMATEX;
#ifndef WAVE_FORMAT_PCM
#define WAVE_FORMAT_PCM 1
#endif

/* Win32 headers have LPCGUID. */
#if !defined(_WIN32) && !defined(SGFX_LPCGUID_DEFINED)
#define SGFX_LPCGUID_DEFINED
typedef const GUID FAR *LPCGUID;
#endif

/* The class IDs and the interface IDs. */
DEFINE_GUID(CLSID_DirectSound, 0x47D4D946, 0x62E8, 0x11CF, 0x93, 0xBC, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(CLSID_DirectSoundCapture, 0xB0210780, 0x89CD, 0x11D0, 0xAF, 0x08, 0x00, 0xA0, 0xC9,
            0x25, 0xCD, 0x16);
DEFINE_GUID(IID_IDirectSound, 0x279AFA83, 0x4981, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5,
            0x60);
DEFINE_GUID(IID_IDirectSoundBuffer, 0x279AFA85, 0x4981, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B,
            0xE5, 0x60);
DEFINE_GUID(IID_IDirectSound3DListener, 0x279AFA84, 0x4981, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF,
            0x0B, 0xE5, 0x60);
DEFINE_GUID(IID_IDirectSound3DBuffer, 0x279AFA86, 0x4981, 0x11CE, 0xA5, 0x21, 0x00, 0x20, 0xAF,
            0x0B, 0xE5, 0x60);
DEFINE_GUID(IID_IDirectSoundCapture, 0xB0210781, 0x89CD, 0x11D0, 0xAF, 0x08, 0x00, 0xA0, 0xC9,
            0x25, 0xCD, 0x16);
DEFINE_GUID(IID_IDirectSoundCaptureBuffer, 0xB0210782, 0x89CD, 0x11D0, 0xAF, 0x08, 0x00, 0xA0,
            0xC9, 0x25, 0xCD, 0x16);
DEFINE_GUID(IID_IDirectSoundNotify, 0xB0210783, 0x89CD, 0x11D0, 0xAF, 0x08, 0x00, 0xA0, 0xC9, 0x25,
            0xCD, 0x16);
DEFINE_GUID(IID_IDirectSound8, 0xC50A7E93, 0xF395, 0x4834, 0x9E, 0xF6, 0x7F, 0xA9, 0x9D, 0xE5, 0x09,
            0x66);
DEFINE_GUID(IID_IDirectSoundBuffer8, 0x6825A449, 0x7524, 0x4D82, 0x92, 0x0F, 0x50, 0xE3, 0x6A, 0xB3,
            0xAB, 0x1E);
#define IID_IDirectSound3DListener8 IID_IDirectSound3DListener
#define IID_IDirectSound3DBuffer8 IID_IDirectSound3DBuffer
#define IID_IDirectSoundNotify8 IID_IDirectSoundNotify
#define IID_IDirectSoundCapture8 IID_IDirectSoundCapture
DEFINE_GUID(IID_IDirectSoundCaptureBuffer8, 0x00990DF4, 0x0DBB, 0x4872, 0x83, 0x3E, 0x6D, 0x30, 0x3E,
            0x80, 0xAE, 0xB6);
DEFINE_GUID(IID_IDirectSoundFullDuplex, 0xEDCB4C7A, 0xDAAB, 0x4216, 0xA4, 0x2E, 0x6C, 0x50, 0x59, 0x6D,
            0xDC, 0x1D);
DEFINE_GUID(CLSID_DirectSoundFullDuplex, 0xFEA4300C, 0x7959, 0x4147, 0xB2, 0x6A, 0x23, 0x77, 0xB9,
            0xE7, 0xA9, 0x1D);

/* The default devices of DirectX 8, for DirectSoundCreate8 and
 * GetDeviceID. */
DEFINE_GUID(DSDEVID_DefaultPlayback, 0xDEF00000, 0x9C6D, 0x47ED, 0xAA, 0xF1, 0x4D, 0xDA, 0x8F, 0x2B,
            0x5C, 0x03);
DEFINE_GUID(DSDEVID_DefaultCapture, 0xDEF00001, 0x9C6D, 0x47ED, 0xAA, 0xF1, 0x4D, 0xDA, 0x8F, 0x2B,
            0x5C, 0x03);
DEFINE_GUID(DSDEVID_DefaultVoicePlayback, 0xDEF00002, 0x9C6D, 0x47ED, 0xAA, 0xF1, 0x4D, 0xDA, 0x8F,
            0x2B, 0x5C, 0x03);
DEFINE_GUID(DSDEVID_DefaultVoiceCapture, 0xDEF00003, 0x9C6D, 0x47ED, 0xAA, 0xF1, 0x4D, 0xDA, 0x8F,
            0x2B, 0x5C, 0x03);

/* All the objects of a buffer, for GetObjectInPath. */
DEFINE_GUID(GUID_All_Objects, 0xAA114DE5, 0xC262, 0x4169, 0xA1, 0xC8, 0x23, 0xD6, 0x98, 0xCC, 0x73,
            0xB5);

/* The classes of the standard effects, for DSEFFECTDESC. */
DEFINE_GUID(GUID_DSFX_STANDARD_GARGLE, 0xDAFD8210, 0x5711, 0x4B91, 0x9F, 0xE3, 0xF7, 0x5B, 0x7A,
            0xE2, 0x79, 0xBF);
DEFINE_GUID(GUID_DSFX_STANDARD_CHORUS, 0xEFE6629C, 0x81F7, 0x4281, 0xBD, 0x91, 0xC9, 0xD6, 0x04,
            0xA9, 0x5A, 0xF6);
DEFINE_GUID(GUID_DSFX_STANDARD_FLANGER, 0xEFCA3D92, 0xDFD8, 0x4672, 0xA6, 0x03, 0x74, 0x20, 0x89,
            0x4B, 0xAD, 0x98);
DEFINE_GUID(GUID_DSFX_STANDARD_ECHO, 0xEF3E932C, 0xD40B, 0x4F51, 0x8C, 0xCF, 0x3F, 0x98, 0xF1,
            0xB2, 0x9D, 0x5D);
DEFINE_GUID(GUID_DSFX_STANDARD_DISTORTION, 0xEF114C90, 0xCD1D, 0x484E, 0x96, 0xE5, 0x09, 0xCF,
            0xAF, 0x91, 0x2A, 0x21);
DEFINE_GUID(GUID_DSFX_STANDARD_COMPRESSOR, 0xEF011F79, 0x4000, 0x406D, 0x87, 0xAF, 0xBF, 0xFB,
            0x3F, 0xC3, 0x9D, 0x57);
DEFINE_GUID(GUID_DSFX_STANDARD_PARAMEQ, 0x120CED89, 0x3BF4, 0x4173, 0xA1, 0x32, 0x3C, 0xB4, 0x06,
            0xCF, 0x32, 0x31);
DEFINE_GUID(GUID_DSFX_STANDARD_I3DL2REVERB, 0xEF985E71, 0xD5C7, 0x42D4, 0xBA, 0x4D, 0x2D, 0x07,
            0x3E, 0x2E, 0x96, 0xF4);
DEFINE_GUID(GUID_DSFX_WAVES_REVERB, 0x87FC0268, 0x9A55, 0x4360, 0x95, 0xAA, 0x00, 0x4A, 0x1D, 0x9D,
            0xE2, 0x6C);

/* The interfaces of the standard effects, for GetObjectInPath. */
DEFINE_GUID(IID_IDirectSoundFXGargle, 0xD616F352, 0xD622, 0x11CE, 0xAA, 0xC5, 0x00, 0x20, 0xAF,
            0x0B, 0x99, 0xA3);
DEFINE_GUID(IID_IDirectSoundFXChorus, 0x880842E3, 0x145F, 0x43E6, 0xA9, 0x34, 0xA7, 0x18, 0x06,
            0xE5, 0x05, 0x47);
DEFINE_GUID(IID_IDirectSoundFXFlanger, 0x903E9878, 0x2C92, 0x4072, 0x9B, 0x2C, 0xEA, 0x68, 0xF5,
            0x39, 0x67, 0x83);
DEFINE_GUID(IID_IDirectSoundFXEcho, 0x8BD28EDF, 0x50DB, 0x4E92, 0xA2, 0xBD, 0x44, 0x54, 0x88, 0xD1,
            0xED, 0x42);
DEFINE_GUID(IID_IDirectSoundFXDistortion, 0x8ECF4326, 0x455F, 0x4D8B, 0xBD, 0xA9, 0x8D, 0x5D, 0x3E,
            0x9E, 0x3E, 0x0B);
DEFINE_GUID(IID_IDirectSoundFXCompressor, 0x4BBD1154, 0x62F6, 0x4E2C, 0xA1, 0x5C, 0xD3, 0xB6,
            0xC4, 0x17, 0xF7, 0xA0);
DEFINE_GUID(IID_IDirectSoundFXParamEq, 0xC03CA9FE, 0xFE90, 0x4204, 0x80, 0x78, 0x82, 0x33, 0x4C,
            0xD1, 0x77, 0xDA);
DEFINE_GUID(IID_IDirectSoundFXI3DL2Reverb, 0x4B166A6A, 0x0D66, 0x43F3, 0x80, 0xE3, 0xEE, 0x62,
            0x80, 0xDE, 0xE1, 0xA4);
DEFINE_GUID(IID_IDirectSoundFXWavesReverb, 0x46858C3A, 0x0DC6, 0x45E3, 0xB7, 0x60, 0xD4, 0xEE,
            0xF1, 0x6C, 0xB3, 0x25);
#define IID_IDirectSoundFXGargle8 IID_IDirectSoundFXGargle
#define IID_IDirectSoundFXChorus8 IID_IDirectSoundFXChorus
#define IID_IDirectSoundFXFlanger8 IID_IDirectSoundFXFlanger
#define IID_IDirectSoundFXEcho8 IID_IDirectSoundFXEcho
#define IID_IDirectSoundFXDistortion8 IID_IDirectSoundFXDistortion
#define IID_IDirectSoundFXCompressor8 IID_IDirectSoundFXCompressor
#define IID_IDirectSoundFXParamEq8 IID_IDirectSoundFXParamEq
#define IID_IDirectSoundFXI3DL2Reverb8 IID_IDirectSoundFXI3DL2Reverb
#define IID_IDirectSoundFXWavesReverb8 IID_IDirectSoundFXWavesReverb
DEFINE_GUID(IID_IKsPropertySet, 0x31EFAC30, 0x515C, 0x11D0, 0xA9, 0xAA, 0x00, 0xAA, 0x00, 0x61,
            0xBE, 0x93);

/* The 3D algorithms of DirectX 7. softgfx has one algorithm for all. */
DEFINE_GUID(DS3DALG_NO_VIRTUALIZATION, 0xC241333F, 0x1C1B, 0x11D2, 0x94, 0xF5, 0x00, 0xC0, 0x4F,
            0xC2, 0x8A, 0xCA);
DEFINE_GUID(DS3DALG_HRTF_FULL, 0xC2413340, 0x1C1B, 0x11D2, 0x94, 0xF5, 0x00, 0xC0, 0x4F, 0xC2,
            0x8A, 0xCA);
DEFINE_GUID(DS3DALG_HRTF_LIGHT, 0xC2413342, 0x1C1B, 0x11D2, 0x94, 0xF5, 0x00, 0xC0, 0x4F, 0xC2,
            0x8A, 0xCA);
#define DS3DALG_DEFAULT GUID_NULL

/* The interface pointers. */
typedef struct IDirectSound *LPDIRECTSOUND;
typedef struct IDirectSoundBuffer *LPDIRECTSOUNDBUFFER;
typedef struct IDirectSound3DListener *LPDIRECTSOUND3DLISTENER;
typedef struct IDirectSound3DBuffer *LPDIRECTSOUND3DBUFFER;
typedef struct IDirectSoundNotify *LPDIRECTSOUNDNOTIFY;
typedef struct IDirectSoundCapture *LPDIRECTSOUNDCAPTURE;
typedef struct IDirectSoundCaptureBuffer *LPDIRECTSOUNDCAPTUREBUFFER;
typedef struct IKsPropertySet *LPKSPROPERTYSET;
typedef struct IDirectSound8 *LPDIRECTSOUND8;
typedef struct IDirectSoundBuffer8 *LPDIRECTSOUNDBUFFER8;
typedef LPDIRECTSOUND3DLISTENER LPDIRECTSOUND3DLISTENER8;
typedef LPDIRECTSOUND3DBUFFER LPDIRECTSOUND3DBUFFER8;
typedef LPDIRECTSOUNDNOTIFY LPDIRECTSOUNDNOTIFY8;
typedef LPDIRECTSOUNDCAPTURE LPDIRECTSOUNDCAPTURE8;
typedef struct IDirectSoundCaptureBuffer8 *LPDIRECTSOUNDCAPTUREBUFFER8;
typedef struct IDirectSoundFullDuplex *LPDIRECTSOUNDFULLDUPLEX;

/* The result codes. */
#define _FACDS 0x878
#define MAKE_DSHRESULT(code) MAKE_HRESULT(1, _FACDS, code)
#define DS_OK S_OK
#define DS_NO_VIRTUALIZATION MAKE_HRESULT(0, _FACDS, 10)
#define DSERR_ALLOCATED MAKE_DSHRESULT(10)
#define DSERR_CONTROLUNAVAIL MAKE_DSHRESULT(30)
#define DSERR_INVALIDPARAM E_INVALIDARG
#define DSERR_INVALIDCALL MAKE_DSHRESULT(50)
#define DSERR_GENERIC E_FAIL
#define DSERR_PRIOLEVELNEEDED MAKE_DSHRESULT(70)
#define DSERR_OUTOFMEMORY E_OUTOFMEMORY
#define DSERR_BADFORMAT MAKE_DSHRESULT(100)
#define DSERR_UNSUPPORTED E_NOTIMPL
#define DSERR_NODRIVER MAKE_DSHRESULT(120)
#define DSERR_ALREADYINITIALIZED MAKE_DSHRESULT(130)
#define DSERR_NOAGGREGATION CLASS_E_NOAGGREGATION
#define DSERR_BUFFERLOST MAKE_DSHRESULT(150)
#define DSERR_OTHERAPPHASPRIO MAKE_DSHRESULT(160)
#define DSERR_UNINITIALIZED MAKE_DSHRESULT(170)
#define DSERR_NOINTERFACE E_NOINTERFACE
#define DSERR_ACCESSDENIED ((HRESULT)0x80070005L)
#define DSERR_BUFFERTOOSMALL MAKE_DSHRESULT(180)
#define DSERR_DS8_REQUIRED MAKE_DSHRESULT(190)
#define DSERR_SENDLOOP MAKE_DSHRESULT(200)
#define DSERR_BADSENDBUFFERGUID MAKE_DSHRESULT(210)
#define DSERR_FXUNAVAILABLE MAKE_DSHRESULT(220)
#define DSERR_OBJECTNOTFOUND MAKE_DSHRESULT(4449)

/* The capabilities of the device (DSCAPS.dwFlags). */
#define DSCAPS_PRIMARYMONO 0x00000001
#define DSCAPS_PRIMARYSTEREO 0x00000002
#define DSCAPS_PRIMARY8BIT 0x00000004
#define DSCAPS_PRIMARY16BIT 0x00000008
#define DSCAPS_CONTINUOUSRATE 0x00000010
#define DSCAPS_EMULDRIVER 0x00000020
#define DSCAPS_CERTIFIED 0x00000040
#define DSCAPS_SECONDARYMONO 0x00000100
#define DSCAPS_SECONDARYSTEREO 0x00000200
#define DSCAPS_SECONDARY8BIT 0x00000400
#define DSCAPS_SECONDARY16BIT 0x00000800

/* The flags of Play. */
#define DSBPLAY_LOOPING 0x00000001
#define DSBPLAY_LOCHARDWARE 0x00000002
#define DSBPLAY_LOCSOFTWARE 0x00000004
#define DSBPLAY_TERMINATEBY_TIME 0x00000008
#define DSBPLAY_TERMINATEBY_DISTANCE 0x00000010
#define DSBPLAY_TERMINATEBY_PRIORITY 0x00000020

/* The status of a buffer. */
#define DSBSTATUS_PLAYING 0x00000001
#define DSBSTATUS_BUFFERLOST 0x00000002
#define DSBSTATUS_LOOPING 0x00000004
#define DSBSTATUS_LOCHARDWARE 0x00000008
#define DSBSTATUS_LOCSOFTWARE 0x00000010
#define DSBSTATUS_TERMINATED 0x00000020

/* The flags of Lock. */
#define DSBLOCK_FROMWRITECURSOR 0x00000001
#define DSBLOCK_ENTIREBUFFER 0x00000002

/* The cooperative levels. */
#define DSSCL_NORMAL 0x00000001
#define DSSCL_PRIORITY 0x00000002
#define DSSCL_EXCLUSIVE 0x00000003
#define DSSCL_WRITEPRIMARY 0x00000004

/* The speaker configurations. */
#define DSSPEAKER_HEADPHONE 0x00000001
#define DSSPEAKER_MONO 0x00000002
#define DSSPEAKER_QUAD 0x00000003
#define DSSPEAKER_STEREO 0x00000004
#define DSSPEAKER_SURROUND 0x00000005
#define DSSPEAKER_5POINT1 0x00000006
#define DSSPEAKER_GEOMETRY_MIN 0x00000005
#define DSSPEAKER_GEOMETRY_NARROW 0x0000000A
#define DSSPEAKER_GEOMETRY_WIDE 0x00000014
#define DSSPEAKER_GEOMETRY_MAX 0x000000B4
#define DSSPEAKER_COMBINED(c, g) ((DWORD)(((BYTE)(c)) | ((DWORD)((BYTE)(g))) << 16))
#define DSSPEAKER_CONFIG(a) ((BYTE)(a))
#define DSSPEAKER_GEOMETRY(a) ((BYTE)(((DWORD)(a) >> 16) & 0x00FF))

/* The flags of a buffer (DSBUFFERDESC.dwFlags and DSBCAPS.dwFlags). */
#define DSBCAPS_PRIMARYBUFFER 0x00000001
#define DSBCAPS_STATIC 0x00000002
#define DSBCAPS_LOCHARDWARE 0x00000004
#define DSBCAPS_LOCSOFTWARE 0x00000008
#define DSBCAPS_CTRL3D 0x00000010
#define DSBCAPS_CTRLFREQUENCY 0x00000020
#define DSBCAPS_CTRLPAN 0x00000040
#define DSBCAPS_CTRLVOLUME 0x00000080
#define DSBCAPS_CTRLPOSITIONNOTIFY 0x00000100
#define DSBCAPS_CTRLDEFAULT 0x000000E0
#define DSBCAPS_CTRLALL 0x000001F0
#define DSBCAPS_STICKYFOCUS 0x00004000
#define DSBCAPS_GLOBALFOCUS 0x00008000
#define DSBCAPS_GETCURRENTPOSITION2 0x00010000
#define DSBCAPS_MUTE3DATMAXDISTANCE 0x00020000
#define DSBCAPS_LOCDEFER 0x00040000
#define DSBCAPS_CTRLFX 0x00000200
#define DSBCAPS_TRUEPLAYPOSITION 0x00080000

#define DSBPN_OFFSETSTOP 0xFFFFFFFF

/* The limits of the buffer controls. */
#define DSBFREQUENCY_MIN 100
#define DSBFREQUENCY_MAX 100000
#define DSBFREQUENCY_ORIGINAL 0
#define DSBPAN_LEFT -10000
#define DSBPAN_CENTER 0
#define DSBPAN_RIGHT 10000
#define DSBVOLUME_MIN -10000
#define DSBVOLUME_MAX 0
#define DSBSIZE_MIN 4
#define DSBSIZE_MAX 0x0FFFFFFF
/* A buffer with DSBCAPS_CTRLFX has 150 ms of sound or more. */
#define DSBSIZE_FX_MIN 150

/* The results of VerifyCertification. */
#define DS_CERTIFIED 0x00000000
#define DS_UNCERTIFIED 0x00000001

/* An effect of a buffer, for IDirectSoundBuffer8::SetFX. */
typedef struct DSEFFECTDESC {
  DWORD dwSize;
  DWORD dwFlags; /* DSFX_ flags */
  GUID guidDSFXClass;
  UINT_PTR dwReserved1;
  UINT_PTR dwReserved2;
} DSEFFECTDESC, FAR *LPDSEFFECTDESC;
typedef const DSEFFECTDESC FAR *LPCDSEFFECTDESC;

#define DSFX_LOCHARDWARE 0x00000001
#define DSFX_LOCSOFTWARE 0x00000002

/* The result of each effect of SetFX and AcquireResources. */
#define DSFXR_PRESENT 0
#define DSFXR_LOCHARDWARE 1
#define DSFXR_LOCSOFTWARE 2
#define DSFXR_UNALLOCATED 3
#define DSFXR_FAILED 4
#define DSFXR_UNKNOWN 5
#define DSFXR_SENDLOOP 6

/* The 3D modes and the values of 3D sound. */
#define DS3DMODE_NORMAL 0x00000000
#define DS3DMODE_HEADRELATIVE 0x00000001
#define DS3DMODE_DISABLE 0x00000002
#define DS3D_IMMEDIATE 0x00000000
#define DS3D_DEFERRED 0x00000001
#define DS3D_MINDISTANCEFACTOR 1.175494351e-38f
#define DS3D_MAXDISTANCEFACTOR 3.402823466e+38f
#define DS3D_DEFAULTDISTANCEFACTOR 1.0f
#define DS3D_MINROLLOFFFACTOR 0.0f
#define DS3D_MAXROLLOFFFACTOR 10.0f
#define DS3D_DEFAULTROLLOFFFACTOR 1.0f
#define DS3D_MINDOPPLERFACTOR 0.0f
#define DS3D_MAXDOPPLERFACTOR 10.0f
#define DS3D_DEFAULTDOPPLERFACTOR 1.0f
#define DS3D_DEFAULTMINDISTANCE 1.0f
#define DS3D_DEFAULTMAXDISTANCE 1000000000.0f
#define DS3D_MINCONEANGLE 0
#define DS3D_MAXCONEANGLE 360
#define DS3D_DEFAULTCONEANGLE 360
#define DS3D_DEFAULTCONEOUTSIDEVOLUME DSBVOLUME_MAX

/* The capabilities of the device. */
typedef struct _DSCAPS {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwMinSecondarySampleRate;
  DWORD dwMaxSecondarySampleRate;
  DWORD dwPrimaryBuffers;
  DWORD dwMaxHwMixingAllBuffers;
  DWORD dwMaxHwMixingStaticBuffers;
  DWORD dwMaxHwMixingStreamingBuffers;
  DWORD dwFreeHwMixingAllBuffers;
  DWORD dwFreeHwMixingStaticBuffers;
  DWORD dwFreeHwMixingStreamingBuffers;
  DWORD dwMaxHw3DAllBuffers;
  DWORD dwMaxHw3DStaticBuffers;
  DWORD dwMaxHw3DStreamingBuffers;
  DWORD dwFreeHw3DAllBuffers;
  DWORD dwFreeHw3DStaticBuffers;
  DWORD dwFreeHw3DStreamingBuffers;
  DWORD dwTotalHwMemBytes;
  DWORD dwFreeHwMemBytes;
  DWORD dwMaxContigFreeHwMemBytes;
  DWORD dwUnlockTransferRateHwBuffers;
  DWORD dwPlayCpuOverheadSwBuffers;
  DWORD dwReserved1;
  DWORD dwReserved2;
} DSCAPS, FAR *LPDSCAPS;
typedef const DSCAPS FAR *LPCDSCAPS;

/* The capabilities of a buffer. */
typedef struct _DSBCAPS {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwBufferBytes;
  DWORD dwUnlockTransferRate;
  DWORD dwPlayCpuOverhead;
} DSBCAPS, FAR *LPDSBCAPS;
typedef const DSBCAPS FAR *LPCDSBCAPS;

/* The description of a new buffer. DSBUFFERDESC1 is the structure of
 * DirectX 3 and 5. DirectX 7 adds guid3DAlgorithm. */
typedef struct _DSBUFFERDESC1 {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwBufferBytes;
  DWORD dwReserved;
  LPWAVEFORMATEX lpwfxFormat;
} DSBUFFERDESC1, FAR *LPDSBUFFERDESC1;
typedef const DSBUFFERDESC1 FAR *LPCDSBUFFERDESC1;

typedef struct _DSBUFFERDESC {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwBufferBytes;
  DWORD dwReserved;
  LPWAVEFORMATEX lpwfxFormat;
#if DIRECTSOUND_VERSION >= 0x0700
  GUID guid3DAlgorithm;
#endif
} DSBUFFERDESC, FAR *LPDSBUFFERDESC;
typedef const DSBUFFERDESC FAR *LPCDSBUFFERDESC;

/* The 3D parameters of a buffer. */
typedef struct _DS3DBUFFER {
  DWORD dwSize;
  D3DVECTOR vPosition;
  D3DVECTOR vVelocity;
  DWORD dwInsideConeAngle;
  DWORD dwOutsideConeAngle;
  D3DVECTOR vConeOrientation;
  LONG lConeOutsideVolume;
  D3DVALUE flMinDistance;
  D3DVALUE flMaxDistance;
  DWORD dwMode;
} DS3DBUFFER, FAR *LPDS3DBUFFER;
typedef const DS3DBUFFER FAR *LPCDS3DBUFFER;

/* The parameters of the listener. */
typedef struct _DS3DLISTENER {
  DWORD dwSize;
  D3DVECTOR vPosition;
  D3DVECTOR vVelocity;
  D3DVECTOR vOrientFront;
  D3DVECTOR vOrientTop;
  D3DVALUE flDistanceFactor;
  D3DVALUE flRolloffFactor;
  D3DVALUE flDopplerFactor;
} DS3DLISTENER, FAR *LPDS3DLISTENER;
typedef const DS3DLISTENER FAR *LPCDS3DLISTENER;

/* The capture structures (DirectX 5). */
typedef struct _DSCCAPS {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwFormats;
  DWORD dwChannels;
} DSCCAPS, FAR *LPDSCCAPS;
typedef const DSCCAPS FAR *LPCDSCCAPS;

/* A capture effect of DirectX 8 (acoustic echo cancellation or noise
 * suppression). */
typedef struct _DSCEFFECTDESC {
  DWORD dwSize;
  DWORD dwFlags;
  GUID guidDSCFXClass;
  GUID guidDSCFXInstance;
  DWORD dwReserved1;
  DWORD dwReserved2;
} DSCEFFECTDESC, FAR *LPDSCEFFECTDESC;
typedef const DSCEFFECTDESC FAR *LPCDSCEFFECTDESC;

/* The capture buffer description of DirectX 5 to 7. */
typedef struct _DSCBUFFERDESC1 {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwBufferBytes;
  DWORD dwReserved;
  LPWAVEFORMATEX lpwfxFormat;
} DSCBUFFERDESC1, FAR *LPDSCBUFFERDESC1;

/* The capture buffer description of DirectX 8, with the effects. */
typedef struct _DSCBUFFERDESC {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwBufferBytes;
  DWORD dwReserved;
  LPWAVEFORMATEX lpwfxFormat;
  DWORD dwFXCount;
  LPDSCEFFECTDESC lpDSCFXDesc;
} DSCBUFFERDESC, FAR *LPDSCBUFFERDESC;
typedef const DSCBUFFERDESC FAR *LPCDSCBUFFERDESC;

typedef struct _DSCBCAPS {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwBufferBytes;
  DWORD dwReserved;
} DSCBCAPS, FAR *LPDSCBCAPS;
typedef const DSCBCAPS FAR *LPCDSCBCAPS;

#define DSCCAPS_EMULDRIVER 0x00000020
#define DSCBCAPS_WAVEMAPPED 0x80000000
#define DSCBCAPS_CTRLFX 0x00000200
#define DSCBLOCK_ENTIREBUFFER 0x00000001
#define DSCBSTATUS_CAPTURING 0x00000001
#define DSCBSTATUS_LOOPING 0x00000002
#define DSCBSTART_LOOPING 0x00000001

/* A notification position: the device signals hEventNotify when the
 * play cursor passes dwOffset. */
typedef struct _DSBPOSITIONNOTIFY {
  DWORD dwOffset;
  HANDLE hEventNotify;
} DSBPOSITIONNOTIFY, FAR *LPDSBPOSITIONNOTIFY;
typedef const DSBPOSITIONNOTIFY FAR *LPCDSBPOSITIONNOTIFY;

/* The callback of DirectSoundEnumerate: the GUID of the device (NULL
 * for the primary device), its description and its module name. */
typedef BOOL(FAR PASCAL *LPDSENUMCALLBACKA)(LPGUID, LPCSTR, LPCSTR, LPVOID);
#define LPDSENUMCALLBACK LPDSENUMCALLBACKA

#undef INTERFACE
#define INTERFACE IDirectSound
DECLARE_INTERFACE_(IDirectSound, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateSoundBuffer)(THIS_ LPCDSBUFFERDESC, LPDIRECTSOUNDBUFFER FAR *, LPUNKNOWN) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDSCAPS) PURE;
  STDMETHOD(DuplicateSoundBuffer)(THIS_ LPDIRECTSOUNDBUFFER, LPDIRECTSOUNDBUFFER FAR *) PURE;
  STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Compact)(THIS) PURE;
  STDMETHOD(GetSpeakerConfig)(THIS_ LPDWORD) PURE;
  STDMETHOD(SetSpeakerConfig)(THIS_ DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ LPCGUID) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundBuffer
DECLARE_INTERFACE_(IDirectSoundBuffer, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDSBCAPS) PURE;
  STDMETHOD(GetCurrentPosition)(THIS_ LPDWORD, LPDWORD) PURE;
  STDMETHOD(GetFormat)(THIS_ LPWAVEFORMATEX, DWORD, LPDWORD) PURE;
  STDMETHOD(GetVolume)(THIS_ LPLONG) PURE;
  STDMETHOD(GetPan)(THIS_ LPLONG) PURE;
  STDMETHOD(GetFrequency)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetStatus)(THIS_ LPDWORD) PURE;
  STDMETHOD(Initialize)(THIS_ LPDIRECTSOUND, LPCDSBUFFERDESC) PURE;
  STDMETHOD(Lock)(THIS_ DWORD, DWORD, LPVOID FAR *, LPDWORD, LPVOID FAR *, LPDWORD, DWORD) PURE;
  STDMETHOD(Play)(THIS_ DWORD, DWORD, DWORD) PURE;
  STDMETHOD(SetCurrentPosition)(THIS_ DWORD) PURE;
  STDMETHOD(SetFormat)(THIS_ LPCWAVEFORMATEX) PURE;
  STDMETHOD(SetVolume)(THIS_ LONG) PURE;
  STDMETHOD(SetPan)(THIS_ LONG) PURE;
  STDMETHOD(SetFrequency)(THIS_ DWORD) PURE;
  STDMETHOD(Stop)(THIS) PURE;
  STDMETHOD(Unlock)(THIS_ LPVOID, DWORD, LPVOID, DWORD) PURE;
  STDMETHOD(Restore)(THIS) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSound3DListener
DECLARE_INTERFACE_(IDirectSound3DListener, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDS3DLISTENER) PURE;
  STDMETHOD(GetDistanceFactor)(THIS_ LPD3DVALUE) PURE;
  STDMETHOD(GetDopplerFactor)(THIS_ LPD3DVALUE) PURE;
  STDMETHOD(GetOrientation)(THIS_ LPD3DVECTOR, LPD3DVECTOR) PURE;
  STDMETHOD(GetPosition)(THIS_ LPD3DVECTOR) PURE;
  STDMETHOD(GetRolloffFactor)(THIS_ LPD3DVALUE) PURE;
  STDMETHOD(GetVelocity)(THIS_ LPD3DVECTOR) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDS3DLISTENER, DWORD) PURE;
  STDMETHOD(SetDistanceFactor)(THIS_ D3DVALUE, DWORD) PURE;
  STDMETHOD(SetDopplerFactor)(THIS_ D3DVALUE, DWORD) PURE;
  STDMETHOD(SetOrientation)(THIS_ D3DVALUE, D3DVALUE, D3DVALUE, D3DVALUE, D3DVALUE, D3DVALUE, DWORD)
  PURE;
  STDMETHOD(SetPosition)(THIS_ D3DVALUE, D3DVALUE, D3DVALUE, DWORD) PURE;
  STDMETHOD(SetRolloffFactor)(THIS_ D3DVALUE, DWORD) PURE;
  STDMETHOD(SetVelocity)(THIS_ D3DVALUE, D3DVALUE, D3DVALUE, DWORD) PURE;
  STDMETHOD(CommitDeferredSettings)(THIS) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSound3DBuffer
DECLARE_INTERFACE_(IDirectSound3DBuffer, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDS3DBUFFER) PURE;
  STDMETHOD(GetConeAngles)(THIS_ LPDWORD, LPDWORD) PURE;
  STDMETHOD(GetConeOrientation)(THIS_ LPD3DVECTOR) PURE;
  STDMETHOD(GetConeOutsideVolume)(THIS_ LPLONG) PURE;
  STDMETHOD(GetMaxDistance)(THIS_ LPD3DVALUE) PURE;
  STDMETHOD(GetMinDistance)(THIS_ LPD3DVALUE) PURE;
  STDMETHOD(GetMode)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetPosition)(THIS_ LPD3DVECTOR) PURE;
  STDMETHOD(GetVelocity)(THIS_ LPD3DVECTOR) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDS3DBUFFER, DWORD) PURE;
  STDMETHOD(SetConeAngles)(THIS_ DWORD, DWORD, DWORD) PURE;
  STDMETHOD(SetConeOrientation)(THIS_ D3DVALUE, D3DVALUE, D3DVALUE, DWORD) PURE;
  STDMETHOD(SetConeOutsideVolume)(THIS_ LONG, DWORD) PURE;
  STDMETHOD(SetMaxDistance)(THIS_ D3DVALUE, DWORD) PURE;
  STDMETHOD(SetMinDistance)(THIS_ D3DVALUE, DWORD) PURE;
  STDMETHOD(SetMode)(THIS_ DWORD, DWORD) PURE;
  STDMETHOD(SetPosition)(THIS_ D3DVALUE, D3DVALUE, D3DVALUE, DWORD) PURE;
  STDMETHOD(SetVelocity)(THIS_ D3DVALUE, D3DVALUE, D3DVALUE, DWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundNotify
DECLARE_INTERFACE_(IDirectSoundNotify, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetNotificationPositions)(THIS_ DWORD, LPCDSBPOSITIONNOTIFY) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundCapture
DECLARE_INTERFACE_(IDirectSoundCapture, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateCaptureBuffer)(THIS_ LPCDSCBUFFERDESC, LPDIRECTSOUNDCAPTUREBUFFER FAR *,
                                 LPUNKNOWN) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDSCCAPS) PURE;
  STDMETHOD(Initialize)(THIS_ LPCGUID) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundCaptureBuffer
DECLARE_INTERFACE_(IDirectSoundCaptureBuffer, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDSCBCAPS) PURE;
  STDMETHOD(GetCurrentPosition)(THIS_ LPDWORD, LPDWORD) PURE;
  STDMETHOD(GetFormat)(THIS_ LPWAVEFORMATEX, DWORD, LPDWORD) PURE;
  STDMETHOD(GetStatus)(THIS_ LPDWORD) PURE;
  STDMETHOD(Initialize)(THIS_ LPDIRECTSOUNDCAPTURE, LPCDSCBUFFERDESC) PURE;
  STDMETHOD(Lock)(THIS_ DWORD, DWORD, LPVOID FAR *, LPDWORD, LPVOID FAR *, LPDWORD, DWORD) PURE;
  STDMETHOD(Start)(THIS_ DWORD) PURE;
  STDMETHOD(Stop)(THIS) PURE;
  STDMETHOD(Unlock)(THIS_ LPVOID, DWORD, LPVOID, DWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundCaptureBuffer8
DECLARE_INTERFACE_(IDirectSoundCaptureBuffer8, IDirectSoundCaptureBuffer) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDSCBCAPS) PURE;
  STDMETHOD(GetCurrentPosition)(THIS_ LPDWORD, LPDWORD) PURE;
  STDMETHOD(GetFormat)(THIS_ LPWAVEFORMATEX, DWORD, LPDWORD) PURE;
  STDMETHOD(GetStatus)(THIS_ LPDWORD) PURE;
  STDMETHOD(Initialize)(THIS_ LPDIRECTSOUNDCAPTURE, LPCDSCBUFFERDESC) PURE;
  STDMETHOD(Lock)(THIS_ DWORD, DWORD, LPVOID FAR *, LPDWORD, LPVOID FAR *, LPDWORD, DWORD) PURE;
  STDMETHOD(Start)(THIS_ DWORD) PURE;
  STDMETHOD(Stop)(THIS) PURE;
  STDMETHOD(Unlock)(THIS_ LPVOID, DWORD, LPVOID, DWORD) PURE;
  STDMETHOD(GetObjectInPath)(THIS_ REFGUID, DWORD, REFGUID, LPVOID FAR *) PURE;
  STDMETHOD(GetFXStatus)(THIS_ DWORD, LPDWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFullDuplex
DECLARE_INTERFACE_(IDirectSoundFullDuplex, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ LPCGUID, LPCGUID, LPCDSCBUFFERDESC, LPCDSBUFFERDESC, HWND, DWORD,
                        LPDIRECTSOUNDCAPTUREBUFFER8 FAR *, LPDIRECTSOUNDBUFFER8 FAR *) PURE;
};

#undef INTERFACE
#define INTERFACE IKsPropertySet
DECLARE_INTERFACE_(IKsPropertySet, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Get)(THIS_ REFGUID, ULONG, LPVOID, ULONG, LPVOID, ULONG, ULONG FAR *) PURE;
  STDMETHOD(Set)(THIS_ REFGUID, ULONG, LPVOID, ULONG, LPVOID, ULONG) PURE;
  STDMETHOD(QuerySupport)(THIS_ REFGUID, ULONG, ULONG FAR *) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSound8
DECLARE_INTERFACE_(IDirectSound8, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateSoundBuffer)(THIS_ LPCDSBUFFERDESC, LPDIRECTSOUNDBUFFER FAR *, LPUNKNOWN) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDSCAPS) PURE;
  STDMETHOD(DuplicateSoundBuffer)(THIS_ LPDIRECTSOUNDBUFFER, LPDIRECTSOUNDBUFFER FAR *) PURE;
  STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Compact)(THIS) PURE;
  STDMETHOD(GetSpeakerConfig)(THIS_ LPDWORD) PURE;
  STDMETHOD(SetSpeakerConfig)(THIS_ DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ LPCGUID) PURE;
  STDMETHOD(VerifyCertification)(THIS_ LPDWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundBuffer8
DECLARE_INTERFACE_(IDirectSoundBuffer8, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCaps)(THIS_ LPDSBCAPS) PURE;
  STDMETHOD(GetCurrentPosition)(THIS_ LPDWORD, LPDWORD) PURE;
  STDMETHOD(GetFormat)(THIS_ LPWAVEFORMATEX, DWORD, LPDWORD) PURE;
  STDMETHOD(GetVolume)(THIS_ LPLONG) PURE;
  STDMETHOD(GetPan)(THIS_ LPLONG) PURE;
  STDMETHOD(GetFrequency)(THIS_ LPDWORD) PURE;
  STDMETHOD(GetStatus)(THIS_ LPDWORD) PURE;
  STDMETHOD(Initialize)(THIS_ LPDIRECTSOUND, LPCDSBUFFERDESC) PURE;
  STDMETHOD(Lock)(THIS_ DWORD, DWORD, LPVOID FAR *, LPDWORD, LPVOID FAR *, LPDWORD, DWORD) PURE;
  STDMETHOD(Play)(THIS_ DWORD, DWORD, DWORD) PURE;
  STDMETHOD(SetCurrentPosition)(THIS_ DWORD) PURE;
  STDMETHOD(SetFormat)(THIS_ LPCWAVEFORMATEX) PURE;
  STDMETHOD(SetVolume)(THIS_ LONG) PURE;
  STDMETHOD(SetPan)(THIS_ LONG) PURE;
  STDMETHOD(SetFrequency)(THIS_ DWORD) PURE;
  STDMETHOD(Stop)(THIS) PURE;
  STDMETHOD(Unlock)(THIS_ LPVOID, DWORD, LPVOID, DWORD) PURE;
  STDMETHOD(Restore)(THIS) PURE;
  STDMETHOD(SetFX)(THIS_ DWORD, LPDSEFFECTDESC, LPDWORD) PURE;
  STDMETHOD(AcquireResources)(THIS_ DWORD, DWORD, LPDWORD) PURE;
  STDMETHOD(GetObjectInPath)(THIS_ REFGUID, DWORD, REFGUID, LPVOID FAR *) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectSound_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSound_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSound_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSound_CreateSoundBuffer(p, a, b, c) (p)->lpVtbl->CreateSoundBuffer(p, a, b, c)
#define IDirectSound_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectSound_DuplicateSoundBuffer(p, a, b) (p)->lpVtbl->DuplicateSoundBuffer(p, a, b)
#define IDirectSound_SetCooperativeLevel(p, a, b) (p)->lpVtbl->SetCooperativeLevel(p, a, b)
#define IDirectSound_Compact(p) (p)->lpVtbl->Compact(p)
#define IDirectSound_GetSpeakerConfig(p, a) (p)->lpVtbl->GetSpeakerConfig(p, a)
#define IDirectSound_SetSpeakerConfig(p, a) (p)->lpVtbl->SetSpeakerConfig(p, a)
#define IDirectSound_Initialize(p, a) (p)->lpVtbl->Initialize(p, a)
#define IDirectSoundBuffer_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundBuffer_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundBuffer_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundBuffer_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectSoundBuffer_GetCurrentPosition(p, a, b) (p)->lpVtbl->GetCurrentPosition(p, a, b)
#define IDirectSoundBuffer_GetFormat(p, a, b, c) (p)->lpVtbl->GetFormat(p, a, b, c)
#define IDirectSoundBuffer_GetVolume(p, a) (p)->lpVtbl->GetVolume(p, a)
#define IDirectSoundBuffer_GetPan(p, a) (p)->lpVtbl->GetPan(p, a)
#define IDirectSoundBuffer_GetFrequency(p, a) (p)->lpVtbl->GetFrequency(p, a)
#define IDirectSoundBuffer_GetStatus(p, a) (p)->lpVtbl->GetStatus(p, a)
#define IDirectSoundBuffer_Initialize(p, a, b) (p)->lpVtbl->Initialize(p, a, b)
#define IDirectSoundBuffer_Lock(p, a, b, c, d, e, f, g) (p)->lpVtbl->Lock(p, a, b, c, d, e, f, g)
#define IDirectSoundBuffer_Play(p, a, b, c) (p)->lpVtbl->Play(p, a, b, c)
#define IDirectSoundBuffer_SetCurrentPosition(p, a) (p)->lpVtbl->SetCurrentPosition(p, a)
#define IDirectSoundBuffer_SetFormat(p, a) (p)->lpVtbl->SetFormat(p, a)
#define IDirectSoundBuffer_SetVolume(p, a) (p)->lpVtbl->SetVolume(p, a)
#define IDirectSoundBuffer_SetPan(p, a) (p)->lpVtbl->SetPan(p, a)
#define IDirectSoundBuffer_SetFrequency(p, a) (p)->lpVtbl->SetFrequency(p, a)
#define IDirectSoundBuffer_Stop(p) (p)->lpVtbl->Stop(p)
#define IDirectSoundBuffer_Unlock(p, a, b, c, d) (p)->lpVtbl->Unlock(p, a, b, c, d)
#define IDirectSoundBuffer_Restore(p) (p)->lpVtbl->Restore(p)
#define IDirectSound3DListener_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSound3DListener_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSound3DListener_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSound3DListener_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSound3DListener_GetDistanceFactor(p, a) (p)->lpVtbl->GetDistanceFactor(p, a)
#define IDirectSound3DListener_GetDopplerFactor(p, a) (p)->lpVtbl->GetDopplerFactor(p, a)
#define IDirectSound3DListener_GetOrientation(p, a, b) (p)->lpVtbl->GetOrientation(p, a, b)
#define IDirectSound3DListener_GetPosition(p, a) (p)->lpVtbl->GetPosition(p, a)
#define IDirectSound3DListener_GetRolloffFactor(p, a) (p)->lpVtbl->GetRolloffFactor(p, a)
#define IDirectSound3DListener_GetVelocity(p, a) (p)->lpVtbl->GetVelocity(p, a)
#define IDirectSound3DListener_SetAllParameters(p, a, b) (p)->lpVtbl->SetAllParameters(p, a, b)
#define IDirectSound3DListener_SetDistanceFactor(p, a, b) (p)->lpVtbl->SetDistanceFactor(p, a, b)
#define IDirectSound3DListener_SetDopplerFactor(p, a, b) (p)->lpVtbl->SetDopplerFactor(p, a, b)
#define IDirectSound3DListener_SetOrientation(p, a, b, c, d, e, f, g)                              \
  (p)->lpVtbl->SetOrientation(p, a, b, c, d, e, f, g)
#define IDirectSound3DListener_SetPosition(p, a, b, c, d) (p)->lpVtbl->SetPosition(p, a, b, c, d)
#define IDirectSound3DListener_SetRolloffFactor(p, a, b) (p)->lpVtbl->SetRolloffFactor(p, a, b)
#define IDirectSound3DListener_SetVelocity(p, a, b, c, d) (p)->lpVtbl->SetVelocity(p, a, b, c, d)
#define IDirectSound3DListener_CommitDeferredSettings(p) (p)->lpVtbl->CommitDeferredSettings(p)
#define IDirectSound3DBuffer_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSound3DBuffer_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSound3DBuffer_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSound3DBuffer_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSound3DBuffer_GetConeAngles(p, a, b) (p)->lpVtbl->GetConeAngles(p, a, b)
#define IDirectSound3DBuffer_GetConeOrientation(p, a) (p)->lpVtbl->GetConeOrientation(p, a)
#define IDirectSound3DBuffer_GetConeOutsideVolume(p, a) (p)->lpVtbl->GetConeOutsideVolume(p, a)
#define IDirectSound3DBuffer_GetMaxDistance(p, a) (p)->lpVtbl->GetMaxDistance(p, a)
#define IDirectSound3DBuffer_GetMinDistance(p, a) (p)->lpVtbl->GetMinDistance(p, a)
#define IDirectSound3DBuffer_GetMode(p, a) (p)->lpVtbl->GetMode(p, a)
#define IDirectSound3DBuffer_GetPosition(p, a) (p)->lpVtbl->GetPosition(p, a)
#define IDirectSound3DBuffer_GetVelocity(p, a) (p)->lpVtbl->GetVelocity(p, a)
#define IDirectSound3DBuffer_SetAllParameters(p, a, b) (p)->lpVtbl->SetAllParameters(p, a, b)
#define IDirectSound3DBuffer_SetConeAngles(p, a, b, c) (p)->lpVtbl->SetConeAngles(p, a, b, c)
#define IDirectSound3DBuffer_SetConeOrientation(p, a, b, c, d)                                     \
  (p)->lpVtbl->SetConeOrientation(p, a, b, c, d)
#define IDirectSound3DBuffer_SetConeOutsideVolume(p, a, b)                                         \
  (p)->lpVtbl->SetConeOutsideVolume(p, a, b)
#define IDirectSound3DBuffer_SetMaxDistance(p, a, b) (p)->lpVtbl->SetMaxDistance(p, a, b)
#define IDirectSound3DBuffer_SetMinDistance(p, a, b) (p)->lpVtbl->SetMinDistance(p, a, b)
#define IDirectSound3DBuffer_SetMode(p, a, b) (p)->lpVtbl->SetMode(p, a, b)
#define IDirectSound3DBuffer_SetPosition(p, a, b, c, d) (p)->lpVtbl->SetPosition(p, a, b, c, d)
#define IDirectSound3DBuffer_SetVelocity(p, a, b, c, d) (p)->lpVtbl->SetVelocity(p, a, b, c, d)
#define IDirectSoundNotify_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundNotify_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundNotify_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundNotify_SetNotificationPositions(p, a, b)                                       \
  (p)->lpVtbl->SetNotificationPositions(p, a, b)
#define IDirectSoundCapture_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundCapture_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundCapture_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundCapture_CreateCaptureBuffer(p, a, b, c)                                        \
  (p)->lpVtbl->CreateCaptureBuffer(p, a, b, c)
#define IDirectSoundCapture_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectSoundCapture_Initialize(p, a) (p)->lpVtbl->Initialize(p, a)
#define IDirectSoundCaptureBuffer_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundCaptureBuffer_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundCaptureBuffer_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundCaptureBuffer_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectSoundCaptureBuffer_GetCurrentPosition(p, a, b)                                      \
  (p)->lpVtbl->GetCurrentPosition(p, a, b)
#define IDirectSoundCaptureBuffer_GetFormat(p, a, b, c) (p)->lpVtbl->GetFormat(p, a, b, c)
#define IDirectSoundCaptureBuffer_GetStatus(p, a) (p)->lpVtbl->GetStatus(p, a)
#define IDirectSoundCaptureBuffer_Initialize(p, a, b) (p)->lpVtbl->Initialize(p, a, b)
#define IDirectSoundCaptureBuffer_Lock(p, a, b, c, d, e, f, g)                                     \
  (p)->lpVtbl->Lock(p, a, b, c, d, e, f, g)
#define IDirectSoundCaptureBuffer_Start(p, a) (p)->lpVtbl->Start(p, a)
#define IDirectSoundCaptureBuffer_Stop(p) (p)->lpVtbl->Stop(p)
#define IDirectSoundCaptureBuffer_Unlock(p, a, b, c, d) (p)->lpVtbl->Unlock(p, a, b, c, d)
#define IDirectSoundCaptureBuffer8_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundCaptureBuffer8_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundCaptureBuffer8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundCaptureBuffer8_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectSoundCaptureBuffer8_GetCurrentPosition(p, a, b) (p)->lpVtbl->GetCurrentPosition(p, a, b)
#define IDirectSoundCaptureBuffer8_GetFormat(p, a, b, c) (p)->lpVtbl->GetFormat(p, a, b, c)
#define IDirectSoundCaptureBuffer8_GetStatus(p, a) (p)->lpVtbl->GetStatus(p, a)
#define IDirectSoundCaptureBuffer8_Initialize(p, a, b) (p)->lpVtbl->Initialize(p, a, b)
#define IDirectSoundCaptureBuffer8_Lock(p, a, b, c, d, e, f, g)                                    \
  (p)->lpVtbl->Lock(p, a, b, c, d, e, f, g)
#define IDirectSoundCaptureBuffer8_Start(p, a) (p)->lpVtbl->Start(p, a)
#define IDirectSoundCaptureBuffer8_Stop(p) (p)->lpVtbl->Stop(p)
#define IDirectSoundCaptureBuffer8_Unlock(p, a, b, c, d) (p)->lpVtbl->Unlock(p, a, b, c, d)
#define IDirectSoundCaptureBuffer8_GetObjectInPath(p, a, b, c, d)                                  \
  (p)->lpVtbl->GetObjectInPath(p, a, b, c, d)
#define IDirectSoundCaptureBuffer8_GetFXStatus(p, a, b) (p)->lpVtbl->GetFXStatus(p, a, b)
#define IDirectSoundFullDuplex_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFullDuplex_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFullDuplex_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFullDuplex_Initialize(p, a, b, c, d, e, f, g, h)                               \
  (p)->lpVtbl->Initialize(p, a, b, c, d, e, f, g, h)
#define IKsPropertySet_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IKsPropertySet_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IKsPropertySet_Release(p) (p)->lpVtbl->Release(p)
#define IKsPropertySet_Get(p, a, b, c, d, e, f, g) (p)->lpVtbl->Get(p, a, b, c, d, e, f, g)
#define IKsPropertySet_Set(p, a, b, c, d, e, f) (p)->lpVtbl->Set(p, a, b, c, d, e, f)
#define IKsPropertySet_QuerySupport(p, a, b, c) (p)->lpVtbl->QuerySupport(p, a, b, c)
#define IDirectSound8_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSound8_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSound8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSound8_CreateSoundBuffer(p, a, b, c) (p)->lpVtbl->CreateSoundBuffer(p, a, b, c)
#define IDirectSound8_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectSound8_DuplicateSoundBuffer(p, a, b) (p)->lpVtbl->DuplicateSoundBuffer(p, a, b)
#define IDirectSound8_SetCooperativeLevel(p, a, b) (p)->lpVtbl->SetCooperativeLevel(p, a, b)
#define IDirectSound8_Compact(p) (p)->lpVtbl->Compact(p)
#define IDirectSound8_GetSpeakerConfig(p, a) (p)->lpVtbl->GetSpeakerConfig(p, a)
#define IDirectSound8_SetSpeakerConfig(p, a) (p)->lpVtbl->SetSpeakerConfig(p, a)
#define IDirectSound8_Initialize(p, a) (p)->lpVtbl->Initialize(p, a)
#define IDirectSound8_VerifyCertification(p, a) (p)->lpVtbl->VerifyCertification(p, a)
#define IDirectSoundBuffer8_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundBuffer8_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundBuffer8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundBuffer8_GetCaps(p, a) (p)->lpVtbl->GetCaps(p, a)
#define IDirectSoundBuffer8_GetCurrentPosition(p, a, b) (p)->lpVtbl->GetCurrentPosition(p, a, b)
#define IDirectSoundBuffer8_GetFormat(p, a, b, c) (p)->lpVtbl->GetFormat(p, a, b, c)
#define IDirectSoundBuffer8_GetVolume(p, a) (p)->lpVtbl->GetVolume(p, a)
#define IDirectSoundBuffer8_GetPan(p, a) (p)->lpVtbl->GetPan(p, a)
#define IDirectSoundBuffer8_GetFrequency(p, a) (p)->lpVtbl->GetFrequency(p, a)
#define IDirectSoundBuffer8_GetStatus(p, a) (p)->lpVtbl->GetStatus(p, a)
#define IDirectSoundBuffer8_Initialize(p, a, b) (p)->lpVtbl->Initialize(p, a, b)
#define IDirectSoundBuffer8_Lock(p, a, b, c, d, e, f, g) (p)->lpVtbl->Lock(p, a, b, c, d, e, f, g)
#define IDirectSoundBuffer8_Play(p, a, b, c) (p)->lpVtbl->Play(p, a, b, c)
#define IDirectSoundBuffer8_SetCurrentPosition(p, a) (p)->lpVtbl->SetCurrentPosition(p, a)
#define IDirectSoundBuffer8_SetFormat(p, a) (p)->lpVtbl->SetFormat(p, a)
#define IDirectSoundBuffer8_SetVolume(p, a) (p)->lpVtbl->SetVolume(p, a)
#define IDirectSoundBuffer8_SetPan(p, a) (p)->lpVtbl->SetPan(p, a)
#define IDirectSoundBuffer8_SetFrequency(p, a) (p)->lpVtbl->SetFrequency(p, a)
#define IDirectSoundBuffer8_Stop(p) (p)->lpVtbl->Stop(p)
#define IDirectSoundBuffer8_Unlock(p, a, b, c, d) (p)->lpVtbl->Unlock(p, a, b, c, d)
#define IDirectSoundBuffer8_Restore(p) (p)->lpVtbl->Restore(p)
#define IDirectSoundBuffer8_SetFX(p, a, b, c) (p)->lpVtbl->SetFX(p, a, b, c)
#define IDirectSoundBuffer8_AcquireResources(p, a, b, c) (p)->lpVtbl->AcquireResources(p, a, b, c)
#define IDirectSoundBuffer8_GetObjectInPath(p, a, b, c, d) (p)->lpVtbl->GetObjectInPath(p, a, b, c, d)

#endif

/* The parameters of the standard effects (SetAllParameters and
 * GetAllParameters) and their ranges. */
typedef struct _DSFXGargle {
  DWORD dwRateHz;    /* the rate of the modulation */
  DWORD dwWaveShape; /* DSFXGARGLE_WAVE_ */
} DSFXGargle, FAR *LPDSFXGargle;
typedef const DSFXGargle FAR *LPCDSFXGargle;
#define DSFXGARGLE_WAVE_TRIANGLE 0
#define DSFXGARGLE_WAVE_SQUARE 1
#define DSFXGARGLE_RATEHZ_MIN 1
#define DSFXGARGLE_RATEHZ_MAX 1000

typedef struct _DSFXChorus {
  float fWetDryMix; /* percent of the processed sound */
  float fDepth;     /* percent of the delay change */
  float fFeedback;  /* percent */
  float fFrequency; /* the rate of the modulation in Hz */
  LONG lWaveform;   /* DSFXCHORUS_WAVE_ */
  float fDelay;     /* milliseconds */
  LONG lPhase;      /* DSFXCHORUS_PHASE_ */
} DSFXChorus, FAR *LPDSFXChorus;
typedef const DSFXChorus FAR *LPCDSFXChorus;
#define DSFXCHORUS_WAVE_TRIANGLE 0
#define DSFXCHORUS_WAVE_SIN 1
#define DSFXCHORUS_WETDRYMIX_MIN 0.0f
#define DSFXCHORUS_WETDRYMIX_MAX 100.0f
#define DSFXCHORUS_DEPTH_MIN 0.0f
#define DSFXCHORUS_DEPTH_MAX 100.0f
#define DSFXCHORUS_FEEDBACK_MIN -99.0f
#define DSFXCHORUS_FEEDBACK_MAX 99.0f
#define DSFXCHORUS_FREQUENCY_MIN 0.0f
#define DSFXCHORUS_FREQUENCY_MAX 10.0f
#define DSFXCHORUS_DELAY_MIN 0.0f
#define DSFXCHORUS_DELAY_MAX 20.0f
#define DSFXCHORUS_PHASE_MIN 0
#define DSFXCHORUS_PHASE_MAX 4
#define DSFXCHORUS_PHASE_NEG_180 0
#define DSFXCHORUS_PHASE_NEG_90 1
#define DSFXCHORUS_PHASE_ZERO 2
#define DSFXCHORUS_PHASE_90 3
#define DSFXCHORUS_PHASE_180 4

typedef struct _DSFXFlanger {
  float fWetDryMix; /* percent of the processed sound */
  float fDepth;     /* percent of the delay change */
  float fFeedback;  /* percent */
  float fFrequency; /* the rate of the modulation in Hz */
  LONG lWaveform;   /* DSFXFLANGER_WAVE_ */
  float fDelay;     /* milliseconds */
  LONG lPhase;      /* DSFXFLANGER_PHASE_ */
} DSFXFlanger, FAR *LPDSFXFlanger;
typedef const DSFXFlanger FAR *LPCDSFXFlanger;
#define DSFXFLANGER_WAVE_TRIANGLE 0
#define DSFXFLANGER_WAVE_SIN 1
#define DSFXFLANGER_WETDRYMIX_MIN 0.0f
#define DSFXFLANGER_WETDRYMIX_MAX 100.0f
#define DSFXFLANGER_DEPTH_MIN 0.0f
#define DSFXFLANGER_DEPTH_MAX 100.0f
#define DSFXFLANGER_FEEDBACK_MIN -99.0f
#define DSFXFLANGER_FEEDBACK_MAX 99.0f
#define DSFXFLANGER_FREQUENCY_MIN 0.0f
#define DSFXFLANGER_FREQUENCY_MAX 10.0f
#define DSFXFLANGER_DELAY_MIN 0.0f
#define DSFXFLANGER_DELAY_MAX 4.0f
#define DSFXFLANGER_PHASE_MIN 0
#define DSFXFLANGER_PHASE_MAX 4
#define DSFXFLANGER_PHASE_NEG_180 0
#define DSFXFLANGER_PHASE_NEG_90 1
#define DSFXFLANGER_PHASE_ZERO 2
#define DSFXFLANGER_PHASE_90 3
#define DSFXFLANGER_PHASE_180 4

typedef struct _DSFXEcho {
  float fWetDryMix;  /* percent of the processed sound */
  float fFeedback;   /* percent */
  float fLeftDelay;  /* milliseconds */
  float fRightDelay; /* milliseconds */
  LONG lPanDelay;    /* 1: the echoes change sides */
} DSFXEcho, FAR *LPDSFXEcho;
typedef const DSFXEcho FAR *LPCDSFXEcho;
#define DSFXECHO_WETDRYMIX_MIN 0.0f
#define DSFXECHO_WETDRYMIX_MAX 100.0f
#define DSFXECHO_FEEDBACK_MIN 0.0f
#define DSFXECHO_FEEDBACK_MAX 100.0f
#define DSFXECHO_LEFTDELAY_MIN 1.0f
#define DSFXECHO_LEFTDELAY_MAX 2000.0f
#define DSFXECHO_RIGHTDELAY_MIN 1.0f
#define DSFXECHO_RIGHTDELAY_MAX 2000.0f
#define DSFXECHO_PANDELAY_MIN 0
#define DSFXECHO_PANDELAY_MAX 1

typedef struct _DSFXDistortion {
  float fGain;                  /* dB after the distortion */
  float fEdge;                  /* percent of the distortion */
  float fPostEQCenterFrequency; /* Hz */
  float fPostEQBandwidth;       /* Hz */
  float fPreLowpassCutoff;      /* Hz */
} DSFXDistortion, FAR *LPDSFXDistortion;
typedef const DSFXDistortion FAR *LPCDSFXDistortion;
#define DSFXDISTORTION_GAIN_MIN -60.0f
#define DSFXDISTORTION_GAIN_MAX 0.0f
#define DSFXDISTORTION_EDGE_MIN 0.0f
#define DSFXDISTORTION_EDGE_MAX 100.0f
#define DSFXDISTORTION_POSTEQCENTERFREQUENCY_MIN 100.0f
#define DSFXDISTORTION_POSTEQCENTERFREQUENCY_MAX 8000.0f
#define DSFXDISTORTION_POSTEQBANDWIDTH_MIN 100.0f
#define DSFXDISTORTION_POSTEQBANDWIDTH_MAX 8000.0f
#define DSFXDISTORTION_PRELOWPASSCUTOFF_MIN 100.0f
#define DSFXDISTORTION_PRELOWPASSCUTOFF_MAX 8000.0f

typedef struct _DSFXCompressor {
  float fGain;      /* dB after the compression */
  float fAttack;    /* milliseconds */
  float fRelease;   /* milliseconds */
  float fThreshold; /* dB */
  float fRatio;     /* the ratio of the compression above the threshold */
  float fPredelay;  /* milliseconds */
} DSFXCompressor, FAR *LPDSFXCompressor;
typedef const DSFXCompressor FAR *LPCDSFXCompressor;
#define DSFXCOMPRESSOR_GAIN_MIN -60.0f
#define DSFXCOMPRESSOR_GAIN_MAX 60.0f
#define DSFXCOMPRESSOR_ATTACK_MIN 0.01f
#define DSFXCOMPRESSOR_ATTACK_MAX 500.0f
#define DSFXCOMPRESSOR_RELEASE_MIN 50.0f
#define DSFXCOMPRESSOR_RELEASE_MAX 3000.0f
#define DSFXCOMPRESSOR_THRESHOLD_MIN -60.0f
#define DSFXCOMPRESSOR_THRESHOLD_MAX 0.0f
#define DSFXCOMPRESSOR_RATIO_MIN 1.0f
#define DSFXCOMPRESSOR_RATIO_MAX 100.0f
#define DSFXCOMPRESSOR_PREDELAY_MIN 0.0f
#define DSFXCOMPRESSOR_PREDELAY_MAX 4.0f

typedef struct _DSFXParamEq {
  float fCenter;    /* Hz */
  float fBandwidth; /* semitones */
  float fGain;      /* dB */
} DSFXParamEq, FAR *LPDSFXParamEq;
typedef const DSFXParamEq FAR *LPCDSFXParamEq;
#define DSFXPARAMEQ_CENTER_MIN 80.0f
#define DSFXPARAMEQ_CENTER_MAX 16000.0f
#define DSFXPARAMEQ_BANDWIDTH_MIN 1.0f
#define DSFXPARAMEQ_BANDWIDTH_MAX 36.0f
#define DSFXPARAMEQ_GAIN_MIN -15.0f
#define DSFXPARAMEQ_GAIN_MAX 15.0f

typedef struct _DSFXI3DL2Reverb {
  LONG lRoom;                /* mB */
  LONG lRoomHF;              /* mB */
  float flRoomRolloffFactor; /* not used: there is no distance */
  float flDecayTime;         /* seconds */
  float flDecayHFRatio;
  LONG lReflections;        /* mB */
  float flReflectionsDelay; /* seconds */
  LONG lReverb;             /* mB */
  float flReverbDelay;      /* seconds */
  float flDiffusion;        /* percent */
  float flDensity;          /* percent */
  float flHFReference;      /* Hz */
} DSFXI3DL2Reverb, FAR *LPDSFXI3DL2Reverb;
typedef const DSFXI3DL2Reverb FAR *LPCDSFXI3DL2Reverb;
#define DSFX_I3DL2REVERB_ROOM_MIN -10000
#define DSFX_I3DL2REVERB_ROOM_MAX 0
#define DSFX_I3DL2REVERB_ROOM_DEFAULT -1000
#define DSFX_I3DL2REVERB_ROOMHF_MIN -10000
#define DSFX_I3DL2REVERB_ROOMHF_MAX 0
#define DSFX_I3DL2REVERB_ROOMHF_DEFAULT -100
#define DSFX_I3DL2REVERB_ROOMROLLOFFFACTOR_MIN 0.0f
#define DSFX_I3DL2REVERB_ROOMROLLOFFFACTOR_MAX 10.0f
#define DSFX_I3DL2REVERB_ROOMROLLOFFFACTOR_DEFAULT 0.0f
#define DSFX_I3DL2REVERB_DECAYTIME_MIN 0.1f
#define DSFX_I3DL2REVERB_DECAYTIME_MAX 20.0f
#define DSFX_I3DL2REVERB_DECAYTIME_DEFAULT 1.49f
#define DSFX_I3DL2REVERB_DECAYHFRATIO_MIN 0.1f
#define DSFX_I3DL2REVERB_DECAYHFRATIO_MAX 2.0f
#define DSFX_I3DL2REVERB_DECAYHFRATIO_DEFAULT 0.83f
#define DSFX_I3DL2REVERB_REFLECTIONS_MIN -10000
#define DSFX_I3DL2REVERB_REFLECTIONS_MAX 1000
#define DSFX_I3DL2REVERB_REFLECTIONS_DEFAULT -2602
#define DSFX_I3DL2REVERB_REFLECTIONSDELAY_MIN 0.0f
#define DSFX_I3DL2REVERB_REFLECTIONSDELAY_MAX 0.3f
#define DSFX_I3DL2REVERB_REFLECTIONSDELAY_DEFAULT 0.007f
#define DSFX_I3DL2REVERB_REVERB_MIN -10000
#define DSFX_I3DL2REVERB_REVERB_MAX 2000
#define DSFX_I3DL2REVERB_REVERB_DEFAULT 200
#define DSFX_I3DL2REVERB_REVERBDELAY_MIN 0.0f
#define DSFX_I3DL2REVERB_REVERBDELAY_MAX 0.1f
#define DSFX_I3DL2REVERB_REVERBDELAY_DEFAULT 0.011f
#define DSFX_I3DL2REVERB_DIFFUSION_MIN 0.0f
#define DSFX_I3DL2REVERB_DIFFUSION_MAX 100.0f
#define DSFX_I3DL2REVERB_DIFFUSION_DEFAULT 100.0f
#define DSFX_I3DL2REVERB_DENSITY_MIN 0.0f
#define DSFX_I3DL2REVERB_DENSITY_MAX 100.0f
#define DSFX_I3DL2REVERB_DENSITY_DEFAULT 100.0f
#define DSFX_I3DL2REVERB_HFREFERENCE_MIN 20.0f
#define DSFX_I3DL2REVERB_HFREFERENCE_MAX 20000.0f
#define DSFX_I3DL2REVERB_HFREFERENCE_DEFAULT 5000.0f
#define DSFX_I3DL2REVERB_QUALITY_MIN 0
#define DSFX_I3DL2REVERB_QUALITY_MAX 3
#define DSFX_I3DL2REVERB_QUALITY_DEFAULT 2

/* The environments of IDirectSoundFXI3DL2Reverb::SetPreset. */
enum {
  DSFX_I3DL2_ENVIRONMENT_PRESET_DEFAULT = 0,
  DSFX_I3DL2_ENVIRONMENT_PRESET_GENERIC,
  DSFX_I3DL2_ENVIRONMENT_PRESET_PADDEDCELL,
  DSFX_I3DL2_ENVIRONMENT_PRESET_ROOM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_BATHROOM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_LIVINGROOM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_STONEROOM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_AUDITORIUM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_CONCERTHALL,
  DSFX_I3DL2_ENVIRONMENT_PRESET_CAVE,
  DSFX_I3DL2_ENVIRONMENT_PRESET_ARENA,
  DSFX_I3DL2_ENVIRONMENT_PRESET_HANGAR,
  DSFX_I3DL2_ENVIRONMENT_PRESET_CARPETEDHALLWAY,
  DSFX_I3DL2_ENVIRONMENT_PRESET_HALLWAY,
  DSFX_I3DL2_ENVIRONMENT_PRESET_STONECORRIDOR,
  DSFX_I3DL2_ENVIRONMENT_PRESET_ALLEY,
  DSFX_I3DL2_ENVIRONMENT_PRESET_FOREST,
  DSFX_I3DL2_ENVIRONMENT_PRESET_CITY,
  DSFX_I3DL2_ENVIRONMENT_PRESET_MOUNTAINS,
  DSFX_I3DL2_ENVIRONMENT_PRESET_QUARRY,
  DSFX_I3DL2_ENVIRONMENT_PRESET_PLAIN,
  DSFX_I3DL2_ENVIRONMENT_PRESET_PARKINGLOT,
  DSFX_I3DL2_ENVIRONMENT_PRESET_SEWERPIPE,
  DSFX_I3DL2_ENVIRONMENT_PRESET_UNDERWATER,
  DSFX_I3DL2_ENVIRONMENT_PRESET_SMALLROOM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_MEDIUMROOM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_LARGEROOM,
  DSFX_I3DL2_ENVIRONMENT_PRESET_MEDIUMHALL,
  DSFX_I3DL2_ENVIRONMENT_PRESET_LARGEHALL,
  DSFX_I3DL2_ENVIRONMENT_PRESET_PLATE,
};

/* The values of the environments, in the order of DSFXI3DL2Reverb
 * (from the I3DL2 guidelines of the IASIG). */
#define I3DL2_ENVIRONMENT_PRESET_DEFAULT -1000, -100, 0.0f, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_GENERIC -1000, -100, 0.0f, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_PADDEDCELL -1000, -6000, 0.0f, 0.17f, 0.10f, -1204, 0.001f, 207, 0.002f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_ROOM -1000, -454, 0.0f, 0.40f, 0.83f, -1646, 0.002f, 53, 0.003f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_BATHROOM -1000, -1200, 0.0f, 1.49f, 0.54f, -370, 0.007f, 1030, 0.011f, 100.0f, 60.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_LIVINGROOM -1000, -6000, 0.0f, 0.50f, 0.10f, -1376, 0.003f, -1104, 0.004f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_STONEROOM -1000, -300, 0.0f, 2.31f, 0.64f, -711, 0.012f, 83, 0.017f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_AUDITORIUM -1000, -476, 0.0f, 4.32f, 0.59f, -789, 0.020f, -289, 0.030f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_CONCERTHALL -1000, -500, 0.0f, 3.92f, 0.70f, -1230, 0.020f, -2, 0.029f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_CAVE -1000, 0, 0.0f, 2.91f, 1.30f, -602, 0.015f, -302, 0.022f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_ARENA -1000, -698, 0.0f, 7.24f, 0.33f, -1166, 0.020f, 16, 0.030f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_HANGAR -1000, -1000, 0.0f, 10.05f, 0.23f, -602, 0.020f, 198, 0.030f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_CARPETEDHALLWAY -1000, -4000, 0.0f, 0.30f, 0.10f, -1831, 0.002f, -1630, 0.030f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_HALLWAY -1000, -300, 0.0f, 1.49f, 0.59f, -1219, 0.007f, 441, 0.011f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_STONECORRIDOR -1000, -237, 0.0f, 2.70f, 0.79f, -1214, 0.013f, 395, 0.020f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_ALLEY -1000, -270, 0.0f, 1.49f, 0.86f, -1204, 0.007f, -4, 0.011f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_FOREST -1000, -3300, 0.0f, 1.49f, 0.54f, -2560, 0.162f, -613, 0.088f, 79.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_CITY -1000, -800, 0.0f, 1.49f, 0.67f, -2273, 0.007f, -2217, 0.011f, 50.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_MOUNTAINS -1000, -2500, 0.0f, 1.49f, 0.21f, -2780, 0.300f, -2014, 0.100f, 27.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_QUARRY -1000, -1000, 0.0f, 1.49f, 0.83f, -10000, 0.061f, 500, 0.025f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_PLAIN -1000, -2000, 0.0f, 1.49f, 0.50f, -2466, 0.179f, -2514, 0.100f, 21.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_PARKINGLOT -1000, 0, 0.0f, 1.65f, 1.50f, -1363, 0.008f, -1153, 0.012f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_SEWERPIPE -1000, -1000, 0.0f, 2.81f, 0.14f, 429, 0.014f, 648, 0.021f, 80.0f, 60.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_UNDERWATER -1000, -4000, 0.0f, 1.49f, 0.10f, -449, 0.007f, 1700, 0.011f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_SMALLROOM -1000, -600, 0.0f, 1.10f, 0.83f, -400, 0.005f, 500, 0.010f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_MEDIUMROOM -1000, -600, 0.0f, 1.30f, 0.83f, -1000, 0.010f, -200, 0.020f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_LARGEROOM -1000, -600, 0.0f, 1.50f, 0.83f, -1600, 0.020f, -1000, 0.040f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_MEDIUMHALL -1000, -600, 0.0f, 1.80f, 0.70f, -1300, 0.015f, -800, 0.030f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_LARGEHALL -1000, -600, 0.0f, 1.80f, 0.70f, -2000, 0.030f, -1400, 0.060f, 100.0f, 100.0f, 5000.0f
#define I3DL2_ENVIRONMENT_PRESET_PLATE -1000, -200, 0.0f, 1.30f, 0.90f, 0, 0.002f, 0, 0.010f, 100.0f, 75.0f, 5000.0f

/* The materials of the I3DL2 guidelines: the occlusion in mB and the
 * low frequency ratio. DirectSound does not use them. */
enum {
  DSFX_I3DL2_MATERIAL_PRESET_SINGLEWINDOW = 0,
  DSFX_I3DL2_MATERIAL_PRESET_DOUBLEWINDOW,
  DSFX_I3DL2_MATERIAL_PRESET_THINDOOR,
  DSFX_I3DL2_MATERIAL_PRESET_THICKDOOR,
  DSFX_I3DL2_MATERIAL_PRESET_WOODWALL,
  DSFX_I3DL2_MATERIAL_PRESET_BRICKWALL,
  DSFX_I3DL2_MATERIAL_PRESET_STONEWALL,
  DSFX_I3DL2_MATERIAL_PRESET_CURTAIN,
};
#define I3DL2_MATERIAL_PRESET_SINGLEWINDOW -2800, 0.71f
#define I3DL2_MATERIAL_PRESET_DOUBLEWINDOW -5000, 0.40f
#define I3DL2_MATERIAL_PRESET_THINDOOR -1800, 0.66f
#define I3DL2_MATERIAL_PRESET_THICKDOOR -4400, 0.64f
#define I3DL2_MATERIAL_PRESET_WOODWALL -4000, 0.50f
#define I3DL2_MATERIAL_PRESET_BRICKWALL -5000, 0.60f
#define I3DL2_MATERIAL_PRESET_STONEWALL -6000, 0.68f
#define I3DL2_MATERIAL_PRESET_CURTAIN -1200, 0.15f

typedef struct _DSFXWavesReverb {
  float fInGain;          /* dB */
  float fReverbMix;       /* dB */
  float fReverbTime;      /* milliseconds */
  float fHighFreqRTRatio; /* the high frequency part of the reverb time */
} DSFXWavesReverb, FAR *LPDSFXWavesReverb;
typedef const DSFXWavesReverb FAR *LPCDSFXWavesReverb;
#define DSFX_WAVESREVERB_INGAIN_MIN -96.0f
#define DSFX_WAVESREVERB_INGAIN_MAX 0.0f
#define DSFX_WAVESREVERB_INGAIN_DEFAULT 0.0f
#define DSFX_WAVESREVERB_REVERBMIX_MIN -96.0f
#define DSFX_WAVESREVERB_REVERBMIX_MAX 0.0f
#define DSFX_WAVESREVERB_REVERBMIX_DEFAULT 0.0f
#define DSFX_WAVESREVERB_REVERBTIME_MIN 0.001f
#define DSFX_WAVESREVERB_REVERBTIME_MAX 3000.0f
#define DSFX_WAVESREVERB_REVERBTIME_DEFAULT 1000.0f
#define DSFX_WAVESREVERB_HIGHFREQRTRATIO_MIN 0.001f
#define DSFX_WAVESREVERB_HIGHFREQRTRATIO_MAX 0.999f
#define DSFX_WAVESREVERB_HIGHFREQRTRATIO_DEFAULT 0.001f

/* The interfaces of the standard effects. */
typedef struct IDirectSoundFXGargle FAR *LPDIRECTSOUNDFXGARGLE;
#define IDirectSoundFXGargle8 IDirectSoundFXGargle
#define LPDIRECTSOUNDFXGARGLE8 LPDIRECTSOUNDFXGARGLE
typedef struct IDirectSoundFXChorus FAR *LPDIRECTSOUNDFXCHORUS;
#define IDirectSoundFXChorus8 IDirectSoundFXChorus
#define LPDIRECTSOUNDFXCHORUS8 LPDIRECTSOUNDFXCHORUS
typedef struct IDirectSoundFXFlanger FAR *LPDIRECTSOUNDFXFLANGER;
#define IDirectSoundFXFlanger8 IDirectSoundFXFlanger
#define LPDIRECTSOUNDFXFLANGER8 LPDIRECTSOUNDFXFLANGER
typedef struct IDirectSoundFXEcho FAR *LPDIRECTSOUNDFXECHO;
#define IDirectSoundFXEcho8 IDirectSoundFXEcho
#define LPDIRECTSOUNDFXECHO8 LPDIRECTSOUNDFXECHO
typedef struct IDirectSoundFXDistortion FAR *LPDIRECTSOUNDFXDISTORTION;
#define IDirectSoundFXDistortion8 IDirectSoundFXDistortion
#define LPDIRECTSOUNDFXDISTORTION8 LPDIRECTSOUNDFXDISTORTION
typedef struct IDirectSoundFXCompressor FAR *LPDIRECTSOUNDFXCOMPRESSOR;
#define IDirectSoundFXCompressor8 IDirectSoundFXCompressor
#define LPDIRECTSOUNDFXCOMPRESSOR8 LPDIRECTSOUNDFXCOMPRESSOR
typedef struct IDirectSoundFXParamEq FAR *LPDIRECTSOUNDFXPARAMEQ;
#define IDirectSoundFXParamEq8 IDirectSoundFXParamEq
#define LPDIRECTSOUNDFXPARAMEQ8 LPDIRECTSOUNDFXPARAMEQ
typedef struct IDirectSoundFXI3DL2Reverb FAR *LPDIRECTSOUNDFXI3DL2REVERB;
#define IDirectSoundFXI3DL2Reverb8 IDirectSoundFXI3DL2Reverb
#define LPDIRECTSOUNDFXI3DL2REVERB8 LPDIRECTSOUNDFXI3DL2REVERB
typedef struct IDirectSoundFXWavesReverb FAR *LPDIRECTSOUNDFXWAVESREVERB;
#define IDirectSoundFXWavesReverb8 IDirectSoundFXWavesReverb
#define LPDIRECTSOUNDFXWAVESREVERB8 LPDIRECTSOUNDFXWAVESREVERB

#undef INTERFACE
#define INTERFACE IDirectSoundFXGargle
DECLARE_INTERFACE_(IDirectSoundFXGargle, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXGargle) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXGargle) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXChorus
DECLARE_INTERFACE_(IDirectSoundFXChorus, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXChorus) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXChorus) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXFlanger
DECLARE_INTERFACE_(IDirectSoundFXFlanger, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXFlanger) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXFlanger) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXEcho
DECLARE_INTERFACE_(IDirectSoundFXEcho, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXEcho) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXEcho) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXDistortion
DECLARE_INTERFACE_(IDirectSoundFXDistortion, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXDistortion) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXDistortion) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXCompressor
DECLARE_INTERFACE_(IDirectSoundFXCompressor, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXCompressor) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXCompressor) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXParamEq
DECLARE_INTERFACE_(IDirectSoundFXParamEq, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXParamEq) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXParamEq) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXI3DL2Reverb
DECLARE_INTERFACE_(IDirectSoundFXI3DL2Reverb, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXI3DL2Reverb) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXI3DL2Reverb) PURE;
  STDMETHOD(SetPreset)(THIS_ DWORD) PURE;
  STDMETHOD(GetPreset)(THIS_ LPDWORD) PURE;
  STDMETHOD(SetQuality)(THIS_ LONG) PURE;
  STDMETHOD(GetQuality)(THIS_ LONG FAR *) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectSoundFXWavesReverb
DECLARE_INTERFACE_(IDirectSoundFXWavesReverb, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(SetAllParameters)(THIS_ LPCDSFXWavesReverb) PURE;
  STDMETHOD(GetAllParameters)(THIS_ LPDSFXWavesReverb) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectSoundFXGargle_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXGargle_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXGargle_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXGargle_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXGargle_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXChorus_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXChorus_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXChorus_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXChorus_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXChorus_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXFlanger_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXFlanger_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXFlanger_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXFlanger_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXFlanger_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXEcho_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXEcho_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXEcho_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXEcho_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXEcho_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXDistortion_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXDistortion_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXDistortion_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXDistortion_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXDistortion_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXCompressor_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXCompressor_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXCompressor_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXCompressor_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXCompressor_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXParamEq_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXParamEq_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXParamEq_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXParamEq_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXParamEq_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXI3DL2Reverb_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXI3DL2Reverb_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXI3DL2Reverb_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXI3DL2Reverb_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXI3DL2Reverb_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXWavesReverb_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectSoundFXWavesReverb_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectSoundFXWavesReverb_Release(p) (p)->lpVtbl->Release(p)
#define IDirectSoundFXWavesReverb_SetAllParameters(p, a) (p)->lpVtbl->SetAllParameters(p, a)
#define IDirectSoundFXWavesReverb_GetAllParameters(p, a) (p)->lpVtbl->GetAllParameters(p, a)
#define IDirectSoundFXI3DL2Reverb_SetPreset(p, a) (p)->lpVtbl->SetPreset(p, a)
#define IDirectSoundFXI3DL2Reverb_GetPreset(p, a) (p)->lpVtbl->GetPreset(p, a)
#define IDirectSoundFXI3DL2Reverb_SetQuality(p, a) (p)->lpVtbl->SetQuality(p, a)
#define IDirectSoundFXI3DL2Reverb_GetQuality(p, a) (p)->lpVtbl->GetQuality(p, a)
#endif

/* Makes a DirectSound object for the device guid (NULL for the primary
 * device). */
HRESULT WINAPI DirectSoundCreate(LPCGUID guid, LPDIRECTSOUND FAR *out, LPUNKNOWN outer);
/* Calls cb for each sound device. */
HRESULT WINAPI DirectSoundEnumerateA(LPDSENUMCALLBACKA cb, LPVOID ctx);
#define DirectSoundEnumerate DirectSoundEnumerateA
/* Makes a capture object for the capture device guid (NULL for the
 * default device). Without an input device it gives DSERR_NODRIVER. */
HRESULT WINAPI DirectSoundCaptureCreate(LPCGUID guid, LPDIRECTSOUNDCAPTURE FAR *out,
                                        LPUNKNOWN outer);
/* Calls cb for each capture device. */
HRESULT WINAPI DirectSoundCaptureEnumerateA(LPDSENUMCALLBACKA cb, LPVOID ctx);
#define DirectSoundCaptureEnumerate DirectSoundCaptureEnumerateA
/* Makes a DirectSound 8 object for the device guid (NULL,
 * DSDEVID_DefaultPlayback, DSDEVID_DefaultVoicePlayback or a device
 * GUID). */
HRESULT WINAPI DirectSoundCreate8(LPCGUID guid, LPDIRECTSOUND8 FAR *out, LPUNKNOWN outer);
/* Makes a capture object (NULL, DSDEVID_DefaultCapture,
 * DSDEVID_DefaultVoiceCapture or the capture device GUID). */
HRESULT WINAPI DirectSoundCaptureCreate8(LPCGUID guid, LPDIRECTSOUNDCAPTURE8 FAR *out,
                                         LPUNKNOWN outer);
/* Makes a capture buffer and a sound buffer on one full duplex object. */
HRESULT WINAPI DirectSoundFullDuplexCreate(LPCGUID capture, LPCGUID render,
                                           LPCDSCBUFFERDESC cdesc, LPCDSBUFFERDESC desc,
                                           HWND hwnd, DWORD level, LPDIRECTSOUNDFULLDUPLEX FAR *fd,
                                           LPDIRECTSOUNDCAPTUREBUFFER8 FAR *cbuf,
                                           LPDIRECTSOUNDBUFFER8 FAR *buf, LPUNKNOWN outer);
/* Gives in *dst the device GUID of src: a DSDEVID_ GUID or a device
 * GUID. */
HRESULT WINAPI GetDeviceID(LPCGUID src, LPGUID dst);

#ifdef __cplusplus
}
#endif

#endif /* __DSOUND_INCLUDED__ */
