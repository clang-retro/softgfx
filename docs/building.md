# Building

Run `make` in the top folder. The output goes to `build/` (set `OUT`
for a different folder).

| Output | Contents |
| --- | --- |
| `libsgfx.a` | The core and one display back end. All programs need it. |
| `libsgfx-wing.a` | WinG. Set `WING=0` to not build it. |
| `libsgfx-ddraw.a` | DirectDraw. Set `DDRAW=0` to not build it. |
| `examples/ddplasma`, `examples/wingdemo` | The examples (`make examples`) |

## Variables

| Variable | Meaning |
| --- | --- |
| `BACKEND` | The display back end: `x11`, `carbon`, `gdi`, `dos` or `memory`. The default is `x11`, or `carbon` on a Mac. |
| `CC`, `AR`, `CFLAGS` | The compiler, the archiver and the flags |
| `EXE` | The suffix of programs, such as `.exe` |
| `BACKEND_LIBS` | The libraries of the back end. The default is `-lX11` for `x11` and `-framework Carbon` for `carbon`. |
| `OUT` | The output folder |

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
WING.DLL.

## Win32

```sh
make BACKEND=gdi EXE=.exe AR=llvm-ar BACKEND_LIBS="-lgdi32 -luser32" \
  CC="clang --config=win95.cfg" all examples
```

On Win32 a program can also use the real DirectX of the system.

## Mac OS X 10.3 to 10.7

Use a sysroot of clang-retro/macosx-sdk and the Carbon back end:

```sh
make BACKEND=carbon AR=llvm-ar \
  CC="clang --target=powerpc-apple-macosx10.4 -isysroot sysroots/macosx10.4" all examples
```

To compile only (no link), `tools/macosx-headers.sh` makes a sysroot
with only the headers of a macosx-sdk checkout.
