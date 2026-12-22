/* dp8_int.h - the internal interface of DirectPlay 8.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DP8_INT_H
#define SGFX_DP8_INT_H

#include "../../include/dpaddr.h"
#include "../../include/dplay8.h"
#include "dplay_int.h"

typedef struct dp8_addr dp8_addr;

/* Wide strings. */
DWORD dp8_wlen(const WCHAR *s);
/* Gives a new 8-bit copy of a WCHAR string ('?' above 255). */
char *dp8_wtoa(const WCHAR *s);
/* Gives a new WCHAR copy of an 8-bit string. */
WCHAR *dp8_atow(const char *s);
/* Reads {XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX} of n characters. */
int dp8_parse_guid(const WCHAR *s, DWORD n, GUID *g);

/* Addresses. */
dp8_addr *dp8_addr_of(IDirectPlay8Address FAR *p);
/* Makes an empty address with one reference. */
HRESULT dp8_addr_create(IDirectPlay8Address FAR **out);
HRESULT dp8_addr_get_sp(IDirectPlay8Address FAR *p, GUID *sp);
/* Gives a new 8-bit copy of the host name, or NULL. */
char *dp8_addr_host(IDirectPlay8Address FAR *p);
/* Gives the port, or 0. */
DWORD dp8_addr_port(IDirectPlay8Address FAR *p);
/* Sets the provider, and the host and port when they are not 0. */
HRESULT dp8_addr_set_host(IDirectPlay8Address FAR *p, const GUID *sp, const char *host, DWORD port);

/* ---- The peer, client and server objects (dp8.c) ---- */

/* The kinds of objects. */
#define DP8_PEER 0
#define DP8_CLIENT 1
#define DP8_SERVER 2

/* The states of an object. */
#define DP8_NEW 0    /* Initialize is necessary */
#define DP8_IDLE 1   /* initialized, not in a session */
#define DP8_HOST 2   /* the host of a session */
#define DP8_JOINED 3 /* in the session of a host */
#define DP8_LOST 4   /* the session ended: Close is necessary */

/* A message that waits for the message handler. */
typedef struct dp8_ev {
  struct dp8_ev *next;
  DWORD type; /* DPN_MSGID_ */
  DPNID id, id2;
  DWORD value; /* a reason, or the round trip time */
  HRESULT hr;
  DPNHANDLE handle;
  PVOID context;
  void *block; /* the memory of the message, which data points into */
  BYTE *data;
  DWORD size;
  dp_addr from; /* the sender of a request */
  DWORD conn;   /* the connection ID of a join request */
} dp8_ev;

/* The context of a player or a group, or (in the pending list) of a
 * peer that the host accepted. */
typedef struct dp8_ctx {
  struct dp8_ctx *next;
  DWORD id;
  PVOID ctx;
} dp8_ctx;

/* A receive buffer that the program keeps until ReturnBuffer. */
typedef struct dp8_buf {
  struct dp8_buf *next;
  DPNHANDLE handle;
  void *block;
} dp8_buf;

/* The transport of DirectPlay Voice (src/dvoice). A voice object puts
 * its hooks in a slot of a DirectPlay 8 object. The engine calls them
 * with the state locked. The first byte of a voice message selects the
 * slot: with bit 7 set, the message goes to the server. */
#define DP8_VOICE_SERVER 0
#define DP8_VOICE_CLIENT 1
#define DP8_VOICE_TO_SERVER 0x80

typedef struct dp8_voice {
  void *ctx;
  /* A voice message from a player. */
  void (*recv)(void *ctx, DPNID from, const BYTE *data, DWORD size);
  /* A player left the session. */
  void (*gone)(void *ctx, DPNID player);
  /* The session ended (hr is the reason), or the transport closes. */
  void (*ended)(void *ctx, HRESULT hr);
  /* After each pump of the engine. */
  void (*pump)(void *ctx);
} dp8_voice;

/* A DirectPlay 8 object. The interface is the first member. */
typedef struct dp8_obj {
  union {
    IDirectPlay8Peer peer;
    IDirectPlay8Client client;
    IDirectPlay8Server server;
  } iface;
  int kind;
  ULONG ref;
  struct dp8_obj *next; /* the list of all the objects */
  int state;
  PVOID user;
  PFNDPNMESSAGEHANDLER handler;
  dp_object *dp; /* the session engine */
  DPNID me;      /* the local player */
  char *name;    /* the local player information (UTF-8) */
  BYTE *data;
  DWORD size;
  dp8_ctx *ctxs, *pend;
  dp8_ev *head, *tail;
  dp8_buf *bufs;
  DPNHANDLE next_handle;
  int dispatching;
  DPN_CAPS_EX caps;
  /* EnumHosts. */
  int enum_on, enum_sync;
  DPNHANDLE enum_handle;
  PVOID enum_ctx;
  DWORD enum_left, enum_retry, enum_timeout;
  unsigned long enum_last;
  struct IDirectPlay8LobbiedApplication FAR *lobby; /* RegisterLobby */
  DPNHANDLE lobby_conn;
  dp8_voice *voice[2]; /* DP8_VOICE_SERVER, DP8_VOICE_CLIENT */
} dp8_obj;

/* Makes an object of a kind with one reference. */
dp8_obj *dp8_new(int kind);
/* Gives the object of an IDirectPlay8Peer, IDirectPlay8Client or
 * IDirectPlay8Server pointer, or NULL. */
dp8_obj *dp8_from_iface(IUnknown FAR *p);
/* Gives 1 while the object is the host of a session or is in one. */
int dp8_in_session(dp8_obj *o);
/* Puts v in a slot (DP8_VOICE_), or with v NULL empties the slot.
 * Gives DPNERR_ALREADYREGISTERED when the slot is full. */
HRESULT dp8_voice_attach(dp8_obj *o, int slot, dp8_voice *v);
/* Sends a voice message from the local player to a player or a group.
 * A message to the local player goes to its own slots. */
HRESULT dp8_voice_send(dp8_obj *o, DPNID to, const void *data, DWORD size, int reliable);
/* Gives the message handler the waiting messages of each object. */
void dp8_dispatch(dp8_obj *o);

/* The methods. A Client passes its server as the player. */
ULONG dp8_release(dp8_obj *o);
HRESULT dp8_initialize(dp8_obj *o, PVOID ctx, PFNDPNMESSAGEHANDLER handler, DWORD flags);
HRESULT dp8_enum_sps(dp8_obj *o, const GUID *sp, const GUID *app, DPN_SERVICE_PROVIDER_INFO *info,
                     LPDWORD size, LPDWORD count, DWORD flags);
HRESULT dp8_cancel(dp8_obj *o, DPNHANDLE handle, DWORD flags);
HRESULT dp8_connect(dp8_obj *o, const DPN_APPLICATION_DESC *desc, IDirectPlay8Address *host,
                    IDirectPlay8Address *device, const void *data, DWORD size, PVOID player_ctx,
                    PVOID ctx, PDPNHANDLE handle, DWORD flags);
HRESULT dp8_send(dp8_obj *o, DPNID to, const DPN_BUFFER_DESC *bufs, DWORD count, PVOID ctx,
                 PDPNHANDLE handle, DWORD flags);
HRESULT dp8_queue_info(dp8_obj *o, DPNID player, LPDWORD msgs, LPDWORD bytes);
HRESULT dp8_host(dp8_obj *o, const DPN_APPLICATION_DESC *desc, IDirectPlay8Address **devices,
                 DWORD count, PVOID player_ctx, DWORD flags);
HRESULT dp8_get_desc(dp8_obj *o, DPN_APPLICATION_DESC *desc, LPDWORD size);
HRESULT dp8_set_desc(dp8_obj *o, const DPN_APPLICATION_DESC *desc);
HRESULT dp8_create_group(dp8_obj *o, const DPN_GROUP_INFO *info, PVOID group_ctx, PVOID ctx,
                         PDPNHANDLE handle, DWORD flags);
HRESULT dp8_destroy_group(dp8_obj *o, DPNID group, PVOID ctx, PDPNHANDLE handle, DWORD flags);
HRESULT dp8_member(dp8_obj *o, int add, DPNID group, DPNID player, PVOID ctx, PDPNHANDLE handle,
                   DWORD flags);
HRESULT dp8_set_group_info(dp8_obj *o, DPNID group, const DPN_GROUP_INFO *info, PVOID ctx,
                           PDPNHANDLE handle, DWORD flags);
HRESULT dp8_get_group_info(dp8_obj *o, DPNID group, DPN_GROUP_INFO *info, LPDWORD size);
HRESULT dp8_enum_ids(dp8_obj *o, DPNID group, DPNID *ids, LPDWORD count, DWORD flags);
HRESULT dp8_set_info(dp8_obj *o, const DPN_PLAYER_INFO *info, PVOID ctx, PDPNHANDLE handle,
                     DWORD flags);
HRESULT dp8_get_info(dp8_obj *o, DPNID player, DPN_PLAYER_INFO *info, LPDWORD size);
HRESULT dp8_get_address(dp8_obj *o, DPNID player, IDirectPlay8Address **addr);
HRESULT dp8_local_addresses(dp8_obj *o, IDirectPlay8Address **addrs, LPDWORD count);
HRESULT dp8_close(dp8_obj *o, DWORD flags);
HRESULT dp8_register_lobby(dp8_obj *o, DPNHANDLE h, struct IDirectPlay8LobbiedApplication *lobby,
                           DWORD flags);
HRESULT dp8_enum_hosts(dp8_obj *o, const DPN_APPLICATION_DESC *desc, IDirectPlay8Address *host,
                       IDirectPlay8Address *device, PVOID data, DWORD size, DWORD count,
                       DWORD retry, DWORD timeout, PVOID ctx, PDPNHANDLE handle, DWORD flags);
HRESULT dp8_destroy_player(dp8_obj *o, DPNID player, const void *data, DWORD size);
HRESULT dp8_return_buffer(dp8_obj *o, DPNHANDLE buffer);
HRESULT dp8_context(dp8_obj *o, DPNID id, int group, PVOID *ctx);
HRESULT dp8_get_caps(dp8_obj *o, DPN_CAPS *caps);
HRESULT dp8_set_caps(dp8_obj *o, const DPN_CAPS *caps);
HRESULT dp8_sp_caps(dp8_obj *o, const GUID *sp, DPN_SP_CAPS *caps, int set);
HRESULT dp8_connection_info(dp8_obj *o, DPNID player, DPN_CONNECTION_INFO *info);
HRESULT dp8_terminate(dp8_obj *o, PVOID data, DWORD size);
/* Gives the server player of a client, or 0. */
DPNID dp8_server_id(dp8_obj *o);

#endif
