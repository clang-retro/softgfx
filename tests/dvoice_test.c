/* dvoice_test.c - tests of DirectPlay Voice.
 *
 * Two DirectPlay 8 objects make a session over the loopback provider.
 * The host has the voice server and a full duplex client (on the test
 * input device of the memory back end); the other peer has a half
 * duplex client. The host speaks a tone; the test checks the messages
 * and the sound on the test output device.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <string.h>

#include "../include/dplay8.h"
#include "../include/dvoice.h"
#include "dplay/dplay_int.h"
#include "harness.h"
#include "sgfx_int.h"

/* The messages that a voice object received. */
typedef struct vrec {
  int n[32];
  DVID created[8];
  DWORD created_flags[8];
  int ncreated;
  DVID deleted, start_from, stop_from;
  HRESULT connect_hr, lost_hr;
  DWORD ntargets;
  DVID target0;
} vrec;

/* The message handler of the voice objects. */
static HRESULT FAR PASCAL vhandler(PVOID ctx, DWORD id, PVOID msg) {
  vrec *r = (vrec *)ctx;
  r->n[id & 31]++;
  switch (id) {
  case DVMSGID_CREATEVOICEPLAYER: {
    DVMSG_CREATEVOICEPLAYER *m = (DVMSG_CREATEVOICEPLAYER *)msg;
    if (r->ncreated < 8) {
      r->created_flags[r->ncreated] = m->dwFlags;
      r->created[r->ncreated++] = m->dvidPlayer;
    }
    break;
  }
  case DVMSGID_DELETEVOICEPLAYER:
    r->deleted = ((DVMSG_DELETEVOICEPLAYER *)msg)->dvidPlayer;
    break;
  case DVMSGID_PLAYERVOICESTART:
    r->start_from = ((DVMSG_PLAYERVOICESTART *)msg)->dvidSourcePlayerID;
    break;
  case DVMSGID_PLAYERVOICESTOP:
    r->stop_from = ((DVMSG_PLAYERVOICESTOP *)msg)->dvidSourcePlayerID;
    break;
  case DVMSGID_CONNECTRESULT:
    r->connect_hr = ((DVMSG_CONNECTRESULT *)msg)->hrResult;
    break;
  case DVMSGID_SESSIONLOST:
    r->lost_hr = ((DVMSG_SESSIONLOST *)msg)->hrResult;
    break;
  case DVMSGID_SETTARGETS: {
    DVMSG_SETTARGETS *m = (DVMSG_SETTARGETS *)msg;
    r->ntargets = m->dwNumTargets;
    r->target0 = m->dwNumTargets ? m->pdvidTargets[0] : 0xFFFFFFFF;
    break;
  }
  default:
    break;
  }
  return DV_OK;
}

/* The message handler of the transports: accepts everything. */
static HRESULT FAR PASCAL nhandler(PVOID ctx, DWORD id, PVOID msg) {
  (void)ctx;
  (void)id;
  (void)msg;
  return DPN_OK;
}

static IDirectPlay8ThreadPool *pool;

/* Gives 1 when two GUIDs are equal. */
static int same_guid(const GUID *a, const GUID *b) { return !memcmp(a, b, sizeof(GUID)); }

/* Lets the objects work, and lets the test output device play. */
static void pump(int rounds) {
  while (rounds-- > 0) {
    sgfx_mem_audio_play(4096);
    IDirectPlay8ThreadPool_DoWork(pool, 5, 0);
  }
}

/* Makes a triangle tone of 400 Hz, n samples (amplitude 0: silence). */
static void tone(short *s, int n, int amplitude) {
  int i;
  for (i = 0; i < n; i++) {
    int ph = i % 20; /* 20 samples a period at 8 kHz */
    long v = ph < 10 ? ph * 2L - 10 : 30 - ph * 2L;
    s[i] = (short)(v * amplitude / 10);
  }
}

/* Gives the peak of the sound that the test output device received
 * since the last clear. */
static long out_peak(void) {
  long frames, i, peak = 0;
  const short *s = (const short *)sgfx_mem_audio_data(&frames);
  for (i = 0; s && i < frames * 2; i++) {
    long v = s[i] < 0 ? -(long)s[i] : s[i];
    if (v > peak)
      peak = v;
  }
  return peak;
}

/* Makes a loopback address. */
static IDirectPlay8Address *loop_addr(void) {
  IDirectPlay8Address *a = NULL;
  CHECK(DirectPlay8AddressCreate(&IID_IDirectPlay8Address, (void **)&a, NULL) == DPN_OK);
  if (a)
    IDirectPlay8Address_SetSP(a, &CLSID_DP8SP_SGFXLOOPBACK);
  return a;
}

static const GUID test_app = {
    0x5D6A1C10, 0x2E55, 0x4B7A, {0x9A, 0x31, 0x6C, 0x40, 0x8E, 0x77, 0x12, 0x03}};

/* Fills an application description. */
static void app_desc(DPN_APPLICATION_DESC *d, DWORD flags) {
  memset(d, 0, sizeof(*d));
  d->dwSize = sizeof(*d);
  d->dwFlags = flags;
  d->guidApplication = test_app;
}

/* Makes a session of two peers: a hosts, b joins. */
static int make_peers(IDirectPlay8Peer **a, IDirectPlay8Peer **b) {
  IDirectPlay8Address *dev = loop_addr();
  DPN_APPLICATION_DESC d;
  *a = *b = NULL;
  CHECK(DirectPlay8Create(&IID_IDirectPlay8Peer, (void **)a, NULL) == DPN_OK);
  CHECK(DirectPlay8Create(&IID_IDirectPlay8Peer, (void **)b, NULL) == DPN_OK);
  if (!*a || !*b || !dev)
    return 0;
  CHECK(IDirectPlay8Peer_Initialize(*a, NULL, nhandler, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Initialize(*b, NULL, nhandler, 0) == DPN_OK);
  app_desc(&d, 0);
  CHECK(IDirectPlay8Peer_Host(*a, &d, &dev, 1, NULL, NULL, NULL, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Connect(*b, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL, NULL,
                                 DPNCONNECT_SYNC) == DPN_OK);
  IDirectPlay8Address_Release(dev);
  pump(4);
  return 1;
}

/* Fills the configurations of Connect. */
static void configs(DVSOUNDDEVICECONFIG *s, DVCLIENTCONFIG *c, DWORD sound_flags) {
  memset(s, 0, sizeof(*s));
  s->dwSize = sizeof(*s);
  s->dwFlags = sound_flags;
  memset(c, 0, sizeof(*c));
  c->dwSize = sizeof(*c);
  c->dwFlags = DVCLIENTCONFIG_AUTOVOICEACTIVATED | DVCLIENTCONFIG_AUTORECORDVOLUME;
  c->dwThreshold = DVTHRESHOLD_UNUSED;
  c->lPlaybackVolume = DVPLAYBACKVOLUME_DEFAULT;
  c->dwNotifyPeriod = 40;
}

/* Gives the player ID of the local player of a peer. */
static DPNID local_id(IDirectPlay8Peer *p, DPNID other) {
  DPNID ids[4];
  DWORD n = 4, i;
  CHECK(IDirectPlay8Peer_EnumPlayersAndGroups(p, ids, &n, DPNENUM_PLAYERS) == DPN_OK);
  for (i = 0; i < n; i++)
    if (ids[i] != other)
      return ids[i];
  return 0;
}

/* Tests the codecs: PCM is exact; ADPCM keeps the tone. */
static void test_codecs(void) {
  IDirectPlayVoiceClient *c = NULL;
  BYTE buf[2048];
  DWORD size = 0, n = 0, i;
  DVCOMPRESSIONINFO *info = (DVCOMPRESSIONINFO *)buf;
  int found = 0;
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlayVoiceClient, (void **)&c, NULL) == DV_OK);
  if (!c)
    return;
  CHECK(IDirectPlayVoiceClient_GetCompressionTypes(c, NULL, &size, &n, 0) == DVERR_BUFFERTOOSMALL);
  CHECK(n == 7 && size <= sizeof(buf));
  CHECK(IDirectPlayVoiceClient_GetCompressionTypes(c, buf, &size, &n, 1) == DVERR_INVALIDFLAGS);
  CHECK(IDirectPlayVoiceClient_GetCompressionTypes(c, buf, &size, &n, 0) == DV_OK);
  for (i = 0; i < n; i++) {
    CHECK(info[i].dwSize == sizeof(DVCOMPRESSIONINFO) && info[i].lpszName[0]);
    if (same_guid(&info[i].guidType, &DPVCTGUID_ADPCM))
      found = info[i].dwMaxBitsPerSecond == 164 * 8 * 25;
  }
  CHECK(found);
  /* Methods before Initialize. */
  CHECK(IDirectPlayVoiceClient_Disconnect(c, 0) == DVERR_NOTINITIALIZED);
  CHECK(IDirectPlayVoiceClient_SetNotifyMask(c, NULL, 0) == DVERR_NOTINITIALIZED);
  CHECK(IDirectPlayVoiceClient_Initialize(c, NULL, vhandler, NULL, NULL, 0) ==
        DVERR_INVALIDPOINTER);
  CHECK(IDirectPlayVoiceClient_Release(c) == 0);
}

/* Tests IDirectPlayVoiceTest. */
static void test_setup(void) {
  IDirectPlayVoiceTest *t = NULL, *u = NULL;
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlayVoiceTest, (void **)&t, NULL) == DV_OK);
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlay8Peer, (void **)&u, NULL) == DVERR_NOINTERFACE);
  if (!t)
    return;
  CHECK(IDirectPlayVoiceTest_QueryInterface(t, &IID_IDirectPlayVoiceTest, (void **)&u) == DV_OK &&
        u);
  if (u)
    IDirectPlayVoiceTest_Release(u);
  sgfx_mem_capture_config(0);
  CHECK(IDirectPlayVoiceTest_CheckAudioSetup(t, NULL, NULL, NULL, DVFLAGS_QUERYONLY) ==
        DV_FULLDUPLEX);
  sgfx_mem_capture_config(1);
  CHECK(IDirectPlayVoiceTest_CheckAudioSetup(t, NULL, NULL, NULL, 0) == DV_HALFDUPLEX);
  sgfx_mem_capture_config(0);
  CHECK(IDirectPlayVoiceTest_CheckAudioSetup(t, NULL, NULL, NULL, 0x100) == DVERR_INVALIDFLAGS);
  CHECK(IDirectPlayVoiceTest_Release(t) == 0);
}

/* Feeds frames of 40 ms to the test input device, at the speed of a
 * real device: one frame each 40 ms of the engine clock. The clock of
 * DOS has steps of 55 ms, so a step can give two frames. */
static void speak(int frames, int amplitude) {
  short s[320];
  unsigned long next = dp_ticks();
  tone(s, 320, amplitude);
  while (frames > 0) {
    while (frames > 0 && dp_ticks() - next < 0x80000000UL) {
      sgfx_mem_capture_feed(s, 320);
      next += 40;
      frames--;
    }
    pump(1);
  }
}

/* Tests a voice session of one type with one codec. */
static void test_session(DWORD type, const GUID *ct) {
  IDirectPlay8Peer *a, *b;
  IDirectPlayVoiceServer *srv = NULL;
  IDirectPlayVoiceClient *ca = NULL, *cb = NULL;
  vrec rs, ra, rb;
  DVSESSIONDESC desc;
  DVSOUNDDEVICECONFIG snd;
  DVCLIENTCONFIG cfg;
  DVID ida, idb, targets[4];
  DWORD n, size;
  int echo = type == DVSESSIONTYPE_ECHO;
  DVID speaker;
  if (!make_peers(&a, &b))
    return;
  memset(&rs, 0, sizeof(rs));
  memset(&ra, 0, sizeof(ra));
  memset(&rb, 0, sizeof(rb));
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlayVoiceServer, (void **)&srv, NULL) == DV_OK);
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlayVoiceClient, (void **)&ca, NULL) == DV_OK);
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlayVoiceClient, (void **)&cb, NULL) == DV_OK);
  if (!srv || !ca || !cb)
    return;

  /* The server is on the host only. */
  CHECK(IDirectPlayVoiceServer_Initialize(srv, (LPUNKNOWN)b, vhandler, &rs, NULL, 0) ==
        DVERR_TRANSPORTNOTHOST);
  CHECK(IDirectPlayVoiceServer_Initialize(srv, (LPUNKNOWN)a, vhandler, &rs, NULL, 0) == DV_OK);
  CHECK(IDirectPlayVoiceServer_Initialize(srv, (LPUNKNOWN)a, vhandler, &rs, NULL, 0) ==
        DVERR_INITIALIZED);
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwSessionType = type;
  desc.guidCT = DPVCTGUID_TRUESPEECH;
  desc.guidCT.Data1 ^= 1;
  CHECK(IDirectPlayVoiceServer_StartSession(srv, &desc, 0) == DVERR_COMPRESSIONNOTSUPPORTED);
  desc.guidCT = *ct;
  CHECK(IDirectPlayVoiceServer_GetSessionDesc(srv, &desc) == DVERR_NOTHOSTING);
  CHECK(IDirectPlayVoiceServer_StartSession(srv, &desc, 0) == DV_OK);
  CHECK(IDirectPlayVoiceServer_StartSession(srv, &desc, 0) == DVERR_HOSTING);

  /* The host client connects synchronously; the other client is half
   * duplex and connects asynchronously. */
  sgfx_mem_capture_config(0);
  configs(&snd, &cfg, 0);
  CHECK(IDirectPlayVoiceClient_Initialize(ca, (LPUNKNOWN)a, vhandler, &ra, NULL, 0) == DV_OK);
  CHECK(IDirectPlayVoiceClient_Connect(ca, &snd, &cfg, DVFLAGS_SYNC) == DV_OK);
  CHECK(IDirectPlayVoiceClient_Connect(ca, &snd, &cfg, DVFLAGS_SYNC) == DVERR_CONNECTED);
  configs(&snd, &cfg, DVSOUNDCONFIG_HALFDUPLEX);
  CHECK(IDirectPlayVoiceClient_Initialize(cb, (LPUNKNOWN)b, vhandler, &rb, NULL, 0) == DV_OK);
  cfg.dwNotifyPeriod = 5;
  CHECK(IDirectPlayVoiceClient_Connect(cb, &snd, &cfg, 0) == DVERR_INVALIDPARAM);
  cfg.dwNotifyPeriod = 40;
  CHECK(IDirectPlayVoiceClient_Connect(cb, &snd, &cfg, 0) == DVERR_PENDING);
  pump(10);
  CHECK(rb.n[DVMSGID_CONNECTRESULT] == 1 && rb.connect_hr == DV_OK);
  CHECK(ra.n[DVMSGID_CONNECTRESULT] == 0);
  ida = rb.created[0];
  idb = rb.ncreated == 2 ? rb.created[1] : 0;
  CHECK(rs.n[DVMSGID_CREATEVOICEPLAYER] == 2 && ra.n[DVMSGID_CREATEVOICEPLAYER] == 2);
  CHECK(rb.ncreated == 2 && (rb.created_flags[1] & DVPLAYERCAPS_LOCAL));
  CHECK(ida == local_id(b, idb) && idb == local_id(a, ida));
  CHECK(ra.created[1] == idb && (ra.created_flags[1] & DVPLAYERCAPS_HALFDUPLEX));
  size = sizeof(snd);
  CHECK(IDirectPlayVoiceClient_GetSoundDeviceConfig(cb, &snd, &size) == DV_OK);
  CHECK((snd.dwFlags & DVSOUNDCONFIG_HALFDUPLEX) && snd.lpdsPlaybackDevice && snd.lpdsMainBuffer);
  size = 0;
  CHECK(IDirectPlayVoiceClient_GetSoundDeviceConfig(ca, NULL, &size) == DVERR_BUFFERTOOSMALL);
  CHECK(IDirectPlayVoiceClient_GetSessionDesc(cb, &desc) == DV_OK && desc.dwSessionType == type &&
        same_guid(&desc.guidCT, ct));

  /* The host speaks for 400 ms, then is quiet. */
  pump(4);
  sgfx_mem_audio_clear();
  speak(10, 12000);
  CHECK(ra.n[DVMSGID_RECORDSTART] == 1 && ra.n[DVMSGID_INPUTLEVEL] > 0);
  speaker = type == DVSESSIONTYPE_MIXING ? DVID_SERVERPLAYER : ida;
  if (echo) {
    CHECK(ra.n[DVMSGID_PLAYERVOICESTART] == 1 && ra.start_from == ida);
    CHECK(rb.n[DVMSGID_PLAYERVOICESTART] == 0);
  } else {
    CHECK(rb.n[DVMSGID_PLAYERVOICESTART] == 1 && rb.start_from == speaker);
    CHECK(ra.n[DVMSGID_PLAYERVOICESTART] == 0);
    CHECK(rb.n[DVMSGID_PLAYEROUTPUTLEVEL] > 0);
  }
  CHECK(out_peak() > 2000);
  speak(14, 0);
  pump(60);
  CHECK(ra.n[DVMSGID_RECORDSTOP] == 1);
  CHECK((echo ? ra.n : rb.n)[DVMSGID_PLAYERVOICESTOP] == 1);

  /* With no targets, the host does not send. */
  CHECK(IDirectPlayVoiceClient_SetTransmitTargets(ca, NULL, 0, 0) == DV_OK);
  n = 4;
  CHECK(IDirectPlayVoiceClient_GetTransmitTargets(ca, targets, &n, 0) == DV_OK && n == 0);
  targets[0] = 12345;
  CHECK(IDirectPlayVoiceClient_SetTransmitTargets(ca, targets, 1, 0) == DVERR_INVALIDTARGET);
  speak(5, 12000);
  CHECK(ra.n[DVMSGID_RECORDSTART] == 2);
  CHECK((echo ? ra.n : rb.n)[DVMSGID_PLAYERVOICESTART] == 1);
  speak(14, 0);
  pump(20);
  CHECK(IDirectPlayVoiceServer_SetTransmitTargets(srv, idb, targets, 0, 0) == DVERR_NOTALLOWED);

  /* A 3D buffer for the speaker. */
  {
    LPDIRECTSOUND3DBUFFER b3 = NULL;
    CHECK(IDirectPlayVoiceClient_Create3DSoundBuffer(cb, 12345, NULL, 0, 0, &b3) ==
          DVERR_INVALIDPLAYER);
    CHECK(IDirectPlayVoiceClient_Create3DSoundBuffer(cb, ida, NULL, 0, 0, &b3) == DV_OK && b3);
    CHECK(IDirectPlayVoiceClient_Create3DSoundBuffer(cb, ida, NULL, 0, 0, &b3) ==
          DVERR_ALREADYBUFFERED);
    pump(4);
    CHECK(IDirectPlayVoiceClient_Delete3DSoundBuffer(cb, ida, &b3) == DV_OK && !b3);
    CHECK(IDirectPlayVoiceClient_Delete3DSoundBuffer(cb, ida, &b3) == DVERR_NOTBUFFERED);
  }

  /* The other client leaves; the session stops. */
  CHECK(IDirectPlayVoiceClient_Disconnect(cb, 0) == DVERR_PENDING);
  pump(10);
  CHECK(rb.n[DVMSGID_DISCONNECTRESULT] == 1);
  CHECK(rs.n[DVMSGID_DELETEVOICEPLAYER] == 1 && rs.deleted == idb);
  CHECK(ra.n[DVMSGID_DELETEVOICEPLAYER] == 1 && ra.deleted == idb);
  CHECK(IDirectPlayVoiceClient_Disconnect(cb, DVFLAGS_SYNC) == DVERR_NOTCONNECTED);
  CHECK(IDirectPlayVoiceServer_StopSession(srv, 0) == DV_OK);
  pump(10);
  CHECK(ra.n[DVMSGID_SESSIONLOST] == 1 && ra.lost_hr == DVERR_SESSIONLOST);
  CHECK(IDirectPlayVoiceClient_GetSessionDesc(ca, &desc) == DVERR_NOTCONNECTED);

  CHECK(IDirectPlayVoiceClient_Release(cb) == 0);
  CHECK(IDirectPlayVoiceClient_Release(ca) == 0);
  CHECK(IDirectPlayVoiceServer_Release(srv) == 0);
  CHECK(IDirectPlay8Peer_Close(b, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Close(a, 0) == DPN_OK);
  CHECK(IDirectPlay8Peer_Release(b) == 0);
  CHECK(IDirectPlay8Peer_Release(a) == 0);
}

/* Tests a client and server session with targets that the server
 * controls, and the end of the transport session. */
static void test_server_targets(void) {
  IDirectPlay8Server *s = NULL;
  IDirectPlay8Client *c = NULL;
  IDirectPlay8Address *dev = loop_addr();
  IDirectPlayVoiceServer *srv = NULL;
  IDirectPlayVoiceClient *cl = NULL;
  DPN_APPLICATION_DESC d;
  DVSESSIONDESC desc;
  DVSOUNDDEVICECONFIG snd;
  DVCLIENTCONFIG cfg;
  DVID idc, t[2], got[2];
  DWORD n, mask[2] = {DVMSGID_SETTARGETS, DVMSGID_SESSIONLOST}, bad = 99;
  vrec rs, rc;
  memset(&rs, 0, sizeof(rs));
  memset(&rc, 0, sizeof(rc));
  CHECK(DirectPlay8Create(&IID_IDirectPlay8Server, (void **)&s, NULL) == DPN_OK);
  CHECK(DirectPlay8Create(&IID_IDirectPlay8Client, (void **)&c, NULL) == DPN_OK);
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlayVoiceServer, (void **)&srv, NULL) == DV_OK);
  CHECK(DirectPlayVoiceCreate(&IID_IDirectPlayVoiceClient, (void **)&cl, NULL) == DV_OK);
  if (!s || !c || !dev || !srv || !cl)
    return;
  CHECK(IDirectPlayVoiceClient_Initialize(cl, (LPUNKNOWN)c, vhandler, &rc, NULL, 0) ==
        DVERR_TRANSPORTNOTINIT);
  CHECK(IDirectPlay8Server_Initialize(s, NULL, nhandler, 0) == DPN_OK);
  CHECK(IDirectPlay8Client_Initialize(c, NULL, nhandler, 0) == DPN_OK);
  CHECK(IDirectPlayVoiceClient_Initialize(cl, (LPUNKNOWN)c, vhandler, &rc, NULL, 0) ==
        DVERR_TRANSPORTNOSESSION);
  app_desc(&d, DPNSESSION_CLIENT_SERVER);
  CHECK(IDirectPlay8Server_Host(s, &d, &dev, 1, NULL, NULL, NULL, 0) == DPN_OK);
  CHECK(IDirectPlay8Client_Connect(c, &d, dev, NULL, NULL, NULL, NULL, 0, NULL, NULL,
                                   DPNCONNECT_SYNC) == DPN_OK);
  pump(4);

  CHECK(IDirectPlayVoiceServer_Initialize(srv, (LPUNKNOWN)s, vhandler, &rs, NULL, 0) == DV_OK);
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwSessionType = DVSESSIONTYPE_PEER;
  desc.guidCT = DPVCTGUID_DEFAULT;
  CHECK(IDirectPlayVoiceServer_StartSession(srv, &desc, 0) == DVERR_NOTSUPPORTED);
  desc.dwSessionType = DVSESSIONTYPE_FORWARDING;
  desc.dwFlags = DVSESSION_SERVERCONTROLTARGET;
  CHECK(IDirectPlayVoiceServer_StartSession(srv, &desc, 0) == DV_OK);

  CHECK(IDirectPlayVoiceClient_Initialize(cl, (LPUNKNOWN)c, vhandler, &rc, &bad, 1) ==
        DVERR_INVALIDPARAM);
  CHECK(IDirectPlayVoiceClient_Initialize(cl, (LPUNKNOWN)c, vhandler, &rc, mask, 2) == DV_OK);
  configs(&snd, &cfg, DVSOUNDCONFIG_HALFDUPLEX);
  CHECK(IDirectPlayVoiceClient_Connect(cl, &snd, &cfg, DVFLAGS_SYNC) == DV_OK);
  pump(6);
  /* The mask lets only DVMSGID_SETTARGETS and DVMSGID_SESSIONLOST
   * through. */
  CHECK(rc.n[DVMSGID_CREATEVOICEPLAYER] == 0 && rc.n[DVMSGID_SETTARGETS] == 1);
  CHECK(rc.ntargets == 1 && rc.target0 == DVID_ALLPLAYERS);
  CHECK(rs.ncreated == 1);
  idc = rs.created[0];
  t[0] = idc;
  CHECK(IDirectPlayVoiceClient_SetTransmitTargets(cl, t, 1, 0) == DVERR_NOTALLOWED);
  CHECK(IDirectPlayVoiceServer_SetTransmitTargets(srv, 12345, t, 1, 0) == DVERR_INVALIDPLAYER);
  t[1] = idc;
  CHECK(IDirectPlayVoiceServer_SetTransmitTargets(srv, idc, t, 2, 0) == DVERR_INVALIDTARGET);
  t[0] = DVID_ALLPLAYERS;
  CHECK(IDirectPlayVoiceServer_SetTransmitTargets(srv, idc, t, 0, 0) == DV_OK);
  pump(6);
  CHECK(rc.n[DVMSGID_SETTARGETS] == 2 && rc.ntargets == 0);
  n = 2;
  CHECK(IDirectPlayVoiceServer_GetTransmitTargets(srv, idc, got, &n, 0) == DV_OK && n == 0);
  n = 2;
  CHECK(IDirectPlayVoiceClient_GetTransmitTargets(cl, got, &n, 0) == DV_OK && n == 0);

  /* The transport session ends. */
  CHECK(IDirectPlay8Server_Close(s, 0) == DPN_OK);
  pump(60);
  CHECK(rs.n[DVMSGID_SESSIONLOST] == 1);
  CHECK(rc.n[DVMSGID_SESSIONLOST] == 1 && rc.lost_hr == DVERR_SESSIONLOST);
  CHECK(IDirectPlayVoiceClient_Release(cl) == 0);
  CHECK(IDirectPlayVoiceServer_Release(srv) == 0);
  CHECK(IDirectPlay8Client_Close(c, 0) == DPN_OK);
  CHECK(IDirectPlay8Client_Release(c) == 0);
  CHECK(IDirectPlay8Server_Release(s) == 0);
  IDirectPlay8Address_Release(dev);
}

int main(void) {
  sgfx_mem_audio_config(4096, 0);
  test_codecs();
  test_setup();
  CHECK(DirectPlay8Create(&IID_IDirectPlay8ThreadPool, (void **)&pool, NULL) == DPN_OK);
  if (pool) {
    CHECK(IDirectPlay8ThreadPool_Initialize(pool, NULL, nhandler, 0) == DPN_OK);
    test_session(DVSESSIONTYPE_PEER, &DPVCTGUID_ADPCM);
    test_session(DVSESSIONTYPE_FORWARDING, &DPVCTGUID_NONE);
    test_session(DVSESSIONTYPE_MIXING, &DPVCTGUID_DEFAULT);
    test_session(DVSESSIONTYPE_ECHO, &DPVCTGUID_ADPCM);
    test_server_targets();
    CHECK(IDirectPlay8ThreadPool_Close(pool, 0) == DPN_OK);
    CHECK(IDirectPlay8ThreadPool_Release(pool) == 0);
  }
  return DONE("dvoice");
}
