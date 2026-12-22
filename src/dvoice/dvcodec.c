/* dvcodec.c - the codecs of DirectPlay Voice: PCM and IMA ADPCM.
 *
 * Each frame is DV_FRAME samples (40 ms at 8 kHz). An ADPCM frame holds
 * its first sample and step index, so a lost frame does not change the
 * decoding of the frames after it.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "dvoice_int.h"

/* ---- PCM ---- */

/* Encodes little-endian 16-bit samples. */
static void pcm_encode(const short *in, BYTE *out) {
  int i;
  for (i = 0; i < DV_FRAME; i++) {
    unsigned v = (unsigned short)in[i];
    out[2 * i] = (BYTE)(v & 0xFF);
    out[2 * i + 1] = (BYTE)(v >> 8);
  }
}

/* Decodes little-endian 16-bit samples. */
static void pcm_decode(const BYTE *in, short *out) {
  int i;
  for (i = 0; i < DV_FRAME; i++)
    out[i] = (short)(unsigned short)(in[2 * i] | (in[2 * i + 1] << 8));
}

/* ---- IMA ADPCM ---- */

static const short ima_step[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,   21,    23,
    25,    28,    31,    34,    37,    41,    45,    50,    55,    60,    66,   73,    80,
    88,    97,    107,   118,   130,   143,   157,   173,   190,   209,   230,  253,   279,
    307,   337,   371,   408,   449,   494,   544,   598,   658,   724,   796,  876,   963,
    1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,  2272,  2499,  2749, 3024,  3327,
    3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,  9493, 10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};

static const signed char ima_index[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

/* The state of the ADPCM coder. */
typedef struct ima_state {
  long pred;
  int index;
} ima_state;

/* Applies one 4-bit code to the state and gives the new sample. */
static short ima_step_code(ima_state *s, int code) {
  long step = ima_step[s->index], diff = step >> 3;
  if (code & 4)
    diff += step;
  if (code & 2)
    diff += step >> 1;
  if (code & 1)
    diff += step >> 2;
  s->pred += (code & 8) ? -diff : diff;
  if (s->pred > 32767)
    s->pred = 32767;
  else if (s->pred < -32768)
    s->pred = -32768;
  s->index += ima_index[code];
  s->index = s->index < 0 ? 0 : s->index > 88 ? 88 : s->index;
  return (short)s->pred;
}

/* Gives the 4-bit code that comes nearest to a sample. */
static int ima_code(const ima_state *s, short sample) {
  long diff = (long)sample - s->pred, step = ima_step[s->index];
  int code = 0;
  if (diff < 0) {
    code = 8;
    diff = -diff;
  }
  if (diff >= step) {
    code |= 4;
    diff -= step;
  }
  if (diff >= step >> 1) {
    code |= 2;
    diff -= step >> 1;
  }
  if (diff >= step >> 2)
    code |= 1;
  return code;
}

/* The frame: the first sample (16 bits), the step index, a zero byte,
 * then two codes in each byte (the low half first). */
#define IMA_BYTES (4 + DV_FRAME / 2)

/* Gives the step index that suits the start of a frame. */
static int ima_first_index(const short *in) {
  long d = (long)in[1] - in[0];
  int i = 0;
  d = d < 0 ? -d : d;
  while (i < 88 && ima_step[i] < d)
    i++;
  return i;
}

/* Encodes a frame. */
static void ima_encode(const short *in, BYTE *out) {
  ima_state s;
  int i;
  s.pred = in[0];
  s.index = ima_first_index(in);
  out[0] = (BYTE)((unsigned short)in[0] & 0xFF);
  out[1] = (BYTE)((unsigned short)in[0] >> 8);
  out[2] = (BYTE)s.index;
  out[3] = 0;
  memset(out + 4, 0, DV_FRAME / 2);
  /* The first sample is in the header: code the others. */
  for (i = 1; i < DV_FRAME; i++) {
    int code = ima_code(&s, in[i]);
    ima_step_code(&s, code);
    out[4 + (i - 1) / 2] |= (BYTE)(((i - 1) & 1) ? code << 4 : code);
  }
}

/* Decodes a frame. */
static void ima_decode(const BYTE *in, short *out) {
  ima_state s;
  int i;
  s.pred = (short)(unsigned short)(in[0] | (in[1] << 8));
  s.index = in[2] > 88 ? 88 : in[2];
  out[0] = (short)s.pred;
  for (i = 1; i < DV_FRAME; i++) {
    BYTE b = in[4 + (i - 1) / 2];
    out[i] = ima_step_code(&s, ((i - 1) & 1) ? b >> 4 : b & 15);
  }
}

/* ---- The table ---- */

/* softgfx has two coders. The other compression types of the API use
 * the ADPCM coder, with their own names. */
static const dv_codec codecs[] = {
    {&DPVCTGUID_NONE, "No compression", "16-bit PCM at 8 kHz", DV_FRAME * 2, pcm_encode,
     pcm_decode},
    {&DPVCTGUID_ADPCM, "MS-ADPCM", "4-bit ADPCM at 8 kHz", IMA_BYTES, ima_encode, ima_decode},
    {&DPVCTGUID_SC03, "Voxware SC03", "4-bit ADPCM at 8 kHz (softgfx)", IMA_BYTES, ima_encode,
     ima_decode},
    {&DPVCTGUID_SC06, "Voxware SC06", "4-bit ADPCM at 8 kHz (softgfx)", IMA_BYTES, ima_encode,
     ima_decode},
    {&DPVCTGUID_VR12, "Voxware VR12", "4-bit ADPCM at 8 kHz (softgfx)", IMA_BYTES, ima_encode,
     ima_decode},
    {&DPVCTGUID_GSM, "GSM 6.10", "4-bit ADPCM at 8 kHz (softgfx)", IMA_BYTES, ima_encode,
     ima_decode},
    {&DPVCTGUID_TRUESPEECH, "TrueSpeech", "4-bit ADPCM at 8 kHz (softgfx)", IMA_BYTES, ima_encode,
     ima_decode},
};

#define NCODECS (sizeof(codecs) / sizeof(codecs[0]))

const dv_codec *dv_codec_find(const GUID *guid) {
  DWORD i;
  for (i = 0; guid && i < NCODECS; i++)
    if (!memcmp(codecs[i].guid, guid, sizeof(GUID)))
      return &codecs[i];
  return NULL;
}

/* Gives the WCHAR length of an ASCII string with its terminator. */
static DWORD wsize(const char *s) { return (DWORD)strlen(s) + 1; }

/* Copies an ASCII string to WCHAR. */
static WCHAR *wcopy(WCHAR *d, const char *s) {
  do
    *d++ = (WCHAR)(unsigned char)*s;
  while (*s++);
  return d;
}

HRESULT dv_compression_types(LPVOID data, LPDWORD size, LPDWORD count, DWORD flags) {
  DWORD need = NCODECS * (DWORD)sizeof(DVCOMPRESSIONINFO), i;
  DVCOMPRESSIONINFO *info = (DVCOMPRESSIONINFO *)data;
  WCHAR *text;
  if (!size || !count)
    return DVERR_INVALIDPOINTER;
  if (flags)
    return DVERR_INVALIDFLAGS;
  if (*size && !data)
    return DVERR_INVALIDPOINTER;
  for (i = 0; i < NCODECS; i++)
    need += (wsize(codecs[i].name) + wsize(codecs[i].description)) * (DWORD)sizeof(WCHAR);
  *count = NCODECS;
  if (*size < need) {
    *size = need;
    return DVERR_BUFFERTOOSMALL;
  }
  *size = need;
  text = (WCHAR *)(void *)(info + NCODECS);
  for (i = 0; i < NCODECS; i++) {
    memset(&info[i], 0, sizeof(info[i]));
    info[i].dwSize = sizeof(info[i]);
    info[i].guidType = *codecs[i].guid;
    info[i].lpszName = text;
    text = wcopy(text, codecs[i].name);
    info[i].lpszDescription = text;
    text = wcopy(text, codecs[i].description);
    info[i].dwMaxBitsPerSecond = codecs[i].frame_bytes * 8UL * (1000 / DV_FRAME_MS);
  }
  return DV_OK;
}

DWORD dv_peak(const short *s, int n) {
  long peak = 0;
  int i;
  for (i = 0; i < n; i++) {
    long v = s[i] < 0 ? -(long)s[i] : s[i];
    if (v > peak)
      peak = v;
  }
  return (DWORD)(peak * 99 / 32768);
}
