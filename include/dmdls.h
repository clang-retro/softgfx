/* dmdls.h - the download structures of DirectMusic, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published DirectMusic API reference. A
 * program or a collection sends instruments and waves to a port with
 * IDirectMusicPortDownload in these structures.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _DMDLS_
#define _DMDLS_

#include "dls1.h"
#include "dsound.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The units of DLS: pitch cents, gain cents, time cents and tenths of a
 * percent, each in 1/65536 steps. */
typedef LONG PCENT;
typedef LONG GCENT;
typedef LONG TCENT;
typedef LONG PERCENT;

#ifndef SGFX_REFERENCE_TIME_DEFINED
#define SGFX_REFERENCE_TIME_DEFINED
/* A time in units of 100 nanoseconds. */
typedef long long REFERENCE_TIME;
#endif
typedef REFERENCE_TIME FAR *LPREFERENCE_TIME;

#ifndef MAKE_FOURCC
#define MAKE_FOURCC(ch0, ch1, ch2, ch3) mmioFOURCC(ch0, ch1, ch2, ch3)
#endif

/* The kinds of downloads. */
#define DMUS_DOWNLOADINFO_INSTRUMENT 1
#define DMUS_DOWNLOADINFO_WAVE 2
#define DMUS_DOWNLOADINFO_INSTRUMENT2 3
#define DMUS_DOWNLOADINFO_WAVEARTICULATION 4
#define DMUS_DOWNLOADINFO_STREAMINGWAVE 5
#define DMUS_DOWNLOADINFO_ONESHOTWAVE 6

#define DMUS_DEFAULT_SIZE_OFFSETTABLE 1
#define DMUS_MIN_DATA_SIZE 4

#define DMUS_INSTRUMENT_GM_INSTRUMENT (1 << 0)

/* The first structure of each download. The offset table follows it. */
typedef struct _DMUS_DOWNLOADINFO {
  DWORD dwDLType;
  DWORD dwDLId;
  DWORD dwNumOffsetTableEntries;
  DWORD cbSize;
} DMUS_DOWNLOADINFO, FAR *LPDMUS_DOWNLOADINFO;

/* The offsets of the parts of a download, from the start of the
 * download. An index of this table refers to a part. */
typedef struct _DMUS_OFFSETTABLE {
  ULONG ulOffsetTable[DMUS_DEFAULT_SIZE_OFFSETTABLE];
} DMUS_OFFSETTABLE, FAR *LPDMUS_OFFSETTABLE;

/* An instrument. ulPatch is (MSB << 16) | (LSB << 8) | program, with
 * F_INSTRUMENT_DRUMS for a drum kit. An index of 0 refers to no part. */
typedef struct _DMUS_INSTRUMENT {
  ULONG ulPatch;
  ULONG ulFirstRegionIdx;
  ULONG ulGlobalArtIdx;
  ULONG ulFirstExtCkIdx;
  ULONG ulCopyrightIdx;
  ULONG ulFlags;
} DMUS_INSTRUMENT, FAR *LPDMUS_INSTRUMENT;

/* A region. WaveLink.ulTableIndex is the download ID of the wave. */
typedef struct _DMUS_REGION {
  RGNRANGE RangeKey;
  RGNRANGE RangeVelocity;
  USHORT fusOptions;
  USHORT usKeyGroup;
  ULONG ulRegionArtIdx;
  ULONG ulNextRegionIdx;
  ULONG ulFirstExtCkIdx;
  WAVELINK WaveLink;
  WSMPL WSMP;
  WLOOP WLOOP[1];
} DMUS_REGION, FAR *LPDMUS_REGION;

typedef struct _DMUS_LFOPARAMS {
  PCENT pcFrequency;
  TCENT tcDelay;
  GCENT gcVolumeScale;
  PCENT pcPitchScale;
  GCENT gcMWToVolume;
  PCENT pcMWToPitch;
} DMUS_LFOPARAMS, FAR *LPDMUS_LFOPARAMS;

typedef struct _DMUS_VEGPARAMS {
  TCENT tcAttack;
  TCENT tcDecay;
  PERCENT ptSustain;
  TCENT tcRelease;
  TCENT tcVel2Attack;
  TCENT tcKey2Decay;
} DMUS_VEGPARAMS, FAR *LPDMUS_VEGPARAMS;

typedef struct _DMUS_PEGPARAMS {
  TCENT tcAttack;
  TCENT tcDecay;
  PERCENT ptSustain;
  TCENT tcRelease;
  TCENT tcVel2Attack;
  TCENT tcKey2Decay;
  PCENT pcRange;
} DMUS_PEGPARAMS, FAR *LPDMUS_PEGPARAMS;

typedef struct _DMUS_MSCPARAMS {
  PERCENT ptDefaultPan;
} DMUS_MSCPARAMS, FAR *LPDMUS_MSCPARAMS;

/* The articulation of DLS level 1. */
typedef struct _DMUS_ARTICPARAMS {
  DMUS_LFOPARAMS LFO;
  DMUS_VEGPARAMS VolEG;
  DMUS_PEGPARAMS PitchEG;
  DMUS_MSCPARAMS Misc;
} DMUS_ARTICPARAMS, FAR *LPDMUS_ARTICPARAMS;

/* A DLS level 1 articulation: ulArt1Idx refers to DMUS_ARTICPARAMS. */
typedef struct _DMUS_ARTICULATION {
  ULONG ulArt1Idx;
  ULONG ulFirstExtCkIdx;
} DMUS_ARTICULATION, FAR *LPDMUS_ARTICULATION;

/* A DLS level 2 articulation: ulArtIdx refers to a CONNECTIONLIST and
 * its connections. */
typedef struct _DMUS_ARTICULATION2 {
  ULONG ulArtIdx;
  ULONG ulFirstExtCkIdx;
  ULONG ulNextArtIdx;
} DMUS_ARTICULATION2, FAR *LPDMUS_ARTICULATION2;

typedef struct _DMUS_EXTENSIONCHUNK {
  ULONG cbSize;
  ULONG ulNextExtCkIdx;
  FOURCC ExtCkID;
  BYTE byExtCk[DMUS_MIN_DATA_SIZE];
} DMUS_EXTENSIONCHUNK, FAR *LPDMUS_EXTENSIONCHUNK;

typedef struct _DMUS_COPYRIGHT {
  ULONG cbSize;
  BYTE byCopyright[DMUS_MIN_DATA_SIZE];
} DMUS_COPYRIGHT, FAR *LPDMUS_COPYRIGHT;

/* A wave. ulWaveDataIdx refers to DMUS_WAVEDATA. */
typedef struct _DMUS_WAVE {
  ULONG ulFirstExtCkIdx;
  ULONG ulCopyrightIdx;
  ULONG ulWaveDataIdx;
  WAVEFORMATEX WaveformatEx;
} DMUS_WAVE, FAR *LPDMUS_WAVE;

typedef struct _DMUS_WAVEDATA {
  ULONG cbSize;
  BYTE byData[DMUS_MIN_DATA_SIZE];
} DMUS_WAVEDATA, FAR *LPDMUS_WAVEDATA;

typedef struct _DMUS_WAVEDL {
  ULONG cbWaveData;
} DMUS_WAVEDL, FAR *LPDMUS_WAVEDL;

typedef struct _DMUS_WAVEARTDL {
  ULONG ulDownloadIdIdx;
  ULONG ulBus;
  ULONG ulBuffers;
  ULONG ulSampleRate;
  USHORT usOptions;
} DMUS_WAVEARTDL, FAR *LPDMUS_WAVEARTDL;

typedef struct _DMUS_NOTERANGE {
  DWORD dwLowNote;
  DWORD dwHighNote;
} DMUS_NOTERANGE, FAR *LPDMUS_NOTERANGE;

#ifdef __cplusplus
}
#endif

#endif /* _DMDLS_ */
