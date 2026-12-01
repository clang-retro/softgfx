/* common.h - small helpers that the display back ends share: a queue of
 * keys and the list of window display modes.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_PLATFORM_COMMON_H
#define SGFX_PLATFORM_COMMON_H

#include "../sgfx_int.h"

/* A ring of keys that the user pushed. */
typedef struct sgfx_keyq {
  int keys[32];
  int head, tail;
} sgfx_keyq;

/* Adds key k to the queue q. Discards it when the queue is full. */
static inline void sgfx_keyq_push(sgfx_keyq *q, int k) {
  int next = (q->tail + 1) & 31;
  if (next != q->head) {
    q->keys[q->tail] = k;
    q->tail = next;
  }
}

/* Removes the first key of the queue q and gives it, or gives 0. */
static inline int sgfx_keyq_pop(sgfx_keyq *q) {
  int k;
  if (q->head == q->tail)
    return 0;
  k = q->keys[q->head];
  q->head = (q->head + 1) & 31;
  return k;
}

/* Calls cb for each window display mode with at most max_bpp bits. In
 * these modes, the client area of the window has the size of the mode. */
static inline void sgfx_enum_window_modes(int (*cb)(void *ctx, int width, int height, int bpp),
                                          void *ctx, int max_bpp) {
  static const int sgfx_window_modes[][3] = {
      {320, 200, 8},  {320, 240, 8},  {640, 400, 8},  {640, 480, 8},  {800, 600, 8},
      {320, 200, 16}, {320, 240, 16}, {640, 480, 16}, {800, 600, 16}, {320, 200, 32},
      {320, 240, 32}, {640, 480, 32}, {800, 600, 32}, {1024, 768, 32},
  };
  unsigned i;
  for (i = 0; i < sizeof(sgfx_window_modes) / sizeof(sgfx_window_modes[0]); i++) {
    if (sgfx_window_modes[i][2] > max_bpp)
      continue;
    if (!cb(ctx, sgfx_window_modes[i][0], sgfx_window_modes[i][1], sgfx_window_modes[i][2]))
      return;
  }
}

#endif
