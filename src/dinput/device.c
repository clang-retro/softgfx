/* device.c - IDirectInputDevice (1, 2, 7 and 8) of softgfx: the system
 * keyboard, the system mouse and the joysticks.
 *
 * The input core (src/core/input.c) sends each change to dev_listen.
 * An acquired device keeps its state and, when it has a buffer, adds an
 * item to the buffer for each change of an object in its data format.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dinput_int.h"

/* The IID of IUnknown: {00000000-0000-0000-C000-000000000046}. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* All the devices, for dev_listen. */
static di_device *devices;
static DWORD sequence;

/* Gives the device of its main interface. */
#define DEV(p) DI_CONTAINER(p, di_device, iface7)

/* The keys of the keyboard and their names. */
static const struct {
  unsigned char code;
  const char *name;
} key_names[] = {
    {DIK_ESCAPE, "Esc"},
    {DIK_1, "1"},
    {DIK_2, "2"},
    {DIK_3, "3"},
    {DIK_4, "4"},
    {DIK_5, "5"},
    {DIK_6, "6"},
    {DIK_7, "7"},
    {DIK_8, "8"},
    {DIK_9, "9"},
    {DIK_0, "0"},
    {DIK_MINUS, "-"},
    {DIK_EQUALS, "="},
    {DIK_BACK, "Backspace"},
    {DIK_TAB, "Tab"},
    {DIK_Q, "Q"},
    {DIK_W, "W"},
    {DIK_E, "E"},
    {DIK_R, "R"},
    {DIK_T, "T"},
    {DIK_Y, "Y"},
    {DIK_U, "U"},
    {DIK_I, "I"},
    {DIK_O, "O"},
    {DIK_P, "P"},
    {DIK_LBRACKET, "["},
    {DIK_RBRACKET, "]"},
    {DIK_RETURN, "Enter"},
    {DIK_LCONTROL, "Ctrl"},
    {DIK_A, "A"},
    {DIK_S, "S"},
    {DIK_D, "D"},
    {DIK_F, "F"},
    {DIK_G, "G"},
    {DIK_H, "H"},
    {DIK_J, "J"},
    {DIK_K, "K"},
    {DIK_L, "L"},
    {DIK_SEMICOLON, ";"},
    {DIK_APOSTROPHE, "'"},
    {DIK_GRAVE, "`"},
    {DIK_LSHIFT, "Shift"},
    {DIK_BACKSLASH, "\\"},
    {DIK_Z, "Z"},
    {DIK_X, "X"},
    {DIK_C, "C"},
    {DIK_V, "V"},
    {DIK_B, "B"},
    {DIK_N, "N"},
    {DIK_M, "M"},
    {DIK_COMMA, ","},
    {DIK_PERIOD, "."},
    {DIK_SLASH, "/"},
    {DIK_RSHIFT, "Right Shift"},
    {DIK_MULTIPLY, "Num *"},
    {DIK_LMENU, "Alt"},
    {DIK_SPACE, "Space"},
    {DIK_CAPITAL, "Caps Lock"},
    {DIK_F1, "F1"},
    {DIK_F2, "F2"},
    {DIK_F3, "F3"},
    {DIK_F4, "F4"},
    {DIK_F5, "F5"},
    {DIK_F6, "F6"},
    {DIK_F7, "F7"},
    {DIK_F8, "F8"},
    {DIK_F9, "F9"},
    {DIK_F10, "F10"},
    {DIK_NUMLOCK, "Num Lock"},
    {DIK_SCROLL, "Scroll Lock"},
    {DIK_NUMPAD7, "Num 7"},
    {DIK_NUMPAD8, "Num 8"},
    {DIK_NUMPAD9, "Num 9"},
    {DIK_SUBTRACT, "Num -"},
    {DIK_NUMPAD4, "Num 4"},
    {DIK_NUMPAD5, "Num 5"},
    {DIK_NUMPAD6, "Num 6"},
    {DIK_ADD, "Num +"},
    {DIK_NUMPAD1, "Num 1"},
    {DIK_NUMPAD2, "Num 2"},
    {DIK_NUMPAD3, "Num 3"},
    {DIK_NUMPAD0, "Num 0"},
    {DIK_DECIMAL, "Num Del"},
    {DIK_OEM_102, "\\ (102)"},
    {DIK_F11, "F11"},
    {DIK_F12, "F12"},
    {DIK_NUMPADENTER, "Num Enter"},
    {DIK_RCONTROL, "Right Ctrl"},
    {DIK_DIVIDE, "Num /"},
    {DIK_SYSRQ, "Prnt Scrn"},
    {DIK_RMENU, "Right Alt"},
    {DIK_PAUSE, "Pause"},
    {DIK_HOME, "Home"},
    {DIK_UP, "Up"},
    {DIK_PRIOR, "Page Up"},
    {DIK_LEFT, "Left"},
    {DIK_RIGHT, "Right"},
    {DIK_END, "End"},
    {DIK_DOWN, "Down"},
    {DIK_NEXT, "Page Down"},
    {DIK_INSERT, "Insert"},
    {DIK_DELETE, "Delete"},
    {DIK_LWIN, "Left Windows"},
    {DIK_RWIN, "Right Windows"},
    {DIK_APPS, "Application"},
};

/* The type GUIDs of the joystick axes, in the order of DIJOYSTATE. */
static const GUID *const joy_axis_guid[SGFX_JOY_AXES] = {
    &GUID_XAxis, &GUID_YAxis, &GUID_ZAxis, &GUID_RxAxis, &GUID_RyAxis, &GUID_RzAxis, &GUID_Slider,
    &GUID_Slider,
};
static const char *const joy_axis_name[SGFX_JOY_AXES] = {
    "X Axis", "Y Axis", "Z Axis", "X Rotation", "Y Rotation", "Z Rotation", "Slider", "Slider 2",
};

/* Writes the decimal value of n after prefix to out (at most 23
 * characters). */
static void numbered(char *out, const char *prefix, int n) {
  char digits[8];
  int i = 0, len = (int)strlen(prefix);
  if (len > 16)
    len = 16;
  memcpy(out, prefix, (size_t)len);
  do {
    digits[i++] = (char)('0' + n % 10);
    n /= 10;
  } while (n && i < 7);
  while (i)
    out[len++] = digits[--i];
  out[len] = 0;
}

/* Adds an object to a device. */
static void add_obj(di_device *d, const GUID *guid, DWORD type, DWORD native, int kind, int index,
                    const char *name) {
  di_obj *o = &d->objs[d->nobjs++];
  o->guid = guid;
  o->type = type;
  o->flags = d->type == DIDEVTYPE_JOYSTICK && (type & DIDFT_AXIS) ? DIDOI_ASPECTPOSITION : 0;
  o->native = native;
  o->kind = kind;
  o->index = index;
  strncpy(o->name, name, sizeof(o->name) - 1);
}

/* Makes the list of the objects of a device. Gives 0 when there is no
 * memory. */
static int make_objects(di_device *d) {
  int i;
  if (d->type == DIDEVTYPE_KEYBOARD) {
    int n = (int)(sizeof(key_names) / sizeof(key_names[0]));
    d->objs = (di_obj *)calloc((size_t)n, sizeof(di_obj));
    if (!d->objs)
      return 0;
    for (i = 0; i < n; i++)
      add_obj(d, &GUID_Key, DIDFT_PSHBUTTON | DIDFT_MAKEINSTANCE(key_names[i].code),
              key_names[i].code, SGFX_IN_KEY, key_names[i].code, key_names[i].name);
  } else if (d->type == DIDEVTYPE_MOUSE) {
    static const GUID *const axis[3] = {&GUID_XAxis, &GUID_YAxis, &GUID_ZAxis};
    static const char *const axis_name[3] = {"X Axis", "Y Axis", "Wheel"};
    d->objs = (di_obj *)calloc(3 + 8, sizeof(di_obj));
    if (!d->objs)
      return 0;
    for (i = 0; i < 3; i++)
      add_obj(d, axis[i], DIDFT_RELAXIS | DIDFT_MAKEINSTANCE(i), (DWORD)(i * 4), SGFX_IN_MOUSE_AXIS,
              i, axis_name[i]);
    for (i = 0; i < 8; i++) {
      char name[24];
      numbered(name, "Button ", i);
      add_obj(d, &GUID_Button, DIDFT_PSHBUTTON | DIDFT_MAKEINSTANCE(3 + i), (DWORD)(12 + i),
              SGFX_IN_MOUSE_BUTTON, i, name);
    }
  } else {
    const sgfx_joy *j = sgfx_input_joy(d->unit);
    if (!j)
      return 0;
    d->objs = (di_obj *)calloc((size_t)(j->axes + j->buttons + j->povs + 1), sizeof(di_obj));
    if (!d->objs)
      return 0;
    for (i = 0; i < j->axes; i++)
      add_obj(d, joy_axis_guid[i], DIDFT_ABSAXIS | DIDFT_MAKEINSTANCE(i), (DWORD)(i * 4),
              SGFX_IN_JOY_AXIS, i, joy_axis_name[i]);
    for (i = 0; i < j->buttons; i++) {
      char name[24];
      numbered(name, "Button ", i);
      add_obj(d, &GUID_Button, DIDFT_PSHBUTTON | DIDFT_MAKEINSTANCE(i), (DWORD)(48 + i),
              SGFX_IN_JOY_BUTTON, i, name);
    }
    for (i = 0; i < j->povs; i++) {
      char name[24];
      numbered(name, "POV ", i);
      add_obj(d, &GUID_POV, DIDFT_POV | DIDFT_MAKEINSTANCE(i), (DWORD)(32 + i * 4), SGFX_IN_JOY_POV,
              i, name);
    }
  }
  return 1;
}

/* Gives the object of a device that receives a change, or NULL. */
static di_obj *obj_for_change(di_device *d, int kind, int index) {
  int i;
  for (i = 0; i < d->nobjs; i++)
    if (d->objs[i].kind == kind && d->objs[i].index == index)
      return &d->objs[i];
  return NULL;
}

/* Gives the value of a joystick axis with the range, the dead zone and
 * the saturation of the device. raw is from -32768 to 32767. */
static LONG joy_scale(const di_device *d, int a, long raw) {
  const di_axis *ax = &d->axis[a];
  /* The full scale is 32768 below the center and 32767 above it. */
  long full = raw < 0 ? 32768L : 32767L;
  long mag = raw < 0 ? -raw : raw, dead, sat;
  double f, half = ((double)ax->max - (double)ax->min) / 2.0, center;
  if (d->calib == DIPROPCALIBRATIONMODE_RAW)
    return (LONG)raw;
  center = (double)ax->min + half;
  dead = (long)((double)full * (double)ax->dead / 10000.0);
  sat = (long)((double)full * (double)ax->sat / 10000.0);
  if (mag > full)
    mag = full;
  if (mag <= dead)
    f = 0.0;
  else if (mag >= sat || sat <= dead)
    f = 1.0;
  else
    f = (double)(mag - dead) / (double)(sat - dead);
  if (raw < 0)
    f = -f;
  f = center + f * half;
  return (LONG)(f < 0 ? f - 0.5 : f + 0.5);
}

/* Adds an item to the buffer of a device. */
static void buffer_add(di_device *d, DWORD ofs, DWORD data, unsigned long time, UINT_PTR app) {
  DIDEVICEOBJECTDATA *item;
  if (!d->buf_size)
    return;
  if (d->buf_count == d->buf_size) {
    /* The buffer is full: the oldest item is lost. */
    d->buf_head = (d->buf_head + 1) % d->buf_size;
    d->buf_count--;
    d->overflow = 1;
  }
  item = &d->buf[(d->buf_head + d->buf_count) % d->buf_size];
  item->dwOfs = ofs;
  item->dwData = data;
  item->dwTimeStamp = (DWORD)time;
  item->dwSequence = ++sequence;
  item->uAppData = app;
  d->buf_count++;
}

/* Signals the event of a device. */
static void signal_event(di_device *d) {
#if defined(_WIN32) || !defined(SGFX_WINDOWS)
  if (d->event)
    SetEvent(d->event);
#else
  (void)d;
#endif
}

/* Receives an input change from the input core and gives it to each
 * acquired device of its type. */
static void dev_listen(void *ctx, int kind, int unit, int index, long value, unsigned long time) {
  di_device *d;
  (void)ctx;
  for (d = devices; d; d = d->next) {
    di_obj *o;
    long ofs;
    DWORD data;
    int want;
    if (!d->acquired)
      continue;
    if (d->type == DIDEVTYPE_KEYBOARD)
      want = kind == SGFX_IN_KEY;
    else if (d->type == DIDEVTYPE_MOUSE)
      want = kind == SGFX_IN_MOUSE_AXIS || kind == SGFX_IN_MOUSE_BUTTON;
    else
      want = (kind == SGFX_IN_JOY_AXIS || kind == SGFX_IN_JOY_BUTTON || kind == SGFX_IN_JOY_POV) &&
             unit == d->unit;
    if (!want)
      continue;
    o = obj_for_change(d, kind, index);
    if (!o)
      continue;
    data = (DWORD)value;
    if (kind == SGFX_IN_MOUSE_AXIS) {
      d->mouse_pos[index] += value;
      d->mouse_acc[index] += value;
      if (d->abs_axes)
        data = (DWORD)d->mouse_pos[index];
    } else if (kind == SGFX_IN_JOY_AXIS) {
      data = (DWORD)joy_scale(d, index, value);
    } else if (kind == SGFX_IN_JOY_POV && value < 0) {
      data = 0xFFFFFFFFUL;
    }
    ofs = d->ofs ? d->ofs[o - d->objs] : -1;
    if (ofs < 0)
      continue;
    buffer_add(d, (DWORD)ofs, data, time, o->appdata);
    signal_event(d);
  }
}

/* Gives 1 when the two GUIDs are equal. */
int di_guid_equal(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Sets g to the instance GUID of joystick unit: GUID_Joystick with the
 * last byte changed. */
static void joy_guid(GUID *g, int unit) {
  *g = GUID_Joystick;
  g->Data4[7] = (BYTE)(0x10 + unit);
}

/* Gives the device type and the joystick number of an instance GUID. */
int di_device_of_guid(const GUID *g, int *unit) {
  int j;
  *unit = 0;
  if (di_guid_equal(g, &GUID_SysKeyboard) || di_guid_equal(g, &GUID_SysKeyboardEm) ||
      di_guid_equal(g, &GUID_SysKeyboardEm2))
    return DIDEVTYPE_KEYBOARD;
  if (di_guid_equal(g, &GUID_SysMouse) || di_guid_equal(g, &GUID_SysMouseEm) ||
      di_guid_equal(g, &GUID_SysMouseEm2))
    return DIDEVTYPE_MOUSE;
  if (di_guid_equal(g, &GUID_Joystick))
    return sgfx_input_joy(0) ? DIDEVTYPE_JOYSTICK : 0;
  for (j = 0; j < SGFX_MAX_JOY; j++) {
    GUID jg;
    joy_guid(&jg, j);
    if (di_guid_equal(g, &jg) && sgfx_input_joy(j)) {
      *unit = j;
      return DIDEVTYPE_JOYSTICK;
    }
  }
  return 0;
}

/* Gives the dwDevType value of a device type. */
static DWORD dev_type_value(int type, DWORD version) {
  if (version < 0x0500)
    return (DWORD)type;
  if (version >= 0x0800) {
    if (type == DIDEVTYPE_KEYBOARD)
      return DI8DEVTYPE_KEYBOARD | (DI8DEVTYPEKEYBOARD_PCENH << 8);
    if (type == DIDEVTYPE_MOUSE)
      return DI8DEVTYPE_MOUSE | (DI8DEVTYPEMOUSE_TRADITIONAL << 8);
    return DI8DEVTYPE_JOYSTICK | (DI8DEVTYPEJOYSTICK_STANDARD << 8);
  }
  if (type == DIDEVTYPE_KEYBOARD)
    return DIDEVTYPE_KEYBOARD | (DIDEVTYPEKEYBOARD_PCENH << 8);
  if (type == DIDEVTYPE_MOUSE)
    return DIDEVTYPE_MOUSE | (DIDEVTYPEMOUSE_TRADITIONAL << 8);
  return DIDEVTYPE_JOYSTICK | (DIDEVTYPEJOYSTICK_TRADITIONAL << 8);
}

/* Copies at most n - 1 characters of s to out. */
static void copy_name(CHAR *out, const char *s, size_t n) {
  size_t i;
  for (i = 0; i + 1 < n && s[i]; i++)
    out[i] = s[i];
  out[i] = 0;
}

/* Fills the description of a device. */
void di_device_info(int type, int unit, DWORD version, DIDEVICEINSTANCEA *out, DWORD size) {
  memset(out, 0, size);
  out->dwSize = size;
  out->dwDevType = dev_type_value(type, version);
  if (type == DIDEVTYPE_KEYBOARD) {
    out->guidInstance = GUID_SysKeyboard;
    out->guidProduct = GUID_SysKeyboard;
    copy_name(out->tszInstanceName, "Keyboard", MAX_PATH);
    copy_name(out->tszProductName, "Keyboard", MAX_PATH);
  } else if (type == DIDEVTYPE_MOUSE) {
    out->guidInstance = GUID_SysMouse;
    out->guidProduct = GUID_SysMouse;
    copy_name(out->tszInstanceName, "Mouse", MAX_PATH);
    copy_name(out->tszProductName, "Mouse", MAX_PATH);
  } else {
    const sgfx_joy *j = sgfx_input_joy(unit);
    joy_guid(&out->guidInstance, unit);
    out->guidProduct = GUID_Joystick;
    copy_name(out->tszInstanceName, j ? j->name : "Joystick", MAX_PATH);
    copy_name(out->tszProductName, j ? j->name : "Joystick", MAX_PATH);
  }
}

/* Gives the object that a property header or GetObjectInfo selects:
 * by offset in the data format (DIPH_BYOFFSET) or by its type and
 * instance (DIPH_BYID). Gives NULL when there is no such object. */
di_obj *di_device_find_obj(di_device *d, DWORD obj, DWORD how) {
  int i;
  for (i = 0; i < d->nobjs; i++) {
    di_obj *o = &d->objs[i];
    if (how == DIPH_BYOFFSET) {
      if (d->ofs && d->ofs[i] >= 0 && (DWORD)d->ofs[i] == obj)
        return o;
    } else if (how == DIPH_BYID) {
      if (DIDFT_GETINSTANCE(o->type) == DIDFT_GETINSTANCE(obj) &&
          (DIDFT_GETTYPE(o->type) & DIDFT_GETTYPE(obj)))
        return o;
    }
  }
  return NULL;
}

/* Fills the description of an object. size is the dwSize of out. */
static void obj_info(di_device *d, di_obj *o, DIDEVICEOBJECTINSTANCEA *out, DWORD size) {
  long ofs = d->ofs ? d->ofs[o - d->objs] : -1;
  memset(out, 0, size);
  out->dwSize = size;
  out->guidType = *o->guid;
  out->dwOfs = d->has_format ? (ofs >= 0 ? (DWORD)ofs : 0) : o->native;
  out->dwType = o->type;
  out->dwFlags = o->flags;
  copy_name(out->tszName, o->name, MAX_PATH);
}

/* Gives the device of a joystick, keyboard or mouse for the interface
 * pointer of IUnknown and the device interfaces. A device of
 * DirectInput 8 gives only IDirectInputDevice8; the other devices give
 * the interfaces 1, 2 and 7. */
static HRESULT STDMETHODCALLTYPE dev_QueryInterface(IDirectInputDevice7A FAR *This, REFIID riid,
                                                    LPVOID FAR *ppv) {
  di_device *d = DEV(This);
  const GUID *g = (const GUID *)riid;
  if (!ppv)
    return E_POINTER;
  if (d->di->version >= 0x0800) {
    if (di_guid_equal(g, &iid_unknown) || di_guid_equal(g, &IID_IDirectInputDevice8A))
      *ppv = &d->iface8;
    else {
      *ppv = NULL;
      return E_NOINTERFACE;
    }
  } else if (di_guid_equal(g, &iid_unknown) || di_guid_equal(g, &IID_IDirectInputDeviceA))
    *ppv = &d->iface1;
  else if (di_guid_equal(g, &IID_IDirectInputDevice2A))
    *ppv = &d->iface2;
  else if (di_guid_equal(g, &IID_IDirectInputDevice7A))
    *ppv = &d->iface7;
  else {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  d->ref++;
  return DI_OK;
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE dev_AddRef(IDirectInputDevice7A FAR *This) {
  return ++DEV(This)->ref;
}

/* Removes a reference. Frees the device after the last one. */
static ULONG STDMETHODCALLTYPE dev_Release(IDirectInputDevice7A FAR *This) {
  di_device *d = DEV(This), **pp;
  ULONG r = --d->ref;
  if (r)
    return r;
  for (pp = &devices; *pp; pp = &(*pp)->next)
    if (*pp == d) {
      *pp = d->next;
      break;
    }
  free(d->objs);
  free(d->ofs);
  free(d->buf);
  di_object_release(d->di);
  free(d);
  return 0;
}

/* Gives the capabilities of the device. */
static HRESULT STDMETHODCALLTYPE dev_GetCapabilities(IDirectInputDevice7A FAR *This,
                                                     LPDIDEVCAPS caps) {
  di_device *d = DEV(This);
  int i;
  DWORD size;
  if (!caps)
    return DIERR_INVALIDPARAM;
  size = caps->dwSize;
  if (size != sizeof(DIDEVCAPS_DX3) && size != sizeof(DIDEVCAPS))
    return DIERR_INVALIDPARAM;
  memset(caps, 0, size);
  caps->dwSize = size;
  caps->dwFlags = DIDC_ATTACHED;
  if (d->type == DIDEVTYPE_JOYSTICK)
    caps->dwFlags |= DIDC_POLLEDDEVICE | DIDC_POLLEDDATAFORMAT;
  caps->dwDevType = dev_type_value(d->type, d->di->version);
  for (i = 0; i < d->nobjs; i++) {
    DWORD t = d->objs[i].type;
    if (t & DIDFT_AXIS)
      caps->dwAxes++;
    else if (t & DIDFT_BUTTON)
      caps->dwButtons++;
    else if (t & DIDFT_POV)
      caps->dwPOVs++;
  }
  return DI_OK;
}

/* Calls cb for each object of the device whose type is in flags. */
static HRESULT STDMETHODCALLTYPE dev_EnumObjects(IDirectInputDevice7A FAR *This,
                                                 LPDIENUMDEVICEOBJECTSCALLBACKA cb, LPVOID ctx,
                                                 DWORD flags) {
  di_device *d = DEV(This);
  DWORD size = d->di->version < 0x0500 ? sizeof(DIDEVICEOBJECTINSTANCE_DX3A)
                                       : sizeof(DIDEVICEOBJECTINSTANCEA);
  DWORD want = DIDFT_GETTYPE(flags);
  int i;
  if (!cb)
    return DIERR_INVALIDPARAM;
  for (i = 0; i < d->nobjs; i++) {
    DIDEVICEOBJECTINSTANCEA info;
    if (want && !(DIDFT_GETTYPE(d->objs[i].type) & want))
      continue;
    obj_info(d, &d->objs[i], &info, size);
    if (cb(&info, ctx) == DIENUM_STOP)
      break;
  }
  return DI_OK;
}

/* Gives the number of a property GUID (1 to 10), or 0 for a real
 * GUID. */
static unsigned prop_id(REFGUID g) {
  uintptr_t v = (uintptr_t)(const void *)g;
  return v > 0 && v <= 0xFFFF ? (unsigned)v : 0;
}

/* Checks a property header: its sizes, and its object. Gives the
 * object in *obj (NULL for the device). */
static HRESULT check_header(di_device *d, LPCDIPROPHEADER h, DWORD size, di_obj **obj) {
  if (!h || h->dwHeaderSize != sizeof(DIPROPHEADER) || h->dwSize != size)
    return DIERR_INVALIDPARAM;
  *obj = NULL;
  if (h->dwHow == DIPH_DEVICE) {
    if (h->dwObj != 0)
      return DIERR_INVALIDPARAM;
    return DI_OK;
  }
  if (h->dwHow != DIPH_BYOFFSET && h->dwHow != DIPH_BYID)
    return DIERR_INVALIDPARAM;
  *obj = di_device_find_obj(d, h->dwObj, h->dwHow);
  return *obj ? DI_OK : DIERR_OBJECTNOTFOUND;
}

/* Gives the joystick axis number of an object, or -1. */
static int joy_axis_of(di_device *d, di_obj *o) {
  if (d->type != DIDEVTYPE_JOYSTICK || !o || o->kind != SGFX_IN_JOY_AXIS)
    return -1;
  return o->index;
}

/* Gives a property of the device or of one of its objects. */
static HRESULT STDMETHODCALLTYPE dev_GetProperty(IDirectInputDevice7A FAR *This, REFGUID prop,
                                                 LPDIPROPHEADER h) {
  di_device *d = DEV(This);
  di_obj *o;
  HRESULT hr;
  int a;
  switch (prop_id(prop)) {
  case 1: /* DIPROP_BUFFERSIZE */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    if (o)
      return DIERR_UNSUPPORTED;
    ((LPDIPROPDWORD)h)->dwData = d->buf_size;
    return DI_OK;
  case 2: /* DIPROP_AXISMODE */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    ((LPDIPROPDWORD)h)->dwData =
        d->type == DIDEVTYPE_MOUSE && !d->abs_axes ? DIPROPAXISMODE_REL : DIPROPAXISMODE_ABS;
    return DI_OK;
  case 3: /* DIPROP_GRANULARITY */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    if (!o || !(o->type & DIDFT_AXIS))
      return DIERR_UNSUPPORTED;
    ((LPDIPROPDWORD)h)->dwData = d->type == DIDEVTYPE_MOUSE && o->index == 2 ? 120 : 1;
    return DI_OK;
  case 4: /* DIPROP_RANGE */
    if ((hr = check_header(d, h, sizeof(DIPROPRANGE), &o)) != DI_OK)
      return hr;
    if (d->type != DIDEVTYPE_JOYSTICK)
      return DIERR_UNSUPPORTED;
    a = o ? joy_axis_of(d, o) : 0;
    if (a < 0)
      return DIERR_UNSUPPORTED;
    ((LPDIPROPRANGE)h)->lMin = d->axis[a].min;
    ((LPDIPROPRANGE)h)->lMax = d->axis[a].max;
    return DI_OK;
  case 5: /* DIPROP_DEADZONE */
  case 6: /* DIPROP_SATURATION */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    if (d->type != DIDEVTYPE_JOYSTICK)
      return DIERR_UNSUPPORTED;
    a = o ? joy_axis_of(d, o) : 0;
    if (a < 0)
      return DIERR_UNSUPPORTED;
    ((LPDIPROPDWORD)h)->dwData = prop_id(prop) == 5 ? d->axis[a].dead : d->axis[a].sat;
    return DI_OK;
  case 10: /* DIPROP_CALIBRATIONMODE */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    ((LPDIPROPDWORD)h)->dwData = d->calib;
    return DI_OK;
  case 15: /* DIPROP_JOYSTICKID */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    if (o || d->type != DIDEVTYPE_JOYSTICK)
      return DIERR_UNSUPPORTED;
    ((LPDIPROPDWORD)h)->dwData = (DWORD)d->unit;
    return DI_OK;
  case 22: /* DIPROP_APPDATA */
    if ((hr = check_header(d, h, sizeof(DIPROPPOINTER), &o)) != DI_OK)
      return hr;
    if (!o)
      return DIERR_INVALIDPARAM;
    ((LPDIPROPPOINTER)h)->uData = o->appdata;
    return DI_OK;
  default:
    return DIERR_UNSUPPORTED;
  }
}

/* Changes a property of the device or of one of its objects. */
static HRESULT STDMETHODCALLTYPE dev_SetProperty(IDirectInputDevice7A FAR *This, REFGUID prop,
                                                 LPCDIPROPHEADER h) {
  di_device *d = DEV(This);
  di_obj *o;
  HRESULT hr;
  int a, first, last;
  DWORD v;
  switch (prop_id(prop)) {
  case 1: /* DIPROP_BUFFERSIZE */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    if (o)
      return DIERR_INVALIDPARAM;
    return di_device_set_buffer(d, ((LPCDIPROPDWORD)h)->dwData);
  case 2: /* DIPROP_AXISMODE */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    if (o)
      return DIERR_INVALIDPARAM;
    if (d->acquired)
      return DIERR_ACQUIRED;
    v = ((LPCDIPROPDWORD)h)->dwData;
    if (v != DIPROPAXISMODE_ABS && v != DIPROPAXISMODE_REL)
      return DIERR_INVALIDPARAM;
    if (d->type != DIDEVTYPE_MOUSE)
      return v == DIPROPAXISMODE_ABS ? DI_OK : DIERR_UNSUPPORTED;
    d->abs_axes = v == DIPROPAXISMODE_ABS;
    return DI_OK;
  case 4: /* DIPROP_RANGE */
  case 5: /* DIPROP_DEADZONE */
  case 6: /* DIPROP_SATURATION */
    if ((hr = check_header(d, h, prop_id(prop) == 4 ? sizeof(DIPROPRANGE) : sizeof(DIPROPDWORD),
                           &o)) != DI_OK)
      return hr;
    if (d->type != DIDEVTYPE_JOYSTICK)
      return DIERR_UNSUPPORTED;
    if (o) {
      first = last = joy_axis_of(d, o);
      if (first < 0)
        return DIERR_UNSUPPORTED;
    } else {
      first = 0;
      last = SGFX_JOY_AXES - 1;
    }
    if (prop_id(prop) == 4) {
      LPCDIPROPRANGE r = (LPCDIPROPRANGE)h;
      if (d->acquired)
        return DIERR_ACQUIRED;
      if (r->lMin >= r->lMax)
        return DIERR_INVALIDPARAM;
      for (a = first; a <= last; a++) {
        d->axis[a].min = r->lMin;
        d->axis[a].max = r->lMax;
      }
      return DI_OK;
    }
    v = ((LPCDIPROPDWORD)h)->dwData;
    if (v > 10000)
      return DIERR_INVALIDPARAM;
    for (a = first; a <= last; a++) {
      if (prop_id(prop) == 5)
        d->axis[a].dead = v;
      else
        d->axis[a].sat = v;
    }
    return DI_OK;
  case 10: /* DIPROP_CALIBRATIONMODE */
    if ((hr = check_header(d, h, sizeof(DIPROPDWORD), &o)) != DI_OK)
      return hr;
    v = ((LPCDIPROPDWORD)h)->dwData;
    if (v != DIPROPCALIBRATIONMODE_COOKED && v != DIPROPCALIBRATIONMODE_RAW)
      return DIERR_INVALIDPARAM;
    if (d->type != DIDEVTYPE_JOYSTICK)
      return DIERR_UNSUPPORTED;
    d->calib = v;
    return DI_OK;
  case 22: /* DIPROP_APPDATA */
    if ((hr = check_header(d, h, sizeof(DIPROPPOINTER), &o)) != DI_OK)
      return hr;
    if (!o)
      return DIERR_INVALIDPARAM;
    o->appdata = ((LPCDIPROPPOINTER)h)->uData;
    return DI_OK;
  case 3:  /* DIPROP_GRANULARITY: read only */
  case 15: /* DIPROP_JOYSTICKID: read only */
    return DIERR_READONLY;
  default:
    return DIERR_UNSUPPORTED;
  }
}

/* Sets the number of items of the buffer of the device (at most
 * 65536). 0 removes the buffer. */
HRESULT di_device_set_buffer(di_device *d, DWORD items) {
  if (d->acquired)
    return DIERR_ACQUIRED;
  if (items > 65536)
    items = 65536;
  free(d->buf);
  d->buf = NULL;
  d->buf_size = d->buf_head = d->buf_count = 0;
  d->overflow = 0;
  if (items) {
    d->buf = (DIDEVICEOBJECTDATA *)calloc(items, sizeof(DIDEVICEOBJECTDATA));
    if (!d->buf)
      return DIERR_OUTOFMEMORY;
    d->buf_size = items;
  }
  return DI_OK;
}

/* Starts the input of the device. */
static HRESULT STDMETHODCALLTYPE dev_Acquire(IDirectInputDevice7A FAR *This) {
  di_device *d = DEV(This), *o;
  if (!d->has_format)
    return DIERR_INVALIDPARAM;
  if (d->acquired)
    return DI_NOEFFECT;
  /* Only one device of a type can be acquired with the exclusive
   * level. */
  for (o = devices; o; o = o->next)
    if (o != d && o->acquired && o->type == d->type && o->unit == d->unit &&
        ((o->coop | d->coop) & DISCL_EXCLUSIVE) && (o->coop & DISCL_EXCLUSIVE))
      return DIERR_OTHERAPPHASPRIO;
  sgfx_input_poll(d->hwnd);
  d->acquired = 1;
  d->mouse_acc[0] = d->mouse_acc[1] = d->mouse_acc[2] = 0;
  return DI_OK;
}

/* Stops the input of the device. */
static HRESULT STDMETHODCALLTYPE dev_Unacquire(IDirectInputDevice7A FAR *This) {
  di_device *d = DEV(This);
  if (!d->acquired)
    return DI_NOEFFECT;
  d->acquired = 0;
  return DI_OK;
}

/* Writes the value v of size bytes at offset ofs of out. */
static void put_value(BYTE *out, long ofs, DWORD v, int size) {
  if (size == 1)
    out[ofs] = (BYTE)v;
  else
    memcpy(out + ofs, &v, 4);
}

/* Gives the current state of the device in the layout of its data
 * format. */
static HRESULT STDMETHODCALLTYPE dev_GetDeviceState(IDirectInputDevice7A FAR *This, DWORD size,
                                                    LPVOID data) {
  di_device *d = DEV(This);
  BYTE *out = (BYTE *)data;
  const uint8_t *keys, *mb;
  const sgfx_joy *j = NULL;
  int i;
  if (!data)
    return DIERR_INVALIDPARAM;
  if (!d->acquired)
    return DIERR_NOTACQUIRED;
  if (size != d->data_size)
    return DIERR_INVALIDPARAM;
  sgfx_input_poll(d->hwnd);
  keys = sgfx_input_keys();
  mb = sgfx_input_mouse_buttons();
  if (d->type == DIDEVTYPE_JOYSTICK) {
    j = sgfx_input_joy(d->unit);
    if (!j)
      return DIERR_INPUTLOST;
  }
  memset(out, 0, size);
  for (i = 0; i < d->nobjs; i++) {
    di_obj *o = &d->objs[i];
    long ofs = d->ofs[i];
    if (ofs < 0)
      continue;
    switch (o->kind) {
    case SGFX_IN_KEY:
      put_value(out, ofs, keys[o->index], 1);
      break;
    case SGFX_IN_MOUSE_BUTTON:
      put_value(out, ofs, mb[o->index], 1);
      break;
    case SGFX_IN_MOUSE_AXIS:
      put_value(out, ofs, (DWORD)(d->abs_axes ? d->mouse_pos[o->index] : d->mouse_acc[o->index]),
                4);
      break;
    case SGFX_IN_JOY_AXIS:
      put_value(out, ofs, (DWORD)joy_scale(d, o->index, j->axis[o->index]), 4);
      break;
    case SGFX_IN_JOY_BUTTON:
      put_value(out, ofs, j->button[o->index], 1);
      break;
    case SGFX_IN_JOY_POV:
      put_value(out, ofs, j->pov[o->index] < 0 ? 0xFFFFFFFFUL : (DWORD)j->pov[o->index], 4);
      break;
    }
  }
  /* The POVs of the format with no object are at the center. */
  for (i = 0; i < d->npov_fill; i++)
    put_value(out, d->pov_fill[i], 0xFFFFFFFFUL, 4);
  d->mouse_acc[0] = d->mouse_acc[1] = d->mouse_acc[2] = 0;
  return DI_OK;
}

/* Gives the items of the buffer of the device. With rgdod NULL and
 * *count INFINITE, it removes all the items. With DIGDD_PEEK, the
 * items stay in the buffer. item_size is the size of the DirectX 3
 * item, or of the DirectX 8 item that also has uAppData. */
static HRESULT STDMETHODCALLTYPE dev_GetDeviceData(IDirectInputDevice7A FAR *This, DWORD item_size,
                                                   LPDIDEVICEOBJECTDATA rgdod, LPDWORD count,
                                                   DWORD flags) {
  di_device *d = DEV(This);
  DWORD n, i;
  HRESULT hr;
  if (!count || (rgdod && item_size != sizeof(DIDEVICEOBJECTDATA_DX3) &&
                 item_size != sizeof(DIDEVICEOBJECTDATA)))
    return DIERR_INVALIDPARAM;
  if (flags & ~(DWORD)DIGDD_PEEK)
    return DIERR_INVALIDPARAM;
  if (!d->buf_size)
    return DIERR_NOTBUFFERED;
  if (!d->acquired)
    return DIERR_NOTACQUIRED;
  sgfx_input_poll(d->hwnd);
  n = *count < d->buf_count ? *count : d->buf_count;
  for (i = 0; rgdod && i < n; i++)
    memcpy((char *)rgdod + i * item_size, &d->buf[(d->buf_head + i) % d->buf_size], item_size);
  if (!(flags & DIGDD_PEEK)) {
    d->buf_head = (d->buf_head + n) % d->buf_size;
    d->buf_count -= n;
  }
  *count = n;
  hr = d->overflow ? DI_BUFFEROVERFLOW : DI_OK;
  if (!(flags & DIGDD_PEEK))
    d->overflow = 0;
  return hr;
}

/* Gives 1 when the device object o can take the object f of a data
 * format. */
static int format_match(const di_obj *o, const DIOBJECTDATAFORMAT *f) {
  DWORD want = DIDFT_GETTYPE(f->dwType);
  WORD inst = DIDFT_GETINSTANCE(f->dwType);
  if (f->pguid && !di_guid_equal(f->pguid, o->guid))
    return 0;
  if (want && !(DIDFT_GETTYPE(o->type) & want))
    return 0;
  if (inst != 0xFFFF && inst != DIDFT_GETINSTANCE(o->type))
    return 0;
  /* The objects of softgfx give positions only. */
  if ((f->dwFlags & DIDOI_ASPECTMASK) && (f->dwFlags & DIDOI_ASPECTMASK) != DIDOI_ASPECTPOSITION)
    return 0;
  return 1;
}

/* Sets the data format of the device: the layout of the state that
 * GetDeviceState gives and the offsets of the buffered items. */
static HRESULT STDMETHODCALLTYPE dev_SetDataFormat(IDirectInputDevice7A FAR *This,
                                                   LPCDIDATAFORMAT df) {
  return di_device_set_format(DEV(This), df);
}

/* Sets the data format of the device. */
HRESULT di_device_set_format(di_device *d, LPCDIDATAFORMAT df) {
  long *ofs, pov[8] = {0};
  DWORD k;
  int i, npov = 0;
  if (!df || df->dwSize != sizeof(DIDATAFORMAT) || df->dwObjSize != sizeof(DIOBJECTDATAFORMAT))
    return DIERR_INVALIDPARAM;
  if (d->acquired)
    return DIERR_ACQUIRED;
  if (df->dwDataSize & 3 || (df->dwNumObjs && !df->rgodf))
    return DIERR_INVALIDPARAM;
  ofs = (long *)malloc(sizeof(long) * (size_t)(d->nobjs ? d->nobjs : 1));
  if (!ofs)
    return DIERR_OUTOFMEMORY;
  for (i = 0; i < d->nobjs; i++)
    ofs[i] = -1;
  for (k = 0; k < df->dwNumObjs; k++) {
    const DIOBJECTDATAFORMAT *f = &df->rgodf[k];
    int found = -1;
    for (i = 0; i < d->nobjs; i++)
      if (ofs[i] < 0 && format_match(&d->objs[i], f)) {
        found = i;
        break;
      }
    if (found >= 0) {
      /* A button is one byte; an axis or a POV is four aligned bytes. */
      DWORD need = (d->objs[found].type & DIDFT_BUTTON) ? 1 : 4;
      if (f->dwOfs + need > df->dwDataSize || (need == 4 && (f->dwOfs & 3))) {
        free(ofs);
        return DIERR_INVALIDPARAM;
      }
    }
    if (found >= 0)
      ofs[found] = (long)f->dwOfs;
    else if (!(f->dwType & DIDFT_OPTIONAL)) {
      free(ofs);
      return DIERR_INVALIDPARAM;
    } else if (((DIDFT_GETTYPE(f->dwType) & DIDFT_POV) ||
                (f->pguid && di_guid_equal(f->pguid, &GUID_POV))) &&
               f->dwOfs + 4 <= df->dwDataSize && !(f->dwOfs & 3) &&
               npov < (int)(sizeof(d->pov_fill) / sizeof(d->pov_fill[0]))) {
      pov[npov++] = (long)f->dwOfs;
    }
  }
  memcpy(d->pov_fill, pov, sizeof(pov));
  d->npov_fill = npov;
  free(d->ofs);
  d->ofs = ofs;
  d->data_size = df->dwDataSize;
  d->has_format = 1;
  if (d->type == DIDEVTYPE_MOUSE)
    d->abs_axes = (df->dwFlags & DIDF_ABSAXIS) != 0;
  return DI_OK;
}

/* Sets the event that the device signals when its state changes. */
static HRESULT STDMETHODCALLTYPE dev_SetEventNotification(IDirectInputDevice7A FAR *This,
                                                          HANDLE event) {
  di_device *d = DEV(This);
  if (d->acquired)
    return DIERR_ACQUIRED;
  if (event && d->event)
    return DIERR_HANDLEEXISTS;
  d->event = event;
  return DI_OK;
}

/* Sets the cooperative level of the device. */
static HRESULT STDMETHODCALLTYPE dev_SetCooperativeLevel(IDirectInputDevice7A FAR *This, HWND hwnd,
                                                         DWORD flags) {
  di_device *d = DEV(This);
  int excl = (flags & DISCL_EXCLUSIVE) != 0, nonexcl = (flags & DISCL_NONEXCLUSIVE) != 0;
  int fg = (flags & DISCL_FOREGROUND) != 0, bg = (flags & DISCL_BACKGROUND) != 0;
  if (excl == nonexcl || fg == bg)
    return DIERR_INVALIDPARAM;
  if (flags & ~(DWORD)(DISCL_EXCLUSIVE | DISCL_NONEXCLUSIVE | DISCL_FOREGROUND |
                       DISCL_BACKGROUND | DISCL_NOWINKEY))
    return DIERR_INVALIDPARAM;
  if (fg && !hwnd)
    return DIERR_INVALIDPARAM;
  if (d->type == DIDEVTYPE_KEYBOARD && excl && bg)
    return DIERR_UNSUPPORTED;
  if (d->acquired)
    return DIERR_ACQUIRED;
  d->coop = flags;
  d->hwnd = hwnd;
  return DI_OK;
}

/* Gives the description of one object of the device. */
static HRESULT STDMETHODCALLTYPE dev_GetObjectInfo(IDirectInputDevice7A FAR *This,
                                                   LPDIDEVICEOBJECTINSTANCEA info, DWORD obj,
                                                   DWORD how) {
  di_device *d = DEV(This);
  di_obj *o;
  if (!info || (info->dwSize != sizeof(DIDEVICEOBJECTINSTANCE_DX3A) &&
                info->dwSize != sizeof(DIDEVICEOBJECTINSTANCEA)))
    return DIERR_INVALIDPARAM;
  if (how != DIPH_BYOFFSET && how != DIPH_BYID)
    return DIERR_INVALIDPARAM;
  o = di_device_find_obj(d, obj, how);
  if (!o)
    return DIERR_OBJECTNOTFOUND;
  obj_info(d, o, info, info->dwSize);
  return DI_OK;
}

/* Gives the description of the device. */
static HRESULT STDMETHODCALLTYPE dev_GetDeviceInfo(IDirectInputDevice7A FAR *This,
                                                   LPDIDEVICEINSTANCEA info) {
  di_device *d = DEV(This);
  if (!info ||
      (info->dwSize != sizeof(DIDEVICEINSTANCE_DX3A) && info->dwSize != sizeof(DIDEVICEINSTANCEA)))
    return DIERR_INVALIDPARAM;
  di_device_info(d->type, d->unit, d->di->version, info, info->dwSize);
  return DI_OK;
}

/* softgfx has no control panel. Gives DI_OK. */
static HRESULT STDMETHODCALLTYPE dev_RunControlPanel(IDirectInputDevice7A FAR *This, HWND hwnd,
                                                     DWORD flags) {
  (void)This;
  (void)hwnd;
  return flags ? DIERR_INVALIDPARAM : DI_OK;
}

/* The device is initialized when it is made. Gives
 * DIERR_ALREADYINITIALIZED for an other GUID, and DI_OK for its own
 * GUID. */
static HRESULT STDMETHODCALLTYPE dev_Initialize(IDirectInputDevice7A FAR *This, HINSTANCE inst,
                                                DWORD version, REFGUID guid) {
  di_device *d = DEV(This);
  int unit, type;
  (void)inst;
  (void)version;
  if (!guid)
    return DIERR_INVALIDPARAM;
  type = di_device_of_guid((const GUID *)guid, &unit);
  return type == d->type && unit == d->unit ? DI_OK : DIERR_ALREADYINITIALIZED;
}

/* softgfx has no force feedback. Gives DIERR_DEVICENOTREG. */
static HRESULT STDMETHODCALLTYPE dev_CreateEffect(IDirectInputDevice7A FAR *This, REFGUID guid,
                                                  LPCDIEFFECT eff, LPDIRECTINPUTEFFECT *out,
                                                  LPUNKNOWN outer) {
  (void)This;
  (void)guid;
  (void)eff;
  (void)outer;
  if (out)
    *out = NULL;
  return DIERR_DEVICENOTREG;
}

/* The device has no effects. Gives DI_OK. */
static HRESULT STDMETHODCALLTYPE dev_EnumEffects(IDirectInputDevice7A FAR *This,
                                                 LPDIENUMEFFECTSCALLBACKA cb, LPVOID ctx,
                                                 DWORD type) {
  (void)This;
  (void)ctx;
  (void)type;
  return cb ? DI_OK : DIERR_INVALIDPARAM;
}

/* The device has no effects. Gives DIERR_DEVICENOTREG. */
static HRESULT STDMETHODCALLTYPE dev_GetEffectInfo(IDirectInputDevice7A FAR *This,
                                                   LPDIEFFECTINFOA info, REFGUID guid) {
  (void)This;
  (void)info;
  (void)guid;
  return DIERR_DEVICENOTREG;
}

/* The device has no force feedback. Gives DIERR_UNSUPPORTED. */
static HRESULT STDMETHODCALLTYPE dev_GetForceFeedbackState(IDirectInputDevice7A FAR *This,
                                                           LPDWORD state) {
  (void)This;
  (void)state;
  return DIERR_UNSUPPORTED;
}

/* The device has no force feedback. Gives DIERR_UNSUPPORTED. */
static HRESULT STDMETHODCALLTYPE dev_SendForceFeedbackCommand(IDirectInputDevice7A FAR *This,
                                                              DWORD cmd) {
  (void)This;
  (void)cmd;
  return DIERR_UNSUPPORTED;
}

/* The device has no effects. Gives DI_OK. */
static HRESULT STDMETHODCALLTYPE dev_EnumCreatedEffectObjects(
    IDirectInputDevice7A FAR *This, LPDIENUMCREATEDEFFECTOBJECTSCALLBACK cb, LPVOID ctx,
    DWORD flags) {
  (void)This;
  (void)ctx;
  return cb && !flags ? DI_OK : DIERR_INVALIDPARAM;
}

/* The device has no driver commands. Gives DIERR_UNSUPPORTED. */
static HRESULT STDMETHODCALLTYPE dev_Escape(IDirectInputDevice7A FAR *This, LPDIEFFESCAPE esc) {
  (void)This;
  (void)esc;
  return DIERR_UNSUPPORTED;
}

/* Reads the device. Gives DI_NOEFFECT for the keyboard and the mouse,
 * which do not need polling. */
static HRESULT STDMETHODCALLTYPE dev_Poll(IDirectInputDevice7A FAR *This) {
  di_device *d = DEV(This);
  if (!d->acquired)
    return DIERR_NOTACQUIRED;
  sgfx_input_poll(d->hwnd);
  return d->type == DIDEVTYPE_JOYSTICK ? DI_OK : DI_NOEFFECT;
}

/* The devices have no output. Gives DIERR_UNSUPPORTED. */
static HRESULT STDMETHODCALLTYPE dev_SendDeviceData(IDirectInputDevice7A FAR *This, DWORD size,
                                                    LPCDIDEVICEOBJECTDATA data, LPDWORD count,
                                                    DWORD flags) {
  di_device *d = DEV(This);
  (void)size;
  (void)data;
  (void)flags;
  if (!d->acquired)
    return DIERR_NOTACQUIRED;
  if (count)
    *count = 0;
  return DIERR_UNSUPPORTED;
}

/* There are no effect files. Gives DIERR_UNSUPPORTED. */
static HRESULT STDMETHODCALLTYPE dev_EnumEffectsInFile(IDirectInputDevice7A FAR *This,
                                                       LPCSTR file,
                                                       LPDIENUMEFFECTSINFILECALLBACK cb,
                                                       LPVOID ctx, DWORD flags) {
  (void)This;
  (void)file;
  (void)cb;
  (void)ctx;
  (void)flags;
  return DIERR_UNSUPPORTED;
}

/* There are no effect files. Gives DIERR_UNSUPPORTED. */
static HRESULT STDMETHODCALLTYPE dev_WriteEffectToFile(IDirectInputDevice7A FAR *This, LPCSTR file,
                                                       DWORD n, LPDIFILEEFFECT eff, DWORD flags) {
  (void)This;
  (void)file;
  (void)n;
  (void)eff;
  (void)flags;
  return DIERR_UNSUPPORTED;
}

/* Gives the device of the interface member m at the pointer p. */
#define DEVOF(p, m) DI_CONTAINER(p, di_device, m)

/* The method table of IDirectInputDevice7A. */
static const IDirectInputDevice7AVtbl dev7_vtbl = {
    dev_QueryInterface,
    dev_AddRef,
    dev_Release,
    dev_GetCapabilities,
    dev_EnumObjects,
    dev_GetProperty,
    dev_SetProperty,
    dev_Acquire,
    dev_Unacquire,
    dev_GetDeviceState,
    dev_GetDeviceData,
    dev_SetDataFormat,
    dev_SetEventNotification,
    dev_SetCooperativeLevel,
    dev_GetObjectInfo,
    dev_GetDeviceInfo,
    dev_RunControlPanel,
    dev_Initialize,
    dev_CreateEffect,
    dev_EnumEffects,
    dev_GetEffectInfo,
    dev_GetForceFeedbackState,
    dev_SendForceFeedbackCommand,
    dev_EnumCreatedEffectObjects,
    dev_Escape,
    dev_Poll,
    dev_SendDeviceData,
    dev_EnumEffectsInFile,
    dev_WriteEffectToFile,
};

/* Calls dev_QueryInterface for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_QueryInterface(IDirectInputDeviceA FAR *This, REFIID a, LPVOID FAR * b) {
  return dev_QueryInterface(&DEVOF(This, iface1)->iface7, a, b);
}

/* Calls dev_AddRef for IDirectInputDeviceA. */
static ULONG STDMETHODCALLTYPE dev1_AddRef(IDirectInputDeviceA FAR *This) {
  return dev_AddRef(&DEVOF(This, iface1)->iface7);
}

/* Calls dev_Release for IDirectInputDeviceA. */
static ULONG STDMETHODCALLTYPE dev1_Release(IDirectInputDeviceA FAR *This) {
  return dev_Release(&DEVOF(This, iface1)->iface7);
}

/* Calls dev_GetCapabilities for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_GetCapabilities(IDirectInputDeviceA FAR *This, LPDIDEVCAPS a) {
  return dev_GetCapabilities(&DEVOF(This, iface1)->iface7, a);
}

/* Calls dev_EnumObjects for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_EnumObjects(IDirectInputDeviceA FAR *This, LPDIENUMDEVICEOBJECTSCALLBACKA a, LPVOID b, DWORD c) {
  return dev_EnumObjects(&DEVOF(This, iface1)->iface7, a, b, c);
}

/* Calls dev_GetProperty for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_GetProperty(IDirectInputDeviceA FAR *This, REFGUID a, LPDIPROPHEADER b) {
  return dev_GetProperty(&DEVOF(This, iface1)->iface7, a, b);
}

/* Calls dev_SetProperty for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_SetProperty(IDirectInputDeviceA FAR *This, REFGUID a, LPCDIPROPHEADER b) {
  return dev_SetProperty(&DEVOF(This, iface1)->iface7, a, b);
}

/* Calls dev_Acquire for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_Acquire(IDirectInputDeviceA FAR *This) {
  return dev_Acquire(&DEVOF(This, iface1)->iface7);
}

/* Calls dev_Unacquire for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_Unacquire(IDirectInputDeviceA FAR *This) {
  return dev_Unacquire(&DEVOF(This, iface1)->iface7);
}

/* Calls dev_GetDeviceState for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_GetDeviceState(IDirectInputDeviceA FAR *This, DWORD a, LPVOID b) {
  return dev_GetDeviceState(&DEVOF(This, iface1)->iface7, a, b);
}

/* Calls dev_GetDeviceData for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_GetDeviceData(IDirectInputDeviceA FAR *This, DWORD a, LPDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) {
  return dev_GetDeviceData(&DEVOF(This, iface1)->iface7, a, b, c, d);
}

/* Calls dev_SetDataFormat for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_SetDataFormat(IDirectInputDeviceA FAR *This, LPCDIDATAFORMAT a) {
  return dev_SetDataFormat(&DEVOF(This, iface1)->iface7, a);
}

/* Calls dev_SetEventNotification for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_SetEventNotification(IDirectInputDeviceA FAR *This, HANDLE a) {
  return dev_SetEventNotification(&DEVOF(This, iface1)->iface7, a);
}

/* Calls dev_SetCooperativeLevel for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_SetCooperativeLevel(IDirectInputDeviceA FAR *This, HWND a, DWORD b) {
  return dev_SetCooperativeLevel(&DEVOF(This, iface1)->iface7, a, b);
}

/* Calls dev_GetObjectInfo for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_GetObjectInfo(IDirectInputDeviceA FAR *This, LPDIDEVICEOBJECTINSTANCEA a, DWORD b, DWORD c) {
  return dev_GetObjectInfo(&DEVOF(This, iface1)->iface7, a, b, c);
}

/* Calls dev_GetDeviceInfo for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_GetDeviceInfo(IDirectInputDeviceA FAR *This, LPDIDEVICEINSTANCEA a) {
  return dev_GetDeviceInfo(&DEVOF(This, iface1)->iface7, a);
}

/* Calls dev_RunControlPanel for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_RunControlPanel(IDirectInputDeviceA FAR *This, HWND a, DWORD b) {
  return dev_RunControlPanel(&DEVOF(This, iface1)->iface7, a, b);
}

/* Calls dev_Initialize for IDirectInputDeviceA. */
static HRESULT STDMETHODCALLTYPE dev1_Initialize(IDirectInputDeviceA FAR *This, HINSTANCE a, DWORD b, REFGUID c) {
  return dev_Initialize(&DEVOF(This, iface1)->iface7, a, b, c);
}

/* The method table of IDirectInputDeviceA. */
static const IDirectInputDeviceAVtbl dev1_vtbl = {
    dev1_QueryInterface,
    dev1_AddRef,
    dev1_Release,
    dev1_GetCapabilities,
    dev1_EnumObjects,
    dev1_GetProperty,
    dev1_SetProperty,
    dev1_Acquire,
    dev1_Unacquire,
    dev1_GetDeviceState,
    dev1_GetDeviceData,
    dev1_SetDataFormat,
    dev1_SetEventNotification,
    dev1_SetCooperativeLevel,
    dev1_GetObjectInfo,
    dev1_GetDeviceInfo,
    dev1_RunControlPanel,
    dev1_Initialize,
};

/* Calls dev_QueryInterface for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_QueryInterface(IDirectInputDevice2A FAR *This, REFIID a, LPVOID FAR * b) {
  return dev_QueryInterface(&DEVOF(This, iface2)->iface7, a, b);
}

/* Calls dev_AddRef for IDirectInputDevice2A. */
static ULONG STDMETHODCALLTYPE dev2_AddRef(IDirectInputDevice2A FAR *This) {
  return dev_AddRef(&DEVOF(This, iface2)->iface7);
}

/* Calls dev_Release for IDirectInputDevice2A. */
static ULONG STDMETHODCALLTYPE dev2_Release(IDirectInputDevice2A FAR *This) {
  return dev_Release(&DEVOF(This, iface2)->iface7);
}

/* Calls dev_GetCapabilities for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetCapabilities(IDirectInputDevice2A FAR *This, LPDIDEVCAPS a) {
  return dev_GetCapabilities(&DEVOF(This, iface2)->iface7, a);
}

/* Calls dev_EnumObjects for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_EnumObjects(IDirectInputDevice2A FAR *This, LPDIENUMDEVICEOBJECTSCALLBACKA a, LPVOID b, DWORD c) {
  return dev_EnumObjects(&DEVOF(This, iface2)->iface7, a, b, c);
}

/* Calls dev_GetProperty for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetProperty(IDirectInputDevice2A FAR *This, REFGUID a, LPDIPROPHEADER b) {
  return dev_GetProperty(&DEVOF(This, iface2)->iface7, a, b);
}

/* Calls dev_SetProperty for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_SetProperty(IDirectInputDevice2A FAR *This, REFGUID a, LPCDIPROPHEADER b) {
  return dev_SetProperty(&DEVOF(This, iface2)->iface7, a, b);
}

/* Calls dev_Acquire for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_Acquire(IDirectInputDevice2A FAR *This) {
  return dev_Acquire(&DEVOF(This, iface2)->iface7);
}

/* Calls dev_Unacquire for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_Unacquire(IDirectInputDevice2A FAR *This) {
  return dev_Unacquire(&DEVOF(This, iface2)->iface7);
}

/* Calls dev_GetDeviceState for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetDeviceState(IDirectInputDevice2A FAR *This, DWORD a, LPVOID b) {
  return dev_GetDeviceState(&DEVOF(This, iface2)->iface7, a, b);
}

/* Calls dev_GetDeviceData for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetDeviceData(IDirectInputDevice2A FAR *This, DWORD a, LPDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) {
  return dev_GetDeviceData(&DEVOF(This, iface2)->iface7, a, b, c, d);
}

/* Calls dev_SetDataFormat for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_SetDataFormat(IDirectInputDevice2A FAR *This, LPCDIDATAFORMAT a) {
  return dev_SetDataFormat(&DEVOF(This, iface2)->iface7, a);
}

/* Calls dev_SetEventNotification for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_SetEventNotification(IDirectInputDevice2A FAR *This, HANDLE a) {
  return dev_SetEventNotification(&DEVOF(This, iface2)->iface7, a);
}

/* Calls dev_SetCooperativeLevel for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_SetCooperativeLevel(IDirectInputDevice2A FAR *This, HWND a, DWORD b) {
  return dev_SetCooperativeLevel(&DEVOF(This, iface2)->iface7, a, b);
}

/* Calls dev_GetObjectInfo for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetObjectInfo(IDirectInputDevice2A FAR *This, LPDIDEVICEOBJECTINSTANCEA a, DWORD b, DWORD c) {
  return dev_GetObjectInfo(&DEVOF(This, iface2)->iface7, a, b, c);
}

/* Calls dev_GetDeviceInfo for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetDeviceInfo(IDirectInputDevice2A FAR *This, LPDIDEVICEINSTANCEA a) {
  return dev_GetDeviceInfo(&DEVOF(This, iface2)->iface7, a);
}

/* Calls dev_RunControlPanel for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_RunControlPanel(IDirectInputDevice2A FAR *This, HWND a, DWORD b) {
  return dev_RunControlPanel(&DEVOF(This, iface2)->iface7, a, b);
}

/* Calls dev_Initialize for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_Initialize(IDirectInputDevice2A FAR *This, HINSTANCE a, DWORD b, REFGUID c) {
  return dev_Initialize(&DEVOF(This, iface2)->iface7, a, b, c);
}

/* Calls dev_CreateEffect for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_CreateEffect(IDirectInputDevice2A FAR *This, REFGUID a, LPCDIEFFECT b, LPDIRECTINPUTEFFECT * c, LPUNKNOWN d) {
  return dev_CreateEffect(&DEVOF(This, iface2)->iface7, a, b, c, d);
}

/* Calls dev_EnumEffects for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_EnumEffects(IDirectInputDevice2A FAR *This, LPDIENUMEFFECTSCALLBACKA a, LPVOID b, DWORD c) {
  return dev_EnumEffects(&DEVOF(This, iface2)->iface7, a, b, c);
}

/* Calls dev_GetEffectInfo for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetEffectInfo(IDirectInputDevice2A FAR *This, LPDIEFFECTINFOA a, REFGUID b) {
  return dev_GetEffectInfo(&DEVOF(This, iface2)->iface7, a, b);
}

/* Calls dev_GetForceFeedbackState for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_GetForceFeedbackState(IDirectInputDevice2A FAR *This, LPDWORD a) {
  return dev_GetForceFeedbackState(&DEVOF(This, iface2)->iface7, a);
}

/* Calls dev_SendForceFeedbackCommand for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_SendForceFeedbackCommand(IDirectInputDevice2A FAR *This, DWORD a) {
  return dev_SendForceFeedbackCommand(&DEVOF(This, iface2)->iface7, a);
}

/* Calls dev_EnumCreatedEffectObjects for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_EnumCreatedEffectObjects(IDirectInputDevice2A FAR *This, LPDIENUMCREATEDEFFECTOBJECTSCALLBACK a, LPVOID b, DWORD c) {
  return dev_EnumCreatedEffectObjects(&DEVOF(This, iface2)->iface7, a, b, c);
}

/* Calls dev_Escape for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_Escape(IDirectInputDevice2A FAR *This, LPDIEFFESCAPE a) {
  return dev_Escape(&DEVOF(This, iface2)->iface7, a);
}

/* Calls dev_Poll for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_Poll(IDirectInputDevice2A FAR *This) {
  return dev_Poll(&DEVOF(This, iface2)->iface7);
}

/* Calls dev_SendDeviceData for IDirectInputDevice2A. */
static HRESULT STDMETHODCALLTYPE dev2_SendDeviceData(IDirectInputDevice2A FAR *This, DWORD a, LPCDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) {
  return dev_SendDeviceData(&DEVOF(This, iface2)->iface7, a, b, c, d);
}

/* The method table of IDirectInputDevice2A. */
static const IDirectInputDevice2AVtbl dev2_vtbl = {
    dev2_QueryInterface,
    dev2_AddRef,
    dev2_Release,
    dev2_GetCapabilities,
    dev2_EnumObjects,
    dev2_GetProperty,
    dev2_SetProperty,
    dev2_Acquire,
    dev2_Unacquire,
    dev2_GetDeviceState,
    dev2_GetDeviceData,
    dev2_SetDataFormat,
    dev2_SetEventNotification,
    dev2_SetCooperativeLevel,
    dev2_GetObjectInfo,
    dev2_GetDeviceInfo,
    dev2_RunControlPanel,
    dev2_Initialize,
    dev2_CreateEffect,
    dev2_EnumEffects,
    dev2_GetEffectInfo,
    dev2_GetForceFeedbackState,
    dev2_SendForceFeedbackCommand,
    dev2_EnumCreatedEffectObjects,
    dev2_Escape,
    dev2_Poll,
    dev2_SendDeviceData,
};


/* Calls dev_QueryInterface for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_QueryInterface(IDirectInputDevice8A FAR *This, REFIID a, LPVOID FAR * b) {
  return dev_QueryInterface(&DEVOF(This, iface8)->iface7, a, b);
}

/* Calls dev_AddRef for IDirectInputDevice8A. */
static ULONG STDMETHODCALLTYPE dev8_AddRef(IDirectInputDevice8A FAR *This) {
  return dev_AddRef(&DEVOF(This, iface8)->iface7);
}

/* Calls dev_Release for IDirectInputDevice8A. */
static ULONG STDMETHODCALLTYPE dev8_Release(IDirectInputDevice8A FAR *This) {
  return dev_Release(&DEVOF(This, iface8)->iface7);
}

/* Calls dev_GetCapabilities for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetCapabilities(IDirectInputDevice8A FAR *This, LPDIDEVCAPS a) {
  return dev_GetCapabilities(&DEVOF(This, iface8)->iface7, a);
}

/* Calls dev_EnumObjects for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_EnumObjects(IDirectInputDevice8A FAR *This, LPDIENUMDEVICEOBJECTSCALLBACKA a, LPVOID b, DWORD c) {
  return dev_EnumObjects(&DEVOF(This, iface8)->iface7, a, b, c);
}

/* Calls dev_GetProperty for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetProperty(IDirectInputDevice8A FAR *This, REFGUID a, LPDIPROPHEADER b) {
  return dev_GetProperty(&DEVOF(This, iface8)->iface7, a, b);
}

/* Calls dev_SetProperty for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_SetProperty(IDirectInputDevice8A FAR *This, REFGUID a, LPCDIPROPHEADER b) {
  return dev_SetProperty(&DEVOF(This, iface8)->iface7, a, b);
}

/* Calls dev_Acquire for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_Acquire(IDirectInputDevice8A FAR *This) {
  return dev_Acquire(&DEVOF(This, iface8)->iface7);
}

/* Calls dev_Unacquire for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_Unacquire(IDirectInputDevice8A FAR *This) {
  return dev_Unacquire(&DEVOF(This, iface8)->iface7);
}

/* Calls dev_GetDeviceState for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetDeviceState(IDirectInputDevice8A FAR *This, DWORD a, LPVOID b) {
  return dev_GetDeviceState(&DEVOF(This, iface8)->iface7, a, b);
}

/* Calls dev_GetDeviceData for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetDeviceData(IDirectInputDevice8A FAR *This, DWORD a, LPDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) {
  return dev_GetDeviceData(&DEVOF(This, iface8)->iface7, a, b, c, d);
}

/* Calls dev_SetDataFormat for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_SetDataFormat(IDirectInputDevice8A FAR *This, LPCDIDATAFORMAT a) {
  return dev_SetDataFormat(&DEVOF(This, iface8)->iface7, a);
}

/* Calls dev_SetEventNotification for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_SetEventNotification(IDirectInputDevice8A FAR *This, HANDLE a) {
  return dev_SetEventNotification(&DEVOF(This, iface8)->iface7, a);
}

/* Calls dev_SetCooperativeLevel for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_SetCooperativeLevel(IDirectInputDevice8A FAR *This, HWND a, DWORD b) {
  return dev_SetCooperativeLevel(&DEVOF(This, iface8)->iface7, a, b);
}

/* Calls dev_GetObjectInfo for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetObjectInfo(IDirectInputDevice8A FAR *This, LPDIDEVICEOBJECTINSTANCEA a, DWORD b, DWORD c) {
  return dev_GetObjectInfo(&DEVOF(This, iface8)->iface7, a, b, c);
}

/* Calls dev_GetDeviceInfo for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetDeviceInfo(IDirectInputDevice8A FAR *This, LPDIDEVICEINSTANCEA a) {
  return dev_GetDeviceInfo(&DEVOF(This, iface8)->iface7, a);
}

/* Calls dev_RunControlPanel for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_RunControlPanel(IDirectInputDevice8A FAR *This, HWND a, DWORD b) {
  return dev_RunControlPanel(&DEVOF(This, iface8)->iface7, a, b);
}

/* Calls dev_Initialize for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_Initialize(IDirectInputDevice8A FAR *This, HINSTANCE a, DWORD b, REFGUID c) {
  return dev_Initialize(&DEVOF(This, iface8)->iface7, a, b, c);
}

/* Calls dev_CreateEffect for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_CreateEffect(IDirectInputDevice8A FAR *This, REFGUID a, LPCDIEFFECT b, LPDIRECTINPUTEFFECT * c, LPUNKNOWN d) {
  return dev_CreateEffect(&DEVOF(This, iface8)->iface7, a, b, c, d);
}

/* Calls dev_EnumEffects for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_EnumEffects(IDirectInputDevice8A FAR *This, LPDIENUMEFFECTSCALLBACKA a, LPVOID b, DWORD c) {
  return dev_EnumEffects(&DEVOF(This, iface8)->iface7, a, b, c);
}

/* Calls dev_GetEffectInfo for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetEffectInfo(IDirectInputDevice8A FAR *This, LPDIEFFECTINFOA a, REFGUID b) {
  return dev_GetEffectInfo(&DEVOF(This, iface8)->iface7, a, b);
}

/* Calls dev_GetForceFeedbackState for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_GetForceFeedbackState(IDirectInputDevice8A FAR *This, LPDWORD a) {
  return dev_GetForceFeedbackState(&DEVOF(This, iface8)->iface7, a);
}

/* Calls dev_SendForceFeedbackCommand for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_SendForceFeedbackCommand(IDirectInputDevice8A FAR *This, DWORD a) {
  return dev_SendForceFeedbackCommand(&DEVOF(This, iface8)->iface7, a);
}

/* Calls dev_EnumCreatedEffectObjects for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_EnumCreatedEffectObjects(IDirectInputDevice8A FAR *This, LPDIENUMCREATEDEFFECTOBJECTSCALLBACK a, LPVOID b, DWORD c) {
  return dev_EnumCreatedEffectObjects(&DEVOF(This, iface8)->iface7, a, b, c);
}

/* Calls dev_Escape for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_Escape(IDirectInputDevice8A FAR *This, LPDIEFFESCAPE a) {
  return dev_Escape(&DEVOF(This, iface8)->iface7, a);
}

/* Calls dev_Poll for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_Poll(IDirectInputDevice8A FAR *This) {
  return dev_Poll(&DEVOF(This, iface8)->iface7);
}

/* Calls dev_SendDeviceData for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_SendDeviceData(IDirectInputDevice8A FAR *This, DWORD a, LPCDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) {
  return dev_SendDeviceData(&DEVOF(This, iface8)->iface7, a, b, c, d);
}

/* Calls dev_EnumEffectsInFile for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_EnumEffectsInFile(IDirectInputDevice8A FAR *This, LPCSTR a, LPDIENUMEFFECTSINFILECALLBACK b, LPVOID c, DWORD d) {
  return dev_EnumEffectsInFile(&DEVOF(This, iface8)->iface7, a, b, c, d);
}

/* Calls dev_WriteEffectToFile for IDirectInputDevice8A. */
static HRESULT STDMETHODCALLTYPE dev8_WriteEffectToFile(IDirectInputDevice8A FAR *This, LPCSTR a, DWORD b, LPDIFILEEFFECT c, DWORD d) {
  return dev_WriteEffectToFile(&DEVOF(This, iface8)->iface7, a, b, c, d);
}

/* Selects a device object for each action of af. */
static HRESULT STDMETHODCALLTYPE dev8_BuildActionMap(IDirectInputDevice8A FAR *This,
                                                     LPDIACTIONFORMATA af, LPCSTR user,
                                                     DWORD flags) {
  return di_build_action_map(DEVOF(This, iface8), af, user, flags);
}

/* Sets the data format of the device from the actions of af. */
static HRESULT STDMETHODCALLTYPE dev8_SetActionMap(IDirectInputDevice8A FAR *This,
                                                   LPDIACTIONFORMATA af, LPCSTR user, DWORD flags) {
  return di_set_action_map(DEVOF(This, iface8), af, user, flags);
}

/* Gives the images of the device. softgfx has none. */
static HRESULT STDMETHODCALLTYPE dev8_GetImageInfo(IDirectInputDevice8A FAR *This,
                                                   LPDIDEVICEIMAGEINFOHEADERA h) {
  return di_get_image_info(DEVOF(This, iface8), h);
}

/* The method table of IDirectInputDevice8A. */
static const IDirectInputDevice8AVtbl dev8_vtbl = {
    dev8_QueryInterface,
    dev8_AddRef,
    dev8_Release,
    dev8_GetCapabilities,
    dev8_EnumObjects,
    dev8_GetProperty,
    dev8_SetProperty,
    dev8_Acquire,
    dev8_Unacquire,
    dev8_GetDeviceState,
    dev8_GetDeviceData,
    dev8_SetDataFormat,
    dev8_SetEventNotification,
    dev8_SetCooperativeLevel,
    dev8_GetObjectInfo,
    dev8_GetDeviceInfo,
    dev8_RunControlPanel,
    dev8_Initialize,
    dev8_CreateEffect,
    dev8_EnumEffects,
    dev8_GetEffectInfo,
    dev8_GetForceFeedbackState,
    dev8_SendForceFeedbackCommand,
    dev8_EnumCreatedEffectObjects,
    dev8_Escape,
    dev8_Poll,
    dev8_SendDeviceData,
    dev8_EnumEffectsInFile,
    dev8_WriteEffectToFile,
    dev8_BuildActionMap,
    dev8_SetActionMap,
    dev8_GetImageInfo,
};

/* Makes a device of the given type. */
HRESULT di_device_create(di_object *di, int type, int unit, di_device **out) {
  di_device *d = (di_device *)calloc(1, sizeof(di_device));
  int a;
  if (!d)
    return DIERR_OUTOFMEMORY;
  d->iface7.lpVtbl = (void *)&dev7_vtbl; /* const in some headers only */
  d->iface1.lpVtbl = (void *)&dev1_vtbl; /* const in some headers only */
  d->iface2.lpVtbl = (void *)&dev2_vtbl; /* const in some headers only */
  d->iface8.lpVtbl = (void *)&dev8_vtbl; /* const in some headers only */
  d->ref = 1;
  d->di = di;
  d->type = type;
  d->unit = unit;
  for (a = 0; a < SGFX_JOY_AXES; a++) {
    d->axis[a].min = 0;
    d->axis[a].max = 65535;
    d->axis[a].sat = 10000;
  }
  if (!make_objects(d)) {
    free(d);
    return DIERR_OUTOFMEMORY;
  }
  if (type == DIDEVTYPE_KEYBOARD)
    d->guid = GUID_SysKeyboard;
  else if (type == DIDEVTYPE_MOUSE)
    d->guid = GUID_SysMouse;
  else
    joy_guid(&d->guid, unit);
  sgfx_input_listen(dev_listen, NULL);
  di_object_addref(di);
  d->next = devices;
  devices = d;
  *out = d;
  return DI_OK;
}
