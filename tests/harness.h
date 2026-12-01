/* harness.h - a small test harness for the softgfx tests.
 *
 * CHECK(cond) counts a failure when cond is false and writes where.
 * DONE(name) writes "PASS name" or "FAIL name" and gives the exit
 * status of main.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_TEST_HARNESS_H
#define SGFX_TEST_HARNESS_H

#include <stdio.h>

static int harness_failures;

#define CHECK(cond)                                                                                \
  do {                                                                                             \
    if (!(cond)) {                                                                                 \
      printf("%s:%d: check failed: %s\n", __FILE__, __LINE__, #cond);                            \
      harness_failures++;                                                                          \
    }                                                                                              \
  } while (0)

#define DONE(name)                                                                                 \
  (printf("%s %s\n", harness_failures ? "FAIL" : "PASS", name), harness_failures ? 1 : 0)

#endif
