/* segment.c - the segments (IDirectMusicSegment8 and
 * IDirectMusicSegment) and the segment states
 * (IDirectMusicSegmentState8 and IDirectMusicSegmentState).
 *
 * A segment loads a Standard MIDI File through IPersistStream (the
 * loader uses it). It keeps the music as a sequence (smf.c); the
 * performance plays it through segment states (perf.c). The segment
 * has no track objects: GetTrack gives DMUS_E_NOT_FOUND.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

#define SEG8(p) DM_CONTAINER(p, dm_segment, iface)
#define SEG7(p) DM_CONTAINER(p, dm_segment, iface7)
#define SEGO(p) DM_CONTAINER(p, dm_segment, iobj)
#define SEGP(p) DM_CONTAINER(p, dm_segment, ipersist)
#define SS8(p) DM_CONTAINER(p, dm_segstate, iface)
#define SS7(p) DM_CONTAINER(p, dm_segstate, iface7)

/* The largest file that a segment loads from a stream. */
#define MAX_FILE 0x01000000UL

/* ---- The methods of a segment ---- */

static HRESULT sg_QueryInterface(dm_segment *s, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (dm_guid_equal(iid, &dm_iid_unknown) || dm_guid_equal(iid, &IID_IDirectMusicSegment8))
    *out = &s->iface;
  else if (dm_guid_equal(iid, &IID_IDirectMusicSegment))
    *out = &s->iface7;
  else if (dm_guid_equal(iid, &IID_IDirectMusicObject))
    *out = &s->iobj;
  else if (dm_guid_equal(iid, &IID_IPersistStream) || dm_guid_equal(iid, &IID_IPersist))
    *out = &s->ipersist;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  s->ref++;
  return S_OK;
}

static ULONG sg_AddRef(dm_segment *s) { return ++s->ref; }

/* Unloads the instruments that the segment downloaded. */
static void unload_all(dm_segment *s) {
  while (s->downloads) {
    dm_segdl *d = s->downloads;
    s->downloads = d->next;
    IDirectMusicPort_UnloadInstrument(d->port, d->inst);
    IDirectMusicDownloadedInstrument_Release(d->inst);
    IDirectMusicPort_Release(d->port);
    free(d);
  }
}

static ULONG sg_Release(dm_segment *s) {
  ULONG n = --s->ref;
  if (n)
    return n;
  unload_all(s);
  if (s->dls)
    IDirectMusicCollection_Release(&s->dls->iface);
  dm_seq_free(&s->seq);
  free(s);
  return 0;
}

static HRESULT sg_GetLength(dm_segment *s, MUSIC_TIME FAR *len) {
  if (!len)
    return E_POINTER;
  *len = s->seq.length;
  return S_OK;
}

static HRESULT sg_SetLength(dm_segment *s, MUSIC_TIME len) {
  if (len <= 0)
    return E_INVALIDARG;
  if (len <= s->start_point)
    return DMUS_E_OUT_OF_RANGE;
  s->seq.length = len;
  return S_OK;
}

static HRESULT sg_GetRepeats(dm_segment *s, DWORD FAR *n) {
  if (!n)
    return E_POINTER;
  *n = s->repeats;
  return S_OK;
}

static HRESULT sg_SetRepeats(dm_segment *s, DWORD n) {
  s->repeats = n;
  return S_OK;
}

static HRESULT sg_GetDefaultResolution(dm_segment *s, DWORD FAR *r) {
  if (!r)
    return E_POINTER;
  *r = s->resolution;
  return S_OK;
}

static HRESULT sg_SetDefaultResolution(dm_segment *s, DWORD r) {
  s->resolution = r;
  return S_OK;
}

static HRESULT sg_GetTrack(dm_segment *s, REFGUID type, DWORD groups, DWORD index,
                           IDirectMusicTrack FAR *FAR *out) {
  (void)s, (void)type, (void)groups, (void)index;
  if (!out)
    return E_POINTER;
  *out = NULL;
  return DMUS_E_NOT_FOUND;
}

static HRESULT sg_GetTrackGroup(dm_segment *s, IDirectMusicTrack FAR *t, DWORD FAR *groups) {
  (void)s, (void)t;
  if (!groups)
    return E_POINTER;
  return DMUS_E_NOT_FOUND;
}

static HRESULT sg_InsertTrack(dm_segment *s, IDirectMusicTrack FAR *t, DWORD groups) {
  (void)s, (void)t, (void)groups;
  return E_NOTIMPL;
}

static HRESULT sg_RemoveTrack(dm_segment *s, IDirectMusicTrack FAR *t) {
  (void)s, (void)t;
  return S_FALSE;
}

static HRESULT sg_InitPlay(dm_segment *s, IDirectMusicSegmentState FAR *FAR *out,
                           IDirectMusicPerformance FAR *perf, DWORD flags) {
  (void)s, (void)perf, (void)flags;
  if (!out)
    return E_POINTER;
  *out = NULL;
  return E_NOTIMPL; /* the performance makes the segment states */
}

static HRESULT sg_GetGraph(dm_segment *s, IDirectMusicGraph FAR *FAR *out) {
  (void)s;
  if (!out)
    return E_POINTER;
  *out = NULL;
  return DMUS_E_NOT_FOUND;
}

static HRESULT sg_SetGraph(dm_segment *s, IDirectMusicGraph FAR *g) {
  (void)s, (void)g;
  return E_NOTIMPL;
}

static HRESULT sg_AddNotificationType(dm_segment *s, REFGUID type) {
  (void)s, (void)type;
  return S_OK;
}

static HRESULT sg_RemoveNotificationType(dm_segment *s, REFGUID type) {
  (void)s, (void)type;
  return S_OK;
}

/* Gives the index of the last entry of a time map at or before time t,
 * and the time of the next entry in next. */
static int map_at(const MUSIC_TIME *times, size_t stride, int n, MUSIC_TIME t, MUSIC_TIME *next) {
  int i = 0;
  while (i + 1 < n &&
         *(const MUSIC_TIME *)(const void *)((const BYTE *)times + (size_t)(i + 1) * stride) <= t)
    i++;
  if (next)
    *next =
        i + 1 < n
            ? *(const MUSIC_TIME *)(const void *)((const BYTE *)times + (size_t)(i + 1) * stride) -
                  t
            : 0;
  return i;
}

static HRESULT sg_GetParam(dm_segment *s, REFGUID type, DWORD groups, DWORD index, MUSIC_TIME t,
                           MUSIC_TIME FAR *next, void FAR *param) {
  MUSIC_TIME nx;
  int i;
  (void)groups, (void)index;
  if (!param)
    return E_POINTER;
  if (dm_guid_equal(type, &GUID_TempoParam)) {
    DMUS_TEMPO_PARAM *tp = (DMUS_TEMPO_PARAM *)param;
    i = map_at(&s->seq.tempo[0].time, sizeof(dm_tempo), s->seq.ntempo, t, &nx);
    tp->mtTime = s->seq.tempo[i].time - t;
    tp->dblTempo = s->seq.tempo[i].bpm;
  } else if (dm_guid_equal(type, &GUID_TimeSignature)) {
    DMUS_TIMESIGNATURE *ts = (DMUS_TIMESIGNATURE *)param;
    const dm_tsig *g;
    i = map_at(&s->seq.tsig[0].time, sizeof(dm_tsig), s->seq.ntsig, t, &nx);
    g = &s->seq.tsig[i];
    ts->mtTime = g->time - t;
    ts->bBeatsPerMeasure = g->beats;
    ts->bBeat = g->beat;
    ts->wGridsPerBeat = g->grids;
  } else {
    return DMUS_E_GET_UNSUPPORTED;
  }
  if (next)
    *next = nx;
  return S_OK;
}

/* Gives the patch that a channel plays at an event of a sequence: the
 * bank selects and the program changes before it. */
static void note_patches(dm_segment *s, DWORD *patches, int *n, int cap) {
  BYTE msb[16], lsb[16];
  long i;
  int k;
  memset(msb, 0, sizeof(msb));
  memset(lsb, 0, sizeof(lsb));
  *n = 0;
  for (i = 0; i < s->seq.nev && *n < cap; i++) {
    const dm_mev *e = &s->seq.ev[i];
    int ch = e->msg[0] & 15;
    DWORD patch;
    if (!e->len)
      continue;
    if ((e->msg[0] & 0xF0) == 0xB0 && e->msg[1] == 0)
      msb[ch] = e->msg[2];
    else if ((e->msg[0] & 0xF0) == 0xB0 && e->msg[1] == 32)
      lsb[ch] = e->msg[2];
    else if ((e->msg[0] & 0xF0) == 0xC0 || ((e->msg[0] & 0xF0) == 0x90 && ch == 9)) {
      /* Channel 10 plays the drum kit of its program. */
      patch = ((DWORD)msb[ch] << 16) | ((DWORD)lsb[ch] << 8);
      if (ch == 9)
        patch |= F_INSTRUMENT_DRUMS;
      if ((e->msg[0] & 0xF0) == 0xC0)
        patch |= e->msg[1];
      for (k = 0; k < *n && patches[k] != patch; k++)
        ;
      if (k == *n)
        patches[(*n)++] = patch;
    }
  }
}

/* Downloads the instruments of the connected collection that the
 * segment uses to the ports of a performance (GUID_Download). The
 * built-in instruments of the synthesizer play the others. */
static HRESULT download(dm_segment *s, IUnknown FAR *target) {
  IDirectMusicPerformance FAR *perf = NULL;
  DWORD patches[128];
  int n, k;
  if (!target)
    return E_POINTER;
  if (!s->dls)
    return S_OK;
  if (FAILED(dm_query(target, &IID_IDirectMusicPerformance, (void **)&perf))) {
    IDirectMusicAudioPath FAR *path = NULL;
    if (FAILED(dm_query(target, &IID_IDirectMusicAudioPath, (void **)&path)))
      return E_INVALIDARG;
    IDirectMusicAudioPath_GetObjectInPath(path, 0, DMUS_PATH_PERFORMANCE, 0, &dm_guid_null, 0,
                                          &IID_IDirectMusicPerformance, (void **)&perf);
    IDirectMusicAudioPath_Release(path);
    if (!perf)
      return E_INVALIDARG;
  }
  note_patches(s, patches, &n, 128);
  for (k = 0; k < n; k++) {
    IDirectMusicInstrument FAR *inst = NULL;
    IDirectMusicDownloadedInstrument FAR *dl = NULL;
    IDirectMusicPort FAR *port = NULL;
    DWORD group, mch;
    dm_segdl *d;
    if (FAILED(IDirectMusicCollection_GetInstrument(&s->dls->iface, patches[k], &inst)))
      continue;
    if (SUCCEEDED(IDirectMusicPerformance_DownloadInstrument(perf, inst, 0, &dl, NULL, 0, &port,
                                                             &group, &mch)) &&
        (d = (dm_segdl *)malloc(sizeof(*d))) != NULL) {
      d->inst = dl;
      d->port = port;
      d->next = s->downloads;
      s->downloads = d;
    } else {
      if (dl)
        IDirectMusicDownloadedInstrument_Release(dl);
      if (port)
        IDirectMusicPort_Release(port);
    }
    IDirectMusicInstrument_Release(inst);
  }
  IDirectMusicPerformance_Release(perf);
  return S_OK;
}

static HRESULT sg_SetParam(dm_segment *s, REFGUID type, DWORD groups, DWORD index, MUSIC_TIME t,
                           void FAR *param) {
  (void)groups, (void)index, (void)t;
  if (dm_guid_equal(type, &GUID_StandardMIDIFile) ||
      dm_guid_equal(type, &GUID_Enable_Auto_Download) ||
      dm_guid_equal(type, &GUID_Disable_Auto_Download))
    return S_OK;
  if (dm_guid_equal(type, &GUID_Download) || dm_guid_equal(type, &GUID_DownloadToAudioPath))
    return download(s, (IUnknown FAR *)param);
  if (dm_guid_equal(type, &GUID_Unload) || dm_guid_equal(type, &GUID_UnloadFromAudioPath)) {
    unload_all(s);
    return S_OK;
  }
  if (dm_guid_equal(type, &GUID_ConnectToDLSCollection)) {
    dm_collection *c;
    if (!param)
      return E_POINTER;
    if (!(c = dm_collection_of((IUnknown FAR *)param)))
      return E_INVALIDARG;
    IDirectMusicCollection_AddRef(&c->iface);
    if (s->dls)
      IDirectMusicCollection_Release(&s->dls->iface);
    s->dls = c;
    return S_OK;
  }
  return DMUS_E_SET_UNSUPPORTED;
}

/* Copies the part of a sequence from start to end. */
static HRESULT copy_seq(dm_seq *d, const dm_seq *s, MUSIC_TIME start, MUSIC_TIME end) {
  long i, n = 0;
  int k;
  memset(d, 0, sizeof(*d));
  d->ev = (dm_mev *)malloc(sizeof(dm_mev) * (size_t)(s->nev ? s->nev : 1));
  d->blob = (BYTE *)malloc((size_t)(s->nblob ? s->nblob : 1));
  d->tempo = (dm_tempo *)malloc(sizeof(dm_tempo) * (size_t)s->ntempo);
  d->tsig = (dm_tsig *)malloc(sizeof(dm_tsig) * (size_t)s->ntsig);
  if (!d->ev || !d->blob || !d->tempo || !d->tsig) {
    dm_seq_free(d);
    return E_OUTOFMEMORY;
  }
  for (i = 0; i < s->nev; i++)
    if (s->ev[i].time >= start && s->ev[i].time < end) {
      d->ev[n] = s->ev[i];
      d->ev[n++].time -= start;
    }
  d->nev = n;
  memcpy(d->blob, s->blob, (size_t)s->nblob);
  d->nblob = s->nblob;
  /* The maps start with the entry in force at start. */
  k = map_at(&s->tempo[0].time, sizeof(dm_tempo), s->ntempo, start, NULL);
  for (; k < s->ntempo && s->tempo[k].time < end; k++) {
    d->tempo[d->ntempo] = s->tempo[k];
    d->tempo[d->ntempo].time = s->tempo[k].time > start ? s->tempo[k].time - start : 0;
    d->ntempo++;
  }
  k = map_at(&s->tsig[0].time, sizeof(dm_tsig), s->ntsig, start, NULL);
  for (; k < s->ntsig && s->tsig[k].time < end; k++) {
    d->tsig[d->ntsig] = s->tsig[k];
    d->tsig[d->ntsig].time = s->tsig[k].time > start ? s->tsig[k].time - start : 0;
    d->ntsig++;
  }
  d->length = end - start;
  return S_OK;
}

static HRESULT sg_Clone(dm_segment *s, MUSIC_TIME start, MUSIC_TIME end,
                        IDirectMusicSegment FAR *FAR *out) {
  dm_segment *c;
  HRESULT hr;
  if (!out)
    return E_POINTER;
  *out = NULL;
  if (end <= 0 || end > s->seq.length)
    end = s->seq.length;
  if (start < 0 || start >= end)
    return E_INVALIDARG;
  if (FAILED(hr = dm_segment_create(&c)))
    return hr;
  if (FAILED(hr = copy_seq(&c->seq, &s->seq, start, end))) {
    sg_Release(c);
    return hr;
  }
  c->repeats = s->repeats;
  c->resolution = s->resolution;
  *out = &c->iface7;
  return S_OK;
}

static HRESULT sg_SetStartPoint(dm_segment *s, MUSIC_TIME t) {
  if (t < 0 || t >= s->seq.length)
    return DMUS_E_OUT_OF_RANGE;
  s->start_point = t;
  return S_OK;
}

static HRESULT sg_GetStartPoint(dm_segment *s, MUSIC_TIME FAR *t) {
  if (!t)
    return E_POINTER;
  *t = s->start_point;
  return S_OK;
}

static HRESULT sg_SetLoopPoints(dm_segment *s, MUSIC_TIME start, MUSIC_TIME end) {
  if ((start || end) && (start < 0 || end > s->seq.length || start >= end))
    return DMUS_E_OUT_OF_RANGE;
  s->loop_start = start;
  s->loop_end = end;
  return S_OK;
}

static HRESULT sg_GetLoopPoints(dm_segment *s, MUSIC_TIME FAR *start, MUSIC_TIME FAR *end) {
  if (!start || !end)
    return E_POINTER;
  *start = s->loop_start;
  *end = s->loop_end;
  return S_OK;
}

static HRESULT sg_SetPChannelsUsed(dm_segment *s, DWORD n, DWORD FAR *pchannels) {
  (void)s, (void)n, (void)pchannels;
  return S_OK;
}

static HRESULT sg_SetTrackConfig(dm_segment *s, REFGUID cls, DWORD groups, DWORD index, DWORD on,
                                 DWORD off) {
  (void)s, (void)cls, (void)groups, (void)index, (void)on, (void)off;
  return DMUS_E_NOT_FOUND;
}

static HRESULT sg_GetAudioPathConfig(dm_segment *s, IUnknown FAR *FAR *out) {
  (void)s;
  if (!out)
    return E_POINTER;
  *out = NULL;
  return DMUS_E_NO_AUDIOPATH_CONFIG;
}

static HRESULT sg_Compose(dm_segment *s, MUSIC_TIME t, IDirectMusicSegment FAR *from,
                          IDirectMusicSegment FAR *to, IDirectMusicSegment FAR *FAR *out) {
  (void)s, (void)t, (void)from, (void)to, (void)out;
  return E_NOTIMPL;
}

static HRESULT sg_Download(dm_segment *s, IUnknown FAR *target) { return download(s, target); }

static HRESULT sg_Unload(dm_segment *s, IUnknown FAR *target) {
  (void)target;
  unload_all(s);
  return S_OK;
}

/* The methods of IDirectMusicSegment, then those of
 * IDirectMusicSegment8. */
#define SEG_METHODS(M)                                                                             \
  M(HRESULT, QueryInterface, (, REFIID iid, LPVOID FAR * out), (, iid, out))                       \
  M(ULONG, AddRef, (), ())                                                                         \
  M(ULONG, Release, (), ())                                                                        \
  M(HRESULT, GetLength, (, MUSIC_TIME FAR * a), (, a))                                             \
  M(HRESULT, SetLength, (, MUSIC_TIME a), (, a))                                                   \
  M(HRESULT, GetRepeats, (, DWORD FAR * a), (, a))                                                 \
  M(HRESULT, SetRepeats, (, DWORD a), (, a))                                                       \
  M(HRESULT, GetDefaultResolution, (, DWORD FAR * a), (, a))                                       \
  M(HRESULT, SetDefaultResolution, (, DWORD a), (, a))                                             \
  M(HRESULT, GetTrack, (, REFGUID a, DWORD b, DWORD c, IDirectMusicTrack FAR * FAR * d),           \
    (, a, b, c, d))                                                                                \
  M(HRESULT, GetTrackGroup, (, IDirectMusicTrack FAR * a, DWORD FAR * b), (, a, b))                \
  M(HRESULT, InsertTrack, (, IDirectMusicTrack FAR * a, DWORD b), (, a, b))                        \
  M(HRESULT, RemoveTrack, (, IDirectMusicTrack FAR * a), (, a))                                    \
  M(HRESULT, InitPlay,                                                                             \
    (, IDirectMusicSegmentState FAR * FAR * a, IDirectMusicPerformance FAR * b, DWORD c),          \
    (, a, b, c))                                                                                   \
  M(HRESULT, GetGraph, (, IDirectMusicGraph FAR * FAR * a), (, a))                                 \
  M(HRESULT, SetGraph, (, IDirectMusicGraph FAR * a), (, a))                                       \
  M(HRESULT, AddNotificationType, (, REFGUID a), (, a))                                            \
  M(HRESULT, RemoveNotificationType, (, REFGUID a), (, a))                                         \
  M(HRESULT, GetParam,                                                                             \
    (, REFGUID a, DWORD b, DWORD c, MUSIC_TIME d, MUSIC_TIME FAR * e, void FAR *f),                \
    (, a, b, c, d, e, f))                                                                          \
  M(HRESULT, SetParam, (, REFGUID a, DWORD b, DWORD c, MUSIC_TIME d, void FAR *e),                 \
    (, a, b, c, d, e))                                                                             \
  M(HRESULT, Clone, (, MUSIC_TIME a, MUSIC_TIME b, IDirectMusicSegment FAR * FAR * c),             \
    (, a, b, c))                                                                                   \
  M(HRESULT, SetStartPoint, (, MUSIC_TIME a), (, a))                                               \
  M(HRESULT, GetStartPoint, (, MUSIC_TIME FAR * a), (, a))                                         \
  M(HRESULT, SetLoopPoints, (, MUSIC_TIME a, MUSIC_TIME b), (, a, b))                              \
  M(HRESULT, GetLoopPoints, (, MUSIC_TIME FAR * a, MUSIC_TIME FAR * b), (, a, b))                  \
  M(HRESULT, SetPChannelsUsed, (, DWORD a, DWORD FAR * b), (, a, b))
#define SEG8_METHODS(M)                                                                            \
  SEG_METHODS(M)                                                                                   \
  M(HRESULT, SetTrackConfig, (, REFGUID a, DWORD b, DWORD c, DWORD d, DWORD e), (, a, b, c, d, e)) \
  M(HRESULT, GetAudioPathConfig, (, IUnknown FAR * FAR * a), (, a))                                \
  M(HRESULT, Compose,                                                                              \
    (, MUSIC_TIME a, IDirectMusicSegment FAR * b, IDirectMusicSegment FAR * c,                     \
     IDirectMusicSegment FAR * FAR * d),                                                           \
    (, a, b, c, d))                                                                                \
  M(HRESULT, Download, (, IUnknown FAR * a), (, a))                                                \
  M(HRESULT, Unload, (, IUnknown FAR * a), (, a))

#define SEG8_THUNK(ret, name, params, args)                                                        \
  DM_THUNK(IDirectMusicSegment8, seg8_, sg_, SEG8, ret, name, params, args)
#define SEG7_THUNK(ret, name, params, args)                                                        \
  DM_THUNK(IDirectMusicSegment, seg7_, sg_, SEG7, ret, name, params, args)
#define SEG8_ENTRY(ret, name, params, args) seg8_##name,
#define SEG7_ENTRY(ret, name, params, args) seg7_##name,
SEG8_METHODS(SEG8_THUNK)
SEG_METHODS(SEG7_THUNK)
static const IDirectMusicSegment8Vtbl seg8_vtbl = {SEG8_METHODS(SEG8_ENTRY)};
static const IDirectMusicSegmentVtbl seg7_vtbl = {SEG_METHODS(SEG7_ENTRY)};

/* ---- IDirectMusicObject ---- */

/* Copies the valid fields of a description. */
static void copy_desc(DMUS_OBJECTDESC *d, const DMUS_OBJECTDESC *s) {
  DWORD v = s->dwValidData;
  if (v & DMUS_OBJ_OBJECT)
    d->guidObject = s->guidObject;
  if (v & DMUS_OBJ_NAME)
    memcpy(d->wszName, s->wszName, sizeof(d->wszName));
  if (v & DMUS_OBJ_CATEGORY)
    memcpy(d->wszCategory, s->wszCategory, sizeof(d->wszCategory));
  if (v & DMUS_OBJ_FILENAME)
    memcpy(d->wszFileName, s->wszFileName, sizeof(d->wszFileName));
  if (v & DMUS_OBJ_VERSION)
    d->vVersion = s->vVersion;
  if (v & DMUS_OBJ_DATE)
    d->ftDate = s->ftDate;
  d->dwValidData |= v & (DMUS_OBJ_OBJECT | DMUS_OBJ_NAME | DMUS_OBJ_CATEGORY | DMUS_OBJ_FILENAME |
                         DMUS_OBJ_FULLPATH | DMUS_OBJ_VERSION | DMUS_OBJ_DATE);
}

static HRESULT STDMETHODCALLTYPE obj_QueryInterface(IDirectMusicObject FAR *This, REFIID iid,
                                                    LPVOID FAR *out) {
  return sg_QueryInterface(SEGO(This), iid, out);
}

static ULONG STDMETHODCALLTYPE obj_AddRef(IDirectMusicObject FAR *This) {
  return sg_AddRef(SEGO(This));
}

static ULONG STDMETHODCALLTYPE obj_Release(IDirectMusicObject FAR *This) {
  return sg_Release(SEGO(This));
}

static HRESULT STDMETHODCALLTYPE obj_GetDescriptor(IDirectMusicObject FAR *This,
                                                   LPDMUS_OBJECTDESC d) {
  dm_segment *s = SEGO(This);
  if (!d)
    return E_POINTER;
  d->dwValidData = 0;
  copy_desc(d, &s->desc);
  d->guidClass = CLSID_DirectMusicSegment;
  d->dwValidData |= DMUS_OBJ_CLASS | DMUS_OBJ_LOADED;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE obj_SetDescriptor(IDirectMusicObject FAR *This,
                                                   LPDMUS_OBJECTDESC d) {
  if (!d)
    return E_POINTER;
  copy_desc(&SEGO(This)->desc, d);
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE obj_ParseDescriptor(IDirectMusicObject FAR *This, IStream FAR *st,
                                                     LPDMUS_OBJECTDESC d) {
  BYTE head[4];
  ULONG got = 0;
  (void)This;
  if (!st || !d)
    return E_POINTER;
  if (FAILED(st->lpVtbl->Read(st, head, 4, &got)) || got != 4 || memcmp(head, "MThd", 4))
    return DMUS_E_INVALIDFILE;
  d->dwValidData = DMUS_OBJ_CLASS;
  d->guidClass = CLSID_DirectMusicSegment;
  return S_OK;
}

static const IDirectMusicObjectVtbl obj_vtbl = {
    obj_QueryInterface, obj_AddRef,        obj_Release,
    obj_GetDescriptor,  obj_SetDescriptor, obj_ParseDescriptor,
};

/* ---- IPersistStream ---- */

static HRESULT STDMETHODCALLTYPE ps_QueryInterface(IPersistStream FAR *This, REFIID iid,
                                                   LPVOID FAR *out) {
  return sg_QueryInterface(SEGP(This), iid, out);
}

static ULONG STDMETHODCALLTYPE ps_AddRef(IPersistStream FAR *This) { return sg_AddRef(SEGP(This)); }

static ULONG STDMETHODCALLTYPE ps_Release(IPersistStream FAR *This) {
  return sg_Release(SEGP(This));
}

static HRESULT STDMETHODCALLTYPE ps_GetClassID(IPersistStream FAR *This, CLSID FAR *clsid) {
  (void)This;
  if (!clsid)
    return E_POINTER;
  *clsid = CLSID_DirectMusicSegment;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ps_IsDirty(IPersistStream FAR *This) {
  (void)This;
  return S_FALSE;
}

/* Reads a Standard MIDI File from a stream: the MThd chunk and the
 * chunks after it, up to the end of the stream. */
static HRESULT STDMETHODCALLTYPE ps_Load(IPersistStream FAR *This, IStream FAR *st) {
  dm_segment *s = SEGP(This);
  BYTE *data = NULL;
  DWORD size = 0, cap = 0;
  dm_seq seq;
  HRESULT hr;
  if (!st)
    return E_POINTER;
  for (;;) {
    ULONG got = 0;
    if (size == cap) {
      BYTE *d;
      if (cap >= MAX_FILE) {
        free(data);
        return DMUS_E_INVALIDFILE;
      }
      cap = cap ? cap * 2 : 4096;
      if (!(d = (BYTE *)realloc(data, cap))) {
        free(data);
        return E_OUTOFMEMORY;
      }
      data = d;
    }
    if (FAILED(st->lpVtbl->Read(st, data + size, cap - size, &got)) || !got)
      break;
    size += got;
  }
  if (size >= 4 && !memcmp(data, "RIFF", 4))
    hr = DMUS_E_UNSUPPORTED_STREAM; /* a segment of DirectMusic Producer */
  else
    hr = dm_smf_read(&seq, data, size);
  free(data);
  if (FAILED(hr))
    return hr;
  dm_seq_free(&s->seq);
  s->seq = seq;
  s->start_point = s->loop_start = s->loop_end = 0;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ps_Save(IPersistStream FAR *This, IStream FAR *st, BOOL clear) {
  (void)This, (void)st, (void)clear;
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

HRESULT dm_segment_create(dm_segment **out) {
  dm_segment *s = (dm_segment *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->iface.lpVtbl = (void *)&seg8_vtbl;
  s->iface7.lpVtbl = (void *)&seg7_vtbl;
  s->iobj.lpVtbl = (void *)&obj_vtbl;
  s->ipersist.lpVtbl = (void *)&ps_vtbl;
  s->ref = 1;
  s->desc.dwSize = sizeof(s->desc);
  /* An empty segment: one measure of 4/4 at 120 beats for each minute. */
  s->seq.tempo = (dm_tempo *)malloc(sizeof(dm_tempo));
  s->seq.tsig = (dm_tsig *)malloc(sizeof(dm_tsig));
  if (!s->seq.tempo || !s->seq.tsig) {
    sg_Release(s);
    return E_OUTOFMEMORY;
  }
  s->seq.tempo[0].time = 0;
  s->seq.tempo[0].bpm = 120.0;
  s->seq.ntempo = 1;
  s->seq.tsig[0].time = 0;
  s->seq.tsig[0].beats = 4;
  s->seq.tsig[0].beat = 4;
  s->seq.tsig[0].grids = 4;
  s->seq.ntsig = 1;
  s->seq.length = 4 * DMUS_PPQ;
  *out = s;
  return S_OK;
}

dm_segment *dm_segment_of(IUnknown FAR *u) {
  if (!u)
    return NULL;
  if ((const void *)u->lpVtbl == (const void *)&seg8_vtbl)
    return SEG8(u);
  if ((const void *)u->lpVtbl == (const void *)&seg7_vtbl)
    return SEG7(u);
  if ((const void *)u->lpVtbl == (const void *)&obj_vtbl)
    return SEGO((IDirectMusicObject FAR *)(void *)u);
  if ((const void *)u->lpVtbl == (const void *)&ps_vtbl)
    return SEGP((IPersistStream FAR *)(void *)u);
  return NULL;
}

/* ---- Segment states ---- */

static HRESULT ss_QueryInterface(dm_segstate *s, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (dm_guid_equal(iid, &dm_iid_unknown) || dm_guid_equal(iid, &IID_IDirectMusicSegmentState8))
    *out = &s->iface;
  else if (dm_guid_equal(iid, &IID_IDirectMusicSegmentState))
    *out = &s->iface7;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  s->ref++;
  return S_OK;
}

static ULONG ss_AddRef(dm_segstate *s) { return ++s->ref; }

static ULONG ss_Release(dm_segstate *s) {
  ULONG n = --s->ref;
  if (n)
    return n;
  sg_Release(s->seg);
  free(s);
  return 0;
}

static HRESULT ss_GetRepeats(dm_segstate *s, DWORD FAR *n) {
  if (!n)
    return E_POINTER;
  *n = s->seg->repeats;
  return S_OK;
}

static HRESULT ss_GetSegment(dm_segstate *s, IDirectMusicSegment FAR *FAR *out) {
  if (!out)
    return E_POINTER;
  sg_AddRef(s->seg);
  *out = &s->seg->iface7;
  return S_OK;
}

static HRESULT ss_GetStartTime(dm_segstate *s, MUSIC_TIME FAR *t) {
  if (!t)
    return E_POINTER;
  *t = s->start;
  return S_OK;
}

static HRESULT ss_GetSeek(dm_segstate *s, MUSIC_TIME FAR *t) {
  if (!t)
    return E_POINTER;
  *t = s->pos;
  return S_OK;
}

static HRESULT ss_GetStartPoint(dm_segstate *s, MUSIC_TIME FAR *t) {
  if (!t)
    return E_POINTER;
  *t = s->seg->start_point;
  return S_OK;
}

static HRESULT ss_SetTrackConfig(dm_segstate *s, REFGUID cls, DWORD groups, DWORD index, DWORD on,
                                 DWORD off) {
  (void)s, (void)cls, (void)groups, (void)index, (void)on, (void)off;
  return DMUS_E_NOT_FOUND;
}

static HRESULT ss_GetObjectInPath(dm_segstate *s, DWORD pch, DWORD stage, DWORD buffer, REFGUID obj,
                                  DWORD index, REFGUID iid, void FAR *FAR *out) {
  (void)pch, (void)buffer, (void)obj, (void)index;
  if (!out)
    return E_POINTER;
  *out = NULL;
  if (stage == DMUS_PATH_SEGMENT)
    return sg_QueryInterface(s->seg, iid, out);
  if (stage == DMUS_PATH_PERFORMANCE && s->perf)
    return dm_perf_query(s->perf, iid, out);
  return DMUS_E_NOT_FOUND;
}

#define SS_METHODS(M)                                                                              \
  M(HRESULT, QueryInterface, (, REFIID iid, LPVOID FAR * out), (, iid, out))                       \
  M(ULONG, AddRef, (), ())                                                                         \
  M(ULONG, Release, (), ())                                                                        \
  M(HRESULT, GetRepeats, (, DWORD FAR * a), (, a))                                                 \
  M(HRESULT, GetSegment, (, IDirectMusicSegment FAR * FAR * a), (, a))                             \
  M(HRESULT, GetStartTime, (, MUSIC_TIME FAR * a), (, a))                                          \
  M(HRESULT, GetSeek, (, MUSIC_TIME FAR * a), (, a))                                               \
  M(HRESULT, GetStartPoint, (, MUSIC_TIME FAR * a), (, a))
#define SS8_METHODS(M)                                                                             \
  SS_METHODS(M)                                                                                    \
  M(HRESULT, SetTrackConfig, (, REFGUID a, DWORD b, DWORD c, DWORD d, DWORD e), (, a, b, c, d, e)) \
  M(HRESULT, GetObjectInPath,                                                                      \
    (, DWORD a, DWORD b, DWORD c, REFGUID d, DWORD e, REFGUID f, void FAR *FAR *g),                \
    (, a, b, c, d, e, f, g))

#define SS8_THUNK(ret, name, params, args)                                                         \
  DM_THUNK(IDirectMusicSegmentState8, ss8_, ss_, SS8, ret, name, params, args)
#define SS7_THUNK(ret, name, params, args)                                                         \
  DM_THUNK(IDirectMusicSegmentState, ss7_, ss_, SS7, ret, name, params, args)
#define SS8_ENTRY(ret, name, params, args) ss8_##name,
#define SS7_ENTRY(ret, name, params, args) ss7_##name,
SS8_METHODS(SS8_THUNK)
SS_METHODS(SS7_THUNK)
static const IDirectMusicSegmentState8Vtbl ss8_vtbl = {SS8_METHODS(SS8_ENTRY)};
static const IDirectMusicSegmentStateVtbl ss7_vtbl = {SS_METHODS(SS7_ENTRY)};

HRESULT dm_segstate_create(dm_segment *seg, dm_perf *perf, DWORD flags, dm_segstate **out) {
  dm_segstate *s = (dm_segstate *)calloc(1, sizeof(*s));
  if (!s)
    return E_OUTOFMEMORY;
  s->iface.lpVtbl = (void *)&ss8_vtbl;
  s->iface7.lpVtbl = (void *)&ss7_vtbl;
  s->ref = 1;
  s->seg = seg;
  sg_AddRef(seg);
  s->perf = perf;
  s->flags = flags;
  s->repeats = seg->repeats;
  *out = s;
  return S_OK;
}

dm_segstate *dm_segstate_of(IUnknown FAR *u) {
  if (!u)
    return NULL;
  if ((const void *)u->lpVtbl == (const void *)&ss8_vtbl)
    return SS8(u);
  if ((const void *)u->lpVtbl == (const void *)&ss7_vtbl)
    return SS7(u);
  return NULL;
}
