/* sound_x11.c - the sound device of the X11 back end (Linux and Unix).
 *
 * On Linux, the device is ALSA when libasound.so.2 is present (the
 * library is loaded with dlopen, thus a program does not need it), else
 * OSS (/dev/dsp). On the other systems with <sys/soundcard.h>, the
 * device is OSS. The environment variable SGFX_SOUND selects the device:
 * "alsa", "oss" or "none".
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "../sgfx_int.h"

#if defined(__linux__)
#include <dlfcn.h>
#define HAVE_ALSA 1
#endif

#if defined(__has_include)
#if __has_include(<sys/soundcard.h>)
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <unistd.h>
#define HAVE_OSS 1
#endif
#endif

enum { DEV_NONE, DEV_ALSA, DEV_OSS };
static int kind = DEV_NONE, tried;
static long frame_bytes;

/* Gives 1 on a machine with the most significant byte first. */
static int big_endian(void) {
  const uint16_t one = 1;
  return *(const uint8_t *)&one == 0;
}

/* Gives 1 when SGFX_SOUND permits the device name. */
static int allowed(const char *name) {
  const char *e = getenv("SGFX_SOUND");
  return !e || !*e || strcmp(e, name) == 0;
}

#ifdef HAVE_ALSA
/* The ALSA functions that softgfx uses, from libasound.so.2. */
typedef struct snd_pcm snd_pcm_t;
static void *alsa_lib;
static snd_pcm_t *pcm;
static int (*a_open)(snd_pcm_t **, const char *, int, int);
static int (*a_set_params)(snd_pcm_t *, int, int, unsigned int, unsigned int, int, unsigned int);
static long (*a_avail_update)(snd_pcm_t *);
static long (*a_writei)(snd_pcm_t *, const void *, unsigned long);
static int (*a_delay)(snd_pcm_t *, long *);
static int (*a_recover)(snd_pcm_t *, int, int);
static int (*a_close)(snd_pcm_t *);
static int (*a_set_error_handler)(void (*)(const char *, int, const char *, int, const char *,
                                           ...));

/* Receives the error messages of ALSA: softgfx does not show them. */
static void alsa_quiet(const char *file, int line, const char *fn, int err, const char *fmt, ...) {
  (void)file;
  (void)line;
  (void)fn;
  (void)err;
  (void)fmt;
}

#define A_STREAM_PLAYBACK 0
#define A_NONBLOCK 1
#define A_FORMAT_U8 1
#define A_FORMAT_S16_LE 2
#define A_FORMAT_S16_BE 3
#define A_ACCESS_RW_INTERLEAVED 3

/* Gives the address of the ALSA function name. */
static void *alsa_sym(const char *name) {
  return dlsym(alsa_lib, name);
}

/* Opens the "default" ALSA device. Gives 1 on success. */
static int alsa_open(const sgfx_audio_fmt *f) {
  int format;
  if (!alsa_lib)
    alsa_lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
  if (!alsa_lib)
    return 0;
  *(void **)&a_open = alsa_sym("snd_pcm_open");
  *(void **)&a_set_params = alsa_sym("snd_pcm_set_params");
  *(void **)&a_avail_update = alsa_sym("snd_pcm_avail_update");
  *(void **)&a_writei = alsa_sym("snd_pcm_writei");
  *(void **)&a_delay = alsa_sym("snd_pcm_delay");
  *(void **)&a_recover = alsa_sym("snd_pcm_recover");
  *(void **)&a_close = alsa_sym("snd_pcm_close");
  *(void **)&a_set_error_handler = alsa_sym("snd_lib_error_set_handler");
  if (a_set_error_handler && !getenv("SGFX_SOUND_DEBUG"))
    a_set_error_handler(alsa_quiet);
  if (!a_open || !a_set_params || !a_avail_update || !a_writei || !a_delay || !a_recover ||
      !a_close)
    return 0;
  if (a_open(&pcm, "default", A_STREAM_PLAYBACK, A_NONBLOCK) < 0)
    return 0;
  format = f->bits == 8 ? A_FORMAT_U8 : big_endian() ? A_FORMAT_S16_BE : A_FORMAT_S16_LE;
  if (a_set_params(pcm, format, A_ACCESS_RW_INTERLEAVED, (unsigned)f->channels, (unsigned)f->rate,
                   1, 150000) < 0) {
    a_close(pcm);
    pcm = NULL;
    return 0;
  }
  return 1;
}
#endif

#ifdef HAVE_OSS
static int oss_fd = -1;

/* Opens /dev/dsp. The device can change the format. */
static int oss_open(sgfx_audio_fmt *f) {
  int v;
  oss_fd = open("/dev/dsp", O_WRONLY | O_NONBLOCK);
  if (oss_fd < 0)
    return 0;
  v = 0x0010000B; /* 16 fragments of 2 KiB */
  ioctl(oss_fd, SNDCTL_DSP_SETFRAGMENT, &v);
  v = f->bits == 8 ? AFMT_U8 : big_endian() ? AFMT_S16_BE : AFMT_S16_LE;
  if (ioctl(oss_fd, SNDCTL_DSP_SETFMT, &v) < 0 ||
      (v != AFMT_U8 && v != AFMT_S16_LE && v != AFMT_S16_BE)) {
    close(oss_fd);
    oss_fd = -1;
    return 0;
  }
  f->bits = v == AFMT_U8 ? 8 : 16;
  v = f->channels;
  if (ioctl(oss_fd, SNDCTL_DSP_CHANNELS, &v) < 0 || (v != 1 && v != 2)) {
    close(oss_fd);
    oss_fd = -1;
    return 0;
  }
  f->channels = v;
  v = (int)f->rate;
  if (ioctl(oss_fd, SNDCTL_DSP_SPEED, &v) < 0 || v < 4000) {
    close(oss_fd);
    oss_fd = -1;
    return 0;
  }
  f->rate = v;
  return 1;
}
#endif

/* Opens ALSA or OSS. */
int sgfx_plat_audio_open(sgfx_audio_fmt *f) {
  kind = DEV_NONE;
  tried = 1;
#ifdef HAVE_ALSA
  if (allowed("alsa") && alsa_open(f))
    kind = DEV_ALSA;
#endif
#ifdef HAVE_OSS
  if (kind == DEV_NONE && allowed("oss") && oss_open(f))
    kind = DEV_OSS;
#endif
  frame_bytes = (long)(f->bits / 8) * f->channels;
  return kind != DEV_NONE;
}

/* Closes the device. */
void sgfx_plat_audio_close(void) {
#ifdef HAVE_ALSA
  if (kind == DEV_ALSA) {
    a_close(pcm);
    pcm = NULL;
  }
#endif
#ifdef HAVE_OSS
  if (kind == DEV_OSS) {
    close(oss_fd);
    oss_fd = -1;
  }
#endif
  kind = DEV_NONE;
}

/* Gives the frames that the device accepts now. */
long sgfx_plat_audio_space(void) {
#ifdef HAVE_ALSA
  if (kind == DEV_ALSA) {
    long n = a_avail_update(pcm);
    if (n < 0) {
      a_recover(pcm, (int)n, 1);
      n = a_avail_update(pcm);
    }
    return n < 0 ? 0 : n;
  }
#endif
#ifdef HAVE_OSS
  if (kind == DEV_OSS) {
    audio_buf_info bi;
    if (ioctl(oss_fd, SNDCTL_DSP_GETOSPACE, &bi) < 0)
      return 0;
    return bi.bytes / frame_bytes;
  }
#endif
  return 0;
}

/* Gives the frames that the device did not play. */
long sgfx_plat_audio_queued(void) {
#ifdef HAVE_ALSA
  if (kind == DEV_ALSA) {
    long d = 0;
    if (a_delay(pcm, &d) < 0 || d < 0)
      return 0;
    return d;
  }
#endif
#ifdef HAVE_OSS
  if (kind == DEV_OSS) {
    int d = 0;
    if (ioctl(oss_fd, SNDCTL_DSP_GETODELAY, &d) < 0 || d < 0)
      return 0;
    return d / frame_bytes;
  }
#endif
  return 0;
}

/* Writes frames to the device. */
void sgfx_plat_audio_write(const void *data, long frames) {
#ifdef HAVE_ALSA
  if (kind == DEV_ALSA) {
    long r = a_writei(pcm, data, (unsigned long)frames);
    if (r < 0 && a_recover(pcm, (int)r, 1) == 0)
      a_writei(pcm, data, (unsigned long)frames);
    return;
  }
#endif
#ifdef HAVE_OSS
  if (kind == DEV_OSS) {
    ssize_t r = write(oss_fd, data, (size_t)(frames * frame_bytes));
    (void)r;
    return;
  }
#endif
  (void)data;
  (void)frames;
}

/* Gives the name of the device. */
const char *sgfx_plat_audio_name(void) {
  if (!tried)
    return "ALSA or OSS";
  return kind == DEV_ALSA ? "ALSA" : kind == DEV_OSS ? "OSS" : "no device";
}

/* This back end has no input device. */
int sgfx_plat_capture_open(sgfx_audio_fmt *f) {
  (void)f;
  return 0;
}

/* This back end has no input device. */
void sgfx_plat_capture_close(void) {
}

/* This back end has no input device. */
long sgfx_plat_capture_read(void *data, long max) {
  (void)data;
  (void)max;
  return 0;
}

/* This back end has no input device. */
const char *sgfx_plat_capture_name(void) {
  return NULL;
}
