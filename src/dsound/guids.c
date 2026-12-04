/* guids.c - defines the GUIDs that dsound.h declares.
 *
 * The system headers and d3dtypes.h (with ddraw.h) are included first,
 * so that only the GUIDs of dsound.h are defined here.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../../include/sgfx_win.h"
#if defined(_WIN32)
#include <mmsystem.h>
#include <objbase.h>
#elif defined(SGFX_WINDOWS)
#include <compobj.h>
#include <mmsystem.h>
#endif
#include "../../include/d3dtypes.h"

#include "../sgfx_guid.h"

#undef DEFINE_GUID
#ifdef __cplusplus
#define SGFX_GUID_EXTERN extern "C"
#else
#define SGFX_GUID_EXTERN
#endif
/* Defines a GUID in this file. */
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)                               \
  SGFX_GUID_EXTERN SGFX_GUID_WEAK const GUID FAR name = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}

#include "../../include/dsound.h"
