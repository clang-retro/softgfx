/* dmusic_int.h - the internal types of DirectMusic in softgfx.
 *
 * DirectMusic has three layers:
 *
 * - The synthesizer (synth.c, dls.c, gmset.c): channels, voices,
 *   instruments and waves. It has no COM interface. It renders MIDI
 *   messages to 16-bit stereo frames with integer arithmetic.
 * - The port (port.c): IDirectMusicPort. It keeps the events of the
 *   buffers in time order and writes the frames of the synthesizer into
 *   a DirectSound buffer before each mix of DirectSound.
 * - The DirectMusic object (dmusic.c), the buffers (buffer.c) and the
 *   clocks (clock.c).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DMUSIC_INT_H
#define SGFX_DMUSIC_INT_H

#include <stddef.h>

#include "../../include/dls2.h"
#include "../../include/dmusici.h"
#ifdef SGFX_WINDOWS
#ifdef _WIN32
#include <objbase.h>
#else
#include <ole2.h>
#endif
#else
#include "../../include/sgfx_objidl.h"
#endif
#include "../sgfx_int.h"

/* Gives the object that holds the interface member m at the pointer p. */
#define DM_CONTAINER(p, type, m) ((type *)(void *)((char *)(p) - offsetof(type, m)))

/* ---- Tables (tables.c) ---- */

extern const short dm_sine[256];
extern const unsigned long dm_pow2_semi[12];
extern const unsigned long dm_pow2_cent[100];
extern const short dm_curve_cb[128];
extern const short dm_pan_gain[129];
extern const unsigned short dm_pow2_gain[64];

/* Gives 2^(cents / 1200) * v, for v up to 2^31 and cents from -24000
 * to 24000. */
unsigned long dm_scale_cents(unsigned long v, long cents);
/* Gives the gain in Q15 of an attenuation in cB (0 is 32767). */
long dm_cb_gain(long cb);

/* ---- The synthesizer ---- */

/* The limits of the synthesizer. */
#define DM_MAX_VOICES 256
#define DM_MAX_GROUPS 64
#define DM_BLOCK 32 /* the frames of one control block */

/* A time in time cents that means no time (the DLS value 0x80000000). */
#define DM_TC_ZERO (-32768L * 65536L)

/* An envelope (DLS units divided by 65536: time cents, tenths of a
 * percent). */
typedef struct dm_eg {
  long delay, attack, hold, decay, release; /* time cents */
  long sustain;                             /* 0 to 1000 */
  long vel2attack, key2decay;               /* time cents */
  long range;                               /* the pitch EG: cents */
} dm_eg;

/* An articulation: the DLS values that the synthesizer uses, divided
 * by 65536. */
typedef struct dm_art {
  dm_eg eg1, eg2;                              /* volume and pitch envelopes */
  long lfo_freq;                               /* absolute pitch cents */
  long lfo_delay;                              /* time cents */
  long lfo_att, lfo_pitch;                     /* cB and cents for a full LFO */
  long mw_att, mw_pitch;                       /* the same for the mod wheel */
  long vib_freq, vib_delay, vib_pitch, mw_vib; /* the vibrato LFO (DLS 2) */
  long pan;                                    /* -500 to 500 */
  long key2pitch;                              /* cents for each key (100) */
  long vel2att;                                /* cB for velocity 1 (960) */
  long press_pitch, press_att;                 /* channel pressure (DLS 2) */
} dm_art;

/* A wave: 16-bit mono samples. */
typedef struct dm_wave {
  struct dm_wave *next;
  DWORD id;
  short *pcm;
  unsigned long len;
  unsigned long rate;
  int users; /* the voices that play it */
} dm_wave;

/* A region of an instrument. */
typedef struct dm_region {
  BYTE key_lo, key_hi, vel_lo, vel_hi;
  USHORT options, key_group;
  DWORD wave_id;
  dm_wave *wave; /* the built-in waves only; else found by wave_id */
  int unity;     /* the unity note */
  long fine;     /* cents */
  long att;      /* cB */
  int looped;    /* 0: no loop, 1: a forward loop, 2: a loop until the release */
  unsigned long loop_start, loop_len;
  const dm_art *art;
} dm_region;

/* An instrument. */
typedef struct dm_inst {
  struct dm_inst *next;
  DWORD id;
  DWORD patch;
  dm_region *regions;
  int nregions;
  dm_art *arts; /* the articulations of the instrument and its regions */
  int narts;
  int users;
} dm_inst;

/* The state of one MIDI channel. */
typedef struct dm_channel {
  BYTE bank_msb, bank_lsb, program;
  BYTE volume, expression, pan, mod, pressure;
  BYTE sustain, drums;
  int bend;        /* -8192 to 8191 */
  long bend_range; /* cents */
  long tuning;     /* cents: fine and coarse tuning */
  int rpn;         /* the selected RPN, or -1 */
  BYTE rpn_msb, rpn_lsb, data_msb;
  DWORD priority;
} dm_channel;

/* The states of an envelope. */
enum {
  DM_EG_DELAY,
  DM_EG_ATTACK,
  DM_EG_HOLD,
  DM_EG_DECAY,
  DM_EG_SUSTAIN,
  DM_EG_RELEASE,
  DM_EG_OFF
};

/* A running envelope. The levels are 0 to 1 << 24. */
typedef struct dm_egstate {
  int state;
  long level;
  long left;        /* frames left in the delay or the hold */
  long attack_step; /* the change of the level for each frame */
  long hold;        /* the frames of the hold */
  long decay_step;
  long sustain;
  long release_step;
} dm_egstate;

/* A voice. */
typedef struct dm_voice {
  int on;
  int group, chan, key, vel;
  int released, sustained;
  unsigned long age;
  const dm_region *rgn;
  const dm_art *art;
  dm_inst *inst;
  dm_wave *wave;
  unsigned long pos;   /* the sample */
  unsigned short frac; /* 1/65536 sample */
  unsigned long step;  /* Q16 samples for each frame */
  long base_cents;     /* the pitch before the controllers */
  long base_att;       /* the attenuation before the controllers, cB */
  dm_egstate eg1, eg2;
  DWORD lfo_phase, lfo_inc; /* Q32 phase, triangle */
  long lfo_wait;
  DWORD vib_phase, vib_inc;
  long vib_wait;
  long gl, gr; /* the gains at the end of the last block, Q15 */
} dm_voice;

/* The synthesizer. */
typedef struct dm_synth {
  long rate;
  int nvoices;
  int ngroups;
  dm_voice *voices;
  dm_channel *chans;     /* 16 for each group */
  dm_inst *insts;        /* downloaded */
  dm_wave *waves;        /* downloaded */
  dm_inst *builtin[129]; /* the built-in programs and the drum kit (128) */
  unsigned long clock;   /* voices started */
  DWORD lost;            /* notes lost to the voice limit */
  long peak;             /* the peak of the last render, 0 to 32767 */
  long *acc;             /* DM_BLOCK frames, left and right */
  long master;           /* the master gain, Q15 (32768 is 0 dB) */
} dm_synth;

/* Makes a synthesizer. Gives NULL when there is no memory. */
dm_synth *dm_synth_new(long rate, int voices, int groups);
/* Destroys a synthesizer. */
void dm_synth_free(dm_synth *s);
/* Sets the number of channel groups. Gives 0 when there is no memory. */
int dm_synth_set_groups(dm_synth *s, int groups);
/* Plays a MIDI message of the channel group (from 1): a short message
 * or a system exclusive message. */
void dm_synth_midi(dm_synth *s, int group, const BYTE *msg, DWORD len);
/* Stops all the voices and sets the controllers to their defaults. */
void dm_synth_reset(dm_synth *s);
/* Renders frames (16-bit stereo, left first). */
void dm_synth_render(dm_synth *s, short *out, long frames);
/* Sets the master volume in 1/100 dB (-9600 to 600). */
void dm_synth_set_volume(dm_synth *s, long mb);
/* Stops a voice now. */
void dm_voice_stop(dm_voice *v);
/* Gives the voices that play. */
int dm_synth_active(const dm_synth *s);

/* Takes a download (DMUS_DOWNLOADINFO and its parts). On success, the
 * synthesizer copies what it needs; *kind is the DMUS_DOWNLOADINFO_
 * kind and *id its ID. */
HRESULT dm_synth_download(dm_synth *s, const void *data, DWORD size);
/* Removes the instrument or the wave with the download ID id. */
HRESULT dm_synth_unload(dm_synth *s, DWORD id);
/* Gives the downloaded wave with the ID id, or NULL. */
dm_wave *dm_synth_wave(dm_synth *s, DWORD id);

/* Sets the default articulation of DLS. */
void dm_art_default(dm_art *a);
/* Destroys an instrument and its regions. */
void dm_inst_free(dm_inst *inst);

/* Makes the built-in instrument of a GM program (0 to 127) or the drum
 * kit (128). Gives NULL when there is no memory. */
dm_inst *dm_gm_build(int program);

/* ---- COM objects ---- */

typedef struct dm_object dm_object;
typedef struct dm_port dm_port;

/* A clock (IReferenceClock). The master clock and the latency clock of
 * a port differ only in their time function. */
typedef struct dm_clock {
  IReferenceClock iface;
  ULONG ref;
  REFERENCE_TIME (*now)(struct dm_clock *c);
  dm_port *port; /* the latency clock */
} dm_clock;

/* Gives the time of the master clock. */
REFERENCE_TIME dm_master_time(void);
/* Makes a clock with the time function now. */
dm_clock *dm_clock_new(REFERENCE_TIME (*now)(dm_clock *c), dm_port *port);

/* The DirectMusic object. */
struct dm_object {
  IDirectMusic8 iface; /* also IDirectMusic2 */
  IDirectMusic iface7;
  ULONG ref;
  LPDIRECTSOUND ds; /* SetDirectSound, or NULL */
  int own_ds;       /* the object made ds */
  IReferenceClock *external;
  dm_clock *master;
};

/* An event of a port: a MIDI message at a time. */
typedef struct dm_event {
  struct dm_event *next;
  REFERENCE_TIME time;
  DWORD group;
  DWORD len;
  BYTE data[4]; /* more for a system exclusive message */
} dm_event;

/* A download of a port (IDirectMusicDownload). */
typedef struct dm_download {
  IDirectMusicDownload iface;
  ULONG ref;
  struct dm_download *next;
  void *data;
  DWORD size;
  DWORD id; /* the ID of a downloaded buffer, else 0 */
  int loaded;
} dm_download;

/* A port: the software synthesizer of softgfx. */
/* A wave of a collection that a port downloaded. The instruments that
 * use it share it. */
typedef struct dm_pwave {
  struct dm_pwave *next;
  DWORD serial; /* the collection */
  ULONG pool;   /* the index in the pool table */
  DWORD id;     /* the download ID */
  int refs;
} dm_pwave;

struct dm_port {
  IDirectMusicPort iface;
  IDirectMusicPortDownload idl;
  IDirectMusicThru ithru;
  ULONG ref;
  dm_object *dm;
  DMUS_PORTPARAMS8 params;
  dm_synth *synth;
  int active;
  LPDIRECTSOUND ds;
  LPDIRECTSOUNDBUFFER dsb;
  DWORD dsb_bytes;            /* the size of the buffer */
  DWORD write;                /* the byte where the next frame goes */
  unsigned long written;      /* the frames that the port wrote */
  unsigned long played;       /* the frames that the buffer played */
  DWORD last_play;            /* the play cursor at the last fill */
  unsigned long anchor_frame; /* the frame of the time anchor_time */
  REFERENCE_TIME anchor_time;
  dm_event *events; /* in time order */
  dm_download *downloads;
  dm_pwave *waves;
  DWORD next_id;
  dm_clock *latency;
  struct dm_port *next_port;
  short *frames; /* DM_BLOCK * 8 frames */
};

/* Gives the latency time of a port: the earliest time of an event that
 * the port can still play at its time. */
REFERENCE_TIME dm_port_latency(dm_port *p);

/* Puts a MIDI message in the events of a port, in time order. The
 * caller holds the lock. */
HRESULT dm_port_queue(dm_port *p, REFERENCE_TIME t, DWORD group, const BYTE *data, DWORD len);
/* Removes the events of a port at or after a time. */
void dm_port_flush(dm_port *p, REFERENCE_TIME from);

/* Gives the port of softgfx of an interface, or NULL. */
dm_port *dm_port_of(IDirectMusicPort FAR *port);
/* The performances set it: the ports call it before they render. */
extern void (*dm_before_fill)(void);
/* Makes a performance. */
HRESULT dm_perf_create(REFIID iid, LPVOID FAR *out);
/* Makes a loader. */
HRESULT dm_loader_create(REFIID iid, LPVOID FAR *out);

/* Makes the software synthesizer port. */
HRESULT dm_port_create(dm_object *dm, const DMUS_PORTPARAMS8 *params, DWORD params_size,
                       dm_port **out);

/* An instrument of a collection. */
typedef struct dm_cinst {
  DWORD patch;
  const BYTE *data; /* the ins list in the file */
  DWORD size;
  char name[64];
} dm_cinst;

/* A DLS collection (IDirectMusicCollection, IPersistStream). */
typedef struct dm_collection {
  IDirectMusicCollection iface;
  IPersistStream ipersist;
  ULONG ref;
  DWORD serial; /* changes at each load */
  BYTE *file;
  dm_cinst *insts;
  int ninsts;
  const BYTE *pool; /* the data of the wvpl list */
  DWORD pool_size;
  const BYTE *cues; /* the offsets of the pool table */
  DWORD ncues;
} dm_collection;

/* An instrument (IDirectMusicInstrument). */
typedef struct dm_instrument {
  IDirectMusicInstrument iface;
  ULONG ref;
  dm_collection *coll;
  int index;
  DWORD patch;
} dm_instrument;

/* An instrument that a port downloaded
 * (IDirectMusicDownloadedInstrument). */
typedef struct dm_dlinst {
  IDirectMusicDownloadedInstrument iface;
  ULONG ref;
  dm_port *port;
  DWORD id;
  int loaded;
  dm_pwave **waves;
  int nwaves;
} dm_dlinst;

HRESULT dm_collection_create(dm_collection **out);
/* Gives the collection of an interface, or NULL. */
dm_collection *dm_collection_of(IUnknown FAR *u);
/* Loads a collection from a copy of a DLS file in memory. */
HRESULT dm_collection_load(dm_collection *c, const void *data, DWORD size);
/* Gives the instrument of softgfx of an interface, or NULL. */
dm_instrument *dm_instrument_of(IDirectMusicInstrument FAR *i);
/* Makes the download of an instrument with the download ID id.
 * wave_id gives the download ID of the wave at a pool index, or 0 when
 * the wave cannot be downloaded. Only the regions that meet a note range
 * are in the download (all the regions when nranges is 0). */
HRESULT dm_collection_build_inst(dm_collection *c, int index, DWORD patch,
                                 const DMUS_NOTERANGE *ranges, DWORD nranges,
                                 DWORD (*wave_id)(void *ctx, ULONG pool), void *ctx, DWORD id,
                                 void **out, DWORD *size);
/* Makes the download of the wave at a pool index. */
HRESULT dm_collection_build_wave(dm_collection *c, ULONG pool, DWORD id, void **out, DWORD *size);

/* Downloads an instrument of a collection to a port, and unloads it. */
HRESULT dm_port_download_instrument(dm_port *p, IDirectMusicInstrument FAR *inst,
                                    IDirectMusicDownloadedInstrument FAR *FAR *out,
                                    const DMUS_NOTERANGE *ranges, DWORD nranges);
HRESULT dm_port_unload_instrument(dm_port *p, IDirectMusicDownloadedInstrument FAR *inst);
/* Frees the waves of a port. */
void dm_port_free_waves(dm_port *p);

/* Makes a buffer. */
HRESULT dm_buffer_create(const DMUS_BUFFERDESC *desc, IDirectMusicBuffer **out);
/* Gives the bytes, the size and the start time of a buffer of
 * softgfx, or 0 when the buffer is not from softgfx. */
int dm_buffer_data(IDirectMusicBuffer *b, const BYTE **data, DWORD *size, REFERENCE_TIME *start);

/* Fills the caps of the software synthesizer port. */
void dm_port_caps(DMUS_PORTCAPS *caps);

/* Locks the state (Win32) and unlocks it. */
void dm_enter(void);
HRESULT dm_leave(HRESULT hr);

/* ---- RIFF files and downloads (riff.c) ---- */

#define DM_FOURCC_RIFF mmioFOURCC('R', 'I', 'F', 'F')
#define DM_FOURCC_LIST mmioFOURCC('L', 'I', 'S', 'T')
#define DM_FOURCC_FMT mmioFOURCC('f', 'm', 't', ' ')
#define DM_FOURCC_DATA mmioFOURCC('d', 'a', 't', 'a')
#define DM_FOURCC_INFO mmioFOURCC('I', 'N', 'F', 'O')
#define DM_FOURCC_INAM mmioFOURCC('I', 'N', 'A', 'M')

/* Reads a little-endian value, or a big-endian value (be). */
WORD dm_rd16(const BYTE *p);
DWORD dm_rd32(const BYTE *p);
WORD dm_rd16be(const BYTE *p);
DWORD dm_rd32be(const BYTE *p);

/* A cursor on the chunks of a RIFF list. */
typedef struct dm_riff {
  const BYTE *p;
  DWORD left;
} dm_riff;

/* A chunk. For a RIFF or LIST chunk, type is the list type and data
 * starts after it. */
typedef struct dm_chunk {
  FOURCC id;
  FOURCC type;
  const BYTE *data;
  DWORD size;
} dm_chunk;

/* Puts a cursor on the chunks in size bytes at data. */
void dm_riff_open(dm_riff *r, const BYTE *data, DWORD size);
/* Reads the next chunk. Gives 0 at the end or at a bad chunk. */
int dm_riff_next(dm_riff *r, dm_chunk *c);
/* Finds the first child of parent with the ID id and, when type is not
 * 0, the list type type. */
int dm_riff_find(const dm_chunk *parent, FOURCC id, FOURCC type, dm_chunk *out);

/* A download that is being built. */
typedef struct dm_build {
  BYTE *data;
  DWORD len, cap;
  ULONG *table;
  DWORD n, ncap;
  int failed;
} dm_build;

void dm_build_init(dm_build *b);
void dm_build_free(dm_build *b);
/* Adds a part of size bytes, set to zero, and gives its index. A part
 * moves when the next part is added: use dm_build_ptr again. */
ULONG dm_build_part(dm_build *b, DWORD size);
void *dm_build_ptr(dm_build *b, ULONG i);
/* Makes the download (free it with free) and frees nothing. */
HRESULT dm_build_finish(dm_build *b, DWORD type, DWORD id, void **out, DWORD *size);

/* ---- Sequences (smf.c) ---- */

/* A MIDI event of a sequence. A system exclusive message has len 0 and
 * its bytes in the blob of the sequence. */
typedef struct dm_mev {
  MUSIC_TIME time;
  WORD pchannel;
  BYTE len;
  BYTE msg[3];
  DWORD blob, blob_len;
  long order; /* the order in the file */
} dm_mev;

/* A tempo change, in beats (quarter notes) for each minute. */
typedef struct dm_tempo {
  MUSIC_TIME time;
  double bpm;
} dm_tempo;

/* A time signature. */
typedef struct dm_tsig {
  MUSIC_TIME time;
  BYTE beats, beat;
  WORD grids;
} dm_tsig;

/* The music of a segment: events, tempo changes and time signatures in
 * time order. There is always a tempo and a time signature at time 0. */
typedef struct dm_seq {
  dm_mev *ev;
  long nev;
  BYTE *blob;
  long nblob;
  dm_tempo *tempo;
  int ntempo;
  dm_tsig *tsig;
  int ntsig;
  MUSIC_TIME length;
} dm_seq;

/* Reads a Standard MIDI File. */
HRESULT dm_smf_read(dm_seq *s, const BYTE *data, DWORD size);
void dm_seq_free(dm_seq *s);

/* ---- Thunks ----
 *
 * An object of the performance layer has a DirectX 6 interface and a
 * DirectX 8 interface with the same first methods. Each method is in a
 * list: M(return type, name, (, parameters), (, arguments)). The
 * functions of the object take the object; the thunks of each
 * interface give the object to them, so each table has functions of its
 * own type. */
#define DM_ID(...) __VA_ARGS__
#define DM_THUNK(I, prefix, impl, get, ret, name, params, args)                                    \
  static ret STDMETHODCALLTYPE prefix##name(I FAR *This DM_ID params) {                            \
    return impl##name(get(This) DM_ID args);                                                       \
  }

/* ---- Segments, segment states and the performance ---- */

typedef struct dm_perf dm_perf;

/* An instrument that a segment downloaded (GUID_Download). */
typedef struct dm_segdl {
  struct dm_segdl *next;
  IDirectMusicDownloadedInstrument FAR *inst;
  IDirectMusicPort FAR *port;
} dm_segdl;

/* A segment (IDirectMusicSegment8, IDirectMusicSegment,
 * IDirectMusicObject, IPersistStream). */
typedef struct dm_segment {
  IDirectMusicSegment8 iface;
  IDirectMusicSegment iface7;
  IDirectMusicObject iobj;
  IPersistStream ipersist;
  ULONG ref;
  dm_seq seq;
  DWORD repeats, resolution;
  MUSIC_TIME start_point, loop_start, loop_end;
  DMUS_OBJECTDESC desc;
  dm_collection *dls; /* GUID_ConnectToDLSCollection, or NULL */
  dm_segdl *downloads;
} dm_segment;

/* A segment that plays (IDirectMusicSegmentState8,
 * IDirectMusicSegmentState). */
typedef struct dm_segstate {
  IDirectMusicSegmentState8 iface;
  IDirectMusicSegmentState iface7;
  ULONG ref;
  struct dm_segstate *link; /* in the list of the performance */
  dm_segment *seg;
  dm_perf *perf;    /* NULL after the performance closes */
  DWORD flags;      /* DMUS_SEGF_* */
  MUSIC_TIME start; /* the performance time of the start */
  MUSIC_TIME base;  /* the performance time of segment time 0 in this pass */
  MUSIC_TIME pos;   /* the segment time of the next event */
  MUSIC_TIME end;   /* the segment time of the end of this pass */
  long next;        /* the index of the next event */
  MUSIC_TIME stop;  /* the performance time of a stop, or MT_MAX */
  int next_tempo;   /* the index of the next tempo change */
  DWORD repeats;    /* the repeats that stay */
  int state;        /* DM_SS_* */
} dm_segstate;

#define DM_SS_WAIT 0 /* before its start */
#define DM_SS_PLAY 1
#define DM_SS_DONE 2

/* Makes a segment, and a segment state of a segment. */
HRESULT dm_segment_create(dm_segment **out);
dm_segment *dm_segment_of(IUnknown FAR *u);
HRESULT dm_segstate_create(dm_segment *seg, dm_perf *perf, DWORD flags, dm_segstate **out);
dm_segstate *dm_segstate_of(IUnknown FAR *u);

/* Give the interface of a performance or an audio path of softgfx, or NULL. */
IDirectMusicPerformance8 FAR *dm_perf_iface(IUnknown FAR *u);
IDirectMusicAudioPath FAR *dm_apath_iface(IUnknown FAR *u);
/* QueryInterface of a performance. */
HRESULT dm_perf_query(dm_perf *p, REFIID iid, LPVOID FAR *out);

/* Call the IUnknown methods of an object through an IUnknown pointer.
 * For an object of softgfx, the call uses the type of its own interface,
 * so the function type checks of the sanitizers pass. */
HRESULT dm_query(IUnknown FAR *u, REFIID iid, LPVOID FAR *out);
ULONG dm_addref(IUnknown FAR *u);
ULONG dm_release(IUnknown FAR *u);
/* Gives the object of an interface of softgfx (one value for all its
 * interfaces), or u. */
void *dm_identity(IUnknown FAR *u);

/* Gives 1 when two GUIDs are equal. */
int dm_guid_equal(const GUID *a, const GUID *b);
extern const GUID dm_iid_unknown;
extern const GUID dm_guid_null;

#endif
