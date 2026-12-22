/* sound_memory.c - the test sound device of the memory back end.
 *
 * The device keeps each frame that DirectSound writes, so that the
 * tests can examine the mixed sound. The device does not play by
 * itself: a test calls sgfx_mem_audio_play to remove frames from the
 * queue.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "../sgfx_int.h"

static sgfx_audio_fmt fmt;
static int is_open, fail;
static long capacity = 1024, queued;
static unsigned char *data;
static long data_frames, data_max;

/* Gives the size of one frame in bytes. */
static long frame_bytes(void) {
  return (long)(fmt.bits / 8) * fmt.channels;
}

/* Sets the size of the device and makes the next open fail or not. */
void sgfx_mem_audio_config(long cap, int f) {
  capacity = cap > 0 ? cap : 1024;
  fail = f;
}

/* Removes frames from the queue. */
void sgfx_mem_audio_play(long frames) {
  queued -= frames;
  if (queued < 0)
    queued = 0;
}

/* Gives the frames that were written since the last clear. */
const void *sgfx_mem_audio_data(long *frames) {
  *frames = data_frames;
  return data;
}

/* Removes the written frames. */
void sgfx_mem_audio_clear(void) {
  data_frames = 0;
}

/* Opens the test device. It accepts all formats. */
int sgfx_plat_audio_open(sgfx_audio_fmt *f) {
  if (fail)
    return 0;
  fmt = *f;
  is_open = 1;
  queued = 0;
  free(data);
  data = NULL;
  data_frames = data_max = 0;
  return 1;
}

/* Closes the test device. */
void sgfx_plat_audio_close(void) {
  is_open = 0;
  queued = 0;
}

/* Gives the free frames of the test device. */
long sgfx_plat_audio_space(void) {
  return is_open ? capacity - queued : 0;
}

/* Gives the frames in the queue. */
long sgfx_plat_audio_queued(void) {
  return is_open ? queued : 0;
}

/* Keeps the frames and adds them to the queue. */
void sgfx_plat_audio_write(const void *src, long frames) {
  long fb = frame_bytes();
  if (!is_open || frames <= 0)
    return;
  if (data_frames + frames > data_max) {
    long n = (data_frames + frames) * 2;
    unsigned char *p = (unsigned char *)realloc(data, (size_t)(n * fb));
    if (!p)
      return;
    data = p;
    data_max = n;
  }
  memcpy(data + data_frames * fb, src, (size_t)(frames * fb));
  data_frames += frames;
  queued += frames;
}

/* Gives the name of the test device. */
const char *sgfx_plat_audio_name(void) {
  return "memory";
}

/* ---- The test input device ---- */

static sgfx_audio_fmt cap_fmt;
static int cap_open, cap_fail;
static unsigned char *cap_data;
static long cap_frames, cap_max;

/* Makes the next open of the input device fail or not. */
void sgfx_mem_capture_config(int f) {
  cap_fail = f;
}

/* Adds frames to the queue of the input device. */
void sgfx_mem_capture_feed(const void *src, long frames) {
  long fb = (long)(cap_fmt.bits / 8) * cap_fmt.channels;
  if (!cap_open || frames <= 0)
    return;
  if (cap_frames + frames > cap_max) {
    long n = (cap_frames + frames) * 2;
    unsigned char *p = (unsigned char *)realloc(cap_data, (size_t)(n * fb));
    if (!p)
      return;
    cap_data = p;
    cap_max = n;
  }
  memcpy(cap_data + cap_frames * fb, src, (size_t)(frames * fb));
  cap_frames += frames;
}

/* Opens the test input device. It accepts all formats. */
int sgfx_plat_capture_open(sgfx_audio_fmt *f) {
  if (cap_fail)
    return 0;
  cap_fmt = *f;
  cap_open = 1;
  cap_frames = 0;
  return 1;
}

/* Closes the test input device and removes its frames. */
void sgfx_plat_capture_close(void) {
  cap_open = 0;
  cap_frames = 0;
  free(cap_data);
  cap_data = NULL;
  cap_max = 0;
}

/* Gives the oldest frames of the queue. */
long sgfx_plat_capture_read(void *dst, long max) {
  long fb = (long)(cap_fmt.bits / 8) * cap_fmt.channels, n;
  if (!cap_open)
    return 0;
  n = cap_frames < max ? cap_frames : max;
  if (n <= 0)
    return 0;
  memcpy(dst, cap_data, (size_t)(n * fb));
  memmove(cap_data, cap_data + n * fb, (size_t)((cap_frames - n) * fb));
  cap_frames -= n;
  return n;
}

/* Gives the name of the test input device. */
const char *sgfx_plat_capture_name(void) {
  return "memory";
}
