/* dvoice.c - DirectPlay Voice: the common part of the client and the
 * server, the wire messages, the test object and DirectPlayVoiceCreate.
 *
 * The voice objects use a DirectPlay 8 object as the transport. Voice
 * messages travel on the voice channel of the session engine (see
 * dp8_voice in dp8_int.h). The engine calls the hooks with its state
 * locked; the methods lock the same state with dp_enter.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dvoice_int.h"

/* ---- The wire messages ---- */

void dv_put8(dv_wr *w, BYTE v) {
  if (w->n < sizeof(w->b))
    w->b[w->n++] = v;
}

void dv_put16(dv_wr *w, WORD v) {
  dv_put8(w, (BYTE)(v & 0xFF));
  dv_put8(w, (BYTE)(v >> 8));
}

void dv_put32(dv_wr *w, DWORD v) {
  dv_put16(w, (WORD)(v & 0xFFFF));
  dv_put16(w, (WORD)(v >> 16));
}

void dv_putbytes(dv_wr *w, const void *p, DWORD n) {
  if (n <= sizeof(w->b) - w->n) {
    memcpy(w->b + w->n, p, (size_t)n);
    w->n += n;
  }
}

BYTE dv_get8(dv_rd *r) {
  if (!r->n) {
    r->err = 1;
    return 0;
  }
  r->n--;
  return *r->p++;
}

WORD dv_get16(dv_rd *r) {
  WORD lo = dv_get8(r);
  return (WORD)(lo | (dv_get8(r) << 8));
}

DWORD dv_get32(dv_rd *r) {
  DWORD lo = dv_get16(r);
  return lo | ((DWORD)dv_get16(r) << 16);
}

const BYTE *dv_getbytes(dv_rd *r, DWORD n) {
  const BYTE *p = r->p;
  if (r->n < n) {
    r->err = 1;
    return NULL;
  }
  r->p += n;
  r->n -= n;
  return p;
}

/* ---- The player queue ---- */

void dv_queue_put(dv_queue *q, const short *frame, unsigned long now) {
  if (q->count == DV_QUEUE) {
    q->head = (q->head + 1) % DV_QUEUE;
    q->count--;
  }
  memcpy(q->frame[(q->head + q->count) % DV_QUEUE], frame, sizeof(q->frame[0]));
  q->count++;
  q->last = now;
}

const short *dv_queue_take(dv_queue *q, unsigned long now) {
  const short *f;
  /* Two frames of margin absorb the variation of the network delay. A
   * last frame plays after one period. */
  if (q->count >= 2 || (q->count && now - q->last >= DV_FRAME_MS))
    q->ready = 1;
  if (!q->ready || !q->count) {
    q->ready = 0;
    return NULL;
  }
  f = q->frame[q->head];
  q->head = (q->head + 1) % DV_QUEUE;
  q->count--;
  return f;
}

/* ---- The common part ---- */

unsigned long dv_ticks(void) { return dp_ticks(); }

/* The hooks that the engine calls: they go to the functions of the
 * kind of object. */
static void hook_recv(void *ctx, DPNID from, const BYTE *data, DWORD size) {
  dv_base *b = (dv_base *)ctx;
  dv_rd r;
  BYTE type;
  r.p = data;
  r.n = size;
  r.err = 0;
  type = dv_get8(&r);
  if (!r.err)
    b->kind->recv(b, from, &r, type);
}

static void hook_gone(void *ctx, DPNID player) {
  dv_base *b = (dv_base *)ctx;
  b->kind->gone(b, player);
}

static void hook_ended(void *ctx, HRESULT hr) {
  dv_base *b = (dv_base *)ctx;
  b->kind->ended(b, hr);
  /* After Close, the engine does not pump this transport again. */
  dv_dispatch(b);
}

static void hook_pump(void *ctx) {
  dv_base *b = (dv_base *)ctx;
  b->kind->pump(b);
  dv_dispatch(b);
}

void dv_base_init(dv_base *b, const dv_kind *kind) {
  memset(b, 0, sizeof(*b));
  b->kind = kind;
  b->ref = 1;
  b->hook.ctx = b;
  b->hook.recv = hook_recv;
  b->hook.gone = hook_gone;
  b->hook.ended = hook_ended;
  b->hook.pump = hook_pump;
}

HRESULT dv_query(dv_base *b, void *self, REFIID riid, LPVOID FAR *out) {
  if (!out)
    return DVERR_INVALIDPOINTER;
  *out = NULL;
  if (!memcmp(riid, &dp_iid_unknown, sizeof(GUID)) || !memcmp(riid, b->kind->iid, sizeof(GUID))) {
    dv_addref(b);
    *out = self;
    return DV_OK;
  }
  return DVERR_NOINTERFACE;
}

ULONG dv_addref(dv_base *b) {
  ULONG n;
  dp_enter();
  n = ++b->ref;
  dp_leave(DV_OK);
  return n;
}

ULONG dv_release(dv_base *b) {
  ULONG n;
  dp_enter();
  n = --b->ref;
  if (!n)
    b->kind->destroy(b);
  dp_leave(DV_OK);
  return n;
}

void dv_base_free(dv_base *b) {
  dv_detach(b);
  while (b->head) {
    dv_ev *e = b->head;
    b->head = e->next;
    free(e);
  }
  b->tail = NULL;
  free(b->mask);
  b->mask = NULL;
}

HRESULT dv_set_notify_mask(dv_base *b, LPDWORD mask, DWORD n) {
  DWORD i, *copy = NULL;
  if (n && !mask)
    return DVERR_INVALIDPOINTER;
  if (!n && mask)
    return DVERR_INVALIDPARAM;
  for (i = 0; i < n; i++)
    if (mask[i] < DVMSGID_MINBASE || mask[i] > DVMSGID_MAXBASE)
      return DVERR_INVALIDPARAM;
  if (n) {
    copy = (DWORD *)malloc(n * sizeof(DWORD));
    if (!copy)
      return DVERR_OUTOFMEMORY;
    memcpy(copy, mask, n * sizeof(DWORD));
  }
  free(b->mask);
  b->mask = copy;
  b->nmask = n;
  return DV_OK;
}

HRESULT dv_initialize(dv_base *b, IUnknown FAR *transport, PDVMESSAGEHANDLER handler, PVOID ctx,
                      LPDWORD mask, DWORD nmask) {
  dp8_obj *o = dp8_from_iface(transport);
  HRESULT hr;
  if (!transport)
    return DVERR_INVALIDPOINTER;
  if (!o)
    return DVERR_INVALIDOBJECT;
  if (b->dp8)
    return DVERR_INITIALIZED;
  if (!handler && mask)
    return DVERR_NOCALLBACK;
  if (o->state == DP8_NEW)
    return DVERR_TRANSPORTNOTINIT;
  if (!dp8_in_session(o))
    return DVERR_TRANSPORTNOSESSION;
  if (!o->me)
    return DVERR_TRANSPORTNOPLAYER;
  hr = b->kind->check(o);
  if (FAILED(hr))
    return hr;
  hr = dv_set_notify_mask(b, mask, nmask);
  if (FAILED(hr))
    return hr;
  if (FAILED(dp8_voice_attach(o, b->kind->slot, &b->hook)))
    return b->kind->slot == DP8_VOICE_SERVER ? DVERR_HOSTING : DVERR_INITIALIZED;
  /* The voice object keeps a reference to the transport. */
  o->ref++;
  b->dp8 = o;
  b->handler = handler;
  b->user = ctx;
  return DV_OK;
}

void dv_detach(dv_base *b) {
  dp8_obj *o = b->dp8;
  if (!o)
    return;
  dp8_voice_attach(o, b->kind->slot, NULL);
  b->dp8 = NULL;
  dp8_release(o);
}

/* Gives 1 when the notify mask lets a message through. */
static int mask_has(const dv_base *b, DWORD type) {
  DWORD i;
  if (!b->nmask)
    return 1;
  for (i = 0; i < b->nmask; i++)
    if (b->mask[i] == type)
      return 1;
  return 0;
}

/* Allocates a message and puts it at the end of the queue. */
static dv_ev *post_block(dv_base *b, DWORD type, const void *msg, DWORD size, DWORD extra) {
  dv_ev *e;
  if (!b->handler || !mask_has(b, type))
    return NULL;
  e = (dv_ev *)malloc(sizeof(dv_ev) + (size_t)size + (size_t)extra);
  if (!e)
    return NULL;
  e->next = NULL;
  e->type = type;
  memcpy(e + 1, msg, (size_t)size);
  if (b->tail)
    b->tail->next = e;
  else
    b->head = e;
  b->tail = e;
  return e;
}

void dv_post(dv_base *b, DWORD type, const void *msg, DWORD size) {
  post_block(b, type, msg, size, 0);
}

void dv_post_targets(dv_base *b, const DVID *t, DWORD n) {
  DVMSG_SETTARGETS m;
  dv_ev *e;
  m.dwSize = sizeof(m);
  m.dwNumTargets = n;
  m.pdvidTargets = NULL;
  e = post_block(b, DVMSGID_SETTARGETS, &m, sizeof(m), n * (DWORD)sizeof(DVID));
  if (e && n)
    memcpy((BYTE *)(e + 1) + sizeof(m), t, n * sizeof(DVID));
}

void dv_dispatch(dv_base *b) {
  dv_ev *e;
  if (b->dispatching)
    return;
  b->dispatching = 1;
  /* The handler can release the object: keep a reference. */
  b->ref++;
  while ((e = b->head) != NULL) {
    b->head = e->next;
    if (!b->head)
      b->tail = NULL;
    if (e->type == DVMSGID_SETTARGETS) {
      DVMSG_SETTARGETS *m = (DVMSG_SETTARGETS *)(void *)(e + 1);
      m->pdvidTargets = m->dwNumTargets ? (PDVID)(void *)(m + 1) : NULL;
    }
    if (b->handler)
      b->handler(b->user, e->type, e + 1);
    free(e);
  }
  b->dispatching = 0;
  if (b->ref == 1) {
    b->ref = 2;
    dv_release(b);
    return;
  }
  b->ref--;
}

HRESULT dv_send(dv_base *b, DVID to, const dv_wr *w, int reliable) {
  if (!b->dp8)
    return DVERR_NOTINITIALIZED;
  return SUCCEEDED(dp8_voice_send(b->dp8, to, w->b, w->n, reliable)) ? DV_OK : DVERR_SENDERROR;
}

int dv_wait(dv_base *b, int (*done)(dv_base *b), unsigned long ms) {
  unsigned long start = dv_ticks();
  while (!done(b)) {
    if (dv_ticks() - start >= ms)
      return 0;
    dp_pump_all();
    dp_sleep();
  }
  return 1;
}

int dv_target_has(dv_base *b, DVID t, DVID player) {
  dp_object *dp = b->dp8 ? b->dp8->dp : NULL;
  if (t == DVID_ALLPLAYERS || t == player)
    return 1;
  return dp && dp_group(dp, t) && dp_in_group(dp, t, player, 0);
}

HRESULT dv_check_targets(dv_base *b, const DVID *t, DWORD n, DWORD flags) {
  DWORD i;
  if (flags)
    return DVERR_INVALIDFLAGS;
  if (n && !t)
    return DVERR_INVALIDPOINTER;
  if (n > 64)
    return DVERR_INVALIDPARAM;
  for (i = 0; i < n; i++) {
    DWORD j;
    if (t[i] == DVID_ALLPLAYERS && n > 1)
      return DVERR_INVALIDTARGET;
    if (t[i] != DVID_ALLPLAYERS && !dp_ent_find(b->dp8->dp, t[i]))
      return DVERR_INVALIDTARGET;
    for (j = 0; j < i; j++)
      if (t[j] == t[i])
        return DVERR_INVALIDTARGET;
  }
  return DV_OK;
}

HRESULT dv_get_targets(const DVID *t, DWORD n, PDVID out, LPDWORD count, DWORD flags) {
  if (flags)
    return DVERR_INVALIDFLAGS;
  if (!count || (*count && !out))
    return DVERR_INVALIDPOINTER;
  if (*count < n) {
    *count = n;
    return DVERR_BUFFERTOOSMALL;
  }
  *count = n;
  if (n)
    memcpy(out, t, n * sizeof(DVID));
  return DV_OK;
}

HRESULT dv_copy_targets(DVID **dst, DWORD *dn, const DVID *src, DWORD n) {
  DVID *copy = NULL;
  if (n) {
    copy = (DVID *)malloc(n * sizeof(DVID));
    if (!copy)
      return DVERR_OUTOFMEMORY;
    memcpy(copy, src, n * sizeof(DVID));
  }
  free(*dst);
  *dst = copy;
  *dn = n;
  return DV_OK;
}

void dv_voice_format(WAVEFORMATEX *f) {
  memset(f, 0, sizeof(*f));
  f->wFormatTag = WAVE_FORMAT_PCM;
  f->nChannels = 1;
  f->nSamplesPerSec = DV_RATE;
  f->wBitsPerSample = 16;
  f->nBlockAlign = 2;
  f->nAvgBytesPerSec = DV_RATE * 2;
}

/* ---- The test object ---- */

typedef struct dv_test {
  IDirectPlayVoiceTest iface;
  ULONG ref;
} dv_test;

#define TEST(p) ((dv_test *)(void *)(p))

/* IDirectPlayVoiceTest::QueryInterface. */
static HRESULT STDMETHODCALLTYPE test_QueryInterface(IDirectPlayVoiceTest FAR *This, REFIID riid,
                                                     LPVOID FAR *out) {
  if (!out)
    return DVERR_INVALIDPOINTER;
  *out = NULL;
  if (memcmp(riid, &dp_iid_unknown, sizeof(GUID)) &&
      memcmp(riid, &IID_IDirectPlayVoiceTest, sizeof(GUID)))
    return DVERR_NOINTERFACE;
  TEST(This)->ref++;
  *out = This;
  return DV_OK;
}

/* IDirectPlayVoiceTest::AddRef. */
static ULONG STDMETHODCALLTYPE test_AddRef(IDirectPlayVoiceTest FAR *This) {
  return ++TEST(This)->ref;
}

/* IDirectPlayVoiceTest::Release. */
static ULONG STDMETHODCALLTYPE test_Release(IDirectPlayVoiceTest FAR *This) {
  ULONG n = --TEST(This)->ref;
  if (!n)
    free(TEST(This));
  return n;
}

/* IDirectPlayVoiceTest::CheckAudioSetup. softgfx has no setup wizard:
 * the test opens the devices and gives the result at once.
 *   playback, capture: the devices (NULL: the default devices)
 *   flags: DVFLAGS_QUERYONLY, DVFLAGS_ALLOWBACK */
static HRESULT STDMETHODCALLTYPE test_CheckAudioSetup(IDirectPlayVoiceTest FAR *This,
                                                      const GUID FAR *playback,
                                                      const GUID FAR *capture, HWND window,
                                                      DWORD flags) {
  LPDIRECTSOUND ds = NULL;
  LPDIRECTSOUNDCAPTURE dsc = NULL;
  LPDIRECTSOUNDCAPTUREBUFFER cb = NULL;
  DSCBUFFERDESC d;
  WAVEFORMATEX f;
  HRESULT hr = DV_HALFDUPLEX;
  (void)This;
  (void)window;
  if (flags & ~(DWORD)(DVFLAGS_QUERYONLY | DVFLAGS_ALLOWBACK))
    return DVERR_INVALIDFLAGS;
  if (FAILED(DirectSoundCreate(playback, &ds, NULL)))
    return DVERR_SOUNDINITFAILURE;
  /* The input device opens with the first capture buffer. */
  dv_voice_format(&f);
  memset(&d, 0, sizeof(d));
  d.dwSize = sizeof(DSCBUFFERDESC1);
  d.dwBufferBytes = DV_RATE * 2;
  d.lpwfxFormat = &f;
  if (SUCCEEDED(DirectSoundCaptureCreate(capture, &dsc, NULL))) {
    if (SUCCEEDED(IDirectSoundCapture_CreateCaptureBuffer(dsc, &d, &cb, NULL))) {
      hr = DV_FULLDUPLEX;
      IDirectSoundCaptureBuffer_Release(cb);
    }
    IDirectSoundCapture_Release(dsc);
  }
  IDirectSound_Release(ds);
  return hr;
}

static const IDirectPlayVoiceTestVtbl test_vtbl = {test_QueryInterface, test_AddRef, test_Release,
                                                   test_CheckAudioSetup};

/* ---- DirectPlayVoiceCreate ---- */

HRESULT WINAPI DirectPlayVoiceCreate(const GUID FAR *iid, void FAR *FAR *out, IUnknown FAR *outer) {
  if (!iid || !out)
    return DVERR_INVALIDPOINTER;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (!memcmp(iid, &IID_IDirectPlayVoiceClient, sizeof(GUID)))
    return dv_client_create(out);
  if (!memcmp(iid, &IID_IDirectPlayVoiceServer, sizeof(GUID)))
    return dv_server_create(out);
  if (!memcmp(iid, &IID_IDirectPlayVoiceTest, sizeof(GUID))) {
    dv_test *t = (dv_test *)calloc(1, sizeof(*t));
    if (!t)
      return DVERR_OUTOFMEMORY;
    t->iface.lpVtbl = (IDirectPlayVoiceTestVtbl *)&test_vtbl;
    t->ref = 1;
    *out = &t->iface;
    return DV_OK;
  }
  return DVERR_NOINTERFACE;
}
