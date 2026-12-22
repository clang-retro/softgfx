/* capture.c - DirectSoundCapture: IDirectSoundCapture,
 * IDirectSoundCaptureBuffer, IDirectSoundCaptureBuffer8, the
 * notifications of a capture buffer, and IDirectSoundFullDuplex.
 *
 * A capture buffer is a ring of bytes. The input device of the back end
 * records the sound; each DirectSound call (ds_enter) copies the frames
 * that the device recorded to the capture cursor of the buffer. There is
 * one input device, so one capture buffer at a time.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dsound_int.h"

/* The GUID of the capture device of softgfx. */
static const GUID dsc_device_guid = {
    0x5F7E3A11, 0x8C2B, 0x4D61, {0x9A, 0x47, 0x53, 0x47, 0x46, 0x58, 0x43, 0x50}};
static const GUID dsc_guid_null = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};

/* The frames that one read from the device copies. */
#define CHUNK 512

typedef struct dsc_object dsc_object;

/* A capture buffer. */
typedef struct dsc_buffer {
  IDirectSoundCaptureBuffer iface;
  IDirectSoundCaptureBuffer8 iface8;
  IDirectSoundNotify inotify;
  ULONG ref;
  dsc_object *owner;
  WAVEFORMATEX fmt;
  BYTE *data;
  DWORD size, frame;
  DWORD pos; /* the capture cursor, in bytes */
  int capturing, looping;
  DSBPOSITIONNOTIFY *notify;
  DWORD nnotify;
} dsc_buffer;

/* A capture object. */
struct dsc_object {
  IDirectSoundCapture iface;
  ULONG ref;
  int inited;
};

/* The capture buffer that has the input device, or NULL. */
static dsc_buffer *active;

/* Gives 1 when guid selects the capture device. */
static int capture_guid(LPCGUID guid) {
  return !guid || ds_guid_equal(guid, &dsc_guid_null) || ds_guid_equal(guid, &dsc_device_guid) ||
         ds_guid_equal(guid, &DSDEVID_DefaultCapture) ||
         ds_guid_equal(guid, &DSDEVID_DefaultVoiceCapture);
}

/* Gives 1 when offset o is after a and not after c on the ring. */
static int passed(DWORD a, DWORD c, DWORD o) {
  return a <= c ? (o > a && o <= c) : (o > a || o <= c);
}

/* Signals the notifications of the positions from a to c, or the stop
 * positions (stop set). */
static void signal_range(dsc_buffer *b, DWORD a, DWORD c, int stop) {
  DWORD i;
  for (i = 0; i < b->nnotify; i++) {
    DWORD o = b->notify[i].dwOffset;
    if (stop ? o == DSBPN_OFFSETSTOP : (o != DSBPN_OFFSETSTOP && passed(a, c, o)))
      ds_signal(b->notify[i].hEventNotify);
  }
}

/* Stops a buffer and signals its stop positions. */
static void stop(dsc_buffer *b) {
  if (!b->capturing)
    return;
  b->capturing = 0;
  signal_range(b, 0, 0, 1);
}

/* The frames of one read (static: Win16 has a small stack, and the
 * state is locked). */
static BYTE chunk[CHUNK * 4];

void ds_capture_poll(void) {
  dsc_buffer *b = active;
  if (!b || !b->capturing)
    return;
  for (;;) {
    DWORD room = b->size - b->pos, old = b->pos;
    long max = (long)(room / b->frame), n;
    if (max > CHUNK)
      max = CHUNK;
    if (max <= 0)
      break;
    n = sgfx_plat_capture_read(chunk, max);
    if (n <= 0)
      break;
    memcpy(b->data + b->pos, chunk, (size_t)n * b->frame);
    b->pos += (DWORD)n * b->frame;
    if (b->pos == b->size) {
      b->pos = 0;
      if (!b->looping) {
        /* The positions up to the end, then the stop positions. */
        signal_range(b, old, b->size - 1, 0);
        stop(b);
        return;
      }
    }
    signal_range(b, old, b->pos ? b->pos - 1 : b->size - 1, 0);
  }
}

/* Gives 1 when a format is a PCM format that the device can record. */
static int format_ok(const WAVEFORMATEX FAR *f) {
  return f && f->wFormatTag == WAVE_FORMAT_PCM && (f->nChannels == 1 || f->nChannels == 2) &&
         (f->wBitsPerSample == 8 || f->wBitsPerSample == 16) && f->nSamplesPerSec >= 1000 &&
         f->nSamplesPerSec <= 192000 && f->nBlockAlign == f->nChannels * f->wBitsPerSample / 8;
}

/* ---- The capture buffer ---- */

static HRESULT cb_QueryInterface(dsc_buffer *b, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return DSERR_INVALIDPARAM;
  if (ds_guid_equal(iid, &ds_iid_unknown) || ds_guid_equal(iid, &IID_IDirectSoundCaptureBuffer))
    *out = &b->iface;
  else if (ds_guid_equal(iid, &IID_IDirectSoundCaptureBuffer8))
    *out = &b->iface8;
  else if (ds_guid_equal(iid, &IID_IDirectSoundNotify))
    *out = &b->inotify;
  else {
    *out = NULL;
    return DSERR_NOINTERFACE;
  }
  b->ref++;
  return DS_OK;
}

static ULONG cb_AddRef(dsc_buffer *b) { return ++b->ref; }

static ULONG cb_Release(dsc_buffer *b) {
  ULONG n = --b->ref;
  if (n)
    return n;
  if (active == b) {
    sgfx_plat_capture_close();
    active = NULL;
  }
  free(b->notify);
  free(b->data);
  free(b);
  return 0;
}

static HRESULT cb_GetCaps(dsc_buffer *b, LPDSCBCAPS caps) {
  if (!caps || caps->dwSize < sizeof(DSCBCAPS))
    return DSERR_INVALIDPARAM;
  caps->dwFlags = 0;
  caps->dwBufferBytes = b->size;
  caps->dwReserved = 0;
  return DS_OK;
}

static HRESULT cb_GetCurrentPosition(dsc_buffer *b, LPDWORD capture, LPDWORD read) {
  if (!capture && !read)
    return DSERR_INVALIDPARAM;
  /* The frames are in the buffer when DirectSound copies them, so the
   * two cursors are the same. */
  if (capture)
    *capture = b->pos;
  if (read)
    *read = b->pos;
  return DS_OK;
}

static HRESULT cb_GetFormat(dsc_buffer *b, LPWAVEFORMATEX fmt, DWORD size, LPDWORD written) {
  DWORD n = sizeof(WAVEFORMATEX);
  if (!fmt && !written)
    return DSERR_INVALIDPARAM;
  if (fmt) {
    if (size < n)
      n = size;
    memcpy(fmt, &b->fmt, n);
  }
  if (written)
    *written = fmt ? n : sizeof(WAVEFORMATEX);
  return DS_OK;
}

static HRESULT cb_GetStatus(dsc_buffer *b, LPDWORD status) {
  if (!status)
    return DSERR_INVALIDPARAM;
  *status = b->capturing ? DSCBSTATUS_CAPTURING | (b->looping ? DSCBSTATUS_LOOPING : 0) : 0;
  return DS_OK;
}

static HRESULT cb_Initialize(dsc_buffer *b, LPDIRECTSOUNDCAPTURE dsc, LPCDSCBUFFERDESC desc) {
  (void)b, (void)dsc, (void)desc;
  return DSERR_ALREADYINITIALIZED;
}

static HRESULT cb_Lock(dsc_buffer *b, DWORD offset, DWORD bytes, LPVOID FAR *p1, LPDWORD n1,
                       LPVOID FAR *p2, LPDWORD n2, DWORD flags) {
  if (!p1 || !n1)
    return DSERR_INVALIDPARAM;
  if (flags & DSCBLOCK_ENTIREBUFFER) {
    offset = 0;
    bytes = b->size;
  }
  if (offset >= b->size || !bytes || bytes > b->size)
    return DSERR_INVALIDPARAM;
  *p1 = b->data + offset;
  if (offset + bytes <= b->size) {
    *n1 = bytes;
    if (p2)
      *p2 = NULL;
    if (n2)
      *n2 = 0;
  } else {
    *n1 = b->size - offset;
    if (!p2 || !n2)
      return DSERR_INVALIDPARAM;
    *p2 = b->data;
    *n2 = bytes - *n1;
  }
  return DS_OK;
}

static HRESULT cb_Start(dsc_buffer *b, DWORD flags) {
  if (active != b)
    return DSERR_NODRIVER;
  b->looping = (flags & DSCBSTART_LOOPING) != 0;
  if (!b->capturing) {
    /* The device records from now: remove what it has. */
    while (sgfx_plat_capture_read(chunk, (long)(sizeof(chunk) / b->frame)) > 0)
      ;
    b->capturing = 1;
  }
  return DS_OK;
}

static HRESULT cb_Stop(dsc_buffer *b) {
  stop(b);
  return DS_OK;
}

static HRESULT cb_Unlock(dsc_buffer *b, LPVOID p1, DWORD n1, LPVOID p2, DWORD n2) {
  (void)n1, (void)n2;
  if (!p1 || (BYTE *)p1 < b->data || (BYTE *)p1 >= b->data + b->size ||
      (p2 && (BYTE *)p2 != b->data))
    return DSERR_INVALIDPARAM;
  return DS_OK;
}

static HRESULT cb_GetObjectInPath(dsc_buffer *b, REFGUID obj, DWORD index, REFGUID iid,
                                  LPVOID FAR *out) {
  (void)b, (void)obj, (void)index, (void)iid;
  if (!out)
    return DSERR_INVALIDPARAM;
  *out = NULL;
  return DSERR_OBJECTNOTFOUND;
}

static HRESULT cb_GetFXStatus(dsc_buffer *b, DWORD count, LPDWORD status) {
  (void)b;
  if (count && !status)
    return DSERR_INVALIDPARAM;
  /* softgfx has no capture effects: a buffer has none. */
  return count ? DSERR_INVALIDPARAM : DS_OK;
}

/* Each method takes the buffer; the thunks give it from each interface,
 * so each table has functions of its own type. */
#define DSC_ID(...) __VA_ARGS__
#define CB_METHODS(M)                                                                              \
  M(HRESULT, QueryInterface, (, REFIID a, LPVOID FAR * b), (, a, b))                               \
  M(ULONG, AddRef, (), ())                                                                         \
  M(ULONG, Release, (), ())                                                                        \
  M(HRESULT, GetCaps, (, LPDSCBCAPS a), (, a))                                                     \
  M(HRESULT, GetCurrentPosition, (, LPDWORD a, LPDWORD b), (, a, b))                               \
  M(HRESULT, GetFormat, (, LPWAVEFORMATEX a, DWORD b, LPDWORD c), (, a, b, c))                     \
  M(HRESULT, GetStatus, (, LPDWORD a), (, a))                                                      \
  M(HRESULT, Initialize, (, LPDIRECTSOUNDCAPTURE a, LPCDSCBUFFERDESC b), (, a, b))                 \
  M(HRESULT, Lock,                                                                                 \
    (, DWORD a, DWORD b, LPVOID FAR * c, LPDWORD d, LPVOID FAR * e, LPDWORD f, DWORD g),           \
    (, a, b, c, d, e, f, g))                                                                       \
  M(HRESULT, Start, (, DWORD a), (, a))                                                            \
  M(HRESULT, Stop, (), ())                                                                         \
  M(HRESULT, Unlock, (, LPVOID a, DWORD b, LPVOID c, DWORD d), (, a, b, c, d))
#define CB8_METHODS(M)                                                                             \
  CB_METHODS(M)                                                                                    \
  M(HRESULT, GetObjectInPath, (, REFGUID a, DWORD b, REFGUID c, LPVOID FAR * d), (, a, b, c, d))   \
  M(HRESULT, GetFXStatus, (, DWORD a, LPDWORD b), (, a, b))

/* The thunks lock the state, as each DirectSound method does. */
#define CB_THUNK(I, prefix, member, ret, name, params, args)                                       \
  static ret STDMETHODCALLTYPE prefix##name(I FAR *This DSC_ID params) {                           \
    ret r;                                                                                         \
    ds_enter();                                                                                    \
    r = cb_##name(DS_CONTAINER(This, dsc_buffer, member) DSC_ID args);                             \
    ds_leave(DS_OK);                                                                               \
    return r;                                                                                      \
  }
#define CB7_THUNK(ret, name, params, args)                                                         \
  CB_THUNK(IDirectSoundCaptureBuffer, cb7_, iface, ret, name, params, args)
#define CB8_THUNK(ret, name, params, args)                                                         \
  CB_THUNK(IDirectSoundCaptureBuffer8, cb8_, iface8, ret, name, params, args)
#define CB7_ENTRY(ret, name, params, args) cb7_##name,
#define CB8_ENTRY(ret, name, params, args) cb8_##name,
CB_METHODS(CB7_THUNK)
CB8_METHODS(CB8_THUNK)
static const IDirectSoundCaptureBufferVtbl cb7_vtbl = {CB_METHODS(CB7_ENTRY)};
static const IDirectSoundCaptureBuffer8Vtbl cb8_vtbl = {CB8_METHODS(CB8_ENTRY)};

/* ---- The notifications ---- */

static HRESULT ntf_QueryInterface(dsc_buffer *b, REFIID iid, LPVOID FAR *out) {
  return cb_QueryInterface(b, iid, out);
}

static ULONG ntf_AddRef(dsc_buffer *b) { return cb_AddRef(b); }

static ULONG ntf_Release(dsc_buffer *b) { return cb_Release(b); }

/* The buffer must be stopped. n = 0 removes the positions. */
static HRESULT ntf_SetNotificationPositions(dsc_buffer *b, DWORD n, LPCDSBPOSITIONNOTIFY pos) {
  DSBPOSITIONNOTIFY *copy = NULL;
  DWORD i;
  if ((n && !pos) || n > 0x1000)
    return DSERR_INVALIDPARAM;
  if (b->capturing)
    return DSERR_INVALIDCALL;
  for (i = 0; i < n; i++)
    if (pos[i].dwOffset != DSBPN_OFFSETSTOP && pos[i].dwOffset >= b->size)
      return DSERR_INVALIDPARAM;
  if (n) {
    copy = (DSBPOSITIONNOTIFY *)malloc(sizeof(*copy) * (size_t)n);
    if (!copy)
      return DSERR_OUTOFMEMORY;
    memcpy(copy, pos, sizeof(*copy) * (size_t)n);
  }
  free(b->notify);
  b->notify = copy;
  b->nnotify = n;
  return DS_OK;
}

#define NTF_METHODS(M)                                                                             \
  M(HRESULT, QueryInterface, (, REFIID a, LPVOID FAR * b), (, a, b))                               \
  M(ULONG, AddRef, (), ())                                                                         \
  M(ULONG, Release, (), ())                                                                        \
  M(HRESULT, SetNotificationPositions, (, DWORD a, LPCDSBPOSITIONNOTIFY b), (, a, b))
#define NTF_THUNK(ret, name, params, args)                                                         \
  static ret STDMETHODCALLTYPE ntfx_##name(IDirectSoundNotify FAR *This DSC_ID params) {           \
    ret r;                                                                                         \
    ds_enter();                                                                                    \
    r = ntf_##name(DS_CONTAINER(This, dsc_buffer, inotify) DSC_ID args);                           \
    ds_leave(DS_OK);                                                                               \
    return r;                                                                                      \
  }
#define NTF_ENTRY(ret, name, params, args) ntfx_##name,
NTF_METHODS(NTF_THUNK)
static const IDirectSoundNotifyVtbl ntf_vtbl = {NTF_METHODS(NTF_ENTRY)};

/* ---- The capture object ---- */

#define DSC(p) DS_CONTAINER(p, dsc_object, iface)

static HRESULT STDMETHODCALLTYPE dsc_QueryInterface(IDirectSoundCapture FAR *This, REFIID iid,
                                                    LPVOID FAR *out) {
  if (!out)
    return DSERR_INVALIDPARAM;
  if (!ds_guid_equal(iid, &ds_iid_unknown) && !ds_guid_equal(iid, &IID_IDirectSoundCapture)) {
    *out = NULL;
    return DSERR_NOINTERFACE;
  }
  DSC(This)->ref++;
  *out = This;
  return DS_OK;
}

static ULONG STDMETHODCALLTYPE dsc_AddRef(IDirectSoundCapture FAR *This) {
  return ++DSC(This)->ref;
}

static ULONG STDMETHODCALLTYPE dsc_Release(IDirectSoundCapture FAR *This) {
  dsc_object *o = DSC(This);
  ULONG n = --o->ref;
  if (!n)
    free(o);
  return n;
}

/* Makes the capture buffer. The input device opens with its format. */
static HRESULT make_buffer(LPCDSCBUFFERDESC desc, dsc_buffer **out) {
  sgfx_audio_fmt f;
  dsc_buffer *b;
  if (!desc || (desc->dwSize != sizeof(DSCBUFFERDESC) && desc->dwSize != sizeof(DSCBUFFERDESC1)) ||
      !desc->dwBufferBytes || desc->dwBufferBytes > 0x1000000L)
    return DSERR_INVALIDPARAM;
  if (desc->dwSize == sizeof(DSCBUFFERDESC) && desc->dwFXCount)
    return DSERR_FXUNAVAILABLE;
  if (!format_ok(desc->lpwfxFormat))
    return DSERR_BADFORMAT;
  if (active)
    return DSERR_ALLOCATED;
  f.rate = (long)desc->lpwfxFormat->nSamplesPerSec;
  f.bits = desc->lpwfxFormat->wBitsPerSample;
  f.channels = desc->lpwfxFormat->nChannels;
  if (!sgfx_plat_capture_open(&f))
    return DSERR_NODRIVER;
  if (f.rate != (long)desc->lpwfxFormat->nSamplesPerSec ||
      f.bits != (int)desc->lpwfxFormat->wBitsPerSample ||
      f.channels != (int)desc->lpwfxFormat->nChannels) {
    sgfx_plat_capture_close();
    return DSERR_BADFORMAT;
  }
  b = (dsc_buffer *)calloc(1, sizeof(*b));
  if (b) {
    b->frame = desc->lpwfxFormat->nBlockAlign;
    /* The size is a whole number of frames. */
    b->size = desc->dwBufferBytes / b->frame * b->frame;
    b->data = b->size ? (BYTE *)calloc(1, b->size) : NULL;
  }
  if (!b || !b->data) {
    free(b);
    sgfx_plat_capture_close();
    return b ? DSERR_INVALIDPARAM : DSERR_OUTOFMEMORY;
  }
  b->iface.lpVtbl = (void *)&cb7_vtbl;
  b->iface8.lpVtbl = (void *)&cb8_vtbl;
  b->inotify.lpVtbl = (void *)&ntf_vtbl;
  b->ref = 1;
  memcpy(&b->fmt, desc->lpwfxFormat, offsetof(WAVEFORMATEX, cbSize));
  b->fmt.cbSize = 0;
  active = b;
  *out = b;
  return DS_OK;
}

static HRESULT STDMETHODCALLTYPE dsc_CreateCaptureBuffer(IDirectSoundCapture FAR *This,
                                                         LPCDSCBUFFERDESC desc,
                                                         LPDIRECTSOUNDCAPTUREBUFFER FAR *out,
                                                         LPUNKNOWN outer) {
  dsc_buffer *b = NULL;
  HRESULT hr;
  ds_enter();
  if (!out)
    return ds_leave(DSERR_INVALIDPARAM);
  *out = NULL;
  if (outer)
    return ds_leave(DSERR_NOAGGREGATION);
  if (!DSC(This)->inited)
    return ds_leave(DSERR_UNINITIALIZED);
  hr = make_buffer(desc, &b);
  if (hr == DS_OK)
    *out = &b->iface;
  return ds_leave(hr);
}

static HRESULT STDMETHODCALLTYPE dsc_GetCaps(IDirectSoundCapture FAR *This, LPDSCCAPS caps) {
  if (!caps || caps->dwSize < sizeof(DSCCAPS))
    return DSERR_INVALIDPARAM;
  if (!DSC(This)->inited)
    return DSERR_UNINITIALIZED;
  caps->dwFlags = DSCCAPS_EMULDRIVER;
  caps->dwFormats = 0xFFF; /* WAVE_FORMAT_1M08 to WAVE_FORMAT_4S16 */
  caps->dwChannels = 2;
  return DS_OK;
}

static HRESULT STDMETHODCALLTYPE dsc_Initialize(IDirectSoundCapture FAR *This, LPCGUID guid) {
  dsc_object *o = DSC(This);
  if (o->inited)
    return DSERR_ALREADYINITIALIZED;
  if (!capture_guid(guid) || !sgfx_plat_capture_name())
    return DSERR_NODRIVER;
  o->inited = 1;
  return DS_OK;
}

static const IDirectSoundCaptureVtbl dsc_vtbl = {
    dsc_QueryInterface,      dsc_AddRef,  dsc_Release,
    dsc_CreateCaptureBuffer, dsc_GetCaps, dsc_Initialize,
};

/* Makes a capture object. With init, it is initialized for guid. */
static HRESULT make_capture(LPCGUID guid, int init, dsc_object **out) {
  dsc_object *o = (dsc_object *)calloc(1, sizeof(*o));
  HRESULT hr;
  if (!o)
    return DSERR_OUTOFMEMORY;
  o->iface.lpVtbl = (void *)&dsc_vtbl;
  o->ref = 1;
  if (init && (hr = dsc_Initialize(&o->iface, guid)) != DS_OK) {
    free(o);
    return hr;
  }
  *out = o;
  return DS_OK;
}

HRESULT WINAPI DirectSoundCaptureCreate(LPCGUID guid, LPDIRECTSOUNDCAPTURE FAR *out,
                                        LPUNKNOWN outer) {
  dsc_object *o;
  HRESULT hr;
  if (!out)
    return DSERR_INVALIDPARAM;
  *out = NULL;
  if (outer)
    return DSERR_NOAGGREGATION;
  ds_enter();
  hr = make_capture(guid, 1, &o);
  if (hr == DS_OK)
    *out = &o->iface;
  return ds_leave(hr);
}

HRESULT WINAPI DirectSoundCaptureCreate8(LPCGUID guid, LPDIRECTSOUNDCAPTURE8 FAR *out,
                                         LPUNKNOWN outer) {
  return DirectSoundCaptureCreate(guid, out, outer);
}

/* Calls cb for the default capture device (NULL GUID) and for the
 * capture device of softgfx, when the back end has one. */
HRESULT WINAPI DirectSoundCaptureEnumerateA(LPDSENUMCALLBACKA cb, LPVOID ctx) {
  static char desc[64];
  const char *name = sgfx_plat_capture_name();
  GUID g = dsc_device_guid;
  if (!cb)
    return DSERR_INVALIDPARAM;
  if (!name || !cb(NULL, "Primary Sound Capture Driver", "", ctx))
    return DS_OK;
  strcpy(desc, "softgfx: ");
  strncat(desc, name, sizeof(desc) - 10);
  cb(&g, desc, "softgfx", ctx);
  return DS_OK;
}

int ds_capture_device_id(LPCGUID src, LPGUID dst) {
  if (!src ||
      (!ds_guid_equal(src, &DSDEVID_DefaultCapture) &&
       !ds_guid_equal(src, &DSDEVID_DefaultVoiceCapture) && !ds_guid_equal(src, &dsc_device_guid)))
    return 0;
  *dst = dsc_device_guid;
  return 1;
}

/* ---- Full duplex ---- */

typedef struct dsc_duplex {
  IDirectSoundFullDuplex iface;
  ULONG ref;
  int inited;
} dsc_duplex;

#define DUPLEX(p) DS_CONTAINER(p, dsc_duplex, iface)

static HRESULT STDMETHODCALLTYPE fd_QueryInterface(IDirectSoundFullDuplex FAR *This, REFIID iid,
                                                   LPVOID FAR *out) {
  if (!out)
    return DSERR_INVALIDPARAM;
  if (!ds_guid_equal(iid, &ds_iid_unknown) && !ds_guid_equal(iid, &IID_IDirectSoundFullDuplex)) {
    *out = NULL;
    return DSERR_NOINTERFACE;
  }
  DUPLEX(This)->ref++;
  *out = This;
  return DS_OK;
}

static ULONG STDMETHODCALLTYPE fd_AddRef(IDirectSoundFullDuplex FAR *This) {
  return ++DUPLEX(This)->ref;
}

static ULONG STDMETHODCALLTYPE fd_Release(IDirectSoundFullDuplex FAR *This) {
  dsc_duplex *d = DUPLEX(This);
  ULONG n = --d->ref;
  if (!n)
    free(d);
  return n;
}

/* Makes the capture buffer and the sound buffer. The buffers keep
 * their DirectSound objects. */
static HRESULT STDMETHODCALLTYPE fd_Initialize(IDirectSoundFullDuplex FAR *This, LPCGUID capture,
                                               LPCGUID render, LPCDSCBUFFERDESC cdesc,
                                               LPCDSBUFFERDESC desc, HWND hwnd, DWORD level,
                                               LPDIRECTSOUNDCAPTUREBUFFER8 FAR *cbuf,
                                               LPDIRECTSOUNDBUFFER8 FAR *buf) {
  dsc_duplex *d = DUPLEX(This);
  LPDIRECTSOUND8 ds = NULL;
  LPDIRECTSOUNDBUFFER sb = NULL;
  dsc_object *co = NULL;
  dsc_buffer *b = NULL;
  HRESULT hr;
  if (!cbuf || !buf)
    return DSERR_INVALIDPARAM;
  *cbuf = NULL;
  *buf = NULL;
  if (d->inited)
    return DSERR_ALREADYINITIALIZED;
  ds_enter();
  hr = make_capture(capture, 1, &co);
  if (hr == DS_OK)
    hr = make_buffer(cdesc, &b);
  if (co)
    dsc_Release(&co->iface);
  ds_leave(DS_OK);
  if (hr != DS_OK)
    return hr;
  hr = DirectSoundCreate8(render, &ds, NULL);
  if (hr == DS_OK)
    hr = IDirectSound8_SetCooperativeLevel(ds, hwnd, level);
  if (hr == DS_OK)
    hr = IDirectSound8_CreateSoundBuffer(ds, desc, &sb, NULL);
  if (hr == DS_OK) {
    hr = IDirectSoundBuffer_QueryInterface(sb, &IID_IDirectSoundBuffer8, (void **)buf);
    IDirectSoundBuffer_Release(sb);
  }
  if (ds)
    IDirectSound8_Release(ds);
  ds_enter();
  if (hr != DS_OK) {
    cb_Release(b);
    return ds_leave(hr);
  }
  *cbuf = &b->iface8;
  d->inited = 1;
  return ds_leave(DS_OK);
}

static const IDirectSoundFullDuplexVtbl fd_vtbl = {
    fd_QueryInterface,
    fd_AddRef,
    fd_Release,
    fd_Initialize,
};

HRESULT WINAPI DirectSoundFullDuplexCreate(LPCGUID capture, LPCGUID render, LPCDSCBUFFERDESC cdesc,
                                           LPCDSBUFFERDESC desc, HWND hwnd, DWORD level,
                                           LPDIRECTSOUNDFULLDUPLEX FAR *fd,
                                           LPDIRECTSOUNDCAPTUREBUFFER8 FAR *cbuf,
                                           LPDIRECTSOUNDBUFFER8 FAR *buf, LPUNKNOWN outer) {
  dsc_duplex *d;
  HRESULT hr;
  if (!fd)
    return DSERR_INVALIDPARAM;
  *fd = NULL;
  if (outer)
    return DSERR_NOAGGREGATION;
  d = (dsc_duplex *)calloc(1, sizeof(*d));
  if (!d)
    return DSERR_OUTOFMEMORY;
  d->iface.lpVtbl = (void *)&fd_vtbl;
  d->ref = 1;
  hr = fd_Initialize(&d->iface, capture, render, cdesc, desc, hwnd, level, cbuf, buf);
  if (hr != DS_OK) {
    free(d);
    return hr;
  }
  *fd = &d->iface;
  return DS_OK;
}
