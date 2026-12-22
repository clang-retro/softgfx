/* dinput8_test.c - tests of DirectInput 8: IDirectInput8,
 * IDirectInputDevice8, the buffered items with uAppData and the action
 * mapping.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#define DIRECTINPUT_VERSION 0x0800
#include <stdlib.h>
#include <string.h>

#include <dinput.h>
#include <softgfx.h>

#include "harness.h"
#include "sgfx_int.h"

/* The data of the EnumDevices callback. */
typedef struct enum_data {
  int count, mice, keyboards, joysticks;
  GUID joy;
} enum_data;

/* Counts the devices of each DirectInput 8 type. */
static BOOL CALLBACK count_devices(LPCDIDEVICEINSTANCEA info, LPVOID ctx) {
  enum_data *e = (enum_data *)ctx;
  e->count++;
  switch (GET_DIDEVICE_TYPE(info->dwDevType)) {
  case DI8DEVTYPE_MOUSE:
    e->mice++;
    break;
  case DI8DEVTYPE_KEYBOARD:
    e->keyboards++;
    break;
  case DI8DEVTYPE_JOYSTICK:
    e->joysticks++;
    e->joy = info->guidInstance;
    break;
  }
  return DIENUM_CONTINUE;
}

/* The data of the EnumDevicesBySemantics callback. */
typedef struct sem_data {
  int count, joy_pri1, last_remaining;
  LPDIRECTINPUTDEVICE8A kept;
} sem_data;

/* Records each device; keeps the joystick with AddRef. */
static BOOL CALLBACK count_semantic(LPCDIDEVICEINSTANCEA info, LPDIRECTINPUTDEVICE8A dev,
                                    DWORD flags, DWORD remaining, LPVOID ctx) {
  sem_data *s = (sem_data *)ctx;
  s->count++;
  s->last_remaining = (int)remaining;
  if (GET_DIDEVICE_TYPE(info->dwDevType) == DI8DEVTYPE_JOYSTICK) {
    s->joy_pri1 = (flags & DIEDBS_MAPPEDPRI1) != 0;
    IDirectInputDevice8_AddRef(dev);
    s->kept = dev;
  }
  return DIENUM_CONTINUE;
}

/* Gives 1 when the two GUIDs are equal. */
static int same_guid(const GUID *a, const GUID *b) {
  return memcmp(a, b, sizeof(GUID)) == 0;
}

/* Fills an action format with the actions acts. */
static void make_format(DIACTIONFORMATA *af, DIACTIONA *acts, DWORD n) {
  memset(af, 0, sizeof(*af));
  af->dwSize = sizeof(*af);
  af->dwActionSize = sizeof(DIACTIONA);
  af->dwDataSize = n * 4;
  af->dwNumActions = n;
  af->rgoAction = acts;
  af->dwGenre = DIVIRTUAL_FIGHTING_FPS;
  af->dwBufferSize = 16;
  af->lAxisMin = -100;
  af->lAxisMax = 100;
}

/* Sets one action. */
static void set_action(DIACTIONA *a, UINT_PTR app, DWORD sem, DWORD flags) {
  memset(a, 0, sizeof(*a));
  a->uAppData = app;
  a->dwSemantic = sem;
  a->dwFlags = flags;
  a->lptszActionName = "action";
}

/* Tests the creation of DirectInput 8 and its interfaces. */
static void test_create(void) {
  LPDIRECTINPUT8A di;
  LPDIRECTINPUTA old;
  LPDIRECTINPUTDEVICE8A dev;
  LPDIRECTINPUTDEVICEA dev1;
  DIDEVICEINSTANCEA info;
  DIDEVCAPS caps;
  enum_data e;
  CHECK(DirectInput8Create(NULL, 0x0700, &IID_IDirectInput8A, (LPVOID *)&di, NULL) ==
        DIERR_BETADIRECTINPUTVERSION);
  CHECK(DirectInput8Create(NULL, 0x0900, &IID_IDirectInput8A, (LPVOID *)&di, NULL) ==
        DIERR_OLDDIRECTINPUTVERSION);
  CHECK(DirectInput8Create(NULL, 0x0800, &IID_IDirectInput7A, (LPVOID *)&di, NULL) ==
        E_NOINTERFACE);
  CHECK(DirectInputCreateEx(NULL, 0x0800, &IID_IDirectInput8A, (LPVOID *)&di, NULL) ==
        DIERR_OLDDIRECTINPUTVERSION);
  CHECK(DirectInput8Create(NULL, DIRECTINPUT_VERSION, &IID_IDirectInput8A, (LPVOID *)&di, NULL) ==
        DI_OK);
  CHECK(IDirectInput8_QueryInterface(di, &IID_IDirectInputA, (LPVOID *)&old) == E_NOINTERFACE);
  CHECK(IDirectInput8_Initialize(di, NULL, 0x0800) == DI_OK);
  CHECK(IDirectInput8_Initialize(di, NULL, 0x0700) == DIERR_OLDDIRECTINPUTVERSION);

  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput8_EnumDevices(di, DI8DEVCLASS_ALL, count_devices, &e, DIEDFL_ATTACHEDONLY) ==
        DI_OK);
  CHECK(e.count == 2 && e.mice == 1 && e.keyboards == 1);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput8_EnumDevices(di, DI8DEVCLASS_KEYBOARD, count_devices, &e, 0) == DI_OK);
  CHECK(e.count == 1 && e.keyboards == 1);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput8_EnumDevices(di, DI8DEVTYPE_MOUSE, count_devices, &e, 0) == DI_OK);
  CHECK(e.count == 1 && e.mice == 1);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput8_EnumDevices(di, DI8DEVTYPE_GAMEPAD, count_devices, &e, 0) == DI_OK);
  CHECK(e.count == 0);
  CHECK(IDirectInput8_EnumDevices(di, 7, count_devices, &e, 0) == DIERR_INVALIDPARAM);

  CHECK(IDirectInput8_CreateDevice(di, &GUID_SysKeyboard, &dev, NULL) == DI_OK);
  CHECK(IDirectInputDevice8_QueryInterface(dev, &IID_IDirectInputDeviceA, (LPVOID *)&dev1) ==
        E_NOINTERFACE);
  info.dwSize = sizeof(info);
  CHECK(IDirectInputDevice8_GetDeviceInfo(dev, &info) == DI_OK);
  CHECK(GET_DIDEVICE_TYPE(info.dwDevType) == DI8DEVTYPE_KEYBOARD);
  CHECK(GET_DIDEVICE_SUBTYPE(info.dwDevType) == DI8DEVTYPEKEYBOARD_PCENH);
  caps.dwSize = sizeof(caps);
  CHECK(IDirectInputDevice8_GetCapabilities(dev, &caps) == DI_OK);
  CHECK(GET_DIDEVICE_TYPE(caps.dwDevType) == DI8DEVTYPE_KEYBOARD && caps.dwButtons > 100);
  CHECK(IDirectInputDevice8_Release(dev) == 0);
  CHECK(IDirectInput8_Release(di) == 0);
}

/* Tests the keyboard with an action map: the key semantics, DIA_APPMAPPED,
 * DIA_APPNOMAP, and the uAppData of the buffered items. */
static void test_keyboard_actions(LPDIRECTINPUT8A di) {
  LPDIRECTINPUTDEVICE8A kb;
  DIACTIONA acts[5];
  DIACTIONFORMATA af;
  DIDEVICEOBJECTDATA data[8];
  DIDEVICEOBJECTDATA_DX3 old[8];
  DIDEVICEIMAGEINFOHEADERA img;
  DIPROPPOINTER pp;
  DWORD state[5], n;
  HWND hwnd = SgfxCreateWindow("dinput8", 64, 64);

  CHECK(IDirectInput8_CreateDevice(di, &GUID_SysKeyboard, &kb, NULL) == DI_OK);
  set_action(&acts[0], 100, DIKEYBOARD_SPACE, 0);
  set_action(&acts[1], 101, DIKEYBOARD_LEFT, 0);
  set_action(&acts[2], 102, DIAXIS_ANY_X_1, 0);   /* no axis on a keyboard */
  set_action(&acts[3], 103, DIKEYBOARD_A, DIA_APPNOMAP);
  set_action(&acts[4], 104, 0, DIA_APPMAPPED);
  acts[4].guidInstance = GUID_SysKeyboard;
  acts[4].dwObjID = DIDFT_BUTTON | DIDFT_MAKEINSTANCE(DIK_RETURN);
  make_format(&af, acts, 5);

  CHECK(IDirectInputDevice8_BuildActionMap(kb, NULL, NULL, 0) == DIERR_INVALIDPARAM);
  CHECK(IDirectInputDevice8_BuildActionMap(kb, &af, NULL, 0) == DI_OK);
  CHECK(acts[0].dwHow == DIAH_DEFAULT && same_guid(&acts[0].guidInstance, &GUID_SysKeyboard));
  CHECK(DIDFT_GETINSTANCE(acts[0].dwObjID) == DIK_SPACE);
  CHECK(acts[1].dwHow == DIAH_DEFAULT && DIDFT_GETINSTANCE(acts[1].dwObjID) == DIK_LEFT);
  CHECK(acts[2].dwHow == DIAH_UNMAPPED);
  CHECK(acts[3].dwHow == DIAH_UNMAPPED);
  CHECK(acts[4].dwHow == DIAH_APPREQUESTED);

  CHECK(IDirectInputDevice8_SetCooperativeLevel(kb, hwnd, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND) ==
        DI_OK);
  CHECK(IDirectInputDevice8_SetActionMap(kb, &af, NULL, 0) == DI_OK);
  CHECK(IDirectInputDevice8_Acquire(kb) == DI_OK);
  CHECK(IDirectInputDevice8_SetActionMap(kb, &af, NULL, 0) == DIERR_ACQUIRED);
  sgfx_input_key(DIK_SPACE, 1);
  sgfx_input_key(DIK_A, 1); /* not in the map */
  sgfx_input_key(DIK_RETURN, 1);
  sgfx_input_key(DIK_SPACE, 0);

  /* The state: action k at offset k * 4. */
  CHECK(IDirectInputDevice8_GetDeviceState(kb, sizeof(state), state) == DI_OK);
  CHECK(((BYTE *)state)[0] == 0 && ((BYTE *)state)[16] == 0x80);

  n = 2;
  CHECK(IDirectInputDevice8_GetDeviceData(kb, sizeof(DIDEVICEOBJECTDATA), data, &n, 0) == DI_OK);
  CHECK(n == 2);
  CHECK(data[0].dwOfs == 0 && data[0].dwData == 0x80 && data[0].uAppData == 100);
  CHECK(data[1].dwOfs == 16 && data[1].uAppData == 104);
  /* The DirectX 3 item has no uAppData. */
  n = 8;
  CHECK(IDirectInputDevice8_GetDeviceData(kb, sizeof(DIDEVICEOBJECTDATA_DX3),
                                              (LPDIDEVICEOBJECTDATA)old, &n, 0) ==
        DI_OK);
  CHECK(n == 1 && old[0].dwOfs == 0 && old[0].dwData == 0);
  CHECK(IDirectInputDevice8_GetDeviceData(kb, 12, (LPDIDEVICEOBJECTDATA)old, &n, 0) ==
        DIERR_INVALIDPARAM);

  /* DIPROP_APPDATA of one object. */
  pp.diph.dwSize = sizeof(pp);
  pp.diph.dwHeaderSize = sizeof(pp.diph);
  pp.diph.dwHow = DIPH_BYOFFSET;
  pp.diph.dwObj = 4;
  pp.uData = 0;
  CHECK(IDirectInputDevice8_GetProperty(kb, DIPROP_APPDATA, &pp.diph) == DI_OK);
  CHECK(pp.uData == 101);
  pp.uData = 555;
  CHECK(IDirectInputDevice8_SetProperty(kb, DIPROP_APPDATA, &pp.diph) == DI_OK);
  sgfx_input_key(DIK_LEFT, 1);
  n = 1;
  CHECK(IDirectInputDevice8_GetDeviceData(kb, sizeof(DIDEVICEOBJECTDATA), data, &n, 0) == DI_OK);
  CHECK(n == 1 && data[0].dwOfs == 4 && data[0].uAppData == 555);
  sgfx_input_key(DIK_LEFT, 0);
  sgfx_input_key(DIK_A, 0);
  sgfx_input_key(DIK_RETURN, 0);

  memset(&img, 0, sizeof(img));
  img.dwSize = sizeof(img);
  img.dwSizeImageInfo = sizeof(DIDEVICEIMAGEINFOA);
  CHECK(IDirectInputDevice8_GetImageInfo(kb, &img) == DI_OK);
  CHECK(img.dwcViews == 0 && img.dwcButtons > 100 && img.dwcAxes == 0);
  CHECK(IDirectInputDevice8_Release(kb) == 0);
  SgfxDestroyWindow(hwnd);
}

/* Tests the mouse and a joystick with the semantics of a genre, the axis
 * range of the action format and EnumDevicesBySemantics. */
static void test_genre_actions(void) {
  LPDIRECTINPUT8A di;
  LPDIRECTINPUTDEVICE8A mouse, joy;
  DIACTIONA acts[4];
  DIACTIONFORMATA af;
  DIDEVICEOBJECTDATA data[4];
  LONG state[4];
  DWORD n;
  sem_data s;
  enum_data e;
  HWND hwnd = SgfxCreateWindow("dinput8 joystick", 64, 64);

  sgfx_input_joy_attach(0, "Test Stick", 2, 4, 1);
  CHECK(DirectInput8Create(NULL, 0x0800, &IID_IDirectInput8A, (LPVOID *)&di, NULL) == DI_OK);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput8_EnumDevices(di, DI8DEVCLASS_GAMECTRL, count_devices, &e, 0) == DI_OK);
  CHECK(e.count == 1 && e.joysticks == 1);

  set_action(&acts[0], 1, DISEMANTIC(DIVIRTUAL_FIGHTING_FPS, DISEM_TYPE_AXIS, 1, 1), 0);
  set_action(&acts[1], 2, DISEMANTIC(DIVIRTUAL_FIGHTING_FPS, DISEM_TYPE_BUTTON, 1, 1), 0);
  set_action(&acts[2], 3, DISEMANTIC(DIVIRTUAL_FIGHTING_FPS, DISEM_TYPE_POV, 1, 2), 0);
  set_action(&acts[3], 4, DIMOUSE_BUTTON1, 0);
  make_format(&af, acts, 4);

  /* EnumDevicesBySemantics: the joystick first, then the keyboard and
   * the mouse. The callback keeps the joystick. */
  memset(&s, 0, sizeof(s));
  CHECK(IDirectInput8_EnumDevicesBySemantics(di, NULL, &af, count_semantic, &s, 0) == DI_OK);
  CHECK(s.count == 3 && s.joy_pri1 && s.last_remaining == 0 && s.kept);
  CHECK(acts[0].dwHow == DIAH_UNMAPPED); /* af does not change */
  joy = s.kept;

  CHECK(IDirectInputDevice8_BuildActionMap(joy, &af, NULL, 0) == DI_OK);
  CHECK(acts[0].dwHow == DIAH_DEFAULT && (acts[0].dwObjID & DIDFT_AXIS));
  CHECK(acts[1].dwHow == DIAH_DEFAULT && (acts[1].dwObjID & DIDFT_BUTTON));
  CHECK(acts[2].dwHow == DIAH_DEFAULT && (acts[2].dwObjID & DIDFT_POV));
  CHECK(acts[3].dwHow == DIAH_UNMAPPED);
  CHECK(IDirectInputDevice8_SetCooperativeLevel(joy, hwnd, DISCL_NONEXCLUSIVE | DISCL_BACKGROUND) ==
        DI_OK);
  CHECK(IDirectInputDevice8_SetActionMap(joy, &af, NULL, 0) == DI_OK);
  CHECK(IDirectInputDevice8_Acquire(joy) == DI_OK);
  sgfx_input_joy_axis(0, 0, 32767);
  sgfx_input_joy_button(0, 0, 1);
  sgfx_input_joy_pov(0, 0, 18000);
  CHECK(IDirectInputDevice8_Poll(joy) == DI_OK);
  CHECK(IDirectInputDevice8_GetDeviceState(joy, sizeof(state), state) == DI_OK);
  CHECK(state[0] == 100 && ((BYTE *)state)[4] == 0x80 && state[2] == 18000);
  n = 4;
  CHECK(IDirectInputDevice8_GetDeviceData(joy, sizeof(DIDEVICEOBJECTDATA), data, &n, 0) == DI_OK);
  CHECK(n == 3 && data[0].uAppData == 1 && data[0].dwData == 100 && data[1].uAppData == 2 &&
        data[2].uAppData == 3);

  /* The mouse takes the action that the joystick has not. The actions of
   * the joystick stay. */
  CHECK(IDirectInput8_CreateDevice(di, &GUID_SysMouse, &mouse, NULL) == DI_OK);
  CHECK(IDirectInputDevice8_BuildActionMap(mouse, &af, NULL, DIDBAM_PRESERVE) == DI_OK);
  CHECK(acts[3].dwHow == DIAH_DEFAULT && same_guid(&acts[3].guidInstance, &GUID_SysMouse));
  CHECK(!same_guid(&acts[0].guidInstance, &GUID_SysMouse));
  CHECK(IDirectInputDevice8_Release(mouse) == 0);

  /* The named actions of a genre, and the axis hints: steering takes
   * the X axis, also when acceleration comes first. */
  IDirectInputDevice8_Unacquire(joy);
  set_action(&acts[0], 10, DIAXIS_DRIVINGR_ACCELERATE, 0);
  set_action(&acts[1], 11, DIAXIS_DRIVINGR_STEER, 0);
  set_action(&acts[2], 12, DIBUTTON_DRIVINGR_SHIFTUP, 0);
  set_action(&acts[3], 13, DIHATSWITCH_DRIVINGR_GLANCE, 0);
  make_format(&af, acts, 4);
  af.dwGenre = DIVIRTUAL_DRIVING_RACE;
  CHECK(DISEM_GENRE_GET(DIAXIS_DRIVINGR_STEER) == DISEM_GENRE_GET(DIVIRTUAL_DRIVING_RACE));
  CHECK((DIHATSWITCH_DRIVINGR_GLANCE & DISEM_PRI_MASK) != 0);
  CHECK(IDirectInputDevice8_BuildActionMap(joy, &af, NULL, 0) == DI_OK);
  CHECK(acts[0].dwHow == DIAH_DEFAULT && acts[1].dwHow == DIAH_DEFAULT);
  CHECK(DIDFT_GETINSTANCE(acts[1].dwObjID) == 0 && DIDFT_GETINSTANCE(acts[0].dwObjID) == 1);
  CHECK(acts[2].dwHow == DIAH_DEFAULT && acts[3].dwHow == DIAH_DEFAULT);

  CHECK(IDirectInputDevice8_Release(joy) == 0);
  CHECK(IDirectInput8_ConfigureDevices(di, NULL, NULL, DICD_DEFAULT, NULL) == DIERR_INVALIDPARAM);
  CHECK(IDirectInput8_Release(di) == 0);
  SgfxDestroyWindow(hwnd);
}

/* Runs the tests. */
int main(void) {
  LPDIRECTINPUT8A di;
  sgfx_input_reset();
  test_create();
  CHECK(DirectInput8Create(NULL, 0x0800, &IID_IDirectInput8A, (LPVOID *)&di, NULL) == DI_OK);
  test_keyboard_actions(di);
  CHECK(IDirectInput8_Release(di) == 0);
  test_genre_actions();
  return DONE("dinput8");
}
