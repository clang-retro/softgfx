/* smf.c - reads Standard MIDI Files (format 0 and 1) into a sequence.
 *
 * A sequence has the MIDI events of all the tracks in time order, the
 * tempo changes and the time signatures. The times are music times
 * (DMUS_PPQ units for each quarter note). Channel n of a track becomes
 * performance channel (PChannel) n, as in DirectMusic.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

/* The tempo of a file without tempo events, in beats for each minute. */
#define DEFAULT_BPM 120.0

/* A sequence that is being read. */
typedef struct smf_reader {
  dm_seq *seq;
  long cap_ev, cap_blob;
  int cap_tempo, cap_tsig;
  long order; /* the order of the events in the file */
  int failed;
} smf_reader;

/* Grows an array to hold at least need elements; gives 0 when it
 * fails. */
static int grow(void **a, long *cap, long need, size_t size) {
  void *p;
  long c = *cap ? *cap : 64;
  if (need <= *cap)
    return 1;
  while (c < need)
    c *= 2;
  if (!(p = realloc(*a, (size_t)c * size)))
    return 0;
  *a = p;
  *cap = c;
  return 1;
}

/* Reads a variable-length number. Gives 0 at the end of the data. */
static int varlen(const BYTE **p, const BYTE *end, DWORD *out) {
  DWORD v = 0;
  int i;
  for (i = 0; i < 4 && *p < end; i++) {
    BYTE b = *(*p)++;
    v = (v << 7) | (b & 0x7F);
    if (!(b & 0x80)) {
      *out = v;
      return 1;
    }
  }
  return 0;
}

/* Adds an event. */
static dm_mev *add_event(smf_reader *r, MUSIC_TIME t, DWORD pchannel) {
  dm_seq *s = r->seq;
  dm_mev *e;
  if (!grow((void **)&s->ev, &r->cap_ev, s->nev + 1, sizeof(dm_mev))) {
    r->failed = 1;
    return NULL;
  }
  e = &s->ev[s->nev++];
  memset(e, 0, sizeof(*e));
  e->time = t;
  e->pchannel = (WORD)pchannel;
  e->order = r->order++;
  return e;
}

/* Adds a tempo change. */
static void add_tempo(smf_reader *r, MUSIC_TIME t, double bpm) {
  dm_seq *s = r->seq;
  long cap = r->cap_tempo, n = s->ntempo;
  if (!grow((void **)&s->tempo, &cap, n + 1, sizeof(dm_tempo))) {
    r->failed = 1;
    return;
  }
  r->cap_tempo = (int)cap;
  s->tempo[s->ntempo].time = t;
  s->tempo[s->ntempo++].bpm = bpm;
}

/* Adds a time signature. */
static void add_tsig(smf_reader *r, MUSIC_TIME t, int beats, int beat) {
  dm_seq *s = r->seq;
  long cap = r->cap_tsig, n = s->ntsig;
  dm_tsig *g;
  if (!grow((void **)&s->tsig, &cap, n + 1, sizeof(dm_tsig))) {
    r->failed = 1;
    return;
  }
  r->cap_tsig = (int)cap;
  g = &s->tsig[s->ntsig++];
  g->time = t;
  g->beats = (BYTE)(beats ? beats : 4);
  g->beat = (BYTE)beat;
  g->grids = 4;
}

/* Reads one MTrk chunk. Gives the end time of the track. */
static MUSIC_TIME read_track(smf_reader *r, const BYTE *p, const BYTE *end, long division) {
  unsigned long long ticks = 0;
  BYTE status = 0;
  MUSIC_TIME t = 0;
  while (p < end && !r->failed) {
    DWORD delta, len;
    BYTE b;
    if (!varlen(&p, end, &delta) || p >= end)
      break;
    ticks += delta;
    t = (MUSIC_TIME)(ticks * DMUS_PPQ / (unsigned long)division);
    b = *p;
    if (b == 0xFF) { /* a meta event */
      BYTE type;
      if (end - p < 2)
        break;
      type = p[1];
      p += 2;
      if (!varlen(&p, end, &len) || len > (DWORD)(end - p))
        break;
      if (type == 0x2F)
        break;
      if (type == 0x51 && len >= 3) {
        DWORD us = ((DWORD)p[0] << 16) | ((DWORD)p[1] << 8) | p[2];
        if (us)
          add_tempo(r, t, 60000000.0 / us);
      } else if (type == 0x58 && len >= 2 && p[1] < 8) {
        add_tsig(r, t, p[0], 1 << p[1]);
      }
      p += len;
    } else if (b == 0xF0 || b == 0xF7) { /* a system exclusive message */
      dm_mev *e;
      p++;
      if (!varlen(&p, end, &len) || len > (DWORD)(end - p))
        break;
      if (b == 0xF0 && (e = add_event(r, t, 0)) != NULL) {
        dm_seq *s = r->seq;
        if (!grow((void **)&s->blob, &r->cap_blob, s->nblob + (long)len + 1, 1)) {
          r->failed = 1;
          break;
        }
        /* The data has the F0 byte and the bytes after it. */
        s->blob[s->nblob] = 0xF0;
        memcpy(s->blob + s->nblob + 1, p, len);
        e->blob = (DWORD)s->nblob;
        e->blob_len = len + 1;
        s->nblob += (long)len + 1;
      }
      p += len;
      status = 0;
    } else { /* a channel message, with running status */
      static const BYTE sizes[8] = {3, 3, 3, 3, 2, 2, 3, 0};
      dm_mev *e;
      int n, k;
      if (b & 0x80) {
        status = b;
        p++;
      }
      if (!(status & 0x80))
        break;
      n = sizes[(status >> 4) & 7];
      if (end - p < n - 1)
        break;
      if ((e = add_event(r, t, status & 0x0F)) != NULL) {
        e->len = (BYTE)n;
        e->msg[0] = status;
        for (k = 1; k < n; k++)
          e->msg[k] = p[k - 1] & 0x7F;
      }
      p += n - 1;
    }
  }
  return t;
}

/* The stable order of two events: time, then the order in the file. */
static int ev_compare(const void *a, const void *b) {
  const dm_mev *x = (const dm_mev *)a, *y = (const dm_mev *)b;
  if (x->time != y->time)
    return x->time < y->time ? -1 : 1;
  return x->order < y->order ? -1 : x->order > y->order;
}

/* Puts the tempo changes and the time signatures in time order (the
 * lists are short and almost in order). */
static void sort_maps(dm_seq *s) {
  int i, j;
  for (i = 1; i < s->ntempo; i++)
    for (j = i; j > 0 && s->tempo[j].time < s->tempo[j - 1].time; j--) {
      dm_tempo t = s->tempo[j];
      s->tempo[j] = s->tempo[j - 1];
      s->tempo[j - 1] = t;
    }
  for (i = 1; i < s->ntsig; i++)
    for (j = i; j > 0 && s->tsig[j].time < s->tsig[j - 1].time; j--) {
      dm_tsig t = s->tsig[j];
      s->tsig[j] = s->tsig[j - 1];
      s->tsig[j - 1] = t;
    }
}

void dm_seq_free(dm_seq *s) {
  free(s->ev);
  free(s->blob);
  free(s->tempo);
  free(s->tsig);
  memset(s, 0, sizeof(*s));
}

HRESULT dm_smf_read(dm_seq *s, const BYTE *data, DWORD size) {
  smf_reader r;
  long division;
  int ntracks, k;
  DWORD at;
  memset(s, 0, sizeof(*s));
  memset(&r, 0, sizeof(r));
  r.seq = s;
  if (size < 14 || memcmp(data, "MThd", 4) || dm_rd32be(data + 4) < 6)
    return DMUS_E_UNSUPPORTED_STREAM;
  ntracks = (int)dm_rd16be(data + 10);
  division = (long)dm_rd16be(data + 12);
  if (division & 0x8000) {
    /* SMPTE time: frames for each second and ticks for each frame. A
     * quarter note is 0.5 s at the default tempo. */
    long fps = 256 - ((division >> 8) & 0xFF);
    division = fps * (division & 0xFF) / 2;
  }
  if (division <= 0)
    return DMUS_E_UNSUPPORTED_STREAM;
  at = 8 + dm_rd32be(data + 4);
  for (k = 0; k < ntracks && at + 8 <= size && !r.failed; k++) {
    DWORD len = dm_rd32be(data + at + 4);
    MUSIC_TIME end;
    if (len > size - at - 8)
      len = size - at - 8;
    if (!memcmp(data + at, "MTrk", 4)) {
      end = read_track(&r, data + at + 8, data + at + 8 + len, division);
      if (end > s->length)
        s->length = end;
    } else {
      k--; /* an unknown chunk is not a track */
    }
    at += 8 + len;
  }
  /* The events of all the tracks in time order. */
  if (!r.failed) {
    qsort(s->ev, (size_t)s->nev, sizeof(dm_mev), ev_compare);
    sort_maps(s);
    if (!s->ntempo || s->tempo[0].time > 0)
      add_tempo(&r, 0, DEFAULT_BPM);
    if (!s->ntsig || s->tsig[0].time > 0)
      add_tsig(&r, 0, 4, 4);
    sort_maps(s);
  }
  if (r.failed) {
    dm_seq_free(s);
    return E_OUTOFMEMORY;
  }
  return S_OK;
}
