/* guids.c - defines the GUIDs that dplay.h, dplobby.h, dpaddr.h and
 * dplay8.h declare.
 *
 * The system headers are included first, so that only the GUIDs of
 * these headers are defined here.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../../include/sgfx_win.h"
#include "../sgfx_guid.h"
#if defined(_WIN32)
#include <objbase.h>
#elif defined(SGFX_WINDOWS)
#include <compobj.h>
#endif

#undef DEFINE_GUID
#ifdef __cplusplus
#define SGFX_GUID_EXTERN extern "C"
#else
#define SGFX_GUID_EXTERN
#endif
/* Defines a GUID in this file. */
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)                               \
  SGFX_GUID_EXTERN SGFX_GUID_WEAK const GUID FAR name = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}

#include "../../include/dplobby.h"
#include "../../include/dpaddr.h"
#include "../../include/dplay8.h"
#include "../../include/dplobby8.h"
