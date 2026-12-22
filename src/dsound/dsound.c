/* dsound.c - the DirectSound object, the sound device and the mixing
 * loop.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dsound_int.h"

ds_device ds_dev;

/* The GUID of the one sound device of softgfx. */
static const GUID ds_device_guid = {
    0x5F7E3A10, 0x8C2B, 0x4D61, {0x9A, 0x47, 0x53, 0x47, 0x46, 0x58, 0x44, 0x53}};

/* IUnknown and the null GUID. */
const GUID ds_iid_unknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
static const GUID ds_guid_null = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};

/* Gives 1 when the two GUIDs are equal. */
int ds_guid_equal(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* The frames of one mixing step. */
#define CHUNK DS_CHUNK
static long mix_acc[2 * CHUNK];
static short mix_out[2 * CHUNK];

#if defined(_WIN32)
/* On Win32, a thread mixes the sound while the program waits in Win32
 * functions. The critical section protects the state. */
static CRITICAL_SECTION ds_lock;
static int ds_lock_init, ds_threads;

/* The mixing thread. It stops when no DirectSound object is left. */
static DWORD WINAPI ds_thread(LPVOID arg) {
  (void)arg;
  for (;;) {
    EnterCriticalSection(&ds_lock);
    if (!ds_dev.users) {
      ds_threads--;
      LeaveCriticalSection(&ds_lock);
      return 0;
    }
    ds_update();
    LeaveCriticalSection(&ds_lock);
    Sleep(10);
  }
}
#endif

void (*ds_before_mix)(void);

/* Locks the state (Win32) and mixes the sound. */
void ds_enter(void) {
#if defined(_WIN32)
  if (!ds_lock_init) {
    InitializeCriticalSection(&ds_lock);
    ds_lock_init = 1;
  }
  EnterCriticalSection(&ds_lock);
#endif
  ds_update();
}

/* Unlocks the state and gives hr. */
HRESULT ds_leave(HRESULT hr) {
#if defined(_WIN32)
  LeaveCriticalSection(&ds_lock);
#endif
  return hr;
}

/* Signals an event. Win16 has no events. */
void ds_signal(HANDLE event) {
#if defined(_WIN32) || !defined(SGFX_WINDOWS)
  if (event)
    SetEvent(event);
#else
  (void)event;
#endif
}

/* The idle function: mixes the sound. */
static void ds_idle(void) {
  ds_enter();
  ds_leave(DS_OK);
}

/* Gives the frames in the queue of the device. */
long ds_queued(void) {
  if (!ds_dev.open)
    return 0;
  return ds_dev.null ? ds_dev.null_queued : sgfx_plat_audio_queued();
}

/* Gives the frames that the device played. */
unsigned long ds_played(void) {
  return ds_dev.written - (unsigned long)ds_queued();
}

/* Removes the frames that the clock played from the queue of the null
 * device. */
static void null_advance(void) {
  unsigned long now = sgfx_plat_ticks(), el = now - ds_dev.null_ticks;
  long num, adv;
  ds_dev.null_ticks = now;
  if (el > 1000)
    el = 1000;
  num = (long)el * ds_dev.fmt.rate + ds_dev.null_rem;
  adv = num / 1000;
  ds_dev.null_rem = num % 1000;
  ds_dev.null_queued -= adv;
  if (ds_dev.null_queued < 0)
    ds_dev.null_queued = 0;
}

/* Opens the device with the format of the primary buffer. When the back
 * end has no device, the null device takes the frames. */
void ds_reopen(void) {
  sgfx_audio_fmt f;
  if (ds_dev.open && !ds_dev.null)
    sgfx_plat_audio_close();
  f.rate = (long)ds_dev.primary_fmt.nSamplesPerSec;
  f.rate = f.rate < 4000 ? 4000 : f.rate > 48000 ? 48000 : f.rate;
  f.bits = ds_dev.primary_fmt.wBitsPerSample == 8 ? 8 : 16;
  f.channels = ds_dev.primary_fmt.nChannels == 1 ? 1 : 2;
  ds_dev.null = !sgfx_plat_audio_open(&f);
  if (ds_dev.null) {
    f.rate = (long)ds_dev.primary_fmt.nSamplesPerSec;
    f.rate = f.rate < 4000 ? 4000 : f.rate > 48000 ? 48000 : f.rate;
    ds_dev.null_ticks = sgfx_plat_ticks();
    ds_dev.null_queued = 0;
    ds_dev.null_rem = 0;
  }
  if (f.rate < 4000 || f.rate > 65535)
    f.rate = 22050;
  ds_dev.fmt = f;
  ds_dev.target = f.rate * DS_LATENCY_MS / 1000;
  ds_dev.open = 1;
}

/* Starts the device for a new DirectSound object. */
static void device_ref(void) {
  if (ds_dev.users++)
    return;
  ds_dev.primary_fmt.wFormatTag = WAVE_FORMAT_PCM;
  ds_dev.primary_fmt.nChannels = 2;
  ds_dev.primary_fmt.nSamplesPerSec = 22050;
  ds_dev.primary_fmt.wBitsPerSample = 16;
  ds_dev.primary_fmt.nBlockAlign = 4;
  ds_dev.primary_fmt.nAvgBytesPerSec = 22050UL * 4;
  ds_dev.primary_fmt.cbSize = 0;
  ds_dev.volume = 0;
  ds_dev.pan = 0;
  ds_dev.writeprimary = 0;
  ds3d_listener_init();
  ds_reopen();
  sgfx_idle_add(ds_idle);
#if defined(_WIN32)
  if (!ds_threads) {
    DWORD id;
    HANDLE t = CreateThread(NULL, 0, ds_thread, NULL, 0, &id);
    if (t) {
      ds_threads++;
      CloseHandle(t);
    }
  }
#endif
}

/* Stops the device when the last DirectSound object goes away. */
static void device_unref(void) {
  if (--ds_dev.users)
    return;
  sgfx_idle_remove(ds_idle);
  if (ds_dev.open && !ds_dev.null)
    sgfx_plat_audio_close();
  ds_dev.open = 0;
}

/* Gives the frames that the device accepts now. */
static long device_space(void) {
  if (ds_dev.null) {
    null_advance();
    return ds_dev.target - ds_dev.null_queued;
  }
  return sgfx_plat_audio_space();
}

/* Writes n mixed frames to the device in its format. */
static void device_write(long n) {
  long i;
  unsigned char *b8 = (unsigned char *)mix_out;
  int ch = ds_dev.fmt.channels, bits = ds_dev.fmt.bits;
  for (i = 0; i < n; i++) {
    long l = mix_acc[2 * i], r = mix_acc[2 * i + 1];
    l = l < -32768 ? -32768 : l > 32767 ? 32767 : l;
    r = r < -32768 ? -32768 : r > 32767 ? 32767 : r;
    if (ch == 1) {
      long m = (l + r) >> 1;
      if (bits == 8)
        b8[i] = (unsigned char)((m >> 8) + 128);
      else
        mix_out[i] = (short)m;
    } else if (bits == 8) {
      b8[2 * i] = (unsigned char)((l >> 8) + 128);
      b8[2 * i + 1] = (unsigned char)((r >> 8) + 128);
    } else {
      mix_out[2 * i] = (short)l;
      mix_out[2 * i + 1] = (short)r;
    }
  }
  if (ds_dev.null)
    ds_dev.null_queued += n;
  else
    sgfx_plat_audio_write(mix_out, n);
  ds_dev.written += (unsigned long)n;
}

/* Mixes sound into the device until its queue is full, then ends the
 * buffers that the device finished and signals the notifications. */
void ds_update(void) {
  long want, n;
  ds_buffer *b, *next;
  unsigned long played;
  if (!ds_dev.users || !ds_dev.open || ds_dev.in_update)
    return;
  ds_dev.in_update = 1;
  if (ds_before_mix)
    ds_before_mix();
  for (b = ds_dev.buffers; b; b = b->next)
    if (b->playing && !b->draining && (b->flags & DSBCAPS_CTRL3D))
      ds3d_update(b);
  /* The device plays while a buffer plays, or while the program plays
   * the primary buffer. */
  for (b = ds_dev.buffers; b; b = b->next)
    if (b->playing && !b->draining)
      break;
  n = b ? device_space() : 0;
  want = ds_dev.target - ds_queued();
  if (want > n)
    want = n;
  while (want > 0) {
    n = want > CHUNK ? CHUNK : want;
    memset(mix_acc, 0, sizeof(mix_acc[0]) * 2 * (size_t)n);
    for (b = ds_dev.buffers; b; b = b->next) {
      if (!b->playing || b->draining)
        continue;
      if (ds_dev.writeprimary ? b->primary : !b->primary)
        ds_mix_buffer(b, mix_acc, n, ds_dev.written);
    }
    device_write(n);
    want -= n;
  }
  played = ds_played();
  for (b = ds_dev.buffers; b; b = next) {
    next = b->next;
    if (b->draining && (long)(played - b->end_mark) >= 0)
      ds_buffer_stop(b, 1);
    else if (b->playing && b->nnotify)
      ds_buffer_notify(b);
  }
  ds_dev.in_update = 0;
}

/* Adds a reference to a DirectSound object (from a buffer). */
void ds_object_addref(ds_object *ds) {
  ds->ref++;
}

/* Removes a reference from a DirectSound object. */
void ds_object_release(ds_object *ds) {
  if (--ds->ref)
    return;
  device_unref();
  free(ds);
}

/* Gives the object of an IDirectSound pointer. */
static ds_object *obj_of(IDirectSound FAR *p) {
  return DS_CONTAINER(p, ds_object, iface);
}

/* IDirectSound::QueryInterface. */
static HRESULT STDMETHODCALLTYPE ds_QueryInterface(IDirectSound FAR *This, REFIID riid,
                                                   LPVOID FAR *out) {
  ds_object *ds = obj_of(This);
  ds_enter();
  if (!out)
    return ds_leave(DSERR_INVALIDPARAM);
  if (ds_guid_equal(riid, &ds_iid_unknown) || ds_guid_equal(riid, &IID_IDirectSound)) {
    ds->ref++;
    *out = &ds->iface;
    return ds_leave(DS_OK);
  }
  if (ds->ver8 && ds_guid_equal(riid, &IID_IDirectSound8)) {
    ds->ref++;
    *out = &ds->iface8;
    return ds_leave(DS_OK);
  }
  *out = NULL;
  return ds_leave(E_NOINTERFACE);
}

/* IDirectSound::AddRef. */
static ULONG STDMETHODCALLTYPE ds_AddRef(IDirectSound FAR *This) {
  ULONG r;
  ds_enter();
  r = ++obj_of(This)->ref;
  ds_leave(DS_OK);
  return r;
}

/* IDirectSound::Release. The object stays while it has buffers. */
static ULONG STDMETHODCALLTYPE ds_Release(IDirectSound FAR *This) {
  ds_object *ds = obj_of(This);
  ULONG r;
  ds_enter();
  r = ds->ref - 1;
  ds_object_release(ds);
  ds_leave(DS_OK);
  return r;
}

/* IDirectSound::CreateSoundBuffer. */
static HRESULT STDMETHODCALLTYPE ds_CreateSoundBuffer(IDirectSound FAR *This, LPCDSBUFFERDESC desc,
                                                      LPDIRECTSOUNDBUFFER FAR *out,
                                                      LPUNKNOWN outer) {
  ds_object *ds = obj_of(This);
  ds_buffer *b;
  HRESULT hr;
  ds_enter();
  if (!out || !desc)
    return ds_leave(DSERR_INVALIDPARAM);
  *out = NULL;
  if (outer)
    return ds_leave(DSERR_NOAGGREGATION);
  if ((desc->dwFlags & DSBCAPS_PRIMARYBUFFER) && ds->primary) {
    ds->primary->ref++;
    *out = &ds->primary->iface;
    return ds_leave(DS_OK);
  }
  hr = ds_buffer_create(ds, desc, &b);
  if (SUCCEEDED(hr)) {
    if (b->primary)
      ds->primary = b;
    *out = &b->iface;
  }
  return ds_leave(hr);
}

/* IDirectSound::GetCaps. */
static HRESULT STDMETHODCALLTYPE ds_GetCaps(IDirectSound FAR *This, LPDSCAPS caps) {
  (void)This;
  ds_enter();
  if (!caps || caps->dwSize != sizeof(DSCAPS))
    return ds_leave(DSERR_INVALIDPARAM);
  memset(caps, 0, sizeof(*caps));
  caps->dwSize = sizeof(DSCAPS);
  caps->dwFlags = DSCAPS_PRIMARYMONO | DSCAPS_PRIMARYSTEREO | DSCAPS_PRIMARY8BIT |
                  DSCAPS_PRIMARY16BIT | DSCAPS_CONTINUOUSRATE | DSCAPS_EMULDRIVER |
                  DSCAPS_SECONDARYMONO | DSCAPS_SECONDARYSTEREO | DSCAPS_SECONDARY8BIT |
                  DSCAPS_SECONDARY16BIT;
  caps->dwMinSecondarySampleRate = DSBFREQUENCY_MIN;
  caps->dwMaxSecondarySampleRate = DSBFREQUENCY_MAX;
  caps->dwPrimaryBuffers = 1;
  return ds_leave(DS_OK);
}

/* IDirectSound::DuplicateSoundBuffer. */
static HRESULT STDMETHODCALLTYPE ds_DuplicateSoundBuffer(IDirectSound FAR *This,
                                                         LPDIRECTSOUNDBUFFER src,
                                                         LPDIRECTSOUNDBUFFER FAR *out) {
  ds_buffer *b;
  HRESULT hr;
  ds_enter();
  if (!src || !out)
    return ds_leave(DSERR_INVALIDPARAM);
  *out = NULL;
  hr = ds_buffer_duplicate(obj_of(This), ds_buffer_of(src), &b);
  if (SUCCEEDED(hr))
    *out = &b->iface;
  return ds_leave(hr);
}

/* IDirectSound::SetCooperativeLevel. */
static HRESULT STDMETHODCALLTYPE ds_SetCooperativeLevel(IDirectSound FAR *This, HWND hwnd,
                                                        DWORD level) {
  ds_object *ds = obj_of(This);
  ds_enter();
  if (level < DSSCL_NORMAL || level > DSSCL_WRITEPRIMARY)
    return ds_leave(DSERR_INVALIDPARAM);
  ds->level = level;
  ds->hwnd = hwnd;
  ds_dev.writeprimary = level == DSSCL_WRITEPRIMARY;
  return ds_leave(DS_OK);
}

/* IDirectSound::Compact. The mixer has no memory to compact. */
static HRESULT STDMETHODCALLTYPE ds_Compact(IDirectSound FAR *This) {
  (void)This;
  ds_enter();
  return ds_leave(DS_OK);
}

/* IDirectSound::GetSpeakerConfig. */
static HRESULT STDMETHODCALLTYPE ds_GetSpeakerConfig(IDirectSound FAR *This, LPDWORD cfg) {
  ds_enter();
  if (!cfg)
    return ds_leave(DSERR_INVALIDPARAM);
  *cfg = obj_of(This)->speaker;
  return ds_leave(DS_OK);
}

/* IDirectSound::SetSpeakerConfig. The mixer always makes stereo. */
static HRESULT STDMETHODCALLTYPE ds_SetSpeakerConfig(IDirectSound FAR *This, DWORD cfg) {
  ds_enter();
  if (DSSPEAKER_CONFIG(cfg) < DSSPEAKER_HEADPHONE || DSSPEAKER_CONFIG(cfg) > DSSPEAKER_5POINT1)
    return ds_leave(DSERR_INVALIDPARAM);
  obj_of(This)->speaker = cfg;
  return ds_leave(DS_OK);
}

/* IDirectSound::Initialize. DirectSoundCreate already initializes the
 * object. */
static HRESULT STDMETHODCALLTYPE ds_Initialize(IDirectSound FAR *This, LPCGUID guid) {
  (void)This;
  (void)guid;
  ds_enter();
  return ds_leave(DSERR_ALREADYINITIALIZED);
}

static const IDirectSoundVtbl ds_vtbl = {
    ds_QueryInterface,      ds_AddRef,     ds_Release,
    ds_CreateSoundBuffer,   ds_GetCaps,    ds_DuplicateSoundBuffer,
    ds_SetCooperativeLevel, ds_Compact,    ds_GetSpeakerConfig,
    ds_SetSpeakerConfig,    ds_Initialize,
};

/* Calls ds_QueryInterface for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_QueryInterface(IDirectSound8 FAR *This, REFIID a, LPVOID FAR * b) {
  return ds_QueryInterface(&DS_CONTAINER(This, ds_object, iface8)->iface, a, b);
}

/* Calls ds_AddRef for IDirectSound8. */
static ULONG STDMETHODCALLTYPE ds8_AddRef(IDirectSound8 FAR *This) {
  return ds_AddRef(&DS_CONTAINER(This, ds_object, iface8)->iface);
}

/* Calls ds_Release for IDirectSound8. */
static ULONG STDMETHODCALLTYPE ds8_Release(IDirectSound8 FAR *This) {
  return ds_Release(&DS_CONTAINER(This, ds_object, iface8)->iface);
}

/* Calls ds_CreateSoundBuffer for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_CreateSoundBuffer(IDirectSound8 FAR *This, LPCDSBUFFERDESC a, LPDIRECTSOUNDBUFFER FAR * b, LPUNKNOWN c) {
  return ds_CreateSoundBuffer(&DS_CONTAINER(This, ds_object, iface8)->iface, a, b, c);
}

/* Calls ds_GetCaps for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_GetCaps(IDirectSound8 FAR *This, LPDSCAPS a) {
  return ds_GetCaps(&DS_CONTAINER(This, ds_object, iface8)->iface, a);
}

/* Calls ds_DuplicateSoundBuffer for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_DuplicateSoundBuffer(IDirectSound8 FAR *This, LPDIRECTSOUNDBUFFER a, LPDIRECTSOUNDBUFFER FAR * b) {
  return ds_DuplicateSoundBuffer(&DS_CONTAINER(This, ds_object, iface8)->iface, a, b);
}

/* Calls ds_SetCooperativeLevel for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_SetCooperativeLevel(IDirectSound8 FAR *This, HWND a, DWORD b) {
  return ds_SetCooperativeLevel(&DS_CONTAINER(This, ds_object, iface8)->iface, a, b);
}

/* Calls ds_Compact for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_Compact(IDirectSound8 FAR *This) {
  return ds_Compact(&DS_CONTAINER(This, ds_object, iface8)->iface);
}

/* Calls ds_GetSpeakerConfig for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_GetSpeakerConfig(IDirectSound8 FAR *This, LPDWORD a) {
  return ds_GetSpeakerConfig(&DS_CONTAINER(This, ds_object, iface8)->iface, a);
}

/* Calls ds_SetSpeakerConfig for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_SetSpeakerConfig(IDirectSound8 FAR *This, DWORD a) {
  return ds_SetSpeakerConfig(&DS_CONTAINER(This, ds_object, iface8)->iface, a);
}

/* Calls ds_Initialize for IDirectSound8. */
static HRESULT STDMETHODCALLTYPE ds8_Initialize(IDirectSound8 FAR *This, LPCGUID a) {
  return ds_Initialize(&DS_CONTAINER(This, ds_object, iface8)->iface, a);
}

/* IDirectSound8::VerifyCertification. The software mixer has no
 * certified driver. */
static HRESULT STDMETHODCALLTYPE ds8_VerifyCertification(IDirectSound8 FAR *This, LPDWORD cert) {
  (void)This;
  ds_enter();
  if (!cert)
    return ds_leave(DSERR_INVALIDPARAM);
  *cert = DS_UNCERTIFIED;
  return ds_leave(DS_OK);
}

static const IDirectSound8Vtbl ds8_vtbl = {
    ds8_QueryInterface,
    ds8_AddRef,
    ds8_Release,
    ds8_CreateSoundBuffer,
    ds8_GetCaps,
    ds8_DuplicateSoundBuffer,
    ds8_SetCooperativeLevel,
    ds8_Compact,
    ds8_GetSpeakerConfig,
    ds8_SetSpeakerConfig,
    ds8_Initialize,
    ds8_VerifyCertification,
};

/* Gives 1 when guid selects the playback device: NULL, GUID_NULL, the
 * GUID of the softgfx device, or a default playback device of
 * DirectX 8. */
static int playback_guid(LPCGUID guid) {
  return !guid || ds_guid_equal(guid, &ds_guid_null) || ds_guid_equal(guid, &ds_device_guid) ||
         ds_guid_equal(guid, &DSDEVID_DefaultPlayback) ||
         ds_guid_equal(guid, &DSDEVID_DefaultVoicePlayback);
}

/* Makes a DirectSound object. With ver8, the object also has
 * IDirectSound8 and its buffers have IDirectSoundBuffer8. Gives the
 * object in *out. */
static HRESULT create(LPCGUID guid, int ver8, ds_object **out, LPUNKNOWN outer) {
  ds_object *ds;
  if (outer)
    return DSERR_NOAGGREGATION;
  if (!playback_guid(guid))
    return DSERR_NODRIVER;
  ds = (ds_object *)calloc(1, sizeof(*ds));
  if (!ds)
    return DSERR_OUTOFMEMORY;
  ds->iface.lpVtbl = (void *)&ds_vtbl;   /* const in some headers only */
  ds->iface8.lpVtbl = (void *)&ds8_vtbl; /* const in some headers only */
  ds->ver8 = ver8;
  ds->ref = 1;
  ds->speaker = DSSPEAKER_COMBINED(DSSPEAKER_STEREO, DSSPEAKER_GEOMETRY_WIDE);
  device_ref();
  *out = ds;
  return DS_OK;
}

/* Makes a DirectSound object. guid is NULL, GUID_NULL or the GUID of
 * the softgfx device. */
HRESULT WINAPI DirectSoundCreate(LPCGUID guid, LPDIRECTSOUND FAR *out, LPUNKNOWN outer) {
  ds_object *ds;
  HRESULT hr;
  ds_enter();
  if (!out)
    return ds_leave(DSERR_INVALIDPARAM);
  *out = NULL;
  hr = create(guid, 0, &ds, outer);
  if (hr == DS_OK)
    *out = &ds->iface;
  return ds_leave(hr);
}

/* Makes a DirectSound 8 object. */
HRESULT WINAPI DirectSoundCreate8(LPCGUID guid, LPDIRECTSOUND8 FAR *out, LPUNKNOWN outer) {
  ds_object *ds;
  HRESULT hr;
  ds_enter();
  if (!out)
    return ds_leave(DSERR_INVALIDPARAM);
  *out = NULL;
  hr = create(guid, 1, &ds, outer);
  if (hr == DS_OK)
    *out = &ds->iface8;
  return ds_leave(hr);
}

/* Gives the device GUID of src. The playback GUIDs give the softgfx
 * device; softgfx has no capture device. */
HRESULT WINAPI GetDeviceID(LPCGUID src, LPGUID dst) {
  if (!src || !dst)
    return DSERR_INVALIDPARAM;
  if (!playback_guid(src) || ds_guid_equal(src, &ds_guid_null))
    return DSERR_NODRIVER;
  *dst = ds_device_guid;
  return DS_OK;
}

/* Calls cb for the primary device (NULL GUID) and for the softgfx
 * device. */
HRESULT WINAPI DirectSoundEnumerateA(LPDSENUMCALLBACKA cb, LPVOID ctx) {
  static char desc[64];
  GUID g = ds_device_guid;
  if (!cb)
    return DSERR_INVALIDPARAM;
  if (!cb(NULL, "Primary Sound Driver", "", ctx))
    return DS_OK;
  strcpy(desc, "softgfx: ");
  strncat(desc, sgfx_plat_audio_name(), sizeof(desc) - 10);
  cb(&g, desc, "softgfx", ctx);
  return DS_OK;
}

/* softgfx has no capture devices. */
HRESULT WINAPI DirectSoundCaptureCreate(LPCGUID guid, LPDIRECTSOUNDCAPTURE FAR *out,
                                        LPUNKNOWN outer) {
  (void)guid;
  (void)outer;
  if (out)
    *out = NULL;
  return DSERR_NODRIVER;
}

/* softgfx has no capture devices. */
HRESULT WINAPI DirectSoundCaptureCreate8(LPCGUID guid, LPDIRECTSOUNDCAPTURE8 FAR *out,
                                         LPUNKNOWN outer) {
  return DirectSoundCaptureCreate(guid, out, outer);
}

/* softgfx has no capture devices: cb is not called. */
HRESULT WINAPI DirectSoundCaptureEnumerateA(LPDSENUMCALLBACKA cb, LPVOID ctx) {
  (void)ctx;
  return cb ? DS_OK : DSERR_INVALIDPARAM;
}
