/* sound_gdi.c - the sound device of the GDI back end (Win16 and Win32):
 * the waveOut functions of MMSYSTEM.
 *
 * The device is a ring of blocks. DirectSound fills the current block;
 * a full block goes to waveOutWrite. A block is free again when Windows
 * sets WHDR_DONE. The blocks and their headers are in global memory, as
 * Win16 requires.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include <windows.h>
/* mmsystem.h needs the types of windows.h. */
#include <mmsystem.h>

#include "../sgfx_int.h"

#define NBLOCKS 16
#define BLOCK_FRAMES 512

static HWAVEOUT wave;
static HGLOBAL mem;
static WAVEHDR FAR *hdr;
static char FAR *blocks;
static int busy[NBLOCKS];
static int cur, fill; /* the block that DirectSound fills, and its frames */
static long frame_bytes;
static int silence; /* 0x80 for 8-bit samples */

/* Gives 1 when block i is free. */
static int block_free(int i) {
  if (busy[i] && (hdr[i].dwFlags & WHDR_DONE))
    busy[i] = 0;
  return !busy[i];
}

/* Opens the wave device with the format f. Gives 1 on success. */
static int try_open(const sgfx_audio_fmt *f) {
  PCMWAVEFORMAT pcm;
  memset(&pcm, 0, sizeof(pcm));
  pcm.wf.wFormatTag = WAVE_FORMAT_PCM;
  pcm.wf.nChannels = (WORD)f->channels;
  pcm.wf.nSamplesPerSec = (DWORD)f->rate;
  pcm.wf.nBlockAlign = (WORD)(f->channels * f->bits / 8);
  pcm.wf.nAvgBytesPerSec = pcm.wf.nSamplesPerSec * pcm.wf.nBlockAlign;
  pcm.wBitsPerSample = (WORD)f->bits;
  return waveOutOpen(&wave, WAVE_MAPPER, (void FAR *)&pcm, 0, 0, CALLBACK_NULL) == 0;
}

/* Opens the wave device. When the format is not supported, it tries
 * 16-bit stereo and 8-bit mono at 22050 Hz. */
int sgfx_plat_audio_open(sgfx_audio_fmt *f) {
  static const int alt[2][2] = {{16, 2}, {8, 1}};
  int i, ok;
  long block_bytes;
  if (waveOutGetNumDevs() == 0)
    return 0;
  ok = try_open(f);
  for (i = 0; !ok && i < 2; i++) {
    f->rate = 22050;
    f->bits = alt[i][0];
    f->channels = alt[i][1];
    ok = try_open(f);
  }
  if (!ok)
    return 0;
  frame_bytes = (long)(f->bits / 8) * f->channels;
  silence = f->bits == 8 ? 0x80 : 0;
  block_bytes = BLOCK_FRAMES * frame_bytes;
  mem = GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE | GMEM_ZEROINIT,
                    (DWORD)(sizeof(WAVEHDR) * NBLOCKS + block_bytes * NBLOCKS));
  hdr = mem ? (WAVEHDR FAR *)GlobalLock(mem) : NULL;
  if (!hdr) {
    if (mem)
      GlobalFree(mem);
    mem = 0;
    waveOutClose(wave);
    return 0;
  }
  blocks = (char FAR *)(hdr + NBLOCKS);
  for (i = 0; i < NBLOCKS; i++) {
    hdr[i].lpData = blocks + (long)i * block_bytes;
    hdr[i].dwBufferLength = (DWORD)block_bytes;
    waveOutPrepareHeader(wave, &hdr[i], sizeof(WAVEHDR));
    busy[i] = 0;
  }
  cur = 0;
  fill = 0;
  return 1;
}

/* Stops and closes the wave device. */
void sgfx_plat_audio_close(void) {
  int i;
  if (!hdr)
    return;
  waveOutReset(wave);
  for (i = 0; i < NBLOCKS; i++)
    waveOutUnprepareHeader(wave, &hdr[i], sizeof(WAVEHDR));
  waveOutClose(wave);
  GlobalUnlock(mem);
  GlobalFree(mem);
  mem = 0;
  hdr = NULL;
}

/* Gives the frames of the free blocks. */
long sgfx_plat_audio_space(void) {
  long n = 0;
  int i;
  if (!hdr)
    return 0;
  for (i = 0; i < NBLOCKS; i++)
    if (block_free((cur + i) % NBLOCKS))
      n += BLOCK_FRAMES;
    else
      break;
  return n ? n - fill : 0;
}

/* Sends the current block. The rest of the block is silence. */
static void send_block(void) {
  char FAR *p = hdr[cur].lpData + fill * frame_bytes;
  if (fill < BLOCK_FRAMES)
    memset(p, silence, (size_t)((BLOCK_FRAMES - fill) * frame_bytes));
  hdr[cur].dwFlags &= ~(DWORD)WHDR_DONE;
  waveOutWrite(wave, &hdr[cur], sizeof(WAVEHDR));
  busy[cur] = 1;
  cur = (cur + 1) % NBLOCKS;
  fill = 0;
}

/* Gives the frames of the blocks that Windows did not play, and the
 * frames of the current block. When Windows plays no block, the
 * current block goes to Windows, so that the end of a sound plays. */
long sgfx_plat_audio_queued(void) {
  long n = fill;
  int i;
  if (!hdr)
    return 0;
  for (i = 0; i < NBLOCKS; i++)
    if (!block_free(i))
      n += BLOCK_FRAMES;
  if (fill && n == fill) {
    send_block();
    n = BLOCK_FRAMES;
  }
  return n;
}

/* Copies frames into the blocks and sends each full block. */
void sgfx_plat_audio_write(const void *data, long frames) {
  const char *src = (const char *)data;
  if (!hdr)
    return;
  while (frames > 0) {
    long n = BLOCK_FRAMES - fill;
    if (n > frames)
      n = frames;
    if (!block_free(cur))
      return;
    memcpy(hdr[cur].lpData + fill * frame_bytes, src, (size_t)(n * frame_bytes));
    fill += (int)n;
    src += n * frame_bytes;
    frames -= n;
    if (fill == BLOCK_FRAMES)
      send_block();
  }
}

/* Gives the name of the device. */
const char *sgfx_plat_audio_name(void) {
  return "waveOut";
}
