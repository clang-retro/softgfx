/* glidesys.h - the system definitions of Glide 2.x, for clang-retro
 * softgfx.
 *
 * Written for softgfx from the published Glide 2.x reference. glide.h
 * includes this file. softgfx has one Glide device, a software device
 * that draws with softgl, thus this file defines only the names that
 * programs test.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __GLIDESYS_H__
#define __GLIDESYS_H__

/* The device of softgfx acts as the first Voodoo Graphics board. */
#ifndef GLIDE_HW_SST1
#define GLIDE_HW_SST1 1
#endif

#if defined(_WIN32)
#define GLIDE_OS_WIN32 1
#elif defined(__MSDOS__) || defined(__DJGPP__) || defined(__msdos__)
#define GLIDE_OS_DOS32 1
#elif defined(__APPLE__)
#define GLIDE_OS_MACOS 1
#else
#define GLIDE_OS_UNIX 1
#endif

#endif
