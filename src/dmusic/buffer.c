/* buffer.c - the buffers of DirectMusic (IDirectMusicBuffer).
 *
 * A buffer holds events in the format of dmusbuff.h: a DMUS_EVENTHEADER,
 * the bytes of the event, and padding to a multiple of 8 bytes. The
 * time of an event is the start time of the buffer plus rtDelta. The
 * buffer keeps the start time at the time of its first event.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

/* The size of a buffer when the description gives 0. */
#define DEFAULT_BYTES 1024

typedef struct dm_buffer {
  IDirectMusicBuffer iface;
  ULONG ref;
  BYTE *data;
  DWORD max, used, read;
  REFERENCE_TIME start;
  GUID format;
} dm_buffer;

#define BUF(p) DM_CONTAINER(p, dm_buffer, iface)

static const IDirectMusicBufferVtbl buffer_vtbl;

int dm_buffer_data(IDirectMusicBuffer *b, const BYTE **data, DWORD *size, REFERENCE_TIME *start) {
  dm_buffer *d;
  if (!b || b->lpVtbl != &buffer_vtbl)
    return 0;
  d = BUF(b);
  *data = d->data;
  *size = d->used;
  *start = d->start;
  return 1;
}

static HRESULT STDMETHODCALLTYPE buf_QueryInterface(IDirectMusicBuffer FAR *This, REFIID iid,
                                                    LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (!dm_guid_equal(iid, &dm_iid_unknown) && !dm_guid_equal(iid, &IID_IDirectMusicBuffer)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  BUF(This)->ref++;
  *out = This;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE buf_AddRef(IDirectMusicBuffer FAR *This) { return ++BUF(This)->ref; }

static ULONG STDMETHODCALLTYPE buf_Release(IDirectMusicBuffer FAR *This) {
  dm_buffer *b = BUF(This);
  ULONG n = --b->ref;
  if (!n) {
    free(b->data);
    free(b);
  }
  return n;
}

static HRESULT STDMETHODCALLTYPE buf_Flush(IDirectMusicBuffer FAR *This) {
  dm_buffer *b = BUF(This);
  b->used = b->read = 0;
  b->start = 0;
  return S_OK;
}

/* Gives the header of the event at a byte of the buffer. */
static DMUS_EVENTHEADER *event_at(dm_buffer *b, DWORD at) {
  return (DMUS_EVENTHEADER *)(void *)(b->data + at);
}

static HRESULT STDMETHODCALLTYPE buf_TotalTime(IDirectMusicBuffer FAR *This, LPREFERENCE_TIME t) {
  dm_buffer *b = BUF(This);
  REFERENCE_TIME last = 0;
  DWORD at = 0;
  if (!t)
    return E_POINTER;
  while (at < b->used) {
    DMUS_EVENTHEADER *e = event_at(b, at);
    if (e->rtDelta > last)
      last = e->rtDelta;
    at += DMUS_EVENT_SIZE(e->cbEvent);
  }
  *t = last;
  return S_OK;
}

/* Adds an event with cb bytes at the time rt. */
static HRESULT pack(dm_buffer *b, REFERENCE_TIME rt, DWORD group, DWORD cb, const BYTE *bytes,
                    DWORD flags) {
  DWORD n = DMUS_EVENT_SIZE(cb);
  DMUS_EVENTHEADER *e;
  if (b->max - b->used < n)
    return E_OUTOFMEMORY;
  if (!b->used)
    b->start = rt;
  /* An event before the start time moves the start time back. */
  if (rt < b->start) {
    DWORD at = 0;
    while (at < b->used) {
      DMUS_EVENTHEADER *o = event_at(b, at);
      o->rtDelta += b->start - rt;
      at += DMUS_EVENT_SIZE(o->cbEvent);
    }
    b->start = rt;
  }
  e = event_at(b, b->used);
  memset(e, 0, n);
  e->cbEvent = cb;
  e->dwChannelGroup = group;
  e->rtDelta = rt - b->start;
  e->dwFlags = flags;
  memcpy(e + 1, bytes, cb);
  b->used += n;
  return S_OK;
}

/* Gives the length of a short MIDI message from its status byte. */
static DWORD msg_len(BYTE status) {
  switch (status & 0xF0) {
  case 0xC0:
  case 0xD0:
    return 2;
  case 0xF0:
    return status == 0xF1 || status == 0xF3 ? 2 : status == 0xF2 ? 3 : 1;
  default:
    return 3;
  }
}

static HRESULT STDMETHODCALLTYPE buf_PackStructured(IDirectMusicBuffer FAR *This, REFERENCE_TIME rt,
                                                    DWORD group, DWORD msg) {
  BYTE bytes[4];
  bytes[0] = (BYTE)msg;
  bytes[1] = (BYTE)(msg >> 8);
  bytes[2] = (BYTE)(msg >> 16);
  bytes[3] = 0;
  if (!(bytes[0] & 0x80))
    return DMUS_E_INVALID_EVENT;
  return pack(BUF(This), rt, group, msg_len(bytes[0]), bytes, DMUS_EVENT_STRUCTURED);
}

static HRESULT STDMETHODCALLTYPE buf_PackUnstructured(IDirectMusicBuffer FAR *This,
                                                      REFERENCE_TIME rt, DWORD group, DWORD cb,
                                                      LPBYTE bytes) {
  if (!bytes || !cb)
    return E_POINTER;
  return pack(BUF(This), rt, group, cb, bytes, 0);
}

static HRESULT STDMETHODCALLTYPE buf_ResetReadPtr(IDirectMusicBuffer FAR *This) {
  BUF(This)->read = 0;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_GetNextEvent(IDirectMusicBuffer FAR *This, LPREFERENCE_TIME rt,
                                                  LPDWORD group, LPDWORD len, LPBYTE FAR *data) {
  dm_buffer *b = BUF(This);
  DMUS_EVENTHEADER *e;
  if (b->read >= b->used)
    return S_FALSE;
  e = event_at(b, b->read);
  if (rt)
    *rt = b->start + e->rtDelta;
  if (group)
    *group = e->dwChannelGroup;
  if (len)
    *len = e->cbEvent;
  if (data)
    *data = (LPBYTE)(e + 1);
  b->read += DMUS_EVENT_SIZE(e->cbEvent);
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_GetRawBufferPtr(IDirectMusicBuffer FAR *This,
                                                     LPBYTE FAR *data) {
  if (!data)
    return E_POINTER;
  *data = BUF(This)->data;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_GetStartTime(IDirectMusicBuffer FAR *This,
                                                  LPREFERENCE_TIME rt) {
  dm_buffer *b = BUF(This);
  if (!rt)
    return E_POINTER;
  if (!b->used)
    return DMUS_E_BUFFER_EMPTY;
  *rt = b->start;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_GetUsedBytes(IDirectMusicBuffer FAR *This, LPDWORD cb) {
  if (!cb)
    return E_POINTER;
  *cb = BUF(This)->used;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_GetMaxBytes(IDirectMusicBuffer FAR *This, LPDWORD cb) {
  if (!cb)
    return E_POINTER;
  *cb = BUF(This)->max;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_GetBufferFormat(IDirectMusicBuffer FAR *This, LPGUID g) {
  if (!g)
    return E_POINTER;
  *g = BUF(This)->format;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_SetStartTime(IDirectMusicBuffer FAR *This, REFERENCE_TIME rt) {
  BUF(This)->start = rt;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE buf_SetUsedBytes(IDirectMusicBuffer FAR *This, DWORD cb) {
  dm_buffer *b = BUF(This);
  if (cb > b->max)
    return DMUS_E_BUFFER_FULL;
  b->used = cb;
  return S_OK;
}

static const IDirectMusicBufferVtbl buffer_vtbl = {
    buf_QueryInterface, buf_AddRef,          buf_Release,          buf_Flush,
    buf_TotalTime,      buf_PackStructured,  buf_PackUnstructured, buf_ResetReadPtr,
    buf_GetNextEvent,   buf_GetRawBufferPtr, buf_GetStartTime,     buf_GetUsedBytes,
    buf_GetMaxBytes,    buf_GetBufferFormat, buf_SetStartTime,     buf_SetUsedBytes,
};

HRESULT dm_buffer_create(const DMUS_BUFFERDESC *desc, IDirectMusicBuffer **out) {
  static const GUID null_guid = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};
  dm_buffer *b;
  if (!desc || !out)
    return E_POINTER;
  if (desc->dwSize < sizeof(*desc))
    return E_INVALIDARG;
  if (!dm_guid_equal(&desc->guidBufferFormat, &null_guid) &&
      !dm_guid_equal(&desc->guidBufferFormat, &KSDATAFORMAT_SUBTYPE_DIRECTMUSIC))
    return E_INVALIDARG;
  b = (dm_buffer *)calloc(1, sizeof(*b));
  if (!b)
    return E_OUTOFMEMORY;
  b->max = desc->cbBuffer ? QWORD_ALIGN(desc->cbBuffer) : DEFAULT_BYTES;
  b->data = (BYTE *)malloc(b->max);
  if (!b->data) {
    free(b);
    return E_OUTOFMEMORY;
  }
  b->iface.lpVtbl = (void *)&buffer_vtbl; /* const in some headers only */
  b->ref = 1;
  b->format = KSDATAFORMAT_SUBTYPE_DIRECTMUSIC;
  *out = &b->iface;
  return S_OK;
}
