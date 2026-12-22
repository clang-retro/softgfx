# Building

Run `make` in the top folder. The output goes to `build/` (set `OUT`
for a different folder).

| Output | Contents |
| --- | --- |
| `libsgfx.a` | The core and one display back end. All programs need it. |
| `libsgfx-wing.a` | WinG. Set `WING=0` to not build it. |
| `libsgfx-ddraw.a` | DirectDraw. Set `DDRAW=0` to not build it. |
| `libsgfx-dinput.a` | DirectInput. Set `DINPUT=0` to not build it. |
| `libsgfx-dsound.a` | DirectSound. Set `DSOUND=0` to not build it. |
| `libsgfx-d3d.a` | Direct3D. It is built when softgl is found. Set `D3D=0` to not build it. |
| `libsgfx-d3drm.a` | Direct3D retained mode. It is built when Direct3D is built. |
| `libsgfx-glide.a` | Glide 2.x. It is built when Direct3D is built. Set `GLIDE=0` to not build it. |
| `libsgfx-dplay.a` | DirectPlay. Set `DPLAY=0` to not build it. |
| `libsgfx-dvoice.a` | DirectPlay Voice. It is built when `DPLAY=1` and `DSOUND=1`. |
| `libsgfx-d2d.a` | Direct2D. Set `D2D=0` to not build it. Win16 has no Direct2D: set `D2D=0`. |
| `examples/ddplasma`, `examples/wingdemo`, `examples/d3dcube`, `examples/d3dexec`, `examples/d3dstage`, `examples/d3dtnl`, `examples/rmscene`, `examples/diinput`, `examples/dsplay`, `examples/grdemo`, `examples/dpchat`, `examples/d2ddemo` | The examples (`make examples`) |

## Variables

| Variable | Meaning |
| --- | --- |
| `BACKEND` | The display back end: `x11`, `carbon`, `gdi`, `dos` or `memory`. The default is `x11`, or `carbon` on a Mac. |
| `CC`, `AR`, `CFLAGS` | The compiler, the archiver and the flags |
| `EXE` | The suffix of programs, such as `.exe` |
| `BACKEND_LIBS` | The libraries of the back end. The default is `-lX11` for `x11` and `-framework Carbon` for `carbon`. |
| `OUT` | The output folder |
| `SOFTGL` | The softgl source folder. The default is `../softgl`. |
| `SOFTGL_LIB` | The softgl library for the target. The default is `$(SOFTGL)/build/libsoftgl.a`. |
| `D3D_LIBS` | The system libraries of Direct3D and Glide programs. The default is `-lm`. |
| `DPLAY_LIBS` | The system libraries of DirectPlay programs. Set `-lwsock32` for Win32. |
| `D2D_LIBS` | The system libraries of Direct2D programs. The default is `-lm`. Set `-lgdi32 -luser32` for Win32. |

## softgl

Direct3D and Glide need [softgl](https://github.com/clang-retro/softgl). Build
softgl first, with the same compiler, for each target. For example, for
32-bit DOS:

```sh
git clone https://github.com/clang-retro/softgl ../softgl
make -C ../softgl NURBS=0 OUT=build-dos32 AR=llvm-ar CC="clang --config=dos32.cfg" \
  build-dos32/libsoftgl.a
make BACKEND=dos EXE=.exe AR=llvm-ar CC="clang --config=dos32.cfg" \
  SOFTGL_LIB=../softgl/build-dos32/libsoftgl.a all examples
```

`NURBS=0` builds softgl without C++. Direct3D and Glide do not need it.

## Linux and other Unix systems

Install the X11 headers (`libx11-dev` on Debian and Ubuntu). Then:

```sh
make all examples
```

## 32-bit DOS

Use the `i386-pc-msdos` target of clang-retro:

```sh
make BACKEND=dos EXE=.exe AR=llvm-ar CC="clang --config=dos32.cfg" all examples
```

## Windows 3.x (Win16)

Use the large model. Windows 3.x has no huge model, thus the library
needs far data pointers:

```sh
make BACKEND=gdi EXE=.exe AR=llvm-ar CC="clang --config=win16.cfg -mcmodel=large" all examples
```

Build the program with `-mcmodel=large` too. The program does not need
WING.DLL. Set `D3D=0`: Direct3D, Direct3D retained mode and Glide are
not available for Windows 3.x.

## Win32

```sh
make BACKEND=gdi EXE=.exe AR=llvm-ar BACKEND_LIBS="-lgdi32 -luser32 -lwinmm" \
  DPLAY_LIBS=-lwsock32 CC="clang --config=win95.cfg" all examples
```

DirectInput reads the joysticks and DirectSound plays the sound through
`winmm.dll`: link `-lwinmm`.

On Win32 a program can also use the real DirectX of the system.

## Mac OS X 10.3 to 10.7

Use a sysroot of clang-retro/macosx-sdk and the Carbon back end:

```sh
make BACKEND=carbon AR=llvm-ar \
  CC="clang --target=powerpc-apple-macosx10.4 -isysroot sysroots/macosx10.4" all examples
```

To compile only (no link), `tools/macosx-headers.sh` makes a sysroot
with only the headers of a macosx-sdk checkout.
