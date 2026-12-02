/* input.c - the input core. The back ends send the changes of the
 * keyboard, the mouse and the joysticks here. The core keeps the state
 * and sends each change to one listener (DirectInput).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <string.h>

#include "../sgfx_int.h"

static uint8_t keys[256];
static uint8_t mouse_buttons[8];
static sgfx_joy joys[SGFX_MAX_JOY];
static int joy_present[SGFX_MAX_JOY];
static sgfx_input_fn listener;
static void *listener_ctx;
static int users;

/* Sends a change to the listener. */
static void notify(int kind, int unit, int index, long value) {
  if (listener)
    listener(listener_ctx, kind, unit, index, value, sgfx_plat_ticks());
}

/* Starts the input devices of the back end. */
void sgfx_input_open(void) {
  if (users++ == 0)
    sgfx_plat_input_open();
}

/* Stops the input devices when the last user stops. */
void sgfx_input_close(void) {
  if (users > 0 && --users == 0)
    sgfx_plat_input_close();
}

/* Sets the function that receives the input changes. */
void sgfx_input_listen(sgfx_input_fn fn, void *ctx) {
  listener = fn;
  listener_ctx = ctx;
}

/* Reads the input devices of the back end. */
void sgfx_input_poll(sgfx_hwnd w) {
  sgfx_plat_input_poll(w);
}

/* Gives the state of the keys. */
const uint8_t *sgfx_input_keys(void) {
  return keys;
}

/* Gives the state of the mouse buttons. */
const uint8_t *sgfx_input_mouse_buttons(void) {
  return mouse_buttons;
}

/* Gives joystick j, or NULL. */
const sgfx_joy *sgfx_input_joy(int j) {
  if (j < 0 || j >= SGFX_MAX_JOY || !joy_present[j])
    return NULL;
  return &joys[j];
}

/* Sets all keys and buttons to up and removes the joysticks. */
void sgfx_input_reset(void) {
  memset(keys, 0, sizeof(keys));
  memset(mouse_buttons, 0, sizeof(mouse_buttons));
  memset(joys, 0, sizeof(joys));
  memset(joy_present, 0, sizeof(joy_present));
}

/* Changes the state of a key. A repeated down does nothing. */
void sgfx_input_key(int code, int down) {
  uint8_t v = (uint8_t)(down ? 0x80 : 0);
  if (code <= 0 || code > 255 || keys[code] == v)
    return;
  keys[code] = v;
  notify(SGFX_IN_KEY, 0, code, v);
}

/* Sends a movement of the mouse. */
void sgfx_input_mouse_move(long dx, long dy, long dz) {
  if (dx)
    notify(SGFX_IN_MOUSE_AXIS, 0, 0, dx);
  if (dy)
    notify(SGFX_IN_MOUSE_AXIS, 0, 1, dy);
  if (dz)
    notify(SGFX_IN_MOUSE_AXIS, 0, 2, dz);
}

/* Changes the state of a mouse button. */
void sgfx_input_mouse_button(int b, int down) {
  uint8_t v = (uint8_t)(down ? 0x80 : 0);
  if (b < 0 || b >= 8 || mouse_buttons[b] == v)
    return;
  mouse_buttons[b] = v;
  notify(SGFX_IN_MOUSE_BUTTON, 0, b, v);
}

/* Attaches joystick j. The axes are at the center and the POVs at the
 * center. */
void sgfx_input_joy_attach(int j, const char *name, int axes, int buttons, int povs) {
  sgfx_joy *jy;
  int i;
  if (j < 0 || j >= SGFX_MAX_JOY)
    return;
  jy = &joys[j];
  memset(jy, 0, sizeof(*jy));
  strncpy(jy->name, name, sizeof(jy->name) - 1);
  jy->axes = axes < SGFX_JOY_AXES ? axes : SGFX_JOY_AXES;
  jy->buttons = buttons < SGFX_JOY_BUTTONS ? buttons : SGFX_JOY_BUTTONS;
  jy->povs = povs < SGFX_JOY_POVS ? povs : SGFX_JOY_POVS;
  for (i = 0; i < SGFX_JOY_POVS; i++)
    jy->pov[i] = -1;
  joy_present[j] = 1;
}

/* Changes the position of a joystick axis. */
void sgfx_input_joy_axis(int j, int a, long v) {
  if (j < 0 || j >= SGFX_MAX_JOY || !joy_present[j] || a < 0 || a >= joys[j].axes)
    return;
  if (v < -32768)
    v = -32768;
  if (v > 32767)
    v = 32767;
  if (joys[j].axis[a] == v)
    return;
  joys[j].axis[a] = v;
  notify(SGFX_IN_JOY_AXIS, j, a, v);
}

/* Changes the state of a joystick button. */
void sgfx_input_joy_button(int j, int b, int down) {
  uint8_t v = (uint8_t)(down ? 0x80 : 0);
  if (j < 0 || j >= SGFX_MAX_JOY || !joy_present[j] || b < 0 || b >= joys[j].buttons)
    return;
  if (joys[j].button[b] == v)
    return;
  joys[j].button[b] = v;
  notify(SGFX_IN_JOY_BUTTON, j, b, v);
}

/* Changes the direction of a joystick POV. */
void sgfx_input_joy_pov(int j, int p, long v) {
  if (j < 0 || j >= SGFX_MAX_JOY || !joy_present[j] || p < 0 || p >= joys[j].povs)
    return;
  if (v < 0 || v >= 36000)
    v = -1;
  if (joys[j].pov[p] == v)
    return;
  joys[j].pov[p] = v;
  notify(SGFX_IN_JOY_POV, j, p, v);
}
