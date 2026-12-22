/* dinput.c - IDirectInput (1, 2, 7 and 8) of softgfx and the functions
 * that make it.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dinput_int.h"

/* The IID of IUnknown: {00000000-0000-0000-C000-000000000046}. */
static const GUID iid_unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

/* Gives the DirectInput object of its main interface. */
#define DI(p) DI_CONTAINER(p, di_object, iface7)

/* Adds a reference to the DirectInput object. */
void di_object_addref(di_object *di) {
  di->ref++;
}

/* Removes a reference. Frees the object after the last one. */
void di_object_release(di_object *di) {
  if (--di->ref)
    return;
  sgfx_input_close();
  free(di);
}

/* Gives the object for IUnknown and the DirectInput interfaces. An
 * object of DirectInput 8 gives only IDirectInput8; the other objects
 * give the interfaces 1, 2 and 7. */
static HRESULT STDMETHODCALLTYPE di_QueryInterface(IDirectInput7A FAR *This, REFIID riid,
                                                   LPVOID FAR *ppv) {
  di_object *di = DI(This);
  const GUID *g = (const GUID *)riid;
  if (!ppv)
    return E_POINTER;
  if (di->version >= 0x0800) {
    if (di_guid_equal(g, &iid_unknown) || di_guid_equal(g, &IID_IDirectInput8A))
      *ppv = &di->iface8;
    else {
      *ppv = NULL;
      return E_NOINTERFACE;
    }
  } else if (di_guid_equal(g, &iid_unknown) || di_guid_equal(g, &IID_IDirectInputA))
    *ppv = &di->iface1;
  else if (di_guid_equal(g, &IID_IDirectInput2A))
    *ppv = &di->iface2;
  else if (di_guid_equal(g, &IID_IDirectInput7A))
    *ppv = &di->iface7;
  else {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  di->ref++;
  return DI_OK;
}

/* Adds a reference. */
static ULONG STDMETHODCALLTYPE di_AddRef(IDirectInput7A FAR *This) {
  return ++DI(This)->ref;
}

/* Removes a reference. */
static ULONG STDMETHODCALLTYPE di_Release(IDirectInput7A FAR *This) {
  di_object *di = DI(This);
  ULONG r = di->ref - 1;
  di_object_release(di);
  return r;
}

/* Makes the device with the instance GUID guid. Gives its interface
 * riid in *out. */
HRESULT di_create_device(di_object *di, REFGUID guid, REFIID riid, LPVOID *out,
                             LPUNKNOWN outer) {
  di_device *d;
  int type, unit;
  HRESULT hr;
  if (!out)
    return DIERR_INVALIDPARAM;
  *out = NULL;
  if (!guid)
    return DIERR_INVALIDPARAM;
  if (outer)
    return DIERR_NOAGGREGATION;
  sgfx_input_poll(0);
  type = di_device_of_guid((const GUID *)guid, &unit);
  if (!type)
    return DIERR_DEVICENOTREG;
  hr = di_device_create(di, type, unit, &d);
  if (hr != DI_OK)
    return hr;
  hr = d->iface7.lpVtbl->QueryInterface(&d->iface7, riid, out);
  d->iface7.lpVtbl->Release(&d->iface7);
  return hr;
}

/* Makes a device and gives its IDirectInputDevice interface. */
static HRESULT STDMETHODCALLTYPE di_CreateDevice(IDirectInput7A FAR *This, REFGUID guid,
                                                 LPDIRECTINPUTDEVICEA *out, LPUNKNOWN outer) {
  return di_create_device(DI(This), guid, &IID_IDirectInputDeviceA, (LPVOID *)out, outer);
}

/* Calls cb for each device whose type (DIDEVTYPE_ value) has its bit
 * set in types. The order is the mouse, the keyboard, then the
 * joysticks. With DIEDFL_FORCEFEEDBACK, no device is given. */
static HRESULT enum_devices(di_object *di, unsigned types, LPDIENUMDEVICESCALLBACKA cb, LPVOID ctx,
                            DWORD flags) {
  static const int order[] = {DIDEVTYPE_MOUSE, DIDEVTYPE_KEYBOARD, DIDEVTYPE_JOYSTICK};
  DWORD size =
      di->version < 0x0500 ? sizeof(DIDEVICEINSTANCE_DX3A) : sizeof(DIDEVICEINSTANCEA);
  int k, j;
  /* No device has force feedback. */
  if (flags & DIEDFL_FORCEFEEDBACK)
    return DI_OK;
  sgfx_input_poll(0);
  for (k = 0; k < 3; k++) {
    int type = order[k];
    if (!(types & (1u << type)))
      continue;
    for (j = 0; j < (type == DIDEVTYPE_JOYSTICK ? SGFX_MAX_JOY : 1); j++) {
      DIDEVICEINSTANCEA info;
      if (type == DIDEVTYPE_JOYSTICK && !sgfx_input_joy(j))
        continue;
      di_device_info(type, j, di->version, &info, size);
      if (cb(&info, ctx) == DIENUM_STOP)
        return DI_OK;
    }
  }
  return DI_OK;
}

/* The bits of enum_devices for each device. */
#define ALL_TYPES ((1u << DIDEVTYPE_MOUSE) | (1u << DIDEVTYPE_KEYBOARD) | (1u << DIDEVTYPE_JOYSTICK))

/* Calls cb for each device of the type dev_type (0 for all). */
static HRESULT STDMETHODCALLTYPE di_EnumDevices(IDirectInput7A FAR *This, DWORD dev_type,
                                                LPDIENUMDEVICESCALLBACKA cb, LPVOID ctx,
                                                DWORD flags) {
  DWORD want = GET_DIDEVICE_TYPE(dev_type);
  if (!cb)
    return DIERR_INVALIDPARAM;
  if (flags & ~(DWORD)(DIEDFL_ATTACHEDONLY | DIEDFL_FORCEFEEDBACK))
    return DIERR_INVALIDPARAM;
  if (want > DIDEVTYPE_JOYSTICK)
    return DIERR_INVALIDPARAM;
  return enum_devices(DI(This), want ? 1u << want : ALL_TYPES, cb, ctx, flags);
}

/* Gives DI_OK when the device is attached, DI_NOTATTACHED when it is
 * not. */
static HRESULT STDMETHODCALLTYPE di_GetDeviceStatus(IDirectInput7A FAR *This, REFGUID guid) {
  int unit;
  (void)This;
  if (!guid)
    return DIERR_INVALIDPARAM;
  sgfx_input_poll(0);
  if (di_device_of_guid((const GUID *)guid, &unit))
    return DI_OK;
  {
    GUID g = *(const GUID *)guid;
    g.Data4[7] = 0;
    /* A joystick GUID of softgfx that is not attached now. */
    if (di_guid_equal(&g, &GUID_Joystick))
      return DI_NOTATTACHED;
  }
  return DIERR_DEVICENOTREG;
}

/* softgfx has no control panel. Gives DI_OK. */
static HRESULT STDMETHODCALLTYPE di_RunControlPanel(IDirectInput7A FAR *This, HWND hwnd,
                                                    DWORD flags) {
  (void)This;
  (void)hwnd;
  return flags ? DIERR_INVALIDPARAM : DI_OK;
}

/* The object is initialized when it is made. Gives DI_OK when version
 * is a version of the interface. */
static HRESULT STDMETHODCALLTYPE di_Initialize(IDirectInput7A FAR *This, HINSTANCE inst,
                                               DWORD version) {
  (void)inst;
  if (DI(This)->version >= 0x0800 ? version < 0x0800 : version > 0x0700)
    return version < 0x0300 ? DIERR_BETADIRECTINPUTVERSION : DIERR_OLDDIRECTINPUTVERSION;
  return DI_OK;
}

/* softgfx finds no devices by their name. Gives DIERR_DEVICENOTREG. */
static HRESULT STDMETHODCALLTYPE di_FindDevice(IDirectInput7A FAR *This, REFGUID cls, LPCSTR name,
                                               LPGUID out) {
  (void)This;
  (void)cls;
  if (!name || !out)
    return DIERR_INVALIDPARAM;
  return DIERR_DEVICENOTREG;
}

/* Makes a device and gives its interface riid. */
static HRESULT STDMETHODCALLTYPE di_CreateDeviceEx(IDirectInput7A FAR *This, REFGUID guid,
                                                   REFIID riid, LPVOID *out, LPUNKNOWN outer) {
  return di_create_device(DI(This), guid, riid, out, outer);
}

/* Gives the object of the interface member m at the pointer p. */
#define DIOF(p, m) DI_CONTAINER(p, di_object, m)

/* The method table of IDirectInput7A. */
static const IDirectInput7AVtbl di7_vtbl = {
    di_QueryInterface,
    di_AddRef,
    di_Release,
    di_CreateDevice,
    di_EnumDevices,
    di_GetDeviceStatus,
    di_RunControlPanel,
    di_Initialize,
    di_FindDevice,
    di_CreateDeviceEx,
};

/* Calls di_QueryInterface for IDirectInputA. */
static HRESULT STDMETHODCALLTYPE di1_QueryInterface(IDirectInputA FAR *This, REFIID a, LPVOID FAR * b) {
  return di_QueryInterface(&DIOF(This, iface1)->iface7, a, b);
}

/* Calls di_AddRef for IDirectInputA. */
static ULONG STDMETHODCALLTYPE di1_AddRef(IDirectInputA FAR *This) {
  return di_AddRef(&DIOF(This, iface1)->iface7);
}

/* Calls di_Release for IDirectInputA. */
static ULONG STDMETHODCALLTYPE di1_Release(IDirectInputA FAR *This) {
  return di_Release(&DIOF(This, iface1)->iface7);
}

/* Calls di_CreateDevice for IDirectInputA. */
static HRESULT STDMETHODCALLTYPE di1_CreateDevice(IDirectInputA FAR *This, REFGUID a, LPDIRECTINPUTDEVICEA * b, LPUNKNOWN c) {
  return di_CreateDevice(&DIOF(This, iface1)->iface7, a, b, c);
}

/* Calls di_EnumDevices for IDirectInputA. */
static HRESULT STDMETHODCALLTYPE di1_EnumDevices(IDirectInputA FAR *This, DWORD a, LPDIENUMDEVICESCALLBACKA b, LPVOID c, DWORD d) {
  return di_EnumDevices(&DIOF(This, iface1)->iface7, a, b, c, d);
}

/* Calls di_GetDeviceStatus for IDirectInputA. */
static HRESULT STDMETHODCALLTYPE di1_GetDeviceStatus(IDirectInputA FAR *This, REFGUID a) {
  return di_GetDeviceStatus(&DIOF(This, iface1)->iface7, a);
}

/* Calls di_RunControlPanel for IDirectInputA. */
static HRESULT STDMETHODCALLTYPE di1_RunControlPanel(IDirectInputA FAR *This, HWND a, DWORD b) {
  return di_RunControlPanel(&DIOF(This, iface1)->iface7, a, b);
}

/* Calls di_Initialize for IDirectInputA. */
static HRESULT STDMETHODCALLTYPE di1_Initialize(IDirectInputA FAR *This, HINSTANCE a, DWORD b) {
  return di_Initialize(&DIOF(This, iface1)->iface7, a, b);
}

/* The method table of IDirectInputA. */
static const IDirectInputAVtbl di1_vtbl = {
    di1_QueryInterface,
    di1_AddRef,
    di1_Release,
    di1_CreateDevice,
    di1_EnumDevices,
    di1_GetDeviceStatus,
    di1_RunControlPanel,
    di1_Initialize,
};

/* Calls di_QueryInterface for IDirectInput2A. */
static HRESULT STDMETHODCALLTYPE di2_QueryInterface(IDirectInput2A FAR *This, REFIID a, LPVOID FAR * b) {
  return di_QueryInterface(&DIOF(This, iface2)->iface7, a, b);
}

/* Calls di_AddRef for IDirectInput2A. */
static ULONG STDMETHODCALLTYPE di2_AddRef(IDirectInput2A FAR *This) {
  return di_AddRef(&DIOF(This, iface2)->iface7);
}

/* Calls di_Release for IDirectInput2A. */
static ULONG STDMETHODCALLTYPE di2_Release(IDirectInput2A FAR *This) {
  return di_Release(&DIOF(This, iface2)->iface7);
}

/* Calls di_CreateDevice for IDirectInput2A. */
static HRESULT STDMETHODCALLTYPE di2_CreateDevice(IDirectInput2A FAR *This, REFGUID a, LPDIRECTINPUTDEVICEA * b, LPUNKNOWN c) {
  return di_CreateDevice(&DIOF(This, iface2)->iface7, a, b, c);
}

/* Calls di_EnumDevices for IDirectInput2A. */
static HRESULT STDMETHODCALLTYPE di2_EnumDevices(IDirectInput2A FAR *This, DWORD a, LPDIENUMDEVICESCALLBACKA b, LPVOID c, DWORD d) {
  return di_EnumDevices(&DIOF(This, iface2)->iface7, a, b, c, d);
}

/* Calls di_GetDeviceStatus for IDirectInput2A. */
static HRESULT STDMETHODCALLTYPE di2_GetDeviceStatus(IDirectInput2A FAR *This, REFGUID a) {
  return di_GetDeviceStatus(&DIOF(This, iface2)->iface7, a);
}

/* Calls di_RunControlPanel for IDirectInput2A. */
static HRESULT STDMETHODCALLTYPE di2_RunControlPanel(IDirectInput2A FAR *This, HWND a, DWORD b) {
  return di_RunControlPanel(&DIOF(This, iface2)->iface7, a, b);
}

/* Calls di_Initialize for IDirectInput2A. */
static HRESULT STDMETHODCALLTYPE di2_Initialize(IDirectInput2A FAR *This, HINSTANCE a, DWORD b) {
  return di_Initialize(&DIOF(This, iface2)->iface7, a, b);
}

/* Calls di_FindDevice for IDirectInput2A. */
static HRESULT STDMETHODCALLTYPE di2_FindDevice(IDirectInput2A FAR *This, REFGUID a, LPCSTR b, LPGUID c) {
  return di_FindDevice(&DIOF(This, iface2)->iface7, a, b, c);
}

/* The method table of IDirectInput2A. */
static const IDirectInput2AVtbl di2_vtbl = {
    di2_QueryInterface,
    di2_AddRef,
    di2_Release,
    di2_CreateDevice,
    di2_EnumDevices,
    di2_GetDeviceStatus,
    di2_RunControlPanel,
    di2_Initialize,
    di2_FindDevice,
};

/* Calls di_QueryInterface for IDirectInput8A. */
static HRESULT STDMETHODCALLTYPE di8_QueryInterface(IDirectInput8A FAR *This, REFIID a,
                                                    LPVOID FAR *b) {
  return di_QueryInterface(&DIOF(This, iface8)->iface7, a, b);
}

/* Calls di_AddRef for IDirectInput8A. */
static ULONG STDMETHODCALLTYPE di8_AddRef(IDirectInput8A FAR *This) {
  return di_AddRef(&DIOF(This, iface8)->iface7);
}

/* Calls di_Release for IDirectInput8A. */
static ULONG STDMETHODCALLTYPE di8_Release(IDirectInput8A FAR *This) {
  return di_Release(&DIOF(This, iface8)->iface7);
}

/* Makes a device and gives its IDirectInputDevice8 interface. */
static HRESULT STDMETHODCALLTYPE di8_CreateDevice(IDirectInput8A FAR *This, REFGUID guid,
                                                  LPDIRECTINPUTDEVICE8A *out, LPUNKNOWN outer) {
  return di_create_device(DIOF(This, iface8), guid, &IID_IDirectInputDevice8A, (LPVOID *)out,
                          outer);
}

/* Calls cb for each device of the class (DI8DEVCLASS_) or the type
 * (DI8DEVTYPE_) dev_type. */
static HRESULT STDMETHODCALLTYPE di8_EnumDevices(IDirectInput8A FAR *This, DWORD dev_type,
                                                 LPDIENUMDEVICESCALLBACKA cb, LPVOID ctx,
                                                 DWORD flags) {
  DWORD want = GET_DIDEVICE_TYPE(dev_type);
  unsigned types;
  if (!cb)
    return DIERR_INVALIDPARAM;
  if (flags & ~(DWORD)(DIEDFL_ATTACHEDONLY | DIEDFL_FORCEFEEDBACK | DIEDFL_INCLUDEALIASES |
                       DIEDFL_INCLUDEPHANTOMS | DIEDFL_INCLUDEHIDDEN))
    return DIERR_INVALIDPARAM;
  switch (want) {
  case DI8DEVCLASS_ALL:
    types = ALL_TYPES;
    break;
  case DI8DEVCLASS_POINTER:
  case DI8DEVTYPE_MOUSE:
    types = 1u << DIDEVTYPE_MOUSE;
    break;
  case DI8DEVCLASS_KEYBOARD:
  case DI8DEVTYPE_KEYBOARD:
    types = 1u << DIDEVTYPE_KEYBOARD;
    break;
  case DI8DEVCLASS_GAMECTRL:
  case DI8DEVTYPE_JOYSTICK:
    types = 1u << DIDEVTYPE_JOYSTICK;
    break;
  default:
    /* softgfx has no device of the other classes and types. */
    if (want > DI8DEVTYPE_SUPPLEMENTAL || (want > DI8DEVCLASS_GAMECTRL && want < DI8DEVTYPE_DEVICE))
      return DIERR_INVALIDPARAM;
    types = 0;
  }
  return enum_devices(DIOF(This, iface8), types, cb, ctx, flags);
}

/* Calls di_GetDeviceStatus for IDirectInput8A. */
static HRESULT STDMETHODCALLTYPE di8_GetDeviceStatus(IDirectInput8A FAR *This, REFGUID a) {
  return di_GetDeviceStatus(&DIOF(This, iface8)->iface7, a);
}

/* Calls di_RunControlPanel for IDirectInput8A. */
static HRESULT STDMETHODCALLTYPE di8_RunControlPanel(IDirectInput8A FAR *This, HWND a, DWORD b) {
  return di_RunControlPanel(&DIOF(This, iface8)->iface7, a, b);
}

/* Calls di_Initialize for IDirectInput8A. */
static HRESULT STDMETHODCALLTYPE di8_Initialize(IDirectInput8A FAR *This, HINSTANCE a, DWORD b) {
  return di_Initialize(&DIOF(This, iface8)->iface7, a, b);
}

/* Calls di_FindDevice for IDirectInput8A. */
static HRESULT STDMETHODCALLTYPE di8_FindDevice(IDirectInput8A FAR *This, REFGUID a, LPCSTR b,
                                                LPGUID c) {
  return di_FindDevice(&DIOF(This, iface8)->iface7, a, b, c);
}

/* Calls cb for each device that can do the actions of af. */
static HRESULT STDMETHODCALLTYPE di8_EnumDevicesBySemantics(IDirectInput8A FAR *This, LPCSTR user,
                                                            LPDIACTIONFORMATA af,
                                                            LPDIENUMDEVICESBYSEMANTICSCBA cb,
                                                            LPVOID ctx, DWORD flags) {
  return di_enum_by_semantics(DIOF(This, iface8), user, af, cb, ctx, flags);
}

/* softgfx has no configuration dialog. */
static HRESULT STDMETHODCALLTYPE di8_ConfigureDevices(IDirectInput8A FAR *This,
                                                      LPDICONFIGUREDEVICESCALLBACK cb,
                                                      LPDICONFIGUREDEVICESPARAMSA params,
                                                      DWORD flags, LPVOID ctx) {
  return di_configure_devices(DIOF(This, iface8), cb, params, flags, ctx);
}

/* The method table of IDirectInput8A. */
static const IDirectInput8AVtbl di8_vtbl = {
    di8_QueryInterface,  di8_AddRef,        di8_Release,
    di8_CreateDevice,    di8_EnumDevices,   di8_GetDeviceStatus,
    di8_RunControlPanel, di8_Initialize,    di8_FindDevice,
    di8_EnumDevicesBySemantics, di8_ConfigureDevices,
};

/* Makes a DirectInput object with the interface riid. version must be
 * from lo to hi. */
static HRESULT create(DWORD version, DWORD lo, DWORD hi, REFIID riid, LPVOID *out,
                      LPUNKNOWN outer) {
  di_object *di;
  HRESULT hr;
  if (!out)
    return DIERR_INVALIDPARAM;
  *out = NULL;
  if (outer)
    return DIERR_NOAGGREGATION;
  if (version > hi)
    return DIERR_OLDDIRECTINPUTVERSION;
  if (version < lo)
    return DIERR_BETADIRECTINPUTVERSION;
  di = (di_object *)calloc(1, sizeof(di_object));
  if (!di)
    return DIERR_OUTOFMEMORY;
  di->iface7.lpVtbl = (void *)&di7_vtbl; /* const in some headers only */
  di->iface1.lpVtbl = (void *)&di1_vtbl; /* const in some headers only */
  di->iface2.lpVtbl = (void *)&di2_vtbl; /* const in some headers only */
  di->iface8.lpVtbl = (void *)&di8_vtbl; /* const in some headers only */
  di->ref = 1;
  di->version = version;
  sgfx_input_open();
  hr = di_QueryInterface(&di->iface7, riid, out);
  di_object_release(di);
  return hr;
}

/* Makes a DirectInput object and gives its IDirectInput interface. */
HRESULT WINAPI DirectInputCreateA(HINSTANCE inst, DWORD version, LPDIRECTINPUTA *out,
                                  LPUNKNOWN outer) {
  (void)inst;
  return create(version, 0x0300, 0x0700, &IID_IDirectInputA, (LPVOID *)out, outer);
}

/* Makes a DirectInput object and gives its interface riid. */
HRESULT WINAPI DirectInputCreateEx(HINSTANCE inst, DWORD version, REFIID riid, LPVOID *out,
                                   LPUNKNOWN outer) {
  (void)inst;
  if (!riid)
    return DIERR_INVALIDPARAM;
  return create(version, 0x0300, 0x0700, riid, out, outer);
}

/* Makes a DirectInput 8 object and gives its interface riid. */
HRESULT WINAPI DirectInput8Create(HINSTANCE inst, DWORD version, REFIID riid, LPVOID *out,
                                  LPUNKNOWN outer) {
  (void)inst;
  if (!riid)
    return DIERR_INVALIDPARAM;
  return create(version, 0x0800, 0x08FF, riid, out, outer);
}
