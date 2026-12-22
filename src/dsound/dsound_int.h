/* dsound_int.h - the internal types of DirectSound in softgfx.
 *
 * DirectSound is a software mixer. All the buffers of all the
 * DirectSound objects are in one list. ds_update mixes the playing
 * buffers into the sound device of the back end until the device has
 * DS_LATENCY_MS of sound in its queue. Each method of each interface
 * calls ds_enter, which calls ds_update. The idle functions of softgfx
 * (SgfxPumpEvents, WaitForVerticalBlank, WaitForSingleObject) also call
 * ds_update. On Win32, a thread calls ds_update too, and a critical
 * section protects the state.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DSOUND_INT_H
#define SGFX_DSOUND_INT_H

#include <stddef.h>

#include "../../include/dsound.h"
#include "../sgfx_int.h"

/* Gives the object that holds the interface member m at the pointer p. */
#define DS_CONTAINER(p, type, m) ((type *)(void *)((char *)(p) - offsetof(type, m)))

/* The sound in the queue of the device, in milliseconds. */
#define DS_LATENCY_MS 100

/* The most device frames that the mixer mixes at one time. */
#define DS_CHUNK 256

typedef struct ds_object ds_object;
typedef struct ds_buffer ds_buffer;
typedef struct ds_fx ds_fx;

/* The bytes of a buffer. A duplicate buffer uses the same bytes. */
typedef struct ds_data {
  unsigned char *bytes;
  DWORD size;
  int ref;
} ds_data;

/* A DirectSound buffer. The primary buffer has the 3D listener; a
 * secondary buffer has the 3D buffer and the notifications. */
struct ds_buffer {
  IDirectSoundBuffer iface;
  IDirectSoundBuffer8 iface8; /* for the buffers of DirectSound 8 */
  IDirectSound3DBuffer i3d;
  IDirectSound3DListener ilistener;
  IDirectSoundNotify inotify;
  ULONG ref;
  ds_object *ds;
  ds_buffer *next; /* the list of all the buffers */
  DWORD flags;     /* DSBCAPS_ flags */
  int primary;
  WAVEFORMATEX fmt;
  DWORD frame; /* the bytes of one frame */
  ds_data *data;
  DWORD frames; /* the size in frames */

  int playing, looping;
  int draining;           /* the last frame is mixed; the device plays the rest */
  unsigned long end_mark; /* the device frame after the last frame */
  DWORD pos, frac;        /* the mix position: frames and 1/65536 frames */
  unsigned long mixed;    /* device frames mixed since Play */
  LONG volume, pan;
  DWORD freq; /* 0: the rate of the format */

  DSBPOSITIONNOTIFY *notify;
  DWORD nnotify;
  DWORD last_play; /* the play cursor at the last check, in bytes */

  /* 3D sound: the current values and the values of
   * CommitDeferredSettings. */
  DS3DBUFFER cur3d, def3d;
  int deferred;
  /* The results of the 3D calculation. */
  float gain3d, pan3d, doppler;

  ds_fx **fx; /* the effects of SetFX, in order */
  DWORD nfx;
};

/* A DirectSound object. */
struct ds_object {
  IDirectSound iface;
  IDirectSound8 iface8;
  int ver8; /* made by DirectSoundCreate8 */
  ULONG ref;
  DWORD level;
  HWND hwnd;
  DWORD speaker;
  ds_buffer *primary;
};

/* The sound device and the state that all objects share. */
typedef struct ds_device {
  int users; /* the DirectSound objects */
  int open;  /* the device of the back end is open */
  int null;  /* no device: the frames go away at the speed of a clock */
  sgfx_audio_fmt fmt;
  long target;           /* the frames to keep in the queue */
  unsigned long written; /* all the frames written to the device */
  unsigned long null_ticks;
  long null_queued, null_rem;
  ds_buffer *buffers;
  WAVEFORMATEX primary_fmt;
  int writeprimary; /* a program writes the primary buffer */
  LONG volume, pan; /* of the primary buffer */
  DS3DLISTENER lis, lis_def;
  int lis_deferred;
  int in_update;
} ds_device;

extern ds_device ds_dev;

/* A function that ds_update calls before it mixes, or NULL. DirectMusic
 * writes the frames of its synthesizer there. */
extern void (*ds_before_mix)(void);

/* Locks the state (Win32) and mixes the sound. Each method calls it. */
void ds_enter(void);
/* Unlocks the state and gives hr. */
HRESULT ds_leave(HRESULT hr);
/* Mixes sound into the device until its queue is full. */
void ds_update(void);
/* Gives the frames that the device played since it opened. */
unsigned long ds_played(void);
/* Gives the frames in the queue of the device. */
long ds_queued(void);
/* Opens the device with the format of the primary buffer again. */
void ds_reopen(void);

/* Gives the gain (0 to 32768) of a volume in 1/100 dB (-10000 to 0). */
long ds_db_gain(long volume);
/* Mixes n device frames of buffer b into acc (pairs of left and right
 * values). start is the device frame of acc[0]. */
void ds_mix_buffer(ds_buffer *b, long *acc, long n, unsigned long start);
/* Gives the step of b (Q16 frames of b for each device frame). */
DWORD ds_step(const ds_buffer *b);

/* Makes a buffer for CreateSoundBuffer. */
HRESULT ds_buffer_create(ds_object *ds, LPCDSBUFFERDESC desc, ds_buffer **out);
/* Makes a duplicate of a secondary buffer. */
HRESULT ds_buffer_duplicate(ds_object *ds, ds_buffer *src, ds_buffer **out);
/* Gives the buffer of an IDirectSoundBuffer pointer. */
ds_buffer *ds_buffer_of(LPDIRECTSOUNDBUFFER p);
/* Gives the play and the write cursors of b in bytes. */
void ds_cursors(ds_buffer *b, DWORD *play, DWORD *write);
/* Stops b, signals its stop notifications and sets its position to 0
 * when end is set. */
void ds_buffer_stop(ds_buffer *b, int end);
/* Signals the notifications of b between the last check and now. */
void ds_buffer_notify(ds_buffer *b);

/* Sets the effects of b (SetFX). Fills results when it is not NULL. */
HRESULT ds_fx_set(ds_buffer *b, DWORD count, LPCDSEFFECTDESC desc, LPDWORD results);
/* Gives the interface iid of effect index of the class cls
 * (GetObjectInPath). */
HRESULT ds_fx_object(ds_buffer *b, REFGUID cls, DWORD index, REFGUID iid, LPVOID FAR *out);
/* Removes all the effects of b. */
void ds_fx_free(ds_buffer *b);
/* Processes n frames of b at acc (pairs of left and right values) with
 * the effects of b. */
void ds_fx_process(ds_buffer *b, long *acc, long n);

/* Sets the default 3D values of a buffer and of the listener. */
void ds3d_buffer_init(ds_buffer *b);
void ds3d_listener_init(void);
/* Calculates the 3D gain, pan and Doppler factor of b. */
void ds3d_update(ds_buffer *b);
/* The tables of the 3D interfaces. */
extern const IDirectSound3DBufferVtbl ds3d_buffer_vtbl;
extern const IDirectSound3DListenerVtbl ds3d_listener_vtbl;

/* Adds and removes a reference to a DirectSound object. */
void ds_object_addref(ds_object *ds);
void ds_object_release(ds_object *ds);

/* Gives 1 when the two GUIDs are equal. */
int ds_guid_equal(const GUID *a, const GUID *b);
/* The interface ID of IUnknown. */
extern const GUID ds_iid_unknown;

/* Copies the frames that the input device recorded to the capture
 * buffer (capture.c). ds_enter calls it. */
void ds_capture_poll(void);
/* Sets *dst to the capture device GUID when src is a capture GUID, and
 * gives 1; else gives 0. */
int ds_capture_device_id(LPCGUID src, LPGUID dst);

/* Signals an event of a notification (not on Win16). */
void ds_signal(HANDLE event);

#endif
