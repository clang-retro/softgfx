/* dls1.h - the structures and constants of DLS level 1, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Downloadable Sounds level 1
 * specification.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _INC_DLS1
#define _INC_DLS1

#include "sgfx_win.h"

#ifdef SGFX_WINDOWS
#ifndef _WIN32
#include <compobj.h>
#endif
#include <mmsystem.h>
#endif
/* On Windows 3.x, compobj.h gives ULONG and USHORT. */
#if !defined(SGFX_WINDOWS) && !defined(SGFX_FOURCC_DEFINED)
#define SGFX_FOURCC_DEFINED
typedef DWORD FOURCC;
#endif
#ifndef mmioFOURCC
#define mmioFOURCC(a, b, c, d)                                                                     \
  ((DWORD)(BYTE)(a) | ((DWORD)(BYTE)(b) << 8) | ((DWORD)(BYTE)(c) << 16) | ((DWORD)(BYTE)(d) << 24))
#endif

/* The chunk and list IDs of a DLS file. */
#define FOURCC_DLS mmioFOURCC('D', 'L', 'S', ' ')
#define FOURCC_DLID mmioFOURCC('d', 'l', 'i', 'd')
#define FOURCC_COLH mmioFOURCC('c', 'o', 'l', 'h')
#define FOURCC_WVPL mmioFOURCC('w', 'v', 'p', 'l')
#define FOURCC_PTBL mmioFOURCC('p', 't', 'b', 'l')
#define FOURCC_PATH mmioFOURCC('p', 'a', 't', 'h')
#define FOURCC_wave mmioFOURCC('w', 'a', 'v', 'e')
#define FOURCC_LINS mmioFOURCC('l', 'i', 'n', 's')
#define FOURCC_INS mmioFOURCC('i', 'n', 's', ' ')
#define FOURCC_INSH mmioFOURCC('i', 'n', 's', 'h')
#define FOURCC_LRGN mmioFOURCC('l', 'r', 'g', 'n')
#define FOURCC_RGN mmioFOURCC('r', 'g', 'n', ' ')
#define FOURCC_RGNH mmioFOURCC('r', 'g', 'n', 'h')
#define FOURCC_LART mmioFOURCC('l', 'a', 'r', 't')
#define FOURCC_ART1 mmioFOURCC('a', 'r', 't', '1')
#define FOURCC_WLNK mmioFOURCC('w', 'l', 'n', 'k')
#define FOURCC_WSMP mmioFOURCC('w', 's', 'm', 'p')
#define FOURCC_VERS mmioFOURCC('v', 'e', 'r', 's')

/* The sources of a connection. */
#define CONN_SRC_NONE 0x0000
#define CONN_SRC_LFO 0x0001
#define CONN_SRC_KEYONVELOCITY 0x0002
#define CONN_SRC_KEYNUMBER 0x0003
#define CONN_SRC_EG1 0x0004
#define CONN_SRC_EG2 0x0005
#define CONN_SRC_PITCHWHEEL 0x0006
#define CONN_SRC_CC1 0x0081
#define CONN_SRC_CC7 0x0087
#define CONN_SRC_CC10 0x008A
#define CONN_SRC_CC11 0x008B

/* The destinations of a connection. */
#define CONN_DST_NONE 0x0000
#define CONN_DST_ATTENUATION 0x0001
#define CONN_DST_RESERVED 0x0002
#define CONN_DST_PITCH 0x0003
#define CONN_DST_PAN 0x0004
#define CONN_DST_LFO_FREQUENCY 0x0104
#define CONN_DST_LFO_STARTDELAY 0x0105
#define CONN_DST_EG1_ATTACKTIME 0x0206
#define CONN_DST_EG1_DECAYTIME 0x0207
#define CONN_DST_EG1_RESERVED 0x0208
#define CONN_DST_EG1_RELEASETIME 0x0209
#define CONN_DST_EG1_SUSTAINLEVEL 0x020A
#define CONN_DST_EG2_ATTACKTIME 0x030A
#define CONN_DST_EG2_DECAYTIME 0x030B
#define CONN_DST_EG2_RESERVED 0x030C
#define CONN_DST_EG2_RELEASETIME 0x030D
#define CONN_DST_EG2_SUSTAINLEVEL 0x030E

/* The transforms of a connection. */
#define CONN_TRN_NONE 0x0000
#define CONN_TRN_CONCAVE 0x0001

typedef struct _DLSID {
  ULONG ulData1;
  USHORT usData2;
  USHORT usData3;
  BYTE abData4[8];
} DLSID, FAR *LPDLSID;

typedef struct _DLSVERSION {
  DWORD dwVersionMS;
  DWORD dwVersionLS;
} DLSVERSION, FAR *LPDLSVERSION;

typedef struct _CONNECTION {
  USHORT usSource;
  USHORT usControl;
  USHORT usDestination;
  USHORT usTransform;
  LONG lScale;
} CONNECTION, FAR *LPCONNECTION;

/* The header of an art1 chunk. cConnections CONNECTION structures
 * follow it. */
typedef struct _CONNECTIONLIST {
  ULONG cbSize;
  ULONG cConnections;
} CONNECTIONLIST, FAR *LPCONNECTIONLIST;

typedef struct _RGNRANGE {
  USHORT usLow;
  USHORT usHigh;
} RGNRANGE, FAR *LPRGNRANGE;

/* The bank flag of a drum instrument. */
#define F_INSTRUMENT_DRUMS 0x80000000UL

typedef struct _MIDILOCALE {
  ULONG ulBank;
  ULONG ulInstrument;
} MIDILOCALE, FAR *LPMIDILOCALE;

#define F_RGN_OPTION_SELFNONEXCLUSIVE 0x0001

typedef struct _RGNHEADER {
  RGNRANGE RangeKey;
  RGNRANGE RangeVelocity;
  USHORT fusOptions;
  USHORT usKeyGroup;
} RGNHEADER, FAR *LPRGNHEADER;

typedef struct _INSTHEADER {
  ULONG cRegions;
  MIDILOCALE Locale;
} INSTHEADER, FAR *LPINSTHEADER;

typedef struct _DLSHEADER {
  ULONG cInstruments;
} DLSHEADER, FAR *LPDLSHEADER;

#define WAVELINK_CHANNEL_LEFT 0x0001UL
#define WAVELINK_CHANNEL_RIGHT 0x0002UL
#define F_WAVELINK_PHASE_MASTER 0x0001

typedef struct _WAVELINK {
  USHORT fusOptions;
  USHORT usPhaseGroup;
  ULONG ulChannel;
  ULONG ulTableIndex;
} WAVELINK, FAR *LPWAVELINK;

#define POOL_CUE_NULL 0xFFFFFFFFUL

typedef struct _POOLCUE {
  ULONG ulOffset;
} POOLCUE, FAR *LPPOOLCUE;

typedef struct _POOLTABLE {
  ULONG cbSize;
  ULONG cCues;
} POOLTABLE, FAR *LPPOOLTABLE;

#define F_WSMP_NO_TRUNCATION 0x0001UL
#define F_WSMP_NO_COMPRESSION 0x0002UL

/* The header of a wsmp chunk. cSampleLoops WLOOP structures follow
 * it. */
typedef struct _rwsmp {
  ULONG cbSize;
  USHORT usUnityNote;
  SHORT sFineTune;
  LONG lAttenuation;
  ULONG fulOptions;
  ULONG cSampleLoops;
} WSMPL, FAR *LPWSMPL;

#define WLOOP_TYPE_FORWARD 0

typedef struct _rloop {
  ULONG cbSize;
  ULONG ulType;
  ULONG ulStart;
  ULONG ulLength;
} WLOOP, FAR *LPWLOOP;

#endif /* _INC_DLS1 */
