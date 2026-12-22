/* instdl.c - the downloads of the instruments of collections to a port
 * (IDirectMusicPort::DownloadInstrument and UnloadInstrument) and
 * IDirectMusicDownloadedInstrument.
 *
 * Each wave of a collection goes to a port once: the instruments that
 * use it share it, and the port unloads it when the last of them
 * unloads.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>

#include "dmusic_int.h"

#define DLI(p) DM_CONTAINER(p, dm_dlinst, iface)

/* The state of one DownloadInstrument call. */
typedef struct dl_job {
  dm_port *port;
  dm_collection *coll;
  dm_dlinst *dli;
  int cap;
} dl_job;

/* Releases one use of a wave, and unloads it after the last use. */
static void wave_release(dm_port *p, dm_pwave *w) {
  dm_pwave **pp;
  if (--w->refs)
    return;
  dm_synth_unload(p->synth, w->id);
  for (pp = &p->waves; *pp; pp = &(*pp)->next)
    if (*pp == w) {
      *pp = w->next;
      break;
    }
  free(w);
}

/* Adds a wave to the waves of a downloaded instrument. */
static int dli_add(dl_job *j, dm_pwave *w) {
  dm_dlinst *d = j->dli;
  int k;
  for (k = 0; k < d->nwaves; k++)
    if (d->waves[k] == w)
      return 1;
  if (d->nwaves == j->cap) {
    int cap = j->cap ? j->cap * 2 : 8;
    dm_pwave **a = (dm_pwave **)realloc(d->waves, (size_t)cap * sizeof(*a));
    if (!a)
      return 0;
    d->waves = a;
    j->cap = cap;
  }
  d->waves[d->nwaves++] = w;
  w->refs++;
  return 1;
}

/* Gives the download ID of the wave at a pool index (the callback of
 * dm_collection_build_inst). It downloads the wave the first time. */
static DWORD wave_id(void *ctx, ULONG pool) {
  dl_job *j = (dl_job *)ctx;
  dm_port *p = j->port;
  dm_pwave *w;
  void *data;
  DWORD size;
  for (w = p->waves; w; w = w->next)
    if (w->serial == j->coll->serial && w->pool == pool)
      return dli_add(j, w) ? w->id : 0;
  w = (dm_pwave *)calloc(1, sizeof(*w));
  if (!w)
    return 0;
  w->serial = j->coll->serial;
  w->pool = pool;
  w->id = p->next_id++;
  if (FAILED(dm_collection_build_wave(j->coll, pool, w->id, &data, &size))) {
    free(w);
    return 0;
  }
  if (FAILED(dm_synth_download(p->synth, data, size))) {
    free(data);
    free(w);
    return 0;
  }
  free(data);
  w->next = p->waves;
  p->waves = w;
  if (!dli_add(j, w)) {
    w->refs = 1;
    wave_release(p, w);
    return 0;
  }
  return w->id;
}

/* Releases the waves of a downloaded instrument. */
static void dli_drop_waves(dm_dlinst *d) {
  int k;
  for (k = 0; k < d->nwaves; k++)
    wave_release(d->port, d->waves[k]);
  free(d->waves);
  d->waves = NULL;
  d->nwaves = 0;
}

static HRESULT STDMETHODCALLTYPE dli_QueryInterface(IDirectMusicDownloadedInstrument FAR *This,
                                                    REFIID iid, LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (!dm_guid_equal(iid, &dm_iid_unknown) &&
      !dm_guid_equal(iid, &IID_IDirectMusicDownloadedInstrument)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  DLI(This)->ref++;
  *out = This;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE dli_AddRef(IDirectMusicDownloadedInstrument FAR *This) {
  return ++DLI(This)->ref;
}

/* The release keeps the instrument in the port: only UnloadInstrument
 * removes it. */
static ULONG STDMETHODCALLTYPE dli_Release(IDirectMusicDownloadedInstrument FAR *This) {
  dm_dlinst *d = DLI(This);
  ULONG n = --d->ref;
  if (n)
    return n;
  free(d->waves);
  IDirectMusicPort_Release(&d->port->iface);
  free(d);
  return 0;
}

static const IDirectMusicDownloadedInstrumentVtbl dli_vtbl = {
    dli_QueryInterface,
    dli_AddRef,
    dli_Release,
};

HRESULT dm_port_download_instrument(dm_port *p, IDirectMusicInstrument FAR *inst,
                                    IDirectMusicDownloadedInstrument FAR *FAR *out,
                                    const DMUS_NOTERANGE *ranges, DWORD nranges) {
  dm_instrument *in = dm_instrument_of(inst);
  dl_job j;
  void *data;
  DWORD size, id;
  HRESULT hr;
  if (!inst || !out || (nranges && !ranges))
    return E_POINTER;
  *out = NULL;
  if (!in)
    return E_INVALIDARG;
  j.port = p;
  j.coll = in->coll;
  j.cap = 0;
  j.dli = (dm_dlinst *)calloc(1, sizeof(dm_dlinst));
  if (!j.dli)
    return E_OUTOFMEMORY;
  dm_enter();
  id = p->next_id++;
  hr = dm_collection_build_inst(in->coll, in->index, in->patch, ranges, nranges, wave_id, &j, id,
                                &data, &size);
  if (SUCCEEDED(hr)) {
    hr = dm_synth_download(p->synth, data, size);
    free(data);
  }
  if (FAILED(hr)) {
    dli_drop_waves(j.dli);
    free(j.dli);
    return dm_leave(hr);
  }
  j.dli->iface.lpVtbl = (void *)&dli_vtbl;
  j.dli->ref = 1;
  j.dli->port = p;
  j.dli->id = id;
  j.dli->loaded = 1;
  IDirectMusicPort_AddRef(&p->iface);
  *out = &j.dli->iface;
  return dm_leave(S_OK);
}

HRESULT dm_port_unload_instrument(dm_port *p, IDirectMusicDownloadedInstrument FAR *inst) {
  dm_dlinst *d;
  if (!inst)
    return E_POINTER;
  if ((const void *)inst->lpVtbl != (const void *)&dli_vtbl)
    return DMUS_E_NOT_DOWNLOADED_TO_PORT;
  d = DLI(inst);
  if (d->port != p || !d->loaded)
    return DMUS_E_NOT_DOWNLOADED_TO_PORT;
  dm_enter();
  dm_synth_unload(p->synth, d->id);
  dli_drop_waves(d);
  d->loaded = 0;
  return dm_leave(S_OK);
}

void dm_port_free_waves(dm_port *p) {
  while (p->waves) {
    dm_pwave *w = p->waves;
    p->waves = w->next;
    free(w);
  }
}
