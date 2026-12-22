# Using softgfx

## Include and link

Add the `include` folder of softgfx to the include path. Link the
libraries of the APIs that the program uses, then `libsgfx.a`, then the
libraries of the back end:

```sh
cc -Isoftgfx/include game.c softgfx/build/libsgfx-ddraw.a softgfx/build/libsgfx.a -lX11
```

A Direct3D program also links `libsgfx-d3d.a` (first) and the softgl
library (last), and the math library:

```sh
cc -Isoftgfx/include game.c softgfx/build/libsgfx-d3d.a softgfx/build/libsgfx-ddraw.a \
  softgfx/build/libsgfx.a softgl/build/libsoftgl.a -lX11 -lm
```

A Direct3D 8 program links `libsgfx-d3d8.a` before the Direct3D
libraries:

```sh
cc -Isoftgfx/include game.c softgfx/build/libsgfx-d3d8.a softgfx/build/libsgfx-d3d.a \
  softgfx/build/libsgfx-ddraw.a softgfx/build/libsgfx.a softgl/build/libsoftgl.a -lX11 -lm
```

A Direct3D 9 program links `libsgfx-d3d9.a` before the Direct3D
libraries:

```sh
cc -Isoftgfx/include game.c softgfx/build/libsgfx-d3d9.a softgfx/build/libsgfx-d3d.a \
  softgfx/build/libsgfx-ddraw.a softgfx/build/libsgfx.a softgl/build/libsoftgl.a -lX11 -lm
```

A Direct3D retained mode program links `libsgfx-d3drm.a` before the
Direct3D libraries:

```sh
cc -Isoftgfx/include game.c softgfx/build/libsgfx-d3drm.a softgfx/build/libsgfx-d3d.a \
  softgfx/build/libsgfx-ddraw.a softgfx/build/libsgfx.a softgl/build/libsoftgl.a -lX11 -lm
```

A Glide program links `libsgfx-glide.a`, `libsgfx.a`, the softgl
library and the math library:

```sh
cc -Isoftgfx/include game.c softgfx/build/libsgfx-glide.a softgfx/build/libsgfx.a \
  softgl/build/libsoftgl.a -lX11 -lm
```

A DirectPlay program links `libsgfx-dplay.a` and `libsgfx.a`. On Win32,
it also links `-lwsock32`:

```sh
cc -Isoftgfx/include game.c softgfx/build/libsgfx-dplay.a softgfx/build/libsgfx.a -lX11
```

A DirectPlay Voice program links `libsgfx-dvoice.a`, `libsgfx-dplay.a`,
`libsgfx-dsound.a` and `libsgfx.a`, in this sequence.

A Direct2D program links `libsgfx-d2d.a`, `libsgfx.a` and the math
library. On Win32, it also links `-lgdi32 -luser32`. The same library
has DirectWrite (`dwrite.h`) and WIC (`wincodec.h`). Refer to
[direct2d.md](direct2d.md), [directwrite.md](directwrite.md) and
[wic.md](wic.md):

```sh
cc -Isoftgfx/include app.c softgfx/build/libsgfx-d2d.a softgfx/build/libsgfx.a -lX11 -lm
```

On Win32, a program can also link `libuuid.a`. The libraries of
softgfx define their GUIDs as weak symbols on Win32. When `libuuid.a`
also defines a GUID, the linker uses that definition, and there are no
duplicate symbols. The values are the same.

## The window

On systems other than Windows, there is no `CreateWindow`. Use the
functions of `softgfx.h`. They also operate on Windows and DOS:

```c
HWND hwnd = SgfxCreateWindow("Game", 320, 200);
while (SgfxPumpEvents(hwnd)) {
  if (SgfxReadKey(hwnd) == SGFX_KEY_ESCAPE)
    break;
  /* Draw a frame. */
}
SgfxDestroyWindow(hwnd);
```

- Call `SgfxPumpEvents` one time for each frame. It gives 0 when the
  user closes the window.
- `SgfxReadKey` gives ASCII characters and the `SGFX_KEY_` values of
  the arrow keys.
- On DOS, the window is the full screen. `SgfxCreateWindow` sets the
  video mode that is nearest to the size.

## DirectDraw

Write the program as for DirectX 3 or 5. Give the window of
`SgfxCreateWindow` to `SetCooperativeLevel`. `examples/ddplasma.c` is a
complete example. Refer to [directdraw.md](directdraw.md) for the
differences from Windows.

## WinG

Write the program as for WinG 1.0. Get the DC of the window with
`GetDC(hwnd)`. `examples/wingdemo.c` is a complete example. Refer to
[wing.md](wing.md).

## Portable code

- Use `0`, not `NULL`, for handles (`HWND`, `HANDLE`, `HDC`). On Win16
  without `STRICT`, a handle is an integer.
- On Win16, a surface or a WinG bitmap is at most 64 KiB.
