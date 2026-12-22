/* dplay_int.h - the internal types of DirectPlay in softgfx.
 *
 * The layers, from the top:
 *
 *   dplay.c    the object, the interfaces and the lock.
 *   session.c  EnumSessions, Open, Close and the protocol of the
 *              session (join, operations, events, data routing).
 *   players.c  the players, the groups and their methods.
 *   msg.c      the receive queue, Send, Receive and the system messages.
 *   link.c     the peers: reliable, ordered delivery with fragments,
 *              acknowledgements, retransmission and keepalive.
 *   sp_loop.c  the loopback service provider (one process, in memory).
 *   sp_udp.c   the TCP/IP service provider (UDP datagrams on sockets).
 *
 * The session is a star. The host is the name server: it assigns the
 * IDs, it holds the true state and it sends each change (an "event") to
 * all clients. A client sends each change that it wants (an
 * "operation") to the host and waits for the event. Data messages from
 * a client go through the host.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DPLAY_INT_H
#define SGFX_DPLAY_INT_H

#include <stddef.h>

#include "../../include/dplobby.h"
#include "../sgfx_int.h"

/* Gives the object that holds the interface member m at the pointer p. */
#define DP_CONTAINER(p, type, m) ((type *)(void *)((char *)(p) - offsetof(type, m)))

/* The largest message for Send. A 16-bit system has a smaller limit. */
#if defined(SGFX_WINDOWS) && !defined(_WIN32)
#define DP_MAX_MSG 16384UL
#else
#define DP_MAX_MSG 65536UL
#endif
/* The largest payload of one datagram. */
#define DP_MTU 1200
/* The bytes of the datagram header and of the reliable header. */
#define DP_HDR 12
#define DP_RHDR 5
/* The packets that a peer can send before an acknowledgement. */
#define DP_WINDOW 32
/* Time limits in milliseconds. */
#define DP_RTO_MIN 150UL
#define DP_RTO_MAX 2000UL
#define DP_KEEPALIVE_MS 1000UL
#define DP_PEER_TIMEOUT_MS 10000UL
#define DP_JOIN_TIMEOUT_MS 8000UL
#define DP_OP_TIMEOUT_MS 8000UL
#define DP_ENUM_TIMEOUT_MS 1500UL
#define DP_ENUM_RESEND_MS 300UL
/* The default port of a TCP/IP session host. */
#define DP_DEFAULT_PORT 47624

/* The datagram types. */
#define DP_T_ENUM_REQ 1
#define DP_T_ENUM_REPLY 2
#define DP_T_REL 3   /* reliable: seq, more flag, payload */
#define DP_T_ACK 4   /* the next expected seq; also a keepalive */
#define DP_T_UNREL 5 /* payload, no acknowledgement */
#define DP_T_BYE 6   /* the peer closes */
#define DP_T_LIST_REQ 7   /* a request for the players of a session */
#define DP_T_LIST_REPLY 8 /* a part of the list of the players */

/* The messages of the session protocol (the first byte of a payload). */
#define DP_M_JOIN_REQ 1
#define DP_M_JOIN_ACK 2
#define DP_M_JOIN_NAK 3
#define DP_M_OP 4
#define DP_M_EVENT 5
#define DP_M_DATA 6
#define DP_M_CHAT 7
#define DP_M_VOICE 8 /* DirectPlay Voice (dp_object.voice) */

/* The kinds of a message that dp_route sends. */
#define DP_KIND_DATA 0
#define DP_KIND_CHAT 1
#define DP_KIND_VOICE 2

/* The operations (changes of the session state). */
#define DP_OP_NONE 0
#define DP_OP_CREATE 1
#define DP_OP_DESTROY 2
#define DP_OP_ADDMEMBER 3
#define DP_OP_DELMEMBER 4
#define DP_OP_SETDATA 5
#define DP_OP_SETNAME 6
#define DP_OP_SETDESC 7
#define DP_OP_SETOWNER 8
#define DP_OP_START 9

/* The peer ID of the host. */
#define DP_HOST_PEER 1

/* The value of dp_peer.dead when the peer sent DP_T_BYE. */
#define DP_DEAD_BYE 2

/* The flags of a DP_OP_DESTROY: the reason, which the system message
 * gives in dp_sys.value (the values of DPNDESTROYPLAYERREASON_). */
#define DP_REASON_NORMAL 1
#define DP_REASON_LOST 2
#define DP_REASON_HOST 4
#define DP_REASON_MASK 0xFF
/* An operation flag: the rules of DirectPlay 8. Each peer can change
 * a group, and the host can destroy each player. */
#define DP_OPF_DP8 0x80000000UL
/* The flags of a DirectPlay 8 group (DPNGROUP_) in dp_ent.flags. */
#define DP_GROUP_DP8_SHIFT 16
#define DP_GROUP_DP8 0x00FF0000UL

typedef struct dp_object dp_object;

/* An address of a service provider: an IPv4 address and a port, or the
 * number of a loopback endpoint. */
typedef struct dp_addr {
  unsigned char b[8];
} dp_addr;

typedef struct dp_sp dp_sp;

/* The functions of a service provider. All are without wait. */
typedef struct dp_sp_ops {
  const GUID *guid;
  const char *name;
  /* Opens the endpoint. A host endpoint receives the enumeration
   * requests at the address of the session. */
  HRESULT (*open)(dp_sp *sp, int host);
  /* Closes the endpoint. */
  void (*close)(dp_sp *sp);
  /* Sends one datagram. Gives 0 on success. */
  int (*send)(dp_sp *sp, const dp_addr *to, const void *buf, int len);
  /* Receives one datagram. Gives its length, or -1 when none is
   * waiting. */
  int (*recv)(dp_sp *sp, dp_addr *from, void *buf, int cap);
  /* Gives the addresses for the enumeration requests (at most max). */
  int (*enum_targets)(dp_sp *sp, dp_addr *out, int max);
} dp_sp_ops;

/* An endpoint of a service provider. */
struct dp_sp {
  const dp_sp_ops *ops;
  int open, host;
  long handle;    /* the socket or the loopback endpoint */
  char inet[128]; /* DPAID_INet: the host for the enumeration */
  WORD port;      /* DPAID_INetPort, or 0 for the default */
};

/* The service providers of this system. */
extern const dp_sp_ops dp_sp_loop;
#if !defined(__MSDOS__) || defined(SGFX_WINDOWS)
#define DP_HAVE_UDP 1
extern const dp_sp_ops dp_sp_udp;
#endif
#if defined(__MSDOS__) && !defined(SGFX_WINDOWS)
/* DOS: the TCP/IP provider on the stack of ipnet.c and a packet
 * driver. */
#define DP_HAVE_IPNET 1
#endif
extern const dp_sp_ops dp_sp_ipnet;
/* For the tests: when set, dp_sp_find gives this provider for its GUID
 * before the providers of the system. */
extern const dp_sp_ops *dp_sp_test;
/* Gives the service provider of a GUID, or NULL. */
const dp_sp_ops *dp_sp_find(const GUID *guid);
/* Gives service provider i (from 0), or NULL after the last. */
const dp_sp_ops *dp_sp_at(int i);
/* For the tests: the loopback provider drops this percentage of the
 * datagrams. */
extern int dp_loop_loss;

/* Gives a time in milliseconds. */
unsigned long dp_ticks(void);
/* Waits about one millisecond. */
void dp_sleep(void);
/* Gives a random 32-bit value. */
DWORD dp_random(void);

/* A writer: a buffer that grows. err is set when memory is short. */
typedef struct dp_wr {
  unsigned char *p;
  DWORD len, cap;
  int err;
} dp_wr;

/* A reader. err is set when the data is too short. */
typedef struct dp_rd {
  const unsigned char *p;
  DWORD len, pos;
  int err;
} dp_rd;

void dp_put8(dp_wr *w, unsigned v);
void dp_put16(dp_wr *w, unsigned v);
void dp_put32(dp_wr *w, DWORD v);
void dp_putguid(dp_wr *w, const GUID *g);
/* Writes a string (NULL is permitted). */
void dp_putstr(dp_wr *w, const char *s);
/* Writes a block of bytes with its size. */
void dp_putblob(dp_wr *w, const void *p, DWORD n);
void dp_putbytes(dp_wr *w, const void *p, DWORD n);
unsigned dp_get8(dp_rd *r);
unsigned dp_get16(dp_rd *r);
DWORD dp_get32(dp_rd *r);
void dp_getguid(dp_rd *r, GUID *g);
/* Reads a string. Gives a pointer into the data (or NULL). */
const char *dp_getstr(dp_rd *r);
/* Reads a block of bytes. Gives a pointer into the data. */
const unsigned char *dp_getblob(dp_rd *r, DWORD *n);
void dp_wr_free(dp_wr *w);

/* A packet in the send queue of a peer. */
typedef struct dp_pkt {
  struct dp_pkt *next;
  DWORD seq;
  unsigned long sent; /* 0: not sent */
  unsigned long first;
  int len;
  unsigned char buf[DP_HDR + DP_RHDR + DP_MTU];
} dp_pkt;

/* A peer: the host for a client, or a client for the host. */
typedef struct dp_peer {
  struct dp_peer *next;
  dp_addr addr;
  DWORD conn; /* the connection ID that the client chose */
  DWORD id;   /* the peer ID in the session */
  int joined, dead; /* dead: 1, or DP_DEAD_BYE when the peer closed */
  int asked; /* DirectPlay 8: the join request waits for an answer */
  DWORD next_seq; /* the seq of the next new packet */
  dp_pkt *queue;  /* sent and not acknowledged, then not sent */
  int inflight;
  unsigned long rto;
  DWORD expect; /* the next seq to receive */
  dp_pkt *ooo[DP_WINDOW];
  dp_wr asm_msg; /* the fragments of the current message */
  unsigned long last_recv, last_send;
  int ack_due;
} dp_peer;

/* A player or a group. */
typedef struct dp_ent {
  struct dp_ent *next;
  DPID id;
  int group;
  DWORD flags; /* DPPLAYER_ or DPGROUP_ flags, without LOCAL */
  DWORD peer;  /* the peer that owns it */
  char *sname, *lname;
  unsigned char *data; /* the remote data */
  DWORD size;
  unsigned char *ldata; /* the local data */
  DWORD lsize;
  HANDLE event;
  DPID parent; /* a group: its parent group, or 0 */
  DPID owner;  /* a group: its owner player, or 0 */
} dp_ent;

/* A link: a player in a group, or a group in a group (a shortcut). */
typedef struct dp_lnk {
  struct dp_lnk *next;
  DPID group, member;
  int is_group;
} dp_lnk;

/* The session description, with its strings. */
typedef struct dp_desc {
  DWORD flags;
  GUID instance, application;
  DWORD max_players;
  DWORD user[4];
  char *name, *password;
  unsigned char *appdata; /* DirectPlay 8: the application data */
  DWORD appsize;
} dp_desc;

/* An operation or an event. The strings and the data point into a
 * packet or into the memory of the caller. */
typedef struct dp_op {
  int code;
  DPID id, id2;
  int group;
  DWORD flags;
  DPID parent;
  const char *sname, *lname;
  const unsigned char *data;
  DWORD size;
  dp_desc desc;
} dp_op;

/* A message in the receive queue. A system message holds a dp_sys. */
typedef struct dp_msg {
  struct dp_msg *next;
  DPID from, to;
  int sys; /* 0: data, 1: a system message (dp_sys), 2: voice */
  DWORD size;
  unsigned char *data;
} dp_msg;

/* The internal form of a system message. Receive converts it to the
 * DPMSG_ structure of its type. */
typedef struct dp_sys {
  DWORD type;
  DWORD ptype; /* DPPLAYERTYPE_ */
  DPID id, id2, id3;
  DWORD flags, cur, value;
  DPID parent;
  char *sname, *lname, *text;
  unsigned char *data, *data2;
  DWORD size, size2;
  dp_desc desc;
  HRESULT hr;
  LPVOID context;
} dp_sys;

/* A session that EnumSessions found. */
typedef struct dp_found {
  struct dp_found *next;
  dp_addr addr;
  dp_desc desc;
  DWORD current;
  int has_password;
  unsigned long seen;
  unsigned long rtt;    /* the time from the last request to the reply */
  unsigned char *reply; /* DirectPlay 8: the data of the host */
  DWORD nreply;
} dp_found;

/* An entry of the list of a remote session (DPENUMPLAYERS_SESSION). */
#define DP_R_PLAYER 0
#define DP_R_GROUP 1
#define DP_R_LINK 2 /* a member of a group: id is the group, id2 the member */
typedef struct dp_ritem {
  int kind;
  DPID id, id2;
  DWORD flags; /* DPPLAYER_ or DPGROUP_ flags; for a link, 1 when id2 is a group */
  DPID parent;
  char *sname, *lname;
} dp_ritem;

/* The states of an object. */
#define DP_CLOSED 0
#define DP_HOST 1
#define DP_CLIENT 2
#define DP_LOST 3

/* An interface of a DirectPlay object. The table is the first member,
 * as COM requires. */
typedef struct dp_if {
  IDirectPlay4 iface;
  dp_object *dp;
  int wide; /* 1: the Unicode interfaces */
} dp_if;

/* The interface of DirectPlay 1. */
typedef struct dp_if1 {
  IDirectPlay iface;
  dp_object *dp;
} dp_if1;

/* A DirectPlay object. */
struct dp_object {
  dp_if1 i1;
  dp_if ia; /* the ANSI interfaces */
  dp_if iw; /* the Unicode interfaces */
  ULONG ref;
  dp_object *next; /* the list of all the objects */
  dp_sp sp;
  int initialized;
  int state;
  int voice; /* 1: DirectPlay Voice receives DP_KIND_VOICE (dp_msg.sys 2) */
  DWORD my_peer;
  DWORD next_peer;
  DPID next_id;
  dp_desc desc;
  dp_ent *ents;
  dp_lnk *lnks;
  dp_peer *peers; /* the host peer of a client, or the clients of the host */
  DWORD conn;     /* the connection ID of a client */

  /* Join and operations of a client. */
  int join_state; /* 0 waiting, 1 joined, -1 refused */
  HRESULT join_hr;
  DWORD op_seq, op_wait;
  int op_done;
  HRESULT op_hr;
  DPID op_id;

  /* EnumSessions. */
  dp_found *found;
  int enum_async;
  unsigned long enum_last;
  GUID enum_app;
  char *enum_password;
  DWORD enum_flags;

  /* The list of a remote session (DPENUMPLAYERS_SESSION). */
  GUID list_instance;
  dp_ritem *list;
  DWORD list_n, list_total;
  int list_done;

  dp_msg *queue, *queue_tail;
  DWORD msg_id;

  /* DirectPlay 8. The host gives each join request and each
   * enumeration request to these functions when they are set, and
   * answers later with dp_join_answer and dp_enum_answer. owner is
   * the DirectPlay 8 object. */
  void (*on_join)(dp_object *dp, dp_peer *p, const unsigned char *data, DWORD size);
  void (*on_enum)(dp_object *dp, const dp_addr *from, const unsigned char *data, DWORD size);
  void *owner;
  dp_wr join_data;  /* a client: the data of its join request */
  dp_wr join_reply; /* a client: the reply data of the host */
  dp_wr enum_data;  /* the data of the enumeration requests */

  /* IDirectPlay: the instance GUIDs of the sessions of EnumSessions.
   * The dwSession of a session is its index + 1. */
  GUID *v1_sessions;
  DWORD v1_n;
};

/* The list of all the objects. */
extern dp_object *dp_objects;

/* Locks the state (Win32) and receives the waiting datagrams of all the
 * objects. Each method calls it. */
void dp_enter(void);
/* Unlocks the state and gives hr. */
HRESULT dp_leave(HRESULT hr);
/* Receives and sends for all the objects (and the timers). Then calls
 * dp_after_pump when it is set (DirectPlay 8 gives its messages). */
void dp_pump_all(void);
extern void (*dp_after_pump)(void);
/* Makes a session object with one reference (no interface is given
 * out). ops can be NULL. */
dp_object *dp_object_new(const dp_sp_ops *ops);
/* Destroys an object. */
void dp_object_free(dp_object *dp);

/* Strings. */
char *dp_strdup(const char *s);
/* Gives a copy of a string of the caller: ANSI, or Unicode when wide. */
char *dp_strin(const void *s, int wide);
/* Gives the bytes of a string in the form of the caller (with the 0). */
DWORD dp_strsize(const char *s, int wide);
/* Writes a string in the form of the caller at p. Gives the next byte. */
unsigned char *dp_strout(unsigned char *p, const char *s, int wide);
int dp_guid_equal(const GUID *a, const GUID *b);
/* The EnumAddress of the lobby. */
HRESULT dpl_enum_address(LPDPENUMADDRESSCALLBACK cb, LPCVOID addr, DWORD size, LPVOID ctx);
extern const GUID dp_guid_null;
/* IID_IUnknown. */
extern const GUID dp_iid_unknown;
void dp_desc_free(dp_desc *d);
/* Copies a session description of the caller. */
void dp_desc_in(dp_desc *d, const DPSESSIONDESC2 *sd, int wide);
/* Gives the bytes for dp_desc_out. */
DWORD dp_desc_size(const dp_desc *d, int password, int wide);
/* Writes a DPSESSIONDESC2 and its strings at out. */
void dp_desc_out(const dp_desc *d, DWORD current, int password, int wide, DPSESSIONDESC2 *out);
void dp_desc_put(dp_wr *w, const dp_desc *d);
void dp_desc_get(dp_rd *r, dp_desc *d);
/* Copies a dp_desc into memory of its own. */
void dp_desc_copy(dp_desc *to, const dp_desc *from);

/* The link layer (link.c). */
dp_peer *dp_peer_new(dp_object *dp, const dp_addr *addr, DWORD conn);
void dp_peer_free(dp_peer *p);
/* Sends a message to a peer: reliable, or unreliable when it fits in
 * one datagram and rel is 0. Gives 0 on success. */
int dp_peer_send(dp_object *dp, dp_peer *p, const void *msg, DWORD len, int rel);
/* Sends a datagram of type t with an optional body. */
void dp_send_raw(dp_object *dp, const dp_addr *to, int t, DWORD conn, const void *body, int len);
/* Handles a received REL, ACK or UNREL datagram of a peer. Calls
 * dp_session_msg for each complete message. */
void dp_peer_input(dp_object *dp, dp_peer *p, int t, const unsigned char *body, int len);
/* Retransmits, acknowledges and sends the keepalives. Marks a peer
 * dead when it does not answer. */
void dp_peer_timers(dp_object *dp, dp_peer *p, unsigned long now);
/* Gives 1 when all the packets of the peer are acknowledged. */
int dp_peer_idle(const dp_peer *p);

/* The session (session.c). */
/* Receives and handles the datagrams of one object. */
void dp_pump(dp_object *dp);
/* Handles one complete message of a peer. */
void dp_session_msg(dp_object *dp, dp_peer *p, const unsigned char *msg, DWORD len);
/* Closes the session. */
void dp_close(dp_object *dp);
/* The functions of session.c for EnumSessions, Open, GetSessionDesc
 * and SetSessionDesc. */
HRESULT dps_enum_sessions(dp_object *dp, int wide, LPDPSESSIONDESC2 sd, DWORD timeout,
                          LPDPENUMSESSIONSCALLBACK2 cb, LPVOID ctx, DWORD flags);
HRESULT dps_open(dp_object *dp, int wide, LPCDPSESSIONDESC2 sd, DWORD flags);
HRESULT dps_get_desc(dp_object *dp, int wide, LPVOID data, LPDWORD size);
HRESULT dps_set_desc(dp_object *dp, int wide, LPDPSESSIONDESC2 sd, DWORD flags);
HRESULT dps_start(dp_object *dp, DWORD flags, DPID group);

/* Does an operation: on the host directly, on a client through the
 * host. Fills op->id for DP_OP_CREATE. */
HRESULT dp_do_op(dp_object *dp, dp_op *op);
/* Sends a message of a kind (DP_KIND_) from a local player. A voice
 * message from a player to itself goes into its own queue. */
HRESULT dp_route(dp_object *dp, int kind, DPID from, DPID to, DWORD flags, const void *data,
                 DWORD size);
/* Opens the endpoint of the service provider when it is not open. */
HRESULT dp_sp_open(dp_object *dp, int host);
void dp_sp_close(dp_object *dp);
/* Releases the found sessions. */
void dp_found_free(dp_object *dp);
/* Sends the enumeration requests. */
void dp_enum_send(dp_object *dp);
/* DirectPlay 8: accepts (hr is DP_OK) or refuses the join request of
 * the peer with the connection ID conn. Gives the peer ID, or 0 when
 * the peer is not there. */
DWORD dp_join_answer(dp_object *dp, DWORD conn, HRESULT hr, const void *reply, DWORD n);
/* DirectPlay 8: answers an enumeration request with optional data. */
void dp_enum_answer(dp_object *dp, const dp_addr *to, const void *reply, DWORD n);
/* Gets the players, the groups and the links of a session that
 * EnumSessions found (DPENUMPLAYERS_SESSION) into dp->list. */
HRESULT dp_list_fetch(dp_object *dp, const GUID *instance);
/* Releases dp->list. */
void dp_list_free(dp_object *dp);

/* The players and the groups (players.c). */
dp_ent *dp_ent_find(dp_object *dp, DPID id);
dp_ent *dp_player(dp_object *dp, DPID id);
dp_ent *dp_group(dp_object *dp, DPID id);
int dp_is_local(dp_object *dp, const dp_ent *e);
int dp_in_group(dp_object *dp, DPID group, DPID member, int is_group);
DWORD dp_player_count(dp_object *dp);
/* Checks an operation on the host. Gives DP_OK or an error. */
HRESULT dp_op_check(dp_object *dp, dp_op *op, DWORD origin);
/* Applies an operation or an event. Makes the system messages when
 * origin is not this object. */
void dp_op_apply(dp_object *dp, const dp_op *op, DWORD origin);
void dp_op_put(dp_wr *w, const dp_op *op);
void dp_op_get(dp_rd *r, dp_op *op);
/* Writes all the players, groups and links (for a client that joins). */
void dp_state_put(dp_wr *w, dp_object *dp);
/* Reads the state of dp_state_put. */
void dp_state_get(dp_rd *r, dp_object *dp);
/* Removes all the players, groups and links. */
void dp_state_free(dp_object *dp);
/* Calls an enumeration callback with a DPNAME made from sname and
 * lname. Gives the value of the callback. */
BOOL dp_enum_call(LPDPENUMPLAYERSCALLBACK2 cb, DPID id, DWORD type, const char *sname,
                  const char *lname, DWORD flags, int wide, LPVOID ctx);
/* Destroys the players of a peer that left (on the host). bye is 1
 * when the peer closed, and 0 when it stopped answering. */
void dp_peer_left(dp_object *dp, DWORD peer, int bye);

/* The receive queue and the system messages (msg.c). */
/* Puts a message of a kind (DP_KIND_) into the queue for each local
 * recipient. */
void dp_deliver(dp_object *dp, int kind, DPID from, DPID to, const void *data, DWORD size);
/* Gives 1 when the player (a recipient of a message to "to" from
 * "from") receives it. */
int dp_receives(dp_object *dp, const dp_ent *player, DPID from, DPID to);
/* Makes a system message for each local player (or one with to = 0). */
void dp_sys_post(dp_object *dp, const dp_sys *s);
/* Makes a system message for one local player. */
void dp_sys_post_to(dp_object *dp, const dp_sys *s, DPID player);
void dp_queue_free(dp_object *dp);
/* Signals the event of a player (not on Win16). */
void dp_signal(HANDLE event);
/* Removes the messages to a player. */
void dp_queue_drop(dp_object *dp, DPID player);

/* The method tables. */
extern const IDirectPlayVtbl dp_vtbl1;
extern const IDirectPlay4Vtbl dp_vtbl;

/* The methods in players.c and msg.c. */
HRESULT dpm_create_player(dp_object *dp, int wide, LPDPID id, LPDPNAME name, HANDLE event,
                          LPVOID data, DWORD size, DWORD flags);
HRESULT dpm_create_group(dp_object *dp, int wide, DPID parent, LPDPID id, LPDPNAME name,
                         LPVOID data, DWORD size, DWORD flags);
HRESULT dpm_destroy(dp_object *dp, DPID id, int group);
HRESULT dpm_member(dp_object *dp, int add, DPID group, DPID member, int is_group);
HRESULT dpm_enum(dp_object *dp, int wide, int what, DPID group, LPGUID instance,
                 LPDPENUMPLAYERSCALLBACK2 cb, LPVOID ctx, DWORD flags);
HRESULT dpm_get_data(dp_object *dp, DPID id, int group, LPVOID data, LPDWORD size, DWORD flags);
HRESULT dpm_set_data(dp_object *dp, DPID id, int group, LPVOID data, DWORD size, DWORD flags);
HRESULT dpm_get_name(dp_object *dp, int wide, DPID id, int group, LPVOID data, LPDWORD size);
HRESULT dpm_set_name(dp_object *dp, int wide, DPID id, int group, LPDPNAME name, DWORD flags);
HRESULT dpm_caps(dp_object *dp, DPID player, LPDPCAPS caps, DWORD flags);
HRESULT dpm_send(dp_object *dp, DPID from, DPID to, DWORD flags, LPVOID data, DWORD size);
HRESULT dpm_receive(dp_object *dp, int wide, LPDPID from, LPDPID to, DWORD flags, LPVOID data,
                    LPDWORD size);
/* IDirectPlay::Receive: system messages in their DirectPlay 1 form. */
HRESULT dpm_receive1(dp_object *dp, LPDPID from, LPDPID to, DWORD flags, LPVOID data,
                     LPDWORD size);
HRESULT dpm_count(dp_object *dp, DPID from, DPID to, DWORD flags, LPDWORD count, LPDWORD bytes);
HRESULT dpm_chat(dp_object *dp, int wide, DPID from, DPID to, LPDPCHAT chat);

/* The lobby (lobby.c). Writes a DirectPlay address with the provider
 * and optional elements. */
HRESULT dp_address_make(const GUID *sp, const DPCOMPOUNDADDRESSELEMENT *el, DWORD n, LPVOID out,
                        LPDWORD size);

#endif
