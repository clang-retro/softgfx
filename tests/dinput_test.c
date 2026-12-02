/* dinput_test.c - tests of DirectInput. The memory back end has no
 * input devices: the tests send the input through the input core
 * (sgfx_input_key and the other functions of sgfx_int.h).
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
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

/* Counts the devices of each type. */
static BOOL CALLBACK count_devices(LPCDIDEVICEINSTANCEA info, LPVOID ctx) {
  enum_data *e = (enum_data *)ctx;
  e->count++;
  switch (GET_DIDEVICE_TYPE(info->dwDevType)) {
  case DIDEVTYPE_MOUSE:
    e->mice++;
    break;
  case DIDEVTYPE_KEYBOARD:
    e->keyboards++;
    break;
  case DIDEVTYPE_JOYSTICK:
    e->joysticks++;
    e->joy = info->guidInstance;
    break;
  }
  return DIENUM_CONTINUE;
}

/* Stops after the first device. */
static BOOL CALLBACK stop_first(LPCDIDEVICEINSTANCEA info, LPVOID ctx) {
  (void)info;
  (*(int *)ctx)++;
  return DIENUM_STOP;
}

/* Counts the objects that EnumObjects gives. */
static BOOL CALLBACK count_objects(LPCDIDEVICEOBJECTINSTANCEA info, LPVOID ctx) {
  (void)info;
  (*(int *)ctx)++;
  return DIENUM_CONTINUE;
}

/* Sets a DWORD property of the device (DIPH_DEVICE). */
static HRESULT set_dword(LPDIRECTINPUTDEVICEA dev, REFGUID prop, DWORD how, DWORD obj, DWORD v) {
  DIPROPDWORD p;
  p.diph.dwSize = sizeof(p);
  p.diph.dwHeaderSize = sizeof(p.diph);
  p.diph.dwObj = obj;
  p.diph.dwHow = how;
  p.dwData = v;
  return IDirectInputDevice_SetProperty(dev, prop, &p.diph);
}

/* Gives a DWORD property of the device, or 0xDEADBEEF on failure. */
static DWORD get_dword(LPDIRECTINPUTDEVICEA dev, REFGUID prop, DWORD how, DWORD obj) {
  DIPROPDWORD p;
  p.diph.dwSize = sizeof(p);
  p.diph.dwHeaderSize = sizeof(p.diph);
  p.diph.dwObj = obj;
  p.diph.dwHow = how;
  p.dwData = 0;
  if (IDirectInputDevice_GetProperty(dev, prop, &p.diph) != DI_OK)
    return 0xDEADBEEFUL;
  return p.dwData;
}

/* Tests the creation of DirectInput, its interfaces and the device
 * enumeration. */
static void test_create(void) {
  LPDIRECTINPUTA di;
  LPDIRECTINPUT2A di2;
  LPDIRECTINPUT7A di7;
  LPDIRECTINPUTDEVICEA dev;
  LPDIRECTINPUTDEVICE7A dev7;
  enum_data e;
  int n = 0;
  CHECK(DirectInputCreateA(NULL, 0x0800, &di, NULL) == DIERR_OLDDIRECTINPUTVERSION);
  CHECK(DirectInputCreateA(NULL, 0x0300, &di, NULL) == DI_OK);
  CHECK(IDirectInput_QueryInterface(di, &IID_IDirectInput2A, (LPVOID *)&di2) == DI_OK);
  CHECK(IDirectInput2_FindDevice(di2, &GUID_Joystick, "none", NULL) == DIERR_INVALIDPARAM);
  CHECK(IDirectInput2_Release(di2) == 1);
  CHECK(IDirectInput_QueryInterface(di, &IID_IDirectInput7A, (LPVOID *)&di7) == DI_OK);
  CHECK(IDirectInput7_CreateDeviceEx(di7, &GUID_SysMouse, &IID_IDirectInputDevice7A,
                                     (LPVOID *)&dev7, NULL) == DI_OK);
  IDirectInputDevice7_Release(dev7);
  CHECK(IDirectInput7_Release(di7) == 1);

  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput_EnumDevices(di, 0, count_devices, &e, DIEDFL_ATTACHEDONLY) == DI_OK);
  CHECK(e.count == 2 && e.mice == 1 && e.keyboards == 1 && e.joysticks == 0);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput_EnumDevices(di, DIDEVTYPE_KEYBOARD, count_devices, &e, 0) == DI_OK);
  CHECK(e.count == 1 && e.keyboards == 1);
  CHECK(IDirectInput_EnumDevices(di, 0, stop_first, &n, 0) == DI_OK);
  CHECK(n == 1);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput_EnumDevices(di, 0, count_devices, &e, DIEDFL_FORCEFEEDBACK) == DI_OK);
  CHECK(e.count == 0);

  CHECK(IDirectInput_GetDeviceStatus(di, &GUID_SysKeyboard) == DI_OK);
  CHECK(IDirectInput_GetDeviceStatus(di, &GUID_Joystick) == DI_NOTATTACHED);
  CHECK(IDirectInput_CreateDevice(di, &GUID_Joystick, &dev, NULL) == DIERR_DEVICENOTREG);
  CHECK(IDirectInput_Release(di) == 0);

  CHECK(DirectInputCreateEx(NULL, 0x0700, &IID_IDirectInput7A, (LPVOID *)&di7, NULL) == DI_OK);
  CHECK(IDirectInput7_Release(di7) == 0);
}

/* Tests the keyboard: the state, the buffer, the objects and the
 * properties. */
static void test_keyboard(LPDIRECTINPUTA di) {
  LPDIRECTINPUTDEVICEA kb, kb2;
  LPDIRECTINPUTDEVICE2A kb7;
  BYTE state[256];
  DIDEVICEOBJECTDATA data[8];
  DIDEVICEOBJECTINSTANCEA oi;
  DIDEVICEINSTANCEA info;
  DIDEVCAPS caps;
  DWORD n;
  int count = 0;
  HWND hwnd = SgfxCreateWindow("dinput", 64, 64);

  CHECK(IDirectInput_CreateDevice(di, &GUID_SysKeyboard, &kb, NULL) == DI_OK);
  CHECK(IDirectInputDevice_GetDeviceState(kb, sizeof(state), state) == DIERR_NOTACQUIRED);
  CHECK(IDirectInputDevice_Acquire(kb) == DIERR_INVALIDPARAM);
  CHECK(IDirectInputDevice_SetCooperativeLevel(kb, hwnd, DISCL_EXCLUSIVE | DISCL_NONEXCLUSIVE |
                                                             DISCL_FOREGROUND) ==
        DIERR_INVALIDPARAM);
  CHECK(IDirectInputDevice_SetCooperativeLevel(kb, hwnd, DISCL_EXCLUSIVE | DISCL_BACKGROUND) ==
        DIERR_UNSUPPORTED);
  CHECK(IDirectInputDevice_SetCooperativeLevel(kb, hwnd, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND) ==
        DI_OK);
  CHECK(IDirectInputDevice_SetDataFormat(kb, &c_dfDIKeyboard) == DI_OK);
  CHECK(set_dword(kb, DIPROP_BUFFERSIZE, DIPH_DEVICE, 0, 4) == DI_OK);
  CHECK(get_dword(kb, DIPROP_BUFFERSIZE, DIPH_DEVICE, 0) == 4);

  caps.dwSize = sizeof(caps);
  CHECK(IDirectInputDevice_GetCapabilities(kb, &caps) == DI_OK);
  CHECK(GET_DIDEVICE_TYPE(caps.dwDevType) == DIDEVTYPE_KEYBOARD);
  CHECK(caps.dwButtons > 100 && caps.dwAxes == 0 && (caps.dwFlags & DIDC_ATTACHED));
  info.dwSize = sizeof(info);
  CHECK(IDirectInputDevice_GetDeviceInfo(kb, &info) == DI_OK);
  CHECK(memcmp(&info.guidInstance, &GUID_SysKeyboard, sizeof(GUID)) == 0);
  CHECK(IDirectInputDevice_EnumObjects(kb, count_objects, &count, DIDFT_AXIS) == DI_OK);
  CHECK(count == 0);
  CHECK(IDirectInputDevice_EnumObjects(kb, count_objects, &count, DIDFT_BUTTON) == DI_OK);
  CHECK(count == (int)caps.dwButtons);
  oi.dwSize = sizeof(oi);
  CHECK(IDirectInputDevice_GetObjectInfo(kb, &oi, DIK_SPACE, DIPH_BYOFFSET) == DI_OK);
  CHECK(strcmp(oi.tszName, "Space") == 0 && oi.dwOfs == DIK_SPACE);
  CHECK(DIDFT_GETINSTANCE(oi.dwType) == DIK_SPACE && (oi.dwType & DIDFT_PSHBUTTON));
  CHECK(IDirectInputDevice_GetObjectInfo(kb, &oi, DIDFT_BUTTON | DIDFT_MAKEINSTANCE(DIK_UP),
                                         DIPH_BYID) == DI_OK);
  CHECK(strcmp(oi.tszName, "Up") == 0);

  /* Input before Acquire does not go into the buffer. */
  sgfx_input_key(DIK_Q, 1);
  sgfx_input_key(DIK_Q, 0);
  CHECK(IDirectInputDevice_Acquire(kb) == DI_OK);
  CHECK(IDirectInputDevice_Acquire(kb) == DI_NOEFFECT);
  CHECK(set_dword(kb, DIPROP_BUFFERSIZE, DIPH_DEVICE, 0, 8) == DIERR_ACQUIRED);
  CHECK(IDirectInputDevice_SetDataFormat(kb, &c_dfDIKeyboard) == DIERR_ACQUIRED);

  sgfx_input_key(DIK_A, 1);
  sgfx_input_key(DIK_A, 1); /* a repeat: no change */
  sgfx_input_key(DIK_LEFT, 1);
  CHECK(IDirectInputDevice_GetDeviceState(kb, 255, state) == DIERR_INVALIDPARAM);
  CHECK(IDirectInputDevice_GetDeviceState(kb, sizeof(state), state) == DI_OK);
  CHECK(state[DIK_A] == 0x80 && state[DIK_LEFT] == 0x80 && state[DIK_B] == 0 && state[DIK_Q] == 0);

  n = 8;
  CHECK(IDirectInputDevice_GetDeviceData(kb, sizeof(data[0]), data, &n, DIGDD_PEEK) == DI_OK);
  CHECK(n == 2);
  CHECK(data[0].dwOfs == DIK_A && data[0].dwData == 0x80);
  CHECK(data[1].dwOfs == DIK_LEFT && data[1].dwData == 0x80);
  CHECK(DISEQUENCE_COMPARE(data[0].dwSequence, <, data[1].dwSequence));
  n = 1;
  CHECK(IDirectInputDevice_GetDeviceData(kb, sizeof(data[0]), data, &n, 0) == DI_OK);
  CHECK(n == 1 && data[0].dwOfs == DIK_A);
  n = 8;
  CHECK(IDirectInputDevice_GetDeviceData(kb, sizeof(data[0]), data, &n, 0) == DI_OK);
  CHECK(n == 1 && data[0].dwOfs == DIK_LEFT);

  /* Six changes in a buffer of four: an overflow. */
  sgfx_input_key(DIK_A, 0);
  sgfx_input_key(DIK_LEFT, 0);
  sgfx_input_key(DIK_1, 1);
  sgfx_input_key(DIK_1, 0);
  sgfx_input_key(DIK_2, 1);
  sgfx_input_key(DIK_2, 0);
  n = 8;
  CHECK(IDirectInputDevice_GetDeviceData(kb, sizeof(data[0]), data, &n, 0) == DI_BUFFEROVERFLOW);
  CHECK(n == 4 && data[0].dwOfs == DIK_1 && data[3].dwOfs == DIK_2 && data[3].dwData == 0);
  /* Flush. */
  sgfx_input_key(DIK_3, 1);
  n = INFINITE;
  CHECK(IDirectInputDevice_GetDeviceData(kb, sizeof(data[0]), NULL, &n, 0) == DI_OK);
  CHECK(n == 1);
  n = 8;
  CHECK(IDirectInputDevice_GetDeviceData(kb, sizeof(data[0]), data, &n, 0) == DI_OK);
  CHECK(n == 0);
  sgfx_input_key(DIK_3, 0);

  /* An exclusive device keeps the other devices of its type out. */
  CHECK(IDirectInput_CreateDevice(di, &GUID_SysKeyboard, &kb2, NULL) == DI_OK);
  CHECK(IDirectInputDevice_SetDataFormat(kb2, &c_dfDIKeyboard) == DI_OK);
  CHECK(IDirectInputDevice_SetCooperativeLevel(kb2, hwnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND) ==
        DI_OK);
  CHECK(IDirectInputDevice_Acquire(kb2) == DI_OK);
  CHECK(IDirectInputDevice_Unacquire(kb) == DI_OK);
  CHECK(IDirectInputDevice_Unacquire(kb) == DI_NOEFFECT);
  CHECK(IDirectInputDevice_SetCooperativeLevel(kb, hwnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND) ==
        DI_OK);
  CHECK(IDirectInputDevice_Acquire(kb) == DIERR_OTHERAPPHASPRIO);
  CHECK(IDirectInputDevice_Unacquire(kb2) == DI_OK);
  CHECK(IDirectInputDevice_Acquire(kb) == DI_OK);
  IDirectInputDevice_Release(kb2);

  /* The newer interfaces of the device. */
  CHECK(IDirectInputDevice_QueryInterface(kb, &IID_IDirectInputDevice2A, (LPVOID *)&kb7) == DI_OK);
  CHECK(IDirectInputDevice2_Poll(kb7) == DI_NOEFFECT);
  CHECK(IDirectInputDevice2_GetForceFeedbackState(kb7, &n) == DIERR_UNSUPPORTED);
  IDirectInputDevice2_Release(kb7);

#ifndef SGFX_WINDOWS
  {
    /* The device signals its event for each change. */
    HANDLE ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    CHECK(ev != NULL);
    CHECK(IDirectInputDevice_SetEventNotification(kb, ev) == DIERR_ACQUIRED);
    IDirectInputDevice_Unacquire(kb);
    CHECK(IDirectInputDevice_SetEventNotification(kb, ev) == DI_OK);
    CHECK(IDirectInputDevice_Acquire(kb) == DI_OK);
    CHECK(WaitForSingleObject(ev, 0) == WAIT_TIMEOUT);
    sgfx_input_key(DIK_SPACE, 1);
    CHECK(WaitForSingleObject(ev, 0) == WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(ev, 0) == WAIT_TIMEOUT);
    sgfx_input_key(DIK_SPACE, 0);
    IDirectInputDevice_Unacquire(kb);
    CHECK(IDirectInputDevice_SetEventNotification(kb, NULL) == DI_OK);
    CloseHandle(ev);
  }
#endif

  CHECK(IDirectInputDevice_Release(kb) == 0);
  SgfxDestroyWindow(hwnd);
}

/* Tests the mouse: relative and absolute axes, the wheel, the buttons
 * and the buffer. */
static void test_mouse(LPDIRECTINPUTA di) {
  LPDIRECTINPUTDEVICEA m;
  DIMOUSESTATE ms;
  DIMOUSESTATE2 ms2;
  DIDEVICEOBJECTDATA data[8];
  DWORD n;
  CHECK(IDirectInput_CreateDevice(di, &GUID_SysMouse, &m, NULL) == DI_OK);
  CHECK(IDirectInputDevice_SetDataFormat(m, &c_dfDIMouse) == DI_OK);
  CHECK(get_dword(m, DIPROP_AXISMODE, DIPH_DEVICE, 0) == DIPROPAXISMODE_REL);
  CHECK(get_dword(m, DIPROP_GRANULARITY, DIPH_BYOFFSET, DIMOFS_Z) == 120);
  CHECK(set_dword(m, DIPROP_BUFFERSIZE, DIPH_DEVICE, 0, 16) == DI_OK);
  CHECK(IDirectInputDevice_Acquire(m) == DI_OK);
  sgfx_input_mouse_move(5, -3, 0);
  sgfx_input_mouse_move(2, 0, 120);
  sgfx_input_mouse_button(1, 1);
  CHECK(IDirectInputDevice_GetDeviceState(m, sizeof(ms), &ms) == DI_OK);
  CHECK(ms.lX == 7 && ms.lY == -3 && ms.lZ == 120);
  CHECK(ms.rgbButtons[0] == 0 && ms.rgbButtons[1] == 0x80);
  CHECK(IDirectInputDevice_GetDeviceState(m, sizeof(ms), &ms) == DI_OK);
  CHECK(ms.lX == 0 && ms.lY == 0 && ms.lZ == 0 && ms.rgbButtons[1] == 0x80);
  n = 8;
  CHECK(IDirectInputDevice_GetDeviceData(m, sizeof(data[0]), data, &n, 0) == DI_OK);
  CHECK(n == 5);
  CHECK(data[0].dwOfs == DIMOFS_X && (LONG)data[0].dwData == 5);
  CHECK(data[1].dwOfs == DIMOFS_Y && (LONG)data[1].dwData == -3);
  CHECK(data[2].dwOfs == DIMOFS_X && data[2].dwData == 2);
  CHECK(data[3].dwOfs == DIMOFS_Z && data[3].dwData == 120);
  CHECK(data[4].dwOfs == DIMOFS_BUTTON1 && data[4].dwData == 0x80);
  sgfx_input_mouse_button(1, 0);

  /* Absolute axes: the position goes on from the movements. */
  CHECK(IDirectInputDevice_Unacquire(m) == DI_OK);
  CHECK(set_dword(m, DIPROP_AXISMODE, DIPH_DEVICE, 0, DIPROPAXISMODE_ABS) == DI_OK);
  CHECK(IDirectInputDevice_SetDataFormat(m, &c_dfDIMouse2) == DI_OK);
  CHECK(set_dword(m, DIPROP_AXISMODE, DIPH_DEVICE, 0, DIPROPAXISMODE_ABS) == DI_OK);
  CHECK(IDirectInputDevice_Acquire(m) == DI_OK);
  sgfx_input_mouse_move(10, 4, 0);
  sgfx_input_mouse_button(5, 1);
  CHECK(IDirectInputDevice_GetDeviceState(m, sizeof(ms2), &ms2) == DI_OK);
  CHECK(ms2.lX == 17 && ms2.lY == 1 && ms2.rgbButtons[5] == 0x80);
  sgfx_input_mouse_button(5, 0);
  CHECK(IDirectInputDevice_Release(m) == 0);
}

/* A data format of a program: two axes and one button. */
typedef struct my_state {
  LONG y;
  LONG x;
  BYTE fire;
  BYTE pad[3];
} my_state;

static DIOBJECTDATAFORMAT my_objs[] = {
    {&GUID_XAxis, 4, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0},
    {&GUID_YAxis, 0, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0},
    {NULL, 8, DIDFT_BUTTON | DIDFT_MAKEINSTANCE(2), 0},
};
static const DIDATAFORMAT my_format = {sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT),
                                       DIDF_ABSAXIS, sizeof(my_state), 3, my_objs};

static DIOBJECTDATAFORMAT bad_objs[] = {
    {&GUID_RzAxis, 0, DIDFT_AXIS | DIDFT_ANYINSTANCE, 0},
};
static const DIDATAFORMAT bad_format = {sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT),
                                        DIDF_ABSAXIS, 4, 1, bad_objs};

/* Tests a joystick of the input core: the enumeration, the scale of the
 * axes, the dead zone, the saturation, the POVs and a data format of the
 * program. */
static void test_joystick(void) {
  LPDIRECTINPUTA di;
  LPDIRECTINPUTDEVICEA j;
  LPDIRECTINPUTDEVICE2A j2;
  DIJOYSTATE js;
  my_state st;
  DIDEVCAPS caps;
  DIPROPRANGE range;
  enum_data e;
  sgfx_input_joy_attach(1, "Test Pad", 3, 6, 1);
  CHECK(DirectInputCreateA(NULL, 0x0500, &di, NULL) == DI_OK);
  memset(&e, 0, sizeof(e));
  CHECK(IDirectInput_EnumDevices(di, DIDEVTYPE_JOYSTICK, count_devices, &e, 0) == DI_OK);
  CHECK(e.count == 1 && e.joysticks == 1);
  CHECK(IDirectInput_GetDeviceStatus(di, &e.joy) == DI_OK);
  CHECK(IDirectInput_CreateDevice(di, &e.joy, &j, NULL) == DI_OK);
  caps.dwSize = sizeof(caps);
  CHECK(IDirectInputDevice_GetCapabilities(j, &caps) == DI_OK);
  CHECK(caps.dwAxes == 3 && caps.dwButtons == 6 && caps.dwPOVs == 1);
  CHECK(caps.dwFlags & DIDC_POLLEDDATAFORMAT);
  CHECK(GET_DIDEVICE_TYPE(caps.dwDevType) == DIDEVTYPE_JOYSTICK);

  CHECK(IDirectInputDevice_SetDataFormat(j, &c_dfDIJoystick) == DI_OK);
  CHECK(IDirectInputDevice_Acquire(j) == DI_OK);
  sgfx_input_joy_axis(1, 0, -32768);
  sgfx_input_joy_axis(1, 1, 32767);
  sgfx_input_joy_button(1, 3, 1);
  sgfx_input_joy_pov(1, 0, 9000);
  CHECK(IDirectInputDevice_GetDeviceState(j, sizeof(js), &js) == DI_OK);
  CHECK(js.lX == 0 && js.lY == 65535 && js.lZ == 32768);
  CHECK(js.rgbButtons[3] == 0x80 && js.rgbButtons[0] == 0);
  CHECK(js.rgdwPOV[0] == 9000 && js.rgdwPOV[1] == 0xFFFFFFFFUL && js.rgdwPOV[3] == 0xFFFFFFFFUL);
  CHECK(js.lRx == 0 && js.rglSlider[1] == 0);

  /* The range, the dead zone and the saturation. */
  range.diph.dwSize = sizeof(range);
  range.diph.dwHeaderSize = sizeof(range.diph);
  range.diph.dwObj = 0;
  range.diph.dwHow = DIPH_DEVICE;
  range.lMin = -1000;
  range.lMax = 1000;
  CHECK(IDirectInputDevice_SetProperty(j, DIPROP_RANGE, &range.diph) == DIERR_ACQUIRED);
  IDirectInputDevice_Unacquire(j);
  CHECK(IDirectInputDevice_SetProperty(j, DIPROP_RANGE, &range.diph) == DI_OK);
  CHECK(set_dword(j, DIPROP_DEADZONE, DIPH_BYOFFSET, DIJOFS_X, 1000) == DI_OK);
  CHECK(set_dword(j, DIPROP_SATURATION, DIPH_BYOFFSET, DIJOFS_X, 9000) == DI_OK);
  CHECK(set_dword(j, DIPROP_DEADZONE, DIPH_BYOFFSET, DIJOFS_RX, 1000) == DIERR_OBJECTNOTFOUND);
  CHECK(get_dword(j, DIPROP_DEADZONE, DIPH_BYOFFSET, DIJOFS_X) == 1000);
  CHECK(get_dword(j, DIPROP_DEADZONE, DIPH_BYOFFSET, DIJOFS_Y) == 0);
  CHECK(IDirectInputDevice_Acquire(j) == DI_OK);
  sgfx_input_joy_axis(1, 0, 2000);  /* in the dead zone */
  sgfx_input_joy_axis(1, 1, -16384); /* half */
  CHECK(IDirectInputDevice_GetDeviceState(j, sizeof(js), &js) == DI_OK);
  CHECK(js.lX == 0 && js.lY == -500);
  sgfx_input_joy_axis(1, 0, 31000); /* past the saturation */
  CHECK(IDirectInputDevice_GetDeviceState(j, sizeof(js), &js) == DI_OK);
  CHECK(js.lX == 1000);
  CHECK(IDirectInputDevice_QueryInterface(j, &IID_IDirectInputDevice2A, (LPVOID *)&j2) == DI_OK);
  CHECK(IDirectInputDevice2_Poll(j2) == DI_OK);
  IDirectInputDevice2_Release(j2);

  /* A data format of the program. */
  IDirectInputDevice_Unacquire(j);
  CHECK(IDirectInputDevice_SetDataFormat(j, &bad_format) == DIERR_INVALIDPARAM);
  CHECK(IDirectInputDevice_SetDataFormat(j, &my_format) == DI_OK);
  CHECK(IDirectInputDevice_Acquire(j) == DI_OK);
  sgfx_input_joy_button(1, 2, 1);
  CHECK(IDirectInputDevice_GetDeviceState(j, sizeof(st), &st) == DI_OK);
  CHECK(st.x == 1000 && st.y == -500 && st.fire == 0x80);
  CHECK(IDirectInputDevice_Release(j) == 0);
  CHECK(IDirectInput_Release(di) == 0);
}

/* Runs the tests. */
int main(void) {
  LPDIRECTINPUTA di;
  sgfx_input_reset();
  test_create();
  CHECK(DirectInputCreateA(NULL, DIRECTINPUT_VERSION, &di, NULL) == DI_OK);
  test_keyboard(di);
  test_mouse(di);
  CHECK(IDirectInput_Release(di) == 0);
  test_joystick();
  return DONE("dinput");
}
