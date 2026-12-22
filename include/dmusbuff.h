/* dmusbuff.h - the event format of DirectMusic buffers, for
 * clang-retro softgfx.
 *
 * Written for softgfx from the published DirectMusic API reference.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef _DMUSBUFF_
#define _DMUSBUFF_

#include "dmdls.h"

#pragma pack(push, 4)
/* The header of each event in a buffer. The data of the event follows
 * it, and the next event starts at the next multiple of 8 bytes. */
typedef struct _DMUS_EVENTHEADER {
  DWORD cbEvent;          /* the bytes of the data */
  DWORD dwChannelGroup;   /* the channel group, from 1 */
  REFERENCE_TIME rtDelta; /* the time after the start of the buffer */
  DWORD dwFlags;          /* DMUS_EVENT_ */
} DMUS_EVENTHEADER, FAR *LPDMUS_EVENTHEADER;
#pragma pack(pop)

/* The data is a short MIDI message (at most 4 bytes). */
#define DMUS_EVENT_STRUCTURED 0x00000001

#define QWORD_ALIGN(x) (((x) + 7) & ~7)
#define DMUS_EVENT_SIZE(cb) QWORD_ALIGN(sizeof(DMUS_EVENTHEADER) + (cb))

#endif /* _DMUSBUFF_ */
