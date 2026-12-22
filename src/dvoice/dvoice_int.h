/* dvoice_int.h - the internal interface of DirectPlay Voice.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DVOICE_INT_H
#define SGFX_DVOICE_INT_H

#include "../../include/dvoice.h"
#include "../dplay/dp8_int.h"

/* The voice format: 8 kHz, 16-bit, mono, in frames of 40 ms. */
#define DV_RATE 8000
#define DV_FRAME 320
#define DV_FRAME_MS 40
/* The transmission continues for 400 ms after the voice stops. */
#define DV_HANGOVER_FRAMES 10
/* The largest encoded frame (PCM). */
#define DV_MAX_FRAME (DV_FRAME * 2)
/* The frames that a player queue holds. */
#define DV_QUEUE 8

/* ---- Codecs (dvcodec.c) ---- */

/* A codec. Each encoded frame is complete: a lost frame does not
 * change the frames after it. */
typedef struct dv_codec {
  const GUID *guid;
  const char *name;
  const char *description;
  DWORD frame_bytes; /* the size of one encoded frame */
  /* Encodes DV_FRAME samples into frame_bytes bytes. */
  void (*encode)(const short *in, BYTE *out);
  /* Decodes frame_bytes bytes into DV_FRAME samples. */
  void (*decode)(const BYTE *in, short *out);
} dv_codec;

/* Gives the codec of a compression type, or NULL. */
const dv_codec *dv_codec_find(const GUID *guid);
/* GetCompressionTypes of the client and the server. */
HRESULT dv_compression_types(LPVOID data, LPDWORD size, LPDWORD count, DWORD flags);
/* Gives the peak level of a frame, 0 to 99. */
DWORD dv_peak(const short *s, int n);

/* ---- The wire messages (dvoice.c) ---- */

/* To the server (bit 7 set, see DP8_VOICE_TO_SERVER). */
#define DVW_CONNECT 0x81    /* u32 flags (DVPLAYERCAPS_) */
#define DVW_DISCONNECT 0x82 /* - */
#define DVW_SPEAK 0x83      /* u8 seq, u16 count, count x u32 targets, frame */
/* To a client. */
#define DVW_ACCEPT 0x01       /* u32 type, u32 flags, GUID, u32 quality, u32 aggressiveness */
#define DVW_REFUSE 0x02       /* u32 hr */
#define DVW_ADD 0x03          /* u32 player, u32 flags (DVPLAYERCAPS_) */
#define DVW_DELETE 0x04       /* u32 player */
#define DVW_TARGETS 0x05      /* u16 count, count x u32 targets */
#define DVW_DISCONNECTED 0x06 /* - */
#define DVW_LOST 0x07         /* u32 hr */
#define DVW_SPEECH 0x08       /* u32 source, u8 seq, frame */

/* A message writer with room for the largest message. */
typedef struct dv_wr {
  BYTE b[16 + 64 * 4 + DV_MAX_FRAME];
  DWORD n;
} dv_wr;

void dv_put8(dv_wr *w, BYTE v);
void dv_put16(dv_wr *w, WORD v);
void dv_put32(dv_wr *w, DWORD v);
void dv_putbytes(dv_wr *w, const void *p, DWORD n);

/* A message reader. err is set when the message is too short. */
typedef struct dv_rd {
  const BYTE *p;
  DWORD n;
  int err;
} dv_rd;

BYTE dv_get8(dv_rd *r);
WORD dv_get16(dv_rd *r);
DWORD dv_get32(dv_rd *r);
/* Gives n bytes, or NULL. */
const BYTE *dv_getbytes(dv_rd *r, DWORD n);

/* ---- The common part of the voice objects (dvoice.c) ---- */

/* A message that waits for the message handler. The message structure
 * (dwSize bytes) follows, then the targets of DVMSGID_SETTARGETS. */
typedef struct dv_ev {
  struct dv_ev *next;
  DWORD type;
} dv_ev;

typedef struct dv_base dv_base;

/* What makes a client or a server different. */
typedef struct dv_kind {
  int slot;        /* DP8_VOICE_ */
  const GUID *iid; /* the interface */
  /* Initialize checks the transport. */
  HRESULT (*check)(dp8_obj *o);
  /* The last Release: leaves the session and frees the object. */
  void (*destroy)(dv_base *b);
  /* The hooks of the transport. */
  void (*recv)(dv_base *b, DPNID from, dv_rd *r, BYTE type);
  void (*gone)(dv_base *b, DPNID player);
  void (*ended)(dv_base *b, HRESULT hr);
  void (*pump)(dv_base *b);
} dv_kind;

/* The common part of a voice object. Each object starts with its
 * interface, then this structure. */
struct dv_base {
  const dv_kind *kind;
  ULONG ref;
  PDVMESSAGEHANDLER handler;
  PVOID user;
  DWORD *mask, nmask; /* SetNotifyMask (nmask 0: all the messages) */
  dp8_obj *dp8;       /* the transport (with a reference) */
  dp8_voice hook;
  dv_ev *head, *tail;
  int dispatching;
};

/* Initialize: keeps the transport and puts the hooks in its slot. */
/* Sets the common part of a new object. */
void dv_base_init(dv_base *b, const dv_kind *kind);
/* QueryInterface, AddRef and Release of each object. self is the
 * interface pointer of the object. */
HRESULT dv_query(dv_base *b, void *self, REFIID riid, LPVOID FAR *out);
ULONG dv_addref(dv_base *b);
ULONG dv_release(dv_base *b);
HRESULT dv_initialize(dv_base *b, IUnknown FAR *transport, PDVMESSAGEHANDLER handler, PVOID ctx,
                      LPDWORD mask, DWORD nmask);
/* Removes the hooks and releases the transport. */
void dv_detach(dv_base *b);
/* Releases the memory of the common part (destroy calls it). */
void dv_base_free(dv_base *b);
HRESULT dv_set_notify_mask(dv_base *b, LPDWORD mask, DWORD n);
/* Puts a message (a DVMSG_ structure of size bytes) in the queue. */
void dv_post(dv_base *b, DWORD type, const void *msg, DWORD size);
/* Puts DVMSGID_SETTARGETS with a copy of the targets. */
void dv_post_targets(dv_base *b, const DVID *t, DWORD n);
/* Gives the waiting messages to the message handler. */
void dv_dispatch(dv_base *b);
/* Sends a message of the writer. */
HRESULT dv_send(dv_base *b, DVID to, const dv_wr *w, int reliable);
/* Pumps the engine until done() gives 1 or ms elapse. */
int dv_wait(dv_base *b, int (*done)(dv_base *b), unsigned long ms);
/* Checks the targets of SetTransmitTargets. */
HRESULT dv_check_targets(dv_base *b, const DVID *t, DWORD n, DWORD flags);
/* GetTransmitTargets. */
HRESULT dv_get_targets(const DVID *t, DWORD n, PDVID out, LPDWORD count, DWORD flags);
/* Gives 1 when "player" receives a message to target t. */
int dv_target_has(dv_base *b, DVID t, DVID player);
/* Releases the memory of a target list and copies n targets into it. */
HRESULT dv_copy_targets(DVID **dst, DWORD *dn, const DVID *src, DWORD n);
/* Sets the voice format: 8 kHz, 16-bit, mono. */
void dv_voice_format(WAVEFORMATEX *f);
/* Gives the milliseconds of the engine clock. */
unsigned long dv_ticks(void);

/* A player queue of decoded frames. */
typedef struct dv_queue {
  short frame[DV_QUEUE][DV_FRAME];
  int head, count;
  int ready;          /* 1 after the first frames came: the output takes frames */
  unsigned long last; /* the time of the last frame */
} dv_queue;

/* Puts a frame at the end (the oldest frame goes when the queue is
 * full). now is the time. */
void dv_queue_put(dv_queue *q, const short *frame, unsigned long now);
/* Takes the first frame, or gives NULL when no frame is ready. */
const short *dv_queue_take(dv_queue *q, unsigned long now);

/* The objects. */
HRESULT dv_client_create(void FAR *FAR *out);
HRESULT dv_server_create(void FAR *FAR *out);

#endif /* SGFX_DVOICE_INT_H */
