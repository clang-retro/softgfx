# Display back ends

Each build has one display back end. Set it with `BACKEND`.

| Back end | File | Targets | Window | Display |
| --- | --- | --- | --- | --- |
| `x11` | `src/platform/x11.c` | Linux, BSD and other Unix systems | An X11 window | `XPutImage` of a 32-bit image. The visual must be TrueColor with 24 bits. |
| `carbon` | `src/platform/carbon.c` | Mac OS X 10.3 to 10.7, PowerPC and Intel | A Carbon window | `CopyBits` from a 32-bit GWorld |
| `gdi` | `src/platform/gdi.c` | Windows 3.0 and later, Win32 | A window of the class `softgfx` | `StretchDIBits` |
| `dos` | `src/platform/dos.c` | 32-bit DOS (`i386-pc-msdos`) | The full screen | VGA mode 13h, or a VESA mode with a linear frame buffer |
| `memory` | `src/platform/memory.c` | All | A frame in memory | None. The tests read the frame. |

## x11

- The window has a fixed size. `SetDisplayMode` changes its size.
- `WaitForVerticalBlank` waits to the next 1/60 second.

## carbon

- A program without an application bundle becomes a program in the
  front with `TransformProcessType` (Mac OS X 10.3 and later).
- The GWorld has the bytes A, R, G and B. On Intel, the back end
  changes the byte order.

## gdi

- Windows 3.x has no top-down DIBs. The back end gives the rows as a
  bottom-up DIB and mirrors the destination up to down.
- Windows 3.x has no DIBs with 16 or 32 bits. The back end changes these
  bitmaps to 24 bits in bands of about 32 KiB.
- On Win16, the back end gets the instance handle from the start code
  of the C library (`__win16_hinstance`).
- On Win16, `malloc` cannot give a block of more than 32 KiB. softgfx
  gets the pixel memory of surfaces and WinG bitmaps from `GlobalAlloc`.
  Each block is at most 64 KiB.

## dos

- The back end reads the VESA modes at the first use: the modes with a
  linear frame buffer and 8, 15, 16, 24 or 32 bits.
- In an 8-bit mode, an 8-bit bitmap is copied without a change, and its
  palette goes to the DAC.
- An other bitmap is changed to the format of the mode. In an 8-bit
  mode, it is dithered to the halftone palette.
- `WaitForVerticalBlank` reads port 3DAh.
- The keyboard is read through INT 16h.

## Input

Each back end also gives the input of DirectInput: the keyboard, the
mouse and the joysticks. Refer to [directinput.md](directinput.md).

## Sound

Each back end has a sound device for DirectSound: ALSA or OSS (`x11`),
`waveOut` (`gdi`), a Sound Blaster (`dos`), the Sound Manager
(`carbon`), or a test device (`memory`). Refer to
[directsound.md](directsound.md).
