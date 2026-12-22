# Scope and plan

This document gives the scope of softgfx and the order of the work.

## Goal

softgfx is a clean-room implementation of graphics, sound, input and network APIs
of old PC games. It operates on many platforms. It uses
[softgl](https://github.com/clang-retro/softgl) for 3D drawing.
softgl stays a separate OpenGL library. softgfx uses it as a dependency.

## Rules

- Write all code and all headers here. Do not copy code from Wine, DXVK
  or vendor SDKs. Use only published API documentation.
- The license is Apache-2.0 WITH LLVM-exception.
- Do not use trademarks in the names of the repository or the libraries.
- Each API is a compile-time option. Each API is a separate static
  library. A program links only the APIs that it uses.

## APIs

| API | Header | Library | Status |
| --- | --- | --- | --- |
| WinG 1.0 | `wing.h` | `libsgfx-wing.a` | Milestone 1 |
| DirectDraw (DirectX 3 to 7) | `ddraw.h` | `libsgfx-ddraw.a` | Milestone 1 |
| Direct3D immediate mode (DirectX 3 to 7) | `d3d.h`, `d3dtypes.h`, `d3dcaps.h` | `libsgfx-d3d.a` | Milestone 2 (done) |
| DirectSound (DirectX 3 to 7) | `dsound.h` | `libsgfx-dsound.a` | Milestone 3 (done) |
| DirectInput (DirectX 3 to 7) | `dinput.h` | `libsgfx-dinput.a` | Milestone 3 (done) |
| DirectPlay (DirectX 3 to 7) | `dplay.h`, `dplobby.h` | `libsgfx-dplay.a` | Milestone 5 (done) |
| DirectPlay 8 and DirectPlay Voice | `dplay8.h`, `dpaddr.h`, `dplobby8.h`, `dvoice.h` | `libsgfx-dplay.a`, `libsgfx-dvoice.a` | Milestone 12 (done) |
| Glide 2.x | `glide.h`, `glideutl.h` | `libsgfx-glide.a` | Milestone 4 (done) |
| Direct3D retained mode (DirectX 3 to 7) | `d3drm.h`, `d3drmobj.h`, `d3drmdef.h`, `d3drmwin.h` | `libsgfx-d3drm.a` | Milestone 6 (part 1 done) |
| Direct2D 1.0 | `d2d1.h` | `libsgfx-d2d.a` | Milestone 7 (parts 1 and 2 done) |
| Direct3D 8 | `d3d8.h`, `d3d8types.h`, `d3d8caps.h` | `libsgfx-d3d8.a` | Milestone 8 (fixed function done) |
| Direct3D 9 | `d3d9.h`, `d3d9types.h`, `d3d9caps.h` | `libsgfx-d3d9.a` | Milestones 10 and 13 (done) |

## Layers

1. **Core** (`libsgfx.a`). Pixel formats, blits, color keys, palettes,
   the halftone palette and the display interface.
2. **Display back ends** (in `libsgfx.a`). Each back end opens a window
   or a video mode and shows a frame. One back end is compiled for each
   target.
3. **WinG** (`libsgfx-wing.a`). The base layer for 2D. It gives DIBs
   that the program writes directly, and blits to the window.
4. **DirectDraw** (`libsgfx-ddraw.a`). Surfaces, flips, blits, palettes
   and clippers. It shows the primary surface through the core display.
5. **Direct3D** (`libsgfx-d3d.a`). It draws into DirectDraw surfaces
   through softgl.

DirectPlay is in softgfx, not in the Win32 SDK. Its service provider
for TCP/IP and UDP uses the sockets of each target (BSD sockets, Winsock,
or a packet driver on DOS). A loopback provider in memory is for the
tests.

## Display back ends

| Target | Back end | Notes |
| --- | --- | --- |
| Linux and other Unix systems | X11 (`XPutImage`) | Milestone 1 |
| Mac OS X 10.0 to 10.7 | Carbon window, QuickDraw `CopyBits` | Milestone 1 |
| Windows 3.0 and 3.1 (Win16) | GDI (`SetDIBitsToDevice`, `StretchDIBits`) | Milestone 1 |
| 32-bit DOS (`i386-pc-msdos`) | VGA mode 13h, VESA linear frame buffer | Milestone 1 |
| Win32 | GDI, or the real DirectX | Later |
| Any | Memory (no window) | For the tests |

## Milestone 1

A DirectDraw sample and a WinG sample operate on Linux, Mac OS X,
Win16 and 32-bit DOS.

- The clean-room headers `wing.h` and `ddraw.h`.
- The core blits for 8, 16 and 32 bits for each pixel.
- WinG: `WinGCreateDC`, `WinGRecommendDIBFormat`, `WinGCreateBitmap`,
  `WinGGetDIBPointer`, the color table functions, the halftone palette
  and brush, `WinGBitBlt` and `WinGStretchBlt`.
- DirectDraw: `DirectDrawCreate`, `IDirectDraw` and `IDirectDraw2`,
  display modes, primary surfaces with back buffers, off-screen
  surfaces, `Lock`, `Blt`, `BltFast`, `Flip`, color keys, palettes and
  clippers.
- Tests that run with the memory back end on the CI.
- Builds for the four targets on the CI. Runs in DOSBox-X and Wine
  where possible.

## Milestone 2

Direct3D immediate mode on softgl: execute buffers (DirectX 3 and 5),
`DrawPrimitive` (DirectX 5 to 7), textures, Z-buffers and the
`IDirect3DDevice7` interface.

Part 1 is done: the DirectX 5 interfaces (`IDirect3D2`,
`IDirect3DDevice2`, `IDirect3DViewport2`, `IDirect3DMaterial2`,
`IDirect3DTexture2` and `IDirect3DLight`), Z-buffers, textures, lights
and fog. Refer to [direct3d.md](direct3d.md).

Part 2 is done: execute buffers and the DirectX 3 interfaces
(`IDirect3D`, `IDirect3DDevice`, `IDirect3DExecuteBuffer`, and the
version 1 viewport, material and texture interfaces).

Part 3: the DirectX 6 and 7 interfaces. Its first step is done:
DirectDraw of DirectX 6 and 7 (`IDirectDraw4`, `IDirectDraw7`,
`IDirectDrawSurface4`, `IDirectDrawSurface7` and `DirectDrawCreateEx`).
Refer to [directdraw.md](directdraw.md). Its second step is done:
Direct3D of DirectX 6 (`IDirect3D3`, `IDirect3DDevice3`,
`IDirect3DViewport3`, `IDirect3DMaterial3`, `IDirect3DVertexBuffer`),
flexible vertices, texture stages and stencil buffers. Its last step
is done: Direct3D of DirectX 7 (`IDirect3D7`, `IDirect3DDevice7`,
`IDirect3DVertexBuffer7`), with the lights of the device, vertex
blending, texture transforms, user clip planes and state blocks.

Milestone 2 is done.

## Milestone 3

- DirectSound: a software mixer. Back ends: OSS and ALSA on Linux,
  Sound Manager on Mac OS X, Sound Blaster on DOS.
- DirectInput: keyboard, mouse and joystick. On DOS: the keyboard
  interrupt, the INT 33h mouse driver and the game port.

Part 1 is done: DirectInput of DirectX 3, 5 and 7 (`IDirectInput`,
`IDirectInput2`, `IDirectInput7` and the three device interfaces), the
input core, and the input of each back end. Refer to
[directinput.md](directinput.md).

Part 2 is done: DirectSound of DirectX 3, 5 and 7 (`IDirectSound`,
`IDirectSoundBuffer`, the 3D listener and 3D buffers, and
`IDirectSoundNotify`), the software mixer, and the sound device of
each back end. Refer to [directsound.md](directsound.md).

Milestone 3 is done.

## Milestone 4

Glide 2.x on softgl. softgl already has a Glide back end that calls
Glide. This library is the opposite: it gives the Glide API and draws
with softgl.

Milestone 4 is done: the gr functions and the gu functions of Glide
2.43, one Voodoo Graphics board with one TMU, the combine units, the
texture memory with all the texture formats, fog tables, the chroma
key and the linear frame buffer. Refer to [glide.md](glide.md).

## Milestone 5

DirectPlay of DirectX 3 to 7 and the DirectPlay lobby.

Milestone 5 is done. Part 1: `IDirectPlay2`, `IDirectPlay3` and `IDirectPlay4` (A
and Unicode), the lobby interfaces with the DirectPlay addresses, a
session protocol with the host as the name server, a reliable link
layer, the TCP/IP provider on BSD sockets and Winsock (Linux, Mac OS X,
Win32, Windows 3.x), and the loopback provider. Refer to
[directplay.md](directplay.md).

Part 2: the TCP/IP provider for DOS (a small IPv4 and UDP stack with
ARP and DHCP on a packet driver).

## Milestone 6

Direct3D retained mode of DirectX 3 to 7. The library draws through the
Direct3D immediate mode of milestone 2. Thus it operates on the same
systems as Direct3D (32-bit systems only).

Part 1: `IDirect3DRM`, `IDirect3DRM2` and `IDirect3DRM3`, frames (the
scene tree), meshes, mesh builders, faces, lights, materials, textures,
devices, viewports and the arrays. Devices from a DirectDraw surface,
from a clipper and from Direct3D. Rendering with flat and Gouraud
shading, the RGB color model, wireframe and point fill modes, textures
with wraps, and fog. An example and screenshots in the CI.

Part 1 is done. Refer to [direct3drm.md](direct3drm.md).

Part 2: DirectX files (`.x`, the text format and the binary format)
for the `Load` methods, animations and animation sets, interpolators,
picking, shadows, user visuals, decals and progressive meshes.

The first steps of part 2 are done: DirectX files in the text format,
the binary format and the compressed formats, for the `Load` and `Save`
methods, animations and animation sets, interpolators, picking, `Clone`,
user visuals, shadows, clipped visuals and progressive meshes.

## Milestone 7

Direct2D 1.0 in software, for Windows XP, for Wine without a GPU, for
DOS and for the Unix systems. On Windows, the targets use GDI. The
programs of other projects (for example the MFC of clang-retro) can use
softgfx when `d2d1.dll` is not available.

Part 1: the factory, the render targets (window, DC, bitmap, WIC
bitmap, memory and GDI interop), an anti-aliased scan converter,
strokes and dashes, all the geometries and their operations, the
brushes, bitmaps, layers, clips, meshes and state blocks. An example
and screenshots in the CI.

Part 1 is done. Refer to [direct2d.md](direct2d.md).

Part 2: DirectWrite (`dwrite.h`) with a TrueType font engine, and the
text functions of the render targets.

Part 2 is done. Refer to [directwrite.md](directwrite.md).

Part 3: a WIC decoder for BMP and PNG files, for Windows XP before
service pack 3 and for the other systems.

Part 3 is done. Refer to [wic.md](wic.md).

## Milestone 8

Direct3D 8 with the fixed function pipeline. A core layer in
`libsgfx-d3d.a` (`src/d3d/d3dcore.h`) keeps the parts that Direct3D 8
and 9 share: the device, the swap chains, the resources, the formats,
the states and the draws. It uses the device of Direct3D 7 to draw.
`libsgfx-d3d8.a` gives the COM interfaces of Direct3D 8 on the core.

The fixed function pipeline is done. Refer to
[direct3d8.md](direct3d8.md).

## Milestone 9

The vertex shaders (`vs_1_1`) and the pixel shaders (`ps_1_1` to
`ps_1_4`) of Direct3D 8, with the programs of softgl.

Milestone 9 is done. Refer to [shaders.md](shaders.md).

## Milestone 10

Direct3D 9 and Direct3D 9Ex (`d3d9.h`) on the core layer.

Part 1: the interfaces, vertex declarations, instancing, queries,
`StretchRect`, `ColorFill`, the sampler states, the scissor test, the
two-sided stencil, the depth bias, automatic mipmaps and shader model 1.

Part 1 is done. Refer to [direct3d9.md](direct3d9.md).

Part 2: shader model 2 (`vs_2_0` and `ps_2_0`). The ARB programs of
softgl have no flow control, so shader model 2 uses the GLSL of
milestone 13.

Part 2 is done. Refer to [shaders.md](shaders.md).

## Milestone 11

DirectInput 8 and DirectSound 8.

Part 1: `IDirectInput8`, `IDirectInputDevice8` and action mapping;
`IDirectSound8` and `IDirectSoundBuffer8`. Part 1 is done. Refer to
[directinput.md](directinput.md) and [directsound.md](directsound.md).

Part 2: the effects of DirectSound 8 (`SetFX`). Part 2 is done.

## Milestone 12

DirectPlay 8.

Part 1: `dplay8.h`, `dpaddr.h`, `IDirectPlay8Address` and
`IDirectPlay8AddressIP`. Part 1 is done.

Part 2: `IDirectPlay8Peer`, `IDirectPlay8Client`, `IDirectPlay8Server`
and `IDirectPlay8ThreadPool` on the DirectPlay 4 engine. Part 2 is done.
Refer to [directplay8.md](directplay8.md).

Part 3: the lobby of DirectPlay 8 (`dplobby8.h`), in one process.
Part 3 is done.

Part 4: DirectPlay Voice (`dvoice.h`). Part 4 is done. The first step
is DirectSoundCapture, which records the voice. Refer to
[directsound.md](directsound.md#capture). The second step is the voice
client, the voice server and the codecs. Refer to
[directplayvoice.md](directplayvoice.md).

These items stay open: host migration and the IPX, modem and serial
providers.

## Milestone 13

Shader models 2 and 3 of Direct3D 9 with the GLSL of softgl.

Milestone 13 is done. Refer to [shaders.md](shaders.md). These items
stay open: vertex texture fetch, the gradients of `texldd` and
`ComposeRects`. The samplers 8 to 15, the multiple render targets and
`GetDC` (Win32) are done.

## Milestone 14

DirectMusic.

Part 1: the core layer (`dmusicc.h`): `IDirectMusic8`, the software
synthesizer port, the buffers, the clocks, the DLS downloads and the
built-in General MIDI instruments. Part 1 is done. Refer to
[directmusic.md](directmusic.md).

Part 2: the DLS collections (`IDirectMusicCollection`) and
`DownloadInstrument`. Part 2 is done.

Part 3: the performance layer (`dmusici.h`): the loader, the
performance and MIDI segments. Part 3 is done. The tracks, styles,
bands and DirectMusic Producer files are not in milestone 14.

## Limits of milestone 1

- Win16 has no huge model. A surface or a DIB is at most 64 KiB in
  Win16 programs. A 320 x 200 surface with 8 bits for each pixel fits.
- The Mac OS X build is compiled on the CI. It is not linked or run
  there yet.
