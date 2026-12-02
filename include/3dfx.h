/* 3dfx.h - the basic types of the Glide 2.x interface, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Glide 2.x reference. glide.h
 * includes this file.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __3DFX_H__
#define __3DFX_H__

#include <stdint.h>

/* The integer types. FxU32 and FxI32 have 32 bits on all the targets,
 * also on a 64-bit system. */
typedef unsigned char FxU8;
typedef signed char FxI8;
typedef unsigned short FxU16;
typedef signed short FxI16;
typedef uint32_t FxU32;
typedef int32_t FxI32;
typedef int FxBool;
typedef float FxFloat;
typedef double FxDouble;

/* A color in four bytes: the order comes from GrColorFormat_t. */
typedef FxU32 FxColor_t;

/* A color with four float values. */
typedef struct {
  float r, g, b, a;
} FxColor4;

#define FXTRUE 1
#define FXFALSE 0

#ifndef FXBIT
#define FXBIT(i) (1UL << (i))
#endif

/* The calling convention of the Glide functions: __stdcall on Win32,
 * the C convention on the other systems. */
#ifndef FX_ENTRY
#define FX_ENTRY extern
#endif
#ifndef FX_CALL
#if defined(_WIN32)
#define FX_CALL __stdcall
#else
#define FX_CALL
#endif
#endif

#endif
