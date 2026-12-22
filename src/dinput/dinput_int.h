/* dinput_int.h - the internal types of DirectInput in softgfx.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_DINPUT_INT_H
#define SGFX_DINPUT_INT_H

#include <stddef.h>

/* The library is built with the types of DirectInput 8. It accepts the
 * smaller structures of the older versions too. */
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include "../../include/dinput.h"
#include "../sgfx_int.h"

/* Gives the object that holds the interface member m at the pointer p. */
#define DI_CONTAINER(p, type, m) ((type *)(void *)((char *)(p) - offsetof(type, m)))

/* A DirectInput object. iface7 is the main interface; iface1 and iface2
 * are the older interfaces of the same object. An object of version
 * 0x0800 or more gives only iface8. */
typedef struct di_object {
  IDirectInput7A iface7;
  IDirectInputA iface1;
  IDirectInput2A iface2;
  IDirectInput8A iface8;
  ULONG ref;
  DWORD version;
} di_object;

/* One object of a device: a key, an axis, a button or a POV. */
typedef struct di_obj {
  const GUID *guid; /* the type: GUID_Key, GUID_XAxis, ... */
  DWORD type;       /* DIDFT_ type and instance */
  DWORD flags;      /* DIDOI_ flags */
  DWORD native;     /* the offset in the native data format */
  int kind;         /* SGFX_IN_KEY, SGFX_IN_MOUSE_AXIS, ... */
  int index;        /* the key code, or the axis, button or POV number */
  UINT_PTR appdata; /* DIPROP_APPDATA, or the uAppData of its action */
  char name[24];
} di_obj;

/* The settings of a joystick axis. */
typedef struct di_axis {
  LONG min, max;
  DWORD dead, sat; /* 0 to 10000 */
} di_axis;

/* A DirectInput device. */
typedef struct di_device {
  IDirectInputDevice7A iface7;
  IDirectInputDeviceA iface1;
  IDirectInputDevice2A iface2;
  IDirectInputDevice8A iface8; /* the only interface of version 0x0800 */
  ULONG ref;
  di_object *di;
  struct di_device *next; /* the list of all the devices */
  int type;               /* DIDEVTYPE_KEYBOARD, _MOUSE or _JOYSTICK */
  int unit;               /* the joystick number */
  GUID guid;              /* the instance GUID */
  di_obj *objs;
  int nobjs;
  long *ofs; /* the offset of each object in the data format, or -1 */
  DWORD data_size;
  int has_format;
  long pov_fill[8]; /* the POVs of the format with no object */
  int npov_fill;
  int abs_axes; /* the mouse axes give positions */
  int acquired;
  DWORD coop;
  HWND hwnd;
  HANDLE event;
  di_axis axis[SGFX_JOY_AXES];
  long mouse_pos[3]; /* the positions of the mouse axes */
  long mouse_acc[3]; /* the movement since the last GetDeviceState */
  DWORD calib;       /* DIPROP_CALIBRATIONMODE */
  /* The buffer of the device: a ring of buf_size items. */
  DIDEVICEOBJECTDATA *buf;
  DWORD buf_size, buf_head, buf_count;
  int overflow;
} di_device;

/* Gives 1 when the two GUIDs are equal. */
int di_guid_equal(const GUID *a, const GUID *b);

/* Gives the device type (DIDEVTYPE_ value) and the joystick number of
 * the instance GUID g, or 0 when no device has that GUID. */
int di_device_of_guid(const GUID *g, int *unit);

/* Fills the description of device type and unit for EnumDevices and
 * GetDeviceInfo. size is sizeof(DIDEVICEINSTANCE_DX3A) or
 * sizeof(DIDEVICEINSTANCEA). */
void di_device_info(int type, int unit, DWORD version, DIDEVICEINSTANCEA *out, DWORD size);

/* Makes a device of the given type for the DirectInput object di.
 * Gives the device through its IDirectInputDevice7A interface. */
HRESULT di_device_create(di_object *di, int type, int unit, di_device **out);

/* Makes the device with the instance GUID guid for di. Gives its
 * interface riid in *out. */
HRESULT di_create_device(di_object *di, REFGUID guid, REFIID riid, LPVOID *out, LPUNKNOWN outer);

/* Sets the data format of the device, as SetDataFormat does. */
HRESULT di_device_set_format(di_device *d, LPCDIDATAFORMAT df);

/* Sets the number of items of the buffer of the device. */
HRESULT di_device_set_buffer(di_device *d, DWORD items);

/* Gives the object of the device that obj selects: by its offset in the
 * data format (DIPH_BYOFFSET) or by its type and instance (DIPH_BYID). */
di_obj *di_device_find_obj(di_device *d, DWORD obj, DWORD how);

/* The action mapping methods of IDirectInputDevice8 (action.c). */
HRESULT di_build_action_map(di_device *d, LPDIACTIONFORMATA af, LPCSTR user, DWORD flags);
HRESULT di_set_action_map(di_device *d, LPDIACTIONFORMATA af, LPCSTR user, DWORD flags);
HRESULT di_get_image_info(di_device *d, LPDIDEVICEIMAGEINFOHEADERA h);

/* The action mapping methods of IDirectInput8 (action.c). */
HRESULT di_enum_by_semantics(di_object *di, LPCSTR user, LPDIACTIONFORMATA af,
                             LPDIENUMDEVICESBYSEMANTICSCBA cb, LPVOID ctx, DWORD flags);
HRESULT di_configure_devices(di_object *di, LPDICONFIGUREDEVICESCALLBACK cb,
                             LPDICONFIGUREDEVICESPARAMSA params, DWORD flags, LPVOID ctx);

/* Adds a reference to the DirectInput object. */
void di_object_addref(di_object *di);
/* Removes a reference from the DirectInput object. */
void di_object_release(di_object *di);

#endif
