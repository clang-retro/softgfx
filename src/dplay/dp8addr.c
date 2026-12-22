/* dp8addr.c - the addresses of DirectPlay 8 (IDirectPlay8Address and
 * IDirectPlay8AddressIP).
 *
 * An address is a list of components and a block of user data. Each
 * component has a name, a type and a value. The service provider is
 * the GUID component "provider" and the device is the GUID component
 * "device". The URL form is
 *   x-directplay:/name=value;name=value#userdata
 * where a GUID value is %7B...%7D, a DWORD value is a decimal number
 * and the other characters that are not safe are %XX.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dp8_int.h"

/* The names of the components, as 8-bit strings. */
#define K_PROVIDER "provider"
#define K_DEVICE "device"
#define K_HOSTNAME "hostname"
#define K_PORT "port"

/* A component. The name is ASCII. A string value is WCHAR with its 0. */
typedef struct dp8_comp {
  char *name;
  DWORD type; /* DPNA_DATATYPE_, never STRING_ANSI */
  DWORD size;
  unsigned char *value;
} dp8_comp;

/* An address object. */
struct dp8_addr {
  IDirectPlay8Address iface;
  IDirectPlay8AddressIP iface_ip;
  ULONG ref;
  dp8_comp *comps;
  DWORD ncomps;
  unsigned char *user;
  DWORD nuser;
};

static const IDirectPlay8AddressVtbl addr_vtbl;
static const IDirectPlay8AddressIPVtbl addr_ip_vtbl;

/* ---- Wide strings ---- */

/* Gives the length of a WCHAR string. */
DWORD dp8_wlen(const WCHAR *s) {
  DWORD n = 0;
  while (s[n])
    n++;
  return n;
}

/* Gives a new 8-bit copy of a WCHAR string. A character above 255
 * becomes '?'. */
char *dp8_wtoa(const WCHAR *s) {
  DWORD i, n = dp8_wlen(s);
  char *a = (char *)malloc(n + 1);
  if (!a)
    return NULL;
  for (i = 0; i < n; i++)
    a[i] = s[i] > 255 ? '?' : (char)s[i];
  a[n] = 0;
  return a;
}

/* Gives a new WCHAR copy of an 8-bit string. */
WCHAR *dp8_atow(const char *s) {
  size_t i, n = strlen(s);
  WCHAR *w = (WCHAR *)malloc((n + 1) * sizeof(WCHAR));
  if (!w)
    return NULL;
  for (i = 0; i <= n; i++)
    w[i] = (WCHAR)(unsigned char)s[i];
  return w;
}

/* Gives 1 when two ASCII names are equal, without case. */
static int name_equal(const char *a, const char *b) {
  for (; *a && *b; a++, b++) {
    int x = *a >= 'A' && *a <= 'Z' ? *a + 32 : *a;
    int y = *b >= 'A' && *b <= 'Z' ? *b + 32 : *b;
    if (x != y)
      return 0;
  }
  return *a == *b;
}

/* ---- Components ---- */

/* Removes all the components and the user data. */
static void addr_clear(dp8_addr *a) {
  DWORD i;
  for (i = 0; i < a->ncomps; i++) {
    free(a->comps[i].name);
    free(a->comps[i].value);
  }
  free(a->comps);
  free(a->user);
  a->comps = NULL;
  a->ncomps = 0;
  a->user = NULL;
  a->nuser = 0;
}

/* Gives the component with the name, or NULL. */
static dp8_comp *addr_find(dp8_addr *a, const char *name) {
  DWORD i;
  for (i = 0; i < a->ncomps; i++)
    if (name_equal(a->comps[i].name, name))
      return &a->comps[i];
  return NULL;
}

/* Sets a component. An ANSI string becomes a WCHAR string. A new value
 * replaces the value of a component with the same name. */
static HRESULT addr_set(dp8_addr *a, const char *name, const void *value, DWORD size, DWORD type) {
  dp8_comp *c;
  unsigned char *v;
  DWORD i;
  if (type == DPNA_DATATYPE_STRING_ANSI) {
    const char *s = (const char *)value;
    WCHAR *w;
    if (!size || s[size - 1])
      return DPNERR_INVALIDPARAM;
    w = dp8_atow(s);
    if (!w)
      return DPNERR_OUTOFMEMORY;
    i = (DWORD)(dp8_wlen(w) + 1) * (DWORD)sizeof(WCHAR);
    c = addr_find(a, name);
    if (c) {
      free(c->value);
      c->value = (unsigned char *)w, c->size = i, c->type = DPNA_DATATYPE_STRING;
      return DPN_OK;
    }
    value = w;
    size = i;
    type = DPNA_DATATYPE_STRING;
    i = 1; /* the value is new memory */
  } else {
    if ((type == DPNA_DATATYPE_DWORD && size != sizeof(DWORD)) ||
        (type == DPNA_DATATYPE_GUID && size != sizeof(GUID)) ||
        (type == DPNA_DATATYPE_STRING && (size < sizeof(WCHAR) || size % sizeof(WCHAR) ||
                                          ((const WCHAR *)value)[size / sizeof(WCHAR) - 1])) ||
        type < DPNA_DATATYPE_STRING || type > DPNA_DATATYPE_BINARY)
      return DPNERR_INVALIDPARAM;
    i = 0;
  }
  if (i) {
    v = (unsigned char *)value;
  } else {
    v = (unsigned char *)malloc(size ? size : 1);
    if (!v)
      return DPNERR_OUTOFMEMORY;
    memcpy(v, value, size);
  }
  c = addr_find(a, name);
  if (!c) {
    dp8_comp *n = (dp8_comp *)realloc(a->comps, (a->ncomps + 1) * sizeof(*n));
    char *nm = (char *)malloc(strlen(name) + 1);
    if (!n || !nm) {
      if (n)
        a->comps = n;
      free(nm);
      free(v);
      return DPNERR_OUTOFMEMORY;
    }
    a->comps = n;
    c = &n[a->ncomps++];
    strcpy(nm, name);
    c->name = nm;
    c->value = NULL;
  }
  free(c->value);
  c->value = v;
  c->size = size;
  c->type = type;
  return DPN_OK;
}

/* Sets the user data. */
static HRESULT addr_set_user(dp8_addr *a, const void *data, DWORD size) {
  unsigned char *u = NULL;
  if (size) {
    u = (unsigned char *)malloc(size);
    if (!u)
      return DPNERR_OUTOFMEMORY;
    memcpy(u, data, size);
  }
  free(a->user);
  a->user = u;
  a->nuser = size;
  return DPN_OK;
}

/* Copies the components and the user data of src into a. */
static HRESULT addr_copy(dp8_addr *a, dp8_addr *src) {
  DWORD i;
  HRESULT hr = DPN_OK;
  if (a == src)
    return DPN_OK;
  addr_clear(a);
  for (i = 0; i < src->ncomps && hr == DPN_OK; i++)
    hr = addr_set(a, src->comps[i].name, src->comps[i].value, src->comps[i].size,
                  src->comps[i].type);
  if (hr == DPN_OK)
    hr = addr_set_user(a, src->user, src->nuser);
  return hr;
}

/* ---- URLs ---- */

/* A text that grows: 16-bit characters. */
typedef struct url_buf {
  WCHAR *p;
  DWORD n, cap;
  int err;
} url_buf;

/* Adds a character. */
static void url_putc(url_buf *b, unsigned c) {
  if (b->n + 1 >= b->cap) {
    DWORD cap = b->cap ? b->cap * 2 : 128;
    WCHAR *p = (WCHAR *)realloc(b->p, cap * sizeof(WCHAR));
    if (!p) {
      b->err = 1;
      return;
    }
    b->p = p;
    b->cap = cap;
  }
  b->p[b->n++] = (WCHAR)c;
  b->p[b->n] = 0;
}

/* Adds an ASCII string. */
static void url_puts(url_buf *b, const char *s) {
  while (*s)
    url_putc(b, (unsigned char)*s++);
}

/* Gives 1 when c can be in a URL without an escape. */
static int url_safe(unsigned c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
         c == '.' || c == '_' || c == '~' || c == ':' || c == '/' || c == '@' || c > 0xFF;
}

/* Adds the byte c as %XX. */
static void url_puthex(url_buf *b, unsigned c) {
  static const char hex[] = "0123456789ABCDEF";
  url_putc(b, '%');
  url_putc(b, (unsigned char)hex[(c >> 4) & 15]);
  url_putc(b, (unsigned char)hex[c & 15]);
}

/* Adds a character, with an escape when necessary. */
static void url_putesc(url_buf *b, unsigned c) {
  if (url_safe(c))
    url_putc(b, c);
  else
    url_puthex(b, c);
}

/* Adds a GUID in the form %7BXXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX%7D. */
static void url_putguid(url_buf *b, const GUID *g) {
  char s[40];
  sprintf(s, "%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X", (unsigned long)g->Data1,
          (unsigned)g->Data2, (unsigned)g->Data3, g->Data4[0], g->Data4[1], g->Data4[2],
          g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
  url_puts(b, "%7B");
  url_puts(b, s);
  url_puts(b, "%7D");
}

/* Makes the URL of a. */
static void addr_url(dp8_addr *a, url_buf *b) {
  DWORD i, k;
  url_puts(b, "x-directplay:/");
  for (i = 0; i < a->ncomps; i++) {
    const dp8_comp *c = &a->comps[i];
    if (i)
      url_putc(b, ';');
    url_puts(b, c->name);
    url_putc(b, '=');
    switch (c->type) {
    case DPNA_DATATYPE_GUID:
      url_putguid(b, (const GUID *)(const void *)c->value);
      break;
    case DPNA_DATATYPE_DWORD: {
      char s[16];
      DWORD v;
      memcpy(&v, c->value, sizeof(v));
      sprintf(s, "%lu", (unsigned long)v);
      url_puts(b, s);
      break;
    }
    case DPNA_DATATYPE_STRING: {
      const WCHAR *s = (const WCHAR *)(const void *)c->value;
      for (k = 0; s[k]; k++)
        url_putesc(b, s[k]);
      break;
    }
    default: /* binary: each byte with an escape */
      for (k = 0; k < c->size; k++)
        url_puthex(b, c->value[k]);
      break;
    }
  }
  if (a->nuser) {
    url_putc(b, '#');
    for (k = 0; k < a->nuser; k++)
      url_putesc(b, a->user[k]);
  }
}

/* Gives the value of a hex digit, or -1. */
static int hexval(unsigned c) {
  if (c >= '0' && c <= '9')
    return (int)(c - '0');
  if (c >= 'A' && c <= 'F')
    return (int)(c - 'A' + 10);
  if (c >= 'a' && c <= 'f')
    return (int)(c - 'a' + 10);
  return -1;
}

/* Removes the escapes of s[0..n) into out. Gives the length of out, or
 * -1 for a bad escape. */
static long url_unescape(const WCHAR *s, DWORD n, WCHAR *out) {
  DWORD i, k = 0;
  for (i = 0; i < n; i++) {
    if (s[i] == '%') {
      int h, l;
      if (i + 2 >= n)
        return -1;
      h = hexval(s[i + 1]);
      l = hexval(s[i + 2]);
      if (h < 0 || l < 0)
        return -1;
      out[k++] = (WCHAR)(h * 16 + l);
      i += 2;
    } else {
      out[k++] = s[i];
    }
  }
  out[k] = 0;
  return (long)k;
}

/* Reads a GUID from {XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}. Gives 1 on
 * success. */
int dp8_parse_guid(const WCHAR *s, DWORD n, GUID *g) {
  static const int pos[16] = {1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 29, 31, 33, 35};
  unsigned char b[16];
  int i;
  if (n != 38 || s[0] != '{' || s[37] != '}' || s[9] != '-' || s[14] != '-' || s[19] != '-' ||
      s[24] != '-')
    return 0;
  for (i = 0; i < 16; i++) {
    int h = hexval(s[pos[i]]), l = hexval(s[pos[i] + 1]);
    if (h < 0 || l < 0)
      return 0;
    b[i] = (unsigned char)(h * 16 + l);
  }
  g->Data1 = ((DWORD)b[0] << 24) | ((DWORD)b[1] << 16) | ((DWORD)b[2] << 8) | b[3];
  g->Data2 = (WORD)((b[4] << 8) | b[5]);
  g->Data3 = (WORD)((b[6] << 8) | b[7]);
  memcpy(g->Data4, b + 8, 8);
  return 1;
}

/* Gives 1 when s[0..n) is a decimal number that fits a DWORD. */
static int parse_dword(const WCHAR *s, DWORD n, DWORD *v) {
  DWORD i, x = 0;
  if (!n || n > 10)
    return 0;
  for (i = 0; i < n; i++) {
    if (s[i] < '0' || s[i] > '9')
      return 0;
    if (x > (0xFFFFFFFFUL - (DWORD)(s[i] - '0')) / 10)
      return 0;
    x = x * 10 + (DWORD)(s[i] - '0');
  }
  *v = x;
  return 1;
}

/* Reads a component name=value from s[0..n) into a. */
static HRESULT parse_comp(dp8_addr *a, const WCHAR *s, DWORD n) {
  DWORD eq, i;
  WCHAR *v;
  char name[64];
  long vn;
  GUID g;
  DWORD d;
  HRESULT hr;
  for (eq = 0; eq < n && s[eq] != '='; eq++)
    ;
  if (eq == 0 || eq >= n || eq >= sizeof(name))
    return DPNERR_INVALIDURL;
  for (i = 0; i < eq; i++) {
    if (!url_safe(s[i]) || s[i] > 127)
      return DPNERR_INVALIDURL;
    name[i] = (char)s[i];
  }
  name[eq] = 0;
  v = (WCHAR *)malloc((n - eq) * sizeof(WCHAR));
  if (!v)
    return DPNERR_OUTOFMEMORY;
  vn = url_unescape(s + eq + 1, n - eq - 1, v);
  if (vn < 0) {
    free(v);
    return DPNERR_INVALIDURL;
  }
  if (dp8_parse_guid(v, (DWORD)vn, &g))
    hr = addr_set(a, name, &g, sizeof(g), DPNA_DATATYPE_GUID);
  else if (parse_dword(s + eq + 1, n - eq - 1, &d))
    hr = addr_set(a, name, &d, sizeof(d), DPNA_DATATYPE_DWORD);
  else if (name_equal(name, K_PROVIDER) && vn == 2 && v[0] == 'I' && v[1] == 'P')
    hr = addr_set(a, name, &CLSID_DP8SP_TCPIP, sizeof(GUID), DPNA_DATATYPE_GUID);
  else
    hr = addr_set(a, name, v, (DWORD)(vn + 1) * (DWORD)sizeof(WCHAR), DPNA_DATATYPE_STRING);
  free(v);
  return hr;
}

/* Builds a from a URL. */
static HRESULT addr_parse(dp8_addr *a, const WCHAR *url) {
  static const char head[] = "x-directplay:/";
  DWORD i, n = dp8_wlen(url), start, end;
  HRESULT hr = DPN_OK;
  for (i = 0; head[i]; i++) {
    unsigned c = url[i] >= 'A' && url[i] <= 'Z' ? url[i] + 32U : url[i];
    if (i >= n || c != (unsigned char)head[i])
      return DPNERR_INVALIDURL;
  }
  addr_clear(a);
  for (end = i; end < n && url[end] != '#'; end++)
    ;
  start = i;
  while (start < end && hr == DPN_OK) {
    DWORD e = start;
    while (e < end && url[e] != ';')
      e++;
    if (e > start)
      hr = parse_comp(a, url + start, e - start);
    start = e + 1;
  }
  if (hr == DPN_OK && end < n) {
    WCHAR *u = (WCHAR *)malloc((n - end) * sizeof(WCHAR));
    long un;
    if (!u)
      return DPNERR_OUTOFMEMORY;
    un = url_unescape(url + end + 1, n - end - 1, u);
    if (un < 0) {
      hr = DPNERR_INVALIDURL;
    } else {
      unsigned char *bytes = (unsigned char *)malloc(un ? (size_t)un : 1);
      long k;
      if (!bytes) {
        free(u);
        return DPNERR_OUTOFMEMORY;
      }
      for (k = 0; k < un; k++)
        bytes[k] = (unsigned char)u[k];
      hr = addr_set_user(a, bytes, (DWORD)un);
      free(bytes);
    }
    free(u);
  }
  if (hr != DPN_OK)
    addr_clear(a);
  return hr;
}

/* ---- The object ---- */

static dp8_addr *addr_of(IDirectPlay8Address FAR *p) { return DP_CONTAINER(p, dp8_addr, iface); }
static dp8_addr *addr_of_ip(IDirectPlay8AddressIP FAR *p) {
  return DP_CONTAINER(p, dp8_addr, iface_ip);
}

/* Makes an address object with one reference. */
static dp8_addr *addr_new(void) {
  dp8_addr *a = (dp8_addr *)calloc(1, sizeof(*a));
  if (!a)
    return NULL;
  a->iface.lpVtbl = (void *)&addr_vtbl;       /* const in some headers only */
  a->iface_ip.lpVtbl = (void *)&addr_ip_vtbl; /* const in some headers only */
  a->ref = 1;
  return a;
}

/* QueryInterface. */
static HRESULT addr_qi(dp8_addr *a, REFIID iid, LPVOID FAR *out) {
  if (!out)
    return DPNERR_INVALIDPOINTER;
  if (dp_guid_equal(iid, &dp_iid_unknown) || dp_guid_equal(iid, &IID_IDirectPlay8Address))
    *out = &a->iface;
  else if (dp_guid_equal(iid, &IID_IDirectPlay8AddressIP))
    *out = &a->iface_ip;
  else {
    *out = NULL;
    return E_NOINTERFACE;
  }
  a->ref++;
  return S_OK;
}

/* Release. */
static ULONG addr_release(dp8_addr *a) {
  ULONG n = --a->ref;
  if (!n) {
    addr_clear(a);
    free(a);
  }
  return n;
}

/* Gives the URL of a in the buffer of the caller, as WCHAR or as 8-bit
 * characters. */
static HRESULT addr_get_url(dp8_addr *a, void *out, LPDWORD chars, int wide) {
  url_buf b;
  DWORD i;
  HRESULT hr = DPN_OK;
  if (!chars)
    return DPNERR_INVALIDPOINTER;
  memset(&b, 0, sizeof(b));
  addr_url(a, &b);
  if (b.err) {
    free(b.p);
    return DPNERR_OUTOFMEMORY;
  }
  if (!out || *chars < b.n + 1) {
    hr = DPNERR_BUFFERTOOSMALL;
  } else {
    for (i = 0; i <= b.n; i++) {
      if (wide)
        ((WCHAR *)out)[i] = b.p[i];
      else
        ((char *)out)[i] = b.p[i] > 255 ? '?' : (char)b.p[i];
    }
  }
  *chars = b.n + 1;
  free(b.p);
  return hr;
}

/* Gives the URL of a as a new WCHAR string (for the comparison). */
static WCHAR *addr_url_new(dp8_addr *a) {
  url_buf b;
  memset(&b, 0, sizeof(b));
  addr_url(a, &b);
  url_putc(&b, 0);
  if (b.err) {
    free(b.p);
    return NULL;
  }
  return b.p;
}

/* Gives a GUID component. */
static HRESULT addr_get_guid(dp8_addr *a, const char *name, GUID *g) {
  dp8_comp *c;
  if (!g)
    return DPNERR_INVALIDPOINTER;
  c = addr_find(a, name);
  if (!c)
    return DPNERR_DOESNOTEXIST;
  if (c->type != DPNA_DATATYPE_GUID)
    return DPNERR_INVALIDPARAM;
  memcpy(g, c->value, sizeof(*g));
  return DPN_OK;
}

/* Gives a value of a component in the buffer of the caller. */
static HRESULT comp_out(const dp8_comp *c, LPVOID value, LPDWORD size, LPDWORD type) {
  HRESULT hr = DPN_OK;
  if (!value || *size < c->size)
    hr = DPNERR_BUFFERTOOSMALL;
  else
    memcpy(value, c->value, c->size);
  *size = c->size;
  *type = c->type;
  return hr;
}

/* ---- IDirectPlay8Address ---- */

static HRESULT STDMETHODCALLTYPE a_QueryInterface(IDirectPlay8Address FAR *This, REFIID iid,
                                                  LPVOID FAR *out) {
  return addr_qi(addr_of(This), iid, out);
}
static ULONG STDMETHODCALLTYPE a_AddRef(IDirectPlay8Address FAR *This) {
  return ++addr_of(This)->ref;
}
static ULONG STDMETHODCALLTYPE a_Release(IDirectPlay8Address FAR *This) {
  return addr_release(addr_of(This));
}

/* BuildFromURLW. */
static HRESULT STDMETHODCALLTYPE a_BuildFromURLW(IDirectPlay8Address FAR *This, WCHAR FAR *url) {
  if (!url)
    return DPNERR_INVALIDPOINTER;
  return addr_parse(addr_of(This), url);
}

/* BuildFromURLA. */
static HRESULT STDMETHODCALLTYPE a_BuildFromURLA(IDirectPlay8Address FAR *This, CHAR FAR *url) {
  WCHAR *w;
  HRESULT hr;
  if (!url)
    return DPNERR_INVALIDPOINTER;
  w = dp8_atow(url);
  if (!w)
    return DPNERR_OUTOFMEMORY;
  hr = addr_parse(addr_of(This), w);
  free(w);
  return hr;
}

/* Duplicate. */
static HRESULT STDMETHODCALLTYPE a_Duplicate(IDirectPlay8Address FAR *This,
                                             PDIRECTPLAY8ADDRESS FAR *out) {
  dp8_addr *n;
  HRESULT hr;
  if (!out)
    return DPNERR_INVALIDPOINTER;
  n = addr_new();
  if (!n)
    return DPNERR_OUTOFMEMORY;
  hr = addr_copy(n, addr_of(This));
  if (hr != DPN_OK) {
    addr_release(n);
    return hr;
  }
  *out = &n->iface;
  return DPN_OK;
}

/* SetEqual. */
static HRESULT STDMETHODCALLTYPE a_SetEqual(IDirectPlay8Address FAR *This,
                                            PDIRECTPLAY8ADDRESS other) {
  if (!other)
    return DPNERR_INVALIDPOINTER;
  return addr_copy(addr_of(This), dp8_addr_of(other));
}

/* IsEqual: compares the URLs. */
static HRESULT STDMETHODCALLTYPE a_IsEqual(IDirectPlay8Address FAR *This,
                                           PDIRECTPLAY8ADDRESS other) {
  WCHAR *x, *y;
  HRESULT hr;
  if (!other)
    return DPNERR_INVALIDPOINTER;
  x = addr_url_new(addr_of(This));
  y = addr_url_new(dp8_addr_of(other));
  if (!x || !y)
    hr = DPNERR_OUTOFMEMORY;
  else if (dp8_wlen(x) == dp8_wlen(y) && !memcmp(x, y, dp8_wlen(x) * sizeof(WCHAR)))
    hr = DPNSUCCESS_EQUAL;
  else
    hr = DPNSUCCESS_NOTEQUAL;
  free(x);
  free(y);
  return hr;
}

/* Clear. */
static HRESULT STDMETHODCALLTYPE a_Clear(IDirectPlay8Address FAR *This) {
  addr_clear(addr_of(This));
  return DPN_OK;
}

/* GetURLW. */
static HRESULT STDMETHODCALLTYPE a_GetURLW(IDirectPlay8Address FAR *This, WCHAR FAR *url,
                                           LPDWORD chars) {
  return addr_get_url(addr_of(This), url, chars, 1);
}

/* GetURLA. */
static HRESULT STDMETHODCALLTYPE a_GetURLA(IDirectPlay8Address FAR *This, CHAR FAR *url,
                                           LPDWORD chars) {
  return addr_get_url(addr_of(This), url, chars, 0);
}

/* GetSP. */
static HRESULT STDMETHODCALLTYPE a_GetSP(IDirectPlay8Address FAR *This, GUID FAR *sp) {
  return addr_get_guid(addr_of(This), K_PROVIDER, sp);
}

/* GetUserData. */
static HRESULT STDMETHODCALLTYPE a_GetUserData(IDirectPlay8Address FAR *This, LPVOID data,
                                               LPDWORD size) {
  dp8_addr *a = addr_of(This);
  HRESULT hr = DPN_OK;
  if (!size)
    return DPNERR_INVALIDPOINTER;
  if (!a->nuser)
    return DPNERR_DOESNOTEXIST;
  if (!data || *size < a->nuser)
    hr = DPNERR_BUFFERTOOSMALL;
  else
    memcpy(data, a->user, a->nuser);
  *size = a->nuser;
  return hr;
}

/* SetSP. */
static HRESULT STDMETHODCALLTYPE a_SetSP(IDirectPlay8Address FAR *This, const GUID FAR *sp) {
  if (!sp)
    return DPNERR_INVALIDPOINTER;
  return addr_set(addr_of(This), K_PROVIDER, sp, sizeof(GUID), DPNA_DATATYPE_GUID);
}

/* SetUserData. */
static HRESULT STDMETHODCALLTYPE a_SetUserData(IDirectPlay8Address FAR *This, const void FAR *data,
                                               DWORD size) {
  if (size && !data)
    return DPNERR_INVALIDPOINTER;
  return addr_set_user(addr_of(This), data, size);
}

/* GetNumComponents. */
static HRESULT STDMETHODCALLTYPE a_GetNumComponents(IDirectPlay8Address FAR *This, LPDWORD count) {
  if (!count)
    return DPNERR_INVALIDPOINTER;
  *count = addr_of(This)->ncomps;
  return DPN_OK;
}

/* GetComponentByName. */
static HRESULT STDMETHODCALLTYPE a_GetComponentByName(IDirectPlay8Address FAR *This,
                                                      const WCHAR FAR *name, LPVOID value,
                                                      LPDWORD size, LPDWORD type) {
  dp8_comp *c;
  char *n;
  if (!name || !size || !type)
    return DPNERR_INVALIDPOINTER;
  n = dp8_wtoa(name);
  if (!n)
    return DPNERR_OUTOFMEMORY;
  c = addr_find(addr_of(This), n);
  free(n);
  if (!c)
    return DPNERR_DOESNOTEXIST;
  return comp_out(c, value, size, type);
}

/* GetComponentByIndex. */
static HRESULT STDMETHODCALLTYPE a_GetComponentByIndex(IDirectPlay8Address FAR *This, DWORD index,
                                                       WCHAR FAR *name, LPDWORD name_chars,
                                                       LPVOID value, LPDWORD size, LPDWORD type) {
  dp8_addr *a = addr_of(This);
  const dp8_comp *c;
  DWORD n, i;
  int small = 0;
  if (!name_chars || !size || !type)
    return DPNERR_INVALIDPOINTER;
  if (index >= a->ncomps)
    return DPNERR_DOESNOTEXIST;
  c = &a->comps[index];
  n = (DWORD)strlen(c->name) + 1;
  if (!name || *name_chars < n || !value || *size < c->size)
    small = 1;
  if (!small) {
    for (i = 0; i < n; i++)
      name[i] = (WCHAR)(unsigned char)c->name[i];
    memcpy(value, c->value, c->size);
  }
  *name_chars = n;
  *size = c->size;
  *type = c->type;
  return small ? DPNERR_BUFFERTOOSMALL : DPN_OK;
}

/* AddComponent. */
static HRESULT STDMETHODCALLTYPE a_AddComponent(IDirectPlay8Address FAR *This,
                                                const WCHAR FAR *name, const void FAR *value,
                                                DWORD size, DWORD type) {
  char *n;
  HRESULT hr;
  if (!name || (size && !value))
    return DPNERR_INVALIDPOINTER;
  n = dp8_wtoa(name);
  if (!n)
    return DPNERR_OUTOFMEMORY;
  hr = n[0] ? addr_set(addr_of(This), n, value, size, type) : DPNERR_INVALIDPARAM;
  free(n);
  return hr;
}

/* GetDevice. */
static HRESULT STDMETHODCALLTYPE a_GetDevice(IDirectPlay8Address FAR *This, GUID FAR *device) {
  return addr_get_guid(addr_of(This), K_DEVICE, device);
}

/* SetDevice. */
static HRESULT STDMETHODCALLTYPE a_SetDevice(IDirectPlay8Address FAR *This,
                                             const GUID FAR *device) {
  if (!device)
    return DPNERR_INVALIDPOINTER;
  return addr_set(addr_of(This), K_DEVICE, device, sizeof(GUID), DPNA_DATATYPE_GUID);
}

/* The state of BuildFromDirectPlay4Address. */
typedef struct dp4_state {
  dp8_addr *a;
  HRESULT hr;
} dp4_state;

/* Adds one element of a DirectPlay 4 address. */
static BOOL FAR PASCAL dp4_elem(REFGUID type, DWORD size, LPCVOID data, LPVOID ctx) {
  dp4_state *s = (dp4_state *)ctx;
  const GUID *t = type;
  if (dp_guid_equal(t, &DPAID_ServiceProvider) && size == sizeof(GUID)) {
    const GUID *sp = (const GUID *)data;
    if (dp_guid_equal(sp, &DPSPGUID_TCPIP))
      sp = &CLSID_DP8SP_TCPIP;
    s->hr = addr_set(s->a, K_PROVIDER, sp, sizeof(GUID), DPNA_DATATYPE_GUID);
  } else if (dp_guid_equal(t, &DPAID_INet) && size) {
    s->hr = addr_set(s->a, K_HOSTNAME, data, size, DPNA_DATATYPE_STRING_ANSI);
  } else if (dp_guid_equal(t, &DPAID_INetW) && size) {
    s->hr = addr_set(s->a, K_HOSTNAME, data, size, DPNA_DATATYPE_STRING);
  } else if (dp_guid_equal(t, &DPAID_INetPort) && size == sizeof(WORD)) {
    WORD w;
    DWORD port;
    memcpy(&w, data, sizeof(w));
    port = w;
    s->hr = addr_set(s->a, K_PORT, &port, sizeof(port), DPNA_DATATYPE_DWORD);
  }
  return s->hr == DPN_OK;
}

/* BuildFromDirectPlay4Address: the provider, DPAID_INet and
 * DPAID_INetPort. */
static HRESULT STDMETHODCALLTYPE a_BuildFromDirectPlay4Address(IDirectPlay8Address FAR *This,
                                                               LPVOID address, DWORD size) {
  dp4_state s;
  HRESULT hr;
  if (!address)
    return DPNERR_INVALIDPOINTER;
  s.a = addr_of(This);
  s.hr = DPN_OK;
  addr_clear(s.a);
  hr = dpl_enum_address(dp4_elem, address, size, &s);
  if (hr != DP_OK)
    return DPNERR_INVALIDPARAM;
  return s.hr;
}

static const IDirectPlay8AddressVtbl addr_vtbl = {
    a_QueryInterface,
    a_AddRef,
    a_Release,
    a_BuildFromURLW,
    a_BuildFromURLA,
    a_Duplicate,
    a_SetEqual,
    a_IsEqual,
    a_Clear,
    a_GetURLW,
    a_GetURLA,
    a_GetSP,
    a_GetUserData,
    a_SetSP,
    a_SetUserData,
    a_GetNumComponents,
    a_GetComponentByName,
    a_GetComponentByIndex,
    a_AddComponent,
    a_GetDevice,
    a_SetDevice,
    a_BuildFromDirectPlay4Address,
};

/* ---- IDirectPlay8AddressIP ---- */

static HRESULT STDMETHODCALLTYPE ip_QueryInterface(IDirectPlay8AddressIP FAR *This, REFIID iid,
                                                   LPVOID FAR *out) {
  return addr_qi(addr_of_ip(This), iid, out);
}
static ULONG STDMETHODCALLTYPE ip_AddRef(IDirectPlay8AddressIP FAR *This) {
  return ++addr_of_ip(This)->ref;
}
static ULONG STDMETHODCALLTYPE ip_Release(IDirectPlay8AddressIP FAR *This) {
  return addr_release(addr_of_ip(This));
}

/* Sets the TCP/IP provider, a host name (or none) and a port. */
static HRESULT ip_build(dp8_addr *a, const char *host, const GUID *device, USHORT port) {
  DWORD p = port;
  HRESULT hr;
  addr_clear(a);
  hr = addr_set(a, K_PROVIDER, &CLSID_DP8SP_TCPIP, sizeof(GUID), DPNA_DATATYPE_GUID);
  if (hr == DPN_OK && device)
    hr = addr_set(a, K_DEVICE, device, sizeof(GUID), DPNA_DATATYPE_GUID);
  if (hr == DPN_OK && host)
    hr = addr_set(a, K_HOSTNAME, host, (DWORD)strlen(host) + 1, DPNA_DATATYPE_STRING_ANSI);
  if (hr == DPN_OK)
    hr = addr_set(a, K_PORT, &p, sizeof(p), DPNA_DATATYPE_DWORD);
  return hr;
}

/* BuildFromSockAddr: a struct sockaddr_in (family 2, port and address
 * in network order). */
static HRESULT STDMETHODCALLTYPE ip_BuildFromSockAddr(IDirectPlay8AddressIP FAR *This,
                                                      const void FAR *sockaddr) {
  const unsigned char *s = (const unsigned char *)sockaddr;
  char host[16];
  if (!s)
    return DPNERR_INVALIDPOINTER;
  if (s[0] + s[1] * 256 != 2 && s[1] != 2) /* AF_INET (with or without sin_len) */
    return DPNERR_INVALIDPARAM;
  sprintf(host, "%u.%u.%u.%u", s[4], s[5], s[6], s[7]);
  return ip_build(addr_of_ip(This), host, NULL, (USHORT)((s[2] << 8) | s[3]));
}

/* BuildAddress. */
static HRESULT STDMETHODCALLTYPE ip_BuildAddress(IDirectPlay8AddressIP FAR *This,
                                                 const WCHAR FAR *host, USHORT port) {
  char *h;
  HRESULT hr;
  if (!host)
    return DPNERR_INVALIDPOINTER;
  h = dp8_wtoa(host);
  if (!h)
    return DPNERR_OUTOFMEMORY;
  hr = h[0] ? ip_build(addr_of_ip(This), h, NULL, port) : DPNERR_INVALIDPARAM;
  free(h);
  return hr;
}

/* BuildLocalAddress. */
static HRESULT STDMETHODCALLTYPE ip_BuildLocalAddress(IDirectPlay8AddressIP FAR *This,
                                                      const GUID FAR *device, USHORT port) {
  if (!device)
    return DPNERR_INVALIDPOINTER;
  return ip_build(addr_of_ip(This), NULL, device, port);
}

/* Gives the port component, or 0. */
static USHORT addr_port(dp8_addr *a) {
  dp8_comp *c = addr_find(a, K_PORT);
  DWORD p = 0;
  if (c && c->type == DPNA_DATATYPE_DWORD)
    memcpy(&p, c->value, sizeof(p));
  return (USHORT)p;
}

/* GetSockAddress: needs a dotted host name. */
static HRESULT STDMETHODCALLTYPE ip_GetSockAddress(IDirectPlay8AddressIP FAR *This,
                                                   void FAR *sockaddr, LPDWORD size) {
  dp8_addr *a = addr_of_ip(This);
  dp8_comp *c = addr_find(a, K_HOSTNAME);
  unsigned char s[16];
  unsigned b[4];
  char *h;
  USHORT port;
  if (!size)
    return DPNERR_INVALIDPOINTER;
  if (!c || c->type != DPNA_DATATYPE_STRING)
    return DPNERR_INCOMPLETEADDRESS;
  h = dp8_wtoa((const WCHAR *)(const void *)c->value);
  if (!h)
    return DPNERR_OUTOFMEMORY;
  if (sscanf(h, "%u.%u.%u.%u", &b[0], &b[1], &b[2], &b[3]) != 4 || b[0] > 255 || b[1] > 255 ||
      b[2] > 255 || b[3] > 255) {
    free(h);
    return DPNERR_ADDRESSING;
  }
  free(h);
  if (!sockaddr || *size < sizeof(s)) {
    *size = sizeof(s);
    return DPNERR_BUFFERTOOSMALL;
  }
  port = addr_port(a);
  memset(s, 0, sizeof(s));
  s[0] = 2; /* AF_INET in host order on little endian systems */
#if defined(__BIG_ENDIAN__) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
  s[0] = 0, s[1] = 2;
#endif
  s[2] = (unsigned char)(port >> 8);
  s[3] = (unsigned char)port;
  s[4] = (unsigned char)b[0], s[5] = (unsigned char)b[1];
  s[6] = (unsigned char)b[2], s[7] = (unsigned char)b[3];
  memcpy(sockaddr, s, sizeof(s));
  *size = sizeof(s);
  return DPN_OK;
}

/* GetLocalAddress. */
static HRESULT STDMETHODCALLTYPE ip_GetLocalAddress(IDirectPlay8AddressIP FAR *This,
                                                    GUID FAR *device, USHORT FAR *port) {
  dp8_addr *a = addr_of_ip(This);
  HRESULT hr;
  if (!device || !port)
    return DPNERR_INVALIDPOINTER;
  hr = addr_get_guid(a, K_DEVICE, device);
  if (hr != DPN_OK)
    return DPNERR_INCOMPLETEADDRESS;
  *port = addr_port(a);
  return DPN_OK;
}

/* GetAddress. */
static HRESULT STDMETHODCALLTYPE ip_GetAddress(IDirectPlay8AddressIP FAR *This, WCHAR FAR *host,
                                               LPDWORD chars, USHORT FAR *port) {
  dp8_addr *a = addr_of_ip(This);
  dp8_comp *c = addr_find(a, K_HOSTNAME);
  DWORD n;
  if (!chars || !port)
    return DPNERR_INVALIDPOINTER;
  if (!c || c->type != DPNA_DATATYPE_STRING)
    return DPNERR_INCOMPLETEADDRESS;
  n = c->size / (DWORD)sizeof(WCHAR);
  *port = addr_port(a);
  if (!host || *chars < n) {
    *chars = n;
    return DPNERR_BUFFERTOOSMALL;
  }
  memcpy(host, c->value, c->size);
  *chars = n;
  return DPN_OK;
}

static const IDirectPlay8AddressIPVtbl addr_ip_vtbl = {
    ip_QueryInterface,    ip_AddRef,          ip_Release,
    ip_BuildFromSockAddr, ip_BuildAddress,    ip_BuildLocalAddress,
    ip_GetSockAddress,    ip_GetLocalAddress, ip_GetAddress,
};

/* ---- Internal functions ---- */

dp8_addr *dp8_addr_of(IDirectPlay8Address FAR *p) { return addr_of(p); }

HRESULT dp8_addr_create(IDirectPlay8Address FAR **out) {
  dp8_addr *a = addr_new();
  if (!a)
    return DPNERR_OUTOFMEMORY;
  *out = &a->iface;
  return DPN_OK;
}

HRESULT dp8_addr_get_sp(IDirectPlay8Address FAR *p, GUID *sp) {
  return addr_get_guid(addr_of(p), K_PROVIDER, sp);
}

char *dp8_addr_host(IDirectPlay8Address FAR *p) {
  dp8_comp *c = addr_find(addr_of(p), K_HOSTNAME);
  if (!c || c->type != DPNA_DATATYPE_STRING)
    return NULL;
  return dp8_wtoa((const WCHAR *)(const void *)c->value);
}

DWORD dp8_addr_port(IDirectPlay8Address FAR *p) { return addr_port(addr_of(p)); }

HRESULT dp8_addr_set_host(IDirectPlay8Address FAR *p, const GUID *sp, const char *host,
                          DWORD port) {
  dp8_addr *a = addr_of(p);
  HRESULT hr = addr_set(a, K_PROVIDER, sp, sizeof(GUID), DPNA_DATATYPE_GUID);
  if (hr == DPN_OK && host)
    hr = addr_set(a, K_HOSTNAME, host, (DWORD)strlen(host) + 1, DPNA_DATATYPE_STRING_ANSI);
  if (hr == DPN_OK && port)
    hr = addr_set(a, K_PORT, &port, sizeof(port), DPNA_DATATYPE_DWORD);
  return hr;
}

/* Makes an address object (dpaddr.h). */
HRESULT WINAPI DirectPlay8AddressCreate(const GUID FAR *riid, LPVOID FAR *out, LPUNKNOWN outer) {
  dp8_addr *a;
  HRESULT hr;
  if (!out || !riid)
    return DPNERR_INVALIDPOINTER;
  *out = NULL;
  if (outer)
    return CLASS_E_NOAGGREGATION;
  a = addr_new();
  if (!a)
    return DPNERR_OUTOFMEMORY;
  hr = addr_qi(a, riid, out);
  addr_release(a);
  return hr;
}
