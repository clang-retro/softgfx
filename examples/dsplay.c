/* dsplay.c - a DirectSound example for all the platforms of softgfx.
 *
 * It plays two sounds: a tone in a 3D buffer that goes around the
 * listener (with the Doppler effect), and a melody that the example
 * writes into a streaming buffer in front of the play cursor. The
 * window shows the path of the tone, the listener, and the play cursor
 * of each buffer. Push a key or close the window to stop.
 *
 *   dsplay [frames]
 *
 * With frames, it stops after that number of frames and writes
 * "dsplay: N frames" (for the tests).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ddraw.h>
#include <dsound.h>
#include <softgfx.h>

#define W 320
#define H 200
#define RATE 22050L
#define TONE_FRAMES RATE                     /* 1 second */
#define STREAM_BYTES (RATE / 2 * 4)          /* 0.5 second of 16-bit stereo */
#define AHEAD_BYTES (STREAM_BYTES / 16 * 12) /* 3/4 of the buffer, whole frames */
#define PATH_POINTS 64
#define RADIUS 3.0f

/* The colors of the palette. */
#define C_BACK 0
#define C_PATH 1
#define C_SOUND 2
#define C_LISTENER 3
#define C_BAR 4
#define C_CURSOR 5

/* The frequencies of the notes of the melody (Hz). */
static const int melody[8] = {262, 330, 392, 523, 392, 330, 294, 247};

/* Writes a message and gives 1, for a failed call. */
static int fail(const char *what, HRESULT hr) {
  printf("dsplay: %s failed (0x%08lx)\n", what, (unsigned long)hr);
  return 1;
}

/* Fills a rectangle of the locked surface desc with color c. */
static void fill(const DDSURFACEDESC *desc, int x, int y, int w, int h, int c) {
  int i;
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (x + w > W)
    w = W - x;
  if (y + h > H)
    h = H - y;
  for (i = 0; i < h; i++)
    memset((unsigned char *)desc->lpSurface + (long)(y + i) * desc->lPitch + x, c, (size_t)w);
}

/* Writes the name of each sound device. */
static BOOL FAR PASCAL show_device(LPGUID guid, LPCSTR desc, LPCSTR module, LPVOID ctx) {
  (void)module;
  (void)ctx;
  if (guid)
    printf("dsplay: device \"%s\"\n", desc);
  return TRUE;
}

/* Gives sample t of the melody: a square wave, and each note is a
 * quarter of a second. */
static short melody_sample(unsigned long t) {
  int f = melody[(t / (RATE / 4)) % 8];
  unsigned long period = RATE / (unsigned long)f;
  return (short)((t % period) < period / 2 ? 2500 : -2500);
}

/* Writes the melody into bytes [ofs, ofs + n) of the streaming buffer.
 * *t is the next sample of the melody. The left and the right channels
 * change places with each note. */
static void write_stream(LPDIRECTSOUNDBUFFER b, DWORD ofs, DWORD n, unsigned long *t) {
  LPVOID p[2];
  DWORD len[2], i, k;
  if (FAILED(b->lpVtbl->Lock(b, ofs, n, &p[0], &len[0], &p[1], &len[1], 0)))
    return;
  for (k = 0; k < 2; k++) {
    short *s = (short *)p[k];
    for (i = 0; p[k] && i < len[k] / 4; i++) {
      short v = melody_sample(*t);
      int left = ((*t / (RATE / 4)) & 1) == 0;
      s[2 * i] = left ? v : (short)(v / 4);
      s[2 * i + 1] = left ? (short)(v / 4) : v;
      (*t)++;
    }
  }
  b->lpVtbl->Unlock(b, p[0], len[0], p[1], len[1]);
}

/* Makes a secondary buffer with 16-bit samples. */
static LPDIRECTSOUNDBUFFER make_buffer(LPDIRECTSOUND ds, DWORD flags, DWORD bytes, int channels) {
  DSBUFFERDESC d;
  WAVEFORMATEX f;
  LPDIRECTSOUNDBUFFER b;
  HRESULT hr;
  memset(&f, 0, sizeof(f));
  f.wFormatTag = WAVE_FORMAT_PCM;
  f.nChannels = (WORD)channels;
  f.nSamplesPerSec = RATE;
  f.wBitsPerSample = 16;
  f.nBlockAlign = (WORD)(2 * channels);
  f.nAvgBytesPerSec = RATE * f.nBlockAlign;
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(d);
  d.dwFlags = flags;
  d.dwBufferBytes = bytes;
  d.lpwfxFormat = &f;
  hr = ds->lpVtbl->CreateSoundBuffer(ds, &d, &b, NULL);
  if (FAILED(hr)) {
    fail("CreateSoundBuffer", hr);
    return NULL;
  }
  return b;
}

/* Runs the example. */
int main(int argc, char **argv) {
  LPDIRECTDRAW dd;
  LPDIRECTDRAWSURFACE primary, back;
  LPDIRECTDRAWPALETTE pal;
  LPDIRECTSOUND ds;
  LPDIRECTSOUNDBUFFER prim, tone, stream;
  LPDIRECTSOUND3DLISTENER lis;
  LPDIRECTSOUND3DBUFFER tone3d;
  PALETTEENTRY pe[256];
  DDSURFACEDESC desc;
  DSBUFFERDESC pd;
  WAVEFORMATEX pf;
  DDSCAPS caps;
  HRESULT hr;
  HWND hwnd;
  LPVOID p1, p2;
  DWORD n1, n2, i, play, write, next = 0, last_tone = 0, last_stream = 0;
  unsigned long t_melody = 0;
  int frames = argc > 1 ? atoi(argv[1]) : 0, t, moved_tone = 0, moved_stream = 0;
  float px[PATH_POINTS], pz[PATH_POINTS], x = RADIUS, z = 0.0f;
  const float c = 0.99518473f, s = 0.09801714f; /* cos and sin of 2 pi / 64 */

  hwnd = SgfxCreateWindow("dsplay", W, H);
  if (!hwnd) {
    printf("dsplay: no window\n");
    return 1;
  }
  hr = DirectDrawCreate(NULL, &dd, NULL);
  if (FAILED(hr))
    return fail("DirectDrawCreate", hr);
  hr = dd->lpVtbl->SetCooperativeLevel(dd, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
  if (FAILED(hr))
    return fail("SetCooperativeLevel", hr);
  hr = dd->lpVtbl->SetDisplayMode(dd, W, H, 8);
  if (FAILED(hr))
    return fail("SetDisplayMode", hr);
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
  desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
  desc.dwBackBufferCount = 1;
  hr = dd->lpVtbl->CreateSurface(dd, &desc, &primary, NULL);
  if (FAILED(hr))
    return fail("CreateSurface", hr);
  caps.dwCaps = DDSCAPS_BACKBUFFER;
  hr = primary->lpVtbl->GetAttachedSurface(primary, &caps, &back);
  if (FAILED(hr))
    return fail("GetAttachedSurface", hr);
  memset(pe, 0, sizeof(pe));
  pe[C_BACK].peBlue = 40;
  pe[C_PATH].peRed = pe[C_PATH].peGreen = pe[C_PATH].peBlue = 96;
  pe[C_SOUND].peRed = 255;
  pe[C_SOUND].peGreen = 208;
  pe[C_LISTENER].peRed = pe[C_LISTENER].peGreen = pe[C_LISTENER].peBlue = 255;
  pe[C_BAR].peGreen = 112;
  pe[C_BAR].peBlue = 80;
  pe[C_CURSOR].peRed = 224;
  pe[C_CURSOR].peGreen = 64;
  hr = dd->lpVtbl->CreatePalette(dd, DDPCAPS_8BIT | DDPCAPS_ALLOW256, pe, &pal, NULL);
  if (FAILED(hr))
    return fail("CreatePalette", hr);
  primary->lpVtbl->SetPalette(primary, pal);

  /* DirectSound: the primary buffer with the listener, 22050 Hz 16-bit
   * stereo. */
  hr = DirectSoundCreate(NULL, &ds, NULL);
  if (FAILED(hr))
    return fail("DirectSoundCreate", hr);
  DirectSoundEnumerate(show_device, NULL);
  hr = ds->lpVtbl->SetCooperativeLevel(ds, hwnd, DSSCL_PRIORITY);
  if (FAILED(hr))
    return fail("SetCooperativeLevel", hr);
  memset(&pd, 0, sizeof(pd));
  pd.dwSize = sizeof(pd);
  pd.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
  hr = ds->lpVtbl->CreateSoundBuffer(ds, &pd, &prim, NULL);
  if (FAILED(hr))
    return fail("CreateSoundBuffer", hr);
  memset(&pf, 0, sizeof(pf));
  pf.wFormatTag = WAVE_FORMAT_PCM;
  pf.nChannels = 2;
  pf.nSamplesPerSec = RATE;
  pf.wBitsPerSample = 16;
  pf.nBlockAlign = 4;
  pf.nAvgBytesPerSec = RATE * 4;
  prim->lpVtbl->SetFormat(prim, &pf);
  hr = prim->lpVtbl->QueryInterface(prim, &IID_IDirectSound3DListener, (LPVOID *)&lis);
  if (FAILED(hr))
    return fail("QueryInterface", hr);

  /* The tone: a triangle wave of 441 Hz (50 frames). */
  tone = make_buffer(ds, DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY,
                     TONE_FRAMES * 2, 1);
  stream = make_buffer(ds, DSBCAPS_CTRLVOLUME | DSBCAPS_GETCURRENTPOSITION2, STREAM_BYTES, 2);
  if (!tone || !stream)
    return 1;
  if (SUCCEEDED(tone->lpVtbl->Lock(tone, 0, 0, &p1, &n1, &p2, &n2, DSBLOCK_ENTIREBUFFER))) {
    for (i = 0; i < n1 / 2; i++) {
      long k = (long)(i % 50);
      ((short *)p1)[i] = (short)((k < 25 ? k * 2 - 25 : 75 - k * 2) * 400);
    }
    tone->lpVtbl->Unlock(tone, p1, n1, p2, n2);
  }
  hr = tone->lpVtbl->QueryInterface(tone, &IID_IDirectSound3DBuffer, (LPVOID *)&tone3d);
  if (FAILED(hr))
    return fail("QueryInterface", hr);
  tone3d->lpVtbl->SetMinDistance(tone3d, 1.0f, DS3D_IMMEDIATE);
  write_stream(stream, 0, AHEAD_BYTES, &t_melody);
  next = AHEAD_BYTES;
  tone->lpVtbl->Play(tone, 0, 0, DSBPLAY_LOOPING);
  stream->lpVtbl->Play(stream, 0, 0, DSBPLAY_LOOPING);

  /* The path of the tone: a circle around the listener. */
  for (i = 0; i < PATH_POINTS; i++) {
    float nx = x * c - z * s;
    z = x * s + z * c;
    x = nx;
    px[i] = x;
    pz[i] = z;
  }

  for (t = 0; !frames || t < frames; t++) {
    float tx, tz;
    unsigned long now;
    int k;
    if (!SgfxPumpEvents(hwnd) || SgfxReadKey(hwnd))
      break;
    /* The tone goes around in 4 seconds; its velocity gives the Doppler
     * effect. */
    now = SgfxTicks();
    k = (int)((now / 62UL) % PATH_POINTS);
    tx = px[k];
    tz = pz[k];
    tone3d->lpVtbl->SetPosition(tone3d, tx, 0.0f, tz, DS3D_DEFERRED);
    tone3d->lpVtbl->SetVelocity(tone3d, -tz * 1.57f, 0.0f, tx * 1.57f, DS3D_DEFERRED);
    lis->lpVtbl->CommitDeferredSettings(lis);

    /* The melody: write in front of the play cursor. */
    if (SUCCEEDED(stream->lpVtbl->GetCurrentPosition(stream, &play, &write))) {
      DWORD ahead = (next + STREAM_BYTES - play) % STREAM_BYTES;
      DWORD safe = (write + STREAM_BYTES - play) % STREAM_BYTES;
      if (ahead < safe) {
        next = write;
        ahead = safe;
      }
      if (ahead < AHEAD_BYTES) {
        DWORD n = (AHEAD_BYTES - ahead) & ~3UL;
        write_stream(stream, next, n, &t_melody);
        next = (next + n) % STREAM_BYTES;
      }
      if (play != last_stream && t)
        moved_stream = 1;
      last_stream = play;
    }
    if (SUCCEEDED(tone->lpVtbl->GetCurrentPosition(tone, &play, &write))) {
      if (play != last_tone && t)
        moved_tone = 1;
      last_tone = play;
    }

    desc.dwSize = sizeof(desc);
    if (FAILED(back->lpVtbl->Lock(back, NULL, &desc, DDLOCK_WAIT, 0)))
      break;
    fill(&desc, 0, 0, W, H, C_BACK);
    for (i = 0; i < PATH_POINTS; i++)
      fill(&desc, 160 + (int)(px[i] * 20.0f), 80 - (int)(pz[i] * 20.0f), 2, 2, C_PATH);
    fill(&desc, 154, 80, 13, 1, C_LISTENER);
    fill(&desc, 160, 74, 1, 13, C_LISTENER);
    fill(&desc, 157 + (int)(tx * 20.0f), 77 - (int)(tz * 20.0f), 7, 7, C_SOUND);
    /* The play cursors of the tone and the melody. */
    fill(&desc, 32, 160, 256, 6, C_BAR);
    fill(&desc, 32, 176, 256, 6, C_BAR);
    fill(&desc, 32 + (int)(last_tone * 256UL / (TONE_FRAMES * 2)), 157, 2, 12, C_CURSOR);
    fill(&desc, 32 + (int)(last_stream * 256UL / STREAM_BYTES), 173, 2, 12, C_CURSOR);
    back->lpVtbl->Unlock(back, NULL);
    dd->lpVtbl->WaitForVerticalBlank(dd, DDWAITVB_BLOCKBEGIN, 0);
    primary->lpVtbl->Flip(primary, NULL, DDFLIP_WAIT);
  }

  if (moved_tone && moved_stream)
    printf("dsplay: cursors moved\n");
  tone3d->lpVtbl->Release(tone3d);
  tone->lpVtbl->Release(tone);
  stream->lpVtbl->Release(stream);
  lis->lpVtbl->Release(lis);
  prim->lpVtbl->Release(prim);
  ds->lpVtbl->Release(ds);
  pal->lpVtbl->Release(pal);
  back->lpVtbl->Release(back);
  primary->lpVtbl->Release(primary);
  dd->lpVtbl->RestoreDisplayMode(dd);
  dd->lpVtbl->Release(dd);
  SgfxDestroyWindow(hwnd);
  if (frames)
    printf("dsplay: %d frames\n", t);
  return 0;
}
