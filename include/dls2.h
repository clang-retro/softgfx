/* dls2.h - the additions of DLS level 2, for clang-retro softgfx.
 *
 * Written for softgfx from the published Downloadable Sounds level 2
 * specification.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _INC_DLS2
#define _INC_DLS2

#include "dls1.h"

#define FOURCC_RGN2 mmioFOURCC('r', 'g', 'n', '2')
#define FOURCC_LAR2 mmioFOURCC('l', 'a', 'r', '2')
#define FOURCC_ART2 mmioFOURCC('a', 'r', 't', '2')
#define FOURCC_CDL mmioFOURCC('c', 'd', 'l', ' ')

/* The sources of DLS level 2. */
#define CONN_SRC_POLYPRESSURE 0x0007
#define CONN_SRC_CHANNELPRESSURE 0x0008
#define CONN_SRC_VIBRATO 0x0009
#define CONN_SRC_MONOPRESSURE 0x000A
#define CONN_SRC_CC91 0x00DB
#define CONN_SRC_CC93 0x00DD
#define CONN_SRC_RPN0 0x0100
#define CONN_SRC_RPN1 0x0101
#define CONN_SRC_RPN2 0x0102

/* The destinations of DLS level 2. */
#define CONN_DST_GAIN 0x0001
#define CONN_DST_KEYNUMBER 0x0005
#define CONN_DST_LEFT 0x0010
#define CONN_DST_RIGHT 0x0011
#define CONN_DST_CENTER 0x0012
#define CONN_DST_LEFTREAR 0x0013
#define CONN_DST_RIGHTREAR 0x0014
#define CONN_DST_LFE_CHANNEL 0x0015
#define CONN_DST_CHORUS 0x0080
#define CONN_DST_REVERB 0x0081
#define CONN_DST_VIB_FREQUENCY 0x0114
#define CONN_DST_VIB_STARTDELAY 0x0115
#define CONN_DST_EG1_DELAYTIME 0x020B
#define CONN_DST_EG1_HOLDTIME 0x020C
#define CONN_DST_EG1_SHUTDOWNTIME 0x020D
#define CONN_DST_EG2_DELAYTIME 0x030F
#define CONN_DST_EG2_HOLDTIME 0x0310
#define CONN_DST_FILTER_CUTOFF 0x0500
#define CONN_DST_FILTER_Q 0x0501

/* The transforms of DLS level 2. */
#define CONN_TRN_CONVEX 0x0002
#define CONN_TRN_SWITCH 0x0003

#define WLOOP_TYPE_RELEASE 1

#define F_WAVELINK_MULTICHANNEL 0x0002

#endif /* _INC_DLS2 */
