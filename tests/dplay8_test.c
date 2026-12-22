/* dplay8_test.c - tests of DirectPlay 8.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <string.h>

#include "../include/dpaddr.h"
#include "../include/dplay.h"
#include "../include/dplay8.h"
#include "../include/dplobby.h"
#include "../include/dplobby8.h"
#include "dplay/dplay_int.h"
#include "harness.h"

/* Gives a WCHAR copy of an ASCII string. Each call uses the next of
 * four buffers, so that a call can use more than one. */
static WCHAR *W(const char *s) {
  static WCHAR buf[4][256];
  static int next;
  WCHAR *w = buf[next++ & 3];
  int i;
  for (i = 0; s[i] && i < 255; i++)
    w[i] = (WCHAR)(unsigned char)s[i];
  w[i] = 0;
  return w;
}

/* Gives 1 when a WCHAR string is equal to an ASCII string. */
static int weq(const WCHAR *w, const char *s) {
  for (; *s; w++, s++)
    if (*w != (WCHAR)(unsigned char)*s)
      return 0;
  return *w == 0;
}

/* Gives 1 when two GUIDs are equal. */
static int same_guid(const GUID *a, const GUID *b) { return !memcmp(a, b, sizeof(GUID)); }

/* Makes an address through DirectPlay8AddressCreate. */
static IDirectPlay8Address *new_addr(void) {
  IDirectPlay8Address *a = NULL;
  CHECK(DirectPlay8AddressCreate(&IID_IDirectPlay8Address, (void **)&a, NULL) == DPN_OK);
  return a;
}

/* Tests the components, the URLs and the copies of addresses. */
static void test_address(void) {
  IDirectPlay8Address *a = new_addr(), *b = NULL, *c;
  IDirectPlay8AddressIP *ip = NULL;
  char url[256];
  WCHAR wurl[256], name[32];
  DWORD n, type, port, size, nc;
  GUID g;
  unsigned char user[3] = {1, ';', 0xFF};
  if (!a)
    return;
  CHECK(DirectPlay8AddressCreate(&IID_IDirectPlay8Address, (void **)&c, (LPUNKNOWN)a) ==
        CLASS_E_NOAGGREGATION);

  /* An empty address. */
  CHECK(IDirectPlay8Address_GetSP(a, &g) == DPNERR_DOESNOTEXIST);
  n = 0;
  CHECK(IDirectPlay8Address_GetURLA(a, NULL, &n) == DPNERR_BUFFERTOOSMALL);
  CHECK(n == sizeof("x-directplay:/"));

  /* Components and the URL. */
  CHECK(IDirectPlay8Address_SetSP(a, &CLSID_DP8SP_TCPIP) == DPN_OK);
  CHECK(IDirectPlay8Address_AddComponent(a, W(DPNA_KEY_HOSTNAME_A), "example.org", 12,
                                         DPNA_DATATYPE_STRING_ANSI) == DPN_OK);
  port = 2302;
  CHECK(IDirectPlay8Address_AddComponent(a, W(DPNA_KEY_PORT_A), &port, sizeof(port),
                                         DPNA_DATATYPE_DWORD) == DPN_OK);
  CHECK(IDirectPlay8Address_AddComponent(a, W("x"), &port, 3, DPNA_DATATYPE_DWORD) ==
        DPNERR_INVALIDPARAM);
  CHECK(IDirectPlay8Address_SetUserData(a, user, sizeof(user)) == DPN_OK);
  n = sizeof(url);
  CHECK(IDirectPlay8Address_GetURLA(a, url, &n) == DPN_OK);
  CHECK(!strcmp(url, "x-directplay:/provider=%7BEBFE7BA0-628D-11D2-AE0F-006097B01411%7D;"
                     "hostname=example.org;port=2302#%01%3B%FF"));
  CHECK(n == strlen(url) + 1);
  CHECK(IDirectPlay8Address_GetNumComponents(a, &nc) == DPN_OK && nc == 3);

  /* A string component is WCHAR, also when it was ANSI. */
  size = sizeof(name);
  CHECK(IDirectPlay8Address_GetComponentByName(a, W("HostName"), name, &size, &type) == DPN_OK);
  CHECK(type == DPNA_DATATYPE_STRING && size == 12 * sizeof(WCHAR) && weq(name, "example.org"));
  size = 1;
  CHECK(IDirectPlay8Address_GetComponentByName(a, W("port"), &port, &size, &type) ==
        DPNERR_BUFFERTOOSMALL);
  CHECK(size == sizeof(DWORD) && type == DPNA_DATATYPE_DWORD);
  n = sizeof(name) / sizeof(name[0]);
  size = sizeof(g);
  CHECK(IDirectPlay8Address_GetComponentByIndex(a, 0, name, &n, &g, &size, &type) == DPN_OK);
  CHECK(weq(name, "provider") && n == 9 && type == DPNA_DATATYPE_GUID &&
        same_guid(&g, &CLSID_DP8SP_TCPIP));
  CHECK(IDirectPlay8Address_GetComponentByIndex(a, 3, name, &n, &g, &size, &type) ==
        DPNERR_DOESNOTEXIST);

  /* The URL gives the same address again. */
  n = sizeof(wurl) / sizeof(wurl[0]);
  CHECK(IDirectPlay8Address_GetURLW(a, wurl, &n) == DPN_OK);
  b = new_addr();
  CHECK(IDirectPlay8Address_BuildFromURLW(b, wurl) == DPN_OK);
  CHECK(IDirectPlay8Address_IsEqual(a, b) == DPNSUCCESS_EQUAL);
  size = sizeof(user);
  memset(user, 0, sizeof(user));
  CHECK(IDirectPlay8Address_GetUserData(b, user, &size) == DPN_OK);
  CHECK(size == 3 && user[0] == 1 && user[1] == ';' && user[2] == 0xFF);

  /* Duplicate, SetEqual and Clear. */
  CHECK(IDirectPlay8Address_Duplicate(a, &c) == DPN_OK);
  CHECK(IDirectPlay8Address_IsEqual(c, a) == DPNSUCCESS_EQUAL);
  CHECK(IDirectPlay8Address_Clear(c) == DPN_OK);
  CHECK(IDirectPlay8Address_IsEqual(c, a) == DPNSUCCESS_NOTEQUAL);
  CHECK(IDirectPlay8Address_SetEqual(c, a) == DPN_OK);
  CHECK(IDirectPlay8Address_IsEqual(c, a) == DPNSUCCESS_EQUAL);
  CHECK(IDirectPlay8Address_Release(c) == 0);

  /* Bad URLs, the short provider name and escapes. */
  CHECK(IDirectPlay8Address_BuildFromURLA(b, "http://x") == DPNERR_INVALIDURL);
  CHECK(IDirectPlay8Address_BuildFromURLA(b, "x-directplay:/port=1;bad") == DPNERR_INVALIDURL);
  CHECK(IDirectPlay8Address_BuildFromURLA(b, "x-directplay:/a=%4") == DPNERR_INVALIDURL);
  CHECK(IDirectPlay8Address_BuildFromURLA(b, "X-DirectPlay:/provider=IP;hostname=a%20b") == DPN_OK);
  CHECK(IDirectPlay8Address_GetSP(b, &g) == DPN_OK && same_guid(&g, &CLSID_DP8SP_TCPIP));
  size = sizeof(name);
  CHECK(IDirectPlay8Address_GetComponentByName(b, W("hostname"), name, &size, &type) == DPN_OK);
  CHECK(weq(name, "a b"));
  CHECK(IDirectPlay8Address_GetUserData(b, user, &size) == DPNERR_DOESNOTEXIST);

  /* The device and the IP interface. */
  CHECK(IDirectPlay8Address_SetDevice(b, &CLSID_DP8SP_SERIAL) == DPN_OK);
  CHECK(IDirectPlay8Address_GetDevice(b, &g) == DPN_OK && same_guid(&g, &CLSID_DP8SP_SERIAL));
  CHECK(IDirectPlay8Address_QueryInterface(b, &IID_IDirectPlay8AddressIP, (void **)&ip) == S_OK);
  if (ip) {
    unsigned char sa[16], in[16] = {2, 0, 0x1F, 0x90, 10, 0, 0, 7};
    USHORT p;
    CHECK(IDirectPlay8AddressIP_BuildAddress(ip, W("192.168.1.2"), 8000) == DPN_OK);
    n = sizeof(name) / sizeof(name[0]);
    CHECK(IDirectPlay8AddressIP_GetAddress(ip, name, &n, &p) == DPN_OK);
    CHECK(weq(name, "192.168.1.2") && n == 12 && p == 8000);
    size = sizeof(sa);
    CHECK(IDirectPlay8AddressIP_GetSockAddress(ip, sa, &size) == DPN_OK);
    CHECK(size == 16 && sa[2] == 0x1F && sa[3] == 0x40 && sa[4] == 192 && sa[7] == 2);
    CHECK(IDirectPlay8AddressIP_BuildFromSockAddr(ip, in) == DPN_OK);
    n = sizeof(name) / sizeof(name[0]);
    CHECK(IDirectPlay8AddressIP_GetAddress(ip, name, &n, &p) == DPN_OK);
    CHECK(weq(name, "10.0.0.7") && p == 8080);
    CHECK(IDirectPlay8AddressIP_BuildAddress(ip, W("host.example"), 1) == DPN_OK);
    CHECK(IDirectPlay8AddressIP_GetSockAddress(ip, sa, &size) == DPNERR_ADDRESSING);
    CHECK(IDirectPlay8AddressIP_BuildLocalAddress(ip, &CLSID_DP8SP_IPX, 99) == DPN_OK);
    CHECK(IDirectPlay8AddressIP_GetLocalAddress(ip, &g, &p) == DPN_OK);
    CHECK(same_guid(&g, &CLSID_DP8SP_IPX) && p == 99);
    CHECK(IDirectPlay8AddressIP_Release(ip) == 1);
  }
  CHECK(IDirectPlay8Address_Release(b) == 0);
  CHECK(IDirectPlay8Address_Release(a) == 0);
}

/* Tests BuildFromDirectPlay4Address. */
static void test_dp4_address(void) {
  IDirectPlay8Address *a = new_addr();
  unsigned char buf[256];
  DPCOMPOUNDADDRESSELEMENT e[3];
  WORD port = 47624;
  DWORD size = sizeof(buf), n, type;
  WCHAR host[32];
  GUID g;
  LPDIRECTPLAYLOBBYA lobby = NULL;
  if (!a)
    return;
  e[0].guidDataType = DPAID_ServiceProvider;
  e[0].dwDataSize = sizeof(GUID);
  e[0].lpData = (LPVOID)&DPSPGUID_TCPIP;
  e[1].guidDataType = DPAID_INet;
  e[1].dwDataSize = 10;
  e[1].lpData = (LPVOID) "10.1.2.3\0";
  e[2].guidDataType = DPAID_INetPort;
  e[2].dwDataSize = sizeof(port);
  e[2].lpData = &port;
  CHECK(DirectPlayLobbyCreateA(NULL, &lobby, NULL, NULL, 0) == DP_OK);
  if (lobby) {
    CHECK(IDirectPlayLobby_CreateCompoundAddress(lobby, e, 3, buf, &size) == DP_OK);
    IDirectPlayLobby_Release(lobby);
  }
  CHECK(IDirectPlay8Address_BuildFromDirectPlay4Address(a, buf, size) == DPN_OK);
  CHECK(IDirectPlay8Address_GetSP(a, &g) == DPN_OK && same_guid(&g, &CLSID_DP8SP_TCPIP));
  n = sizeof(host);
  CHECK(IDirectPlay8Address_GetComponentByName(a, W("hostname"), host, &n, &type) == DPN_OK);
  CHECK(weq(host, "10.1.2.3"));
  n = sizeof(size);
  CHECK(IDirectPlay8Address_GetComponentByName(a, W("port"), &size, &n, &type) == DPN_OK);
  CHECK(type == DPNA_DATATYPE_DWORD && size == 47624);
  IDirectPlay8Address_Release(a);
}

/* ---- Sessions ---- */

/* The application of the tests. */
static const GUID test_app = {
    0x1A2B3C4D, 0x5E6F, 0x4071, {0x82, 0x93, 0xA4, 0xB5, 0xC6, 0xD7, 0xE8, 0xF9}};

/* What the message handler of an object saw, and how it answers. */
typedef struct rec {
  int n[32]; /* the number of each message (by its low bits) */
  DPNID created[8];
  int ncreated;
  PVOID create_ctx; /* the context of the last CREATE_PLAYER */
  PVOID give_ctx;   /* the player context for INDICATE_CONNECT */
  DPNID group;
  PVOID group_ctx;
  char recv[64];
  DPNID recv_from;
  PVOID recv_ctx;
  int keep; /* keep the next receive buffer */
  DPNHANDLE kept;
  HRESULT connect_hr;
  DPNID local;
  char reply[32];
  DPNID destroyed;
  DWORD reason;
  HRESULT term_hr;
  char query[32], session[32], appdata[8], response[32];
  DWORD send_done;
  int reject;
} rec;

#define COUNT(r, id) ((r)->n[(id) & 31])

/* Copies a block of bytes into a text buffer (with a 0). */
static void copy_text(char *dst, size_t cap, const void *src, DWORD n) {
  if (n >= cap)
    n = (DWORD)cap - 1;
  if (n)
    memcpy(dst, src, n);
  dst[n] = 0;
}

/* The message handler of the tests. */
static HRESULT FAR PASCAL handler(PVOID ctx, DWORD id, PVOID msg) {
  rec *r = (rec *)ctx;
  r->n[id & 31]++;
  switch (id) {
  case DPN_MSGID_CREATE_PLAYER: {
    DPNMSG_CREATE_PLAYER *m = (DPNMSG_CREATE_PLAYER *)msg;
    if (r->ncreated < 8)
      r->created[r->ncreated++] = m->dpnidPlayer;
    r->create_ctx = m->pvPlayerContext;
    break;
  }
  case DPN_MSGID_CREATE_GROUP: {
    DPNMSG_CREATE_GROUP *m = (DPNMSG_CREATE_GROUP *)msg;
    r->group = m->dpnidGroup;
    r->group_ctx = m->pvGroupContext;
    break;
  }
  case DPN_MSGID_DESTROY_PLAYER: {
    DPNMSG_DESTROY_PLAYER *m = (DPNMSG_DESTROY_PLAYER *)msg;
    r->destroyed = m->dpnidPlayer;
    r->reason = m->dwReason;
    break;
  }
  case DPN_MSGID_RECEIVE: {
    DPNMSG_RECEIVE *m = (DPNMSG_RECEIVE *)msg;
    copy_text(r->recv, sizeof(r->recv), m->pReceiveData, m->dwReceiveDataSize);
    r->recv_from = m->dpnidSender;
    r->recv_ctx = m->pvPlayerContext;
    if (r->keep) {
      r->keep = 0;
      r->kept = m->hBufferHandle;
      return DPNSUCCESS_PENDING;
    }
    break;
  }
  case DPN_MSGID_CONNECT_COMPLETE: {
    DPNMSG_CONNECT_COMPLETE *m = (DPNMSG_CONNECT_COMPLETE *)msg;
    r->connect_hr = m->hResultCode;
    r->local = m->dpnidLocal;
    copy_text(r->reply, sizeof(r->reply), m->pvApplicationReplyData, m->dwApplicationReplyDataSize);
    break;
  }
  case DPN_MSGID_INDICATE_CONNECT: {
    static char welcome[] = "welcome";
    DPNMSG_INDICATE_CONNECT *m = (DPNMSG_INDICATE_CONNECT *)msg;
    copy_text(r->query, sizeof(r->query), m->pvUserConnectData, m->dwUserConnectDataSize);
    m->pvPlayerContext = r->give_ctx;
    m->pvReplyData = welcome;
    m->dwReplyDataSize = 7;
    return r->reject ? DPNERR_GENERIC : DPN_OK;
  }
  case DPN_MSGID_ENUM_HOSTS_QUERY: {
    static char resp[] = "here";
    DPNMSG_ENUM_HOSTS_QUERY *m = (DPNMSG_ENUM_HOSTS_QUERY *)msg;
    copy_text(r->query, sizeof(r->query), m->pvReceivedData, m->dwReceivedDataSize);
    m->pvResponseData = resp;
    m->dwResponseDataSize = 4;
    break;
  }
  case DPN_MSGID_ENUM_HOSTS_RESPONSE: {
    DPNMSG_ENUM_HOSTS_RESPONSE *m = (DPNMSG_ENUM_HOSTS_RESPONSE *)msg;
    const DPN_APPLICATION_DESC *d = m->pApplicationDescription;
    int i;
    for (i = 0; d->pwszSessionName && d->pwszSessionName[i] && i < 31; i++)
      r->session[i] = (char)d->pwszSessionName[i];
    r->session[i] = 0;
    copy_text(r->appdata, sizeof(r->appdata), d->pvApplicationReservedData,
              d->dwApplicationReservedDataSize);
    copy_text(r->response, sizeof(r->response), m->pvResponseData, m->dwResponseDataSize);
    break;
  }
  case DPN_MSGID_TERMINATE_SESSION:
    r->term_hr = ((DPNMSG_TERMINATE_SESSION *)msg)->hResultCode;
    break;
  case DPN_MSGID_SEND_COMPLETE:
    r->send_done++;
    break;
  default:
    break;
  }
  return DPN_OK;
}

static IDirectPlay8ThreadPool *pool;

/* Lets the objects work for about ms milliseconds. */
static void pump(DWORD ms) { IDirectPlay8ThreadPool_DoWork(pool, ms, 0); }

/* Makes a loopback address (the device and the host of the tests). */
static IDirectPlay8Address *loop_addr(void) {
  IDirectPlay8Address *a = new_addr();
  if (a)
    IDirectPlay8Address_SetSP(a, &CLSID_DP8SP_SGFXLOOPBACK);
  return a;
}

/* Fills an application description. */
static void app_desc(DPN_APPLICATION_DESC *d, DWORD flags, DWORD max) {
  memset(d, 0, sizeof(*d));
  d->dwSize = sizeof(*d);
  d->dwFlags = flags;
  d->guidApplication = test_app;
  d->dwMaxPlayers = max;
  d->pwszSessionName = W("Test session");
}

/* Sets the name of the local player. */
static void set_name(IDirectPlay8Peer *p, const char *name) {
  DPN_PLAYER_INFO info;
  memset(&info, 0, sizeof(info));
  info.dwSize = sizeof(info);
  info.dwInfoFlags = DPNINFO_NAME;
  info.pwszName = W(name);
  CHECK(IDirectPlay8Peer_SetPeerInfo(p, &info, NULL, NULL, DPNSETPEERINFO_SYNC) == DPN_OK);
}

/* Makes and initializes a peer. */
static IDirectPlay8Peer *new_peer(rec *r) {
  IDirectPlay8Peer *p = NULL;
  memset(r, 0, sizeof(*r));
  CHECK(DirectPlay8Create(&IID_IDirectPlay8Peer, (void **)&p, NULL) == DPN_OK);
  if (p)
    CHECK(IDirectPlay8Peer_Initialize(p, r, handler, 0) == DPN_OK);
  return p;
}

/* Sends a text from a peer. */
static HRESULT send_text(IDirectPlay8Peer *p, DPNID to, const char *text, DWORD flags) {
  DPN_BUFFER_DESC b;
  DPNHANDLE h = 0;
  b.dwBufferSize = (DWORD)strlen(text);
  b.pBufferData = (BYTE *)(void *)text;
  return IDirectPlay8Peer_SendTo(p, to, &b, 1, 0, NULL, &h, flags);
}

/* Tests a peer-to-peer session: hosting, enumeration, joining,
 * messages, groups, information and the end of the session. */
static void test_peer(void) {
  rec ra, rb;
  IDirectPlay8Peer *a = new_peer(&ra), *b = new_peer(&rb);
  IDirectPlay8Address *dev = loop_addr();
  DPN_APPLICATION_DESC d;
  DPN_GROUP_INFO gi;
  DPNID ida, idb, ids[8];
  DWORD n, size;
  BYTE buf[512];
  int ctx_a, ctx_b, ctx_g;
  char appdata[] = "app";
  if (!a || !b || !dev)
    return;

  /* The providers. */
  size = 0;
  CHECK(IDirectPlay8Peer_EnumServiceProviders(a, NULL, NULL, NULL, &size, &n, 0) ==
        DPNERR_BUFFERTOOSMALL);
  CHECK(size <= sizeof(buf));
  CHECK(IDirectPlay8Peer_EnumServiceProviders(a, NULL, NULL, (DPN_SERVICE_PROVIDER_INFO *)buf,
                                              &size, &n, 0) == DPN_OK);
  CHECK(n >= 1);

  /* Host. */
  set_name(a, "host");
  app_desc(&d, 0, 4);
  d.pvApplicationReservedData = appdata;
  d.dwApplicationReservedDataSize = 3;
  CHECK(IDirectPlay8Peer_Host(a, &d, &dev, 1, NULL, NULL, &ctx_a, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Host(a, &d, &dev, 1, NULL, NULL, &ctx_a, 0) == DPNERR_HOSTING);
  pump(0);
  CHECK(COUNT(&ra, DPN_MSGID_CREATE_PLAYER) == 1 && ra.create_ctx == &ctx_a);
  ida = ra.created[0];

  /* Enumeration with query and response data. */
  app_desc(&d, 0, 0);
  CHECK(IDirectPlay8Peer_EnumHosts(b, &d, NULL, dev, "find", 4, 2, 30, 60, NULL, NULL,
                                   DPNENUMHOSTS_SYNC) == DPN_OK);
  CHECK(COUNT(&rb, DPN_MSGID_ENUM_HOSTS_RESPONSE) >= 1);
  CHECK(!strcmp(ra.query, "find") && !strcmp(rb.session, "Test session"));
  CHECK(!strcmp(rb.appdata, "app") && !strcmp(rb.response, "here"));
  CHECK(COUNT(&ra, DPN_MSGID_RETURN_BUFFER) >= 1);

  /* Join with connect data and a reply. */
  set_name(b, "joiner");
  ra.give_ctx = &ctx_b;
  CHECK(IDirectPlay8Peer_Connect(b, &d, dev, NULL, NULL, NULL, "hello", 5, &ctx_b, NULL, NULL,
                                 DPNCONNECT_SYNC) == DPN_OK);
  CHECK(rb.connect_hr == DPN_OK && !strcmp(rb.reply, "welcome"));
  CHECK(!strcmp(ra.query, "hello"));
  CHECK(COUNT(&rb, DPN_MSGID_CREATE_PLAYER) == 2 && rb.created[0] == ida);
  idb = rb.local;
  CHECK(rb.created[1] == idb && rb.create_ctx == &ctx_b);
  pump(20);
  CHECK(COUNT(&ra, DPN_MSGID_CREATE_PLAYER) == 2 && ra.created[1] == idb);
  CHECK(ra.create_ctx == &ctx_b);

  /* Messages, the completion, the loopback and a kept buffer. */
  CHECK(send_text(b, ida, "to host", DPNSEND_GUARANTEED) == DPNSUCCESS_PENDING);
  pump(20);
  CHECK(!strcmp(ra.recv, "to host") && ra.recv_from == idb && ra.recv_ctx == &ctx_b);
  CHECK(rb.send_done == 1);
  rb.recv[0] = 0;
  ra.recv[0] = 0;
  CHECK(send_text(a, DPNID_ALL_PLAYERS_GROUP, "all", DPNSEND_SYNC) == DPN_OK);
  pump(20);
  CHECK(!strcmp(rb.recv, "all") && rb.recv_from == ida && !strcmp(ra.recv, "all"));
  ra.recv[0] = 0;
  rb.keep = 1;
  CHECK(send_text(a, DPNID_ALL_PLAYERS_GROUP, "none", DPNSEND_NOLOOPBACK | DPNSEND_SYNC) == DPN_OK);
  pump(20);
  CHECK(ra.recv[0] == 0 && !strcmp(rb.recv, "none") && rb.kept);
  CHECK(IDirectPlay8Peer_ReturnBuffer(b, rb.kept, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_ReturnBuffer(b, rb.kept, 0) == DPNERR_INVALIDHANDLE);
  CHECK(send_text(a, 0x7777, "x", DPNSEND_SYNC) == DPNERR_INVALIDPLAYER);

  /* Groups. */
  memset(&gi, 0, sizeof(gi));
  gi.dwSize = sizeof(gi);
  gi.dwInfoFlags = DPNINFO_NAME;
  gi.pwszName = W("team");
  CHECK(IDirectPlay8Peer_CreateGroup(a, &gi, &ctx_g, NULL, NULL, DPNCREATEGROUP_SYNC) == DPN_OK);
  pump(20);
  CHECK(COUNT(&ra, DPN_MSGID_CREATE_GROUP) == 1 && ra.group_ctx == &ctx_g);
  CHECK(COUNT(&rb, DPN_MSGID_CREATE_GROUP) == 1 && rb.group == ra.group);
  CHECK(IDirectPlay8Peer_AddPlayerToGroup(a, ra.group, idb, NULL, NULL, DPNOP_SYNC) == DPN_OK);
  CHECK(IDirectPlay8Peer_AddPlayerToGroup(a, ra.group, idb, NULL, NULL, DPNOP_SYNC) ==
        DPNERR_PLAYERALREADYINGROUP);
  pump(20);
  CHECK(COUNT(&ra, DPN_MSGID_ADD_PLAYER_TO_GROUP) == 1);
  CHECK(COUNT(&rb, DPN_MSGID_ADD_PLAYER_TO_GROUP) == 1);
  n = 8;
  CHECK(IDirectPlay8Peer_EnumGroupMembers(a, ra.group, ids, &n, 0) == DPN_OK);
  CHECK(n == 1 && ids[0] == idb);
  ra.recv[0] = rb.recv[0] = 0;
  CHECK(send_text(a, ra.group, "group", DPNSEND_SYNC) == DPN_OK);
  pump(20);
  CHECK(!strcmp(rb.recv, "group") && ra.recv[0] == 0);
  size = sizeof(buf);
  ((DPN_GROUP_INFO *)buf)->dwSize = sizeof(DPN_GROUP_INFO);
  CHECK(IDirectPlay8Peer_GetGroupInfo(b, ra.group, (DPN_GROUP_INFO *)buf, &size, 0) == DPN_OK);
  CHECK(weq(((DPN_GROUP_INFO *)buf)->pwszName, "team"));
  {
    DPNHANDLE h = 0;
    CHECK(IDirectPlay8Peer_DestroyGroup(b, ra.group, &ctx_g, &h, 0) == DPNSUCCESS_PENDING);
    CHECK(h != 0);
  }
  pump(20);
  CHECK(COUNT(&rb, DPN_MSGID_ASYNC_OP_COMPLETE) == 1);
  CHECK(COUNT(&ra, DPN_MSGID_DESTROY_GROUP) == 1 && COUNT(&rb, DPN_MSGID_DESTROY_GROUP) == 1);
  n = 8;
  CHECK(IDirectPlay8Peer_EnumPlayersAndGroups(a, ids, &n, DPNENUM_PLAYERS | DPNENUM_GROUPS) ==
        DPN_OK);
  CHECK(n == 2);

  /* Player information and the application description. */
  size = sizeof(buf);
  ((DPN_PLAYER_INFO *)buf)->dwSize = sizeof(DPN_PLAYER_INFO);
  CHECK(IDirectPlay8Peer_GetPeerInfo(b, ida, (DPN_PLAYER_INFO *)buf, &size, 0) == DPN_OK);
  CHECK(weq(((DPN_PLAYER_INFO *)buf)->pwszName, "host"));
  CHECK(((DPN_PLAYER_INFO *)buf)->dwPlayerFlags == DPNPLAYER_HOST);
  set_name(b, "renamed");
  pump(20);
  CHECK(COUNT(&ra, DPN_MSGID_PEER_INFO) == 1);
  size = sizeof(buf);
  ((DPN_PLAYER_INFO *)buf)->dwSize = sizeof(DPN_PLAYER_INFO);
  CHECK(IDirectPlay8Peer_GetPeerInfo(a, idb, (DPN_PLAYER_INFO *)buf, &size, 0) == DPN_OK);
  CHECK(weq(((DPN_PLAYER_INFO *)buf)->pwszName, "renamed"));
  size = sizeof(buf);
  ((DPN_APPLICATION_DESC *)buf)->dwSize = sizeof(DPN_APPLICATION_DESC);
  CHECK(IDirectPlay8Peer_GetApplicationDesc(b, (DPN_APPLICATION_DESC *)buf, &size, 0) == DPN_OK);
  CHECK(((DPN_APPLICATION_DESC *)buf)->dwCurrentPlayers == 2);
  CHECK(weq(((DPN_APPLICATION_DESC *)buf)->pwszSessionName, "Test session"));
  app_desc(&d, 0, 8);
  d.pwszSessionName = W("New name");
  CHECK(IDirectPlay8Peer_SetApplicationDesc(b, &d, 0) == DPNERR_NOTHOST);
  CHECK(IDirectPlay8Peer_SetApplicationDesc(a, &d, 0) == DPN_OK);
  pump(20);
  CHECK(COUNT(&rb, DPN_MSGID_APPLICATION_DESC) == 1);
  {
    PVOID c = NULL;
    CHECK(IDirectPlay8Peer_GetPlayerContext(a, idb, &c, 0) == DPN_OK && c == &ctx_b);
  }

  /* The host destroys the peer. */
  CHECK(IDirectPlay8Peer_DestroyPeer(b, ida, NULL, 0, 0) == DPNERR_NOTHOST);
  CHECK(IDirectPlay8Peer_DestroyPeer(a, idb, NULL, 0, 0) == DPN_OK);
  pump(50);
  CHECK(ra.destroyed == idb && ra.reason == DPNDESTROYPLAYERREASON_HOSTDESTROYEDPLAYER);
  CHECK(rb.term_hr == DPNERR_HOSTTERMINATEDSESSION);
  CHECK(send_text(b, ida, "late", DPNSEND_SYNC) == DPNERR_CONNECTIONLOST);
  CHECK(IDirectPlay8Peer_Close(b, 0) == DPN_OK);

  /* Join again, then leave with Close. */
  CHECK(IDirectPlay8Peer_Initialize(b, &rb, handler, 0) == DPN_OK);
  app_desc(&d, 0, 0);
  CHECK(IDirectPlay8Peer_Connect(b, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL,
                                 DPNCONNECT_SYNC) == DPN_OK);
  pump(20);
  idb = rb.local;
  rb.n[DPN_MSGID_DESTROY_PLAYER & 31] = 0;
  CHECK(IDirectPlay8Peer_Close(b, 0) == DPN_OK);
  CHECK(COUNT(&rb, DPN_MSGID_DESTROY_PLAYER) == 2);
  pump(50);
  CHECK(ra.destroyed == idb && ra.reason == DPNDESTROYPLAYERREASON_NORMAL);

  CHECK(IDirectPlay8Peer_Close(a, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Close(a, 0) == DPNERR_UNINITIALIZED);
  IDirectPlay8Address_Release(dev);
  CHECK(IDirectPlay8Peer_Release(a) == 0);
  CHECK(IDirectPlay8Peer_Release(b) == 0);
}

/* Tests the refusals of a join: the handler, the password and a full
 * session. */
static void test_refuse(void) {
  rec ra, rb;
  IDirectPlay8Peer *a = new_peer(&ra), *b = new_peer(&rb);
  IDirectPlay8Address *dev = loop_addr();
  DPN_APPLICATION_DESC d;
  if (!a || !b || !dev)
    return;
  app_desc(&d, DPNSESSION_REQUIREPASSWORD, 3);
  d.pwszPassword = W("secret");
  CHECK(IDirectPlay8Peer_Host(a, &d, &dev, 1, NULL, NULL, NULL, 0) == DPN_OK);
  d.pwszPassword = W("wrong");
  CHECK(IDirectPlay8Peer_Connect(b, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL,
                                 DPNCONNECT_SYNC) == DPNERR_INVALIDPASSWORD);
  CHECK(rb.connect_hr == DPNERR_INVALIDPASSWORD);
  d.pwszPassword = W("secret");
  ra.reject = 1;
  CHECK(IDirectPlay8Peer_Connect(b, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL,
                                 DPNCONNECT_SYNC) == DPNERR_HOSTREJECTEDCONNECTION);
  CHECK(!strcmp(rb.reply, "welcome"));
  ra.reject = 0;
  d.dwMaxPlayers = 1;
  CHECK(IDirectPlay8Peer_SetApplicationDesc(a, &d, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Connect(b, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL,
                                 DPNCONNECT_SYNC) == DPNERR_SESSIONFULL);
  {
    DPNHANDLE h = 0;
    d.dwMaxPlayers = 0;
    CHECK(IDirectPlay8Peer_SetApplicationDesc(a, &d, 0) == DPN_OK);
    rb.connect_hr = E_FAIL;
    CHECK(IDirectPlay8Peer_Connect(b, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL, &h, 0) ==
          DPNSUCCESS_PENDING);
    pump(20);
    CHECK(h && rb.connect_hr == DPN_OK);
  }
  /* The host ends the session. */
  CHECK(IDirectPlay8Peer_TerminateSession(b, NULL, 0, 0) == DPNERR_NOTHOST);
  CHECK(IDirectPlay8Peer_TerminateSession(a, NULL, 0, 0) == DPN_OK);
  CHECK(ra.term_hr == DPN_OK);
  pump(50);
  CHECK(ra.term_hr == DPNERR_HOSTTERMINATEDSESSION && rb.term_hr == DPNERR_HOSTTERMINATEDSESSION);
  IDirectPlay8Address_Release(dev);
  CHECK(IDirectPlay8Peer_Release(a) == 0);
  CHECK(IDirectPlay8Peer_Release(b) == 0);
}

/* Tests a client and a server. */
static void test_client_server(void) {
  rec rs, rc;
  IDirectPlay8Server *s = NULL;
  IDirectPlay8Client *c = NULL;
  IDirectPlay8Address *dev = loop_addr();
  DPN_APPLICATION_DESC d;
  DPN_PLAYER_INFO info;
  DPN_BUFFER_DESC b;
  BYTE buf[256];
  DWORD size;
  DPNID idc;
  memset(&rs, 0, sizeof(rs));
  memset(&rc, 0, sizeof(rc));
  CHECK(DirectPlay8Create(&IID_IDirectPlay8Server, (void **)&s, NULL) == DPN_OK);
  CHECK(DirectPlay8Create(&IID_IDirectPlay8Client, (void **)&c, NULL) == DPN_OK);
  if (!s || !c || !dev)
    return;
  CHECK(IDirectPlay8Client_QueryInterface(c, &IID_IDirectPlay8Peer, (void **)&b.pBufferData) ==
        E_NOINTERFACE);
  CHECK(IDirectPlay8Server_Initialize(s, &rs, handler, 0) == DPN_OK);
  CHECK(IDirectPlay8Client_Initialize(c, &rc, handler, 0) == DPN_OK);
  memset(&info, 0, sizeof(info));
  info.dwSize = sizeof(info);
  info.dwInfoFlags = DPNINFO_NAME;
  info.pwszName = W("server");
  CHECK(IDirectPlay8Server_SetServerInfo(s, &info, NULL, NULL, DPNOP_SYNC) == DPN_OK);
  app_desc(&d, 0, 0);
  CHECK(IDirectPlay8Server_Host(s, &d, &dev, 1, NULL, NULL, NULL, 0) == DPNERR_INVALIDPARAM);
  app_desc(&d, DPNSESSION_CLIENT_SERVER, 0);
  CHECK(IDirectPlay8Server_Host(s, &d, &dev, 1, NULL, NULL, NULL, 0) == DPN_OK);
  CHECK(IDirectPlay8Client_Connect(c, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL,
                                   DPNCONNECT_SYNC) == DPN_OK);
  CHECK(rc.connect_hr == DPN_OK && COUNT(&rc, DPN_MSGID_CREATE_PLAYER) == 0);
  idc = rc.local;
  pump(20);
  CHECK(COUNT(&rs, DPN_MSGID_CREATE_PLAYER) == 2 && rs.created[1] == idc);

  b.pBufferData = (BYTE *)"up";
  b.dwBufferSize = 2;
  CHECK(IDirectPlay8Client_Send(c, &b, 1, 0, NULL, NULL, DPNSEND_SYNC) == DPN_OK);
  pump(20);
  CHECK(!strcmp(rs.recv, "up") && rs.recv_from == idc);
  b.pBufferData = (BYTE *)"down";
  b.dwBufferSize = 4;
  CHECK(IDirectPlay8Server_SendTo(s, idc, &b, 1, 0, NULL, NULL, DPNSEND_SYNC) == DPN_OK);
  pump(20);
  CHECK(!strcmp(rc.recv, "down"));

  size = sizeof(buf);
  ((DPN_PLAYER_INFO *)buf)->dwSize = sizeof(DPN_PLAYER_INFO);
  CHECK(IDirectPlay8Client_GetServerInfo(c, (DPN_PLAYER_INFO *)buf, &size, 0) == DPN_OK);
  CHECK(weq(((DPN_PLAYER_INFO *)buf)->pwszName, "server"));
  info.pwszName = W("client");
  CHECK(IDirectPlay8Client_SetClientInfo(c, &info, NULL, NULL, DPNOP_SYNC) == DPN_OK);
  info.pwszName = W("server2");
  CHECK(IDirectPlay8Server_SetServerInfo(s, &info, NULL, NULL, DPNOP_SYNC) == DPN_OK);
  pump(20);
  CHECK(COUNT(&rs, DPN_MSGID_CLIENT_INFO) == 1 && COUNT(&rc, DPN_MSGID_SERVER_INFO) == 1);
  size = sizeof(buf);
  ((DPN_PLAYER_INFO *)buf)->dwSize = sizeof(DPN_PLAYER_INFO);
  CHECK(IDirectPlay8Server_GetClientInfo(s, idc, (DPN_PLAYER_INFO *)buf, &size, 0) == DPN_OK);
  CHECK(weq(((DPN_PLAYER_INFO *)buf)->pwszName, "client"));

  CHECK(IDirectPlay8Server_Close(s, 0) == DPN_OK);
  pump(50);
  CHECK(rc.term_hr == DPNERR_HOSTTERMINATEDSESSION);
  CHECK(IDirectPlay8Client_Close(c, 0) == DPN_OK);
  IDirectPlay8Address_Release(dev);
  CHECK(IDirectPlay8Server_Release(s) == 0);
  CHECK(IDirectPlay8Client_Release(c) == 0);
}

/* Tests a peer session over TCP/IP (UDP on 127.0.0.1). */
static void test_tcpip(void) {
  rec ra, rb;
  IDirectPlay8Peer *a, *b;
  IDirectPlay8Address *dev, *host;
  DPN_APPLICATION_DESC d;
  dp_sp sp;
  memset(&sp, 0, sizeof(sp));
  sp.ops = dp_sp_find(&DPSPGUID_TCPIP);
  if (!sp.ops || sp.ops->open(&sp, 0) != DP_OK) {
    printf("dplay8: TCP/IP is not available, test skipped\n");
    return;
  }
  sp.ops->close(&sp);
  a = new_peer(&ra);
  b = new_peer(&rb);
  dev = new_addr();
  host = new_addr();
  if (!a || !b || !dev || !host)
    return;
  CHECK(IDirectPlay8Address_BuildFromURLA(dev, "x-directplay:/provider=IP;port=23471") == DPN_OK);
  CHECK(IDirectPlay8Address_BuildFromURLA(
            host, "x-directplay:/provider=IP;hostname=127.0.0.1;port=23471") == DPN_OK);
  app_desc(&d, 0, 0);
  CHECK(IDirectPlay8Peer_Host(a, &d, &dev, 1, NULL, NULL, NULL, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Connect(b, &d, host, NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL,
                                 DPNCONNECT_SYNC) == DPN_OK);
  CHECK(send_text(b, ra.created[0], "udp", DPNSEND_GUARANTEED | DPNSEND_SYNC) == DPN_OK);
  pump(50);
  CHECK(!strcmp(ra.recv, "udp"));
  {
    IDirectPlay8Address *pa = NULL;
    char url[128];
    DWORD n = sizeof(url);
    CHECK(IDirectPlay8Peer_GetPeerAddress(b, ra.created[0], &pa, 0) == DPN_OK);
    if (pa) {
      CHECK(IDirectPlay8Address_GetURLA(pa, url, &n) == DPN_OK);
      CHECK(strstr(url, "hostname=127.0.0.1;port=23471") != NULL);
      IDirectPlay8Address_Release(pa);
    }
  }
  CHECK(IDirectPlay8Peer_Close(b, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Close(a, 0) == DPN_OK);
  IDirectPlay8Address_Release(dev);
  IDirectPlay8Address_Release(host);
  IDirectPlay8Peer_Release(a);
  IDirectPlay8Peer_Release(b);
}

/* What the handler of a lobby object saw. */
typedef struct lrec {
  int n[8]; /* the number of each message (by its low bits) */
  DPNHANDLE conn;
  PVOID conn_ctx; /* the context of the last message */
  PVOID give_ctx; /* the context for DPL_MSGID_CONNECT */
  char recv[32], data[32], player[32];
  DWORD status;
  int host_port;
} lrec;

#define LCOUNT(r, id) ((r)->n[(id) & 7])

/* Copies the name of the player and the port of the host in settings. */
static void note_settings(lrec *r, const DPL_CONNECTION_SETTINGS *s) {
  DWORD port = 0, size = sizeof(port), type;
  int i;
  for (i = 0; s->pwszPlayerName && s->pwszPlayerName[i] && i < 31; i++)
    r->player[i] = (char)s->pwszPlayerName[i];
  r->player[i] = 0;
  if (s->pdp8HostAddress &&
      IDirectPlay8Address_GetComponentByName(s->pdp8HostAddress, W(DPNA_KEY_PORT_A), &port, &size,
                                             &type) == DPN_OK)
    r->host_port = (int)port;
}

/* The message handler of the lobby objects. */
static HRESULT FAR PASCAL lobby_handler(PVOID ctx, DWORD id, PVOID msg) {
  lrec *r = (lrec *)ctx;
  r->n[id & 7]++;
  switch (id) {
  case DPL_MSGID_CONNECT: {
    DPL_MESSAGE_CONNECT *m = (DPL_MESSAGE_CONNECT *)msg;
    r->conn = m->hConnectId;
    copy_text(r->data, sizeof(r->data), m->pvLobbyConnectData, m->dwLobbyConnectDataSize);
    if (m->pdplConnectionSettings)
      note_settings(r, m->pdplConnectionSettings);
    m->pvConnectionContext = r->give_ctx;
    break;
  }
  case DPL_MSGID_RECEIVE: {
    DPL_MESSAGE_RECEIVE *m = (DPL_MESSAGE_RECEIVE *)msg;
    copy_text(r->recv, sizeof(r->recv), m->pBuffer, m->dwBufferSize);
    r->conn_ctx = m->pvConnectionContext;
    break;
  }
  case DPL_MSGID_SESSION_STATUS:
    r->status = ((DPL_MESSAGE_SESSION_STATUS *)msg)->dwStatus;
    break;
  case DPL_MSGID_CONNECTION_SETTINGS:
    note_settings(r, ((DPL_MESSAGE_CONNECTION_SETTINGS *)msg)->pdplConnectionSettings);
    break;
  case DPL_MSGID_DISCONNECT:
    r->conn_ctx = ((DPL_MESSAGE_DISCONNECT *)msg)->pvConnectionContext;
    break;
  default:
    break;
  }
  return DPN_OK;
}

/* Fills connection settings: a host address with a port and a name. */
static void fill_settings(DPL_CONNECTION_SETTINGS *s, IDirectPlay8Address *host, const char *name) {
  memset(s, 0, sizeof(*s));
  s->dwSize = sizeof(*s);
  app_desc(&s->dpnAppDesc, 0, 4);
  s->pdp8HostAddress = host;
  s->pwszPlayerName = W(name);
}

/* Tests the lobby: programs, connections, messages, settings, the
 * status of a session that a peer registered, and the end. */
static void test_lobby(void) {
  IDirectPlay8LobbyClient *lc = NULL;
  IDirectPlay8LobbiedApplication *la = NULL;
  IDirectPlay8Peer *p;
  IDirectPlay8Address *host = loop_addr(), *dev = loop_addr();
  DPL_PROGRAM_DESC prog;
  DPL_CONNECT_INFO ci;
  DPL_CONNECTION_SETTINGS s;
  DPN_APPLICATION_DESC d;
  DPL_APPLICATION_INFO *info;
  BYTE buf[512];
  DWORD size, n, port = 2302;
  DPNHANDLE h = 0, mine = 1;
  lrec rc, ra;
  rec rp;
  int ctx_c, ctx_a;
  memset(&rc, 0, sizeof(rc));
  memset(&ra, 0, sizeof(ra));
  CHECK(DirectPlay8LobbyCreate(&IID_IDirectPlay8Peer, (void **)&lc, NULL) == DPNERR_NOINTERFACE);
  CHECK(DirectPlay8LobbyCreate(&IID_IDirectPlay8LobbyClient, (void **)&lc, NULL) == DPN_OK);
  CHECK(DirectPlay8LobbyCreate(&IID_IDirectPlay8LobbiedApplication, (void **)&la, NULL) == DPN_OK);
  if (!lc || !la || !host || !dev)
    return;
  CHECK(IDirectPlay8Address_AddComponent(host, W(DPNA_KEY_PORT_A), &port, sizeof(port),
                                         DPNA_DATATYPE_DWORD) == DPN_OK);
  CHECK(IDirectPlay8LobbyClient_Send(lc, 1, (BYTE *)"x", 1, 0) == DPNERR_UNINITIALIZED);
  CHECK(IDirectPlay8LobbyClient_Initialize(lc, &rc, lobby_handler, 0) == DPN_OK);
  CHECK(IDirectPlay8LobbyClient_Initialize(lc, &rc, lobby_handler, 0) == DPNERR_ALREADYINITIALIZED);
  CHECK(IDirectPlay8LobbiedApplication_Initialize(la, &ra, lobby_handler, &mine, 0) == DPN_OK);
  CHECK(mine == 0); /* no lobby started this program */

  /* Register the program. */
  memset(&prog, 0, sizeof(prog));
  prog.dwSize = sizeof(prog);
  prog.guidApplication = test_app;
  prog.pwszApplicationName = W("Test game");
  prog.pwszExecutableFilename = W("game.exe");
  CHECK(IDirectPlay8LobbiedApplication_SetAppAvailable(la, TRUE, 0) == DPNERR_INVALIDAPPLICATION);
  CHECK(IDirectPlay8LobbiedApplication_RegisterProgram(la, &prog, 0) == DPN_OK);
  size = 0;
  CHECK(IDirectPlay8LobbyClient_EnumLocalPrograms(lc, NULL, NULL, &size, &n, 0) ==
        DPNERR_BUFFERTOOSMALL);
  CHECK(n == 1 && size <= sizeof(buf));
  CHECK(IDirectPlay8LobbyClient_EnumLocalPrograms(lc, NULL, buf, &size, &n, 0) == DPN_OK);
  info = (DPL_APPLICATION_INFO *)(void *)buf;
  CHECK(same_guid(&info->guidApplication, &test_app) &&
        weq(info->pwszApplicationName, "Test game"));
  CHECK(info->dwNumRunning == 1 && info->dwNumWaiting == 0);

  /* Connect: the application must be available, and nothing is started. */
  memset(&ci, 0, sizeof(ci));
  ci.dwSize = sizeof(ci);
  ci.guidApplication = test_app;
  fill_settings(&s, host, "Alice");
  ci.pdplConnectionSettings = &s;
  ci.pvLobbyConnectData = "lobby";
  ci.dwLobbyConnectDataSize = 5;
  CHECK(IDirectPlay8LobbyClient_ConnectApplication(lc, &ci, &ctx_c, &h, 0, 0) ==
        DPNERR_CANTLAUNCHAPPLICATION);
  CHECK(IDirectPlay8LobbiedApplication_SetAppAvailable(la, TRUE, 0) == DPN_OK);
  ra.give_ctx = &ctx_a;
  CHECK(IDirectPlay8LobbyClient_ConnectApplication(lc, &ci, &ctx_c, &h, 0, 0) == DPN_OK);
  CHECK(h != 0 && ra.conn == h && LCOUNT(&ra, DPL_MSGID_CONNECT) == 1);
  CHECK(!strcmp(ra.data, "lobby") && !strcmp(ra.player, "Alice") && ra.host_port == 2302);
  /* The application is not available a second time. */
  CHECK(IDirectPlay8LobbyClient_ConnectApplication(lc, &ci, NULL, &mine, 0, 0) ==
        DPNERR_CANTLAUNCHAPPLICATION);

  /* Messages in the two directions, with the context of each side. */
  CHECK(IDirectPlay8LobbyClient_Send(lc, h, (BYTE *)"hi app", 6, 0) == DPN_OK);
  CHECK(!strcmp(ra.recv, "hi app") && ra.conn_ctx == &ctx_a);
  CHECK(IDirectPlay8LobbiedApplication_Send(la, DPLHANDLE_ALLCONNECTIONS, (BYTE *)"hi lobby", 8,
                                            0) == DPN_OK);
  CHECK(!strcmp(rc.recv, "hi lobby") && rc.conn_ctx == &ctx_c);
  CHECK(IDirectPlay8LobbyClient_Send(lc, h + 1, (BYTE *)"x", 1, 0) == DPNERR_INVALIDHANDLE);

  /* Settings: a copy that the caller owns, and a change. */
  size = 0;
  CHECK(IDirectPlay8LobbiedApplication_GetConnectionSettings(la, h, NULL, &size, 0) ==
        DPNERR_BUFFERTOOSMALL);
  CHECK(size <= sizeof(buf));
  CHECK(IDirectPlay8LobbiedApplication_GetConnectionSettings(
            la, h, (DPL_CONNECTION_SETTINGS *)(void *)buf, &size, 0) == DPN_OK);
  {
    DPL_CONNECTION_SETTINGS *got = (DPL_CONNECTION_SETTINGS *)(void *)buf;
    CHECK(weq(got->pwszPlayerName, "Alice") &&
          weq(got->dpnAppDesc.pwszSessionName, "Test session"));
    CHECK(got->pdp8HostAddress && got->pdp8HostAddress != host);
    CHECK(IDirectPlay8Address_IsEqual(got->pdp8HostAddress, host) == DPNSUCCESS_EQUAL);
    IDirectPlay8Address_Release(got->pdp8HostAddress);
  }
  fill_settings(&s, NULL, "Bob");
  CHECK(IDirectPlay8LobbyClient_SetConnectionSettings(lc, h, &s, 0) == DPN_OK);
  CHECK(LCOUNT(&ra, DPL_MSGID_CONNECTION_SETTINGS) == 1 && !strcmp(ra.player, "Bob"));

  /* A peer that the lobby started reports the status of its session. */
  p = new_peer(&rp);
  if (p) {
    CHECK(IDirectPlay8Peer_RegisterLobby(p, h, la, 0) == DPNERR_INVALIDFLAGS);
    CHECK(IDirectPlay8Peer_RegisterLobby(p, h, la, DPNLOBBY_REGISTER) == DPN_OK);
    CHECK(IDirectPlay8Peer_RegisterLobby(p, h, la, DPNLOBBY_REGISTER) == DPNERR_ALREADYREGISTERED);
    app_desc(&d, 0, 4);
    CHECK(IDirectPlay8Peer_Host(p, &d, &dev, 1, NULL, NULL, NULL, 0) == DPN_OK);
    CHECK(rc.status == DPLSESSION_CONNECTED);
    CHECK(IDirectPlay8Peer_TerminateSession(p, NULL, 0, 0) == DPN_OK);
    pump(0);
    CHECK(rc.status == DPLSESSION_TERMINATED);
    CHECK(IDirectPlay8Peer_Close(p, 0) == DPN_OK);
    CHECK(IDirectPlay8Peer_Release(p) == 0);
  }
  CHECK(IDirectPlay8LobbiedApplication_UpdateStatus(la, h, 9, 0) == DPNERR_INVALIDPARAM);

  /* Release: the application receives the end of the connection. */
  ra.conn_ctx = NULL;
  CHECK(IDirectPlay8LobbyClient_ReleaseApplication(lc, h, 0) == DPN_OK);
  CHECK(LCOUNT(&ra, DPL_MSGID_DISCONNECT) == 1 && ra.conn_ctx == &ctx_a);
  CHECK(IDirectPlay8LobbyClient_ReleaseApplication(lc, h, 0) == DPNERR_INVALIDHANDLE);

  /* A second connection with no settings, ended by the application. */
  CHECK(IDirectPlay8LobbiedApplication_SetAppAvailable(la, TRUE, 0) == DPN_OK);
  ci.pdplConnectionSettings = NULL;
  CHECK(IDirectPlay8LobbyClient_ConnectApplication(lc, &ci, NULL, &h, 0, 0) == DPN_OK);
  size = sizeof(buf);
  CHECK(IDirectPlay8LobbyClient_GetConnectionSettings(lc, h, (DPL_CONNECTION_SETTINGS *)(void *)buf,
                                                      &size, 0) == DPNERR_DOESNOTEXIST);
  CHECK(IDirectPlay8LobbiedApplication_Close(la, 0) == DPN_OK);
  CHECK(LCOUNT(&rc, DPL_MSGID_DISCONNECT) == 1);
  CHECK(IDirectPlay8LobbiedApplication_UnRegisterProgram(la, (GUID *)&test_app, 0) ==
        DPNERR_UNINITIALIZED);
  CHECK(IDirectPlay8LobbiedApplication_Initialize(la, &ra, lobby_handler, NULL, 0) == DPN_OK);
  CHECK(IDirectPlay8LobbiedApplication_UnRegisterProgram(la, (GUID *)&test_app, 0) == DPN_OK);
  CHECK(IDirectPlay8LobbiedApplication_UnRegisterProgram(la, (GUID *)&test_app, 0) ==
        DPNERR_DOESNOTEXIST);
  CHECK(IDirectPlay8LobbyClient_ConnectApplication(lc, &ci, NULL, &h, 0, 0) ==
        DPNERR_INVALIDAPPLICATION);

  CHECK(IDirectPlay8LobbyClient_Close(lc, 0) == DPN_OK);
  CHECK(IDirectPlay8LobbyClient_Release(lc) == 0);
  CHECK(IDirectPlay8LobbiedApplication_Release(la) == 0);
  IDirectPlay8Address_Release(host);
  IDirectPlay8Address_Release(dev);
}

int main(void) {
  test_address();
  test_dp4_address();
  {
    IDirectPlay8AddressIP *ip = NULL;
    CHECK(DirectPlay8Create(&IID_IDirectPlay8AddressIP, (void **)&ip, NULL) == DPN_OK);
    if (ip)
      CHECK(IDirectPlay8AddressIP_Release(ip) == 0);
  }
  CHECK(DirectPlay8Create(&IID_IDirectPlay8ThreadPool, (void **)&pool, NULL) == DPN_OK);
  if (pool) {
    CHECK(IDirectPlay8ThreadPool_Initialize(pool, NULL, handler, 0) == DPN_OK);
    test_peer();
    test_refuse();
    test_client_server();
    test_tcpip();
    test_lobby();
    CHECK(IDirectPlay8ThreadPool_Close(pool, 0) == DPN_OK);
    CHECK(IDirectPlay8ThreadPool_Release(pool) == 0);
  }
  return DONE("dplay8");
}
