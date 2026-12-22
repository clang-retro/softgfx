/* dmusici.h - the performance layer of DirectMusic, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published DirectMusic API reference. It
 * has the types, the constants, the GUIDs and the interfaces of the
 * loader, the performance, the segments, the segment states, the tracks,
 * the graphs, the tools and the audio paths of DirectX 6, 7 and 8.
 *
 * softgfx has no CoCreateInstance for DirectMusic. Use
 * SgfxDirectMusicCreate with the class ID. See docs/directmusic.md.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _DMUSICI_
#define _DMUSICI_

#include "dmusicc.h"

#ifdef SGFX_WINDOWS
#ifdef _WIN32
#include <objbase.h>
#else
#include <ole2.h>
#endif
#else
#include "sgfx_objidl.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Windows 3.x and the other systems have no LONGLONG. */
#if !defined(_WIN32) && !defined(SGFX_LONGLONG_DEFINED)
#define SGFX_LONGLONG_DEFINED
typedef long long LONGLONG;
#endif

/* A time in music units: DMUS_PPQ units for each quarter note. */
typedef long MUSIC_TIME;

#define DMUS_PPQ 768
#define DMUS_MAX_NAME 64
#define DMUS_MAX_CATEGORY 64
#define DMUS_MAX_FILENAME 260

#define MT_MIN 0x80000000L
#define MT_MAX 0x7FFFFFFFL

typedef struct IDirectMusicLoader FAR *LPDIRECTMUSICLOADER;
typedef struct IDirectMusicLoader8 FAR *LPDIRECTMUSICLOADER8;
typedef struct IDirectMusicObject FAR *LPDIRECTMUSICOBJECT;
typedef struct IDirectMusicGetLoader FAR *LPDIRECTMUSICGETLOADER;
typedef struct IDirectMusicSegment FAR *LPDIRECTMUSICSEGMENT;
typedef struct IDirectMusicSegment8 FAR *LPDIRECTMUSICSEGMENT8;
typedef struct IDirectMusicSegmentState FAR *LPDIRECTMUSICSEGMENTSTATE;
typedef struct IDirectMusicSegmentState8 FAR *LPDIRECTMUSICSEGMENTSTATE8;
typedef struct IDirectMusicPerformance FAR *LPDIRECTMUSICPERFORMANCE;
typedef struct IDirectMusicPerformance8 FAR *LPDIRECTMUSICPERFORMANCE8;
typedef struct IDirectMusicTrack FAR *LPDIRECTMUSICTRACK;
typedef struct IDirectMusicGraph FAR *LPDIRECTMUSICGRAPH;
typedef struct IDirectMusicTool FAR *LPDIRECTMUSICTOOL;
typedef struct IDirectMusicAudioPath FAR *LPDIRECTMUSICAUDIOPATH;

/* ---- Objects and the loader ---- */

#define DMUS_OBJ_OBJECT (1UL << 0)
#define DMUS_OBJ_CLASS (1UL << 1)
#define DMUS_OBJ_NAME (1UL << 2)
#define DMUS_OBJ_CATEGORY (1UL << 3)
#define DMUS_OBJ_FILENAME (1UL << 4)
#define DMUS_OBJ_FULLPATH (1UL << 5)
#define DMUS_OBJ_URL (1UL << 6)
#define DMUS_OBJ_VERSION (1UL << 7)
#define DMUS_OBJ_DATE (1UL << 8)
#define DMUS_OBJ_LOADED (1UL << 9)
#define DMUS_OBJ_MEMORY (1UL << 10)
#define DMUS_OBJ_STREAM (1UL << 11)

typedef struct _DMUS_VERSION {
  DWORD dwVersionMS;
  DWORD dwVersionLS;
} DMUS_VERSION, FAR *LPDMUS_VERSION;

/* The description of an object of a file, a memory block or a stream. */
typedef struct _DMUS_OBJECTDESC {
  DWORD dwSize;
  DWORD dwValidData;
  GUID guidObject;
  GUID guidClass;
  FILETIME ftDate;
  DMUS_VERSION vVersion;
  WCHAR wszName[DMUS_MAX_NAME];
  WCHAR wszCategory[DMUS_MAX_CATEGORY];
  WCHAR wszFileName[DMUS_MAX_FILENAME];
  LONGLONG llMemLength;
  LPBYTE pbMemData;
  IStream FAR *pStream;
} DMUS_OBJECTDESC, FAR *LPDMUS_OBJECTDESC;

/* ---- Messages ---- */

#define DMUS_PMSGF_REFTIME 1
#define DMUS_PMSGF_MUSICTIME 2
#define DMUS_PMSGF_TOOL_IMMEDIATE 4
#define DMUS_PMSGF_TOOL_QUEUE 8
#define DMUS_PMSGF_TOOL_ATTIME 0x10
#define DMUS_PMSGF_TOOL_FLUSH 0x20
#define DMUS_PMSGF_LOCKTOREFTIME 0x40
#define DMUS_PMSGF_DX8 0x80

#define DMUS_PMSGT_MIDI 0
#define DMUS_PMSGT_NOTE 1
#define DMUS_PMSGT_SYSEX 2
#define DMUS_PMSGT_NOTIFICATION 3
#define DMUS_PMSGT_TEMPO 4
#define DMUS_PMSGT_CURVE 5
#define DMUS_PMSGT_TIMESIG 6
#define DMUS_PMSGT_PATCH 7
#define DMUS_PMSGT_TRANSPOSE 8
#define DMUS_PMSGT_CHANNEL_PRIORITY 9
#define DMUS_PMSGT_STOP 10
#define DMUS_PMSGT_DIRTY 11
#define DMUS_PMSGT_WAVE 12
#define DMUS_PMSGT_LYRIC 13
#define DMUS_PMSGT_SCRIPTLYRIC 14
#define DMUS_PMSGT_USER 255

#define DMUS_PCHANNEL_BROADCAST_PERFORMANCE 0xFFFFFFFF
#define DMUS_PCHANNEL_BROADCAST_AUDIOPATH 0xFFFFFFFE
#define DMUS_PCHANNEL_BROADCAST_SEGMENT 0xFFFFFFFD
#define DMUS_PCHANNEL_BROADCAST_GROUPS 0xFFFFFFFC

/* The first fields of each message. */
#define DMUS_PMSG_PART                                                                             \
  DWORD dwSize;                                                                                    \
  REFERENCE_TIME rtTime;                                                                           \
  MUSIC_TIME mtTime;                                                                               \
  DWORD dwFlags;                                                                                   \
  DWORD dwPChannel;                                                                                \
  DWORD dwVirtualTrackID;                                                                          \
  struct IDirectMusicTool FAR *pTool;                                                              \
  struct IDirectMusicGraph FAR *pGraph;                                                            \
  DWORD dwType;                                                                                    \
  DWORD dwVoiceID;                                                                                 \
  DWORD dwGroupID;                                                                                 \
  IUnknown FAR *punkUser;

typedef struct _DMUS_PMSG {
  DMUS_PMSG_PART
} DMUS_PMSG;

typedef struct _DMUS_MIDI_PMSG {
  DMUS_PMSG_PART
  BYTE bStatus;
  BYTE bByte1;
  BYTE bByte2;
  BYTE bPad[1];
} DMUS_MIDI_PMSG;

#define DMUS_NOTEF_NOTEON 1
#define DMUS_NOTEF_NOINVALIDATE 2
#define DMUS_NOTEF_NOINVALIDATE_INSCALE 4
#define DMUS_NOTEF_NOINVALIDATE_INCHORD 8
#define DMUS_NOTEF_REGENERATE 0x10

typedef struct _DMUS_NOTE_PMSG {
  DMUS_PMSG_PART
  MUSIC_TIME mtDuration;
  WORD wMusicValue;
  WORD wMeasure;
  short nOffset;
  BYTE bBeat;
  BYTE bGrid;
  BYTE bVelocity;
  BYTE bFlags;
  BYTE bTimeRange;
  BYTE bDurRange;
  BYTE bVelRange;
  BYTE bPlayModeFlags;
  BYTE bSubChordLevel;
  BYTE bMidiValue;
  char cTranspose;
} DMUS_NOTE_PMSG;

typedef struct _DMUS_PATCH_PMSG {
  DMUS_PMSG_PART
  BYTE byInstrument;
  BYTE byMSB;
  BYTE byLSB;
  BYTE byPad[1];
} DMUS_PATCH_PMSG;

typedef struct _DMUS_TEMPO_PMSG {
  DMUS_PMSG_PART
  double dblTempo;
} DMUS_TEMPO_PMSG;

typedef struct _DMUS_SYSEX_PMSG {
  DMUS_PMSG_PART
  DWORD dwLen;
  BYTE abData[1];
} DMUS_SYSEX_PMSG;

typedef struct _DMUS_TRANSPOSE_PMSG {
  DMUS_PMSG_PART
  short nTranspose;
  WORD wMergeIndex;
} DMUS_TRANSPOSE_PMSG;

typedef struct _DMUS_NOTIFICATION_PMSG {
  DMUS_PMSG_PART
  GUID guidNotificationType;
  DWORD dwNotificationOption;
  DWORD dwField1;
  DWORD dwField2;
} DMUS_NOTIFICATION_PMSG;

#define DMUS_NOTIFICATION_SEGSTART 0
#define DMUS_NOTIFICATION_SEGEND 1
#define DMUS_NOTIFICATION_SEGALMOSTEND 2
#define DMUS_NOTIFICATION_SEGLOOP 3
#define DMUS_NOTIFICATION_SEGABORT 4
#define DMUS_NOTIFICATION_MUSICSTARTED 0
#define DMUS_NOTIFICATION_MUSICSTOPPED 1
#define DMUS_NOTIFICATION_MUSICALMOSTEND 2
#define DMUS_NOTIFICATION_MEASUREBEAT 0

/* ---- Time signatures and chords ---- */

typedef struct _DMUS_TIMESIGNATURE {
  MUSIC_TIME mtTime;
  BYTE bBeatsPerMeasure;
  BYTE bBeat;
  WORD wGridsPerBeat;
} DMUS_TIMESIGNATURE;

typedef struct _DMUS_TEMPO_PARAM {
  MUSIC_TIME mtTime;
  double dblTempo;
} DMUS_TEMPO_PARAM;

#define DMUS_MAXSUBCHORD 8

typedef struct _DMUS_SUBCHORD {
  DWORD dwChordPattern;
  DWORD dwScalePattern;
  DWORD dwInversionPoints;
  DWORD dwLevels;
  BYTE bChordRoot;
  BYTE bScaleRoot;
} DMUS_SUBCHORD;

typedef struct _DMUS_CHORD_KEY {
  WCHAR wszName[16];
  WORD wMeasure;
  BYTE bBeat;
  BYTE bSubChordCount;
  DMUS_SUBCHORD SubChordList[DMUS_MAXSUBCHORD];
  DWORD dwScale;
  BYTE bKey;
  BYTE bFlags;
} DMUS_CHORD_KEY;

/* ---- Segments and the performance ---- */

#define DMUS_SEGF_REFTIME (1UL << 6)
#define DMUS_SEGF_SECONDARY (1UL << 7)
#define DMUS_SEGF_QUEUE (1UL << 8)
#define DMUS_SEGF_CONTROL (1UL << 9)
#define DMUS_SEGF_AFTERPREPARETIME (1UL << 10)
#define DMUS_SEGF_GRID (1UL << 11)
#define DMUS_SEGF_BEAT (1UL << 12)
#define DMUS_SEGF_MEASURE (1UL << 13)
#define DMUS_SEGF_DEFAULT (1UL << 14)
#define DMUS_SEGF_NOINVALIDATE (1UL << 15)
#define DMUS_SEGF_ALIGN (1UL << 16)
#define DMUS_SEGF_VALID_START_BEAT (1UL << 17)
#define DMUS_SEGF_VALID_START_GRID (1UL << 18)
#define DMUS_SEGF_VALID_START_TICK (1UL << 19)
#define DMUS_SEGF_AUTOTRANSITION (1UL << 20)
#define DMUS_SEGF_AFTERQUEUETIME (1UL << 21)
#define DMUS_SEGF_AFTERLATENCYTIME (1UL << 22)
#define DMUS_SEGF_SEGMENTEND (1UL << 23)
#define DMUS_SEGF_MARKER (1UL << 24)
#define DMUS_SEGF_TIMESIG_ALWAYS (1UL << 25)
#define DMUS_SEGF_USE_AUDIOPATH (1UL << 26)
#define DMUS_SEGF_VALID_START_MEASURE (1UL << 27)
#define DMUS_SEGF_INVALIDATE_PRI (1UL << 28)

#define DMUS_SEG_REPEAT_INFINITE 0xFFFFFFFF
#define DMUS_SEG_ALLTRACKS 0x80000000
#define DMUS_SEG_ANYTRACK 0x80000000

#define DMUS_TRACKCONFIG_OVERRIDE_ALL 1
#define DMUS_TRACKCONFIG_OVERRIDE_PRIMARY 2
#define DMUS_TRACKCONFIG_FALLBACK 4
#define DMUS_TRACKCONFIG_CONTROL_ENABLED 8
#define DMUS_TRACKCONFIG_PLAY_ENABLED 0x10
#define DMUS_TRACKCONFIG_NOTIFICATION_ENABLED 0x20
#define DMUS_TRACKCONFIG_DEFAULT                                                                   \
  (DMUS_TRACKCONFIG_CONTROL_ENABLED | DMUS_TRACKCONFIG_PLAY_ENABLED |                              \
   DMUS_TRACKCONFIG_NOTIFICATION_ENABLED)

#define DMUS_TIME_RESOLVE_AFTERPREPARETIME DMUS_SEGF_AFTERPREPARETIME
#define DMUS_TIME_RESOLVE_AFTERQUEUETIME DMUS_SEGF_AFTERQUEUETIME
#define DMUS_TIME_RESOLVE_AFTERLATENCYTIME DMUS_SEGF_AFTERLATENCYTIME
#define DMUS_TIME_RESOLVE_GRID DMUS_SEGF_GRID
#define DMUS_TIME_RESOLVE_BEAT DMUS_SEGF_BEAT
#define DMUS_TIME_RESOLVE_MEASURE DMUS_SEGF_MEASURE

#define DMUS_AUDIOF_3D 0x1
#define DMUS_AUDIOF_ENVIRON 0x2
#define DMUS_AUDIOF_EAX 0x4
#define DMUS_AUDIOF_DMOS 0x8
#define DMUS_AUDIOF_STREAMING 0x10
#define DMUS_AUDIOF_BUFFERS 0x20
#define DMUS_AUDIOF_ALL 0x3F

#define DMUS_AUDIOPARAMS_FEATURES 0x00000001
#define DMUS_AUDIOPARAMS_VOICES 0x00000002
#define DMUS_AUDIOPARAMS_SAMPLERATE 0x00000004
#define DMUS_AUDIOPARAMS_DEFAULTSYNTH 0x00000008

typedef struct _DMUS_AUDIOPARAMS {
  DWORD dwSize;
  BOOL fInitNow;
  DWORD dwValidData;
  DWORD dwFeatures;
  DWORD dwVoices;
  DWORD dwSampleRate;
  CLSID clsidDefaultSynth;
} DMUS_AUDIOPARAMS;

#define DMUS_APATH_SHARED_STEREOPLUSREVERB 1
#define DMUS_APATH_DYNAMIC_3D 6
#define DMUS_APATH_DYNAMIC_MONO 7
#define DMUS_APATH_DYNAMIC_STEREO 8

#define DMUS_PATH_SEGMENT 0x1000
#define DMUS_PATH_SEGMENT_TRACK 0x1100
#define DMUS_PATH_SEGMENT_GRAPH 0x1200
#define DMUS_PATH_SEGMENT_TOOL 0x1300
#define DMUS_PATH_AUDIOPATH 0x2000
#define DMUS_PATH_AUDIOPATH_GRAPH 0x2200
#define DMUS_PATH_AUDIOPATH_TOOL 0x2300
#define DMUS_PATH_PERFORMANCE 0x3000
#define DMUS_PATH_PERFORMANCE_GRAPH 0x3200
#define DMUS_PATH_PERFORMANCE_TOOL 0x3300
#define DMUS_PATH_PORT 0x4000
#define DMUS_PATH_BUFFER 0x6000
#define DMUS_PATH_BUFFER_DMO 0x6100
#define DMUS_PATH_MIXIN_BUFFER 0x7000
#define DMUS_PATH_MIXIN_BUFFER_DMO 0x7100
#define DMUS_PATH_PRIMARY_BUFFER 0x8000
#define DMUS_PCHANNEL_ALL 0xFFFFFFFB

#define DMUS_VOLUME_MAX 2000
#define DMUS_VOLUME_MIN -20000

/* ---- Class IDs ---- */

DEFINE_GUID(CLSID_DirectMusicPerformance, 0xD2AC2881, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicSegment, 0xD2AC2882, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicSegmentState, 0xD2AC2883, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicGraph, 0xD2AC2884, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicTempoTrack, 0xD2AC2885, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicSeqTrack, 0xD2AC2886, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicSysExTrack, 0xD2AC2887, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicTimeSigTrack, 0xD2AC2888, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicLoader, 0xD2AC2892, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicBandTrack, 0xD2AC2894, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(CLSID_DirectMusicAudioPathConfig, 0xEE0B9CA0, 0xA81E, 0x11D3, 0x9B, 0xD1, 0x00, 0x80,
            0xC7, 0x15, 0x0A, 0x74);

/* ---- Parameter, notification and object type GUIDs ---- */

DEFINE_GUID(GUID_DirectMusicAllTypes, 0xD2AC2893, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(GUID_NOTIFICATION_SEGMENT, 0xD2AC2899, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(GUID_NOTIFICATION_PERFORMANCE, 0x81F75BC5, 0x4E5D, 0x11D2, 0xBC, 0xC7, 0x00, 0xA0, 0xC9,
            0x22, 0xE6, 0xEB);
DEFINE_GUID(GUID_NOTIFICATION_MEASUREANDBEAT, 0xD2AC289A, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60,
            0x08, 0x93, 0xB1, 0xBD);
DEFINE_GUID(GUID_TimeSignature, 0xD2AC28A4, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(GUID_TempoParam, 0xD2AC28A5, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xB1,
            0xBD);
DEFINE_GUID(GUID_Download, 0xD2AC28A7, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xB1,
            0xBD);
DEFINE_GUID(GUID_Unload, 0xD2AC28A8, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xB1,
            0xBD);
DEFINE_GUID(GUID_Enable_Auto_Download, 0xD2AC28A9, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(GUID_Disable_Auto_Download, 0xD2AC28AA, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(GUID_PerfMasterTempo, 0xD2AC28B0, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(GUID_PerfMasterVolume, 0xD2AC28B1, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(GUID_PerfMasterGrooveLevel, 0xD2AC28B2, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(GUID_PerfAutoDownload, 0xFB09565B, 0x3631, 0x11D2, 0xBC, 0xB8, 0x00, 0xA0, 0xC9, 0x22,
            0xE6, 0xEB);
DEFINE_GUID(GUID_StandardMIDIFile, 0x06621075, 0xE92E, 0x11D1, 0xA8, 0xC5, 0x00, 0xC0, 0x4F, 0xA3,
            0x72, 0x6E);
DEFINE_GUID(GUID_ConnectToDLSCollection, 0x1DB1AE6B, 0xE92E, 0x11D1, 0xA8, 0xC5, 0x00, 0xC0, 0x4F,
            0xA3, 0x72, 0x6E);
DEFINE_GUID(GUID_DefaultGMCollection, 0xF17E8673, 0xC3B4, 0x11D1, 0x87, 0x0B, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(GUID_DownloadToAudioPath, 0x9F2C0341, 0xC5C4, 0x11D3, 0x9B, 0xD1, 0x44, 0x45, 0x53,
            0x54, 0x00, 0x00);
DEFINE_GUID(GUID_UnloadFromAudioPath, 0x9F2C0342, 0xC5C4, 0x11D3, 0x9B, 0xD1, 0x44, 0x45, 0x53,
            0x54, 0x00, 0x00);

/* ---- Interface IDs ---- */

DEFINE_GUID(IID_IDirectMusicLoader, 0x2FFAACA2, 0x5DCA, 0x11D2, 0xAF, 0xA6, 0x00, 0xAA, 0x00, 0x24,
            0xD8, 0xB6);
DEFINE_GUID(IID_IDirectMusicLoader8, 0x19E7C08C, 0x0A44, 0x4E6A, 0xA1, 0x16, 0x59, 0x5A, 0x7C, 0xD5,
            0xDE, 0x8C);
DEFINE_GUID(IID_IDirectMusicGetLoader, 0x68A04844, 0xD13D, 0x11D1, 0xAF, 0xA6, 0x00, 0xAA, 0x00,
            0x24, 0xD8, 0xB6);
DEFINE_GUID(IID_IDirectMusicObject, 0xD2AC28B5, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicSegment, 0xF96029A2, 0x4282, 0x11D2, 0x87, 0x17, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicSegment8, 0xC6784488, 0x41A3, 0x418F, 0xAA, 0x15, 0xB3, 0x50, 0x93,
            0xBA, 0x42, 0xD4);
DEFINE_GUID(IID_IDirectMusicSegmentState, 0xA3AFDCC7, 0xD3EE, 0x11D1, 0xBC, 0x8D, 0x00, 0xA0, 0xC9,
            0x22, 0xE6, 0xEB);
DEFINE_GUID(IID_IDirectMusicSegmentState8, 0xA50E4730, 0x0AE4, 0x48A7, 0x98, 0x39, 0xBC, 0x04, 0xBF,
            0xE0, 0x77, 0x72);
DEFINE_GUID(IID_IDirectMusicPerformance, 0x07D43D03, 0x6523, 0x11D2, 0x87, 0x1D, 0x00, 0x60, 0x08,
            0x93, 0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicPerformance8, 0x679C4137, 0xC62E, 0x4147, 0xB2, 0xB4, 0x9D, 0x56, 0x9A,
            0xCB, 0x25, 0x4C);
DEFINE_GUID(IID_IDirectMusicTrack, 0xF96029A1, 0x4282, 0x11D2, 0x87, 0x17, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicGraph, 0x2BEFC277, 0x5497, 0x11D2, 0xBC, 0xCB, 0x00, 0xA0, 0xC9, 0x22,
            0xE6, 0xEB);
DEFINE_GUID(IID_IDirectMusicTool, 0xD2AC28BA, 0xB39B, 0x11D1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93,
            0xB1, 0xBD);
DEFINE_GUID(IID_IDirectMusicAudioPath, 0xC87631F5, 0x23BE, 0x4986, 0x88, 0x36, 0x05, 0x83, 0x2F,
            0xCC, 0x48, 0xF9);

/* ---- Interfaces ---- */

#undef INTERFACE
#define INTERFACE IDirectMusicObject
DECLARE_INTERFACE_(IDirectMusicObject, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetDescriptor)(THIS_ LPDMUS_OBJECTDESC pDesc) PURE;
  STDMETHOD(SetDescriptor)(THIS_ LPDMUS_OBJECTDESC pDesc) PURE;
  STDMETHOD(ParseDescriptor)(THIS_ IStream FAR * pStream, LPDMUS_OBJECTDESC pDesc) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicLoader
DECLARE_INTERFACE_(IDirectMusicLoader, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetObject)(THIS_ LPDMUS_OBJECTDESC pDesc, REFIID riid, LPVOID FAR * ppv) PURE;
  STDMETHOD(SetObject)(THIS_ LPDMUS_OBJECTDESC pDesc) PURE;
  STDMETHOD(SetSearchDirectory)(THIS_ REFGUID rguidClass, WCHAR FAR * pwzPath, BOOL fClear) PURE;
  STDMETHOD(ScanDirectory)
  (THIS_ REFGUID rguidClass, WCHAR FAR * pwzFileExtension, WCHAR FAR * pwzScanFileName) PURE;
  STDMETHOD(CacheObject)(THIS_ IDirectMusicObject FAR * pObject) PURE;
  STDMETHOD(ReleaseObject)(THIS_ IDirectMusicObject FAR * pObject) PURE;
  STDMETHOD(ClearCache)(THIS_ REFGUID rguidClass) PURE;
  STDMETHOD(EnableCache)(THIS_ REFGUID rguidClass, BOOL fEnable) PURE;
  STDMETHOD(EnumObject)(THIS_ REFGUID rguidClass, DWORD dwIndex, LPDMUS_OBJECTDESC pDesc) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicLoader8
DECLARE_INTERFACE_(IDirectMusicLoader8, IDirectMusicLoader) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetObject)(THIS_ LPDMUS_OBJECTDESC pDesc, REFIID riid, LPVOID FAR * ppv) PURE;
  STDMETHOD(SetObject)(THIS_ LPDMUS_OBJECTDESC pDesc) PURE;
  STDMETHOD(SetSearchDirectory)(THIS_ REFGUID rguidClass, WCHAR FAR * pwzPath, BOOL fClear) PURE;
  STDMETHOD(ScanDirectory)
  (THIS_ REFGUID rguidClass, WCHAR FAR * pwzFileExtension, WCHAR FAR * pwzScanFileName) PURE;
  STDMETHOD(CacheObject)(THIS_ IDirectMusicObject FAR * pObject) PURE;
  STDMETHOD(ReleaseObject)(THIS_ IDirectMusicObject FAR * pObject) PURE;
  STDMETHOD(ClearCache)(THIS_ REFGUID rguidClass) PURE;
  STDMETHOD(EnableCache)(THIS_ REFGUID rguidClass, BOOL fEnable) PURE;
  STDMETHOD(EnumObject)(THIS_ REFGUID rguidClass, DWORD dwIndex, LPDMUS_OBJECTDESC pDesc) PURE;
  STDMETHOD_(void, CollectGarbage)(THIS) PURE;
  STDMETHOD(ReleaseObjectByUnknown)(THIS_ IUnknown FAR * pObject) PURE;
  STDMETHOD(LoadObjectFromFile)
  (THIS_ REFGUID rguidClassID, REFIID iidInterfaceID, WCHAR FAR * pwzFilePath,
   void FAR *FAR *ppObject) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicGetLoader
DECLARE_INTERFACE_(IDirectMusicGetLoader, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetLoader)(THIS_ IDirectMusicLoader FAR * FAR * ppLoader) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicSegment
DECLARE_INTERFACE_(IDirectMusicSegment, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetLength)(THIS_ MUSIC_TIME FAR * pmtLength) PURE;
  STDMETHOD(SetLength)(THIS_ MUSIC_TIME mtLength) PURE;
  STDMETHOD(GetRepeats)(THIS_ DWORD FAR * pdwRepeats) PURE;
  STDMETHOD(SetRepeats)(THIS_ DWORD dwRepeats) PURE;
  STDMETHOD(GetDefaultResolution)(THIS_ DWORD FAR * pdwResolution) PURE;
  STDMETHOD(SetDefaultResolution)(THIS_ DWORD dwResolution) PURE;
  STDMETHOD(GetTrack)
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex,
   struct IDirectMusicTrack FAR * FAR * ppTrack) PURE;
  STDMETHOD(GetTrackGroup)
  (THIS_ struct IDirectMusicTrack FAR * pTrack, DWORD FAR * pdwGroupBits) PURE;
  STDMETHOD(InsertTrack)(THIS_ struct IDirectMusicTrack FAR * pTrack, DWORD dwGroupBits) PURE;
  STDMETHOD(RemoveTrack)(THIS_ struct IDirectMusicTrack FAR * pTrack) PURE;
  STDMETHOD(InitPlay)
  (THIS_ struct IDirectMusicSegmentState FAR * FAR * ppSegState,
   struct IDirectMusicPerformance FAR * pPerformance, DWORD dwFlags) PURE;
  STDMETHOD(GetGraph)(THIS_ struct IDirectMusicGraph FAR * FAR * ppGraph) PURE;
  STDMETHOD(SetGraph)(THIS_ struct IDirectMusicGraph FAR * pGraph) PURE;
  STDMETHOD(AddNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;
  STDMETHOD(RemoveNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;
  STDMETHOD(GetParam)
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex, MUSIC_TIME mtTime,
   MUSIC_TIME FAR * pmtNext, void FAR *pParam) PURE;
  STDMETHOD(SetParam)
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex, MUSIC_TIME mtTime, void FAR *pParam)
      PURE;
  STDMETHOD(Clone)
  (THIS_ MUSIC_TIME mtStart, MUSIC_TIME mtEnd, struct IDirectMusicSegment FAR * FAR * ppSegment)
      PURE;
  STDMETHOD(SetStartPoint)(THIS_ MUSIC_TIME mtStart) PURE;
  STDMETHOD(GetStartPoint)(THIS_ MUSIC_TIME FAR * pmtStart) PURE;
  STDMETHOD(SetLoopPoints)(THIS_ MUSIC_TIME mtStart, MUSIC_TIME mtEnd) PURE;
  STDMETHOD(GetLoopPoints)(THIS_ MUSIC_TIME FAR * pmtStart, MUSIC_TIME FAR * pmtEnd) PURE;
  STDMETHOD(SetPChannelsUsed)(THIS_ DWORD dwNumPChannels, DWORD FAR * paPChannels) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicSegment8
DECLARE_INTERFACE_(IDirectMusicSegment8, IDirectMusicSegment) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetLength)(THIS_ MUSIC_TIME FAR * pmtLength) PURE;
  STDMETHOD(SetLength)(THIS_ MUSIC_TIME mtLength) PURE;
  STDMETHOD(GetRepeats)(THIS_ DWORD FAR * pdwRepeats) PURE;
  STDMETHOD(SetRepeats)(THIS_ DWORD dwRepeats) PURE;
  STDMETHOD(GetDefaultResolution)(THIS_ DWORD FAR * pdwResolution) PURE;
  STDMETHOD(SetDefaultResolution)(THIS_ DWORD dwResolution) PURE;
  STDMETHOD(GetTrack)
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex,
   struct IDirectMusicTrack FAR * FAR * ppTrack) PURE;
  STDMETHOD(GetTrackGroup)
  (THIS_ struct IDirectMusicTrack FAR * pTrack, DWORD FAR * pdwGroupBits) PURE;
  STDMETHOD(InsertTrack)(THIS_ struct IDirectMusicTrack FAR * pTrack, DWORD dwGroupBits) PURE;
  STDMETHOD(RemoveTrack)(THIS_ struct IDirectMusicTrack FAR * pTrack) PURE;
  STDMETHOD(InitPlay)
  (THIS_ struct IDirectMusicSegmentState FAR * FAR * ppSegState,
   struct IDirectMusicPerformance FAR * pPerformance, DWORD dwFlags) PURE;
  STDMETHOD(GetGraph)(THIS_ struct IDirectMusicGraph FAR * FAR * ppGraph) PURE;
  STDMETHOD(SetGraph)(THIS_ struct IDirectMusicGraph FAR * pGraph) PURE;
  STDMETHOD(AddNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;
  STDMETHOD(RemoveNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;
  STDMETHOD(GetParam)
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex, MUSIC_TIME mtTime,
   MUSIC_TIME FAR * pmtNext, void FAR *pParam) PURE;
  STDMETHOD(SetParam)
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex, MUSIC_TIME mtTime, void FAR *pParam)
      PURE;
  STDMETHOD(Clone)
  (THIS_ MUSIC_TIME mtStart, MUSIC_TIME mtEnd, struct IDirectMusicSegment FAR * FAR * ppSegment)
      PURE;
  STDMETHOD(SetStartPoint)(THIS_ MUSIC_TIME mtStart) PURE;
  STDMETHOD(GetStartPoint)(THIS_ MUSIC_TIME FAR * pmtStart) PURE;
  STDMETHOD(SetLoopPoints)(THIS_ MUSIC_TIME mtStart, MUSIC_TIME mtEnd) PURE;
  STDMETHOD(GetLoopPoints)(THIS_ MUSIC_TIME FAR * pmtStart, MUSIC_TIME FAR * pmtEnd) PURE;
  STDMETHOD(SetPChannelsUsed)(THIS_ DWORD dwNumPChannels, DWORD FAR * paPChannels) PURE;
  STDMETHOD(SetTrackConfig)
  (THIS_ REFGUID rguidTrackClassID, DWORD dwGroupBits, DWORD dwIndex, DWORD dwFlagsOn,
   DWORD dwFlagsOff) PURE;
  STDMETHOD(GetAudioPathConfig)(THIS_ IUnknown FAR * FAR * ppAudioPathConfig) PURE;
  STDMETHOD(Compose)
  (THIS_ MUSIC_TIME mtTime, struct IDirectMusicSegment FAR * pFromSegment,
   struct IDirectMusicSegment FAR * pToSegment,
   struct IDirectMusicSegment FAR * FAR * ppComposedSegment) PURE;
  STDMETHOD(Download)(THIS_ IUnknown FAR * pAudioPath) PURE;
  STDMETHOD(Unload)(THIS_ IUnknown FAR * pAudioPath) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicSegmentState
DECLARE_INTERFACE_(IDirectMusicSegmentState, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetRepeats)(THIS_ DWORD FAR * pdwRepeats) PURE;
  STDMETHOD(GetSegment)(THIS_ IDirectMusicSegment FAR * FAR * ppSegment) PURE;
  STDMETHOD(GetStartTime)(THIS_ MUSIC_TIME FAR * pmtStart) PURE;
  STDMETHOD(GetSeek)(THIS_ MUSIC_TIME FAR * pmtSeek) PURE;
  STDMETHOD(GetStartPoint)(THIS_ MUSIC_TIME FAR * pmtStart) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicSegmentState8
DECLARE_INTERFACE_(IDirectMusicSegmentState8, IDirectMusicSegmentState) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetRepeats)(THIS_ DWORD FAR * pdwRepeats) PURE;
  STDMETHOD(GetSegment)(THIS_ IDirectMusicSegment FAR * FAR * ppSegment) PURE;
  STDMETHOD(GetStartTime)(THIS_ MUSIC_TIME FAR * pmtStart) PURE;
  STDMETHOD(GetSeek)(THIS_ MUSIC_TIME FAR * pmtSeek) PURE;
  STDMETHOD(GetStartPoint)(THIS_ MUSIC_TIME FAR * pmtStart) PURE;
  STDMETHOD(SetTrackConfig)
  (THIS_ REFGUID rguidTrackClassID, DWORD dwGroupBits, DWORD dwIndex, DWORD dwFlagsOn,
   DWORD dwFlagsOff) PURE;
  STDMETHOD(GetObjectInPath)
  (THIS_ DWORD dwPChannel, DWORD dwStage, DWORD dwBuffer, REFGUID guidObject, DWORD dwIndex,
   REFGUID iidInterface, void FAR *FAR *ppObject) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicTrack
DECLARE_INTERFACE_(IDirectMusicTrack, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Init)(THIS_ IDirectMusicSegment FAR * pSegment) PURE;
  STDMETHOD(InitPlay)
  (THIS_ IDirectMusicSegmentState FAR * pSegmentState,
   struct IDirectMusicPerformance FAR * pPerformance, void FAR *FAR *ppStateData,
   DWORD dwVirtualTrackID, DWORD dwFlags) PURE;
  STDMETHOD(EndPlay)(THIS_ void FAR *pStateData) PURE;
  STDMETHOD(Play)
  (THIS_ void FAR *pStateData, MUSIC_TIME mtStart, MUSIC_TIME mtEnd, MUSIC_TIME mtOffset,
   DWORD dwFlags, struct IDirectMusicPerformance FAR *pPerf, IDirectMusicSegmentState FAR *pSegSt,
   DWORD dwVirtualID) PURE;
  STDMETHOD(GetParam)
  (THIS_ REFGUID rguidType, MUSIC_TIME mtTime, MUSIC_TIME FAR * pmtNext, void FAR *pParam) PURE;
  STDMETHOD(SetParam)(THIS_ REFGUID rguidType, MUSIC_TIME mtTime, void FAR *pParam) PURE;
  STDMETHOD(IsParamSupported)(THIS_ REFGUID rguidType) PURE;
  STDMETHOD(AddNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;
  STDMETHOD(RemoveNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;
  STDMETHOD(Clone)
  (THIS_ MUSIC_TIME mtStart, MUSIC_TIME mtEnd, struct IDirectMusicTrack FAR * FAR * ppTrack) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicTool
DECLARE_INTERFACE_(IDirectMusicTool, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Init)(THIS_ struct IDirectMusicGraph FAR * pGraph) PURE;
  STDMETHOD(GetMsgDeliveryType)(THIS_ DWORD FAR * pdwDeliveryType) PURE;
  STDMETHOD(GetMediaTypeArraySize)(THIS_ DWORD FAR * pdwNumElements) PURE;
  STDMETHOD(GetMediaTypes)(THIS_ DWORD FAR * FAR * padwMediaTypes, DWORD dwNumElements) PURE;
  STDMETHOD(ProcessPMsg)
  (THIS_ struct IDirectMusicPerformance FAR * pPerf, DMUS_PMSG FAR * pPMSG) PURE;
  STDMETHOD(Flush)
  (THIS_ struct IDirectMusicPerformance FAR * pPerf, DMUS_PMSG FAR * pPMSG, REFERENCE_TIME rtTime)
      PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicGraph
DECLARE_INTERFACE_(IDirectMusicGraph, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(StampPMsg)(THIS_ DMUS_PMSG FAR * pPMSG) PURE;
  STDMETHOD(InsertTool)
  (THIS_ IDirectMusicTool FAR * pTool, DWORD FAR * pdwPChannels, DWORD cPChannels, LONG lIndex)
      PURE;
  STDMETHOD(GetTool)(THIS_ DWORD dwIndex, IDirectMusicTool FAR * FAR * ppTool) PURE;
  STDMETHOD(RemoveTool)(THIS_ IDirectMusicTool FAR * pTool) PURE;
};
#undef INTERFACE

#define INTERFACE IDirectMusicAudioPath
DECLARE_INTERFACE_(IDirectMusicAudioPath, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetObjectInPath)
  (THIS_ DWORD dwPChannel, DWORD dwStage, DWORD dwBuffer, REFGUID guidObject, WORD dwIndex,
   REFGUID iidInterface, void FAR *FAR *ppObject) PURE;
  STDMETHOD(Activate)(THIS_ BOOL fActivate) PURE;
  STDMETHOD(SetVolume)(THIS_ long lVolume, DWORD dwDuration) PURE;
  STDMETHOD(ConvertPChannel)(THIS_ DWORD dwPChannelIn, DWORD FAR * pdwPChannelOut) PURE;
};
#undef INTERFACE

/* The methods of IDirectMusicPerformance, in the order of its table. */
#define SGFX_DMPERF_METHODS                                                                        \
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;                          \
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;                                                            \
  STDMETHOD_(ULONG, Release)(THIS) PURE;                                                           \
  STDMETHOD(Init)                                                                                  \
  (THIS_ IDirectMusic FAR * FAR * ppDirectMusic, LPDIRECTSOUND pDSound, HWND hWnd) PURE;           \
  STDMETHOD(PlaySegment)                                                                           \
  (THIS_ IDirectMusicSegment FAR * pSegment, DWORD dwFlags, LONGLONG i64StartTime,                 \
   IDirectMusicSegmentState FAR * FAR * ppSegmentState) PURE;                                      \
  STDMETHOD(Stop)                                                                                  \
  (THIS_ IDirectMusicSegment FAR * pSegment, IDirectMusicSegmentState FAR * pSegmentState,         \
   MUSIC_TIME mtTime, DWORD dwFlags) PURE;                                                         \
  STDMETHOD(GetSegmentState)                                                                       \
  (THIS_ IDirectMusicSegmentState FAR * FAR * ppSegmentState, MUSIC_TIME mtTime) PURE;             \
  STDMETHOD(SetPrepareTime)(THIS_ DWORD dwMilliSeconds) PURE;                                      \
  STDMETHOD(GetPrepareTime)(THIS_ DWORD FAR * pdwMilliSeconds) PURE;                               \
  STDMETHOD(SetBumperLength)(THIS_ DWORD dwMilliSeconds) PURE;                                     \
  STDMETHOD(GetBumperLength)(THIS_ DWORD FAR * pdwMilliSeconds) PURE;                              \
  STDMETHOD(SendPMsg)(THIS_ DMUS_PMSG FAR * pPMSG) PURE;                                           \
  STDMETHOD(MusicToReferenceTime)(THIS_ MUSIC_TIME mtTime, REFERENCE_TIME FAR * prtTime) PURE;     \
  STDMETHOD(ReferenceToMusicTime)(THIS_ REFERENCE_TIME rtTime, MUSIC_TIME FAR * pmtTime) PURE;     \
  STDMETHOD(IsPlaying)                                                                             \
  (THIS_ IDirectMusicSegment FAR * pSegment, IDirectMusicSegmentState FAR * pSegState) PURE;       \
  STDMETHOD(GetTime)(THIS_ REFERENCE_TIME FAR * prtNow, MUSIC_TIME FAR * pmtNow) PURE;             \
  STDMETHOD(AllocPMsg)(THIS_ ULONG cb, DMUS_PMSG FAR * FAR * ppPMSG) PURE;                         \
  STDMETHOD(FreePMsg)(THIS_ DMUS_PMSG FAR * pPMSG) PURE;                                           \
  STDMETHOD(GetGraph)(THIS_ IDirectMusicGraph FAR * FAR * ppGraph) PURE;                           \
  STDMETHOD(SetGraph)(THIS_ IDirectMusicGraph FAR * pGraph) PURE;                                  \
  STDMETHOD(SetNotificationHandle)(THIS_ HANDLE hNotification, REFERENCE_TIME rtMinimum) PURE;     \
  STDMETHOD(GetNotificationPMsg)                                                                   \
  (THIS_ DMUS_NOTIFICATION_PMSG FAR * FAR * ppNotificationPMsg) PURE;                              \
  STDMETHOD(AddNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;                        \
  STDMETHOD(RemoveNotificationType)(THIS_ REFGUID rguidNotificationType) PURE;                     \
  STDMETHOD(AddPort)(THIS_ IDirectMusicPort FAR * pPort) PURE;                                     \
  STDMETHOD(RemovePort)(THIS_ IDirectMusicPort FAR * pPort) PURE;                                  \
  STDMETHOD(AssignPChannelBlock)                                                                   \
  (THIS_ DWORD dwBlockNum, IDirectMusicPort FAR * pPort, DWORD dwGroup) PURE;                      \
  STDMETHOD(AssignPChannel)                                                                        \
  (THIS_ DWORD dwPChannel, IDirectMusicPort FAR * pPort, DWORD dwGroup, DWORD dwMChannel) PURE;    \
  STDMETHOD(PChannelInfo)                                                                          \
  (THIS_ DWORD dwPChannel, IDirectMusicPort FAR * FAR * ppPort, DWORD FAR * pdwGroup,              \
   DWORD FAR * pdwMChannel) PURE;                                                                  \
  STDMETHOD(DownloadInstrument)                                                                    \
  (THIS_ IDirectMusicInstrument FAR * pInst, DWORD dwPChannel,                                     \
   IDirectMusicDownloadedInstrument FAR * FAR * ppDownInst, DMUS_NOTERANGE FAR * pNoteRanges,      \
   DWORD dwNumNoteRanges, IDirectMusicPort FAR * FAR * ppPort, DWORD FAR * pdwGroup,               \
   DWORD FAR * pdwMChannel) PURE;                                                                  \
  STDMETHOD(Invalidate)(THIS_ MUSIC_TIME mtTime, DWORD dwFlags) PURE;                              \
  STDMETHOD(GetParam)                                                                              \
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex, MUSIC_TIME mtTime,                   \
   MUSIC_TIME FAR * pmtNext, void FAR *pParam) PURE;                                               \
  STDMETHOD(SetParam)                                                                              \
  (THIS_ REFGUID rguidType, DWORD dwGroupBits, DWORD dwIndex, MUSIC_TIME mtTime, void FAR *pParam) \
      PURE;                                                                                        \
  STDMETHOD(GetGlobalParam)(THIS_ REFGUID rguidType, void FAR *pParam, DWORD dwSize) PURE;         \
  STDMETHOD(SetGlobalParam)(THIS_ REFGUID rguidType, void FAR *pParam, DWORD dwSize) PURE;         \
  STDMETHOD(GetLatencyTime)(THIS_ REFERENCE_TIME FAR * prtTime) PURE;                              \
  STDMETHOD(GetQueueTime)(THIS_ REFERENCE_TIME FAR * prtTime) PURE;                                \
  STDMETHOD(AdjustTime)(THIS_ REFERENCE_TIME rtAmount) PURE;                                       \
  STDMETHOD(CloseDown)(THIS) PURE;                                                                 \
  STDMETHOD(GetResolvedTime)                                                                       \
  (THIS_ REFERENCE_TIME rtTime, REFERENCE_TIME FAR * prtResolved, DWORD dwTimeResolveFlags) PURE;  \
  STDMETHOD(MIDIToMusic)                                                                           \
  (THIS_ BYTE bMIDIValue, DMUS_CHORD_KEY FAR * pChord, BYTE bPlayMode, BYTE bChordLevel,           \
   WORD FAR * pwMusicValue) PURE;                                                                  \
  STDMETHOD(MusicToMIDI)                                                                           \
  (THIS_ WORD wMusicValue, DMUS_CHORD_KEY FAR * pChord, BYTE bPlayMode, BYTE bChordLevel,          \
   BYTE FAR * pbMIDIValue) PURE;                                                                   \
  STDMETHOD(TimeToRhythm)                                                                          \
  (THIS_ MUSIC_TIME mtTime, DMUS_TIMESIGNATURE FAR * pTimeSig, WORD FAR * pwMeasure,               \
   BYTE FAR * pbBeat, BYTE FAR * pbGrid, short FAR *pnOffset) PURE;                                \
  STDMETHOD(RhythmToTime)                                                                          \
  (THIS_ WORD wMeasure, BYTE bBeat, BYTE bGrid, short nOffset, DMUS_TIMESIGNATURE FAR *pTimeSig,   \
   MUSIC_TIME FAR *pmtTime) PURE;

#define INTERFACE IDirectMusicPerformance
DECLARE_INTERFACE_(IDirectMusicPerformance, IUnknown){SGFX_DMPERF_METHODS};
#undef INTERFACE

#define INTERFACE IDirectMusicPerformance8
DECLARE_INTERFACE_(IDirectMusicPerformance8, IDirectMusicPerformance) {
  SGFX_DMPERF_METHODS
  STDMETHOD(InitAudio)
  (THIS_ IDirectMusic FAR * FAR * ppDirectMusic, IDirectSound FAR * FAR * ppDirectSound, HWND hWnd,
   DWORD dwDefaultPathType, DWORD dwPChannelCount, DWORD dwFlags, DMUS_AUDIOPARAMS FAR * pParams)
      PURE;
  STDMETHOD(PlaySegmentEx)
  (THIS_ IUnknown FAR * pSource, WCHAR FAR * pwzSegmentName, IUnknown FAR * pTransition,
   DWORD dwFlags, LONGLONG i64StartTime, IDirectMusicSegmentState FAR * FAR * ppSegmentState,
   IUnknown FAR * pFrom, IUnknown FAR * pAudioPath) PURE;
  STDMETHOD(StopEx)(THIS_ IUnknown FAR * pObjectToStop, LONGLONG i64StopTime, DWORD dwFlags) PURE;
  STDMETHOD(ClonePMsg)(THIS_ DMUS_PMSG FAR * pSourcePMSG, DMUS_PMSG FAR * FAR * ppCopyPMSG) PURE;
  STDMETHOD(CreateAudioPath)
  (THIS_ IUnknown FAR * pSourceConfig, BOOL fActivate, IDirectMusicAudioPath FAR * FAR * ppNewPath)
      PURE;
  STDMETHOD(CreateStandardAudioPath)
  (THIS_ DWORD dwType, DWORD dwPChannelCount, BOOL fActivate,
   IDirectMusicAudioPath FAR * FAR * ppNewPath) PURE;
  STDMETHOD(SetDefaultAudioPath)(THIS_ IDirectMusicAudioPath FAR * pAudioPath) PURE;
  STDMETHOD(GetDefaultAudioPath)(THIS_ IDirectMusicAudioPath FAR * FAR * ppAudioPath) PURE;
  STDMETHOD(GetParamEx)
  (THIS_ REFGUID rguidType, DWORD dwTrackID, DWORD dwGroupBits, DWORD dwIndex, MUSIC_TIME mtTime,
   MUSIC_TIME FAR * pmtNext, void FAR *pParam) PURE;
};
#undef INTERFACE

#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectMusicObject_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicObject_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicObject_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicObject_GetDescriptor(p, a) (p)->lpVtbl->GetDescriptor(p, a)
#define IDirectMusicObject_SetDescriptor(p, a) (p)->lpVtbl->SetDescriptor(p, a)
#define IDirectMusicObject_ParseDescriptor(p, a, b) (p)->lpVtbl->ParseDescriptor(p, a, b)

#define IDirectMusicLoader_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicLoader_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicLoader_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicLoader_GetObject(p, a, b, c) (p)->lpVtbl->GetObject(p, a, b, c)
#define IDirectMusicLoader_SetObject(p, a) (p)->lpVtbl->SetObject(p, a)
#define IDirectMusicLoader_SetSearchDirectory(p, a, b, c)                                          \
  (p)->lpVtbl->SetSearchDirectory(p, a, b, c)
#define IDirectMusicLoader_ScanDirectory(p, a, b, c) (p)->lpVtbl->ScanDirectory(p, a, b, c)
#define IDirectMusicLoader_CacheObject(p, a) (p)->lpVtbl->CacheObject(p, a)
#define IDirectMusicLoader_ReleaseObject(p, a) (p)->lpVtbl->ReleaseObject(p, a)
#define IDirectMusicLoader_ClearCache(p, a) (p)->lpVtbl->ClearCache(p, a)
#define IDirectMusicLoader_EnableCache(p, a, b) (p)->lpVtbl->EnableCache(p, a, b)
#define IDirectMusicLoader_EnumObject(p, a, b, c) (p)->lpVtbl->EnumObject(p, a, b, c)

#define IDirectMusicLoader8_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicLoader8_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicLoader8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicLoader8_GetObject(p, a, b, c) (p)->lpVtbl->GetObject(p, a, b, c)
#define IDirectMusicLoader8_SetObject(p, a) (p)->lpVtbl->SetObject(p, a)
#define IDirectMusicLoader8_SetSearchDirectory(p, a, b, c)                                         \
  (p)->lpVtbl->SetSearchDirectory(p, a, b, c)
#define IDirectMusicLoader8_ScanDirectory(p, a, b, c) (p)->lpVtbl->ScanDirectory(p, a, b, c)
#define IDirectMusicLoader8_CacheObject(p, a) (p)->lpVtbl->CacheObject(p, a)
#define IDirectMusicLoader8_ReleaseObject(p, a) (p)->lpVtbl->ReleaseObject(p, a)
#define IDirectMusicLoader8_ClearCache(p, a) (p)->lpVtbl->ClearCache(p, a)
#define IDirectMusicLoader8_EnableCache(p, a, b) (p)->lpVtbl->EnableCache(p, a, b)
#define IDirectMusicLoader8_EnumObject(p, a, b, c) (p)->lpVtbl->EnumObject(p, a, b, c)
#define IDirectMusicLoader8_CollectGarbage(p) (p)->lpVtbl->CollectGarbage(p)
#define IDirectMusicLoader8_ReleaseObjectByUnknown(p, a) (p)->lpVtbl->ReleaseObjectByUnknown(p, a)
#define IDirectMusicLoader8_LoadObjectFromFile(p, a, b, c, d)                                      \
  (p)->lpVtbl->LoadObjectFromFile(p, a, b, c, d)

#define IDirectMusicGetLoader_GetLoader(p, a) (p)->lpVtbl->GetLoader(p, a)

#define IDirectMusicSegment_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicSegment_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicSegment_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicSegment_GetLength(p, a) (p)->lpVtbl->GetLength(p, a)
#define IDirectMusicSegment_SetLength(p, a) (p)->lpVtbl->SetLength(p, a)
#define IDirectMusicSegment_GetRepeats(p, a) (p)->lpVtbl->GetRepeats(p, a)
#define IDirectMusicSegment_SetRepeats(p, a) (p)->lpVtbl->SetRepeats(p, a)
#define IDirectMusicSegment_GetDefaultResolution(p, a) (p)->lpVtbl->GetDefaultResolution(p, a)
#define IDirectMusicSegment_SetDefaultResolution(p, a) (p)->lpVtbl->SetDefaultResolution(p, a)
#define IDirectMusicSegment_GetTrack(p, a, b, c, d) (p)->lpVtbl->GetTrack(p, a, b, c, d)
#define IDirectMusicSegment_GetTrackGroup(p, a, b) (p)->lpVtbl->GetTrackGroup(p, a, b)
#define IDirectMusicSegment_InsertTrack(p, a, b) (p)->lpVtbl->InsertTrack(p, a, b)
#define IDirectMusicSegment_RemoveTrack(p, a) (p)->lpVtbl->RemoveTrack(p, a)
#define IDirectMusicSegment_InitPlay(p, a, b, c) (p)->lpVtbl->InitPlay(p, a, b, c)
#define IDirectMusicSegment_GetGraph(p, a) (p)->lpVtbl->GetGraph(p, a)
#define IDirectMusicSegment_SetGraph(p, a) (p)->lpVtbl->SetGraph(p, a)
#define IDirectMusicSegment_AddNotificationType(p, a) (p)->lpVtbl->AddNotificationType(p, a)
#define IDirectMusicSegment_RemoveNotificationType(p, a) (p)->lpVtbl->RemoveNotificationType(p, a)
#define IDirectMusicSegment_GetParam(p, a, b, c, d, e, f) (p)->lpVtbl->GetParam(p, a, b, c, d, e, f)
#define IDirectMusicSegment_SetParam(p, a, b, c, d, e) (p)->lpVtbl->SetParam(p, a, b, c, d, e)
#define IDirectMusicSegment_Clone(p, a, b, c) (p)->lpVtbl->Clone(p, a, b, c)
#define IDirectMusicSegment_SetStartPoint(p, a) (p)->lpVtbl->SetStartPoint(p, a)
#define IDirectMusicSegment_GetStartPoint(p, a) (p)->lpVtbl->GetStartPoint(p, a)
#define IDirectMusicSegment_SetLoopPoints(p, a, b) (p)->lpVtbl->SetLoopPoints(p, a, b)
#define IDirectMusicSegment_GetLoopPoints(p, a, b) (p)->lpVtbl->GetLoopPoints(p, a, b)
#define IDirectMusicSegment_SetPChannelsUsed(p, a, b) (p)->lpVtbl->SetPChannelsUsed(p, a, b)

#define IDirectMusicSegment8_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicSegment8_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicSegment8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicSegment8_GetLength(p, a) (p)->lpVtbl->GetLength(p, a)
#define IDirectMusicSegment8_SetLength(p, a) (p)->lpVtbl->SetLength(p, a)
#define IDirectMusicSegment8_GetRepeats(p, a) (p)->lpVtbl->GetRepeats(p, a)
#define IDirectMusicSegment8_SetRepeats(p, a) (p)->lpVtbl->SetRepeats(p, a)
#define IDirectMusicSegment8_GetParam(p, a, b, c, d, e, f)                                         \
  (p)->lpVtbl->GetParam(p, a, b, c, d, e, f)
#define IDirectMusicSegment8_SetParam(p, a, b, c, d, e) (p)->lpVtbl->SetParam(p, a, b, c, d, e)
#define IDirectMusicSegment8_SetStartPoint(p, a) (p)->lpVtbl->SetStartPoint(p, a)
#define IDirectMusicSegment8_GetStartPoint(p, a) (p)->lpVtbl->GetStartPoint(p, a)
#define IDirectMusicSegment8_SetLoopPoints(p, a, b) (p)->lpVtbl->SetLoopPoints(p, a, b)
#define IDirectMusicSegment8_GetLoopPoints(p, a, b) (p)->lpVtbl->GetLoopPoints(p, a, b)
#define IDirectMusicSegment8_Download(p, a) (p)->lpVtbl->Download(p, a)
#define IDirectMusicSegment8_Unload(p, a) (p)->lpVtbl->Unload(p, a)

#define IDirectMusicSegmentState_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicSegmentState_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicSegmentState_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicSegmentState_GetRepeats(p, a) (p)->lpVtbl->GetRepeats(p, a)
#define IDirectMusicSegmentState_GetSegment(p, a) (p)->lpVtbl->GetSegment(p, a)
#define IDirectMusicSegmentState_GetStartTime(p, a) (p)->lpVtbl->GetStartTime(p, a)
#define IDirectMusicSegmentState_GetSeek(p, a) (p)->lpVtbl->GetSeek(p, a)
#define IDirectMusicSegmentState_GetStartPoint(p, a) (p)->lpVtbl->GetStartPoint(p, a)

#define IDirectMusicAudioPath_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicAudioPath_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicAudioPath_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicAudioPath_GetObjectInPath(p, a, b, c, d, e, f, g)                              \
  (p)->lpVtbl->GetObjectInPath(p, a, b, c, d, e, f, g)
#define IDirectMusicAudioPath_Activate(p, a) (p)->lpVtbl->Activate(p, a)
#define IDirectMusicAudioPath_SetVolume(p, a, b) (p)->lpVtbl->SetVolume(p, a, b)
#define IDirectMusicAudioPath_ConvertPChannel(p, a, b) (p)->lpVtbl->ConvertPChannel(p, a, b)

#define IDirectMusicPerformance_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicPerformance_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicPerformance_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicPerformance_Init(p, a, b, c) (p)->lpVtbl->Init(p, a, b, c)
#define IDirectMusicPerformance_PlaySegment(p, a, b, c, d) (p)->lpVtbl->PlaySegment(p, a, b, c, d)
#define IDirectMusicPerformance_Stop(p, a, b, c, d) (p)->lpVtbl->Stop(p, a, b, c, d)
#define IDirectMusicPerformance_GetSegmentState(p, a, b) (p)->lpVtbl->GetSegmentState(p, a, b)
#define IDirectMusicPerformance_SetPrepareTime(p, a) (p)->lpVtbl->SetPrepareTime(p, a)
#define IDirectMusicPerformance_GetPrepareTime(p, a) (p)->lpVtbl->GetPrepareTime(p, a)
#define IDirectMusicPerformance_SetBumperLength(p, a) (p)->lpVtbl->SetBumperLength(p, a)
#define IDirectMusicPerformance_GetBumperLength(p, a) (p)->lpVtbl->GetBumperLength(p, a)
#define IDirectMusicPerformance_SendPMsg(p, a) (p)->lpVtbl->SendPMsg(p, a)
#define IDirectMusicPerformance_MusicToReferenceTime(p, a, b)                                      \
  (p)->lpVtbl->MusicToReferenceTime(p, a, b)
#define IDirectMusicPerformance_ReferenceToMusicTime(p, a, b)                                      \
  (p)->lpVtbl->ReferenceToMusicTime(p, a, b)
#define IDirectMusicPerformance_IsPlaying(p, a, b) (p)->lpVtbl->IsPlaying(p, a, b)
#define IDirectMusicPerformance_GetTime(p, a, b) (p)->lpVtbl->GetTime(p, a, b)
#define IDirectMusicPerformance_AllocPMsg(p, a, b) (p)->lpVtbl->AllocPMsg(p, a, b)
#define IDirectMusicPerformance_FreePMsg(p, a) (p)->lpVtbl->FreePMsg(p, a)
#define IDirectMusicPerformance_GetGraph(p, a) (p)->lpVtbl->GetGraph(p, a)
#define IDirectMusicPerformance_SetGraph(p, a) (p)->lpVtbl->SetGraph(p, a)
#define IDirectMusicPerformance_SetNotificationHandle(p, a, b)                                     \
  (p)->lpVtbl->SetNotificationHandle(p, a, b)
#define IDirectMusicPerformance_GetNotificationPMsg(p, a) (p)->lpVtbl->GetNotificationPMsg(p, a)
#define IDirectMusicPerformance_AddNotificationType(p, a) (p)->lpVtbl->AddNotificationType(p, a)
#define IDirectMusicPerformance_RemoveNotificationType(p, a)                                       \
  (p)->lpVtbl->RemoveNotificationType(p, a)
#define IDirectMusicPerformance_AddPort(p, a) (p)->lpVtbl->AddPort(p, a)
#define IDirectMusicPerformance_RemovePort(p, a) (p)->lpVtbl->RemovePort(p, a)
#define IDirectMusicPerformance_AssignPChannelBlock(p, a, b, c)                                    \
  (p)->lpVtbl->AssignPChannelBlock(p, a, b, c)
#define IDirectMusicPerformance_AssignPChannel(p, a, b, c, d)                                      \
  (p)->lpVtbl->AssignPChannel(p, a, b, c, d)
#define IDirectMusicPerformance_PChannelInfo(p, a, b, c, d) (p)->lpVtbl->PChannelInfo(p, a, b, c, d)
#define IDirectMusicPerformance_DownloadInstrument(p, a, b, c, d, e, f, g, h)                      \
  (p)->lpVtbl->DownloadInstrument(p, a, b, c, d, e, f, g, h)
#define IDirectMusicPerformance_Invalidate(p, a, b) (p)->lpVtbl->Invalidate(p, a, b)
#define IDirectMusicPerformance_GetParam(p, a, b, c, d, e, f)                                      \
  (p)->lpVtbl->GetParam(p, a, b, c, d, e, f)
#define IDirectMusicPerformance_SetParam(p, a, b, c, d, e) (p)->lpVtbl->SetParam(p, a, b, c, d, e)
#define IDirectMusicPerformance_GetGlobalParam(p, a, b, c) (p)->lpVtbl->GetGlobalParam(p, a, b, c)
#define IDirectMusicPerformance_SetGlobalParam(p, a, b, c) (p)->lpVtbl->SetGlobalParam(p, a, b, c)
#define IDirectMusicPerformance_GetLatencyTime(p, a) (p)->lpVtbl->GetLatencyTime(p, a)
#define IDirectMusicPerformance_GetQueueTime(p, a) (p)->lpVtbl->GetQueueTime(p, a)
#define IDirectMusicPerformance_AdjustTime(p, a) (p)->lpVtbl->AdjustTime(p, a)
#define IDirectMusicPerformance_CloseDown(p) (p)->lpVtbl->CloseDown(p)
#define IDirectMusicPerformance_GetResolvedTime(p, a, b, c) (p)->lpVtbl->GetResolvedTime(p, a, b, c)
#define IDirectMusicPerformance_MIDIToMusic(p, a, b, c, d, e)                                      \
  (p)->lpVtbl->MIDIToMusic(p, a, b, c, d, e)
#define IDirectMusicPerformance_MusicToMIDI(p, a, b, c, d, e)                                      \
  (p)->lpVtbl->MusicToMIDI(p, a, b, c, d, e)
#define IDirectMusicPerformance_TimeToRhythm(p, a, b, c, d, e, f)                                  \
  (p)->lpVtbl->TimeToRhythm(p, a, b, c, d, e, f)
#define IDirectMusicPerformance_RhythmToTime(p, a, b, c, d, e, f)                                  \
  (p)->lpVtbl->RhythmToTime(p, a, b, c, d, e, f)

#define IDirectMusicPerformance8_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectMusicPerformance8_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectMusicPerformance8_Release(p) (p)->lpVtbl->Release(p)
#define IDirectMusicPerformance8_Init(p, a, b, c) (p)->lpVtbl->Init(p, a, b, c)
#define IDirectMusicPerformance8_PlaySegment(p, a, b, c, d) (p)->lpVtbl->PlaySegment(p, a, b, c, d)
#define IDirectMusicPerformance8_Stop(p, a, b, c, d) (p)->lpVtbl->Stop(p, a, b, c, d)
#define IDirectMusicPerformance8_GetSegmentState(p, a, b) (p)->lpVtbl->GetSegmentState(p, a, b)
#define IDirectMusicPerformance8_SetPrepareTime(p, a) (p)->lpVtbl->SetPrepareTime(p, a)
#define IDirectMusicPerformance8_GetPrepareTime(p, a) (p)->lpVtbl->GetPrepareTime(p, a)
#define IDirectMusicPerformance8_SetBumperLength(p, a) (p)->lpVtbl->SetBumperLength(p, a)
#define IDirectMusicPerformance8_GetBumperLength(p, a) (p)->lpVtbl->GetBumperLength(p, a)
#define IDirectMusicPerformance8_SendPMsg(p, a) (p)->lpVtbl->SendPMsg(p, a)
#define IDirectMusicPerformance8_MusicToReferenceTime(p, a, b)                                     \
  (p)->lpVtbl->MusicToReferenceTime(p, a, b)
#define IDirectMusicPerformance8_ReferenceToMusicTime(p, a, b)                                     \
  (p)->lpVtbl->ReferenceToMusicTime(p, a, b)
#define IDirectMusicPerformance8_IsPlaying(p, a, b) (p)->lpVtbl->IsPlaying(p, a, b)
#define IDirectMusicPerformance8_GetTime(p, a, b) (p)->lpVtbl->GetTime(p, a, b)
#define IDirectMusicPerformance8_AllocPMsg(p, a, b) (p)->lpVtbl->AllocPMsg(p, a, b)
#define IDirectMusicPerformance8_FreePMsg(p, a) (p)->lpVtbl->FreePMsg(p, a)
#define IDirectMusicPerformance8_GetGraph(p, a) (p)->lpVtbl->GetGraph(p, a)
#define IDirectMusicPerformance8_SetGraph(p, a) (p)->lpVtbl->SetGraph(p, a)
#define IDirectMusicPerformance8_SetNotificationHandle(p, a, b)                                    \
  (p)->lpVtbl->SetNotificationHandle(p, a, b)
#define IDirectMusicPerformance8_GetNotificationPMsg(p, a) (p)->lpVtbl->GetNotificationPMsg(p, a)
#define IDirectMusicPerformance8_AddNotificationType(p, a) (p)->lpVtbl->AddNotificationType(p, a)
#define IDirectMusicPerformance8_RemoveNotificationType(p, a)                                      \
  (p)->lpVtbl->RemoveNotificationType(p, a)
#define IDirectMusicPerformance8_AddPort(p, a) (p)->lpVtbl->AddPort(p, a)
#define IDirectMusicPerformance8_RemovePort(p, a) (p)->lpVtbl->RemovePort(p, a)
#define IDirectMusicPerformance8_AssignPChannelBlock(p, a, b, c)                                   \
  (p)->lpVtbl->AssignPChannelBlock(p, a, b, c)
#define IDirectMusicPerformance8_AssignPChannel(p, a, b, c, d)                                     \
  (p)->lpVtbl->AssignPChannel(p, a, b, c, d)
#define IDirectMusicPerformance8_PChannelInfo(p, a, b, c, d)                                       \
  (p)->lpVtbl->PChannelInfo(p, a, b, c, d)
#define IDirectMusicPerformance8_DownloadInstrument(p, a, b, c, d, e, f, g, h)                     \
  (p)->lpVtbl->DownloadInstrument(p, a, b, c, d, e, f, g, h)
#define IDirectMusicPerformance8_Invalidate(p, a, b) (p)->lpVtbl->Invalidate(p, a, b)
#define IDirectMusicPerformance8_GetParam(p, a, b, c, d, e, f)                                     \
  (p)->lpVtbl->GetParam(p, a, b, c, d, e, f)
#define IDirectMusicPerformance8_SetParam(p, a, b, c, d, e) (p)->lpVtbl->SetParam(p, a, b, c, d, e)
#define IDirectMusicPerformance8_GetGlobalParam(p, a, b, c) (p)->lpVtbl->GetGlobalParam(p, a, b, c)
#define IDirectMusicPerformance8_SetGlobalParam(p, a, b, c) (p)->lpVtbl->SetGlobalParam(p, a, b, c)
#define IDirectMusicPerformance8_GetLatencyTime(p, a) (p)->lpVtbl->GetLatencyTime(p, a)
#define IDirectMusicPerformance8_GetQueueTime(p, a) (p)->lpVtbl->GetQueueTime(p, a)
#define IDirectMusicPerformance8_AdjustTime(p, a) (p)->lpVtbl->AdjustTime(p, a)
#define IDirectMusicPerformance8_CloseDown(p) (p)->lpVtbl->CloseDown(p)
#define IDirectMusicPerformance8_GetResolvedTime(p, a, b, c)                                       \
  (p)->lpVtbl->GetResolvedTime(p, a, b, c)
#define IDirectMusicPerformance8_MIDIToMusic(p, a, b, c, d, e)                                     \
  (p)->lpVtbl->MIDIToMusic(p, a, b, c, d, e)
#define IDirectMusicPerformance8_MusicToMIDI(p, a, b, c, d, e)                                     \
  (p)->lpVtbl->MusicToMIDI(p, a, b, c, d, e)
#define IDirectMusicPerformance8_TimeToRhythm(p, a, b, c, d, e, f)                                 \
  (p)->lpVtbl->TimeToRhythm(p, a, b, c, d, e, f)
#define IDirectMusicPerformance8_RhythmToTime(p, a, b, c, d, e, f)                                 \
  (p)->lpVtbl->RhythmToTime(p, a, b, c, d, e, f)
#define IDirectMusicPerformance8_InitAudio(p, a, b, c, d, e, f, g)                                 \
  (p)->lpVtbl->InitAudio(p, a, b, c, d, e, f, g)
#define IDirectMusicPerformance8_PlaySegmentEx(p, a, b, c, d, e, f, g, h)                          \
  (p)->lpVtbl->PlaySegmentEx(p, a, b, c, d, e, f, g, h)
#define IDirectMusicPerformance8_StopEx(p, a, b, c) (p)->lpVtbl->StopEx(p, a, b, c)
#define IDirectMusicPerformance8_ClonePMsg(p, a, b) (p)->lpVtbl->ClonePMsg(p, a, b)
#define IDirectMusicPerformance8_CreateAudioPath(p, a, b, c)                                       \
  (p)->lpVtbl->CreateAudioPath(p, a, b, c)
#define IDirectMusicPerformance8_CreateStandardAudioPath(p, a, b, c, d)                            \
  (p)->lpVtbl->CreateStandardAudioPath(p, a, b, c, d)
#define IDirectMusicPerformance8_SetDefaultAudioPath(p, a) (p)->lpVtbl->SetDefaultAudioPath(p, a)
#define IDirectMusicPerformance8_GetDefaultAudioPath(p, a) (p)->lpVtbl->GetDefaultAudioPath(p, a)
#define IDirectMusicPerformance8_GetParamEx(p, a, b, c, d, e, f, g)                                \
  (p)->lpVtbl->GetParamEx(p, a, b, c, d, e, f, g)
#endif

#ifdef __cplusplus
}
#endif

#endif /* _DMUSICI_ */
