/* buffer.c - the DirectSound buffers (IDirectSoundBuffer,
 * IDirectSoundBuffer8 and IDirectSoundNotify).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dsound_int.h"

static const IDirectSoundBuffer8Vtbl buf8_vtbl;

/* Gives the buffer of an IDirectSoundBuffer pointer. Programs also give
 * an IDirectSoundBuffer8 pointer as an IDirectSoundBuffer pointer, for
 * example to DuplicateSoundBuffer: the method table tells which. */
ds_buffer *ds_buffer_of(LPDIRECTSOUNDBUFFER p) {
  if ((const void *)p->lpVtbl == (const void *)&buf8_vtbl)
    return DS_CONTAINER(p, ds_buffer, iface8);
  return DS_CONTAINER(p, ds_buffer, iface);
}

/* Gives the buffer of an IDirectSoundNotify pointer. */
static ds_buffer *notify_of(IDirectSoundNotify FAR *p) {
  return DS_CONTAINER(p, ds_buffer, inotify);
}

/* Gives 1 when w is a PCM format that the mixer can read. */
static int valid_format(const WAVEFORMATEX FAR *w) {
  if (!w || w->wFormatTag != WAVE_FORMAT_PCM)
    return 0;
  if ((w->nChannels != 1 && w->nChannels != 2) ||
      (w->wBitsPerSample != 8 && w->wBitsPerSample != 16))
    return 0;
  if (w->nSamplesPerSec < DSBFREQUENCY_MIN || w->nSamplesPerSec > DSBFREQUENCY_MAX)
    return 0;
  return w->nBlockAlign == w->nChannels * w->wBitsPerSample / 8;
}

/* Gives the play and the write cursors of b in bytes. */
void ds_cursors(ds_buffer *b, DWORD *play, DWORD *write) {
  DWORD p, w, mixpos, back;
  unsigned long back_dev, played = ds_played();
  if (b->primary && !ds_dev.writeprimary) {
    *play = (DWORD)(played % b->frames) * b->frame;
    *write = (DWORD)(ds_dev.written % b->frames) * b->frame;
    return;
  }
  if (!b->playing) {
    *play = *write = (b->pos < b->frames ? b->pos : 0) * b->frame;
    return;
  }
  if (b->draining) {
    back_dev = (long)(b->end_mark - played) > 0 ? b->end_mark - played : 0;
    mixpos = b->frames;
  } else {
    back_dev = (unsigned long)ds_queued();
    if (back_dev > b->mixed)
      back_dev = b->mixed;
    mixpos = b->pos;
  }
  back = (DWORD)((back_dev * (ds_step(b) >> 8)) >> 8);
  if (b->looping) {
    back %= b->frames;
    p = mixpos >= back ? mixpos - back : mixpos + b->frames - back;
  } else {
    p = mixpos > back ? mixpos - back : 0;
  }
  if (p >= b->frames)
    p = 0;
  w = mixpos >= b->frames ? 0 : mixpos;
  *play = p * b->frame;
  *write = w * b->frame;
}

/* Gives 1 when offset o is after a and not after c on the ring. */
static int passed(DWORD a, DWORD c, DWORD o) {
  return a <= c ? (o > a && o <= c) : (o > a || o <= c);
}

/* Signals the notifications that the play cursor passed since the last
 * check. */
void ds_buffer_notify(ds_buffer *b) {
  DWORD play, write, i;
  ds_cursors(b, &play, &write);
  if (play == b->last_play)
    return;
  for (i = 0; i < b->nnotify; i++)
    if (b->notify[i].dwOffset != DSBPN_OFFSETSTOP &&
        passed(b->last_play, play, b->notify[i].dwOffset))
      ds_signal(b->notify[i].hEventNotify);
  b->last_play = play;
}

/* Stops b. At the end of the buffer (end set), it signals the
 * positions after the last check and sets the position to 0. Else the
 * position is the play cursor. Then it signals the stop positions. */
void ds_buffer_stop(ds_buffer *b, int end) {
  DWORD play, write, i;
  if (!b->playing)
    return;
  if (b->primary) {
    b->playing = 0;
    return;
  }
  if (end) {
    for (i = 0; i < b->nnotify; i++)
      if (b->notify[i].dwOffset != DSBPN_OFFSETSTOP && b->notify[i].dwOffset > b->last_play)
        ds_signal(b->notify[i].hEventNotify);
    play = 0;
  } else {
    ds_cursors(b, &play, &write);
  }
  b->playing = 0;
  b->draining = 0;
  b->pos = play / b->frame;
  b->frac = 0;
  for (i = 0; i < b->nnotify; i++)
    if (b->notify[i].dwOffset == DSBPN_OFFSETSTOP)
      ds_signal(b->notify[i].hEventNotify);
}

/* Frees the bytes of b when no other buffer uses them. */
static void data_release(ds_data *d) {
  if (--d->ref)
    return;
  sgfx_big_free(d->bytes);
  free(d);
}

/* Removes b from the list of buffers and frees it. */
static void buffer_free(ds_buffer *b) {
  ds_buffer **pp;
  for (pp = &ds_dev.buffers; *pp; pp = &(*pp)->next)
    if (*pp == b) {
      *pp = b->next;
      break;
    }
  if (b->primary && b->ds->primary == b)
    b->ds->primary = NULL;
  data_release(b->data);
  free(b->notify);
  ds_fx_free(b);
  ds_object_release(b->ds);
  free(b);
}

/* The QueryInterface of all the interfaces of a buffer. */
static HRESULT buffer_qi(ds_buffer *b, REFIID riid, LPVOID FAR *out) {
  if (!out)
    return DSERR_INVALIDPARAM;
  *out = NULL;
  if (ds_guid_equal(riid, &ds_iid_unknown) || ds_guid_equal(riid, &IID_IDirectSoundBuffer))
    *out = &b->iface;
  else if (ds_guid_equal(riid, &IID_IDirectSound3DBuffer) && !b->primary &&
           (b->flags & DSBCAPS_CTRL3D))
    *out = &b->i3d;
  else if (ds_guid_equal(riid, &IID_IDirectSound3DListener) && b->primary &&
           (b->flags & DSBCAPS_CTRL3D))
    *out = &b->ilistener;
  else if (ds_guid_equal(riid, &IID_IDirectSoundNotify) && !b->primary)
    *out = &b->inotify;
  else if (ds_guid_equal(riid, &IID_IDirectSoundBuffer8) && !b->primary && b->ds->ver8)
    *out = &b->iface8;
  if (!*out)
    return E_NOINTERFACE;
  b->ref++;
  return DS_OK;
}

/* Removes a reference from a buffer, and frees it at 0. */
static ULONG buffer_release(ds_buffer *b) {
  ULONG r = --b->ref;
  if (!r)
    buffer_free(b);
  return r;
}

/* Gives the buffer of an interface pointer of the 3D interfaces. */
static ds_buffer *b3d_of(IDirectSound3DBuffer FAR *p) {
  return DS_CONTAINER(p, ds_buffer, i3d);
}
/* Gives the buffer of an IDirectSound3DListener pointer. */
static ds_buffer *lis_of(IDirectSound3DListener FAR *p) {
  return DS_CONTAINER(p, ds_buffer, ilistener);
}

/* QueryInterface, AddRef and Release of IDirectSound3DBuffer and
 * IDirectSound3DListener: the other methods are in ds3d.c. */
HRESULT STDMETHODCALLTYPE ds3d_buffer_QueryInterface(IDirectSound3DBuffer FAR *This, REFIID riid,
                                                     LPVOID FAR *out) {
  ds_enter();
  return ds_leave(buffer_qi(b3d_of(This), riid, out));
}
/* IDirectSound3DBuffer::AddRef. */
ULONG STDMETHODCALLTYPE ds3d_buffer_AddRef(IDirectSound3DBuffer FAR *This) {
  ULONG r;
  ds_enter();
  r = ++b3d_of(This)->ref;
  ds_leave(DS_OK);
  return r;
}
/* IDirectSound3DBuffer::Release. */
ULONG STDMETHODCALLTYPE ds3d_buffer_Release(IDirectSound3DBuffer FAR *This) {
  ULONG r;
  ds_enter();
  r = buffer_release(b3d_of(This));
  ds_leave(DS_OK);
  return r;
}
/* IDirectSound3DListener::QueryInterface. */
HRESULT STDMETHODCALLTYPE ds3d_listener_QueryInterface(IDirectSound3DListener FAR *This,
                                                       REFIID riid, LPVOID FAR *out) {
  ds_enter();
  return ds_leave(buffer_qi(lis_of(This), riid, out));
}
/* IDirectSound3DListener::AddRef. */
ULONG STDMETHODCALLTYPE ds3d_listener_AddRef(IDirectSound3DListener FAR *This) {
  ULONG r;
  ds_enter();
  r = ++lis_of(This)->ref;
  ds_leave(DS_OK);
  return r;
}
/* IDirectSound3DListener::Release. */
ULONG STDMETHODCALLTYPE ds3d_listener_Release(IDirectSound3DListener FAR *This) {
  ULONG r;
  ds_enter();
  r = buffer_release(lis_of(This));
  ds_leave(DS_OK);
  return r;
}

/* IDirectSoundBuffer::QueryInterface. */
static HRESULT STDMETHODCALLTYPE buf_QueryInterface(IDirectSoundBuffer FAR *This, REFIID riid,
                                                    LPVOID FAR *out) {
  ds_enter();
  return ds_leave(buffer_qi(ds_buffer_of(This), riid, out));
}

/* IDirectSoundBuffer::AddRef. */
static ULONG STDMETHODCALLTYPE buf_AddRef(IDirectSoundBuffer FAR *This) {
  ULONG r;
  ds_enter();
  r = ++ds_buffer_of(This)->ref;
  ds_leave(DS_OK);
  return r;
}

/* IDirectSoundBuffer::Release. */
static ULONG STDMETHODCALLTYPE buf_Release(IDirectSoundBuffer FAR *This) {
  ULONG r;
  ds_enter();
  r = buffer_release(ds_buffer_of(This));
  ds_leave(DS_OK);
  return r;
}

/* IDirectSoundBuffer::GetCaps. */
static HRESULT STDMETHODCALLTYPE buf_GetCaps(IDirectSoundBuffer FAR *This, LPDSBCAPS caps) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (!caps || caps->dwSize != sizeof(DSBCAPS))
    return ds_leave(DSERR_INVALIDPARAM);
  caps->dwFlags = b->flags | (b->primary ? 0 : DSBCAPS_LOCSOFTWARE);
  caps->dwBufferBytes = b->frames * b->frame;
  caps->dwUnlockTransferRate = 0;
  caps->dwPlayCpuOverhead = 0;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::GetCurrentPosition. */
static HRESULT STDMETHODCALLTYPE buf_GetCurrentPosition(IDirectSoundBuffer FAR *This, LPDWORD play,
                                                        LPDWORD write) {
  DWORD p, w;
  ds_enter();
  ds_cursors(ds_buffer_of(This), &p, &w);
  if (play)
    *play = p;
  if (write)
    *write = w;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::GetFormat. With wfx NULL, it gives the size. */
static HRESULT STDMETHODCALLTYPE buf_GetFormat(IDirectSoundBuffer FAR *This, LPWAVEFORMATEX wfx,
                                               DWORD size, LPDWORD written) {
  ds_buffer *b = ds_buffer_of(This);
  const WAVEFORMATEX *f = b->primary ? &ds_dev.primary_fmt : &b->fmt;
  ds_enter();
  if (!wfx) {
    if (!written)
      return ds_leave(DSERR_INVALIDPARAM);
    *written = sizeof(WAVEFORMATEX);
    return ds_leave(DS_OK);
  }
  if (size < sizeof(WAVEFORMATEX) - sizeof(WORD))
    return ds_leave(DSERR_INVALIDPARAM);
  memcpy(wfx, f, size < sizeof(WAVEFORMATEX) ? (size_t)size : sizeof(WAVEFORMATEX));
  if (written)
    *written = size < sizeof(WAVEFORMATEX) ? size : (DWORD)sizeof(WAVEFORMATEX);
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::GetVolume. */
static HRESULT STDMETHODCALLTYPE buf_GetVolume(IDirectSoundBuffer FAR *This, LPLONG v) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  if (!(b->flags & DSBCAPS_CTRLVOLUME))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  *v = b->primary ? ds_dev.volume : b->volume;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::GetPan. */
static HRESULT STDMETHODCALLTYPE buf_GetPan(IDirectSoundBuffer FAR *This, LPLONG v) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  if (!(b->flags & DSBCAPS_CTRLPAN))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  *v = b->primary ? ds_dev.pan : b->pan;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::GetFrequency. */
static HRESULT STDMETHODCALLTYPE buf_GetFrequency(IDirectSoundBuffer FAR *This, LPDWORD v) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (!v)
    return ds_leave(DSERR_INVALIDPARAM);
  if (b->primary || !(b->flags & DSBCAPS_CTRLFREQUENCY))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  *v = b->freq ? b->freq : b->fmt.nSamplesPerSec;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::GetStatus. */
static HRESULT STDMETHODCALLTYPE buf_GetStatus(IDirectSoundBuffer FAR *This, LPDWORD st) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (!st)
    return ds_leave(DSERR_INVALIDPARAM);
  *st = 0;
  if (b->playing)
    *st = DSBSTATUS_PLAYING | (b->looping ? DSBSTATUS_LOOPING : 0);
  if (!b->primary)
    *st |= DSBSTATUS_LOCSOFTWARE;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::Initialize. CreateSoundBuffer already initializes
 * the buffer. */
static HRESULT STDMETHODCALLTYPE buf_Initialize(IDirectSoundBuffer FAR *This, LPDIRECTSOUND ds,
                                                LPCDSBUFFERDESC desc) {
  (void)This;
  (void)ds;
  (void)desc;
  ds_enter();
  return ds_leave(DSERR_ALREADYINITIALIZED);
}

/* IDirectSoundBuffer::Lock. The two parts are the end and the start of
 * the ring of bytes. */
static HRESULT STDMETHODCALLTYPE buf_Lock(IDirectSoundBuffer FAR *This, DWORD offset, DWORD bytes,
                                          LPVOID FAR *p1, LPDWORD n1, LPVOID FAR *p2, LPDWORD n2,
                                          DWORD flags) {
  ds_buffer *b = ds_buffer_of(This);
  DWORD size = b->frames * b->frame, first;
  ds_enter();
  if (!p1 || !n1)
    return ds_leave(DSERR_INVALIDPARAM);
  if (b->primary && !ds_dev.writeprimary)
    return ds_leave(DSERR_PRIOLEVELNEEDED);
  if (flags & DSBLOCK_FROMWRITECURSOR) {
    DWORD play;
    ds_cursors(b, &play, &offset);
  }
  if (flags & DSBLOCK_ENTIREBUFFER)
    bytes = size;
  if (offset >= size || bytes > size || !bytes)
    return ds_leave(DSERR_INVALIDPARAM);
  first = size - offset < bytes ? size - offset : bytes;
  *p1 = b->data->bytes + offset;
  *n1 = first;
  if (p2)
    *p2 = bytes > first ? b->data->bytes : NULL;
  if (n2)
    *n2 = bytes - first;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::Play. */
static HRESULT STDMETHODCALLTYPE buf_Play(IDirectSoundBuffer FAR *This, DWORD reserved,
                                          DWORD priority, DWORD flags) {
  ds_buffer *b = ds_buffer_of(This);
  (void)priority;
  ds_enter();
  if (reserved)
    return ds_leave(DSERR_INVALIDPARAM);
  if (!b->ds->level)
    return ds_leave(DSERR_PRIOLEVELNEEDED);
  if (b->primary && !(flags & DSBPLAY_LOOPING))
    return ds_leave(DSERR_INVALIDPARAM);
  b->looping = (flags & DSBPLAY_LOOPING) != 0;
  if (b->playing && !b->draining)
    return ds_leave(DS_OK);
  if (b->draining) {
    b->pos = 0;
    b->frac = 0;
  }
  b->playing = 1;
  b->draining = 0;
  b->mixed = 0;
  b->last_play = b->pos * b->frame;
  if (b->flags & DSBCAPS_CTRL3D)
    ds3d_update(b);
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::SetCurrentPosition. */
static HRESULT STDMETHODCALLTYPE buf_SetCurrentPosition(IDirectSoundBuffer FAR *This, DWORD pos) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (b->primary)
    return ds_leave(DSERR_INVALIDCALL);
  if (pos >= b->frames * b->frame)
    return ds_leave(DSERR_INVALIDPARAM);
  b->pos = pos / b->frame;
  b->frac = 0;
  b->mixed = 0;
  b->draining = 0;
  b->last_play = b->pos * b->frame;
  return ds_leave(DS_OK);
}

/* Sets the format of the primary buffer and opens the device again. */
static HRESULT STDMETHODCALLTYPE buf_SetFormat(IDirectSoundBuffer FAR *This, LPCWAVEFORMATEX wfx) {
  ds_buffer *b = ds_buffer_of(This);
  ds_buffer *o;
  ds_data *d;
  DWORD frames;
  ds_enter();
  if (!b->primary)
    return ds_leave(DSERR_INVALIDCALL);
  if (!valid_format(wfx))
    return ds_leave(DSERR_INVALIDPARAM);
  if (b->ds->level < DSSCL_PRIORITY)
    return ds_leave(DSERR_PRIOLEVELNEEDED);
  frames = wfx->nSamplesPerSec / 4;
  d = (ds_data *)calloc(1, sizeof(*d));
  if (!d || !(d->bytes = (unsigned char *)sgfx_big_alloc((long)(frames * wfx->nBlockAlign)))) {
    free(d);
    return ds_leave(DSERR_OUTOFMEMORY);
  }
  d->size = frames * wfx->nBlockAlign;
  d->ref = 1;
  memcpy(&ds_dev.primary_fmt, wfx, sizeof(WAVEFORMATEX) - sizeof(WORD));
  ds_dev.primary_fmt.cbSize = 0;
  ds_dev.primary_fmt.nAvgBytesPerSec = wfx->nSamplesPerSec * wfx->nBlockAlign;
  /* All the primary buffers use the new format. */
  for (o = ds_dev.buffers; o; o = o->next) {
    if (!o->primary)
      continue;
    data_release(o->data);
    o->data = d;
    d->ref++;
    o->fmt = ds_dev.primary_fmt;
    o->frame = wfx->nBlockAlign;
    o->frames = frames;
    o->pos = 0;
    o->frac = 0;
  }
  data_release(d);
  ds_reopen();
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::SetVolume. */
static HRESULT STDMETHODCALLTYPE buf_SetVolume(IDirectSoundBuffer FAR *This, LONG v) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (!(b->flags & DSBCAPS_CTRLVOLUME))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  if (v < DSBVOLUME_MIN || v > DSBVOLUME_MAX)
    return ds_leave(DSERR_INVALIDPARAM);
  if (b->primary)
    ds_dev.volume = v;
  else
    b->volume = v;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::SetPan. */
static HRESULT STDMETHODCALLTYPE buf_SetPan(IDirectSoundBuffer FAR *This, LONG v) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (!(b->flags & DSBCAPS_CTRLPAN))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  if (v < DSBPAN_LEFT || v > DSBPAN_RIGHT)
    return ds_leave(DSERR_INVALIDPARAM);
  if (b->primary)
    ds_dev.pan = v;
  else
    b->pan = v;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::SetFrequency. 0 is the rate of the format. */
static HRESULT STDMETHODCALLTYPE buf_SetFrequency(IDirectSoundBuffer FAR *This, DWORD v) {
  ds_buffer *b = ds_buffer_of(This);
  ds_enter();
  if (b->primary || !(b->flags & DSBCAPS_CTRLFREQUENCY))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  if (v && (v < DSBFREQUENCY_MIN || v > DSBFREQUENCY_MAX))
    return ds_leave(DSERR_INVALIDPARAM);
  b->freq = v;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::Stop. */
static HRESULT STDMETHODCALLTYPE buf_Stop(IDirectSoundBuffer FAR *This) {
  ds_enter();
  ds_buffer_stop(ds_buffer_of(This), 0);
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer::Unlock. The mixer reads the bytes directly. */
static HRESULT STDMETHODCALLTYPE buf_Unlock(IDirectSoundBuffer FAR *This, LPVOID p1, DWORD n1,
                                            LPVOID p2, DWORD n2) {
  (void)This;
  (void)n1;
  (void)p2;
  (void)n2;
  ds_enter();
  return ds_leave(p1 ? DS_OK : DSERR_INVALIDPARAM);
}

/* IDirectSoundBuffer::Restore. The memory of a software buffer is not
 * lost. */
static HRESULT STDMETHODCALLTYPE buf_Restore(IDirectSoundBuffer FAR *This) {
  (void)This;
  ds_enter();
  return ds_leave(DS_OK);
}

static const IDirectSoundBufferVtbl buf_vtbl = {
    buf_QueryInterface,
    buf_AddRef,
    buf_Release,
    buf_GetCaps,
    buf_GetCurrentPosition,
    buf_GetFormat,
    buf_GetVolume,
    buf_GetPan,
    buf_GetFrequency,
    buf_GetStatus,
    buf_Initialize,
    buf_Lock,
    buf_Play,
    buf_SetCurrentPosition,
    buf_SetFormat,
    buf_SetVolume,
    buf_SetPan,
    buf_SetFrequency,
    buf_Stop,
    buf_Unlock,
    buf_Restore,
};

/* Calls buf_QueryInterface for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_QueryInterface(IDirectSoundBuffer8 FAR *This, REFIID a, LPVOID FAR * b) {
  return buf_QueryInterface(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a, b);
}

/* Calls buf_AddRef for IDirectSoundBuffer8. */
static ULONG STDMETHODCALLTYPE buf8_AddRef(IDirectSoundBuffer8 FAR *This) {
  return buf_AddRef(&DS_CONTAINER(This, ds_buffer, iface8)->iface);
}

/* Calls buf_Release for IDirectSoundBuffer8. */
static ULONG STDMETHODCALLTYPE buf8_Release(IDirectSoundBuffer8 FAR *This) {
  return buf_Release(&DS_CONTAINER(This, ds_buffer, iface8)->iface);
}

/* Calls buf_GetCaps for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_GetCaps(IDirectSoundBuffer8 FAR *This, LPDSBCAPS a) {
  return buf_GetCaps(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_GetCurrentPosition for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_GetCurrentPosition(IDirectSoundBuffer8 FAR *This, LPDWORD a, LPDWORD b) {
  return buf_GetCurrentPosition(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a, b);
}

/* Calls buf_GetFormat for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_GetFormat(IDirectSoundBuffer8 FAR *This, LPWAVEFORMATEX a, DWORD b, LPDWORD c) {
  return buf_GetFormat(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a, b, c);
}

/* Calls buf_GetVolume for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_GetVolume(IDirectSoundBuffer8 FAR *This, LPLONG a) {
  return buf_GetVolume(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_GetPan for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_GetPan(IDirectSoundBuffer8 FAR *This, LPLONG a) {
  return buf_GetPan(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_GetFrequency for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_GetFrequency(IDirectSoundBuffer8 FAR *This, LPDWORD a) {
  return buf_GetFrequency(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_GetStatus for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_GetStatus(IDirectSoundBuffer8 FAR *This, LPDWORD a) {
  return buf_GetStatus(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_Initialize for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_Initialize(IDirectSoundBuffer8 FAR *This, LPDIRECTSOUND a, LPCDSBUFFERDESC b) {
  return buf_Initialize(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a, b);
}

/* Calls buf_Lock for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_Lock(IDirectSoundBuffer8 FAR *This, DWORD a, DWORD b, LPVOID FAR * c, LPDWORD d, LPVOID FAR * e, LPDWORD f, DWORD g) {
  return buf_Lock(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a, b, c, d, e, f, g);
}

/* Calls buf_Play for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_Play(IDirectSoundBuffer8 FAR *This, DWORD a, DWORD b, DWORD c) {
  return buf_Play(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a, b, c);
}

/* Calls buf_SetCurrentPosition for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_SetCurrentPosition(IDirectSoundBuffer8 FAR *This, DWORD a) {
  return buf_SetCurrentPosition(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_SetFormat for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_SetFormat(IDirectSoundBuffer8 FAR *This, LPCWAVEFORMATEX a) {
  return buf_SetFormat(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_SetVolume for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_SetVolume(IDirectSoundBuffer8 FAR *This, LONG a) {
  return buf_SetVolume(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_SetPan for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_SetPan(IDirectSoundBuffer8 FAR *This, LONG a) {
  return buf_SetPan(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_SetFrequency for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_SetFrequency(IDirectSoundBuffer8 FAR *This, DWORD a) {
  return buf_SetFrequency(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a);
}

/* Calls buf_Stop for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_Stop(IDirectSoundBuffer8 FAR *This) {
  return buf_Stop(&DS_CONTAINER(This, ds_buffer, iface8)->iface);
}

/* Calls buf_Unlock for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_Unlock(IDirectSoundBuffer8 FAR *This, LPVOID a, DWORD b, LPVOID c, DWORD d) {
  return buf_Unlock(&DS_CONTAINER(This, ds_buffer, iface8)->iface, a, b, c, d);
}

/* Calls buf_Restore for IDirectSoundBuffer8. */
static HRESULT STDMETHODCALLTYPE buf8_Restore(IDirectSoundBuffer8 FAR *This) {
  return buf_Restore(&DS_CONTAINER(This, ds_buffer, iface8)->iface);
}

/* IDirectSoundBuffer8::SetFX. Sets the effects of a stopped buffer
 * with DSBCAPS_CTRLFX. count 0 removes all the effects. */
static HRESULT STDMETHODCALLTYPE buf8_SetFX(IDirectSoundBuffer8 FAR *This, DWORD count,
                                            LPDSEFFECTDESC desc, LPDWORD results) {
  ds_buffer *b = DS_CONTAINER(This, ds_buffer, iface8);
  ds_enter();
  if (count && !desc)
    return ds_leave(DSERR_INVALIDPARAM);
  if (!(b->flags & DSBCAPS_CTRLFX))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  if (b->playing)
    return ds_leave(DSERR_INVALIDCALL);
  return ds_leave(ds_fx_set(b, count, desc, results));
}

/* IDirectSoundBuffer8::AcquireResources. The effects of softgfx are in
 * software, and a buffer is always in software. */
static HRESULT STDMETHODCALLTYPE buf8_AcquireResources(IDirectSoundBuffer8 FAR *This, DWORD flags,
                                                       DWORD count, LPDWORD results) {
  ds_buffer *b = DS_CONTAINER(This, ds_buffer, iface8);
  DWORD i;
  (void)flags;
  ds_enter();
  if (!(b->flags & DSBCAPS_LOCDEFER))
    return ds_leave(DSERR_INVALIDCALL);
  if (count != b->nfx || (count && !results))
    return ds_leave(DSERR_INVALIDPARAM);
  for (i = 0; i < count; i++)
    results[i] = DSFXR_LOCSOFTWARE;
  return ds_leave(DS_OK);
}

/* IDirectSoundBuffer8::GetObjectInPath. Gives the interface iid of
 * effect index of the class cls (GUID_All_Objects for all). */
static HRESULT STDMETHODCALLTYPE buf8_GetObjectInPath(IDirectSoundBuffer8 FAR *This, REFGUID cls,
                                                      DWORD index, REFGUID iid,
                                                      LPVOID FAR *out) {
  ds_buffer *b = DS_CONTAINER(This, ds_buffer, iface8);
  ds_enter();
  if (!cls || !iid || !out)
    return ds_leave(DSERR_INVALIDPARAM);
  *out = NULL;
  if (!(b->flags & DSBCAPS_CTRLFX))
    return ds_leave(DSERR_CONTROLUNAVAIL);
  return ds_leave(ds_fx_object(b, cls, index, iid, out));
}

static const IDirectSoundBuffer8Vtbl buf8_vtbl = {
    buf8_QueryInterface,
    buf8_AddRef,
    buf8_Release,
    buf8_GetCaps,
    buf8_GetCurrentPosition,
    buf8_GetFormat,
    buf8_GetVolume,
    buf8_GetPan,
    buf8_GetFrequency,
    buf8_GetStatus,
    buf8_Initialize,
    buf8_Lock,
    buf8_Play,
    buf8_SetCurrentPosition,
    buf8_SetFormat,
    buf8_SetVolume,
    buf8_SetPan,
    buf8_SetFrequency,
    buf8_Stop,
    buf8_Unlock,
    buf8_Restore,
    buf8_SetFX,
    buf8_AcquireResources,
    buf8_GetObjectInPath,
};

/* IDirectSoundNotify::QueryInterface. */
static HRESULT STDMETHODCALLTYPE ntf_QueryInterface(IDirectSoundNotify FAR *This, REFIID riid,
                                                    LPVOID FAR *out) {
  ds_enter();
  return ds_leave(buffer_qi(notify_of(This), riid, out));
}

/* IDirectSoundNotify::AddRef. */
static ULONG STDMETHODCALLTYPE ntf_AddRef(IDirectSoundNotify FAR *This) {
  ULONG r;
  ds_enter();
  r = ++notify_of(This)->ref;
  ds_leave(DS_OK);
  return r;
}

/* IDirectSoundNotify::Release. */
static ULONG STDMETHODCALLTYPE ntf_Release(IDirectSoundNotify FAR *This) {
  ULONG r;
  ds_enter();
  r = buffer_release(notify_of(This));
  ds_leave(DS_OK);
  return r;
}

/* IDirectSoundNotify::SetNotificationPositions. The buffer must be
 * stopped. n = 0 removes the positions. */
static HRESULT STDMETHODCALLTYPE ntf_SetNotificationPositions(IDirectSoundNotify FAR *This, DWORD n,
                                                              LPCDSBPOSITIONNOTIFY pos) {
  ds_buffer *b = notify_of(This);
  DSBPOSITIONNOTIFY *copy = NULL;
  DWORD i, size = b->frames * b->frame;
  ds_enter();
  if (n && !pos)
    return ds_leave(DSERR_INVALIDPARAM);
  if (b->playing)
    return ds_leave(DSERR_INVALIDCALL);
  for (i = 0; i < n; i++)
    if (pos[i].dwOffset != DSBPN_OFFSETSTOP && pos[i].dwOffset >= size)
      return ds_leave(DSERR_INVALIDPARAM);
  if (n) {
    if (n > 0x1000)
      return ds_leave(DSERR_INVALIDPARAM);
    copy = (DSBPOSITIONNOTIFY *)malloc(sizeof(*copy) * (size_t)n);
    if (!copy)
      return ds_leave(DSERR_OUTOFMEMORY);
    memcpy(copy, pos, sizeof(*copy) * (size_t)n);
  }
  free(b->notify);
  b->notify = copy;
  b->nnotify = n;
  return ds_leave(DS_OK);
}

static const IDirectSoundNotifyVtbl ntf_vtbl = {
    ntf_QueryInterface,
    ntf_AddRef,
    ntf_Release,
    ntf_SetNotificationPositions,
};

/* Makes a buffer with the interface tables and adds it to the list. */
static ds_buffer *buffer_new(ds_object *ds) {
  ds_buffer *b = (ds_buffer *)calloc(1, sizeof(*b));
  if (!b)
    return NULL;
  b->iface.lpVtbl = (void *)&buf_vtbl;   /* const in some headers only */
  b->iface8.lpVtbl = (void *)&buf8_vtbl; /* const in some headers only */
  b->i3d.lpVtbl = (void *)&ds3d_buffer_vtbl;
  b->ilistener.lpVtbl = (void *)&ds3d_listener_vtbl;
  b->inotify.lpVtbl = (void *)&ntf_vtbl;
  b->ref = 1;
  b->ds = ds;
  ds3d_buffer_init(b);
  return b;
}

/* Puts b in the list of buffers. */
static void buffer_link(ds_buffer *b) {
  b->next = ds_dev.buffers;
  ds_dev.buffers = b;
  ds_object_addref(b->ds);
}

/* Makes a buffer for CreateSoundBuffer. */
HRESULT ds_buffer_create(ds_object *ds, LPCDSBUFFERDESC desc, ds_buffer **out) {
  ds_buffer *b;
  ds_data *d;
  const WAVEFORMATEX *fmt;
  DWORD bytes, flags = desc->dwFlags;
  if (desc->dwSize != sizeof(DSBUFFERDESC) && desc->dwSize != sizeof(DSBUFFERDESC1))
    return DSERR_INVALIDPARAM;
  if (flags & DSBCAPS_LOCHARDWARE)
    return DSERR_INVALIDCALL;
  if (flags & DSBCAPS_PRIMARYBUFFER) {
    if (desc->dwBufferBytes || desc->lpwfxFormat ||
        (flags & (DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLPOSITIONNOTIFY)))
      return DSERR_INVALIDPARAM;
    fmt = &ds_dev.primary_fmt;
    bytes = fmt->nSamplesPerSec / 4 * fmt->nBlockAlign;
  } else {
    if (!valid_format(desc->lpwfxFormat))
      return DSERR_BADFORMAT;
    fmt = desc->lpwfxFormat;
    bytes = desc->dwBufferBytes - desc->dwBufferBytes % fmt->nBlockAlign;
    if (desc->dwBufferBytes < DSBSIZE_MIN || desc->dwBufferBytes > DSBSIZE_MAX || !bytes)
      return DSERR_INVALIDPARAM;
    /* A buffer with effects has DSBSIZE_FX_MIN milliseconds or more. */
    if ((flags & DSBCAPS_CTRLFX) &&
        bytes / fmt->nBlockAlign < (DWORD)(fmt->nSamplesPerSec / 1000 * DSBSIZE_FX_MIN))
      return DSERR_BUFFERTOOSMALL;
    /* DirectSound 8 has 3D sound for mono buffers only. */
    if (ds->ver8 && (flags & DSBCAPS_CTRL3D) && fmt->nChannels != 1)
      return DSERR_INVALIDPARAM;
  }
  /* The effects are a control of DirectSound 8, on secondary buffers. */
  if ((flags & DSBCAPS_CTRLFX) && (!ds->ver8 || (flags & DSBCAPS_PRIMARYBUFFER)))
    return DSERR_INVALIDPARAM;
#if defined(SGFX_WINDOWS) && !defined(_WIN32)
  /* Win16: a buffer is one segment. */
  if (bytes > 65536UL)
    return DSERR_OUTOFMEMORY;
#endif
  b = buffer_new(ds);
  d = (ds_data *)calloc(1, sizeof(*d));
  if (!b || !d || !(d->bytes = (unsigned char *)sgfx_big_alloc((long)bytes))) {
    free(b);
    free(d);
    return DSERR_OUTOFMEMORY;
  }
  d->size = bytes;
  d->ref = 1;
  b->data = d;
  b->primary = (flags & DSBCAPS_PRIMARYBUFFER) != 0;
  b->flags = flags & ~(DWORD)DSBCAPS_LOCSOFTWARE;
  memcpy(&b->fmt, fmt, sizeof(WAVEFORMATEX) - sizeof(WORD));
  b->fmt.cbSize = 0;
  b->frame = fmt->nBlockAlign;
  b->frames = bytes / b->frame;
  buffer_link(b);
  *out = b;
  return DS_OK;
}

/* Makes a duplicate of a secondary buffer: the same bytes, format and
 * controls, stopped at position 0. */
HRESULT ds_buffer_duplicate(ds_object *ds, ds_buffer *src, ds_buffer **out) {
  ds_buffer *b;
  /* A buffer with effects cannot have a duplicate. */
  if (src->primary || (src->flags & DSBCAPS_CTRLFX))
    return DSERR_INVALIDCALL;
  b = buffer_new(ds);
  if (!b)
    return DSERR_OUTOFMEMORY;
  b->data = src->data;
  b->data->ref++;
  b->flags = src->flags;
  b->fmt = src->fmt;
  b->frame = src->frame;
  b->frames = src->frames;
  b->volume = src->volume;
  b->pan = src->pan;
  b->freq = src->freq;
  b->cur3d = src->cur3d;
  b->def3d = src->def3d;
  buffer_link(b);
  *out = b;
  return DS_OK;
}
