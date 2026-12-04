/* d2dbasetypes.h - the basic types of Direct2D: points, sizes,
 * rectangles, colors and the 3 x 2 matrix.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D2DBASETYPES_H
#define SGFX_D2DBASETYPES_H

/* The Windows types come from windows.h when a program included it
 * first (on Windows, or with the windows.h of the clang-retro MFC port),
 * and from sgfx_win.h on the other systems. */
#if !defined(_WINPORT_WINDOWS_H)
#include "sgfx_win.h"
#endif

typedef struct D2D_POINT_2U {
  UINT32 x;
  UINT32 y;
} D2D_POINT_2U;

typedef struct D2D_POINT_2F {
  FLOAT x;
  FLOAT y;
} D2D_POINT_2F;

typedef struct D2D_RECT_F {
  FLOAT left;
  FLOAT top;
  FLOAT right;
  FLOAT bottom;
} D2D_RECT_F;

typedef struct D2D_RECT_U {
  UINT32 left;
  UINT32 top;
  UINT32 right;
  UINT32 bottom;
} D2D_RECT_U;

typedef struct D2D_SIZE_F {
  FLOAT width;
  FLOAT height;
} D2D_SIZE_F;

typedef struct D2D_SIZE_U {
  UINT32 width;
  UINT32 height;
} D2D_SIZE_U;

/* A color with straight alpha. Each part is from 0 to 1. The layout is
 * the same as D3DCOLORVALUE. */
typedef struct D2D_COLOR_F {
  FLOAT r;
  FLOAT g;
  FLOAT b;
  FLOAT a;
} D2D_COLOR_F;

/* A 3 x 2 matrix. A point (x, y) changes to
 * (x * _11 + y * _21 + _31, x * _12 + y * _22 + _32). */
typedef struct D2D_MATRIX_3X2_F {
  union {
    struct {
      FLOAT m11, m12;
      FLOAT m21, m22;
      FLOAT dx, dy;
    };
    struct {
      FLOAT _11, _12;
      FLOAT _21, _22;
      FLOAT _31, _32;
    };
    FLOAT m[3][2];
  };
} D2D_MATRIX_3X2_F;

#endif /* SGFX_D2DBASETYPES_H */
