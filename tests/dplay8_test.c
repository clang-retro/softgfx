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

int main(void) {
  test_address();
  test_dp4_address();
  return DONE("dplay8");
}
