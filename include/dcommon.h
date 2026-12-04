/* dcommon.h - the types that Direct2D and DirectWrite share.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DCOMMON_H
#define SGFX_DCOMMON_H

#include "dxgiformat.h"
#include "d2dbasetypes.h"

/* How text measures: with the ideal metrics (NATURAL) or as GDI. */
typedef enum DWRITE_MEASURING_MODE {
  DWRITE_MEASURING_MODE_NATURAL = 0,
  DWRITE_MEASURING_MODE_GDI_CLASSIC = 1,
  DWRITE_MEASURING_MODE_GDI_NATURAL = 2
} DWRITE_MEASURING_MODE;

/* How the alpha of pixels operates. */
typedef enum D2D1_ALPHA_MODE {
  D2D1_ALPHA_MODE_UNKNOWN = 0,
  D2D1_ALPHA_MODE_PREMULTIPLIED = 1,
  D2D1_ALPHA_MODE_STRAIGHT = 2,
  D2D1_ALPHA_MODE_IGNORE = 3,
  D2D1_ALPHA_MODE_FORCE_DWORD = 0x7FFFFFFF
} D2D1_ALPHA_MODE;

/* A pixel format: the DXGI format and the alpha mode. */
typedef struct D2D1_PIXEL_FORMAT {
  DXGI_FORMAT format;
  D2D1_ALPHA_MODE alphaMode;
} D2D1_PIXEL_FORMAT;

#endif /* SGFX_DCOMMON_H */
