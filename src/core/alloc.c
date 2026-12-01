/* alloc.c - memory for the pixels of surfaces and bitmaps.
 *
 * On Win16 in the large model, malloc cannot give a block of more than
 * 32 KiB, because sbrk takes a 16-bit signed size. A 320 x 200 surface of
 * 8 bits has 64000 bytes. Thus on Win16 softgfx gets each pixel block
 * directly from Windows (GlobalAlloc). The other systems use calloc.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>

#include "../sgfx_int.h"

#if defined(_WINDOWS) && !defined(_WIN32)

/* Gives a zeroed block of size bytes (at most 64 KiB), or NULL. */
void *sgfx_big_alloc(long size) {
  HGLOBAL h;
  if (size <= 0 || size > 65536L)
    return NULL;
  h = GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, (DWORD)size);
  return h ? GlobalLock(h) : NULL;
}

/* Frees a block from sgfx_big_alloc. NULL is permitted. */
void sgfx_big_free(void *p) {
  HGLOBAL h;
  if (!p)
    return;
  h = (HGLOBAL)LOWORD(GlobalHandle(SELECTOROF(p)));
  GlobalUnlock(h);
  GlobalFree(h);
}

#else

/* Gives a zeroed block of size bytes, or NULL. */
void *sgfx_big_alloc(long size) {
  if (size <= 0 || (unsigned long)size > (size_t)-1)
    return NULL;
  return calloc(1, (size_t)size);
}

/* Frees a block from sgfx_big_alloc. NULL is permitted. */
void sgfx_big_free(void *p) {
  free(p);
}

#endif
