/* collection.c - DLS collections (IDirectMusicCollection) and their
 * instruments (IDirectMusicInstrument).
 *
 * A collection keeps a copy of a DLS file (level 1 or level 2). It reads
 * the list of instruments, the pool table and the wave pool when it
 * loads. It makes the downloads of an instrument and of its waves when a
 * port downloads the instrument (instdl.c): the regions, the
 * articulations and the waves become the parts of
 * DMUS_DOWNLOADINFO_INSTRUMENT2 and DMUS_DOWNLOADINFO_WAVE downloads.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

#define COLL(p) DM_CONTAINER(p, dm_collection, iface)
#define COLL_P(p) DM_CONTAINER(p, dm_collection, ipersist)
#define INST(p) DM_CONTAINER(p, dm_instrument, iface)

/* The largest file that a collection loads from a stream. */
#define MAX_FILE 0x7FFFFFF0UL

/* The patch bits that a valid patch can have. */
#define PATCH_BITS (F_INSTRUMENT_DRUMS | 0x7F7F7FUL)

static DWORD next_serial = 1;

/* ---- Loading ---- */

/* Gives the patch of the Locale of an insh chunk: (MSB << 16) |
 * (LSB << 8) | program, with F_INSTRUMENT_DRUMS. */
static DWORD locale_patch(const BYTE *p) {
  DWORD bank = dm_rd32(p), program = dm_rd32(p + 4);
  return (bank & F_INSTRUMENT_DRUMS) | ((bank & 0x7F00UL) << 8) | ((bank & 0x7FUL) << 8) |
         (program & 0x7FUL);
}

/* Copies the INAM text of a list into a name. */
static void read_name(const dm_chunk *list, char *name, size_t size) {
  dm_chunk info, nam;
  size_t n;
  name[0] = 0;
  if (!dm_riff_find(list, DM_FOURCC_LIST, DM_FOURCC_INFO, &info) ||
      !dm_riff_find(&info, DM_FOURCC_INAM, 0, &nam))
    return;
  n = nam.size < size - 1 ? nam.size : size - 1;
  memcpy(name, nam.data, n);
  name[n] = 0;
}

/* Frees what a collection loaded. */
static void unload(dm_collection *c) {
  free(c->file);
  free(c->insts);
  c->file = NULL;
  c->insts = NULL;
  c->ninsts = 0;
  c->pool = NULL;
  c->pool_size = 0;
  c->cues = NULL;
  c->ncues = 0;
}

/* Reads a DLS file. The collection takes the file. */
static HRESULT parse(dm_collection *c, BYTE *file, DWORD size) {
  dm_riff r;
  dm_chunk top, lins, ins, insh, ptbl, wvpl;
  int n = 0;
  dm_riff_open(&r, file, size);
  if (!dm_riff_next(&r, &top) || top.id != DM_FOURCC_RIFF || top.type != FOURCC_DLS) {
    free(file);
    return DMUS_E_NOTADLSCOL;
  }
  unload(c);
  c->file = file;
  c->serial = next_serial++;
  /* The pool table and the wave pool. */
  if (dm_riff_find(&top, FOURCC_PTBL, 0, &ptbl) && ptbl.size >= 8) {
    DWORD head = dm_rd32(ptbl.data), cues = dm_rd32(ptbl.data + 4);
    if (head <= ptbl.size && cues <= (ptbl.size - head) / 4) {
      c->cues = ptbl.data + head;
      c->ncues = cues;
    }
  }
  if (dm_riff_find(&top, DM_FOURCC_LIST, FOURCC_WVPL, &wvpl)) {
    c->pool = wvpl.data;
    c->pool_size = wvpl.size;
  }
  /* The instruments. */
  if (dm_riff_find(&top, DM_FOURCC_LIST, FOURCC_LINS, &lins)) {
    dm_riff_open(&r, lins.data, lins.size);
    while (dm_riff_next(&r, &ins))
      n += ins.id == DM_FOURCC_LIST && ins.type == FOURCC_INS;
  }
  c->insts = (dm_cinst *)calloc((size_t)(n ? n : 1), sizeof(dm_cinst));
  if (!c->insts) {
    unload(c);
    return E_OUTOFMEMORY;
  }
  if (n) {
    dm_riff_open(&r, lins.data, lins.size);
    while (dm_riff_next(&r, &ins)) {
      dm_cinst *ci = &c->insts[c->ninsts];
      if (ins.id != DM_FOURCC_LIST || ins.type != FOURCC_INS ||
          !dm_riff_find(&ins, FOURCC_INSH, 0, &insh) || insh.size < 12)
        continue;
      ci->patch = locale_patch(insh.data + 4);
      ci->data = ins.data;
      ci->size = ins.size;
      read_name(&ins, ci->name, sizeof(ci->name));
      c->ninsts++;
    }
  }
  return S_OK;
}

/* Reads a whole RIFF file from a stream. */
static HRESULT read_stream(IStream FAR *s, BYTE **out, DWORD *out_size) {
  BYTE head[8];
  ULONG got = 0;
  DWORD size;
  BYTE *file;
  if (!s)
    return E_POINTER;
  if (FAILED(s->lpVtbl->Read(s, head, 8, &got)) || got != 8)
    return DMUS_E_CANNOTREAD;
  size = dm_rd32(head + 4);
  if (size > MAX_FILE - 8 || size < 4)
    return DMUS_E_NOTADLSCOL;
  file = (BYTE *)malloc(size + 8);
  if (!file)
    return E_OUTOFMEMORY;
  memcpy(file, head, 8);
  got = 0;
  if (FAILED(s->lpVtbl->Read(s, file + 8, size, &got)) || got != size) {
    free(file);
    return DMUS_E_CANNOTREAD;
  }
  *out = file;
  *out_size = size + 8;
  return S_OK;
}

HRESULT dm_collection_load(dm_collection *c, const void *data, DWORD size) {
  BYTE *copy = (BYTE *)malloc(size ? size : 1);
  if (!copy)
    return E_OUTOFMEMORY;
  memcpy(copy, data, size);
  return parse(c, copy, size);
}

/* ---- The downloads ---- */

/* Gives the wave list of a pool index, or 0. */
static int pool_wave(const dm_collection *c, ULONG pool, dm_chunk *wave) {
  dm_riff r;
  DWORD off;
  if (pool >= c->ncues)
    return 0;
  off = dm_rd32(c->cues + 4 * pool);
  if (off >= c->pool_size)
    return 0;
  dm_riff_open(&r, c->pool + off, c->pool_size - off);
  return dm_riff_next(&r, wave) && wave->id == DM_FOURCC_LIST && wave->type == FOURCC_wave;
}

/* Reads a wsmp chunk into a WSMPL and its first loop. */
static void read_wsmp(const dm_chunk *ck, WSMPL *w, WLOOP *loop) {
  DWORD head = dm_rd32(ck->data);
  w->cbSize = sizeof(WSMPL);
  w->usUnityNote = dm_rd16(ck->data + 4);
  w->sFineTune = (short)dm_rd16(ck->data + 6);
  w->lAttenuation = (LONG)dm_rd32(ck->data + 8);
  w->fulOptions = dm_rd32(ck->data + 12);
  w->cSampleLoops = dm_rd32(ck->data + 16);
  memset(loop, 0, sizeof(*loop));
  if (w->cSampleLoops && head <= ck->size && ck->size - head >= 16) {
    const BYTE *l = ck->data + head;
    loop->cbSize = sizeof(WLOOP);
    loop->ulType = dm_rd32(l + 4);
    loop->ulStart = dm_rd32(l + 8);
    loop->ulLength = dm_rd32(l + 12);
    w->cSampleLoops = 1; /* the synthesizer uses one loop */
  } else {
    w->cSampleLoops = 0;
  }
}

/* Adds the articulations of an lart or lar2 list and gives the index
 * of the first one, or 0 when the list has none. */
static ULONG build_arts(dm_build *b, const dm_chunk *list) {
  dm_riff r;
  dm_chunk art;
  ULONG first = 0, prev = 0;
  dm_riff_open(&r, list->data, list->size);
  while (dm_riff_next(&r, &art)) {
    DWORD head, count, k;
    ULONG ia, il;
    CONNECTIONLIST *cl;
    CONNECTION *cn;
    if ((art.id != FOURCC_ART1 && art.id != FOURCC_ART2) || art.size < 8)
      continue;
    head = dm_rd32(art.data);
    count = dm_rd32(art.data + 4);
    if (head < 8 || head > art.size || count > (art.size - head) / 12)
      continue;
    ia = dm_build_part(b, sizeof(DMUS_ARTICULATION2));
    il = dm_build_part(b, (DWORD)sizeof(CONNECTIONLIST) + count * (DWORD)sizeof(CONNECTION));
    if (b->failed)
      return 0;
    cl = (CONNECTIONLIST *)dm_build_ptr(b, il);
    cl->cbSize = sizeof(CONNECTIONLIST);
    cl->cConnections = count;
    cn = (CONNECTION *)(void *)(cl + 1);
    for (k = 0; k < count; k++) {
      const BYTE *p = art.data + head + 12 * k;
      cn[k].usSource = dm_rd16(p);
      cn[k].usControl = dm_rd16(p + 2);
      cn[k].usDestination = dm_rd16(p + 4);
      cn[k].usTransform = dm_rd16(p + 6);
      cn[k].lScale = (LONG)dm_rd32(p + 8);
    }
    ((DMUS_ARTICULATION2 *)dm_build_ptr(b, ia))->ulArtIdx = il;
    if (prev)
      ((DMUS_ARTICULATION2 *)dm_build_ptr(b, prev))->ulNextArtIdx = ia;
    else
      first = ia;
    prev = ia;
  }
  return first;
}

/* Gives the articulations of a list (instrument or region). */
static ULONG list_arts(dm_build *b, const dm_chunk *parent) {
  dm_chunk l;
  if (dm_riff_find(parent, DM_FOURCC_LIST, FOURCC_LAR2, &l) ||
      dm_riff_find(parent, DM_FOURCC_LIST, FOURCC_LART, &l))
    return build_arts(b, &l);
  return 0;
}

/* Gives 1 when the keys lo to hi meet one of the note ranges. */
static int in_ranges(WORD lo, WORD hi, const DMUS_NOTERANGE *r, DWORD n) {
  DWORD i;
  if (!n)
    return 1;
  for (i = 0; i < n; i++)
    if (lo <= r[i].dwHighNote && hi >= r[i].dwLowNote)
      return 1;
  return 0;
}

HRESULT dm_collection_build_inst(dm_collection *c, int index, DWORD patch,
                                 const DMUS_NOTERANGE *ranges, DWORD nranges,
                                 DWORD (*wave_id)(void *ctx, ULONG pool), void *ctx, DWORD id,
                                 void **out, DWORD *size) {
  const dm_cinst *ci = &c->insts[index];
  dm_chunk ins, lrgn, rgn, ck;
  dm_riff r;
  dm_build b;
  ULONG prev = 0, ii;
  HRESULT hr;
  ins.id = DM_FOURCC_LIST;
  ins.type = FOURCC_INS;
  ins.data = ci->data;
  ins.size = ci->size;
  dm_build_init(&b);
  ii = dm_build_part(&b, sizeof(DMUS_INSTRUMENT));
  ((DMUS_INSTRUMENT *)dm_build_ptr(&b, ii))->ulPatch = patch;
  /* The articulation of the instrument. */
  {
    ULONG ga = list_arts(&b, &ins);
    if (!b.failed)
      ((DMUS_INSTRUMENT *)dm_build_ptr(&b, ii))->ulGlobalArtIdx = ga;
  }
  if (dm_riff_find(&ins, DM_FOURCC_LIST, FOURCC_LRGN, &lrgn)) {
    dm_riff_open(&r, lrgn.data, lrgn.size);
    while (dm_riff_next(&r, &rgn) && !b.failed) {
      DMUS_REGION *d;
      dm_chunk wave;
      WSMPL w;
      WLOOP loop;
      ULONG ir, art, pool;
      WORD klo, khi, vlo, vhi, opt, group;
      DWORD wid;
      if (rgn.id != DM_FOURCC_LIST || (rgn.type != FOURCC_RGN && rgn.type != FOURCC_RGN2))
        continue;
      if (!dm_riff_find(&rgn, FOURCC_RGNH, 0, &ck) || ck.size < 12)
        continue;
      klo = dm_rd16(ck.data);
      khi = dm_rd16(ck.data + 2);
      vlo = dm_rd16(ck.data + 4);
      vhi = dm_rd16(ck.data + 6);
      opt = dm_rd16(ck.data + 8);
      group = dm_rd16(ck.data + 10);
      if (!in_ranges(klo, khi, ranges, nranges))
        continue;
      if (!dm_riff_find(&rgn, FOURCC_WLNK, 0, &ck) || ck.size < 12)
        continue;
      pool = dm_rd32(ck.data + 8);
      /* The sample values: from the region, else from the wave. */
      memset(&w, 0, sizeof(w));
      memset(&loop, 0, sizeof(loop));
      w.usUnityNote = 60;
      if (dm_riff_find(&rgn, FOURCC_WSMP, 0, &ck) && ck.size >= 20)
        read_wsmp(&ck, &w, &loop);
      else if (pool_wave(c, pool, &wave) && dm_riff_find(&wave, FOURCC_WSMP, 0, &ck) &&
               ck.size >= 20)
        read_wsmp(&ck, &w, &loop);
      wid = wave_id(ctx, pool);
      if (!wid) {
        dm_build_free(&b);
        return DMUS_E_BADWAVELINK;
      }
      art = list_arts(&b, &rgn);
      ir = dm_build_part(&b, sizeof(DMUS_REGION));
      if (b.failed)
        break;
      d = (DMUS_REGION *)dm_build_ptr(&b, ir);
      d->RangeKey.usLow = klo;
      d->RangeKey.usHigh = khi;
      d->RangeVelocity.usLow = vlo;
      d->RangeVelocity.usHigh = vhi;
      d->fusOptions = opt;
      d->usKeyGroup = group;
      d->ulRegionArtIdx = art;
      d->WaveLink.ulTableIndex = wid;
      d->WSMP = w;
      d->WLOOP[0] = loop;
      if (prev)
        ((DMUS_REGION *)dm_build_ptr(&b, prev))->ulNextRegionIdx = ir;
      else
        ((DMUS_INSTRUMENT *)dm_build_ptr(&b, ii))->ulFirstRegionIdx = ir;
      prev = ir;
    }
  }
  hr = dm_build_finish(&b, DMUS_DOWNLOADINFO_INSTRUMENT2, id, out, size);
  dm_build_free(&b);
  return hr;
}

HRESULT dm_collection_build_wave(dm_collection *c, ULONG pool, DWORD id, void **out, DWORD *size) {
  dm_chunk wave, fmt, data;
  dm_build b;
  DMUS_WAVE *w;
  DMUS_WAVEDATA *wd;
  ULONG iw, id_data;
  HRESULT hr;
  if (!pool_wave(c, pool, &wave) || !dm_riff_find(&wave, DM_FOURCC_FMT, 0, &fmt) || fmt.size < 16 ||
      !dm_riff_find(&wave, DM_FOURCC_DATA, 0, &data))
    return DMUS_E_BADWAVE;
  dm_build_init(&b);
  iw = dm_build_part(&b, sizeof(DMUS_WAVE));
  id_data = dm_build_part(&b, (DWORD)sizeof(ULONG) + data.size + DMUS_MIN_DATA_SIZE);
  if (b.failed) {
    dm_build_free(&b);
    return E_OUTOFMEMORY;
  }
  w = (DMUS_WAVE *)dm_build_ptr(&b, iw);
  w->ulWaveDataIdx = id_data;
  w->WaveformatEx.wFormatTag = dm_rd16(fmt.data);
  w->WaveformatEx.nChannels = dm_rd16(fmt.data + 2);
  w->WaveformatEx.nSamplesPerSec = dm_rd32(fmt.data + 4);
  w->WaveformatEx.nAvgBytesPerSec = dm_rd32(fmt.data + 8);
  w->WaveformatEx.nBlockAlign = dm_rd16(fmt.data + 12);
  w->WaveformatEx.wBitsPerSample = dm_rd16(fmt.data + 14);
  wd = (DMUS_WAVEDATA *)dm_build_ptr(&b, id_data);
  wd->cbSize = data.size;
  memcpy(wd->byData, data.data, data.size);
  hr = dm_build_finish(&b, DMUS_DOWNLOADINFO_WAVE, id, out, size);
  dm_build_free(&b);
  return hr;
}

/* ---- IDirectMusicInstrument ---- */

static const IDirectMusicInstrumentVtbl inst_vtbl;

static HRESULT STDMETHODCALLTYPE inst_QueryInterface(IDirectMusicInstrument FAR *This, REFIID iid,
                                                     LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (!dm_guid_equal(iid, &dm_iid_unknown) && !dm_guid_equal(iid, &IID_IDirectMusicInstrument)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  INST(This)->ref++;
  *out = This;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE inst_AddRef(IDirectMusicInstrument FAR *This) {
  return ++INST(This)->ref;
}

static ULONG STDMETHODCALLTYPE inst_Release(IDirectMusicInstrument FAR *This) {
  dm_instrument *i = INST(This);
  ULONG n = --i->ref;
  if (n)
    return n;
  IDirectMusicCollection_Release(&i->coll->iface);
  free(i);
  return 0;
}

static HRESULT STDMETHODCALLTYPE inst_GetPatch(IDirectMusicInstrument FAR *This, DWORD FAR *patch) {
  if (!patch)
    return E_POINTER;
  *patch = INST(This)->patch;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE inst_SetPatch(IDirectMusicInstrument FAR *This, DWORD patch) {
  if (patch & ~PATCH_BITS)
    return DMUS_E_INVALIDPATCH;
  INST(This)->patch = patch;
  return S_OK;
}

static const IDirectMusicInstrumentVtbl inst_vtbl = {
    inst_QueryInterface, inst_AddRef, inst_Release, inst_GetPatch, inst_SetPatch,
};

dm_instrument *dm_instrument_of(IDirectMusicInstrument FAR *i) {
  return i && (const void *)i->lpVtbl == (const void *)&inst_vtbl ? INST(i) : NULL;
}

/* ---- IDirectMusicCollection ---- */

static HRESULT STDMETHODCALLTYPE coll_QueryInterface(IDirectMusicCollection FAR *This, REFIID iid,
                                                     LPVOID FAR *out) {
  dm_collection *c = COLL(This);
  if (!out)
    return E_POINTER;
  if (dm_guid_equal(iid, &dm_iid_unknown) || dm_guid_equal(iid, &IID_IDirectMusicCollection))
    *out = This;
  else if (dm_guid_equal(iid, &IID_IPersistStream) || dm_guid_equal(iid, &IID_IPersist))
    *out = &c->ipersist;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  c->ref++;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE coll_AddRef(IDirectMusicCollection FAR *This) {
  return ++COLL(This)->ref;
}

static ULONG STDMETHODCALLTYPE coll_Release(IDirectMusicCollection FAR *This) {
  dm_collection *c = COLL(This);
  ULONG n = --c->ref;
  if (n)
    return n;
  unload(c);
  free(c);
  return 0;
}

static HRESULT STDMETHODCALLTYPE coll_GetInstrument(IDirectMusicCollection FAR *This, DWORD patch,
                                                    IDirectMusicInstrument FAR *FAR *out) {
  dm_collection *c = COLL(This);
  dm_instrument *i;
  int k;
  if (!out)
    return E_POINTER;
  *out = NULL;
  for (k = 0; k < c->ninsts && c->insts[k].patch != patch; k++)
    ;
  if (k == c->ninsts)
    return DMUS_E_INVALIDPATCH;
  i = (dm_instrument *)calloc(1, sizeof(*i));
  if (!i)
    return E_OUTOFMEMORY;
  i->iface.lpVtbl = (void *)&inst_vtbl;
  i->ref = 1;
  i->coll = c;
  i->index = k;
  i->patch = patch;
  c->ref++;
  *out = &i->iface;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE coll_EnumInstrument(IDirectMusicCollection FAR *This, DWORD index,
                                                     DWORD FAR *patch, LPWSTR name, DWORD len) {
  dm_collection *c = COLL(This);
  DWORD k;
  if (!patch)
    return E_POINTER;
  if (index >= (DWORD)c->ninsts)
    return S_FALSE;
  *patch = c->insts[index].patch;
  if (name && len) {
    const char *s = c->insts[index].name;
    for (k = 0; k + 1 < len && s[k]; k++)
      name[k] = (WCHAR)(BYTE)s[k];
    name[k] = 0;
  }
  return S_OK;
}

static const IDirectMusicCollectionVtbl coll_vtbl = {
    coll_QueryInterface, coll_AddRef, coll_Release, coll_GetInstrument, coll_EnumInstrument,
};

/* ---- IPersistStream ---- */

static HRESULT STDMETHODCALLTYPE ps_QueryInterface(IPersistStream FAR *This, REFIID iid,
                                                   LPVOID FAR *out) {
  return coll_QueryInterface(&COLL_P(This)->iface, iid, out);
}

static ULONG STDMETHODCALLTYPE ps_AddRef(IPersistStream FAR *This) {
  return coll_AddRef(&COLL_P(This)->iface);
}

static ULONG STDMETHODCALLTYPE ps_Release(IPersistStream FAR *This) {
  return coll_Release(&COLL_P(This)->iface);
}

static HRESULT STDMETHODCALLTYPE ps_GetClassID(IPersistStream FAR *This, CLSID FAR *clsid) {
  (void)This;
  if (!clsid)
    return E_POINTER;
  *clsid = CLSID_DirectMusicCollection;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ps_IsDirty(IPersistStream FAR *This) {
  (void)This;
  return S_FALSE;
}

static HRESULT STDMETHODCALLTYPE ps_Load(IPersistStream FAR *This, IStream FAR *s) {
  BYTE *file;
  DWORD size;
  HRESULT hr = read_stream(s, &file, &size);
  if (FAILED(hr))
    return hr;
  return parse(COLL_P(This), file, size);
}

static HRESULT STDMETHODCALLTYPE ps_Save(IPersistStream FAR *This, IStream FAR *s, BOOL clear) {
  (void)This, (void)s, (void)clear;
  return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE ps_GetSizeMax(IPersistStream FAR *This, ULARGE_INTEGER FAR *size) {
  (void)This, (void)size;
  return E_NOTIMPL;
}

static const IPersistStreamVtbl ps_vtbl = {
    ps_QueryInterface, ps_AddRef, ps_Release, ps_GetClassID,
    ps_IsDirty,        ps_Load,   ps_Save,    ps_GetSizeMax,
};

dm_collection *dm_collection_of(IUnknown FAR *u) {
  if (u && (const void *)u->lpVtbl == (const void *)&coll_vtbl)
    return DM_CONTAINER((IDirectMusicCollection FAR *)(void *)u, dm_collection, iface);
  if (u && (const void *)u->lpVtbl == (const void *)&ps_vtbl)
    return DM_CONTAINER((IPersistStream FAR *)(void *)u, dm_collection, ipersist);
  return NULL;
}

HRESULT dm_collection_create(dm_collection **out) {
  dm_collection *c = (dm_collection *)calloc(1, sizeof(*c));
  if (!c)
    return E_OUTOFMEMORY;
  c->iface.lpVtbl = (void *)&coll_vtbl;
  c->ipersist.lpVtbl = (void *)&ps_vtbl;
  c->ref = 1;
  *out = c;
  return S_OK;
}
