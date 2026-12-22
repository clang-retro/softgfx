/* perf.c - the performance (IDirectMusicPerformance8 and
 * IDirectMusicPerformance) and the audio paths (IDirectMusicAudioPath).
 *
 * The performance plays segments through segment states. It sends the
 * MIDI events of each segment to the ports, at the reference time of
 * their music time. The tempo changes of the primary segment set the
 * relation of music time and reference time: a list of anchors (a music
 * time, its reference time and the tempo after it).
 *
 * Before each mix of DirectSound, the ports call dm_perf_pump (through
 * dm_before_fill). The pump sends the events up to LOOKAHEAD_MS in front
 * of the master clock: a little more than the ports render. A segment
 * starts at the earliest at that time (the queue time), so the events
 * that the ports have are never wrong.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

/* The Windows headers make AddPort a macro (AddPortA or AddPortW). */
#undef AddPort

#define PERF8(p) DM_CONTAINER(p, dm_perf, iface)
#define PERF7(p) DM_CONTAINER(p, dm_perf, iface7)
#define APATH(p) DM_CONTAINER(p, dm_apath, iface)

/* How far in front of the master clock the performance sends events. */
#define LOOKAHEAD_MS 200
/* The number of tempo anchors that the performance keeps. */
#define MAX_ANCHORS 32
/* The ports of one performance. */
#define MAX_PORTS 8
/* The PChannels of one performance. */
#define MAX_PCHANNELS (16 * DM_MAX_GROUPS)
/* The mark of a message from AllocPMsg. */
#define PMSG_MAGIC 0x504D5347UL

/* The bits of the notification types. */
#define NOTE_SEGMENT 1
#define NOTE_PERFORMANCE 2
#define NOTE_MEASURE 4

/* A music time, its reference time and the tempo after it (with the
 * master tempo). */
typedef struct dm_anchor {
  MUSIC_TIME mt;
  REFERENCE_TIME rt;
  double bpm;
} dm_anchor;

/* The output of a PChannel. port is -1 when it has no output. */
typedef struct dm_pmap {
  signed char port;
  BYTE mchannel;
  WORD group;
} dm_pmap;

/* The header of a message from AllocPMsg. */
typedef struct dm_pmsghdr {
  struct dm_pmsghdr *next;
  DWORD magic;
  DWORD pad;
} dm_pmsghdr;

/* An audio path. */
typedef struct dm_apath {
  IDirectMusicAudioPath iface;
  ULONG ref;
  struct dm_apath *next; /* in the list of the performance */
  dm_perf *perf;         /* NULL after the performance closes */
  long volume;           /* 1/100 dB */
  int active;
} dm_apath;

struct dm_perf {
  IDirectMusicPerformance8 iface;
  IDirectMusicPerformance iface7;
  ULONG ref;
  dm_perf *next_perf;
  IDirectMusic8 FAR *dm;
  int ready; /* Init or InitAudio was called */
  IDirectMusicPort FAR *ports[MAX_PORTS];
  int nports;
  dm_pmap map[MAX_PCHANNELS];
  dm_segstate *states;
  dm_segstate *primary;
  dm_pmsghdr *msgs;    /* SendPMsg, in time order */
  dm_pmsghdr *pending; /* notifications before their time */
  dm_pmsghdr *ready_notes;
  DWORD notify;
  HANDLE event;
  dm_anchor anchors[MAX_ANCHORS];
  int nanchors;
  float master_tempo;
  long volume;
  BOOL auto_download;
  char groove;
  DWORD prepare_ms, bumper_ms;
  dm_apath *default_path;
  dm_apath *paths; /* all the audio paths */
  int playing;     /* for MUSICSTARTED and MUSICSTOPPED */
};

static dm_perf *perfs;

static dm_apath *dm_apath_of(IUnknown FAR *u);

/* ---- Time ---- */

/* Gives the reference time of a span of music time at a tempo. */
static REFERENCE_TIME span_rt(MUSIC_TIME mt, double bpm) {
  return (REFERENCE_TIME)((double)mt * 600000000.0 / (bpm * DMUS_PPQ));
}

/* Gives the anchor for a music time (rt is 0) or a reference time. */
static const dm_anchor *anchor_of(const dm_perf *p, MUSIC_TIME mt, REFERENCE_TIME rt, int by_rt) {
  int i = p->nanchors - 1;
  while (i > 0 && (by_rt ? p->anchors[i].rt > rt : p->anchors[i].mt > mt))
    i--;
  return &p->anchors[i];
}

static REFERENCE_TIME mt_to_rt(const dm_perf *p, MUSIC_TIME mt) {
  const dm_anchor *a = anchor_of(p, mt, 0, 0);
  return a->rt + span_rt(mt - a->mt, a->bpm);
}

static MUSIC_TIME rt_to_mt(const dm_perf *p, REFERENCE_TIME rt) {
  const dm_anchor *a = anchor_of(p, 0, rt, 1);
  return a->mt + (MUSIC_TIME)((double)(rt - a->rt) * a->bpm * DMUS_PPQ / 600000000.0);
}

/* Adds an anchor: the tempo bpm (without the master tempo) from mt. */
static void set_tempo(dm_perf *p, MUSIC_TIME mt, double bpm) {
  dm_anchor a;
  a.mt = mt;
  a.rt = mt_to_rt(p, mt);
  a.bpm = bpm * p->master_tempo;
  if (a.bpm < 1.0)
    a.bpm = 1.0;
  /* Anchors at or after mt are no longer true. */
  while (p->nanchors > 1 && p->anchors[p->nanchors - 1].mt >= mt)
    p->nanchors--;
  if (p->nanchors == 1 && p->anchors[0].mt >= mt)
    p->nanchors = 0;
  if (p->nanchors == MAX_ANCHORS) {
    memmove(p->anchors, p->anchors + 1, sizeof(dm_anchor) * (MAX_ANCHORS - 1));
    p->nanchors--;
  }
  p->anchors[p->nanchors++] = a;
}

/* Gives the time of the master clock. */
static REFERENCE_TIME perf_now(const dm_perf *p) {
  REFERENCE_TIME t;
  IReferenceClock FAR *c = NULL;
  GUID g;
  if (p->dm && SUCCEEDED(IDirectMusic8_GetMasterClock(p->dm, &g, &c)) && c) {
    if (FAILED(IReferenceClock_GetTime(c, &t)))
      t = dm_master_time();
    IReferenceClock_Release(c);
    return t;
  }
  return dm_master_time();
}

/* Gives the queue time: the earliest time of a new event. */
static REFERENCE_TIME queue_rt(const dm_perf *p) {
  REFERENCE_TIME q = perf_now(p) + (REFERENCE_TIME)LOOKAHEAD_MS * 10000;
  int i;
  for (i = 0; i < p->nports; i++) {
    REFERENCE_TIME l =
        dm_port_latency(DM_CONTAINER(p->ports[i], dm_port, iface)) + LOOKAHEAD_MS * 10000L / 4;
    if (l > q)
      q = l;
  }
  return q;
}

/* Gives the time signature of the primary segment at a time. */
static void timesig_at(const dm_perf *p, MUSIC_TIME mt, DMUS_TIMESIGNATURE *ts) {
  ts->mtTime = 0;
  ts->bBeatsPerMeasure = 4;
  ts->bBeat = 4;
  ts->wGridsPerBeat = 4;
  if (p->primary) {
    const dm_seq *s = &p->primary->seg->seq;
    MUSIC_TIME t = mt - p->primary->base;
    int i = 0;
    while (i + 1 < s->ntsig && s->tsig[i + 1].time <= t)
      i++;
    ts->bBeatsPerMeasure = s->tsig[i].beats;
    ts->bBeat = s->tsig[i].beat;
    ts->wGridsPerBeat = s->tsig[i].grids;
    ts->mtTime = p->primary->base + s->tsig[i].time;
  }
}

/* Gives the length of a beat of a time signature. */
static MUSIC_TIME beat_len(const DMUS_TIMESIGNATURE *ts) {
  return DMUS_PPQ * 4 / (ts->bBeat ? ts->bBeat : 4);
}

/* Moves a time to the next grid, beat or measure (flags). */
static MUSIC_TIME align(const dm_perf *p, MUSIC_TIME mt, DWORD flags) {
  DMUS_TIMESIGNATURE ts;
  MUSIC_TIME unit, from;
  timesig_at(p, mt, &ts);
  unit = beat_len(&ts);
  if (flags & DMUS_SEGF_MEASURE)
    unit *= ts.bBeatsPerMeasure ? ts.bBeatsPerMeasure : 4;
  else if (flags & DMUS_SEGF_GRID)
    unit /= ts.wGridsPerBeat ? ts.wGridsPerBeat : 4;
  else if (!(flags & DMUS_SEGF_BEAT))
    return mt;
  from = ts.mtTime;
  if (mt <= from)
    return from;
  return from + (mt - from + unit - 1) / unit * unit;
}

/* ---- Output ---- */

/* Sends a MIDI message of a PChannel at a reference time. */
static void send_midi(dm_perf *p, DWORD pch, REFERENCE_TIME rt, const BYTE *msg, DWORD len) {
  const dm_pmap *m;
  BYTE b[3];
  if (pch >= MAX_PCHANNELS || (m = &p->map[pch])->port < 0 || !len || len > 3)
    return;
  memcpy(b, msg, len);
  b[0] = (BYTE)((b[0] & 0xF0) | m->mchannel);
  dm_port_queue(DM_CONTAINER(p->ports[(int)m->port], dm_port, iface), rt, m->group, b, len);
}

/* Sends a system exclusive message to the port of a PChannel. */
static void send_sysex(dm_perf *p, DWORD pch, REFERENCE_TIME rt, const BYTE *data, DWORD len) {
  const dm_pmap *m;
  if (pch >= MAX_PCHANNELS || (m = &p->map[pch])->port < 0)
    return;
  dm_port_queue(DM_CONTAINER(p->ports[(int)m->port], dm_port, iface), rt, m->group, data, len);
}

/* Stops the notes of the PChannels of a segment. */
static void notes_off(dm_perf *p, const dm_segment *s, REFERENCE_TIME rt) {
  DWORD done[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  long i;
  for (i = 0; i < s->seq.nev; i++) {
    DWORD pch = s->seq.ev[i].pchannel;
    static const BYTE off[3] = {0xB0, 123, 0}, pedal[3] = {0xB0, 64, 0};
    if (pch < 256 && (done[pch / 32] & (1UL << (pch % 32))))
      continue;
    if (pch < 256)
      done[pch / 32] |= 1UL << (pch % 32);
    send_midi(p, pch, rt, pedal, 3);
    send_midi(p, pch, rt, off, 3);
  }
}

/* ---- Messages ---- */

static dm_pmsghdr *hdr_of(DMUS_PMSG FAR *m) {
  dm_pmsghdr *h = (dm_pmsghdr *)(void *)((char *)m - sizeof(dm_pmsghdr));
  return h->magic == PMSG_MAGIC ? h : NULL;
}

static DMUS_PMSG *msg_of(dm_pmsghdr *h) { return (DMUS_PMSG *)(void *)(h + 1); }

/* Makes a message of cb bytes, set to zero. */
static DMUS_PMSG *msg_alloc(ULONG cb) {
  dm_pmsghdr *h = (dm_pmsghdr *)calloc(1, sizeof(dm_pmsghdr) + cb);
  if (!h)
    return NULL;
  h->magic = PMSG_MAGIC;
  msg_of(h)->dwSize = cb;
  return msg_of(h);
}

/* Frees a message and its references. */
static void msg_free(DMUS_PMSG *m) {
  dm_pmsghdr *h = hdr_of(m);
  if (m->pTool)
    m->pTool->lpVtbl->Release(m->pTool);
  if (m->pGraph)
    m->pGraph->lpVtbl->Release(m->pGraph);
  if (m->punkUser)
    dm_release(m->punkUser);
  h->magic = 0;
  free(h);
}

/* Puts a message in a list in time order. */
static void msg_insert(dm_pmsghdr **list, dm_pmsghdr *h) {
  while (*list && msg_of(*list)->rtTime <= msg_of(h)->rtTime)
    list = &(*list)->next;
  h->next = *list;
  *list = h;
}

/* Makes a notification at a music time. */
static void notify(dm_perf *p, const GUID *type, DWORD option, MUSIC_TIME mt, dm_segstate *st) {
  DMUS_NOTIFICATION_PMSG *n;
  DWORD bit = dm_guid_equal(type, &GUID_NOTIFICATION_SEGMENT) ? NOTE_SEGMENT : NOTE_PERFORMANCE;
  if (!(p->notify & bit))
    return;
  n = (DMUS_NOTIFICATION_PMSG *)msg_alloc(sizeof(*n));
  if (!n)
    return;
  n->mtTime = mt;
  n->rtTime = mt_to_rt(p, mt);
  n->dwFlags = DMUS_PMSGF_REFTIME | DMUS_PMSGF_MUSICTIME;
  n->dwType = DMUS_PMSGT_NOTIFICATION;
  n->guidNotificationType = *type;
  n->dwNotificationOption = option;
  if (st) {
    n->punkUser = (IUnknown FAR *)(void *)&st->iface;
    st->ref++;
  }
  msg_insert(&p->pending, hdr_of((DMUS_PMSG *)n));
}

/* Moves the notifications at or before now to the ready list. */
static void deliver(dm_perf *p, REFERENCE_TIME now) {
  int any = 0;
  while (p->pending && msg_of(p->pending)->rtTime <= now) {
    dm_pmsghdr *h = p->pending, **pp = &p->ready_notes;
    p->pending = h->next;
    while (*pp)
      pp = &(*pp)->next;
    h->next = NULL;
    *pp = h;
    any = 1;
  }
#ifdef _WIN32
  if (any && p->event)
    SetEvent(p->event);
#else
  (void)any;
#endif
}

/* Plays a message of SendPMsg. */
static void play_msg(dm_perf *p, DMUS_PMSG *m) {
  BYTE b[3];
  REFERENCE_TIME rt = m->rtTime;
  switch (m->dwType) {
  case DMUS_PMSGT_MIDI: {
    DMUS_MIDI_PMSG *x = (DMUS_MIDI_PMSG *)m;
    b[0] = x->bStatus, b[1] = x->bByte1, b[2] = x->bByte2;
    send_midi(p, m->dwPChannel, rt, b, (x->bStatus & 0xE0) == 0xC0 ? 2 : 3);
    break;
  }
  case DMUS_PMSGT_NOTE: {
    DMUS_NOTE_PMSG *x = (DMUS_NOTE_PMSG *)m;
    b[0] = 0x90, b[1] = (BYTE)(x->bMidiValue & 0x7F), b[2] = (BYTE)(x->bVelocity & 0x7F);
    send_midi(p, m->dwPChannel, rt, b, 3);
    b[0] = 0x80;
    send_midi(p, m->dwPChannel, mt_to_rt(p, m->mtTime + x->mtDuration), b, 3);
    break;
  }
  case DMUS_PMSGT_PATCH: {
    DMUS_PATCH_PMSG *x = (DMUS_PATCH_PMSG *)m;
    b[0] = 0xB0, b[1] = 0, b[2] = (BYTE)(x->byMSB & 0x7F);
    send_midi(p, m->dwPChannel, rt, b, 3);
    b[1] = 32, b[2] = (BYTE)(x->byLSB & 0x7F);
    send_midi(p, m->dwPChannel, rt, b, 3);
    b[0] = 0xC0, b[1] = (BYTE)(x->byInstrument & 0x7F);
    send_midi(p, m->dwPChannel, rt, b, 2);
    break;
  }
  case DMUS_PMSGT_SYSEX: {
    DMUS_SYSEX_PMSG *x = (DMUS_SYSEX_PMSG *)m;
    if (x->dwLen && sizeof(*x) - 1 + x->dwLen <= m->dwSize)
      send_sysex(p, m->dwPChannel, rt, x->abData, x->dwLen);
    break;
  }
  case DMUS_PMSGT_TEMPO:
    set_tempo(p, m->mtTime, ((DMUS_TEMPO_PMSG *)m)->dblTempo);
    break;
  default:
    break;
  }
}

/* ---- Segment states ---- */

/* Gives the segment time of the end of the current pass. */
static MUSIC_TIME pass_end(const dm_segstate *st) {
  const dm_segment *s = st->seg;
  if (st->repeats && s->loop_end > s->loop_start)
    return s->loop_end;
  return s->seq.length;
}

/* Puts the cursor of a segment state at a segment time. */
static void seek(dm_segstate *st, MUSIC_TIME t) {
  const dm_seq *s = &st->seg->seq;
  st->next = 0;
  while (st->next < s->nev && s->ev[st->next].time < t)
    st->next++;
  st->next_tempo = 0;
  while (st->next_tempo < s->ntempo && s->tempo[st->next_tempo].time < t)
    st->next_tempo++;
  st->pos = t;
  st->end = pass_end(st);
}

/* Gives 1 when a segment state sets the tempo. */
static int controls(const dm_perf *p, const dm_segstate *st) {
  return st == p->primary || (st->flags & DMUS_SEGF_CONTROL);
}

/* Gives the performance time of the next step of a segment state. */
static MUSIC_TIME next_time(const dm_perf *p, const dm_segstate *st) {
  const dm_seq *s = &st->seg->seq;
  MUSIC_TIME t;
  if (st->state == DM_SS_WAIT)
    return st->start;
  t = st->end;
  if (st->next < s->nev && s->ev[st->next].time < t)
    t = s->ev[st->next].time;
  if (controls(p, st) && st->next_tempo < s->ntempo && s->tempo[st->next_tempo].time < t)
    t = s->tempo[st->next_tempo].time;
  t += st->base;
  return t < st->stop ? t : st->stop;
}

/* Ends a segment state. */
static void finish(dm_perf *p, dm_segstate *st, MUSIC_TIME mt, DWORD option) {
  dm_segstate *o;
  int any = 0;
  st->state = DM_SS_DONE;
  if (option == DMUS_NOTIFICATION_SEGABORT)
    notes_off(p, st->seg, mt_to_rt(p, mt));
  notify(p, &GUID_NOTIFICATION_SEGMENT, option, mt, st);
  if (st == p->primary)
    p->primary = NULL;
  for (o = p->states; o; o = o->link)
    any |= o->state != DM_SS_DONE;
  if (!any && p->playing) {
    p->playing = 0;
    notify(p, &GUID_NOTIFICATION_PERFORMANCE, DMUS_NOTIFICATION_MUSICSTOPPED, mt, NULL);
  }
}

/* Does the next step of a segment state at the performance time mt. */
static void step(dm_perf *p, dm_segstate *st, MUSIC_TIME mt) {
  const dm_seq *s = &st->seg->seq;
  if (mt >= st->stop) {
    finish(p, st, st->stop, DMUS_NOTIFICATION_SEGABORT);
    return;
  }
  if (st->state == DM_SS_WAIT) {
    st->state = DM_SS_PLAY;
    st->base = st->start - st->seg->start_point;
    seek(st, st->seg->start_point);
    if (controls(p, st)) {
      /* The tempo in force at the start point. */
      int i = 0;
      while (i + 1 < s->ntempo && s->tempo[i + 1].time <= st->seg->start_point)
        i++;
      set_tempo(p, st->start, s->tempo[i].bpm);
    }
    if (!p->playing) {
      p->playing = 1;
      notify(p, &GUID_NOTIFICATION_PERFORMANCE, DMUS_NOTIFICATION_MUSICSTARTED, mt, NULL);
    }
    notify(p, &GUID_NOTIFICATION_SEGMENT, DMUS_NOTIFICATION_SEGSTART, mt, st);
    return;
  }
  if (controls(p, st) && st->next_tempo < s->ntempo &&
      s->tempo[st->next_tempo].time + st->base == mt && s->tempo[st->next_tempo].time < st->end) {
    set_tempo(p, mt, s->tempo[st->next_tempo++].bpm);
    return;
  }
  if (st->next < s->nev && s->ev[st->next].time + st->base == mt &&
      s->ev[st->next].time < st->end) {
    const dm_mev *e = &s->ev[st->next++];
    REFERENCE_TIME rt = mt_to_rt(p, mt);
    if (e->len)
      send_midi(p, e->pchannel, rt, e->msg, e->len);
    else
      send_sysex(p, e->pchannel, rt, s->blob + e->blob, e->blob_len);
    return;
  }
  /* The end of a pass. */
  if (st->repeats) {
    MUSIC_TIME from = st->seg->loop_end > st->seg->loop_start ? st->seg->loop_start : 0;
    if (st->repeats != DMUS_SEG_REPEAT_INFINITE)
      st->repeats--;
    st->base += st->end - from;
    seek(st, from);
    notify(p, &GUID_NOTIFICATION_SEGMENT, DMUS_NOTIFICATION_SEGLOOP, mt, st);
    return;
  }
  finish(p, st, mt, DMUS_NOTIFICATION_SEGEND);
}

/* Removes the segment states that ended. */
static void reap(dm_perf *p) {
  dm_segstate **pp = &p->states;
  while (*pp) {
    dm_segstate *st = *pp;
    if (st->state == DM_SS_DONE) {
      *pp = st->link;
      st->link = NULL;
      st->iface.lpVtbl->Release(&st->iface);
    } else {
      pp = &st->link;
    }
  }
}

/* Sends the events up to the queue time. */
static void pump(dm_perf *p) {
  REFERENCE_TIME horizon, now;
  long guard;
  if (!p->ready)
    return;
  now = perf_now(p);
  horizon = queue_rt(p);
  for (guard = 0; guard < 100000; guard++) {
    dm_segstate *st, *best = NULL;
    MUSIC_TIME bt = MT_MAX;
    REFERENCE_TIME brt;
    for (st = p->states; st; st = st->link) {
      MUSIC_TIME t;
      if (st->state == DM_SS_DONE)
        continue;
      t = next_time(p, st);
      if (t < bt) {
        bt = t;
        best = st;
      }
    }
    brt = best ? mt_to_rt(p, bt) : horizon;
    /* The messages of SendPMsg come first at the same time. */
    if (p->msgs && msg_of(p->msgs)->rtTime <= brt && msg_of(p->msgs)->rtTime < horizon) {
      dm_pmsghdr *h = p->msgs;
      p->msgs = h->next;
      play_msg(p, msg_of(h));
      msg_free(msg_of(h));
      continue;
    }
    if (!best || brt >= horizon)
      break;
    step(p, best, bt);
  }
  reap(p);
  deliver(p, now);
}

/* Pumps each performance. The ports call it before they render. */
static void pump_all(void) {
  dm_perf *p;
  for (p = perfs; p; p = p->next_perf)
    pump(p);
}

/* Sets the volume of the synthesizers of the ports. */
static void apply_volume(dm_perf *p) {
  long v = p->volume + (p->default_path ? p->default_path->volume : 0);
  int i;
  for (i = 0; i < p->nports; i++)
    dm_synth_set_volume(DM_CONTAINER(p->ports[i], dm_port, iface)->synth, v);
}

/* ---- Ports and PChannels ---- */

/* Gives the index of a port of the performance, or -1. */
static int port_index(const dm_perf *p, IDirectMusicPort FAR *port) {
  int i;
  for (i = 0; i < p->nports; i++)
    if (p->ports[i] == port)
      return i;
  return -1;
}

/* Adds a port; gives its index, or -1. */
static int add_port(dm_perf *p, IDirectMusicPort FAR *port) {
  int i = port_index(p, port);
  if (i >= 0)
    return i;
  if (p->nports == MAX_PORTS)
    return -1;
  IDirectMusicPort_AddRef(port);
  p->ports[p->nports] = port;
  return p->nports++;
}

/* Makes the default port with groups channel groups, activates it,
 * adds it and gives it the PChannels 0 to 16 * groups - 1. */
static HRESULT default_port(dm_perf *p, DWORD groups) {
  DMUS_PORTPARAMS8 params;
  IDirectMusicPort FAR *port = NULL;
  HRESULT hr;
  DWORD k;
  int i;
  memset(&params, 0, sizeof(params));
  params.dwSize = sizeof(params);
  params.dwValidParams = DMUS_PORTPARAMS_CHANNELGROUPS;
  params.dwChannelGroups = groups;
  hr = IDirectMusic8_CreatePort(p->dm, &dm_guid_null, (DMUS_PORTPARAMS *)(void *)&params, &port,
                                NULL);
  if (FAILED(hr))
    return hr;
  IDirectMusicPort_Activate(port, TRUE);
  i = add_port(p, port);
  IDirectMusicPort_Release(port);
  if (i < 0)
    return E_FAIL;
  for (k = 0; k < 16 * params.dwChannelGroups && k < MAX_PCHANNELS; k++) {
    p->map[k].port = (signed char)i;
    p->map[k].group = (WORD)(k / 16 + 1);
    p->map[k].mchannel = (BYTE)(k % 16);
  }
  apply_volume(p);
  return S_OK;
}

/* Creates the DirectMusic object when the program gives none. */
static HRESULT init(dm_perf *p, IDirectMusic FAR *FAR *dm, LPDIRECTSOUND ds, HWND hwnd) {
  HRESULT hr;
  if (p->ready)
    return DMUS_E_ALREADY_INITED;
  if (dm && *dm) {
    hr = IDirectMusic_QueryInterface(*dm, &IID_IDirectMusic8, (void **)&p->dm);
    if (FAILED(hr))
      return hr;
  } else {
    hr = SgfxDirectMusicCreate(&CLSID_DirectMusic, &IID_IDirectMusic8, (void **)&p->dm);
    if (FAILED(hr))
      return hr;
    if (dm) {
      IDirectMusic8_QueryInterface(p->dm, &IID_IDirectMusic, (void **)dm);
    }
  }
  if (ds || !dm || !*dm)
    IDirectMusic8_SetDirectSound(p->dm, ds, hwnd);
  p->ready = 1;
  p->nanchors = 1;
  p->anchors[0].mt = 0;
  p->anchors[0].rt = perf_now(p);
  p->anchors[0].bpm = 120.0 * p->master_tempo;
  p->next_perf = perfs;
  perfs = p;
  dm_before_fill = pump_all;
  return S_OK;
}

/* ---- The methods of the performance ---- */

static HRESULT pf_QueryInterface(dm_perf *p, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (dm_guid_equal(iid, &dm_iid_unknown) || dm_guid_equal(iid, &IID_IDirectMusicPerformance8))
    *out = &p->iface;
  else if (dm_guid_equal(iid, &IID_IDirectMusicPerformance))
    *out = &p->iface7;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  p->ref++;
  return S_OK;
}

static ULONG pf_AddRef(dm_perf *p) { return ++p->ref; }

static HRESULT pf_CloseDown(dm_perf *p);

static ULONG pf_Release(dm_perf *p) {
  ULONG n = --p->ref;
  if (n)
    return n;
  pf_CloseDown(p);
  free(p);
  return 0;
}

static HRESULT pf_Init(dm_perf *p, IDirectMusic FAR *FAR *dm, LPDIRECTSOUND ds, HWND hwnd) {
  HRESULT hr;
  dm_enter();
  hr = init(p, dm, ds, hwnd);
  return dm_leave(hr);
}

/* Starts a segment; the common part of PlaySegment and PlaySegmentEx. */
static HRESULT play(dm_perf *p, dm_segment *seg, DWORD flags, LONGLONG start,
                    IDirectMusicSegmentState FAR *FAR *out, int dx8) {
  dm_segstate *st;
  MUSIC_TIME mt, queue;
  HRESULT hr;
  if (out)
    *out = NULL;
  if (!seg)
    return E_POINTER;
  if (!p->ready)
    return DMUS_E_NOT_INIT;
  pump(p);
  queue = rt_to_mt(p, queue_rt(p));
  if (!start)
    mt = queue;
  else if (flags & DMUS_SEGF_REFTIME)
    mt = rt_to_mt(p, (REFERENCE_TIME)start);
  else
    mt = (MUSIC_TIME)start;
  if (mt < queue)
    mt = queue;
  if ((flags & DMUS_SEGF_QUEUE) && !(flags & DMUS_SEGF_SECONDARY)) {
    /* After the last primary segment that waits or plays. */
    dm_segstate *o;
    for (o = p->states; o; o = o->link)
      if (!(o->flags & DMUS_SEGF_SECONDARY) && o->state != DM_SS_DONE &&
          o->repeats != DMUS_SEG_REPEAT_INFINITE) {
        MUSIC_TIME e = o->start + (o->seg->seq.length - o->seg->start_point) +
                       (MUSIC_TIME)o->repeats * (o->seg->loop_end > o->seg->loop_start
                                                     ? o->seg->loop_end - o->seg->loop_start
                                                     : o->seg->seq.length);
        if (o->state == DM_SS_PLAY)
          e = o->base + o->seg->seq.length +
              (MUSIC_TIME)o->repeats * (o->seg->loop_end > o->seg->loop_start
                                            ? o->seg->loop_end - o->seg->loop_start
                                            : o->seg->seq.length);
        if (e > mt)
          mt = e;
      }
  } else {
    mt = align(p, mt, flags & DMUS_SEGF_DEFAULT ? seg->resolution : flags);
  }
  if (FAILED(hr = dm_segstate_create(seg, p, flags, &st)))
    return hr;
  st->start = mt;
  st->stop = MT_MAX;
  if (!(flags & DMUS_SEGF_SECONDARY)) {
    /* A new primary segment ends the primary segments after its start. */
    dm_segstate *o;
    for (o = p->states; o; o = o->link)
      if (!(o->flags & DMUS_SEGF_SECONDARY) && o->state != DM_SS_DONE && o->stop > mt)
        o->stop = mt;
  }
  st->link = p->states;
  p->states = st;
  if (!(flags & DMUS_SEGF_SECONDARY))
    p->primary = st;
  if (out) {
    st->ref++;
    *out = dx8 ? (IDirectMusicSegmentState FAR *)(void *)&st->iface : &st->iface7;
  }
  pump(p);
  return S_OK;
}

static HRESULT pf_PlaySegment(dm_perf *p, IDirectMusicSegment FAR *seg, DWORD flags, LONGLONG start,
                              IDirectMusicSegmentState FAR *FAR *out) {
  HRESULT hr;
  dm_enter();
  hr = play(p, dm_segment_of((IUnknown FAR *)(void *)seg), flags, start, out, 0);
  return dm_leave(hr);
}

/* Stops the segment states of a segment, a segment state, or all of
 * them (both NULL) at a music time. */
static void stop_at(dm_perf *p, dm_segment *seg, dm_segstate *which, MUSIC_TIME mt) {
  dm_segstate *st;
  for (st = p->states; st; st = st->link)
    if (st->state != DM_SS_DONE && (!seg || st->seg == seg) && (!which || st == which) &&
        st->stop > mt)
      st->stop = mt;
}

/* Gives the music time of a stop. */
static MUSIC_TIME stop_time(dm_perf *p, LONGLONG t, DWORD flags) {
  MUSIC_TIME queue = rt_to_mt(p, queue_rt(p)), mt;
  if (!t)
    mt = queue;
  else if (flags & DMUS_SEGF_REFTIME)
    mt = rt_to_mt(p, (REFERENCE_TIME)t);
  else
    mt = (MUSIC_TIME)t;
  if (mt < queue)
    mt = queue;
  return align(p, mt, flags);
}

static HRESULT pf_Stop(dm_perf *p, IDirectMusicSegment FAR *seg, IDirectMusicSegmentState FAR *st,
                       MUSIC_TIME mt, DWORD flags) {
  dm_enter();
  if (!p->ready)
    return dm_leave(DMUS_E_NOT_INIT);
  pump(p);
  stop_at(p, dm_segment_of((IUnknown FAR *)(void *)seg), dm_segstate_of((IUnknown FAR *)(void *)st),
          stop_time(p, mt, flags));
  pump(p);
  return dm_leave(S_OK);
}

static HRESULT pf_GetSegmentState(dm_perf *p, IDirectMusicSegmentState FAR *FAR *out,
                                  MUSIC_TIME mt) {
  dm_segstate *st, *best = NULL;
  if (!out)
    return E_POINTER;
  *out = NULL;
  dm_enter();
  for (st = p->states; st; st = st->link)
    if (!(st->flags & DMUS_SEGF_SECONDARY) && st->state != DM_SS_DONE && st->start <= mt &&
        st->stop > mt && (!best || st->start > best->start))
      best = st;
  if (!best)
    return dm_leave(DMUS_E_NOT_FOUND);
  best->ref++;
  *out = &best->iface7;
  return dm_leave(S_OK);
}

static HRESULT pf_SetPrepareTime(dm_perf *p, DWORD ms) {
  p->prepare_ms = ms;
  return S_OK;
}

static HRESULT pf_GetPrepareTime(dm_perf *p, DWORD FAR *ms) {
  if (!ms)
    return E_POINTER;
  *ms = p->prepare_ms;
  return S_OK;
}

static HRESULT pf_SetBumperLength(dm_perf *p, DWORD ms) {
  p->bumper_ms = ms;
  return S_OK;
}

static HRESULT pf_GetBumperLength(dm_perf *p, DWORD FAR *ms) {
  if (!ms)
    return E_POINTER;
  *ms = p->bumper_ms;
  return S_OK;
}

static HRESULT pf_SendPMsg(dm_perf *p, DMUS_PMSG FAR *m) {
  dm_pmsghdr *h;
  if (!m)
    return E_POINTER;
  if (!(h = hdr_of(m)))
    return E_INVALIDARG;
  dm_enter();
  if (!p->ready)
    return dm_leave(DMUS_E_NOT_INIT);
  if (m->dwFlags & DMUS_PMSGF_REFTIME)
    m->mtTime = rt_to_mt(p, m->rtTime);
  else if (m->dwFlags & DMUS_PMSGF_MUSICTIME)
    m->rtTime = mt_to_rt(p, m->mtTime);
  else
    return dm_leave(DMUS_E_NO_MASTER_CLOCK);
  m->dwFlags |= DMUS_PMSGF_REFTIME | DMUS_PMSGF_MUSICTIME;
  if (m->rtTime < queue_rt(p) || (m->dwFlags & DMUS_PMSGF_TOOL_IMMEDIATE)) {
    REFERENCE_TIME now = perf_now(p);
    if (m->rtTime < now)
      m->rtTime = now;
  }
  msg_insert(&p->msgs, h);
  pump(p);
  return dm_leave(S_OK);
}

static HRESULT pf_MusicToReferenceTime(dm_perf *p, MUSIC_TIME mt, REFERENCE_TIME FAR *rt) {
  if (!rt)
    return E_POINTER;
  if (!p->ready)
    return DMUS_E_NO_MASTER_CLOCK;
  dm_enter();
  *rt = mt_to_rt(p, mt);
  return dm_leave(S_OK);
}

static HRESULT pf_ReferenceToMusicTime(dm_perf *p, REFERENCE_TIME rt, MUSIC_TIME FAR *mt) {
  if (!mt)
    return E_POINTER;
  if (!p->ready)
    return DMUS_E_NO_MASTER_CLOCK;
  dm_enter();
  *mt = rt_to_mt(p, rt);
  return dm_leave(S_OK);
}

static HRESULT pf_IsPlaying(dm_perf *p, IDirectMusicSegment FAR *seg,
                            IDirectMusicSegmentState FAR *sst) {
  dm_segment *s = dm_segment_of((IUnknown FAR *)(void *)seg);
  dm_segstate *which = dm_segstate_of((IUnknown FAR *)(void *)sst), *st;
  HRESULT hr = S_FALSE;
  if (!seg && !sst)
    return E_POINTER;
  dm_enter();
  pump(p);
  /* A segment state plays from its start to its end or stop. */
  for (st = p->states; st; st = st->link)
    if ((!s || st->seg == s) && (!which || st == which) && st->state == DM_SS_PLAY &&
        mt_to_rt(p, st->start) <= perf_now(p))
      hr = S_OK;
  return dm_leave(hr);
}

static HRESULT pf_GetTime(dm_perf *p, REFERENCE_TIME FAR *rt, MUSIC_TIME FAR *mt) {
  REFERENCE_TIME now;
  dm_enter();
  now = perf_now(p);
  if (rt)
    *rt = now;
  if (mt)
    *mt = p->ready ? rt_to_mt(p, now) : 0;
  return dm_leave(S_OK);
}

static HRESULT pf_AllocPMsg(dm_perf *p, ULONG cb, DMUS_PMSG FAR *FAR *out) {
  (void)p;
  if (!out)
    return E_POINTER;
  if (cb < sizeof(DMUS_PMSG))
    return E_INVALIDARG;
  *out = msg_alloc(cb);
  return *out ? S_OK : E_OUTOFMEMORY;
}

static HRESULT pf_FreePMsg(dm_perf *p, DMUS_PMSG FAR *m) {
  (void)p;
  if (!m)
    return E_POINTER;
  if (!hdr_of(m))
    return E_INVALIDARG;
  msg_free(m);
  return S_OK;
}

static HRESULT pf_GetGraph(dm_perf *p, IDirectMusicGraph FAR *FAR *out) {
  (void)p;
  if (!out)
    return E_POINTER;
  *out = NULL;
  return DMUS_E_NOT_FOUND;
}

static HRESULT pf_SetGraph(dm_perf *p, IDirectMusicGraph FAR *g) {
  (void)p, (void)g;
  return E_NOTIMPL;
}

static HRESULT pf_SetNotificationHandle(dm_perf *p, HANDLE h, REFERENCE_TIME min) {
  (void)min;
  p->event = h;
  return S_OK;
}

static HRESULT pf_GetNotificationPMsg(dm_perf *p, DMUS_NOTIFICATION_PMSG FAR *FAR *out) {
  dm_pmsghdr *h;
  if (!out)
    return E_POINTER;
  dm_enter();
  pump(p);
  if (!(h = p->ready_notes)) {
    *out = NULL;
    return dm_leave(S_FALSE);
  }
  p->ready_notes = h->next;
  h->next = NULL;
  *out = (DMUS_NOTIFICATION_PMSG *)msg_of(h);
  return dm_leave(S_OK);
}

/* Gives the bit of a notification type, or 0. */
static DWORD note_bit(REFGUID type) {
  if (dm_guid_equal(type, &GUID_NOTIFICATION_SEGMENT))
    return NOTE_SEGMENT;
  if (dm_guid_equal(type, &GUID_NOTIFICATION_PERFORMANCE))
    return NOTE_PERFORMANCE;
  if (dm_guid_equal(type, &GUID_NOTIFICATION_MEASUREANDBEAT))
    return NOTE_MEASURE;
  return 0;
}

static HRESULT pf_AddNotificationType(dm_perf *p, REFGUID type) {
  DWORD bit = note_bit(type);
  if (!bit)
    return S_FALSE;
  p->notify |= bit;
  return S_OK;
}

static HRESULT pf_RemoveNotificationType(dm_perf *p, REFGUID type) {
  DWORD bit = note_bit(type);
  if (!(p->notify & bit))
    return S_FALSE;
  p->notify &= ~bit;
  return S_OK;
}

static HRESULT pf_AddPort(dm_perf *p, IDirectMusicPort FAR *port) {
  HRESULT hr = S_OK;
  dm_enter();
  if (!p->ready)
    return dm_leave(DMUS_E_NOT_INIT);
  if (!port)
    hr = default_port(p, 1);
  else if (!dm_port_of(port))
    hr = E_INVALIDARG;
  else if (add_port(p, port) < 0)
    hr = E_OUTOFMEMORY;
  else
    apply_volume(p);
  return dm_leave(hr);
}

static HRESULT pf_RemovePort(dm_perf *p, IDirectMusicPort FAR *port) {
  int i, k;
  dm_enter();
  if ((i = port_index(p, port)) < 0)
    return dm_leave(E_INVALIDARG);
  for (k = 0; k < MAX_PCHANNELS; k++) {
    if (p->map[k].port == i)
      p->map[k].port = -1;
    else if (p->map[k].port > i)
      p->map[k].port--;
  }
  IDirectMusicPort_Release(port);
  memmove(&p->ports[i], &p->ports[i + 1], sizeof(p->ports[0]) * (size_t)(p->nports - i - 1));
  p->nports--;
  return dm_leave(S_OK);
}

static HRESULT pf_AssignPChannel(dm_perf *p, DWORD pch, IDirectMusicPort FAR *port, DWORD group,
                                 DWORD mch) {
  int i;
  dm_enter();
  if ((i = port_index(p, port)) < 0)
    return dm_leave(E_INVALIDARG);
  if (pch >= MAX_PCHANNELS || mch > 15 || !group || group > DM_MAX_GROUPS)
    return dm_leave(E_INVALIDARG);
  p->map[pch].port = (signed char)i;
  p->map[pch].group = (WORD)group;
  p->map[pch].mchannel = (BYTE)mch;
  return dm_leave(S_OK);
}

static HRESULT pf_AssignPChannelBlock(dm_perf *p, DWORD block, IDirectMusicPort FAR *port,
                                      DWORD group) {
  DWORD k;
  HRESULT hr = S_OK;
  if (block >= MAX_PCHANNELS / 16)
    return E_INVALIDARG;
  for (k = 0; k < 16 && SUCCEEDED(hr); k++)
    hr = pf_AssignPChannel(p, block * 16 + k, port, group, k);
  return hr;
}

static HRESULT pf_PChannelInfo(dm_perf *p, DWORD pch, IDirectMusicPort FAR *FAR *port,
                               DWORD FAR *group, DWORD FAR *mch) {
  const dm_pmap *m;
  if (pch >= MAX_PCHANNELS || (m = &p->map[pch])->port < 0)
    return E_INVALIDARG;
  if (port) {
    *port = p->ports[(int)m->port];
    IDirectMusicPort_AddRef(*port);
  }
  if (group)
    *group = m->group;
  if (mch)
    *mch = m->mchannel;
  return S_OK;
}

static HRESULT pf_DownloadInstrument(dm_perf *p, IDirectMusicInstrument FAR *inst, DWORD pch,
                                     IDirectMusicDownloadedInstrument FAR *FAR *out,
                                     DMUS_NOTERANGE FAR *ranges, DWORD n,
                                     IDirectMusicPort FAR *FAR *port, DWORD FAR *group,
                                     DWORD FAR *mch) {
  IDirectMusicPort FAR *pt = NULL;
  HRESULT hr;
  if (!inst || !out || !port || !group || !mch)
    return E_POINTER;
  if (FAILED(hr = pf_PChannelInfo(p, pch, &pt, group, mch)))
    return hr;
  hr = IDirectMusicPort_DownloadInstrument(pt, inst, out, ranges, n);
  if (FAILED(hr)) {
    IDirectMusicPort_Release(pt);
    return hr;
  }
  *port = pt;
  return S_OK;
}

static HRESULT pf_Invalidate(dm_perf *p, MUSIC_TIME mt, DWORD flags) {
  (void)p, (void)mt, (void)flags;
  return S_OK;
}

static HRESULT pf_GetParam(dm_perf *p, REFGUID type, DWORD groups, DWORD index, MUSIC_TIME mt,
                           MUSIC_TIME FAR *next, void FAR *param) {
  (void)groups, (void)index;
  if (!param)
    return E_POINTER;
  if (next)
    *next = 0;
  dm_enter();
  if (dm_guid_equal(type, &GUID_TempoParam)) {
    const dm_anchor *a = anchor_of(p, mt, 0, 0);
    DMUS_TEMPO_PARAM *t = (DMUS_TEMPO_PARAM *)param;
    t->mtTime = a->mt - mt;
    t->dblTempo = a->bpm / p->master_tempo;
  } else if (dm_guid_equal(type, &GUID_TimeSignature)) {
    DMUS_TIMESIGNATURE *ts = (DMUS_TIMESIGNATURE *)param;
    timesig_at(p, mt, ts);
    ts->mtTime -= mt;
  } else {
    return dm_leave(DMUS_E_NOT_FOUND);
  }
  return dm_leave(S_OK);
}

static HRESULT pf_SetParam(dm_perf *p, REFGUID type, DWORD groups, DWORD index, MUSIC_TIME mt,
                           void FAR *param) {
  (void)groups, (void)index;
  if (!param)
    return E_POINTER;
  if (dm_guid_equal(type, &GUID_TempoParam)) {
    dm_enter();
    set_tempo(p, mt, ((DMUS_TEMPO_PARAM *)param)->dblTempo);
    return dm_leave(S_OK);
  }
  return DMUS_E_SET_UNSUPPORTED;
}

static HRESULT pf_GetGlobalParam(dm_perf *p, REFGUID type, void FAR *param, DWORD size) {
  if (!param)
    return E_POINTER;
  if (dm_guid_equal(type, &GUID_PerfMasterVolume) && size >= sizeof(long))
    *(long *)param = p->volume;
  else if (dm_guid_equal(type, &GUID_PerfMasterTempo) && size >= sizeof(float))
    *(float *)param = p->master_tempo;
  else if (dm_guid_equal(type, &GUID_PerfAutoDownload) && size >= sizeof(BOOL))
    *(BOOL *)param = p->auto_download;
  else if (dm_guid_equal(type, &GUID_PerfMasterGrooveLevel) && size >= 1)
    *(char *)param = p->groove;
  else
    return E_INVALIDARG;
  return S_OK;
}

static HRESULT pf_SetGlobalParam(dm_perf *p, REFGUID type, void FAR *param, DWORD size) {
  if (!param)
    return E_POINTER;
  dm_enter();
  if (dm_guid_equal(type, &GUID_PerfMasterVolume) && size >= sizeof(long)) {
    p->volume = *(long *)param;
    apply_volume(p);
  } else if (dm_guid_equal(type, &GUID_PerfMasterTempo) && size >= sizeof(float)) {
    float f = *(float *)param;
    if (f < 0.01f || f > 100.0f)
      return dm_leave(E_INVALIDARG);
    if (p->ready) {
      /* The tempo changes from the queue time. */
      MUSIC_TIME mt = rt_to_mt(p, queue_rt(p));
      double bpm = anchor_of(p, mt, 0, 0)->bpm / p->master_tempo;
      p->master_tempo = f;
      set_tempo(p, mt, bpm);
    } else {
      p->master_tempo = f;
    }
  } else if (dm_guid_equal(type, &GUID_PerfAutoDownload) && size >= sizeof(BOOL)) {
    p->auto_download = *(BOOL *)param;
  } else if (dm_guid_equal(type, &GUID_PerfMasterGrooveLevel) && size >= 1) {
    p->groove = *(char *)param;
  } else {
    return dm_leave(E_INVALIDARG);
  }
  return dm_leave(S_OK);
}

static HRESULT pf_GetLatencyTime(dm_perf *p, REFERENCE_TIME FAR *rt) {
  if (!rt)
    return E_POINTER;
  dm_enter();
  *rt = p->nports ? dm_port_latency(DM_CONTAINER(p->ports[0], dm_port, iface)) : perf_now(p);
  return dm_leave(S_OK);
}

static HRESULT pf_GetQueueTime(dm_perf *p, REFERENCE_TIME FAR *rt) {
  if (!rt)
    return E_POINTER;
  dm_enter();
  *rt = queue_rt(p);
  return dm_leave(S_OK);
}

static HRESULT pf_AdjustTime(dm_perf *p, REFERENCE_TIME amount) {
  (void)p, (void)amount;
  return S_OK;
}

static HRESULT pf_CloseDown(dm_perf *p) {
  dm_perf **pp;
  int i;
  dm_enter();
  if (!p->ready)
    return dm_leave(S_OK);
  for (pp = &perfs; *pp; pp = &(*pp)->next_perf)
    if (*pp == p) {
      *pp = p->next_perf;
      break;
    }
  if (!perfs)
    dm_before_fill = NULL;
  while (p->states) {
    dm_segstate *st = p->states;
    p->states = st->link;
    if (st->state != DM_SS_DONE)
      notes_off(p, st->seg, perf_now(p));
    st->perf = NULL;
    st->link = NULL;
    st->iface.lpVtbl->Release(&st->iface);
  }
  p->primary = NULL;
  while (p->msgs) {
    dm_pmsghdr *h = p->msgs;
    p->msgs = h->next;
    msg_free(msg_of(h));
  }
  while (p->pending) {
    dm_pmsghdr *h = p->pending;
    p->pending = h->next;
    msg_free(msg_of(h));
  }
  while (p->ready_notes) {
    dm_pmsghdr *h = p->ready_notes;
    p->ready_notes = h->next;
    msg_free(msg_of(h));
  }
  while (p->paths) {
    dm_apath *a = p->paths;
    p->paths = a->next;
    a->perf = NULL;
    a->next = NULL;
  }
  if (p->default_path) {
    p->default_path->iface.lpVtbl->Release(&p->default_path->iface);
    p->default_path = NULL;
  }
  for (i = 0; i < p->nports; i++)
    IDirectMusicPort_Release(p->ports[i]);
  p->nports = 0;
  for (i = 0; i < MAX_PCHANNELS; i++)
    p->map[i].port = -1;
  IDirectMusic8_Release(p->dm);
  p->dm = NULL;
  p->ready = 0;
  return dm_leave(S_OK);
}

static HRESULT pf_GetResolvedTime(dm_perf *p, REFERENCE_TIME rt, REFERENCE_TIME FAR *out,
                                  DWORD flags) {
  MUSIC_TIME mt;
  if (!out)
    return E_POINTER;
  dm_enter();
  if (flags & DMUS_TIME_RESOLVE_AFTERQUEUETIME) {
    REFERENCE_TIME q = queue_rt(p);
    if (rt < q)
      rt = q;
  }
  mt = align(p, rt_to_mt(p, rt), flags);
  *out = flags & (DMUS_TIME_RESOLVE_GRID | DMUS_TIME_RESOLVE_BEAT | DMUS_TIME_RESOLVE_MEASURE)
             ? mt_to_rt(p, mt)
             : rt;
  return dm_leave(S_OK);
}

static HRESULT pf_MIDIToMusic(dm_perf *p, BYTE v, DMUS_CHORD_KEY FAR *chord, BYTE mode, BYTE level,
                              WORD FAR *out) {
  (void)p, (void)v, (void)chord, (void)mode, (void)level, (void)out;
  return E_NOTIMPL;
}

static HRESULT pf_MusicToMIDI(dm_perf *p, WORD v, DMUS_CHORD_KEY FAR *chord, BYTE mode, BYTE level,
                              BYTE FAR *out) {
  (void)p, (void)v, (void)chord, (void)mode, (void)level, (void)out;
  return E_NOTIMPL;
}

static HRESULT pf_TimeToRhythm(dm_perf *p, MUSIC_TIME mt, DMUS_TIMESIGNATURE FAR *ts,
                               WORD FAR *measure, BYTE FAR *beat, BYTE FAR *grid,
                               short FAR *offset) {
  MUSIC_TIME bl, gl, ml, t;
  (void)p;
  if (!ts || !measure || !beat || !grid || !offset)
    return E_POINTER;
  bl = beat_len(ts);
  gl = bl / (ts->wGridsPerBeat ? ts->wGridsPerBeat : 1);
  ml = bl * (ts->bBeatsPerMeasure ? ts->bBeatsPerMeasure : 1);
  t = mt - ts->mtTime;
  if (t < 0)
    t = 0;
  *measure = (WORD)(t / ml);
  t %= ml;
  *beat = (BYTE)(t / bl);
  t %= bl;
  *grid = (BYTE)(gl ? t / gl : 0);
  *offset = (short)(gl ? t % gl : t);
  return S_OK;
}

static HRESULT pf_RhythmToTime(dm_perf *p, WORD measure, BYTE beat, BYTE grid, short offset,
                               DMUS_TIMESIGNATURE FAR *ts, MUSIC_TIME FAR *mt) {
  MUSIC_TIME bl, gl;
  (void)p;
  if (!ts || !mt)
    return E_POINTER;
  bl = beat_len(ts);
  gl = bl / (ts->wGridsPerBeat ? ts->wGridsPerBeat : 1);
  *mt =
      ts->mtTime + (MUSIC_TIME)measure * bl * ts->bBeatsPerMeasure + beat * bl + grid * gl + offset;
  return S_OK;
}

/* ---- DirectX 8 ---- */

static HRESULT make_path(dm_perf *p, DWORD type, DWORD pchannels, BOOL activate, dm_apath **out);

static HRESULT pf_InitAudio(dm_perf *p, IDirectMusic FAR *FAR *dm, IDirectSound FAR *FAR *ds,
                            HWND hwnd, DWORD type, DWORD pchannels, DWORD flags,
                            DMUS_AUDIOPARAMS FAR *params) {
  HRESULT hr;
  (void)flags, (void)params;
  dm_enter();
  /* With no DirectSound object, the port makes its own: *ds stays NULL. */
  hr = init(p, dm, ds ? *ds : NULL, hwnd);
  if (SUCCEEDED(hr) && type) {
    dm_apath *path;
    DWORD groups = (pchannels + 15) / 16;
    if (!groups)
      groups = 1;
    if (groups > DM_MAX_GROUPS)
      groups = DM_MAX_GROUPS;
    hr = default_port(p, groups);
    if (SUCCEEDED(hr) && SUCCEEDED(hr = make_path(p, type, pchannels, TRUE, &path)))
      p->default_path = path;
  }
  return dm_leave(hr);
}

static HRESULT pf_PlaySegmentEx(dm_perf *p, IUnknown FAR *src, WCHAR FAR *name,
                                IUnknown FAR *transition, DWORD flags, LONGLONG start,
                                IDirectMusicSegmentState FAR *FAR *out, IUnknown FAR *from,
                                IUnknown FAR *path) {
  HRESULT hr;
  (void)name, (void)transition, (void)path;
  dm_enter();
  if (from && p->ready) {
    dm_segment *fs = dm_segment_of(from);
    dm_segstate *fst = dm_segstate_of(from);
    if (fs || fst)
      stop_at(p, fs, fst, stop_time(p, start, flags));
  }
  hr = play(p, dm_segment_of(src), flags, start, out, 1);
  return dm_leave(hr);
}

static HRESULT pf_StopEx(dm_perf *p, IUnknown FAR *obj, LONGLONG t, DWORD flags) {
  dm_segment *s = dm_segment_of(obj);
  dm_segstate *st = dm_segstate_of(obj);
  dm_enter();
  if (!p->ready)
    return dm_leave(DMUS_E_NOT_INIT);
  if (obj && !s && !st && !dm_apath_of(obj))
    return dm_leave(E_INVALIDARG);
  pump(p);
  stop_at(p, s, st, stop_time(p, t, flags));
  pump(p);
  return dm_leave(S_OK);
}

static HRESULT pf_ClonePMsg(dm_perf *p, DMUS_PMSG FAR *src, DMUS_PMSG FAR *FAR *out) {
  DMUS_PMSG *m;
  (void)p;
  if (!src || !out)
    return E_POINTER;
  if (!hdr_of(src))
    return E_INVALIDARG;
  if (!(m = msg_alloc(src->dwSize)))
    return E_OUTOFMEMORY;
  memcpy(m, src, src->dwSize);
  if (m->pTool)
    m->pTool->lpVtbl->AddRef(m->pTool);
  if (m->pGraph)
    m->pGraph->lpVtbl->AddRef(m->pGraph);
  if (m->punkUser)
    dm_addref(m->punkUser);
  *out = m;
  return S_OK;
}

static HRESULT pf_CreateAudioPath(dm_perf *p, IUnknown FAR *config, BOOL activate,
                                  IDirectMusicAudioPath FAR *FAR *out) {
  (void)p, (void)config, (void)activate;
  if (!out)
    return E_POINTER;
  *out = NULL;
  return E_NOTIMPL;
}

static HRESULT pf_CreateStandardAudioPath(dm_perf *p, DWORD type, DWORD pchannels, BOOL activate,
                                          IDirectMusicAudioPath FAR *FAR *out) {
  dm_apath *path;
  HRESULT hr;
  if (!out)
    return E_POINTER;
  *out = NULL;
  dm_enter();
  if (!p->ready)
    return dm_leave(DMUS_E_NOT_INIT);
  if (!p->nports && FAILED(hr = default_port(p, (pchannels + 15) / 16 ? (pchannels + 15) / 16 : 1)))
    return dm_leave(hr);
  if (FAILED(hr = make_path(p, type, pchannels, activate, &path)))
    return dm_leave(hr);
  *out = &path->iface;
  return dm_leave(S_OK);
}

static HRESULT pf_SetDefaultAudioPath(dm_perf *p, IDirectMusicAudioPath FAR *path) {
  dm_apath *a = path ? dm_apath_of((IUnknown FAR *)(void *)path) : NULL;
  if (path && !a)
    return E_INVALIDARG;
  dm_enter();
  if (a)
    a->ref++;
  if (p->default_path)
    p->default_path->iface.lpVtbl->Release(&p->default_path->iface);
  p->default_path = a;
  apply_volume(p);
  return dm_leave(S_OK);
}

static HRESULT pf_GetDefaultAudioPath(dm_perf *p, IDirectMusicAudioPath FAR *FAR *out) {
  if (!out)
    return E_POINTER;
  if (!p->default_path) {
    *out = NULL;
    return DMUS_E_NOT_FOUND;
  }
  p->default_path->ref++;
  *out = &p->default_path->iface;
  return S_OK;
}

static HRESULT pf_GetParamEx(dm_perf *p, REFGUID type, DWORD track, DWORD groups, DWORD index,
                             MUSIC_TIME mt, MUSIC_TIME FAR *next, void FAR *param) {
  (void)track;
  return pf_GetParam(p, type, groups, index, mt, next, param);
}

/* The methods of IDirectMusicPerformance, then those of
 * IDirectMusicPerformance8. */
#define PERF_METHODS(M)                                                                            \
  M(HRESULT, QueryInterface, (, REFIID iid, LPVOID FAR * out), (, iid, out))                       \
  M(ULONG, AddRef, (), ())                                                                         \
  M(ULONG, Release, (), ())                                                                        \
  M(HRESULT, Init, (, IDirectMusic FAR * FAR * a, LPDIRECTSOUND b, HWND c), (, a, b, c))           \
  M(HRESULT, PlaySegment,                                                                          \
    (, IDirectMusicSegment FAR * a, DWORD b, LONGLONG c, IDirectMusicSegmentState FAR * FAR * d),  \
    (, a, b, c, d))                                                                                \
  M(HRESULT, Stop,                                                                                 \
    (, IDirectMusicSegment FAR * a, IDirectMusicSegmentState FAR * b, MUSIC_TIME c, DWORD d),      \
    (, a, b, c, d))                                                                                \
  M(HRESULT, GetSegmentState, (, IDirectMusicSegmentState FAR * FAR * a, MUSIC_TIME b), (, a, b))  \
  M(HRESULT, SetPrepareTime, (, DWORD a), (, a))                                                   \
  M(HRESULT, GetPrepareTime, (, DWORD FAR * a), (, a))                                             \
  M(HRESULT, SetBumperLength, (, DWORD a), (, a))                                                  \
  M(HRESULT, GetBumperLength, (, DWORD FAR * a), (, a))                                            \
  M(HRESULT, SendPMsg, (, DMUS_PMSG FAR * a), (, a))                                               \
  M(HRESULT, MusicToReferenceTime, (, MUSIC_TIME a, REFERENCE_TIME FAR * b), (, a, b))             \
  M(HRESULT, ReferenceToMusicTime, (, REFERENCE_TIME a, MUSIC_TIME FAR * b), (, a, b))             \
  M(HRESULT, IsPlaying, (, IDirectMusicSegment FAR * a, IDirectMusicSegmentState FAR * b),         \
    (, a, b))                                                                                      \
  M(HRESULT, GetTime, (, REFERENCE_TIME FAR * a, MUSIC_TIME FAR * b), (, a, b))                    \
  M(HRESULT, AllocPMsg, (, ULONG a, DMUS_PMSG FAR * FAR * b), (, a, b))                            \
  M(HRESULT, FreePMsg, (, DMUS_PMSG FAR * a), (, a))                                               \
  M(HRESULT, GetGraph, (, IDirectMusicGraph FAR * FAR * a), (, a))                                 \
  M(HRESULT, SetGraph, (, IDirectMusicGraph FAR * a), (, a))                                       \
  M(HRESULT, SetNotificationHandle, (, HANDLE a, REFERENCE_TIME b), (, a, b))                      \
  M(HRESULT, GetNotificationPMsg, (, DMUS_NOTIFICATION_PMSG FAR * FAR * a), (, a))                 \
  M(HRESULT, AddNotificationType, (, REFGUID a), (, a))                                            \
  M(HRESULT, RemoveNotificationType, (, REFGUID a), (, a))                                         \
  M(HRESULT, AddPort, (, IDirectMusicPort FAR * a), (, a))                                         \
  M(HRESULT, RemovePort, (, IDirectMusicPort FAR * a), (, a))                                      \
  M(HRESULT, AssignPChannelBlock, (, DWORD a, IDirectMusicPort FAR * b, DWORD c), (, a, b, c))     \
  M(HRESULT, AssignPChannel, (, DWORD a, IDirectMusicPort FAR * b, DWORD c, DWORD d),              \
    (, a, b, c, d))                                                                                \
  M(HRESULT, PChannelInfo,                                                                         \
    (, DWORD a, IDirectMusicPort FAR * FAR * b, DWORD FAR * c, DWORD FAR * d), (, a, b, c, d))     \
  M(HRESULT, DownloadInstrument,                                                                   \
    (, IDirectMusicInstrument FAR * a, DWORD b, IDirectMusicDownloadedInstrument FAR * FAR * c,    \
     DMUS_NOTERANGE FAR * d, DWORD e, IDirectMusicPort FAR * FAR * f, DWORD FAR * g,               \
     DWORD FAR * h),                                                                               \
    (, a, b, c, d, e, f, g, h))                                                                    \
  M(HRESULT, Invalidate, (, MUSIC_TIME a, DWORD b), (, a, b))                                      \
  M(HRESULT, GetParam,                                                                             \
    (, REFGUID a, DWORD b, DWORD c, MUSIC_TIME d, MUSIC_TIME FAR * e, void FAR *f),                \
    (, a, b, c, d, e, f))                                                                          \
  M(HRESULT, SetParam, (, REFGUID a, DWORD b, DWORD c, MUSIC_TIME d, void FAR *e),                 \
    (, a, b, c, d, e))                                                                             \
  M(HRESULT, GetGlobalParam, (, REFGUID a, void FAR *b, DWORD c), (, a, b, c))                     \
  M(HRESULT, SetGlobalParam, (, REFGUID a, void FAR *b, DWORD c), (, a, b, c))                     \
  M(HRESULT, GetLatencyTime, (, REFERENCE_TIME FAR * a), (, a))                                    \
  M(HRESULT, GetQueueTime, (, REFERENCE_TIME FAR * a), (, a))                                      \
  M(HRESULT, AdjustTime, (, REFERENCE_TIME a), (, a))                                              \
  M(HRESULT, CloseDown, (), ())                                                                    \
  M(HRESULT, GetResolvedTime, (, REFERENCE_TIME a, REFERENCE_TIME FAR * b, DWORD c), (, a, b, c))  \
  M(HRESULT, MIDIToMusic, (, BYTE a, DMUS_CHORD_KEY FAR * b, BYTE c, BYTE d, WORD FAR * e),        \
    (, a, b, c, d, e))                                                                             \
  M(HRESULT, MusicToMIDI, (, WORD a, DMUS_CHORD_KEY FAR * b, BYTE c, BYTE d, BYTE FAR * e),        \
    (, a, b, c, d, e))                                                                             \
  M(HRESULT, TimeToRhythm,                                                                         \
    (, MUSIC_TIME a, DMUS_TIMESIGNATURE FAR * b, WORD FAR * c, BYTE FAR * d, BYTE FAR * e,         \
     short FAR *f),                                                                                \
    (, a, b, c, d, e, f))                                                                          \
  M(HRESULT, RhythmToTime,                                                                         \
    (, WORD a, BYTE b, BYTE c, short d, DMUS_TIMESIGNATURE FAR *e, MUSIC_TIME FAR *f),             \
    (, a, b, c, d, e, f))
#define PERF8_METHODS(M)                                                                           \
  PERF_METHODS(M)                                                                                  \
  M(HRESULT, InitAudio,                                                                            \
    (, IDirectMusic FAR * FAR * a, IDirectSound FAR * FAR * b, HWND c, DWORD d, DWORD e, DWORD f,  \
     DMUS_AUDIOPARAMS FAR * g),                                                                    \
    (, a, b, c, d, e, f, g))                                                                       \
  M(HRESULT, PlaySegmentEx,                                                                        \
    (, IUnknown FAR * a, WCHAR FAR * b, IUnknown FAR * c, DWORD d, LONGLONG e,                     \
     IDirectMusicSegmentState FAR * FAR * f, IUnknown FAR * g, IUnknown FAR * h),                  \
    (, a, b, c, d, e, f, g, h))                                                                    \
  M(HRESULT, StopEx, (, IUnknown FAR * a, LONGLONG b, DWORD c), (, a, b, c))                       \
  M(HRESULT, ClonePMsg, (, DMUS_PMSG FAR * a, DMUS_PMSG FAR * FAR * b), (, a, b))                  \
  M(HRESULT, CreateAudioPath, (, IUnknown FAR * a, BOOL b, IDirectMusicAudioPath FAR * FAR * c),   \
    (, a, b, c))                                                                                   \
  M(HRESULT, CreateStandardAudioPath,                                                              \
    (, DWORD a, DWORD b, BOOL c, IDirectMusicAudioPath FAR * FAR * d), (, a, b, c, d))             \
  M(HRESULT, SetDefaultAudioPath, (, IDirectMusicAudioPath FAR * a), (, a))                        \
  M(HRESULT, GetDefaultAudioPath, (, IDirectMusicAudioPath FAR * FAR * a), (, a))                  \
  M(HRESULT, GetParamEx,                                                                           \
    (, REFGUID a, DWORD b, DWORD c, DWORD d, MUSIC_TIME e, MUSIC_TIME FAR * f, void FAR *g),       \
    (, a, b, c, d, e, f, g))

#define PERF8_THUNK(ret, name, params, args)                                                       \
  DM_THUNK(IDirectMusicPerformance8, perf8_, pf_, PERF8, ret, name, params, args)
#define PERF7_THUNK(ret, name, params, args)                                                       \
  DM_THUNK(IDirectMusicPerformance, perf7_, pf_, PERF7, ret, name, params, args)
#define PERF8_ENTRY(ret, name, params, args) perf8_##name,
#define PERF7_ENTRY(ret, name, params, args) perf7_##name,
PERF8_METHODS(PERF8_THUNK)
PERF_METHODS(PERF7_THUNK)
static const IDirectMusicPerformance8Vtbl perf8_vtbl = {PERF8_METHODS(PERF8_ENTRY)};
static const IDirectMusicPerformanceVtbl perf7_vtbl = {PERF_METHODS(PERF7_ENTRY)};

IDirectMusicPerformance8 FAR *dm_perf_iface(IUnknown FAR *u) {
  if (u && (const void *)u->lpVtbl == (const void *)&perf8_vtbl)
    return &PERF8(u)->iface;
  if (u && (const void *)u->lpVtbl == (const void *)&perf7_vtbl)
    return &PERF7(u)->iface;
  return NULL;
}

HRESULT dm_perf_query(dm_perf *p, REFIID iid, LPVOID FAR *out) {
  return pf_QueryInterface(p, iid, out);
}

HRESULT dm_perf_create(REFIID iid, LPVOID FAR *out) {
  dm_perf *p = (dm_perf *)calloc(1, sizeof(*p));
  HRESULT hr;
  int i;
  if (!p)
    return E_OUTOFMEMORY;
  p->iface.lpVtbl = (void *)&perf8_vtbl;
  p->iface7.lpVtbl = (void *)&perf7_vtbl;
  p->ref = 1;
  p->master_tempo = 1.0f;
  p->auto_download = FALSE;
  p->prepare_ms = 1000;
  p->bumper_ms = 50;
  for (i = 0; i < MAX_PCHANNELS; i++)
    p->map[i].port = -1;
  hr = pf_QueryInterface(p, iid, out);
  pf_Release(p);
  return hr;
}

/* ---- Audio paths ---- */

static HRESULT STDMETHODCALLTYPE ap_QueryInterface(IDirectMusicAudioPath FAR *This, REFIID iid,
                                                   LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (!dm_guid_equal(iid, &dm_iid_unknown) && !dm_guid_equal(iid, &IID_IDirectMusicAudioPath)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  APATH(This)->ref++;
  *out = This;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE ap_AddRef(IDirectMusicAudioPath FAR *This) {
  return ++APATH(This)->ref;
}

static ULONG STDMETHODCALLTYPE ap_Release(IDirectMusicAudioPath FAR *This) {
  dm_apath *a = APATH(This), **pp;
  ULONG n = --a->ref;
  if (n)
    return n;
  if (a->perf)
    for (pp = &a->perf->paths; *pp; pp = &(*pp)->next)
      if (*pp == a) {
        *pp = a->next;
        break;
      }
  free(a);
  return 0;
}

static HRESULT STDMETHODCALLTYPE ap_GetObjectInPath(IDirectMusicAudioPath FAR *This, DWORD pch,
                                                    DWORD stage, DWORD buffer, REFGUID obj,
                                                    WORD index, REFGUID iid, void FAR *FAR *out) {
  dm_apath *a = APATH(This);
  (void)buffer, (void)obj;
  if (!out)
    return E_POINTER;
  *out = NULL;
  if (!a->perf)
    return DMUS_E_NOT_FOUND;
  if (stage == DMUS_PATH_AUDIOPATH)
    return ap_QueryInterface(This, iid, out);
  if (stage == DMUS_PATH_PERFORMANCE)
    return pf_QueryInterface(a->perf, iid, out);
  if (stage == DMUS_PATH_PORT) {
    IDirectMusicPort FAR *port = NULL;
    HRESULT hr;
    if (pch == DMUS_PCHANNEL_ALL)
      pch = 0;
    if (index || FAILED(pf_PChannelInfo(a->perf, pch, &port, NULL, NULL)))
      return DMUS_E_NOT_FOUND;
    hr = IDirectMusicPort_QueryInterface(port, iid, out);
    IDirectMusicPort_Release(port);
    return hr;
  }
  return DMUS_E_NOT_FOUND;
}

static HRESULT STDMETHODCALLTYPE ap_Activate(IDirectMusicAudioPath FAR *This, BOOL on) {
  dm_apath *a = APATH(This);
  if (!on && a->perf) {
    dm_enter();
    stop_at(a->perf, NULL, NULL, stop_time(a->perf, 0, 0));
    pump(a->perf);
    dm_leave(S_OK);
  }
  a->active = on;
  return S_OK;
}

static HRESULT STDMETHODCALLTYPE ap_SetVolume(IDirectMusicAudioPath FAR *This, long vol,
                                              DWORD duration) {
  dm_apath *a = APATH(This);
  (void)duration;
  if (vol < DMUS_VOLUME_MIN || vol > 0)
    return E_INVALIDARG;
  dm_enter();
  a->volume = vol;
  if (a->perf)
    apply_volume(a->perf);
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE ap_ConvertPChannel(IDirectMusicAudioPath FAR *This, DWORD in,
                                                    DWORD FAR *out) {
  (void)This;
  if (!out)
    return E_POINTER;
  *out = in;
  return S_OK;
}

static const IDirectMusicAudioPathVtbl ap_vtbl = {
    ap_QueryInterface, ap_AddRef,    ap_Release,         ap_GetObjectInPath,
    ap_Activate,       ap_SetVolume, ap_ConvertPChannel,
};

static dm_apath *dm_apath_of(IUnknown FAR *u) {
  return u && (const void *)u->lpVtbl == (const void *)&ap_vtbl
             ? APATH((IDirectMusicAudioPath FAR *)(void *)u)
             : NULL;
}

IDirectMusicAudioPath FAR *dm_apath_iface(IUnknown FAR *u) {
  dm_apath *a = dm_apath_of(u);
  return a ? &a->iface : NULL;
}

static HRESULT make_path(dm_perf *p, DWORD type, DWORD pchannels, BOOL activate, dm_apath **out) {
  dm_apath *a;
  (void)pchannels;
  if (type != DMUS_APATH_SHARED_STEREOPLUSREVERB && type != DMUS_APATH_DYNAMIC_3D &&
      type != DMUS_APATH_DYNAMIC_MONO && type != DMUS_APATH_DYNAMIC_STEREO)
    return E_INVALIDARG;
  if (!(a = (dm_apath *)calloc(1, sizeof(*a))))
    return E_OUTOFMEMORY;
  a->iface.lpVtbl = (void *)&ap_vtbl;
  a->ref = 1;
  a->perf = p;
  a->active = activate;
  a->next = p->paths;
  p->paths = a;
  *out = a;
  return S_OK;
}
