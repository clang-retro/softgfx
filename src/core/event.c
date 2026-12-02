/* event.c - the event objects of sgfx_win.h (systems other than
 * Windows) and the idle functions of softgfx.
 *
 * An event is a flag. SetEvent and the end of a wait change the flag
 * with atomic operations, so that a thread (a sound thread) can signal
 * an event that the main thread waits for.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "../../include/sgfx_win.h"
#include "../sgfx_int.h"

#include <stdlib.h>

#if defined(__unix__) || defined(__APPLE__)
#include <time.h>
#endif

#define MAX_IDLE 4
static void (*idle_fns[MAX_IDLE])(void);

/* Adds an idle function. */
void sgfx_idle_add(void (*fn)(void)) {
  int i;
  for (i = 0; i < MAX_IDLE; i++)
    if (idle_fns[i] == fn)
      return;
  for (i = 0; i < MAX_IDLE; i++)
    if (!idle_fns[i]) {
      idle_fns[i] = fn;
      return;
    }
}

/* Removes an idle function. */
void sgfx_idle_remove(void (*fn)(void)) {
  int i;
  for (i = 0; i < MAX_IDLE; i++)
    if (idle_fns[i] == fn)
      idle_fns[i] = NULL;
}

/* Calls each idle function one time. */
void sgfx_idle(void) {
  int i;
  for (i = 0; i < MAX_IDLE; i++)
    if (idle_fns[i])
      idle_fns[i]();
}

#ifndef SGFX_WINDOWS

/* An event object. */
typedef struct sgfx_event {
  int magic;
  int manual;
  volatile int state;
} sgfx_event;

#define EVENT_MAGIC 0x45564E54

/* Gives the event of a handle, or NULL. */
static sgfx_event *event_of(HANDLE h) {
  sgfx_event *e = (sgfx_event *)h;
  return e && e->magic == EVENT_MAGIC ? e : NULL;
}

/* Makes an event. */
HANDLE WINAPI CreateEventA(LPVOID attrs, BOOL manual, BOOL initial, LPCSTR name) {
  sgfx_event *e;
  if (attrs || name)
    return NULL;
  e = (sgfx_event *)calloc(1, sizeof(*e));
  if (!e)
    return NULL;
  e->magic = EVENT_MAGIC;
  e->manual = manual != 0;
  e->state = initial != 0;
  return (HANDLE)e;
}

/* Sets an event to signaled. */
BOOL WINAPI SetEvent(HANDLE h) {
  sgfx_event *e = event_of(h);
  if (!e)
    return FALSE;
  __atomic_store_n(&e->state, 1, __ATOMIC_SEQ_CST);
  return TRUE;
}

/* Sets an event to not signaled. */
BOOL WINAPI ResetEvent(HANDLE h) {
  sgfx_event *e = event_of(h);
  if (!e)
    return FALSE;
  __atomic_store_n(&e->state, 0, __ATOMIC_SEQ_CST);
  return TRUE;
}

/* Gives 1 and ends the wait when the event is signaled. */
static int event_take(sgfx_event *e) {
  if (e->manual)
    return __atomic_load_n(&e->state, __ATOMIC_SEQ_CST) != 0;
  return __atomic_exchange_n(&e->state, 0, __ATOMIC_SEQ_CST) != 0;
}

/* Waits about one millisecond. */
static void short_sleep(void) {
#if defined(__unix__) || defined(__APPLE__)
  struct timespec ts;
  ts.tv_sec = 0;
  ts.tv_nsec = 1000000L;
  nanosleep(&ts, NULL);
#endif
}

/* Waits until the event is signaled or the time ends. */
DWORD WINAPI WaitForSingleObject(HANDLE h, DWORD ms) {
  sgfx_event *e = event_of(h);
  unsigned long start;
  if (!e)
    return WAIT_FAILED;
  start = sgfx_plat_ticks();
  for (;;) {
    if (event_take(e))
      return WAIT_OBJECT_0;
    if (ms != INFINITE && sgfx_plat_ticks() - start >= ms)
      return WAIT_TIMEOUT;
    sgfx_idle();
    if (event_take(e))
      return WAIT_OBJECT_0;
    short_sleep();
  }
}

/* Destroys an event. */
BOOL WINAPI CloseHandle(HANDLE h) {
  sgfx_event *e = event_of(h);
  if (!e)
    return FALSE;
  e->magic = 0;
  free(e);
  return TRUE;
}

#endif /* not Windows */
