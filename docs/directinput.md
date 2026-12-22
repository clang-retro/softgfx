# DirectInput

`libsgfx-dinput.a` implements DirectInput of DirectX 3, 5, 7 and 8. The
header is `include/dinput.h`. The library reads the keyboard, the mouse
and the joysticks of each back end.

## Interfaces

| Interface | Version | Notes |
| --- | --- | --- |
| `IDirectInputA` | DirectX 3 | `DirectInputCreateA` gives it. |
| `IDirectInput2A` | DirectX 5 | `FindDevice` gives `DIERR_DEVICENOTREG`. |
| `IDirectInput7A` | DirectX 7 | `DirectInputCreateEx` gives it. `CreateDeviceEx`. |
| `IDirectInputDeviceA` | DirectX 3 | The keyboard, the mouse and the joysticks. |
| `IDirectInputDevice2A` | DirectX 5 | `Poll`. No force feedback. |
| `IDirectInputDevice7A` | DirectX 7 | No effect files. |
| `IDirectInput8A` | DirectX 8 | `DirectInput8Create` gives it. `EnumDevicesBySemantics`. `ConfigureDevices` has no dialog. |
| `IDirectInputDevice8A` | DirectX 8 | `BuildActionMap`, `SetActionMap`. `GetImageInfo` gives no images. |

All the interfaces of one object are one object in memory.
`QueryInterface` gives each version of DirectX 3 to 7. An object of
DirectInput 8 and its devices give only the interfaces of DirectX 8,
as in DirectX 8. softgfx supplies only the ANSI
("A") interfaces. `IDirectInput` is `IDirectInputA`, also when
`UNICODE` is set.

## How to get the interfaces

1. Call `DirectInputCreate` with the `DIRECTINPUT_VERSION` of the
   program (0x0300 to 0x0700). For the DirectX 7 interface, call
   `DirectInputCreateEx` with `IID_IDirectInput7A`.
2. Call `CreateDevice` with `GUID_SysKeyboard`, `GUID_SysMouse`, or the
   instance GUID of a joystick from `EnumDevices`.
3. Call `SetDataFormat` with `c_dfDIKeyboard`, `c_dfDIMouse`,
   `c_dfDIMouse2`, `c_dfDIJoystick`, `c_dfDIJoystick2`, or a data
   format of the program.
4. Call `SetCooperativeLevel`, then `Acquire`.
5. Call `GetDeviceState` for the state, or `GetDeviceData` for the
   buffered changes. To use the buffer, set `DIPROP_BUFFERSIZE` before
   `Acquire`.

For DirectInput 8:

1. Call `DirectInput8Create` with version 0x0800 and
   `IID_IDirectInput8A`. `DirectInputCreate` and `DirectInputCreateEx`
   do not accept version 0x0800.
2. Call `CreateDevice` as for the older versions. The device is an
   `IDirectInputDevice8A`.
3. Use a data format, or an action map (refer to "Action mapping").

## Devices

| Device | GUID | Objects |
| --- | --- | --- |
| Keyboard | `GUID_SysKeyboard` | One button for each key of a 101-key keyboard. The key codes are the `DIK_` values. |
| Mouse | `GUID_SysMouse` | The X axis, the Y axis, the wheel (Z) and 8 buttons |
| Joystick | From `EnumDevices` | Up to 8 axes, 32 buttons and 4 POVs |

`EnumDevices` gives the mouse, the keyboard, then the joysticks.
`GUID_Joystick` also selects the first joystick.

In DirectInput 8, `dwDevType` has the `DI8DEVTYPE_` values:
`DI8DEVTYPE_KEYBOARD` (subtype `DI8DEVTYPEKEYBOARD_PCENH`),
`DI8DEVTYPE_MOUSE` (subtype `DI8DEVTYPEMOUSE_TRADITIONAL`) and
`DI8DEVTYPE_JOYSTICK` (subtype `DI8DEVTYPEJOYSTICK_STANDARD`).
`IDirectInput8::EnumDevices` accepts a class (`DI8DEVCLASS_POINTER`,
`DI8DEVCLASS_KEYBOARD`, `DI8DEVCLASS_GAMECTRL`) or a type. The other
types are correct values, but no device has them.

## Data formats

`SetDataFormat` connects each object of the format to one object of the
device. An object of the format selects a device object by its type
GUID, by its type (axis, button or POV) and by its instance number, or
by any instance (`DIDFT_ANYINSTANCE`). When no device object agrees,
the call fails, but not for an object with `DIDFT_OPTIONAL`. An axis or
a POV is 4 bytes at an offset that is a multiple of 4. A button is 1
byte. A POV of the format without a device object has the value -1
(the center).

## The buffer

Each acquired device with a buffer receives one item for each change
of an object in its data format. An item has the offset of the object
in the data format, the value, the time in milliseconds and a sequence
number. All devices use one sequence. When the buffer is full, the
oldest item is lost and `GetDeviceData` gives `DI_BUFFEROVERFLOW`.

`GetDeviceData` with `DIGDD_PEEK` keeps the items in the buffer. With
a NULL array and a count of `INFINITE`, it removes all the items.

`GetDeviceData` accepts two item sizes: `DIDEVICEOBJECTDATA_DX3` (16
bytes) and the item of DirectX 8, which also has `uAppData`. A program
with `DIRECTINPUT_VERSION` 0x0800 or more gets the item of DirectX 8
as `DIDEVICEOBJECTDATA`. `uAppData` is the `DIPROP_APPDATA` of the
object, or the `uAppData` of its action.

## Properties

| Property | Device | Notes |
| --- | --- | --- |
| `DIPROP_BUFFERSIZE` | All | Set it before `Acquire`. At most 65536 items. |
| `DIPROP_AXISMODE` | Mouse | `DIPROPAXISMODE_REL` (the default) or `DIPROPAXISMODE_ABS`. A data format with `DIDF_ABSAXIS` also sets the absolute mode. |
| `DIPROP_GRANULARITY` | Mouse | Read only. 120 for the wheel, 1 for the other axes. |
| `DIPROP_RANGE` | Joystick | The default is 0 to 65535. For one axis or for all the axes. |
| `DIPROP_DEADZONE` | Joystick | 0 to 10000. The default is 0. |
| `DIPROP_SATURATION` | Joystick | 0 to 10000. The default is 10000. |
| `DIPROP_CALIBRATIONMODE` | Joystick | With `DIPROPCALIBRATIONMODE_RAW`, an axis gives -32768 to 32767. |
| `DIPROP_JOYSTICKID` | Joystick | Read only. The joystick number. |
| `DIPROP_APPDATA` | All | For one object (`DIPROPPOINTER`). The `uAppData` of its buffered items. |

The other properties give `DIERR_UNSUPPORTED`.

## Action mapping

A program of DirectInput 8 gives its actions in a `DIACTIONFORMAT`.
Each action has a semantic: what the action does. `BuildActionMap`
selects a device object for each action. `SetActionMap` then sets the
data format of the device: action k is at offset k × 4 of the state,
and each buffered item has the `uAppData` of its action.

`BuildActionMap` selects the objects as follows:

1. An action with `DIA_APPNOMAP` gets no object.
2. An action with `DIA_APPMAPPED` keeps the object of its
   `guidInstance` and `dwObjID` (`dwHow` is `DIAH_APPREQUESTED`).
   `DIDBAM_INITIALIZE` removes these objects too.
3. With `DIDBAM_PRESERVE`, each action that has an object keeps it.
4. The device gives an object to each other action from its
   semantic, first the priority 1 actions, then the priority 2
   actions (`dwHow` is `DIAH_DEFAULT`). When the device has no
   object for an action, an object of another device stays.

| Semantic | Device | Object |
| --- | --- | --- |
| `DIKEYBOARD_` values | Keyboard | The key |
| `DIMOUSE_` values | Mouse | The axis or the button |
| An action of a genre (for example `DIAXIS_DRIVINGR_STEER`), or any (`DIAXIS_ANY_`, `DIBUTTON_ANY`, `DIPOV_ANY_`) | Mouse, joystick | A free object of the type (axis, button or POV). For an axis, the axis of its hint when that axis is free, else the first free axis. |

The keyboard has no default keys for the actions of a genre. A
program sets the keys with `DIKEYBOARD_` semantics or with
`DIA_APPMAPPED`.

### The genre header

`include/dinputgenre.h` has the 41 genres (`DIVIRTUAL_`) and the
names of all their actions (`DIAXIS_`, `DIBUTTON_` and
`DIHATSWITCH_`). `dinput.h` includes it. The names and the priorities
are from the published DirectInput reference (the "Action Mapping
Constants" pages). The reference does not give the values. Thus
`tools/gen-digenre.py` gives each name a value of softgfx from
`tools/digenre.txt`.

A softgfx semantic has these parts (refer to the `DISEM_` macros of
`dinput.h`):

| Bits | Part |
| --- | --- |
| 24 to 31 | The genre. 0x81 is a key of the keyboard, 0x82 an object of the mouse, 0xFF any object. |
| 16 to 18 | The axis hint (`DISEM_HINT_`): the axis to select when it is free |
| 14 | Set for a priority 2 action |
| 9 and 10 | The type: axis, button or POV |
| 8 | Set for an axis with relative data |
| 0 to 7 | The number of the action in its genre, the `DIK_` code, or the `DIMOFS_` offset |

The script gives the hints from the last word of an axis name. For
example, `STEER` and `LATERAL` prefer the X axis, `MOVE` and
`ACCELERATE` the Y axis, and `THROTTLE` the Z axis.

The values of softgfx are not the values of other DirectInput
headers. A program that is compiled with `dinput.h` of softgfx gets
the correct values. A program that writes semantics as numbers must
use the macros.

The reference writes three actions of the hockey defense genre with
the prefix of the hockey offense genre (`HOCKEYO_`). In softgfx they
have the prefix `HOCKEYD_`. The reference also does not list
`DIBUTTON_FPS_STEP_LEFT_LINK` and `DIBUTTON_FPS_STEP_RIGHT_LINK`, the
links of `DIAXIS_FPS_SIDESTEP`. softgfx adds them.

A check against the names in a vendor header found the same 1217
names (actions, genres, `DIK_`, `DIKEYBOARD_`, `DIMOUSE_` and
`*_ANY`). The check compared only SHA-256 hashes of the names. It did
not copy a value or a line from that header.

To change the data, edit `tools/digenre.txt` and run
`python3 tools/gen-digenre.py`.

`SetActionMap` also sets the buffer size (`dwBufferSize`) and, for a
joystick, the range of each axis (`lAxisMin` to `lAxisMax`, not for an
action with `DIA_NORANGE`).

`EnumDevicesBySemantics` gives the joysticks, the keyboard, then the
mouse. The flags tell which device maps priority 1 actions
(`DIEDBS_MAPPEDPRI1`) or priority 2 actions (`DIEDBS_MAPPEDPRI2`). The
action format does not change. The device is released when the
callback returns: the callback calls `AddRef` to keep it.

softgfx keeps no user settings: the user name is not used.

## Cooperative levels

`SetCooperativeLevel` needs one of `DISCL_EXCLUSIVE` and
`DISCL_NONEXCLUSIVE`, and one of `DISCL_FOREGROUND` and
`DISCL_BACKGROUND`. The exclusive background level is not supported
for the keyboard. Only one device of a type can be acquired with the
exclusive level: `Acquire` of a second device gives
`DIERR_OTHERAPPHASPRIO`.

softgfx does not unacquire a device when the window goes to the
background.

## Events

`SetEventNotification` sets an event that the device signals at each
change. On Win32, the event is a Win32 event. On the systems that are
not Windows, `sgfx_win.h` declares `CreateEvent`, `SetEvent`,
`ResetEvent`, `WaitForSingleObject` and `CloseHandle`. Win16 has no
events: the device keeps the handle, but it does not signal it.

## The input core

The back ends send each change to the input core (`src/core/input.c`,
in `libsgfx.a`). The input core keeps the state of the keys, the mouse
buttons and the joysticks, and gives each change to DirectInput.
DirectInput reads the back end (`sgfx_plat_input_poll`) in
`Acquire`, `GetDeviceState`, `GetDeviceData` and `Poll`.

| Back end | Keyboard | Mouse | Joysticks |
| --- | --- | --- | --- |
| `x11` | The key events of the window. The key code comes from the key symbol. | The pointer movement in the window, the buttons, the wheel (buttons 4 and 5) | `/dev/input/js0` to `js3` on Linux. A hat is a POV. |
| `gdi` | The key messages of a softgfx window. When the program has its own windows: `GetAsyncKeyState`. | `GetCursorPos`, `GetAsyncKeyState`, and the wheel messages of a softgfx window | `joyGetPosEx` on Win32 (6 axes, 32 buttons, 1 POV), `joyGetPos` on Win16 (3 axes, 4 buttons) |
| `dos` | A handler of IRQ 1 (INT 9) | The INT 33h driver, with the wheel of the CuteMouse API | The game port: two joysticks with two axes and two buttons |
| `carbon` | The raw key events of the window | The mouse events of the window | None |
| `memory` | None. The tests call the input core. | None | None |

## Back end notes

- **x11.** The automatic repeat of X11 sends a release and a press. The
  back end removes the release. When the window loses the focus, all
  the keys go up.
- **gdi.** Windows 95 does not tell the left and the right Shift, Ctrl
  and Alt keys apart in `GetAsyncKeyState`. Then the left key is down.
- **dos.** The interrupt handler reads port 60h into a ring and calls
  the old handler. Thus the BIOS still receives the keys and
  `SgfxReadKey` operates. The handler is removed when the last
  DirectInput object is released, or when the program ends. The game
  port has no calibration: the first reading is the center, and the
  range grows with the values that it sees.
- **carbon.** The Mac key codes are for the US layout.

## Limits

- No force feedback. `CreateEffect` gives `DIERR_DEVICENOTREG`.
- No Unicode ("W") interfaces.
- No user interface for `ConfigureDevices`, and no device images.
- The mouse axes give the movement of the pointer of the system. The
  pointer stops at the edge of the screen. Exclusive mode does not
  hide or capture the pointer.

## The example

`examples/diinput.c` shows the keys that are down as a grid of 256
cells, a cursor that the mouse moves, the mouse buttons and the first
joystick. It writes each key change from the buffer:
`diinput: key 0x1e down`. The CI sends the key A to it with `xdotool`
(X11 and Wine) and with `AUTOTYPE` (DOSBox-X), and looks for that line.
