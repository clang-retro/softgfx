/* wicguids.c - defines the GUIDs that wincodec.h declares.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../../include/sgfx_win.h"
#if defined(_WIN32)
#include <objbase.h>
#endif

#undef DEFINE_GUID
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)                               \
  const GUID name = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}

#include "../../include/wincodec.h"
