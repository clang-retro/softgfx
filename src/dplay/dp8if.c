/* dp8if.c - the interfaces of DirectPlay 8: IDirectPlay8Peer,
 * IDirectPlay8Client, IDirectPlay8Server and IDirectPlay8ThreadPool,
 * and DirectPlay8Create.
 *
 * The methods are thin functions of their own type for each interface.
 * They call the shared methods of dp8.c. Macros make the methods that
 * two or three interfaces have with the same arguments.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>

#include "dp8_int.h"

/* Gives the object of an interface pointer (the interface is its first
 * member). */
#define OBJ(p) ((dp8_obj *)(void *)(p))
#define M(ret, P, name) static ret STDMETHODCALLTYPE P##_##name

/* The interface IDs of the kinds. */
static const GUID *const kind_iid[] = {&IID_IDirectPlay8Peer, &IID_IDirectPlay8Client,
                                       &IID_IDirectPlay8Server};

/* QueryInterface for each kind. */
static HRESULT obj_qi(dp8_obj *o, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return DPNERR_INVALIDPOINTER;
  if (!dp_guid_equal(iid, &dp_iid_unknown) && !dp_guid_equal(iid, kind_iid[o->kind])) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  o->ref++;
  *out = o;
  return S_OK;
}

/* The methods of the three interfaces. */
#define DP8_COMMON(I, P)                                                                           \
  M(HRESULT, P, QueryInterface)(I FAR * This, REFIID iid, LPVOID FAR * out) {                      \
    return obj_qi(OBJ(This), iid, out);                                                            \
  }                                                                                                \
  M(ULONG, P, AddRef)(I FAR * This) { return ++OBJ(This)->ref; }                                   \
  M(ULONG, P, Release)(I FAR * This) { return dp8_release(OBJ(This)); }                            \
  M(HRESULT, P, Initialize)(I FAR * This, PVOID ctx, PFNDPNMESSAGEHANDLER h, DWORD flags) {        \
    return dp8_initialize(OBJ(This), ctx, h, flags);                                               \
  }                                                                                                \
  M(HRESULT, P, EnumServiceProviders)                                                              \
  (I FAR * This, const GUID FAR *sp, const GUID FAR *app, DPN_SERVICE_PROVIDER_INFO FAR *info,     \
   LPDWORD size, LPDWORD count, DWORD flags) {                                                     \
    return dp8_enum_sps(OBJ(This), sp, app, info, size, count, flags);                             \
  }                                                                                                \
  M(HRESULT, P, CancelAsyncOperation)(I FAR * This, DPNHANDLE h, DWORD flags) {                    \
    return dp8_cancel(OBJ(This), h, flags);                                                        \
  }                                                                                                \
  M(HRESULT, P, GetApplicationDesc)                                                                \
  (I FAR * This, DPN_APPLICATION_DESC FAR * d, LPDWORD size, DWORD flags) {                        \
    (void)flags;                                                                                   \
    return dp8_get_desc(OBJ(This), d, size);                                                       \
  }                                                                                                \
  M(HRESULT, P, Close)(I FAR * This, DWORD flags) { return dp8_close(OBJ(This), flags); }          \
  M(HRESULT, P, ReturnBuffer)(I FAR * This, DPNHANDLE h, DWORD flags) {                            \
    (void)flags;                                                                                   \
    return dp8_return_buffer(OBJ(This), h);                                                        \
  }                                                                                                \
  M(HRESULT, P, GetCaps)(I FAR * This, DPN_CAPS FAR * caps, DWORD flags) {                         \
    (void)flags;                                                                                   \
    return dp8_get_caps(OBJ(This), caps);                                                          \
  }                                                                                                \
  M(HRESULT, P, SetCaps)(I FAR * This, const DPN_CAPS FAR *caps, DWORD flags) {                    \
    (void)flags;                                                                                   \
    return dp8_set_caps(OBJ(This), caps);                                                          \
  }                                                                                                \
  M(HRESULT, P, SetSPCaps)                                                                         \
  (I FAR * This, const GUID FAR *sp, const DPN_SP_CAPS FAR *caps, DWORD flags) {                   \
    (void)flags;                                                                                   \
    return dp8_sp_caps(OBJ(This), sp, (DPN_SP_CAPS *)caps, 1);                                     \
  }                                                                                                \
  M(HRESULT, P, GetSPCaps)(I FAR * This, const GUID FAR *sp, DPN_SP_CAPS FAR *caps, DWORD flags) { \
    (void)flags;                                                                                   \
    return dp8_sp_caps(OBJ(This), sp, caps, 0);                                                    \
  }                                                                                                \
  M(HRESULT, P, RegisterLobby)                                                                     \
  (I FAR * This, DPNHANDLE h, struct IDirectPlay8LobbiedApplication FAR * lobby, DWORD flags) {    \
    return dp8_register_lobby(OBJ(This), h, lobby, flags);                                         \
  }

/* The methods of the peer and the server (the host of the players). */
#define DP8_HOSTS(I, P)                                                                            \
  M(HRESULT, P, SendTo)                                                                            \
  (I FAR * This, DPNID to, const DPN_BUFFER_DESC FAR *bufs, DWORD n, DWORD timeout, PVOID ctx,     \
   PDPNHANDLE h, DWORD flags) {                                                                    \
    (void)timeout;                                                                                 \
    return dp8_send(OBJ(This), to, bufs, n, ctx, h, flags);                                        \
  }                                                                                                \
  M(HRESULT, P, GetSendQueueInfo)                                                                  \
  (I FAR * This, DPNID player, LPDWORD msgs, LPDWORD bytes, DWORD flags) {                         \
    (void)flags;                                                                                   \
    return dp8_queue_info(OBJ(This), player, msgs, bytes);                                         \
  }                                                                                                \
  M(HRESULT, P, Host)                                                                              \
  (I FAR * This, const DPN_APPLICATION_DESC FAR *d, IDirectPlay8Address FAR *FAR *dev, DWORD n,    \
   const DPN_SECURITY_DESC FAR *sec, const DPN_SECURITY_CREDENTIALS FAR *cred, PVOID player_ctx,   \
   DWORD flags) {                                                                                  \
    (void)sec, (void)cred;                                                                         \
    return dp8_host(OBJ(This), d, dev, n, player_ctx, flags);                                      \
  }                                                                                                \
  M(HRESULT, P, SetApplicationDesc)                                                                \
  (I FAR * This, const DPN_APPLICATION_DESC FAR *d, DWORD flags) {                                 \
    (void)flags;                                                                                   \
    return dp8_set_desc(OBJ(This), d);                                                             \
  }                                                                                                \
  M(HRESULT, P, CreateGroup)                                                                       \
  (I FAR * This, const DPN_GROUP_INFO FAR *info, PVOID gctx, PVOID ctx, PDPNHANDLE h,              \
   DWORD flags) {                                                                                  \
    return dp8_create_group(OBJ(This), info, gctx, ctx, h, flags);                                 \
  }                                                                                                \
  M(HRESULT, P, DestroyGroup)(I FAR * This, DPNID g, PVOID ctx, PDPNHANDLE h, DWORD flags) {       \
    return dp8_destroy_group(OBJ(This), g, ctx, h, flags);                                         \
  }                                                                                                \
  M(HRESULT, P, AddPlayerToGroup)                                                                  \
  (I FAR * This, DPNID g, DPNID p, PVOID ctx, PDPNHANDLE h, DWORD flags) {                         \
    return dp8_member(OBJ(This), 1, g, p, ctx, h, flags);                                          \
  }                                                                                                \
  M(HRESULT, P, RemovePlayerFromGroup)                                                             \
  (I FAR * This, DPNID g, DPNID p, PVOID ctx, PDPNHANDLE h, DWORD flags) {                         \
    return dp8_member(OBJ(This), 0, g, p, ctx, h, flags);                                          \
  }                                                                                                \
  M(HRESULT, P, SetGroupInfo)                                                                      \
  (I FAR * This, DPNID g, DPN_GROUP_INFO FAR * info, PVOID ctx, PDPNHANDLE h, DWORD flags) {       \
    return dp8_set_group_info(OBJ(This), g, info, ctx, h, flags);                                  \
  }                                                                                                \
  M(HRESULT, P, GetGroupInfo)                                                                      \
  (I FAR * This, DPNID g, DPN_GROUP_INFO FAR * info, LPDWORD size, DWORD flags) {                  \
    (void)flags;                                                                                   \
    return dp8_get_group_info(OBJ(This), g, info, size);                                           \
  }                                                                                                \
  M(HRESULT, P, EnumPlayersAndGroups)(I FAR * This, DPNID FAR * ids, LPDWORD n, DWORD flags) {     \
    return dp8_enum_ids(OBJ(This), 0, ids, n, flags);                                              \
  }                                                                                                \
  M(HRESULT, P, EnumGroupMembers)                                                                  \
  (I FAR * This, DPNID g, DPNID FAR * ids, LPDWORD n, DWORD flags) {                               \
    return dp8_enum_ids(OBJ(This), g, ids, n, flags | DPNENUM_PLAYERS);                            \
  }                                                                                                \
  M(HRESULT, P, SetInfo)                                                                           \
  (I FAR * This, const DPN_PLAYER_INFO FAR *info, PVOID ctx, PDPNHANDLE h, DWORD flags) {          \
    return dp8_set_info(OBJ(This), info, ctx, h, flags);                                           \
  }                                                                                                \
  M(HRESULT, P, GetPlayerInfo)                                                                     \
  (I FAR * This, DPNID p, DPN_PLAYER_INFO FAR * info, LPDWORD size, DWORD flags) {                 \
    (void)flags;                                                                                   \
    return dp8_get_info(OBJ(This), p, info, size);                                                 \
  }                                                                                                \
  M(HRESULT, P, GetPlayerAddress)                                                                  \
  (I FAR * This, DPNID p, IDirectPlay8Address FAR * FAR * a, DWORD flags) {                        \
    (void)flags;                                                                                   \
    return dp8_get_address(OBJ(This), p, a);                                                       \
  }                                                                                                \
  M(HRESULT, P, GetLocalHostAddresses)                                                             \
  (I FAR * This, IDirectPlay8Address FAR * FAR * a, LPDWORD n, DWORD flags) {                      \
    (void)flags;                                                                                   \
    return dp8_local_addresses(OBJ(This), a, n);                                                   \
  }                                                                                                \
  M(HRESULT, P, DestroyPlayer)                                                                     \
  (I FAR * This, DPNID p, const void FAR *data, DWORD size, DWORD flags) {                         \
    (void)flags;                                                                                   \
    return dp8_destroy_player(OBJ(This), p, data, size);                                           \
  }                                                                                                \
  M(HRESULT, P, GetPlayerContext)(I FAR * This, DPNID p, PVOID FAR * ctx, DWORD flags) {           \
    (void)flags;                                                                                   \
    return dp8_context(OBJ(This), p, 0, ctx);                                                      \
  }                                                                                                \
  M(HRESULT, P, GetGroupContext)(I FAR * This, DPNID g, PVOID FAR * ctx, DWORD flags) {            \
    (void)flags;                                                                                   \
    return dp8_context(OBJ(This), g, 1, ctx);                                                      \
  }                                                                                                \
  M(HRESULT, P, GetConnectionInfo)                                                                 \
  (I FAR * This, DPNID p, DPN_CONNECTION_INFO FAR * info, DWORD flags) {                           \
    (void)flags;                                                                                   \
    return dp8_connection_info(OBJ(This), p, info);                                                \
  }

/* EnumHosts of the peer and the client. */
#define DP8_ENUMHOSTS(I, P)                                                                        \
  M(HRESULT, P, EnumHosts)                                                                         \
  (I FAR * This, DPN_APPLICATION_DESC FAR * d, IDirectPlay8Address FAR * host,                     \
   IDirectPlay8Address FAR * dev, PVOID data, DWORD size, DWORD n, DWORD retry, DWORD timeout,     \
   PVOID ctx, PDPNHANDLE h, DWORD flags) {                                                         \
    return dp8_enum_hosts(OBJ(This), d, host, dev, data, size, n, retry, timeout, ctx, h, flags);  \
  }

/* ---- IDirectPlay8Peer ---- */

DP8_COMMON(IDirectPlay8Peer, pe)
DP8_HOSTS(IDirectPlay8Peer, pe)
DP8_ENUMHOSTS(IDirectPlay8Peer, pe)

M(HRESULT, pe, Connect)
(IDirectPlay8Peer FAR *This, const DPN_APPLICATION_DESC FAR *d, IDirectPlay8Address FAR *host,
 IDirectPlay8Address FAR *dev, const DPN_SECURITY_DESC FAR *sec,
 const DPN_SECURITY_CREDENTIALS FAR *cred, const void FAR *data, DWORD size, PVOID player_ctx,
 PVOID ctx, PDPNHANDLE h, DWORD flags) {
  (void)sec, (void)cred;
  return dp8_connect(OBJ(This), d, host, dev, data, size, player_ctx, ctx, h, flags);
}

M(HRESULT, pe, TerminateSession)(IDirectPlay8Peer FAR *This, PVOID data, DWORD size, DWORD flags) {
  (void)flags;
  return dp8_terminate(OBJ(This), data, size);
}

static const IDirectPlay8PeerVtbl peer_vtbl = {
    pe_QueryInterface,
    pe_AddRef,
    pe_Release,
    pe_Initialize,
    pe_EnumServiceProviders,
    pe_CancelAsyncOperation,
    pe_Connect,
    pe_SendTo,
    pe_GetSendQueueInfo,
    pe_Host,
    pe_GetApplicationDesc,
    pe_SetApplicationDesc,
    pe_CreateGroup,
    pe_DestroyGroup,
    pe_AddPlayerToGroup,
    pe_RemovePlayerFromGroup,
    pe_SetGroupInfo,
    pe_GetGroupInfo,
    pe_EnumPlayersAndGroups,
    pe_EnumGroupMembers,
    pe_SetInfo,
    pe_GetPlayerInfo,
    pe_GetPlayerAddress,
    pe_GetLocalHostAddresses,
    pe_Close,
    pe_EnumHosts,
    pe_DestroyPlayer,
    pe_ReturnBuffer,
    pe_GetPlayerContext,
    pe_GetGroupContext,
    pe_GetCaps,
    pe_SetCaps,
    pe_SetSPCaps,
    pe_GetSPCaps,
    pe_GetConnectionInfo,
    pe_RegisterLobby,
    pe_TerminateSession,
};

/* ---- IDirectPlay8Server ---- */

DP8_COMMON(IDirectPlay8Server, se)
DP8_HOSTS(IDirectPlay8Server, se)

static const IDirectPlay8ServerVtbl server_vtbl = {
    se_QueryInterface,
    se_AddRef,
    se_Release,
    se_Initialize,
    se_EnumServiceProviders,
    se_CancelAsyncOperation,
    se_GetSendQueueInfo,
    se_GetApplicationDesc,
    se_SetInfo,
    se_GetPlayerInfo,
    se_GetPlayerAddress,
    se_GetLocalHostAddresses,
    se_SetApplicationDesc,
    se_Host,
    se_SendTo,
    se_CreateGroup,
    se_DestroyGroup,
    se_AddPlayerToGroup,
    se_RemovePlayerFromGroup,
    se_SetGroupInfo,
    se_GetGroupInfo,
    se_EnumPlayersAndGroups,
    se_EnumGroupMembers,
    se_Close,
    se_DestroyPlayer,
    se_ReturnBuffer,
    se_GetPlayerContext,
    se_GetGroupContext,
    se_GetCaps,
    se_SetCaps,
    se_SetSPCaps,
    se_GetSPCaps,
    se_GetConnectionInfo,
    se_RegisterLobby,
};

/* ---- IDirectPlay8Client: the server is the only other player ---- */

DP8_COMMON(IDirectPlay8Client, cl)
DP8_ENUMHOSTS(IDirectPlay8Client, cl)

M(HRESULT, cl, Connect)
(IDirectPlay8Client FAR *This, const DPN_APPLICATION_DESC FAR *d, IDirectPlay8Address FAR *host,
 IDirectPlay8Address FAR *dev, const DPN_SECURITY_DESC FAR *sec,
 const DPN_SECURITY_CREDENTIALS FAR *cred, const void FAR *data, DWORD size, PVOID ctx,
 PDPNHANDLE h, DWORD flags) {
  (void)sec, (void)cred;
  return dp8_connect(OBJ(This), d, host, dev, data, size, NULL, ctx, h, flags);
}

M(HRESULT, cl, Send)
(IDirectPlay8Client FAR *This, const DPN_BUFFER_DESC FAR *bufs, DWORD n, DWORD timeout, PVOID ctx,
 PDPNHANDLE h, DWORD flags) {
  dp8_obj *o = OBJ(This);
  DPNID server = dp8_server_id(o);
  (void)timeout;
  if (o->state == DP8_JOINED && !server)
    return DPNERR_NOCONNECTION;
  return dp8_send(o, server, bufs, n, ctx, h, flags | DPNSEND_NOLOOPBACK);
}

M(HRESULT, cl, GetSendQueueInfo)
(IDirectPlay8Client FAR *This, LPDWORD msgs, LPDWORD bytes, DWORD flags) {
  (void)flags;
  return dp8_queue_info(OBJ(This), dp8_server_id(OBJ(This)), msgs, bytes);
}

M(HRESULT, cl, SetClientInfo)
(IDirectPlay8Client FAR *This, const DPN_PLAYER_INFO FAR *info, PVOID ctx, PDPNHANDLE h,
 DWORD flags) {
  return dp8_set_info(OBJ(This), info, ctx, h, flags);
}

M(HRESULT, cl, GetServerInfo)
(IDirectPlay8Client FAR *This, DPN_PLAYER_INFO FAR *info, LPDWORD size, DWORD flags) {
  (void)flags;
  return dp8_get_info(OBJ(This), dp8_server_id(OBJ(This)), info, size);
}

M(HRESULT, cl, GetServerAddress)
(IDirectPlay8Client FAR *This, IDirectPlay8Address FAR *FAR *a, DWORD flags) {
  (void)flags;
  return dp8_get_address(OBJ(This), dp8_server_id(OBJ(This)), a);
}

M(HRESULT, cl, GetConnectionInfo)
(IDirectPlay8Client FAR *This, DPN_CONNECTION_INFO FAR *info, DWORD flags) {
  (void)flags;
  return dp8_connection_info(OBJ(This), dp8_server_id(OBJ(This)), info);
}

static const IDirectPlay8ClientVtbl client_vtbl = {
    cl_QueryInterface,
    cl_AddRef,
    cl_Release,
    cl_Initialize,
    cl_EnumServiceProviders,
    cl_EnumHosts,
    cl_CancelAsyncOperation,
    cl_Connect,
    cl_Send,
    cl_GetSendQueueInfo,
    cl_GetApplicationDesc,
    cl_SetClientInfo,
    cl_GetServerInfo,
    cl_GetServerAddress,
    cl_Close,
    cl_ReturnBuffer,
    cl_GetCaps,
    cl_SetCaps,
    cl_SetSPCaps,
    cl_GetSPCaps,
    cl_GetConnectionInfo,
    cl_RegisterLobby,
};

/* ---- IDirectPlay8ThreadPool ---- */

/* The thread pool. DoWork gives the messages of all the objects. */
typedef struct tp_obj {
  IDirectPlay8ThreadPool iface;
  ULONG ref;
  int initialized;
  DWORD threads;
} tp_obj;

#define TP(p) ((tp_obj *)(void *)(p))

M(HRESULT, tp, QueryInterface)(IDirectPlay8ThreadPool FAR *This, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return DPNERR_INVALIDPOINTER;
  if (!dp_guid_equal(iid, &dp_iid_unknown) && !dp_guid_equal(iid, &IID_IDirectPlay8ThreadPool)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  TP(This)->ref++;
  *out = This;
  return S_OK;
}
M(ULONG, tp, AddRef)(IDirectPlay8ThreadPool FAR *This) { return ++TP(This)->ref; }
M(ULONG, tp, Release)(IDirectPlay8ThreadPool FAR *This) {
  ULONG n = --TP(This)->ref;
  if (!n)
    free(TP(This));
  return n;
}
M(HRESULT, tp, Initialize)
(IDirectPlay8ThreadPool FAR *This, PVOID ctx, PFNDPNMESSAGEHANDLER h, DWORD flags) {
  (void)ctx, (void)h, (void)flags;
  if (TP(This)->initialized)
    return DPNERR_ALREADYINITIALIZED;
  TP(This)->initialized = 1;
  return DPN_OK;
}
M(HRESULT, tp, Close)(IDirectPlay8ThreadPool FAR *This, DWORD flags) {
  (void)flags;
  if (!TP(This)->initialized)
    return DPNERR_UNINITIALIZED;
  TP(This)->initialized = 0;
  return DPN_OK;
}
M(HRESULT, tp, GetThreadCount)
(IDirectPlay8ThreadPool FAR *This, DWORD cpu, LPDWORD count, DWORD flags) {
  (void)cpu, (void)flags;
  if (!count)
    return DPNERR_INVALIDPOINTER;
  *count = TP(This)->threads;
  return DPN_OK;
}
M(HRESULT, tp, SetThreadCount)
(IDirectPlay8ThreadPool FAR *This, DWORD cpu, DWORD count, DWORD flags) {
  (void)cpu, (void)flags;
  /* The engine has its own network thread on Win32 and none on other
   * systems: the count is only recorded. */
  TP(This)->threads = count;
  return DPN_OK;
}
M(HRESULT, tp, DoWork)(IDirectPlay8ThreadPool FAR *This, DWORD slice, DWORD flags) {
  unsigned long start = dp_ticks();
  (void)flags;
  if (!TP(This)->initialized)
    return DPNERR_UNINITIALIZED;
  do {
    dp_enter(); /* receives, then gives the messages to the handlers */
    dp_leave(DPN_OK);
    if (slice && slice != INFINITE)
      dp_sleep();
  } while (slice && slice != INFINITE && dp_ticks() - start < slice);
  return DPN_OK;
}

static const IDirectPlay8ThreadPoolVtbl tp_vtbl = {
    tp_QueryInterface, tp_AddRef,         tp_Release,        tp_Initialize,
    tp_Close,          tp_GetThreadCount, tp_SetThreadCount, tp_DoWork,
};

/* ---- DirectPlay8Create ---- */

HRESULT WINAPI DirectPlay8Create(const GUID FAR *iid, LPVOID FAR *out, LPUNKNOWN outer) {
  dp8_obj *o;
  int kind;
  if (!iid || !out)
    return DPNERR_INVALIDPOINTER;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  if (dp_guid_equal(iid, &IID_IDirectPlay8Address) ||
      dp_guid_equal(iid, &IID_IDirectPlay8AddressIP))
    return DirectPlay8AddressCreate(iid, out, NULL);
  if (dp_guid_equal(iid, &IID_IDirectPlay8ThreadPool)) {
    tp_obj *t = (tp_obj *)calloc(1, sizeof(*t));
    if (!t)
      return DPNERR_OUTOFMEMORY;
    t->iface.lpVtbl = (void *)&tp_vtbl;
    t->ref = 1;
#if defined(_WIN32)
    t->threads = 1;
#endif
    *out = &t->iface;
    return DPN_OK;
  }
  for (kind = DP8_PEER; kind <= DP8_SERVER; kind++)
    if (dp_guid_equal(iid, kind_iid[kind]))
      break;
  if (kind > DP8_SERVER)
    return DPNERR_NOINTERFACE;
  o = dp8_new(kind);
  if (!o)
    return DPNERR_OUTOFMEMORY;
  if (kind == DP8_PEER)
    o->iface.peer.lpVtbl = (void *)&peer_vtbl;
  else if (kind == DP8_CLIENT)
    o->iface.client.lpVtbl = (void *)&client_vtbl;
  else
    o->iface.server.lpVtbl = (void *)&server_vtbl;
  *out = o;
  return DPN_OK;
}

dp8_obj *dp8_from_iface(IUnknown FAR *p) {
  const void *v = p ? (const void *)p->lpVtbl : NULL;
  if (v && (v == (const void *)&peer_vtbl || v == (const void *)&client_vtbl ||
            v == (const void *)&server_vtbl))
    return OBJ(p);
  return NULL;
}
