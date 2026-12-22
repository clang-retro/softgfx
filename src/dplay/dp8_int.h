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

#endif
