/* sgfx_guid.h - the attribute of the GUIDs that the guids.c files of
 * softgfx define.
 *
 * On Win32, the libuuid.a of the toolchain also defines many of these
 * GUIDs (for example IID_IDirectDraw, IID_ID2D1Factory and the WIC
 * GUIDs). A program that links softgfx and libuuid.a would then get
 * duplicate symbols. Thus the GUIDs of softgfx are weak on Win32: when
 * libuuid.a gives a GUID, the linker uses that GUID. The values are
 * the same.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_GUID_H
#define SGFX_GUID_H

#if defined(_WIN32) && defined(__GNUC__)
#define SGFX_GUID_WEAK __attribute__((weak))
#else
#define SGFX_GUID_WEAK
#endif

#endif
