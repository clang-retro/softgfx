/* clock.c - the clocks of DirectMusic (IReferenceClock).
 *
 * The master clock is the system clock (sgfx_plat_ticks), in units of
 * 100 ns. The latency clock of a port gives the earliest time at which
 * the port can still play an event. The two clocks differ only in the
 * function that gives their time. Neither clock has advise requests.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

const GUID dm_iid_unknown = {0x00000000, 0x0000, 0x0000, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
const GUID dm_guid_null = {0, 0, 0, {0, 0, 0, 0, 0, 0, 0, 0}};

int dm_guid_equal(const GUID *a, const GUID *b) { return memcmp(a, b, sizeof(GUID)) == 0; }

REFERENCE_TIME dm_master_time(void) {
  /* The ticks are 32 bits: count the times that they wrap. */
  static unsigned long last, high;
  unsigned long t = sgfx_plat_ticks() & 0xFFFFFFFFUL;
  if (t < last)
    high++;
  last = t;
  return (REFERENCE_TIME)(((unsigned long long)high << 32) | t) * 10000;
}

#define CLOCK(p) DM_CONTAINER(p, dm_clock, iface)

static HRESULT STDMETHODCALLTYPE clk_QueryInterface(IReferenceClock FAR *This, REFIID iid,
                                                    LPVOID FAR *out) {
  if (!out)
    return E_POINTER;
  if (!dm_guid_equal(iid, &dm_iid_unknown) && !dm_guid_equal(iid, &IID_IReferenceClock)) {
    *out = NULL;
    return E_NOINTERFACE;
  }
  CLOCK(This)->ref++;
  *out = This;
  return S_OK;
}

static ULONG STDMETHODCALLTYPE clk_AddRef(IReferenceClock FAR *This) { return ++CLOCK(This)->ref; }

static ULONG STDMETHODCALLTYPE clk_Release(IReferenceClock FAR *This) {
  dm_clock *c = CLOCK(This);
  ULONG n = --c->ref;
  if (!n)
    free(c);
  return n;
}

static HRESULT STDMETHODCALLTYPE clk_GetTime(IReferenceClock FAR *This, REFERENCE_TIME FAR *t) {
  dm_clock *c = CLOCK(This);
  if (!t)
    return E_POINTER;
  dm_enter();
  *t = c->now(c);
  return dm_leave(S_OK);
}

static HRESULT STDMETHODCALLTYPE clk_AdviseTime(IReferenceClock FAR *This, REFERENCE_TIME base,
                                                REFERENCE_TIME stream, HANDLE event,
                                                DWORD FAR *cookie) {
  (void)This, (void)base, (void)stream, (void)event, (void)cookie;
  return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE clk_AdvisePeriodic(IReferenceClock FAR *This, REFERENCE_TIME start,
                                                    REFERENCE_TIME period, HANDLE sem,
                                                    DWORD FAR *cookie) {
  (void)This, (void)start, (void)period, (void)sem, (void)cookie;
  return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE clk_Unadvise(IReferenceClock FAR *This, DWORD cookie) {
  (void)This, (void)cookie;
  return S_FALSE;
}

static const IReferenceClockVtbl clock_vtbl = {
    clk_QueryInterface, clk_AddRef,         clk_Release,  clk_GetTime,
    clk_AdviseTime,     clk_AdvisePeriodic, clk_Unadvise,
};

dm_clock *dm_clock_new(REFERENCE_TIME (*now)(dm_clock *c), dm_port *port) {
  dm_clock *c = (dm_clock *)calloc(1, sizeof(*c));
  if (!c)
    return NULL;
  c->iface.lpVtbl = (void *)&clock_vtbl; /* const in some headers only */
  c->ref = 1;
  c->now = now;
  c->port = port;
  return c;
}
