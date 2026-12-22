/* sound_carbon.c - the sound device of the Carbon back end (Mac OS X):
 * a channel of the Sound Manager.
 *
 * The device is a ring of blocks. A full block goes to the channel with
 * a bufferCmd and then a callBackCmd. The callback counts the blocks
 * that the channel played.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include <Carbon/Carbon.h>

#include "../sgfx_int.h"

#define NBLOCKS 8
#define BLOCK_FRAMES 1024

static SndChannelPtr chan;
static SndCallBackUPP cb_upp;
static volatile long done_count;
static long sent_count;
static CmpSoundHeader hdr[NBLOCKS];
static char *blocks;
static int cur, cur_fill, silence;
static long frame_bytes;

/* The callback of the channel: one more block is played. */
static void block_done(SndChannelPtr c, SndCommand *cmd) {
  (void)c;
  (void)cmd;
  done_count++;
}

/* Gives the blocks that the channel did not play. */
static long busy(void) {
  return sent_count - done_count;
}

/* Opens a sound channel with the format f. */
int sgfx_plat_audio_open(sgfx_audio_fmt *f) {
  int i;
  OSType format;
  if (f->rate > 48000)
    f->rate = 48000;
  if (!cb_upp)
    cb_upp = NewSndCallBackUPP(block_done);
  chan = NULL;
  if (SndNewChannel(&chan, sampledSynth, f->channels == 2 ? initStereo : initMono, cb_upp) != noErr)
    return 0;
  frame_bytes = (long)(f->bits / 8) * f->channels;
  blocks = (char *)malloc((size_t)(NBLOCKS * BLOCK_FRAMES * frame_bytes));
  if (!blocks) {
    SndDisposeChannel(chan, true);
    chan = NULL;
    return 0;
  }
#if defined(__BIG_ENDIAN__)
  format = k16BitBigEndianFormat;
#else
  format = k16BitLittleEndianFormat;
#endif
  if (f->bits == 8)
    format = k8BitOffsetBinaryFormat;
  for (i = 0; i < NBLOCKS; i++) {
    memset(&hdr[i], 0, sizeof(hdr[i]));
    hdr[i].samplePtr = blocks + (long)i * BLOCK_FRAMES * frame_bytes;
    hdr[i].numChannels = (unsigned long)f->channels;
    hdr[i].sampleRate = (UnsignedFixed)((unsigned long)f->rate << 16);
    hdr[i].encode = cmpSH;
    hdr[i].baseFrequency = kMiddleC;
    hdr[i].numFrames = BLOCK_FRAMES;
    hdr[i].format = format;
    hdr[i].compressionID = 0;
    hdr[i].sampleSize = (unsigned short)f->bits;
  }
  silence = f->bits == 8 ? 0x80 : 0;
  done_count = 0;
  sent_count = 0;
  cur = 0;
  cur_fill = 0;
  return 1;
}

/* Stops and closes the channel. */
void sgfx_plat_audio_close(void) {
  if (!chan)
    return;
  SndDisposeChannel(chan, true);
  chan = NULL;
  free(blocks);
  blocks = NULL;
}

/* Sends the current block to the channel. The rest of the block is
 * silence. */
static void send_block(void) {
  SndCommand c;
  if (cur_fill < BLOCK_FRAMES)
    memset((char *)hdr[cur].samplePtr + cur_fill * frame_bytes, silence,
           (size_t)((BLOCK_FRAMES - cur_fill) * frame_bytes));
  c.cmd = bufferCmd;
  c.param1 = 0;
  c.param2 = (long)&hdr[cur];
  SndDoCommand(chan, &c, true);
  c.cmd = callBackCmd;
  c.param1 = 0;
  c.param2 = 0;
  SndDoCommand(chan, &c, true);
  sent_count++;
  cur = (cur + 1) % NBLOCKS;
  cur_fill = 0;
}

/* Gives the frames that the channel accepts now. */
long sgfx_plat_audio_space(void) {
  if (!chan)
    return 0;
  return (NBLOCKS - busy()) * BLOCK_FRAMES - cur_fill;
}

/* Gives the frames that the channel did not play. When the channel
 * plays no block, the current block goes to the channel. */
long sgfx_plat_audio_queued(void) {
  if (!chan)
    return 0;
  if (cur_fill && busy() == 0)
    send_block();
  return busy() * BLOCK_FRAMES + cur_fill;
}

/* Copies frames into the blocks and sends each full block. */
void sgfx_plat_audio_write(const void *data, long frames) {
  const char *src = (const char *)data;
  if (!chan)
    return;
  while (frames > 0 && busy() < NBLOCKS) {
    long n = BLOCK_FRAMES - cur_fill;
    if (n > frames)
      n = frames;
    memcpy((char *)hdr[cur].samplePtr + cur_fill * frame_bytes, src, (size_t)(n * frame_bytes));
    cur_fill += (int)n;
    src += n * frame_bytes;
    frames -= n;
    if (cur_fill == BLOCK_FRAMES)
      send_block();
  }
}

/* Gives the name of the device. */
const char *sgfx_plat_audio_name(void) {
  return "Sound Manager";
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
