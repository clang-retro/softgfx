/* dinput.h - DirectInput of DirectX 3, 5 and 7, for clang-retro softgfx.
 *
 * Written for softgfx from the published DirectInput API reference. It
 * has the types, the constants, the error codes, the key codes and the
 * interfaces IDirectInput (1, 2 and 7), IDirectInputDevice (1, 2 and 7)
 * and IDirectInputEffect. Only the ANSI ("A") interfaces are supplied:
 * IDirectInput is IDirectInputA, also with UNICODE.
 *
 * In C, call a method through the table of the object:
 *   di->lpVtbl->CreateDevice(di, &GUID_SysKeyboard, &dev, NULL);
 * The IDirectInput_CreateDevice(di, ...) macros do the same.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef __DINPUT_INCLUDED__
#define __DINPUT_INCLUDED__

#include "sgfx_win.h"

#if defined(_WIN32)
#include <objbase.h>
#elif defined(SGFX_WINDOWS)
#include <compobj.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0500
#endif

#ifndef MAX_PATH
#define MAX_PATH 260
#endif

/* The class IDs and the interface IDs. */
DEFINE_GUID(CLSID_DirectInput, 0x25E609E0, 0xB259, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(CLSID_DirectInputDevice, 0x25E609E1, 0xB259, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54,
            0x00, 0x00);
DEFINE_GUID(IID_IDirectInputA, 0x89521360, 0xAA8A, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(IID_IDirectInput2A, 0x5944E662, 0xAA8A, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(IID_IDirectInput7A, 0x9A4CB684, 0x236D, 0x11D3, 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68, 0x44,
            0xAE);
DEFINE_GUID(IID_IDirectInputDeviceA, 0x5944E680, 0xC92E, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54,
            0x00, 0x00);
DEFINE_GUID(IID_IDirectInputDevice2A, 0x5944E682, 0xC92E, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54,
            0x00, 0x00);
DEFINE_GUID(IID_IDirectInputDevice7A, 0x57D7C6BC, 0x2356, 0x11D3, 0x8E, 0x9D, 0x00, 0xC0, 0x4F, 0x68,
            0x44, 0xAE);
DEFINE_GUID(IID_IDirectInputEffect, 0xE7E1F7C0, 0x88D2, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0,
            0x6E, 0x35);

/* The types of the device objects. */
DEFINE_GUID(GUID_XAxis, 0xA36D02E0, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_YAxis, 0xA36D02E1, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_ZAxis, 0xA36D02E2, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_RxAxis, 0xA36D02F4, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_RyAxis, 0xA36D02F5, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_RzAxis, 0xA36D02E3, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_Slider, 0xA36D02E4, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_Button, 0xA36D02F0, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_Key, 0x55728220, 0xD33C, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_POV, 0xA36D02F2, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);
DEFINE_GUID(GUID_Unknown, 0xA36D02F3, 0xC9F3, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00);

/* The device instances and products. */
DEFINE_GUID(GUID_SysMouse, 0x6F1D2B60, 0xD5A0, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(GUID_SysKeyboard, 0x6F1D2B61, 0xD5A0, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(GUID_Joystick, 0x6F1D2B70, 0xD5A0, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(GUID_SysMouseEm, 0x6F1D2B80, 0xD5A0, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(GUID_SysMouseEm2, 0x6F1D2B81, 0xD5A0, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(GUID_SysKeyboardEm, 0x6F1D2B82, 0xD5A0, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00,
            0x00);
DEFINE_GUID(GUID_SysKeyboardEm2, 0x6F1D2B83, 0xD5A0, 0x11CF, 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54,
            0x00, 0x00);

/* The predefined force feedback effects. softgfx has no force feedback
 * device, but the IDs let programs compile. */
DEFINE_GUID(GUID_ConstantForce, 0x13541C20, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0,
            0x6E, 0x35);
DEFINE_GUID(GUID_RampForce, 0x13541C21, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E,
            0x35);
DEFINE_GUID(GUID_Square, 0x13541C22, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35);
DEFINE_GUID(GUID_Sine, 0x13541C23, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35);
DEFINE_GUID(GUID_Triangle, 0x13541C24, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E,
            0x35);
DEFINE_GUID(GUID_SawtoothUp, 0x13541C25, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E,
            0x35);
DEFINE_GUID(GUID_SawtoothDown, 0x13541C26, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E,
            0x35);
DEFINE_GUID(GUID_Spring, 0x13541C27, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35);
DEFINE_GUID(GUID_Damper, 0x13541C28, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35);
DEFINE_GUID(GUID_Inertia, 0x13541C29, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E,
            0x35);
DEFINE_GUID(GUID_Friction, 0x13541C2A, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E,
            0x35);
DEFINE_GUID(GUID_CustomForce, 0x13541C2B, 0x8E33, 0x11D0, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E,
            0x35);

typedef struct IDirectInputA *LPDIRECTINPUTA;
typedef struct IDirectInput2A *LPDIRECTINPUT2A;
typedef struct IDirectInput7A *LPDIRECTINPUT7A;
typedef struct IDirectInputDeviceA *LPDIRECTINPUTDEVICEA;
typedef struct IDirectInputDevice2A *LPDIRECTINPUTDEVICE2A;
typedef struct IDirectInputDevice7A *LPDIRECTINPUTDEVICE7A;
typedef struct IDirectInputEffect *LPDIRECTINPUTEFFECT;

typedef LPDIRECTINPUTA LPDIRECTINPUT;
typedef LPDIRECTINPUT2A LPDIRECTINPUT2;
typedef LPDIRECTINPUT7A LPDIRECTINPUT7;
typedef LPDIRECTINPUTDEVICEA LPDIRECTINPUTDEVICE;
typedef LPDIRECTINPUTDEVICE2A LPDIRECTINPUTDEVICE2;
typedef LPDIRECTINPUTDEVICE7A LPDIRECTINPUTDEVICE7;
#define IID_IDirectInput IID_IDirectInputA
#define IID_IDirectInput2 IID_IDirectInput2A
#define IID_IDirectInput7 IID_IDirectInput7A
#define IID_IDirectInputDevice IID_IDirectInputDeviceA
#define IID_IDirectInputDevice2 IID_IDirectInputDevice2A
#define IID_IDirectInputDevice7 IID_IDirectInputDevice7A

/* Result codes. */
#define DI_OK S_OK
#define DI_NOTATTACHED S_FALSE
#define DI_BUFFEROVERFLOW S_FALSE
#define DI_PROPNOEFFECT S_FALSE
#define DI_NOEFFECT S_FALSE
#define DI_POLLEDDEVICE ((HRESULT)0x00000002L)
#define DI_DOWNLOADSKIPPED ((HRESULT)0x00000003L)
#define DI_EFFECTRESTARTED ((HRESULT)0x00000004L)
#define DI_TRUNCATED ((HRESULT)0x00000008L)
#define DI_TRUNCATEDANDRESTARTED ((HRESULT)0x0000000CL)

#define DIERR_OLDDIRECTINPUTVERSION ((HRESULT)0x8007047EL)
#define DIERR_BETADIRECTINPUTVERSION ((HRESULT)0x80070481L)
#define DIERR_BADDRIVERVER ((HRESULT)0x80070077L)
#define DIERR_DEVICENOTREG ((HRESULT)0x80040154L)
#define DIERR_NOTFOUND ((HRESULT)0x80070002L)
#define DIERR_OBJECTNOTFOUND ((HRESULT)0x80070002L)
#define DIERR_INVALIDPARAM E_INVALIDARG
#define DIERR_NOINTERFACE E_NOINTERFACE
#define DIERR_GENERIC E_FAIL
#define DIERR_OUTOFMEMORY E_OUTOFMEMORY
#define DIERR_UNSUPPORTED E_NOTIMPL
#define DIERR_NOTINITIALIZED ((HRESULT)0x80070015L)
#define DIERR_ALREADYINITIALIZED ((HRESULT)0x800704DFL)
#define DIERR_NOAGGREGATION CLASS_E_NOAGGREGATION
#define DIERR_OTHERAPPHASPRIO ((HRESULT)0x80070005L)
#define DIERR_INPUTLOST ((HRESULT)0x8007001EL)
#define DIERR_ACQUIRED ((HRESULT)0x800700AAL)
#define DIERR_NOTACQUIRED ((HRESULT)0x8007000CL)
#define DIERR_READONLY ((HRESULT)0x80070005L)
#define DIERR_HANDLEEXISTS ((HRESULT)0x80070005L)
#ifndef E_PENDING
#define E_PENDING ((HRESULT)0x8000000AL)
#endif
#define DIERR_INSUFFICIENTPRIVS ((HRESULT)0x80040200L)
#define DIERR_DEVICEFULL ((HRESULT)0x80040201L)
#define DIERR_MOREDATA ((HRESULT)0x80040202L)
#define DIERR_NOTDOWNLOADED ((HRESULT)0x80040203L)
#define DIERR_HASEFFECTS ((HRESULT)0x80040204L)
#define DIERR_NOTEXCLUSIVEACQUIRED ((HRESULT)0x80040205L)
#define DIERR_INCOMPLETEEFFECT ((HRESULT)0x80040206L)
#define DIERR_NOTBUFFERED ((HRESULT)0x80040207L)
#define DIERR_EFFECTPLAYING ((HRESULT)0x80040208L)
#define DIERR_UNPLUGGED ((HRESULT)0x80040209L)
#define DIERR_REPORTFULL ((HRESULT)0x8004020AL)

/* Device types (the low byte of dwDevType) and subtypes (the second
 * byte). */
#define DIDEVTYPE_DEVICE 1
#define DIDEVTYPE_MOUSE 2
#define DIDEVTYPE_KEYBOARD 3
#define DIDEVTYPE_JOYSTICK 4
#define DIDEVTYPE_HID 0x00010000

#define DIDEVTYPEMOUSE_UNKNOWN 1
#define DIDEVTYPEMOUSE_TRADITIONAL 2
#define DIDEVTYPEMOUSE_FINGERSTICK 3
#define DIDEVTYPEMOUSE_TOUCHPAD 4
#define DIDEVTYPEMOUSE_TRACKBALL 5

#define DIDEVTYPEKEYBOARD_UNKNOWN 0
#define DIDEVTYPEKEYBOARD_PCXT 1
#define DIDEVTYPEKEYBOARD_OLIVETTI 2
#define DIDEVTYPEKEYBOARD_PCAT 3
#define DIDEVTYPEKEYBOARD_PCENH 4
#define DIDEVTYPEKEYBOARD_NOKIA1050 5
#define DIDEVTYPEKEYBOARD_NOKIA9140 6
#define DIDEVTYPEKEYBOARD_NEC98 7
#define DIDEVTYPEKEYBOARD_NEC98LAPTOP 8
#define DIDEVTYPEKEYBOARD_NEC98106 9
#define DIDEVTYPEKEYBOARD_JAPAN106 10
#define DIDEVTYPEKEYBOARD_JAPANAX 11
#define DIDEVTYPEKEYBOARD_J3100 12

#define DIDEVTYPEJOYSTICK_UNKNOWN 1
#define DIDEVTYPEJOYSTICK_TRADITIONAL 2
#define DIDEVTYPEJOYSTICK_FLIGHTSTICK 3
#define DIDEVTYPEJOYSTICK_GAMEPAD 4
#define DIDEVTYPEJOYSTICK_RUDDER 5
#define DIDEVTYPEJOYSTICK_WHEEL 6
#define DIDEVTYPEJOYSTICK_HEADTRACKER 7

#define GET_DIDEVICE_TYPE(t) LOBYTE(t)
#define GET_DIDEVICE_SUBTYPE(t) HIBYTE(t)

/* The capabilities of a device. */
typedef struct DIDEVCAPS_DX3 {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwDevType;
  DWORD dwAxes;
  DWORD dwButtons;
  DWORD dwPOVs;
} DIDEVCAPS_DX3, *LPDIDEVCAPS_DX3;

typedef struct DIDEVCAPS {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwDevType;
  DWORD dwAxes;
  DWORD dwButtons;
  DWORD dwPOVs;
  DWORD dwFFSamplePeriod;
  DWORD dwFFMinTimeResolution;
  DWORD dwFirmwareRevision;
  DWORD dwHardwareRevision;
  DWORD dwFFDriverVersion;
} DIDEVCAPS, *LPDIDEVCAPS;

#define DIDC_ATTACHED 0x00000001
#define DIDC_POLLEDDEVICE 0x00000002
#define DIDC_EMULATED 0x00000004
#define DIDC_POLLEDDATAFORMAT 0x00000008
#define DIDC_FORCEFEEDBACK 0x00000100
#define DIDC_FFATTACK 0x00000200
#define DIDC_FFFADE 0x00000400
#define DIDC_SATURATION 0x00000800
#define DIDC_POSNEGCOEFFICIENTS 0x00001000
#define DIDC_POSNEGSATURATION 0x00002000
#define DIDC_DEADBAND 0x00004000
#define DIDC_STARTDELAY 0x00008000

/* The type of a device object (dwType). */
#define DIDFT_ALL 0x00000000
#define DIDFT_RELAXIS 0x00000001
#define DIDFT_ABSAXIS 0x00000002
#define DIDFT_AXIS 0x00000003
#define DIDFT_PSHBUTTON 0x00000004
#define DIDFT_TGLBUTTON 0x00000008
#define DIDFT_BUTTON 0x0000000C
#define DIDFT_POV 0x00000010
#define DIDFT_COLLECTION 0x00000040
#define DIDFT_NODATA 0x00000080
#define DIDFT_ANYINSTANCE 0x00FFFF00
#define DIDFT_INSTANCEMASK DIDFT_ANYINSTANCE
#define DIDFT_MAKEINSTANCE(n) ((DWORD)(WORD)(n) << 8)
#define DIDFT_GETTYPE(n) LOBYTE(n)
#define DIDFT_GETINSTANCE(n) LOWORD((n) >> 8)
#define DIDFT_FFACTUATOR 0x01000000
#define DIDFT_FFEFFECTTRIGGER 0x02000000
#define DIDFT_OUTPUT 0x10000000
#define DIDFT_ENUMCOLLECTION(n) ((DWORD)(WORD)(n) << 8)
#define DIDFT_NOCOLLECTION 0x00FFFF00
#define DIDFT_OPTIONAL 0x80000000

/* One object of a data format. */
typedef struct _DIOBJECTDATAFORMAT {
  const GUID *pguid;
  DWORD dwOfs;
  DWORD dwType;
  DWORD dwFlags;
} DIOBJECTDATAFORMAT, *LPDIOBJECTDATAFORMAT;
typedef const DIOBJECTDATAFORMAT *LPCDIOBJECTDATAFORMAT;

/* A data format: the layout of the state that GetDeviceState gives. */
typedef struct _DIDATAFORMAT {
  DWORD dwSize;
  DWORD dwObjSize;
  DWORD dwFlags;
  DWORD dwDataSize;
  DWORD dwNumObjs;
  LPDIOBJECTDATAFORMAT rgodf;
} DIDATAFORMAT, *LPDIDATAFORMAT;
typedef const DIDATAFORMAT *LPCDIDATAFORMAT;

#define DIDF_ABSAXIS 0x00000001
#define DIDF_RELAXIS 0x00000002

/* The predefined data formats. */
extern const DIDATAFORMAT c_dfDIMouse;
extern const DIDATAFORMAT c_dfDIMouse2;
extern const DIDATAFORMAT c_dfDIKeyboard;
extern const DIDATAFORMAT c_dfDIJoystick;
extern const DIDATAFORMAT c_dfDIJoystick2;

/* A device object. */
typedef struct DIDEVICEOBJECTINSTANCE_DX3A {
  DWORD dwSize;
  GUID guidType;
  DWORD dwOfs;
  DWORD dwType;
  DWORD dwFlags;
  CHAR tszName[MAX_PATH];
} DIDEVICEOBJECTINSTANCE_DX3A, *LPDIDEVICEOBJECTINSTANCE_DX3A;

typedef struct DIDEVICEOBJECTINSTANCEA {
  DWORD dwSize;
  GUID guidType;
  DWORD dwOfs;
  DWORD dwType;
  DWORD dwFlags;
  CHAR tszName[MAX_PATH];
  DWORD dwFFMaxForce;
  DWORD dwFFForceResolution;
  WORD wCollectionNumber;
  WORD wDesignatorIndex;
  WORD wUsagePage;
  WORD wUsage;
  DWORD dwDimension;
  WORD wExponent;
  WORD wReserved;
} DIDEVICEOBJECTINSTANCEA, *LPDIDEVICEOBJECTINSTANCEA;
typedef const DIDEVICEOBJECTINSTANCEA *LPCDIDEVICEOBJECTINSTANCEA;
typedef DIDEVICEOBJECTINSTANCEA DIDEVICEOBJECTINSTANCE;
typedef LPDIDEVICEOBJECTINSTANCEA LPDIDEVICEOBJECTINSTANCE;
typedef LPCDIDEVICEOBJECTINSTANCEA LPCDIDEVICEOBJECTINSTANCE;
typedef DIDEVICEOBJECTINSTANCE_DX3A DIDEVICEOBJECTINSTANCE_DX3;

#define DIDOI_FFACTUATOR 0x00000001
#define DIDOI_FFEFFECTTRIGGER 0x00000002
#define DIDOI_POLLED 0x00008000
#define DIDOI_ASPECTPOSITION 0x00000100
#define DIDOI_ASPECTVELOCITY 0x00000200
#define DIDOI_ASPECTACCEL 0x00000300
#define DIDOI_ASPECTFORCE 0x00000400
#define DIDOI_ASPECTMASK 0x00000F00
#define DIDOI_GUIDISUSAGE 0x00010000

typedef BOOL(CALLBACK *LPDIENUMDEVICEOBJECTSCALLBACKA)(LPCDIDEVICEOBJECTINSTANCEA, LPVOID);
#define LPDIENUMDEVICEOBJECTSCALLBACK LPDIENUMDEVICEOBJECTSCALLBACKA

/* The return values of the enumeration callbacks. */
#define DIENUM_STOP 0
#define DIENUM_CONTINUE 1

/* Properties. A property GUID is a small number. */
typedef struct DIPROPHEADER {
  DWORD dwSize;
  DWORD dwHeaderSize;
  DWORD dwObj;
  DWORD dwHow;
} DIPROPHEADER, *LPDIPROPHEADER;
typedef const DIPROPHEADER *LPCDIPROPHEADER;

#define DIPH_DEVICE 0
#define DIPH_BYOFFSET 1
#define DIPH_BYID 2

typedef struct DIPROPDWORD {
  DIPROPHEADER diph;
  DWORD dwData;
} DIPROPDWORD, *LPDIPROPDWORD;
typedef const DIPROPDWORD *LPCDIPROPDWORD;

typedef struct DIPROPRANGE {
  DIPROPHEADER diph;
  LONG lMin;
  LONG lMax;
} DIPROPRANGE, *LPDIPROPRANGE;
typedef const DIPROPRANGE *LPCDIPROPRANGE;

#define DIPROPRANGE_NOMIN ((LONG)0x80000000L)
#define DIPROPRANGE_NOMAX ((LONG)0x7FFFFFFFL)

#ifdef __cplusplus
#define MAKEDIPROP(prop) (*(const GUID *)(prop))
#else
#define MAKEDIPROP(prop) ((REFGUID)(prop))
#endif

#define DIPROP_BUFFERSIZE MAKEDIPROP(1)
#define DIPROP_AXISMODE MAKEDIPROP(2)
#define DIPROPAXISMODE_ABS 0
#define DIPROPAXISMODE_REL 1
#define DIPROP_GRANULARITY MAKEDIPROP(3)
#define DIPROP_RANGE MAKEDIPROP(4)
#define DIPROP_DEADZONE MAKEDIPROP(5)
#define DIPROP_SATURATION MAKEDIPROP(6)
#define DIPROP_FFGAIN MAKEDIPROP(7)
#define DIPROP_FFLOAD MAKEDIPROP(8)
#define DIPROP_AUTOCENTER MAKEDIPROP(9)
#define DIPROPAUTOCENTER_OFF 0
#define DIPROPAUTOCENTER_ON 1
#define DIPROP_CALIBRATIONMODE MAKEDIPROP(10)
#define DIPROPCALIBRATIONMODE_COOKED 0
#define DIPROPCALIBRATIONMODE_RAW 1

/* One item of buffered data. */
typedef struct DIDEVICEOBJECTDATA {
  DWORD dwOfs;
  DWORD dwData;
  DWORD dwTimeStamp;
  DWORD dwSequence;
} DIDEVICEOBJECTDATA, *LPDIDEVICEOBJECTDATA;
typedef const DIDEVICEOBJECTDATA *LPCDIDEVICEOBJECTDATA;

#define DIGDD_PEEK 0x00000001
#define DISEQUENCE_COMPARE(a, cmp, b) ((int)((a) - (b)) cmp 0)

/* Cooperative levels. */
#define DISCL_EXCLUSIVE 0x00000001
#define DISCL_NONEXCLUSIVE 0x00000002
#define DISCL_FOREGROUND 0x00000004
#define DISCL_BACKGROUND 0x00000008
#define DISCL_NOWINKEY 0x00000010

/* A device. */
typedef struct DIDEVICEINSTANCE_DX3A {
  DWORD dwSize;
  GUID guidInstance;
  GUID guidProduct;
  DWORD dwDevType;
  CHAR tszInstanceName[MAX_PATH];
  CHAR tszProductName[MAX_PATH];
} DIDEVICEINSTANCE_DX3A, *LPDIDEVICEINSTANCE_DX3A;

typedef struct DIDEVICEINSTANCEA {
  DWORD dwSize;
  GUID guidInstance;
  GUID guidProduct;
  DWORD dwDevType;
  CHAR tszInstanceName[MAX_PATH];
  CHAR tszProductName[MAX_PATH];
  GUID guidFFDriver;
  WORD wUsagePage;
  WORD wUsage;
} DIDEVICEINSTANCEA, *LPDIDEVICEINSTANCEA;
typedef const DIDEVICEINSTANCEA *LPCDIDEVICEINSTANCEA;
typedef DIDEVICEINSTANCEA DIDEVICEINSTANCE;
typedef LPDIDEVICEINSTANCEA LPDIDEVICEINSTANCE;
typedef LPCDIDEVICEINSTANCEA LPCDIDEVICEINSTANCE;
typedef DIDEVICEINSTANCE_DX3A DIDEVICEINSTANCE_DX3;

typedef BOOL(CALLBACK *LPDIENUMDEVICESCALLBACKA)(LPCDIDEVICEINSTANCEA, LPVOID);
#define LPDIENUMDEVICESCALLBACK LPDIENUMDEVICESCALLBACKA

/* The flags of EnumDevices. */
#define DIEDFL_ALLDEVICES 0x00000000
#define DIEDFL_ATTACHEDONLY 0x00000001
#define DIEDFL_FORCEFEEDBACK 0x00000100

/* Force feedback. softgfx has no force feedback device: these
 * declarations let programs compile. */
#define DI_DEGREES 100
#define DI_FFNOMINALMAX 10000
#define DI_SECONDS 1000000

typedef struct DIENVELOPE {
  DWORD dwSize;
  DWORD dwAttackLevel;
  DWORD dwAttackTime;
  DWORD dwFadeLevel;
  DWORD dwFadeTime;
} DIENVELOPE, *LPDIENVELOPE;
typedef const DIENVELOPE *LPCDIENVELOPE;

typedef struct DICONSTANTFORCE {
  LONG lMagnitude;
} DICONSTANTFORCE, *LPDICONSTANTFORCE;

typedef struct DIRAMPFORCE {
  LONG lStart;
  LONG lEnd;
} DIRAMPFORCE, *LPDIRAMPFORCE;

typedef struct DIPERIODIC {
  DWORD dwMagnitude;
  LONG lOffset;
  DWORD dwPhase;
  DWORD dwPeriod;
} DIPERIODIC, *LPDIPERIODIC;

typedef struct DICONDITION {
  LONG lOffset;
  LONG lPositiveCoefficient;
  LONG lNegativeCoefficient;
  DWORD dwPositiveSaturation;
  DWORD dwNegativeSaturation;
  LONG lDeadBand;
} DICONDITION, *LPDICONDITION;

typedef struct DICUSTOMFORCE {
  DWORD cChannels;
  DWORD dwSamplePeriod;
  DWORD cSamples;
  LPLONG rglForceData;
} DICUSTOMFORCE, *LPDICUSTOMFORCE;

typedef struct DIEFFECT {
  DWORD dwSize;
  DWORD dwFlags;
  DWORD dwDuration;
  DWORD dwSamplePeriod;
  DWORD dwGain;
  DWORD dwTriggerButton;
  DWORD dwTriggerRepeatInterval;
  DWORD cAxes;
  LPDWORD rgdwAxes;
  LPLONG rglDirection;
  LPDIENVELOPE lpEnvelope;
  DWORD cbTypeSpecificParams;
  LPVOID lpvTypeSpecificParams;
  DWORD dwStartDelay;
} DIEFFECT, *LPDIEFFECT;
typedef const DIEFFECT *LPCDIEFFECT;

typedef struct DIEFFECTINFOA {
  DWORD dwSize;
  GUID guid;
  DWORD dwEffType;
  DWORD dwStaticParams;
  DWORD dwDynamicParams;
  CHAR tszName[MAX_PATH];
} DIEFFECTINFOA, *LPDIEFFECTINFOA;
typedef const DIEFFECTINFOA *LPCDIEFFECTINFOA;
typedef DIEFFECTINFOA DIEFFECTINFO;
typedef LPDIEFFECTINFOA LPDIEFFECTINFO;

typedef struct DIEFFESCAPE {
  DWORD dwSize;
  DWORD dwCommand;
  LPVOID lpvInBuffer;
  DWORD cbInBuffer;
  LPVOID lpvOutBuffer;
  DWORD cbOutBuffer;
} DIEFFESCAPE, *LPDIEFFESCAPE;

typedef struct DIFILEEFFECT {
  DWORD dwSize;
  GUID GuidEffect;
  LPCDIEFFECT lpDiEffect;
  CHAR szFriendlyName[MAX_PATH];
} DIFILEEFFECT, *LPDIFILEEFFECT;
typedef const DIFILEEFFECT *LPCDIFILEEFFECT;

typedef BOOL(CALLBACK *LPDIENUMEFFECTSCALLBACKA)(LPCDIEFFECTINFOA, LPVOID);
#define LPDIENUMEFFECTSCALLBACK LPDIENUMEFFECTSCALLBACKA
typedef BOOL(CALLBACK *LPDIENUMCREATEDEFFECTOBJECTSCALLBACK)(LPDIRECTINPUTEFFECT, LPVOID);
typedef BOOL(CALLBACK *LPDIENUMEFFECTSINFILECALLBACK)(LPCDIFILEEFFECT, LPVOID);

#define DIEFT_ALL 0x00000000
#define DIEFF_OBJECTIDS 0x00000001
#define DIEFF_OBJECTOFFSETS 0x00000002
#define DIEFF_CARTESIAN 0x00000010
#define DIEFF_POLAR 0x00000020
#define DIEFF_SPHERICAL 0x00000040
#define DIEP_ALLPARAMS 0x000003FF
#define DIES_SOLO 0x00000001
#define DIES_NODOWNLOAD 0x80000000
#define DIGFFS_EMPTY 0x00000001
#define DIGFFS_STOPPED 0x00000002
#define DIGFFS_PAUSED 0x00000004
#define DIGFFS_ACTUATORSON 0x00000010
#define DIGFFS_ACTUATORSOFF 0x00000020
#define DIGFFS_POWERON 0x00000040
#define DIGFFS_POWEROFF 0x00000080
#define DIGFFS_SAFETYSWITCHON 0x00000100
#define DIGFFS_SAFETYSWITCHOFF 0x00000200
#define DIGFFS_USERFFSWITCHON 0x00000400
#define DIGFFS_USERFFSWITCHOFF 0x00000800
#define DIGFFS_DEVICELOST 0x80000000
#define DISFFC_RESET 0x00000001
#define DISFFC_STOPALL 0x00000002
#define DISFFC_PAUSE 0x00000004
#define DISFFC_CONTINUE 0x00000008
#define DISFFC_SETACTUATORSON 0x00000010
#define DISFFC_SETACTUATORSOFF 0x00000020
#define DISDD_CONTINUE 0x00000001

/* The state of the predefined formats. */
typedef struct DIMOUSESTATE {
  LONG lX;
  LONG lY;
  LONG lZ;
  BYTE rgbButtons[4];
} DIMOUSESTATE, *LPDIMOUSESTATE;

typedef struct DIMOUSESTATE2 {
  LONG lX;
  LONG lY;
  LONG lZ;
  BYTE rgbButtons[8];
} DIMOUSESTATE2, *LPDIMOUSESTATE2;

#define DIMOFS_X 0
#define DIMOFS_Y 4
#define DIMOFS_Z 8
#define DIMOFS_BUTTON0 12
#define DIMOFS_BUTTON1 13
#define DIMOFS_BUTTON2 14
#define DIMOFS_BUTTON3 15
#define DIMOFS_BUTTON4 16
#define DIMOFS_BUTTON5 17
#define DIMOFS_BUTTON6 18
#define DIMOFS_BUTTON7 19

typedef struct DIJOYSTATE {
  LONG lX;
  LONG lY;
  LONG lZ;
  LONG lRx;
  LONG lRy;
  LONG lRz;
  LONG rglSlider[2];
  DWORD rgdwPOV[4];
  BYTE rgbButtons[32];
} DIJOYSTATE, *LPDIJOYSTATE;

typedef struct DIJOYSTATE2 {
  LONG lX;
  LONG lY;
  LONG lZ;
  LONG lRx;
  LONG lRy;
  LONG lRz;
  LONG rglSlider[2];
  DWORD rgdwPOV[4];
  BYTE rgbButtons[128];
  LONG lVX;
  LONG lVY;
  LONG lVZ;
  LONG lVRx;
  LONG lVRy;
  LONG lVRz;
  LONG rglVSlider[2];
  LONG lAX;
  LONG lAY;
  LONG lAZ;
  LONG lARx;
  LONG lARy;
  LONG lARz;
  LONG rglASlider[2];
  LONG lFX;
  LONG lFY;
  LONG lFZ;
  LONG lFRx;
  LONG lFRy;
  LONG lFRz;
  LONG rglFSlider[2];
} DIJOYSTATE2, *LPDIJOYSTATE2;

#define DIJOFS_X 0
#define DIJOFS_Y 4
#define DIJOFS_Z 8
#define DIJOFS_RX 12
#define DIJOFS_RY 16
#define DIJOFS_RZ 20
#define DIJOFS_SLIDER(n) (24 + (n) * 4)
#define DIJOFS_POV(n) (32 + (n) * 4)
#define DIJOFS_BUTTON(n) (48 + (n))
#define DIJOFS_BUTTON0 DIJOFS_BUTTON(0)
#define DIJOFS_BUTTON1 DIJOFS_BUTTON(1)
#define DIJOFS_BUTTON2 DIJOFS_BUTTON(2)
#define DIJOFS_BUTTON3 DIJOFS_BUTTON(3)
#define DIJOFS_BUTTON4 DIJOFS_BUTTON(4)
#define DIJOFS_BUTTON5 DIJOFS_BUTTON(5)
#define DIJOFS_BUTTON6 DIJOFS_BUTTON(6)
#define DIJOFS_BUTTON7 DIJOFS_BUTTON(7)

/* The key codes (the scan codes of a PC keyboard; 0x80 is added for the
 * keys with the 0xE0 prefix). */
#define DIK_ESCAPE 0x01
#define DIK_1 0x02
#define DIK_2 0x03
#define DIK_3 0x04
#define DIK_4 0x05
#define DIK_5 0x06
#define DIK_6 0x07
#define DIK_7 0x08
#define DIK_8 0x09
#define DIK_9 0x0A
#define DIK_0 0x0B
#define DIK_MINUS 0x0C
#define DIK_EQUALS 0x0D
#define DIK_BACK 0x0E
#define DIK_TAB 0x0F
#define DIK_Q 0x10
#define DIK_W 0x11
#define DIK_E 0x12
#define DIK_R 0x13
#define DIK_T 0x14
#define DIK_Y 0x15
#define DIK_U 0x16
#define DIK_I 0x17
#define DIK_O 0x18
#define DIK_P 0x19
#define DIK_LBRACKET 0x1A
#define DIK_RBRACKET 0x1B
#define DIK_RETURN 0x1C
#define DIK_LCONTROL 0x1D
#define DIK_A 0x1E
#define DIK_S 0x1F
#define DIK_D 0x20
#define DIK_F 0x21
#define DIK_G 0x22
#define DIK_H 0x23
#define DIK_J 0x24
#define DIK_K 0x25
#define DIK_L 0x26
#define DIK_SEMICOLON 0x27
#define DIK_APOSTROPHE 0x28
#define DIK_GRAVE 0x29
#define DIK_LSHIFT 0x2A
#define DIK_BACKSLASH 0x2B
#define DIK_Z 0x2C
#define DIK_X 0x2D
#define DIK_C 0x2E
#define DIK_V 0x2F
#define DIK_B 0x30
#define DIK_N 0x31
#define DIK_M 0x32
#define DIK_COMMA 0x33
#define DIK_PERIOD 0x34
#define DIK_SLASH 0x35
#define DIK_RSHIFT 0x36
#define DIK_MULTIPLY 0x37
#define DIK_LMENU 0x38
#define DIK_SPACE 0x39
#define DIK_CAPITAL 0x3A
#define DIK_F1 0x3B
#define DIK_F2 0x3C
#define DIK_F3 0x3D
#define DIK_F4 0x3E
#define DIK_F5 0x3F
#define DIK_F6 0x40
#define DIK_F7 0x41
#define DIK_F8 0x42
#define DIK_F9 0x43
#define DIK_F10 0x44
#define DIK_NUMLOCK 0x45
#define DIK_SCROLL 0x46
#define DIK_NUMPAD7 0x47
#define DIK_NUMPAD8 0x48
#define DIK_NUMPAD9 0x49
#define DIK_SUBTRACT 0x4A
#define DIK_NUMPAD4 0x4B
#define DIK_NUMPAD5 0x4C
#define DIK_NUMPAD6 0x4D
#define DIK_ADD 0x4E
#define DIK_NUMPAD1 0x4F
#define DIK_NUMPAD2 0x50
#define DIK_NUMPAD3 0x51
#define DIK_NUMPAD0 0x52
#define DIK_DECIMAL 0x53
#define DIK_OEM_102 0x56
#define DIK_F11 0x57
#define DIK_F12 0x58
#define DIK_F13 0x64
#define DIK_F14 0x65
#define DIK_F15 0x66
#define DIK_KANA 0x70
#define DIK_ABNT_C1 0x73
#define DIK_CONVERT 0x79
#define DIK_NOCONVERT 0x7B
#define DIK_YEN 0x7D
#define DIK_ABNT_C2 0x7E
#define DIK_NUMPADEQUALS 0x8D
#define DIK_PREVTRACK 0x90
#define DIK_CIRCUMFLEX 0x90
#define DIK_AT 0x91
#define DIK_COLON 0x92
#define DIK_UNDERLINE 0x93
#define DIK_KANJI 0x94
#define DIK_STOP 0x95
#define DIK_AX 0x96
#define DIK_UNLABELED 0x97
#define DIK_NEXTTRACK 0x99
#define DIK_NUMPADENTER 0x9C
#define DIK_RCONTROL 0x9D
#define DIK_MUTE 0xA0
#define DIK_CALCULATOR 0xA1
#define DIK_PLAYPAUSE 0xA2
#define DIK_MEDIASTOP 0xA4
#define DIK_VOLUMEDOWN 0xAE
#define DIK_VOLUMEUP 0xB0
#define DIK_WEBHOME 0xB2
#define DIK_NUMPADCOMMA 0xB3
#define DIK_DIVIDE 0xB5
#define DIK_SYSRQ 0xB7
#define DIK_RMENU 0xB8
#define DIK_PAUSE 0xC5
#define DIK_HOME 0xC7
#define DIK_UP 0xC8
#define DIK_PRIOR 0xC9
#define DIK_LEFT 0xCB
#define DIK_RIGHT 0xCD
#define DIK_END 0xCF
#define DIK_DOWN 0xD0
#define DIK_NEXT 0xD1
#define DIK_INSERT 0xD2
#define DIK_DELETE 0xD3
#define DIK_LWIN 0xDB
#define DIK_RWIN 0xDC
#define DIK_APPS 0xDD
#define DIK_POWER 0xDE
#define DIK_SLEEP 0xDF
#define DIK_WAKE 0xE3

#define DIK_BACKSPACE DIK_BACK
#define DIK_NUMPADSTAR DIK_MULTIPLY
#define DIK_LALT DIK_LMENU
#define DIK_CAPSLOCK DIK_CAPITAL
#define DIK_NUMPADMINUS DIK_SUBTRACT
#define DIK_NUMPADPLUS DIK_ADD
#define DIK_NUMPADPERIOD DIK_DECIMAL
#define DIK_NUMPADSLASH DIK_DIVIDE
#define DIK_RALT DIK_RMENU
#define DIK_UPARROW DIK_UP
#define DIK_PGUP DIK_PRIOR
#define DIK_LEFTARROW DIK_LEFT
#define DIK_RIGHTARROW DIK_RIGHT
#define DIK_DOWNARROW DIK_DOWN
#define DIK_PGDN DIK_NEXT

/* The interfaces. */

#undef INTERFACE
#define INTERFACE IDirectInputEffect
DECLARE_INTERFACE_(IDirectInputEffect, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(Initialize)(THIS_ HINSTANCE, DWORD, REFGUID) PURE;
  STDMETHOD(GetEffectGuid)(THIS_ LPGUID) PURE;
  STDMETHOD(GetParameters)(THIS_ LPDIEFFECT, DWORD) PURE;
  STDMETHOD(SetParameters)(THIS_ LPCDIEFFECT, DWORD) PURE;
  STDMETHOD(Start)(THIS_ DWORD, DWORD) PURE;
  STDMETHOD(Stop)(THIS) PURE;
  STDMETHOD(GetEffectStatus)(THIS_ LPDWORD) PURE;
  STDMETHOD(Download)(THIS) PURE;
  STDMETHOD(Unload)(THIS) PURE;
  STDMETHOD(Escape)(THIS_ LPDIEFFESCAPE) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectInputDeviceA
DECLARE_INTERFACE_(IDirectInputDeviceA, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCapabilities)(THIS_ LPDIDEVCAPS) PURE;
  STDMETHOD(EnumObjects)(THIS_ LPDIENUMDEVICEOBJECTSCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetProperty)(THIS_ REFGUID, LPDIPROPHEADER) PURE;
  STDMETHOD(SetProperty)(THIS_ REFGUID, LPCDIPROPHEADER) PURE;
  STDMETHOD(Acquire)(THIS) PURE;
  STDMETHOD(Unacquire)(THIS) PURE;
  STDMETHOD(GetDeviceState)(THIS_ DWORD, LPVOID) PURE;
  STDMETHOD(GetDeviceData)(THIS_ DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD) PURE;
  STDMETHOD(SetDataFormat)(THIS_ LPCDIDATAFORMAT) PURE;
  STDMETHOD(SetEventNotification)(THIS_ HANDLE) PURE;
  STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(GetObjectInfo)(THIS_ LPDIDEVICEOBJECTINSTANCEA, DWORD, DWORD) PURE;
  STDMETHOD(GetDeviceInfo)(THIS_ LPDIDEVICEINSTANCEA) PURE;
  STDMETHOD(RunControlPanel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ HINSTANCE, DWORD, REFGUID) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectInputDevice2A
DECLARE_INTERFACE_(IDirectInputDevice2A, IDirectInputDeviceA) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCapabilities)(THIS_ LPDIDEVCAPS) PURE;
  STDMETHOD(EnumObjects)(THIS_ LPDIENUMDEVICEOBJECTSCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetProperty)(THIS_ REFGUID, LPDIPROPHEADER) PURE;
  STDMETHOD(SetProperty)(THIS_ REFGUID, LPCDIPROPHEADER) PURE;
  STDMETHOD(Acquire)(THIS) PURE;
  STDMETHOD(Unacquire)(THIS) PURE;
  STDMETHOD(GetDeviceState)(THIS_ DWORD, LPVOID) PURE;
  STDMETHOD(GetDeviceData)(THIS_ DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD) PURE;
  STDMETHOD(SetDataFormat)(THIS_ LPCDIDATAFORMAT) PURE;
  STDMETHOD(SetEventNotification)(THIS_ HANDLE) PURE;
  STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(GetObjectInfo)(THIS_ LPDIDEVICEOBJECTINSTANCEA, DWORD, DWORD) PURE;
  STDMETHOD(GetDeviceInfo)(THIS_ LPDIDEVICEINSTANCEA) PURE;
  STDMETHOD(RunControlPanel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ HINSTANCE, DWORD, REFGUID) PURE;
  STDMETHOD(CreateEffect)(THIS_ REFGUID, LPCDIEFFECT, LPDIRECTINPUTEFFECT *, LPUNKNOWN) PURE;
  STDMETHOD(EnumEffects)(THIS_ LPDIENUMEFFECTSCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetEffectInfo)(THIS_ LPDIEFFECTINFOA, REFGUID) PURE;
  STDMETHOD(GetForceFeedbackState)(THIS_ LPDWORD) PURE;
  STDMETHOD(SendForceFeedbackCommand)(THIS_ DWORD) PURE;
  STDMETHOD(EnumCreatedEffectObjects)(THIS_ LPDIENUMCREATEDEFFECTOBJECTSCALLBACK, LPVOID, DWORD)
  PURE;
  STDMETHOD(Escape)(THIS_ LPDIEFFESCAPE) PURE;
  STDMETHOD(Poll)(THIS) PURE;
  STDMETHOD(SendDeviceData)(THIS_ DWORD, LPCDIDEVICEOBJECTDATA, LPDWORD, DWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectInputDevice7A
DECLARE_INTERFACE_(IDirectInputDevice7A, IDirectInputDevice2A) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(GetCapabilities)(THIS_ LPDIDEVCAPS) PURE;
  STDMETHOD(EnumObjects)(THIS_ LPDIENUMDEVICEOBJECTSCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetProperty)(THIS_ REFGUID, LPDIPROPHEADER) PURE;
  STDMETHOD(SetProperty)(THIS_ REFGUID, LPCDIPROPHEADER) PURE;
  STDMETHOD(Acquire)(THIS) PURE;
  STDMETHOD(Unacquire)(THIS) PURE;
  STDMETHOD(GetDeviceState)(THIS_ DWORD, LPVOID) PURE;
  STDMETHOD(GetDeviceData)(THIS_ DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD) PURE;
  STDMETHOD(SetDataFormat)(THIS_ LPCDIDATAFORMAT) PURE;
  STDMETHOD(SetEventNotification)(THIS_ HANDLE) PURE;
  STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(GetObjectInfo)(THIS_ LPDIDEVICEOBJECTINSTANCEA, DWORD, DWORD) PURE;
  STDMETHOD(GetDeviceInfo)(THIS_ LPDIDEVICEINSTANCEA) PURE;
  STDMETHOD(RunControlPanel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ HINSTANCE, DWORD, REFGUID) PURE;
  STDMETHOD(CreateEffect)(THIS_ REFGUID, LPCDIEFFECT, LPDIRECTINPUTEFFECT *, LPUNKNOWN) PURE;
  STDMETHOD(EnumEffects)(THIS_ LPDIENUMEFFECTSCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetEffectInfo)(THIS_ LPDIEFFECTINFOA, REFGUID) PURE;
  STDMETHOD(GetForceFeedbackState)(THIS_ LPDWORD) PURE;
  STDMETHOD(SendForceFeedbackCommand)(THIS_ DWORD) PURE;
  STDMETHOD(EnumCreatedEffectObjects)(THIS_ LPDIENUMCREATEDEFFECTOBJECTSCALLBACK, LPVOID, DWORD)
  PURE;
  STDMETHOD(Escape)(THIS_ LPDIEFFESCAPE) PURE;
  STDMETHOD(Poll)(THIS) PURE;
  STDMETHOD(SendDeviceData)(THIS_ DWORD, LPCDIDEVICEOBJECTDATA, LPDWORD, DWORD) PURE;
  STDMETHOD(EnumEffectsInFile)(THIS_ LPCSTR, LPDIENUMEFFECTSINFILECALLBACK, LPVOID, DWORD) PURE;
  STDMETHOD(WriteEffectToFile)(THIS_ LPCSTR, DWORD, LPDIFILEEFFECT, DWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectInputA
DECLARE_INTERFACE_(IDirectInputA, IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateDevice)(THIS_ REFGUID, LPDIRECTINPUTDEVICEA *, LPUNKNOWN) PURE;
  STDMETHOD(EnumDevices)(THIS_ DWORD, LPDIENUMDEVICESCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetDeviceStatus)(THIS_ REFGUID) PURE;
  STDMETHOD(RunControlPanel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ HINSTANCE, DWORD) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectInput2A
DECLARE_INTERFACE_(IDirectInput2A, IDirectInputA) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateDevice)(THIS_ REFGUID, LPDIRECTINPUTDEVICEA *, LPUNKNOWN) PURE;
  STDMETHOD(EnumDevices)(THIS_ DWORD, LPDIENUMDEVICESCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetDeviceStatus)(THIS_ REFGUID) PURE;
  STDMETHOD(RunControlPanel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ HINSTANCE, DWORD) PURE;
  STDMETHOD(FindDevice)(THIS_ REFGUID, LPCSTR, LPGUID) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectInput7A
DECLARE_INTERFACE_(IDirectInput7A, IDirectInput2A) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
  STDMETHOD(CreateDevice)(THIS_ REFGUID, LPDIRECTINPUTDEVICEA *, LPUNKNOWN) PURE;
  STDMETHOD(EnumDevices)(THIS_ DWORD, LPDIENUMDEVICESCALLBACKA, LPVOID, DWORD) PURE;
  STDMETHOD(GetDeviceStatus)(THIS_ REFGUID) PURE;
  STDMETHOD(RunControlPanel)(THIS_ HWND, DWORD) PURE;
  STDMETHOD(Initialize)(THIS_ HINSTANCE, DWORD) PURE;
  STDMETHOD(FindDevice)(THIS_ REFGUID, LPCSTR, LPGUID) PURE;
  STDMETHOD(CreateDeviceEx)(THIS_ REFGUID, REFIID, LPVOID *, LPUNKNOWN) PURE;
};
#undef INTERFACE

/* The C macros for the methods. */
#if !defined(__cplusplus) || defined(CINTERFACE)
#define IDirectInputA_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectInputA_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectInputA_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputA_CreateDevice(p, a, b, c) (p)->lpVtbl->CreateDevice(p, a, b, c)
#define IDirectInputA_EnumDevices(p, a, b, c, d) (p)->lpVtbl->EnumDevices(p, a, b, c, d)
#define IDirectInputA_GetDeviceStatus(p, a) (p)->lpVtbl->GetDeviceStatus(p, a)
#define IDirectInputA_RunControlPanel(p, a, b) (p)->lpVtbl->RunControlPanel(p, a, b)
#define IDirectInputA_Initialize(p, a, b) (p)->lpVtbl->Initialize(p, a, b)

#define IDirectInput2A_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectInput2A_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectInput2A_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInput2A_CreateDevice(p, a, b, c) (p)->lpVtbl->CreateDevice(p, a, b, c)
#define IDirectInput2A_EnumDevices(p, a, b, c, d) (p)->lpVtbl->EnumDevices(p, a, b, c, d)
#define IDirectInput2A_GetDeviceStatus(p, a) (p)->lpVtbl->GetDeviceStatus(p, a)
#define IDirectInput2A_RunControlPanel(p, a, b) (p)->lpVtbl->RunControlPanel(p, a, b)
#define IDirectInput2A_Initialize(p, a, b) (p)->lpVtbl->Initialize(p, a, b)
#define IDirectInput2A_FindDevice(p, a, b, c) (p)->lpVtbl->FindDevice(p, a, b, c)

#define IDirectInput7A_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectInput7A_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectInput7A_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInput7A_CreateDevice(p, a, b, c) (p)->lpVtbl->CreateDevice(p, a, b, c)
#define IDirectInput7A_EnumDevices(p, a, b, c, d) (p)->lpVtbl->EnumDevices(p, a, b, c, d)
#define IDirectInput7A_GetDeviceStatus(p, a) (p)->lpVtbl->GetDeviceStatus(p, a)
#define IDirectInput7A_RunControlPanel(p, a, b) (p)->lpVtbl->RunControlPanel(p, a, b)
#define IDirectInput7A_Initialize(p, a, b) (p)->lpVtbl->Initialize(p, a, b)
#define IDirectInput7A_FindDevice(p, a, b, c) (p)->lpVtbl->FindDevice(p, a, b, c)
#define IDirectInput7A_CreateDeviceEx(p, a, b, c, d) (p)->lpVtbl->CreateDeviceEx(p, a, b, c, d)

#define IDirectInputDeviceA_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectInputDeviceA_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectInputDeviceA_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputDeviceA_GetCapabilities(p, a) (p)->lpVtbl->GetCapabilities(p, a)
#define IDirectInputDeviceA_EnumObjects(p, a, b, c) (p)->lpVtbl->EnumObjects(p, a, b, c)
#define IDirectInputDeviceA_GetProperty(p, a, b) (p)->lpVtbl->GetProperty(p, a, b)
#define IDirectInputDeviceA_SetProperty(p, a, b) (p)->lpVtbl->SetProperty(p, a, b)
#define IDirectInputDeviceA_Acquire(p) (p)->lpVtbl->Acquire(p)
#define IDirectInputDeviceA_Unacquire(p) (p)->lpVtbl->Unacquire(p)
#define IDirectInputDeviceA_GetDeviceState(p, a, b) (p)->lpVtbl->GetDeviceState(p, a, b)
#define IDirectInputDeviceA_GetDeviceData(p, a, b, c, d) (p)->lpVtbl->GetDeviceData(p, a, b, c, d)
#define IDirectInputDeviceA_SetDataFormat(p, a) (p)->lpVtbl->SetDataFormat(p, a)
#define IDirectInputDeviceA_SetEventNotification(p, a) (p)->lpVtbl->SetEventNotification(p, a)
#define IDirectInputDeviceA_SetCooperativeLevel(p, a, b) (p)->lpVtbl->SetCooperativeLevel(p, a, b)
#define IDirectInputDeviceA_GetObjectInfo(p, a, b, c) (p)->lpVtbl->GetObjectInfo(p, a, b, c)
#define IDirectInputDeviceA_GetDeviceInfo(p, a) (p)->lpVtbl->GetDeviceInfo(p, a)
#define IDirectInputDeviceA_RunControlPanel(p, a, b) (p)->lpVtbl->RunControlPanel(p, a, b)
#define IDirectInputDeviceA_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)

#define IDirectInputDevice2A_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectInputDevice2A_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectInputDevice2A_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputDevice2A_GetCapabilities(p, a) (p)->lpVtbl->GetCapabilities(p, a)
#define IDirectInputDevice2A_EnumObjects(p, a, b, c) (p)->lpVtbl->EnumObjects(p, a, b, c)
#define IDirectInputDevice2A_GetProperty(p, a, b) (p)->lpVtbl->GetProperty(p, a, b)
#define IDirectInputDevice2A_SetProperty(p, a, b) (p)->lpVtbl->SetProperty(p, a, b)
#define IDirectInputDevice2A_Acquire(p) (p)->lpVtbl->Acquire(p)
#define IDirectInputDevice2A_Unacquire(p) (p)->lpVtbl->Unacquire(p)
#define IDirectInputDevice2A_GetDeviceState(p, a, b) (p)->lpVtbl->GetDeviceState(p, a, b)
#define IDirectInputDevice2A_GetDeviceData(p, a, b, c, d) (p)->lpVtbl->GetDeviceData(p, a, b, c, d)
#define IDirectInputDevice2A_SetDataFormat(p, a) (p)->lpVtbl->SetDataFormat(p, a)
#define IDirectInputDevice2A_SetEventNotification(p, a) (p)->lpVtbl->SetEventNotification(p, a)
#define IDirectInputDevice2A_SetCooperativeLevel(p, a, b) (p)->lpVtbl->SetCooperativeLevel(p, a, b)
#define IDirectInputDevice2A_GetObjectInfo(p, a, b, c) (p)->lpVtbl->GetObjectInfo(p, a, b, c)
#define IDirectInputDevice2A_GetDeviceInfo(p, a) (p)->lpVtbl->GetDeviceInfo(p, a)
#define IDirectInputDevice2A_RunControlPanel(p, a, b) (p)->lpVtbl->RunControlPanel(p, a, b)
#define IDirectInputDevice2A_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectInputDevice2A_CreateEffect(p, a, b, c, d) (p)->lpVtbl->CreateEffect(p, a, b, c, d)
#define IDirectInputDevice2A_EnumEffects(p, a, b, c) (p)->lpVtbl->EnumEffects(p, a, b, c)
#define IDirectInputDevice2A_GetEffectInfo(p, a, b) (p)->lpVtbl->GetEffectInfo(p, a, b)
#define IDirectInputDevice2A_GetForceFeedbackState(p, a) (p)->lpVtbl->GetForceFeedbackState(p, a)
#define IDirectInputDevice2A_SendForceFeedbackCommand(p, a)                                        \
  (p)->lpVtbl->SendForceFeedbackCommand(p, a)
#define IDirectInputDevice2A_EnumCreatedEffectObjects(p, a, b, c)                                  \
  (p)->lpVtbl->EnumCreatedEffectObjects(p, a, b, c)
#define IDirectInputDevice2A_Escape(p, a) (p)->lpVtbl->Escape(p, a)
#define IDirectInputDevice2A_Poll(p) (p)->lpVtbl->Poll(p)
#define IDirectInputDevice2A_SendDeviceData(p, a, b, c, d)                                         \
  (p)->lpVtbl->SendDeviceData(p, a, b, c, d)

#define IDirectInputDevice7A_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectInputDevice7A_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectInputDevice7A_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputDevice7A_GetCapabilities(p, a) (p)->lpVtbl->GetCapabilities(p, a)
#define IDirectInputDevice7A_EnumObjects(p, a, b, c) (p)->lpVtbl->EnumObjects(p, a, b, c)
#define IDirectInputDevice7A_GetProperty(p, a, b) (p)->lpVtbl->GetProperty(p, a, b)
#define IDirectInputDevice7A_SetProperty(p, a, b) (p)->lpVtbl->SetProperty(p, a, b)
#define IDirectInputDevice7A_Acquire(p) (p)->lpVtbl->Acquire(p)
#define IDirectInputDevice7A_Unacquire(p) (p)->lpVtbl->Unacquire(p)
#define IDirectInputDevice7A_GetDeviceState(p, a, b) (p)->lpVtbl->GetDeviceState(p, a, b)
#define IDirectInputDevice7A_GetDeviceData(p, a, b, c, d) (p)->lpVtbl->GetDeviceData(p, a, b, c, d)
#define IDirectInputDevice7A_SetDataFormat(p, a) (p)->lpVtbl->SetDataFormat(p, a)
#define IDirectInputDevice7A_SetEventNotification(p, a) (p)->lpVtbl->SetEventNotification(p, a)
#define IDirectInputDevice7A_SetCooperativeLevel(p, a, b) (p)->lpVtbl->SetCooperativeLevel(p, a, b)
#define IDirectInputDevice7A_GetObjectInfo(p, a, b, c) (p)->lpVtbl->GetObjectInfo(p, a, b, c)
#define IDirectInputDevice7A_GetDeviceInfo(p, a) (p)->lpVtbl->GetDeviceInfo(p, a)
#define IDirectInputDevice7A_RunControlPanel(p, a, b) (p)->lpVtbl->RunControlPanel(p, a, b)
#define IDirectInputDevice7A_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectInputDevice7A_CreateEffect(p, a, b, c, d) (p)->lpVtbl->CreateEffect(p, a, b, c, d)
#define IDirectInputDevice7A_EnumEffects(p, a, b, c) (p)->lpVtbl->EnumEffects(p, a, b, c)
#define IDirectInputDevice7A_GetEffectInfo(p, a, b) (p)->lpVtbl->GetEffectInfo(p, a, b)
#define IDirectInputDevice7A_GetForceFeedbackState(p, a) (p)->lpVtbl->GetForceFeedbackState(p, a)
#define IDirectInputDevice7A_SendForceFeedbackCommand(p, a)                                        \
  (p)->lpVtbl->SendForceFeedbackCommand(p, a)
#define IDirectInputDevice7A_EnumCreatedEffectObjects(p, a, b, c)                                  \
  (p)->lpVtbl->EnumCreatedEffectObjects(p, a, b, c)
#define IDirectInputDevice7A_Escape(p, a) (p)->lpVtbl->Escape(p, a)
#define IDirectInputDevice7A_Poll(p) (p)->lpVtbl->Poll(p)
#define IDirectInputDevice7A_SendDeviceData(p, a, b, c, d)                                         \
  (p)->lpVtbl->SendDeviceData(p, a, b, c, d)
#define IDirectInputDevice7A_EnumEffectsInFile(p, a, b, c, d)                                      \
  (p)->lpVtbl->EnumEffectsInFile(p, a, b, c, d)
#define IDirectInputDevice7A_WriteEffectToFile(p, a, b, c, d)                                      \
  (p)->lpVtbl->WriteEffectToFile(p, a, b, c, d)

#define IDirectInputEffect_QueryInterface(p, a, b) (p)->lpVtbl->QueryInterface(p, a, b)
#define IDirectInputEffect_AddRef(p) (p)->lpVtbl->AddRef(p)
#define IDirectInputEffect_Release(p) (p)->lpVtbl->Release(p)
#define IDirectInputEffect_Initialize(p, a, b, c) (p)->lpVtbl->Initialize(p, a, b, c)
#define IDirectInputEffect_GetEffectGuid(p, a) (p)->lpVtbl->GetEffectGuid(p, a)
#define IDirectInputEffect_GetParameters(p, a, b) (p)->lpVtbl->GetParameters(p, a, b)
#define IDirectInputEffect_SetParameters(p, a, b) (p)->lpVtbl->SetParameters(p, a, b)
#define IDirectInputEffect_Start(p, a, b) (p)->lpVtbl->Start(p, a, b)
#define IDirectInputEffect_Stop(p) (p)->lpVtbl->Stop(p)
#define IDirectInputEffect_GetEffectStatus(p, a) (p)->lpVtbl->GetEffectStatus(p, a)
#define IDirectInputEffect_Download(p) (p)->lpVtbl->Download(p)
#define IDirectInputEffect_Unload(p) (p)->lpVtbl->Unload(p)
#define IDirectInputEffect_Escape(p, a) (p)->lpVtbl->Escape(p, a)

/* The names without A. */
#define IDirectInput_QueryInterface IDirectInputA_QueryInterface
#define IDirectInput_AddRef IDirectInputA_AddRef
#define IDirectInput_Release IDirectInputA_Release
#define IDirectInput_CreateDevice IDirectInputA_CreateDevice
#define IDirectInput_EnumDevices IDirectInputA_EnumDevices
#define IDirectInput_GetDeviceStatus IDirectInputA_GetDeviceStatus
#define IDirectInput_RunControlPanel IDirectInputA_RunControlPanel
#define IDirectInput_Initialize IDirectInputA_Initialize
#define IDirectInput2_QueryInterface IDirectInput2A_QueryInterface
#define IDirectInput2_AddRef IDirectInput2A_AddRef
#define IDirectInput2_Release IDirectInput2A_Release
#define IDirectInput2_CreateDevice IDirectInput2A_CreateDevice
#define IDirectInput2_EnumDevices IDirectInput2A_EnumDevices
#define IDirectInput2_GetDeviceStatus IDirectInput2A_GetDeviceStatus
#define IDirectInput2_RunControlPanel IDirectInput2A_RunControlPanel
#define IDirectInput2_Initialize IDirectInput2A_Initialize
#define IDirectInput2_FindDevice IDirectInput2A_FindDevice
#define IDirectInput7_QueryInterface IDirectInput7A_QueryInterface
#define IDirectInput7_AddRef IDirectInput7A_AddRef
#define IDirectInput7_Release IDirectInput7A_Release
#define IDirectInput7_CreateDevice IDirectInput7A_CreateDevice
#define IDirectInput7_EnumDevices IDirectInput7A_EnumDevices
#define IDirectInput7_GetDeviceStatus IDirectInput7A_GetDeviceStatus
#define IDirectInput7_RunControlPanel IDirectInput7A_RunControlPanel
#define IDirectInput7_Initialize IDirectInput7A_Initialize
#define IDirectInput7_FindDevice IDirectInput7A_FindDevice
#define IDirectInput7_CreateDeviceEx IDirectInput7A_CreateDeviceEx
#define IDirectInputDevice_QueryInterface IDirectInputDeviceA_QueryInterface
#define IDirectInputDevice_AddRef IDirectInputDeviceA_AddRef
#define IDirectInputDevice_Release IDirectInputDeviceA_Release
#define IDirectInputDevice_GetCapabilities IDirectInputDeviceA_GetCapabilities
#define IDirectInputDevice_EnumObjects IDirectInputDeviceA_EnumObjects
#define IDirectInputDevice_GetProperty IDirectInputDeviceA_GetProperty
#define IDirectInputDevice_SetProperty IDirectInputDeviceA_SetProperty
#define IDirectInputDevice_Acquire IDirectInputDeviceA_Acquire
#define IDirectInputDevice_Unacquire IDirectInputDeviceA_Unacquire
#define IDirectInputDevice_GetDeviceState IDirectInputDeviceA_GetDeviceState
#define IDirectInputDevice_GetDeviceData IDirectInputDeviceA_GetDeviceData
#define IDirectInputDevice_SetDataFormat IDirectInputDeviceA_SetDataFormat
#define IDirectInputDevice_SetEventNotification IDirectInputDeviceA_SetEventNotification
#define IDirectInputDevice_SetCooperativeLevel IDirectInputDeviceA_SetCooperativeLevel
#define IDirectInputDevice_GetObjectInfo IDirectInputDeviceA_GetObjectInfo
#define IDirectInputDevice_GetDeviceInfo IDirectInputDeviceA_GetDeviceInfo
#define IDirectInputDevice_RunControlPanel IDirectInputDeviceA_RunControlPanel
#define IDirectInputDevice_Initialize IDirectInputDeviceA_Initialize
#define IDirectInputDevice2_QueryInterface IDirectInputDevice2A_QueryInterface
#define IDirectInputDevice2_AddRef IDirectInputDevice2A_AddRef
#define IDirectInputDevice2_Release IDirectInputDevice2A_Release
#define IDirectInputDevice2_GetCapabilities IDirectInputDevice2A_GetCapabilities
#define IDirectInputDevice2_EnumObjects IDirectInputDevice2A_EnumObjects
#define IDirectInputDevice2_GetProperty IDirectInputDevice2A_GetProperty
#define IDirectInputDevice2_SetProperty IDirectInputDevice2A_SetProperty
#define IDirectInputDevice2_Acquire IDirectInputDevice2A_Acquire
#define IDirectInputDevice2_Unacquire IDirectInputDevice2A_Unacquire
#define IDirectInputDevice2_GetDeviceState IDirectInputDevice2A_GetDeviceState
#define IDirectInputDevice2_GetDeviceData IDirectInputDevice2A_GetDeviceData
#define IDirectInputDevice2_SetDataFormat IDirectInputDevice2A_SetDataFormat
#define IDirectInputDevice2_SetEventNotification IDirectInputDevice2A_SetEventNotification
#define IDirectInputDevice2_SetCooperativeLevel IDirectInputDevice2A_SetCooperativeLevel
#define IDirectInputDevice2_GetObjectInfo IDirectInputDevice2A_GetObjectInfo
#define IDirectInputDevice2_GetDeviceInfo IDirectInputDevice2A_GetDeviceInfo
#define IDirectInputDevice2_RunControlPanel IDirectInputDevice2A_RunControlPanel
#define IDirectInputDevice2_Initialize IDirectInputDevice2A_Initialize
#define IDirectInputDevice2_CreateEffect IDirectInputDevice2A_CreateEffect
#define IDirectInputDevice2_EnumEffects IDirectInputDevice2A_EnumEffects
#define IDirectInputDevice2_GetEffectInfo IDirectInputDevice2A_GetEffectInfo
#define IDirectInputDevice2_GetForceFeedbackState IDirectInputDevice2A_GetForceFeedbackState
#define IDirectInputDevice2_SendForceFeedbackCommand IDirectInputDevice2A_SendForceFeedbackCommand
#define IDirectInputDevice2_EnumCreatedEffectObjects IDirectInputDevice2A_EnumCreatedEffectObjects
#define IDirectInputDevice2_Escape IDirectInputDevice2A_Escape
#define IDirectInputDevice2_Poll IDirectInputDevice2A_Poll
#define IDirectInputDevice2_SendDeviceData IDirectInputDevice2A_SendDeviceData
#define IDirectInputDevice7_QueryInterface IDirectInputDevice7A_QueryInterface
#define IDirectInputDevice7_AddRef IDirectInputDevice7A_AddRef
#define IDirectInputDevice7_Release IDirectInputDevice7A_Release
#define IDirectInputDevice7_GetCapabilities IDirectInputDevice7A_GetCapabilities
#define IDirectInputDevice7_EnumObjects IDirectInputDevice7A_EnumObjects
#define IDirectInputDevice7_GetProperty IDirectInputDevice7A_GetProperty
#define IDirectInputDevice7_SetProperty IDirectInputDevice7A_SetProperty
#define IDirectInputDevice7_Acquire IDirectInputDevice7A_Acquire
#define IDirectInputDevice7_Unacquire IDirectInputDevice7A_Unacquire
#define IDirectInputDevice7_GetDeviceState IDirectInputDevice7A_GetDeviceState
#define IDirectInputDevice7_GetDeviceData IDirectInputDevice7A_GetDeviceData
#define IDirectInputDevice7_SetDataFormat IDirectInputDevice7A_SetDataFormat
#define IDirectInputDevice7_SetEventNotification IDirectInputDevice7A_SetEventNotification
#define IDirectInputDevice7_SetCooperativeLevel IDirectInputDevice7A_SetCooperativeLevel
#define IDirectInputDevice7_GetObjectInfo IDirectInputDevice7A_GetObjectInfo
#define IDirectInputDevice7_GetDeviceInfo IDirectInputDevice7A_GetDeviceInfo
#define IDirectInputDevice7_RunControlPanel IDirectInputDevice7A_RunControlPanel
#define IDirectInputDevice7_Initialize IDirectInputDevice7A_Initialize
#define IDirectInputDevice7_CreateEffect IDirectInputDevice7A_CreateEffect
#define IDirectInputDevice7_EnumEffects IDirectInputDevice7A_EnumEffects
#define IDirectInputDevice7_GetEffectInfo IDirectInputDevice7A_GetEffectInfo
#define IDirectInputDevice7_GetForceFeedbackState IDirectInputDevice7A_GetForceFeedbackState
#define IDirectInputDevice7_SendForceFeedbackCommand IDirectInputDevice7A_SendForceFeedbackCommand
#define IDirectInputDevice7_EnumCreatedEffectObjects IDirectInputDevice7A_EnumCreatedEffectObjects
#define IDirectInputDevice7_Escape IDirectInputDevice7A_Escape
#define IDirectInputDevice7_Poll IDirectInputDevice7A_Poll
#define IDirectInputDevice7_SendDeviceData IDirectInputDevice7A_SendDeviceData
#define IDirectInputDevice7_EnumEffectsInFile IDirectInputDevice7A_EnumEffectsInFile
#define IDirectInputDevice7_WriteEffectToFile IDirectInputDevice7A_WriteEffectToFile
#endif

/* Makes a DirectInput object. version is the DIRECTINPUT_VERSION of the
 * program (0x0300 to 0x0700). */
HRESULT WINAPI DirectInputCreateA(HINSTANCE inst, DWORD version, LPDIRECTINPUTA *out,
                                  LPUNKNOWN outer);
/* Makes a DirectInput object with the interface riid (IDirectInput,
 * IDirectInput2 or IDirectInput7). */
HRESULT WINAPI DirectInputCreateEx(HINSTANCE inst, DWORD version, REFIID riid, LPVOID *out,
                                   LPUNKNOWN outer);
#define DirectInputCreate DirectInputCreateA

#ifdef __cplusplus
}
#endif

#endif /* __DINPUT_INCLUDED__ */
