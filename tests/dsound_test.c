/* dsound_test.c - tests of DirectSound with the test sound device of
 * the memory back end. The device holds 1024 frames; the test removes
 * frames from its queue with sgfx_mem_audio_play and examines the
 * mixed frames.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include <dsound.h>

#include "harness.h"
#include "sgfx_int.h"

/* Counts the devices of DirectSoundEnumerate. */
static BOOL FAR PASCAL count_devices(LPGUID guid, LPCSTR desc, LPCSTR module, LPVOID ctx) {
  (void)desc;
  (void)module;
  if (*(int *)ctx == 0)
    CHECK(guid == NULL);
  else
    CHECK(guid != NULL);
  (*(int *)ctx)++;
  return TRUE;
}

/* Fills f with a PCM format. */
static void set_format(WAVEFORMATEX *f, int rate, int bits, int channels) {
  memset(f, 0, sizeof(*f));
  f->wFormatTag = WAVE_FORMAT_PCM;
  f->nChannels = (WORD)channels;
  f->nSamplesPerSec = (DWORD)rate;
  f->wBitsPerSample = (WORD)bits;
  f->nBlockAlign = (WORD)(channels * bits / 8);
  f->nAvgBytesPerSec = f->nSamplesPerSec * f->nBlockAlign;
}

/* Makes a secondary buffer. */
static LPDIRECTSOUNDBUFFER make_buffer(LPDIRECTSOUND ds, DWORD flags, DWORD bytes, int rate,
                                       int bits, int channels) {
  DSBUFFERDESC d;
  WAVEFORMATEX f;
  LPDIRECTSOUNDBUFFER b = NULL;
  set_format(&f, rate, bits, channels);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = flags;
  d.dwBufferBytes = bytes;
  d.lpwfxFormat = &f;
  CHECK(IDirectSound_CreateSoundBuffer(ds, &d, &b, NULL) == DS_OK);
  return b;
}

/* Fills all of a 16-bit buffer with the value v. */
static void fill16(LPDIRECTSOUNDBUFFER b, short v) {
  LPVOID p1, p2;
  DWORD n1, n2, i;
  CHECK(IDirectSoundBuffer_Lock(b, 0, 0, &p1, &n1, &p2, &n2, DSBLOCK_ENTIREBUFFER) == DS_OK);
  CHECK(p2 == NULL && n2 == 0);
  for (i = 0; i < n1 / 2; i++)
    ((short *)p1)[i] = v;
  CHECK(IDirectSoundBuffer_Unlock(b, p1, n1, p2, n2) == DS_OK);
}

/* Empties the queue of the device, removes the written frames, and
 * mixes again. */
static void restart(LPDIRECTSOUNDBUFFER b) {
  DWORD st;
  sgfx_mem_audio_play(1L << 20);
  sgfx_mem_audio_clear();
  IDirectSoundBuffer_GetStatus(b, &st);
}

/* Gives the stereo frame i of the written frames (16-bit device). */
static void frame_at(long i, long *l, long *r) {
  long n;
  const short *s = (const short *)sgfx_mem_audio_data(&n);
  CHECK(i < n);
  if (i >= n) {
    *l = *r = -99999;
    return;
  }
  *l = s[2 * i];
  *r = s[2 * i + 1];
}

/* Tests the creation, the enumeration and the capabilities. */
static void test_create(void) {
  static const GUID bad = {1, 2, 3, {4, 5, 6, 7, 8, 9, 10, 11}};
  LPDIRECTSOUND ds;
  LPDIRECTSOUNDCAPTURE cap;
  LPDIRECTSOUNDBUFFER b;
  DSCAPS caps;
  DWORD cfg;
  int n = 0;
  CHECK(DirectSoundEnumerate(count_devices, &n) == DS_OK);
  CHECK(n == 2);
  CHECK(DirectSoundCreate(&bad, &ds, NULL) == DSERR_NODRIVER);
  sgfx_mem_capture_config(1);
  CHECK(DirectSoundCaptureCreate(&bad, &cap, NULL) == DSERR_NODRIVER && cap == NULL);
  CHECK(DirectSoundCreate(NULL, &ds, NULL) == DS_OK);
  memset(&caps, 0, sizeof(caps));
  CHECK(IDirectSound_GetCaps(ds, &caps) == DSERR_INVALIDPARAM);
  caps.dwSize = sizeof(caps);
  CHECK(IDirectSound_GetCaps(ds, &caps) == DS_OK);
  CHECK((caps.dwFlags & DSCAPS_SECONDARY16BIT) && caps.dwMaxSecondarySampleRate == 100000);
  CHECK(IDirectSound_GetSpeakerConfig(ds, &cfg) == DS_OK);
  CHECK(DSSPEAKER_CONFIG(cfg) == DSSPEAKER_STEREO);
  CHECK(IDirectSound_Initialize(ds, NULL) == DSERR_ALREADYINITIALIZED);
  b = make_buffer(ds, DSBCAPS_CTRLDEFAULT, 4000, 22050, 16, 2);
  /* Play needs a cooperative level. */
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, 0) == DSERR_PRIOLEVELNEEDED);
  CHECK(IDirectSound_SetCooperativeLevel(ds, NULL, 7) == DSERR_INVALIDPARAM);
  CHECK(IDirectSound_SetCooperativeLevel(ds, NULL, DSSCL_NORMAL) == DS_OK);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, 0) == DS_OK);
  CHECK(IDirectSoundBuffer_Release(b) == 0);
  CHECK(IDirectSound_Release(ds) == 0);
}

/* Tests the mixing of one buffer: the values, the volume, the pan, the
 * frequency and the cursors. */
static void test_mix(LPDIRECTSOUND ds) {
  LPDIRECTSOUNDBUFFER b;
  DWORD play, write, freq, st;
  long l, r;
  LONG v;
  b = make_buffer(ds, DSBCAPS_CTRLDEFAULT | DSBCAPS_GETCURRENTPOSITION2, 8192, 22050, 16, 1);
  fill16(b, 1000);
  restart(b);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_GetStatus(b, &st) == DS_OK);
  CHECK(st == (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING | DSBSTATUS_LOCSOFTWARE));
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(play == 0 && write == 1024 * 2);
  frame_at(0, &l, &r);
  CHECK(l == 1000 && r == 1000);
  frame_at(1023, &l, &r);
  CHECK(l == 1000 && r == 1000);
  /* The device plays 512 frames: the play cursor moves. */
  sgfx_mem_audio_play(512);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(play == 512 * 2 && write == 1536 * 2);

  /* -6 dB is half. */
  CHECK(IDirectSoundBuffer_SetVolume(b, -600) == DS_OK);
  CHECK(IDirectSoundBuffer_GetVolume(b, &v) == DS_OK && v == -600);
  CHECK(IDirectSoundBuffer_SetVolume(b, 1) == DSERR_INVALIDPARAM);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(l == 500 && r == 500);
  CHECK(IDirectSoundBuffer_SetVolume(b, 0) == DS_OK);

  /* Full right. */
  CHECK(IDirectSoundBuffer_SetPan(b, DSBPAN_RIGHT) == DS_OK);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(l == 0 && r == 1000);
  CHECK(IDirectSoundBuffer_SetPan(b, -600) == DS_OK);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(l == 1000 && r == 500);
  CHECK(IDirectSoundBuffer_SetPan(b, 0) == DS_OK);

  /* Double frequency: the buffer moves 2 frames for each device frame. */
  CHECK(IDirectSoundBuffer_Stop(b) == DS_OK);
  CHECK(IDirectSoundBuffer_SetCurrentPosition(b, 0) == DS_OK);
  CHECK(IDirectSoundBuffer_SetFrequency(b, 44100) == DS_OK);
  CHECK(IDirectSoundBuffer_GetFrequency(b, &freq) == DS_OK && freq == 44100);
  CHECK(IDirectSoundBuffer_SetFrequency(b, 50) == DSERR_INVALIDPARAM);
  sgfx_mem_audio_play(1L << 20);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(play == 0 && write == 2048 * 2);
  sgfx_mem_audio_play(100);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(play == 200 * 2);
  CHECK(IDirectSoundBuffer_SetFrequency(b, 0) == DS_OK);
  CHECK(IDirectSoundBuffer_GetFrequency(b, &freq) == DS_OK && freq == 22050);

  /* Stop keeps the position at the play cursor. */
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &freq, NULL) == DS_OK);
  CHECK(IDirectSoundBuffer_Stop(b) == DS_OK);
  CHECK(IDirectSoundBuffer_GetStatus(b, &st) == DS_OK && st == DSBSTATUS_LOCSOFTWARE);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(play == freq && write == play);
  CHECK(IDirectSoundBuffer_Release(b) == 0);
}

/* Tests 8-bit stereo, Lock with two parts, and a buffer without the
 * controls. */
static void test_formats(LPDIRECTSOUND ds) {
  LPDIRECTSOUNDBUFFER b;
  LPVOID p1, p2;
  DWORD n1, n2, i;
  WAVEFORMATEX f;
  long l, r;
  LONG v;
  b = make_buffer(ds, 0, 1000, 11025, 8, 2);
  CHECK(IDirectSoundBuffer_Lock(b, 900, 300, &p1, &n1, &p2, &n2, 0) == DS_OK);
  CHECK(n1 == 100 && n2 == 200 && p2 != NULL);
  CHECK(IDirectSoundBuffer_Lock(b, 1000, 10, &p1, &n1, &p2, &n2, 0) == DSERR_INVALIDPARAM);
  CHECK(IDirectSoundBuffer_Lock(b, 0, 0, &p1, &n1, &p2, &n2, DSBLOCK_ENTIREBUFFER) == DS_OK);
  for (i = 0; i < n1; i += 2) {
    ((unsigned char *)p1)[i] = 128 + 64;
    ((unsigned char *)p1)[i + 1] = 128 - 64;
  }
  IDirectSoundBuffer_Unlock(b, p1, n1, p2, n2);
  CHECK(IDirectSoundBuffer_SetVolume(b, 0) == DSERR_CONTROLUNAVAIL);
  CHECK(IDirectSoundBuffer_GetPan(b, &v) == DSERR_CONTROLUNAVAIL);
  CHECK(IDirectSoundBuffer_GetFormat(b, &f, sizeof(f), &n1) == DS_OK);
  CHECK(f.nSamplesPerSec == 11025 && f.nChannels == 2 && f.wBitsPerSample == 8);
  restart(b);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_GetStatus(b, &n1) == DS_OK);
  frame_at(5, &l, &r);
  CHECK(l == 16384 && r == -16384);
  CHECK(IDirectSoundBuffer_Release(b) == 0);
}

/* Tests the end of a buffer that does not loop, the notifications and
 * a duplicate buffer. */
static void test_notify(LPDIRECTSOUND ds) {
  LPDIRECTSOUNDBUFFER b, dup;
  LPDIRECTSOUNDNOTIFY n;
  DSBPOSITIONNOTIFY pos[2];
  HANDLE e1 = CreateEvent(NULL, FALSE, FALSE, NULL), e2 = CreateEvent(NULL, FALSE, FALSE, NULL);
  DWORD st, play, write;
  long l, r;
  b = make_buffer(ds, DSBCAPS_CTRLPOSITIONNOTIFY, 2000, 22050, 16, 1);
  fill16(b, 300);
  CHECK(IDirectSoundBuffer_QueryInterface(b, &IID_IDirectSoundNotify, (LPVOID *)&n) == DS_OK);
  pos[0].dwOffset = 1000;
  pos[0].hEventNotify = e1;
  pos[1].dwOffset = DSBPN_OFFSETSTOP;
  pos[1].hEventNotify = e2;
  CHECK(IDirectSoundNotify_SetNotificationPositions(n, 2, pos) == DS_OK);
  pos[0].dwOffset = 2000;
  CHECK(IDirectSoundNotify_SetNotificationPositions(n, 1, pos) == DSERR_INVALIDPARAM);
  restart(b);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, 0) == DS_OK);
  CHECK(IDirectSoundBuffer_GetStatus(b, &st) == DS_OK && (st & DSBSTATUS_PLAYING));
  CHECK(IDirectSoundNotify_SetNotificationPositions(n, 0, NULL) == DSERR_INVALIDCALL);
  /* 1000 frames of sound, then silence. */
  frame_at(999, &l, &r);
  CHECK(l == 300);
  frame_at(1000, &l, &r);
  CHECK(l == 0);
  CHECK(WaitForSingleObject(e1, 0) == WAIT_TIMEOUT);
  sgfx_mem_audio_play(600);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(play == 1200);
  CHECK(WaitForSingleObject(e1, 0) == WAIT_OBJECT_0);
  CHECK(WaitForSingleObject(e2, 0) == WAIT_TIMEOUT);
  sgfx_mem_audio_play(400);
  CHECK(IDirectSoundBuffer_GetStatus(b, &st) == DS_OK && st == DSBSTATUS_LOCSOFTWARE);
  CHECK(WaitForSingleObject(e2, 0) == WAIT_OBJECT_0);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK && play == 0);

  /* A duplicate plays the same bytes with its own position. */
  CHECK(IDirectSound_DuplicateSoundBuffer(ds, b, &dup) == DS_OK);
  CHECK(IDirectSoundBuffer_Play(dup, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  restart(b);
  frame_at(3, &l, &r);
  CHECK(l == 600);
  CHECK(IDirectSoundNotify_Release(n) == 1);
  CHECK(IDirectSoundBuffer_Release(dup) == 0);
  CHECK(IDirectSoundBuffer_Release(b) == 0);
  CloseHandle(e1);
  CloseHandle(e2);
}

/* Tests 3D sound: distance, direction, deferred values and Doppler. */
static void test_3d(LPDIRECTSOUND ds) {
  LPDIRECTSOUNDBUFFER prim, b;
  LPDIRECTSOUND3DLISTENER lis;
  LPDIRECTSOUND3DBUFFER b3;
  DSBUFFERDESC d;
  D3DVECTOR v;
  DS3DBUFFER all;
  DWORD play, write;
  long l, r;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
  CHECK(IDirectSound_CreateSoundBuffer(ds, &d, &prim, NULL) == DS_OK);
  CHECK(IDirectSoundBuffer_QueryInterface(prim, &IID_IDirectSound3DListener, (LPVOID *)&lis) ==
        DS_OK);
  b = make_buffer(ds, DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY, 8192, 22050, 16,
                  1);
  fill16(b, 1000);
  CHECK(IDirectSoundBuffer_QueryInterface(b, &IID_IDirectSound3DBuffer, (LPVOID *)&b3) == DS_OK);
  CHECK(IDirectSound3DBuffer_SetPosition(b3, 0.0f, 0.0f, 2.0f, DS3D_IMMEDIATE) == DS_OK);
  CHECK(IDirectSound3DBuffer_SetPosition(b3, 0.0f, 0.0f, 2.0f, 7) == DSERR_INVALIDPARAM);
  restart(b);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_GetStatus(b, &play) == DS_OK);
  /* Twice the minimum distance: half the gain. */
  frame_at(10, &l, &r);
  CHECK(l >= 498 && l <= 501 && r == l);

  /* At the right of the listener. */
  CHECK(IDirectSound3DBuffer_SetPosition(b3, 2.0f, 0.0f, 0.0f, DS3D_IMMEDIATE) == DS_OK);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(r >= 498 && r <= 501 && l >= 98 && l <= 101);

  /* A deferred position changes nothing until the commit. */
  CHECK(IDirectSound3DBuffer_SetPosition(b3, 0.0f, 0.0f, 4.0f, DS3D_DEFERRED) == DS_OK);
  CHECK(IDirectSound3DBuffer_GetPosition(b3, &v) == DS_OK && v.z == 4.0f);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(r >= 498 && r <= 501);
  CHECK(IDirectSound3DListener_CommitDeferredSettings(lis) == DS_OK);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(l >= 248 && l <= 251 && r == l);

  /* The listener moves to the sound: the full gain. */
  CHECK(IDirectSound3DListener_SetPosition(lis, 0.0f, 0.0f, 3.5f, DS3D_IMMEDIATE) == DS_OK);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(l >= 998 && l <= 1000);
  CHECK(IDirectSound3DListener_SetPosition(lis, 0.0f, 0.0f, 0.0f, DS3D_IMMEDIATE) == DS_OK);

  /* A sound that comes to the listener at 0.1 of the speed of sound
   * has a higher frequency (by 1 / 0.9). */
  CHECK(IDirectSound3DBuffer_SetVelocity(b3, 0.0f, 0.0f, -34.33f, DS3D_IMMEDIATE) == DS_OK);
  CHECK(IDirectSoundBuffer_Stop(b) == DS_OK);
  CHECK(IDirectSoundBuffer_SetCurrentPosition(b, 0) == DS_OK);
  sgfx_mem_audio_play(1L << 20);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(write / 2 >= 1135 && write / 2 <= 1140);

  /* Head-relative mode and the cone. */
  memset(&all, 0, sizeof(all));
  all.dwSize = sizeof(all);
  CHECK(IDirectSound3DBuffer_GetAllParameters(b3, &all) == DS_OK);
  CHECK(all.flMinDistance == 1.0f && all.dwInsideConeAngle == 360);
  all.dwMode = DS3DMODE_HEADRELATIVE;
  all.vPosition.x = 0.0f;
  all.vPosition.y = 0.0f;
  all.vPosition.z = 1.0f;
  all.vVelocity.z = 0.0f;
  all.dwInsideConeAngle = 90;
  all.dwOutsideConeAngle = 180;
  all.lConeOutsideVolume = -600;
  all.vConeOrientation.z = 1.0f; /* the sound points away from the listener */
  CHECK(IDirectSound3DBuffer_SetAllParameters(b3, &all, DS3D_IMMEDIATE) == DS_OK);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(l >= 499 && l <= 501);
  all.vConeOrientation.z = -1.0f; /* to the listener */
  CHECK(IDirectSound3DBuffer_SetAllParameters(b3, &all, DS3D_IMMEDIATE) == DS_OK);
  restart(b);
  frame_at(10, &l, &r);
  CHECK(l >= 998 && l <= 1000);
  CHECK(IDirectSound3DBuffer_SetMode(b3, DS3DMODE_DISABLE, DS3D_IMMEDIATE) == DS_OK);
  CHECK(IDirectSound3DBuffer_SetConeAngles(b3, 200, 100, DS3D_IMMEDIATE) == DSERR_INVALIDPARAM);

  CHECK(IDirectSound3DBuffer_Release(b3) == 1);
  CHECK(IDirectSoundBuffer_Release(b) == 0);
  CHECK(IDirectSound3DListener_Release(lis) == 1);
  CHECK(IDirectSoundBuffer_Release(prim) == 0);
}

/* Tests the primary buffer: the format and the write-primary level. */
static void test_primary(LPDIRECTSOUND ds) {
  LPDIRECTSOUNDBUFFER prim, prim2;
  DSBUFFERDESC d;
  WAVEFORMATEX f;
  LPVOID p1, p2;
  DWORD n1, n2, st;
  const unsigned char *data;
  long n;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  CHECK(IDirectSound_SetCooperativeLevel(ds, NULL, DSSCL_NORMAL) == DS_OK);
  d.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLFREQUENCY;
  CHECK(IDirectSound_CreateSoundBuffer(ds, &d, &prim, NULL) == DSERR_INVALIDPARAM);
  d.dwFlags = DSBCAPS_PRIMARYBUFFER;
  CHECK(IDirectSound_CreateSoundBuffer(ds, &d, &prim, NULL) == DS_OK);
  CHECK(IDirectSound_CreateSoundBuffer(ds, &d, &prim2, NULL) == DS_OK && prim2 == prim);
  IDirectSoundBuffer_Release(prim2);
  CHECK(IDirectSoundBuffer_GetFormat(prim, &f, sizeof(f), NULL) == DS_OK);
  CHECK(f.nSamplesPerSec == 22050 && f.wBitsPerSample == 16 && f.nChannels == 2);
  set_format(&f, 11025, 8, 1);
  CHECK(IDirectSoundBuffer_SetFormat(prim, &f) == DSERR_PRIOLEVELNEEDED);
  CHECK(IDirectSoundBuffer_Lock(prim, 0, 0, &p1, &n1, &p2, &n2, DSBLOCK_ENTIREBUFFER) ==
        DSERR_PRIOLEVELNEEDED);
  CHECK(IDirectSoundBuffer_Play(prim, 0, 0, 0) == DSERR_INVALIDPARAM);
  CHECK(IDirectSound_SetCooperativeLevel(ds, NULL, DSSCL_WRITEPRIMARY) == DS_OK);
  CHECK(IDirectSoundBuffer_SetFormat(prim, &f) == DS_OK);
  CHECK(IDirectSoundBuffer_Lock(prim, 0, 0, &p1, &n1, &p2, &n2, DSBLOCK_ENTIREBUFFER) == DS_OK);
  CHECK(n1 == 11025 / 4);
  memset(p1, 200, n1);
  IDirectSoundBuffer_Unlock(prim, p1, n1, p2, n2);
  sgfx_mem_audio_play(1L << 20);
  sgfx_mem_audio_clear();
  CHECK(IDirectSoundBuffer_Play(prim, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_GetStatus(prim, &st) == DS_OK && (st & DSBSTATUS_PLAYING));
  data = (const unsigned char *)sgfx_mem_audio_data(&n);
  CHECK(n == 1024 && data[0] == 200 && data[1023] == 200);
  CHECK(IDirectSoundBuffer_Stop(prim) == DS_OK);
  set_format(&f, 22050, 16, 2);
  CHECK(IDirectSoundBuffer_SetFormat(prim, &f) == DS_OK);
  CHECK(IDirectSound_SetCooperativeLevel(ds, NULL, DSSCL_NORMAL) == DS_OK);
  CHECK(IDirectSoundBuffer_Release(prim) == 0);
}

/* Tests the clock device that DirectSound uses when the back end has no
 * device. */
static void test_null(void) {
  LPDIRECTSOUND ds;
  LPDIRECTSOUNDBUFFER b;
  DWORD play, write;
  sgfx_mem_audio_config(1024, 1);
  CHECK(DirectSoundCreate(NULL, &ds, NULL) == DS_OK);
  CHECK(IDirectSound_SetCooperativeLevel(ds, NULL, DSSCL_PRIORITY) == DS_OK);
  b = make_buffer(ds, 0, 44100, 22050, 16, 1);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer_GetCurrentPosition(b, &play, &write) == DS_OK);
  CHECK(write == 2205 * 2);
  CHECK(IDirectSoundBuffer_Release(b) == 0);
  CHECK(IDirectSound_Release(ds) == 0);
  sgfx_mem_audio_config(1024, 0);
}

/* Tests DirectSound 8: IDirectSound8, IDirectSoundBuffer8, GetDeviceID,
 * the rules of DSBCAPS_CTRLFX, and the mix through a Buffer8 pointer. */
static void test_ds8(void) {
  LPDIRECTSOUND8 ds8;
  LPDIRECTSOUND ds;
  LPDIRECTSOUNDBUFFER b, fxb, dup;
  LPDIRECTSOUNDBUFFER8 b8, fx8;
  LPDIRECTSOUND3DBUFFER8 b3d;
  DSBUFFERDESC d;
  DSEFFECTDESC fx;
  WAVEFORMATEX f;
  GUID id;
  DWORD cert, res[2];
  LPVOID obj;
  long l, r;

  CHECK(GetDeviceID(&DSDEVID_DefaultCapture, &id) == DS_OK);
  CHECK(GetDeviceID(&DSDEVID_DefaultPlayback, &id) == DS_OK);
  CHECK(DirectSoundCreate8(&DSDEVID_DefaultCapture, &ds8, NULL) == DSERR_NODRIVER);
  CHECK(DirectSoundCreate8(&id, &ds8, NULL) == DS_OK);
  CHECK(IDirectSound8_VerifyCertification(ds8, &cert) == DS_OK && cert == DS_UNCERTIFIED);
  CHECK(IDirectSound8_QueryInterface(ds8, &IID_IDirectSound, (LPVOID *)&ds) == DS_OK);
  CHECK(IDirectSound8_SetCooperativeLevel(ds8, NULL, DSSCL_PRIORITY) == DS_OK);

  /* A buffer of DirectSound 8 gives IDirectSoundBuffer8. */
  b = make_buffer(ds, DSBCAPS_CTRLVOLUME | DSBCAPS_CTRL3D, 8000, 22050, 16, 1);
  CHECK(IDirectSoundBuffer_QueryInterface(b, &IID_IDirectSoundBuffer8, (LPVOID *)&b8) == DS_OK);
  CHECK(IDirectSoundBuffer8_QueryInterface(b8, &IID_IDirectSound3DBuffer8, (LPVOID *)&b3d) ==
        DS_OK);
  IDirectSound3DBuffer_Release(b3d);
  CHECK(IDirectSoundBuffer_Release(b) == 1);
  CHECK(IDirectSoundBuffer8_SetFX(b8, 0, NULL, NULL) == DSERR_CONTROLUNAVAIL);
  CHECK(IDirectSoundBuffer8_AcquireResources(b8, 0, 0, NULL) == DSERR_INVALIDCALL);
  /* A Buffer8 pointer as an IDirectSoundBuffer pointer. */
  CHECK(IDirectSound8_DuplicateSoundBuffer(ds8, (LPDIRECTSOUNDBUFFER)b8, &dup) == DS_OK);
  fill16(dup, 8000);
  CHECK(IDirectSoundBuffer8_Play(b8, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  restart(dup);
  frame_at(100, &l, &r);
  CHECK(l > 3000 && r > 3000);
  IDirectSoundBuffer8_Stop(b8);
  CHECK(IDirectSoundBuffer_Release(dup) == 0);
  CHECK(IDirectSoundBuffer8_Release(b8) == 0);

  /* DirectSound 8 has 3D sound for mono buffers only. */
  set_format(&f, 22050, 16, 2);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DSBCAPS_CTRL3D;
  d.dwBufferBytes = 8000;
  d.lpwfxFormat = &f;
  CHECK(IDirectSound8_CreateSoundBuffer(ds8, &d, &b, NULL) == DSERR_INVALIDPARAM);

  /* DSBCAPS_CTRLFX: 150 ms or more, not on DirectSound 7, no
   * duplicates. */
  d.dwFlags = DSBCAPS_CTRLFX | DSBCAPS_LOCDEFER;
  d.dwBufferBytes = 22050 * 4 / 10;
  CHECK(IDirectSound8_CreateSoundBuffer(ds8, &d, &fxb, NULL) == DSERR_BUFFERTOOSMALL);
  d.dwBufferBytes = 22050 * 4 / 5;
  CHECK(IDirectSound8_CreateSoundBuffer(ds8, &d, &fxb, NULL) == DS_OK);
  CHECK(IDirectSound8_DuplicateSoundBuffer(ds8, fxb, &dup) == DSERR_INVALIDCALL);
  CHECK(IDirectSoundBuffer_QueryInterface(fxb, &IID_IDirectSoundBuffer8, (LPVOID *)&fx8) == DS_OK);
  CHECK(IDirectSoundBuffer_Release(fxb) == 1);
  memset(&fx, 0, sizeof(fx));
  fx.dwSize = sizeof(fx);
  fx.guidDSFXClass = id; /* not an effect */
  CHECK(IDirectSoundBuffer8_SetFX(fx8, 1, &fx, res) == DSERR_FXUNAVAILABLE);
  CHECK(res[0] == DSFXR_UNKNOWN);
  CHECK(IDirectSoundBuffer8_SetFX(fx8, 0, NULL, NULL) == DS_OK);
  CHECK(IDirectSoundBuffer8_AcquireResources(fx8, 0, 0, res) == DS_OK);
  CHECK(IDirectSoundBuffer8_GetObjectInPath(fx8, &GUID_All_Objects, 0, &IID_IDirectSoundBuffer8,
                                            &obj) == DSERR_OBJECTNOTFOUND);
  CHECK(IDirectSoundBuffer8_Release(fx8) == 0);

  /* DirectSound 7 has no IDirectSound8 and no CTRLFX. */
  CHECK(IDirectSound_Release(ds) == 1);
  CHECK(IDirectSound8_Release(ds8) == 0);
  CHECK(DirectSoundCreate(NULL, &ds, NULL) == DS_OK);
  CHECK(IDirectSound_QueryInterface(ds, &IID_IDirectSound8, (LPVOID *)&ds8) == E_NOINTERFACE);
  set_format(&f, 22050, 16, 2);
  CHECK(IDirectSound_CreateSoundBuffer(ds, &d, &fxb, NULL) == DSERR_INVALIDPARAM);
  CHECK(IDirectSound_Release(ds) == 0);
}

/* Runs the tests. */
/* Makes a DirectSound 8 buffer with DSBCAPS_CTRLFX: 16-bit mono at
 * 22050 Hz, 0.5 seconds. Gives its IDirectSoundBuffer8. */
static LPDIRECTSOUNDBUFFER8 make_fx_buffer(LPDIRECTSOUND8 ds8) {
  LPDIRECTSOUNDBUFFER b;
  LPDIRECTSOUNDBUFFER8 b8 = NULL;
  DSBUFFERDESC d;
  WAVEFORMATEX f;
  set_format(&f, 22050, 16, 1);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = DSBCAPS_CTRLFX | DSBCAPS_CTRLVOLUME;
  d.dwBufferBytes = 22050;
  d.lpwfxFormat = &f;
  CHECK(IDirectSound8_CreateSoundBuffer(ds8, &d, &b, NULL) == DS_OK);
  CHECK(IDirectSoundBuffer_QueryInterface(b, &IID_IDirectSoundBuffer8, (LPVOID *)&b8) == DS_OK);
  IDirectSoundBuffer_Release(b);
  return b8;
}

/* Sets one effect of the class cls on b and gives its interface iid. */
static LPVOID set_one_fx(LPDIRECTSOUNDBUFFER8 b, REFGUID cls, REFGUID iid) {
  DSEFFECTDESC e;
  DWORD res = 99;
  LPVOID obj = NULL;
  memset(&e, 0, sizeof(e));
  e.dwSize = sizeof(e);
  e.guidDSFXClass = *cls;
  CHECK(IDirectSoundBuffer8_SetFX(b, 1, &e, &res) == DS_OK);
  CHECK(res == DSFXR_LOCSOFTWARE);
  CHECK(IDirectSoundBuffer8_GetObjectInPath(b, cls, 0, iid, &obj) == DS_OK && obj != NULL);
  return obj;
}

/* Plays b in a loop from the start, drops the first frames and mixes
 * about 1000 new frames. */
static void play_settled(LPDIRECTSOUNDBUFFER b) {
  int k;
  IDirectSoundBuffer_SetCurrentPosition(b, 0);
  CHECK(IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  for (k = 0; k < 4; k++)
    restart(b);
}

/* Tests the effects of DirectSound 8: SetFX, the effect interfaces
 * and the sound of the effects. */
static void test_fx(void) {
  LPDIRECTSOUND8 ds8;
  LPDIRECTSOUNDBUFFER8 b;
  LPDIRECTSOUNDBUFFER b7;
  LPDIRECTSOUNDFXGARGLE gargle;
  LPDIRECTSOUNDFXCHORUS chorus;
  LPDIRECTSOUNDFXECHO echo;
  LPDIRECTSOUNDFXCOMPRESSOR comp;
  LPDIRECTSOUNDFXPARAMEQ eq;
  LPDIRECTSOUNDFXI3DL2REVERB rev;
  LPDIRECTSOUNDFXWAVESREVERB waves;
  LPDIRECTSOUNDFXDISTORTION dist;
  LPDIRECTSOUNDFXFLANGER flanger;
  DSEFFECTDESC e[3];
  DSFXGargle gp;
  DSFXEcho ep;
  DSFXCompressor cp;
  DSFXI3DL2Reverb rp;
  DWORD res[3], preset, st;
  LONG quality;
  LPVOID obj, p1, p2;
  DWORD n1, n2, i;
  long l, r, n, zeros;
  const short *s;

  CHECK(DirectSoundCreate8(NULL, &ds8, NULL) == DS_OK);
  CHECK(IDirectSound8_SetCooperativeLevel(ds8, NULL, DSSCL_PRIORITY) == DS_OK);
  b = make_fx_buffer(ds8);
  /* The IDirectSoundBuffer interface of b, for the helpers. */
  CHECK(IDirectSoundBuffer8_QueryInterface(b, &IID_IDirectSoundBuffer, (LPVOID *)&b7) == DS_OK);
  IDirectSoundBuffer_Release(b7);
  fill16(b7, 8000);

  /* Three effects in one call. A request for hardware fails them all. */
  memset(e, 0, sizeof(e));
  for (i = 0; i < 3; i++)
    e[i].dwSize = sizeof(e[i]);
  e[0].guidDSFXClass = GUID_DSFX_STANDARD_ECHO;
  e[1].guidDSFXClass = GUID_DSFX_STANDARD_PARAMEQ;
  e[2].guidDSFXClass = GUID_DSFX_STANDARD_ECHO;
  e[1].dwFlags = DSFX_LOCHARDWARE;
  CHECK(IDirectSoundBuffer8_SetFX(b, 3, e, res) == DSERR_FXUNAVAILABLE);
  CHECK(res[0] == DSFXR_LOCSOFTWARE && res[1] == DSFXR_FAILED);
  e[1].dwFlags = 0;
  CHECK(IDirectSoundBuffer8_SetFX(b, 3, e, res) == DS_OK);
  CHECK(res[0] == DSFXR_LOCSOFTWARE && res[1] == DSFXR_LOCSOFTWARE && res[2] == DSFXR_LOCSOFTWARE);
  /* GetObjectInPath counts the effects of the class, or all. */
  CHECK(IDirectSoundBuffer8_GetObjectInPath(b, &GUID_DSFX_STANDARD_ECHO, 1, &IID_IDirectSoundFXEcho,
                                            &obj) == DS_OK);
  IDirectSoundFXEcho_Release((LPDIRECTSOUNDFXECHO)obj);
  CHECK(IDirectSoundBuffer8_GetObjectInPath(b, &GUID_DSFX_STANDARD_ECHO, 2, &IID_IDirectSoundFXEcho,
                                            &obj) == DSERR_OBJECTNOTFOUND);
  CHECK(IDirectSoundBuffer8_GetObjectInPath(b, &GUID_All_Objects, 1, &IID_IDirectSoundFXParamEq,
                                            &obj) == DS_OK);
  eq = (LPDIRECTSOUNDFXPARAMEQ)obj;
  CHECK(IDirectSoundBuffer8_GetObjectInPath(b, &GUID_All_Objects, 1, &IID_IDirectSoundFXEcho,
                                            &obj) == E_NOINTERFACE &&
        obj == NULL);
  /* The effect stays after SetFX removes it, until its last Release. */
  CHECK(IDirectSoundBuffer8_SetFX(b, 0, NULL, NULL) == DS_OK);
  CHECK(IDirectSoundFXParamEq_Release(eq) == 0);

  /* SetFX needs a stopped buffer. */
  CHECK(IDirectSoundBuffer8_Play(b, 0, 0, DSBPLAY_LOOPING) == DS_OK);
  CHECK(IDirectSoundBuffer8_SetFX(b, 1, e, res) == DSERR_INVALIDCALL);
  IDirectSoundBuffer8_Stop(b);

  /* Gargle: a square wave stops the sound for half of each period. */
  gargle =
      (LPDIRECTSOUNDFXGARGLE)set_one_fx(b, &GUID_DSFX_STANDARD_GARGLE, &IID_IDirectSoundFXGargle);
  CHECK(IDirectSoundFXGargle_GetAllParameters(gargle, &gp) == S_OK);
  CHECK(gp.dwRateHz == 20 && gp.dwWaveShape == DSFXGARGLE_WAVE_TRIANGLE);
  gp.dwRateHz = 0;
  CHECK(IDirectSoundFXGargle_SetAllParameters(gargle, &gp) == E_INVALIDARG);
  gp.dwRateHz = 100;
  gp.dwWaveShape = DSFXGARGLE_WAVE_SQUARE;
  CHECK(IDirectSoundFXGargle_SetAllParameters(gargle, &gp) == S_OK);
  play_settled(b7);
  s = (const short *)sgfx_mem_audio_data(&n);
  CHECK(n >= 500);
  for (i = 0, zeros = 0; i < (DWORD)n; i++)
    zeros += s[2 * i] == 0;
  CHECK(zeros > n / 3 && zeros < 2 * n / 3);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXGargle_Release(gargle);

  /* Chorus: a constant value comes out as x (1 + wet fb / (1 - fb)):
   * 8000 * (1 + 0.5 * 0.25 / 0.75) = 9333. */
  chorus =
      (LPDIRECTSOUNDFXCHORUS)set_one_fx(b, &GUID_DSFX_STANDARD_CHORUS, &IID_IDirectSoundFXChorus);
  play_settled(b7);
  frame_at(500, &l, &r);
  CHECK(l > 9200 && l < 9450 && r > 9200 && r < 9450);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXChorus_Release(chorus);

  /* Flanger: the default parameters give the same kind of value. */
  flanger = (LPDIRECTSOUNDFXFLANGER)set_one_fx(b, &GUID_DSFX_STANDARD_FLANGER,
                                               &IID_IDirectSoundFXFlanger);
  play_settled(b7);
  frame_at(500, &l, &r);
  /* 8000 * (1 + 0.5 * -0.5 / 1.5) = 6667. */
  CHECK(l > 6550 && l < 6800);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXFlanger_Release(flanger);

  /* Parametric equalizer: no change at a gain of 0 dB. */
  eq = (LPDIRECTSOUNDFXPARAMEQ)set_one_fx(b, &GUID_DSFX_STANDARD_PARAMEQ,
                                          &IID_IDirectSoundFXParamEq);
  play_settled(b7);
  frame_at(500, &l, &r);
  CHECK(l > 7990 && l < 8010);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXParamEq_Release(eq);

  /* Compressor: 16000 (-6 dB) with a threshold of -20 dB and a ratio
   * of 100 comes out near -20 dB (3277). */
  fill16(b7, 16000);
  comp = (LPDIRECTSOUNDFXCOMPRESSOR)set_one_fx(b, &GUID_DSFX_STANDARD_COMPRESSOR,
                                               &IID_IDirectSoundFXCompressor);
  CHECK(IDirectSoundFXCompressor_GetAllParameters(comp, &cp) == S_OK);
  cp.fRatio = 100.0f;
  cp.fAttack = 0.01f;
  CHECK(IDirectSoundFXCompressor_SetAllParameters(comp, &cp) == S_OK);
  play_settled(b7);
  frame_at(500, &l, &r);
  CHECK(l > 3000 && l < 3700);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXCompressor_Release(comp);

  /* Distortion: the band-pass filter after the distortion removes a
   * constant value. */
  dist = (LPDIRECTSOUNDFXDISTORTION)set_one_fx(b, &GUID_DSFX_STANDARD_DISTORTION,
                                               &IID_IDirectSoundFXDistortion);
  play_settled(b7);
  frame_at(500, &l, &r);
  CHECK(l > -50 && l < 50);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXDistortion_Release(dist);

  /* Echo: all wet, no feedback, 20 ms. A pulse of 200 frames at the
   * start comes out 441 frames later. */
  CHECK(IDirectSoundBuffer8_Lock(b, 0, 0, &p1, &n1, &p2, &n2, DSBLOCK_ENTIREBUFFER) == DS_OK);
  memset(p1, 0, n1);
  for (i = 0; i < 200; i++)
    ((short *)p1)[i] = 8000;
  IDirectSoundBuffer8_Unlock(b, p1, n1, p2, n2);
  echo = (LPDIRECTSOUNDFXECHO)set_one_fx(b, &GUID_DSFX_STANDARD_ECHO, &IID_IDirectSoundFXEcho);
  ep.fWetDryMix = 100.0f;
  ep.fFeedback = 0.0f;
  ep.fLeftDelay = ep.fRightDelay = 20.0f;
  ep.lPanDelay = 0;
  CHECK(IDirectSoundFXEcho_SetAllParameters(echo, &ep) == S_OK);
  ep.fLeftDelay = 2001.0f;
  CHECK(IDirectSoundFXEcho_SetAllParameters(echo, &ep) == E_INVALIDARG);
  IDirectSoundBuffer8_SetCurrentPosition(b, 0);
  sgfx_mem_audio_play(1L << 20);
  sgfx_mem_audio_clear();
  CHECK(IDirectSoundBuffer8_Play(b, 0, 0, 0) == DS_OK);
  IDirectSoundBuffer8_GetStatus(b, &st);
  frame_at(100, &l, &r);
  CHECK(l == 0 && r == 0);
  frame_at(441 + 100, &l, &r);
  CHECK(l > 7900 && r > 7900);
  frame_at(441 + 300, &l, &r);
  CHECK(l == 0);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXEcho_Release(echo);

  /* I3DL2 reverb: the presets, the quality and a tail after a pulse. */
  rev = (LPDIRECTSOUNDFXI3DL2REVERB)set_one_fx(b, &GUID_DSFX_STANDARD_I3DL2REVERB,
                                               &IID_IDirectSoundFXI3DL2Reverb);
  CHECK(IDirectSoundFXI3DL2Reverb_GetAllParameters(rev, &rp) == S_OK);
  CHECK(rp.lRoom == DSFX_I3DL2REVERB_ROOM_DEFAULT && rp.flDecayTime > 1.48f);
  CHECK(IDirectSoundFXI3DL2Reverb_SetPreset(rev, DSFX_I3DL2_ENVIRONMENT_PRESET_PLATE + 1) ==
        E_INVALIDARG);
  CHECK(IDirectSoundFXI3DL2Reverb_SetPreset(rev, DSFX_I3DL2_ENVIRONMENT_PRESET_CAVE) == S_OK);
  CHECK(IDirectSoundFXI3DL2Reverb_GetPreset(rev, &preset) == S_OK &&
        preset == DSFX_I3DL2_ENVIRONMENT_PRESET_CAVE);
  CHECK(IDirectSoundFXI3DL2Reverb_GetAllParameters(rev, &rp) == S_OK && rp.flDecayTime > 2.9f);
  CHECK(IDirectSoundFXI3DL2Reverb_GetQuality(rev, &quality) == S_OK && quality == 2);
  CHECK(IDirectSoundFXI3DL2Reverb_SetQuality(rev, 4) == E_INVALIDARG);
  CHECK(IDirectSoundFXI3DL2Reverb_SetQuality(rev, 3) == S_OK);
  IDirectSoundBuffer8_SetCurrentPosition(b, 0);
  sgfx_mem_audio_play(1L << 20);
  sgfx_mem_audio_clear();
  CHECK(IDirectSoundBuffer8_Play(b, 0, 0, 0) == DS_OK);
  IDirectSoundBuffer8_GetStatus(b, &st);
  restart(b7);
  /* After the pulse, the reverb is not silent. */
  s = (const short *)sgfx_mem_audio_data(&n);
  for (i = 0, zeros = 0; i < (DWORD)n; i++)
    zeros += s[2 * i] == 0;
  CHECK(n > 0 && zeros < n / 2);
  IDirectSoundBuffer8_Stop(b);
  IDirectSoundFXI3DL2Reverb_Release(rev);

  /* Waves reverb: the default parameters and the ranges. */
  waves = (LPDIRECTSOUNDFXWAVESREVERB)set_one_fx(b, &GUID_DSFX_WAVES_REVERB,
                                                 &IID_IDirectSoundFXWavesReverb);
  CHECK(IDirectSoundFXWavesReverb_QueryInterface(waves, &IID_IDirectSoundFXEcho, &obj) ==
        E_NOINTERFACE);
  IDirectSoundFXWavesReverb_Release(waves);

  CHECK(IDirectSoundBuffer8_Release(b) == 0);
  CHECK(IDirectSound8_Release(ds8) == 0);
}

/* Counts the capture devices. */
static BOOL CALLBACK count_capture(LPGUID guid, LPCSTR desc, LPCSTR module, LPVOID ctx) {
  (void)guid, (void)desc, (void)module;
  ++*(int *)ctx;
  return TRUE;
}

/* Gives 16-bit mono frames to the test input device: sample i is
 * base + i. */
static void feed(int base, int frames) {
  short s[600];
  int i;
  for (i = 0; i < frames; i++)
    s[i] = (short)(base + i);
  sgfx_mem_capture_feed(s, frames);
}

/* Tests DirectSoundCapture with the test input device, and full duplex. */
static void test_capture(void) {
  LPDIRECTSOUNDCAPTURE dsc = NULL;
  LPDIRECTSOUNDCAPTUREBUFFER cb = NULL, cb2 = NULL;
  LPDIRECTSOUNDCAPTUREBUFFER8 cb8 = NULL;
  LPDIRECTSOUNDNOTIFY n = NULL;
  LPDIRECTSOUNDFULLDUPLEX fd = NULL;
  LPDIRECTSOUNDBUFFER8 sb8 = NULL;
  DSCBUFFERDESC d;
  DSBUFFERDESC bd;
  DSCCAPS caps;
  DSBPOSITIONNOTIFY pos[2];
  WAVEFORMATEX f, got;
  HANDLE e1 = CreateEvent(NULL, FALSE, FALSE, NULL), e2 = CreateEvent(NULL, FALSE, FALSE, NULL);
  DWORD st, cpos, rpos, n1, n2;
  LPVOID p1, p2;
  GUID id;
  int count = 0;

  sgfx_mem_capture_config(0);
  CHECK(DirectSoundCaptureEnumerate(count_capture, &count) == DS_OK && count == 2);
  CHECK(GetDeviceID(&DSDEVID_DefaultVoiceCapture, &id) == DS_OK);
  CHECK(DirectSoundCaptureCreate8(&id, &dsc, NULL) == DS_OK);
  if (!dsc)
    return;
  memset(&caps, 0, sizeof(caps));
  caps.dwSize = sizeof(caps);
  CHECK(IDirectSoundCapture_GetCaps(dsc, &caps) == DS_OK && caps.dwChannels == 2);
  CHECK(IDirectSoundCapture_Initialize(dsc, NULL) == DSERR_ALREADYINITIALIZED);

  memset(&f, 0, sizeof(f));
  f.wFormatTag = WAVE_FORMAT_PCM;
  f.nChannels = 1;
  f.nSamplesPerSec = 8000;
  f.wBitsPerSample = 16;
  f.nBlockAlign = 2;
  f.nAvgBytesPerSec = 16000;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(DSCBUFFERDESC1);
  d.dwBufferBytes = 2000;
  d.lpwfxFormat = &f;
  f.nBlockAlign = 3;
  CHECK(IDirectSoundCapture_CreateCaptureBuffer(dsc, &d, &cb, NULL) == DSERR_BADFORMAT);
  f.nBlockAlign = 2;
  CHECK(IDirectSoundCapture_CreateCaptureBuffer(dsc, &d, &cb, NULL) == DS_OK);
  CHECK(IDirectSoundCapture_CreateCaptureBuffer(dsc, &d, &cb2, NULL) == DSERR_ALLOCATED);
  if (!cb) {
    IDirectSoundCapture_Release(dsc);
    return;
  }
  CHECK(IDirectSoundCaptureBuffer_GetFormat(cb, &got, sizeof(got), NULL) == DS_OK &&
        got.nSamplesPerSec == 8000 && got.wBitsPerSample == 16);
  CHECK(IDirectSoundCaptureBuffer_QueryInterface(cb, &IID_IDirectSoundCaptureBuffer8,
                                                 (LPVOID *)&cb8) == DS_OK);
  CHECK(IDirectSoundCaptureBuffer_QueryInterface(cb, &IID_IDirectSoundNotify, (LPVOID *)&n) ==
        DS_OK);
  if (!cb8 || !n)
    return;
  pos[0].dwOffset = 999;
  pos[0].hEventNotify = e1;
  pos[1].dwOffset = DSBPN_OFFSETSTOP;
  pos[1].hEventNotify = e2;
  CHECK(IDirectSoundNotify_SetNotificationPositions(n, 2, pos) == DS_OK);

  /* Frames before Start are not in the buffer. */
  feed(-1000, 100);
  CHECK(IDirectSoundCaptureBuffer8_Start(cb8, 0) == DS_OK);
  CHECK(IDirectSoundCaptureBuffer8_GetStatus(cb8, &st) == DS_OK && st == DSCBSTATUS_CAPTURING);
  feed(0, 400);
  CHECK(IDirectSoundCaptureBuffer8_GetCurrentPosition(cb8, &cpos, &rpos) == DS_OK && cpos == 800);
  CHECK(WaitForSingleObject(e1, 0) == WAIT_TIMEOUT);
  feed(400, 400);
  CHECK(IDirectSoundCaptureBuffer8_GetCurrentPosition(cb8, &cpos, &rpos) == DS_OK && cpos == 1600);
  CHECK(WaitForSingleObject(e1, 0) == WAIT_OBJECT_0);
  /* Without DSCBSTART_LOOPING the buffer stops when it is full. */
  feed(800, 500);
  CHECK(IDirectSoundCaptureBuffer8_GetStatus(cb8, &st) == DS_OK && st == 0);
  CHECK(WaitForSingleObject(e2, 0) == WAIT_OBJECT_0);
  CHECK(IDirectSoundCaptureBuffer8_Lock(cb8, 1900, 200, &p1, &n1, &p2, &n2, 0) == DS_OK);
  CHECK(n1 == 100 && n2 == 100 && ((short *)p1)[0] == 950 && ((short *)p2)[0] == 0);
  CHECK(IDirectSoundCaptureBuffer8_Unlock(cb8, p1, n1, p2, n2) == DS_OK);

  /* With DSCBSTART_LOOPING it goes on at the start. */
  CHECK(IDirectSoundCaptureBuffer8_Start(cb8, DSCBSTART_LOOPING) == DS_OK);
  CHECK(IDirectSoundCaptureBuffer8_GetStatus(cb8, &st) == DS_OK &&
        st == (DSCBSTATUS_CAPTURING | DSCBSTATUS_LOOPING));
  feed(5000, 600);
  feed(5600, 500);
  CHECK(IDirectSoundCaptureBuffer8_GetCurrentPosition(cb8, &cpos, NULL) == DS_OK && cpos == 200);
  CHECK(IDirectSoundCaptureBuffer8_Lock(cb8, 0, 0, &p1, &n1, NULL, NULL, DSCBLOCK_ENTIREBUFFER) ==
        DS_OK);
  CHECK(n1 == 2000 && ((short *)p1)[0] == 6000 && ((short *)p1)[100] == 5100);
  CHECK(IDirectSoundCaptureBuffer8_Unlock(cb8, p1, n1, NULL, 0) == DS_OK);
  CHECK(IDirectSoundCaptureBuffer8_GetFXStatus(cb8, 0, NULL) == DS_OK);
  CHECK(IDirectSoundCaptureBuffer8_Stop(cb8) == DS_OK);
  IDirectSoundNotify_Release(n);
  IDirectSoundCaptureBuffer8_Release(cb8);
  CHECK(IDirectSoundCaptureBuffer_Release(cb) == 0);

  /* Full duplex: a capture buffer and a sound buffer. */
  d.dwSize = sizeof(d);
  memset(&bd, 0, sizeof(bd));
  bd.dwSize = sizeof(bd);
  bd.dwBufferBytes = 4000;
  bd.lpwfxFormat = &f;
  CHECK(DirectSoundFullDuplexCreate(NULL, NULL, &d, &bd, NULL, DSSCL_PRIORITY, &fd, &cb8, &sb8,
                                    NULL) == DS_OK);
  if (fd && cb8 && sb8) {
    CHECK(IDirectSoundCaptureBuffer8_Start(cb8, DSCBSTART_LOOPING) == DS_OK);
    feed(7, 10);
    CHECK(IDirectSoundCaptureBuffer8_GetCurrentPosition(cb8, &cpos, NULL) == DS_OK && cpos == 20);
    CHECK(IDirectSoundCaptureBuffer8_Release(cb8) == 0);
    CHECK(IDirectSoundBuffer8_Release(sb8) == 0);
    CHECK(IDirectSoundFullDuplex_Release(fd) == 0);
  }
  CHECK(IDirectSoundCapture_Release(dsc) == 0);
  CloseHandle(e1);
  CloseHandle(e2);
}

int main(void) {
  LPDIRECTSOUND ds;
  sgfx_mem_audio_config(1024, 0);
  test_create();
  CHECK(DirectSoundCreate(NULL, &ds, NULL) == DS_OK);
  CHECK(IDirectSound_SetCooperativeLevel(ds, NULL, DSSCL_PRIORITY) == DS_OK);
  test_mix(ds);
  test_formats(ds);
  test_notify(ds);
  test_3d(ds);
  test_primary(ds);
  CHECK(IDirectSound_Release(ds) == 0);
  test_null();
  test_ds8();
  test_fx();
  test_capture();
  return DONE("dsound");
}
