/* guids.c - defines the GUIDs that dmusicc.h and dmusici.h declare.
 *
 * The system headers and dsound.h are included first, so that only the
 * GUIDs of DirectMusic are defined here.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../../include/dsound.h"
#include "../sgfx_guid.h"

#undef DEFINE_GUID
#ifdef __cplusplus
#define SGFX_GUID_EXTERN extern "C"
#else
#define SGFX_GUID_EXTERN
#endif
/* Defines a GUID in this file. */
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)                               \
  SGFX_GUID_EXTERN SGFX_GUID_WEAK const GUID FAR name = {                                          \
      l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}

#include "../../include/dmusici.h"

