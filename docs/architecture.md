# Architecture

softgfx has five layers. Each layer uses only the layers below it.

```
+------------------+  +--------------------+
| Direct3D         |  | Glide              |   libsgfx-d3d.a, libsgfx-glide.a
| src/d3d/         |  | src/glide/         |   (draw with softgl)
+------------------+  +--------------------+  +--------------------+
| DirectDraw       |  | WinG               |   libsgfx-ddraw.a, libsgfx-wing.a
| src/ddraw/       |  | src/wing/          |
+------------------+  +--------------------+
|                    GDI layer (WinG only) |   minigdi.c or wing_gdi.c
+------------------------------------------+
| Core: formats, blits, palettes           |   libsgfx.a
| src/core/                                |
+------------------------------------------+
| Display back end: one for each target    |   libsgfx.a
| src/platform/                            |
+------------------------------------------+
```

## Core

`src/core/blit.c` operates on bitmaps in memory (`sgfx_bits`). A bitmap
has a pointer to its top row, a pitch, a size, a pixel format and an
optional palette. A negative pitch is a bottom-up bitmap. The core has
these functions:

- Fill a rectangle with a pixel value.
- Copy a rectangle. The rectangles can overlap. An optional source
  color key (a range of values) skips pixels.
- Stretch a rectangle by the nearest pixel, with optional mirrors and
  a color key.
- Change pixels to 0x00RRGGBB with a change of size. The back ends use
  this to show a frame.

`src/core/palette.c` makes the halftone palette and the ordered dither.
`src/core/app.c` has the window functions of `softgfx.h`.

The core uses `long` for sizes and offsets, because `int` has 16 bits
on Win16.

## Display back ends

Each back end implements the functions `sgfx_plat_*` of
`src/sgfx_int.h`: make a window, process events, read keys, show a
rectangle of a bitmap, set a display mode and wait for the vertical
blank. Refer to [platforms.md](platforms.md).

## GDI layer

WinG needs device contexts, bitmap handles, palettes and brushes.

- On Windows, `src/wing/wing_gdi.c` uses the real GDI objects. A WinG
  bitmap handle is a real 1 x 1 bitmap, and a table connects it to the
  pixels of softgfx.
- On the other systems, `src/wing/minigdi.c` implements a small subset
  of GDI. `sgfx_win.h` declares it.

## WinG and DirectDraw

`src/wing/wing.c` implements `wing.h` on the GDI layer.
`src/ddraw/` implements `ddraw.h`: the DirectDraw object, surfaces,
palettes and clippers. All surfaces are in system memory. The primary
surface is shown through the display back end after each change.

## Direct3D

`src/d3d/` implements `d3d.h` on DirectDraw and softgl. DirectDraw does
not refer to Direct3D. Direct3D sets `dd_ext` (`src/ddraw/ddraw_int.h`)
when it is linked. Then `QueryInterface` of DirectDraw objects and
surfaces gives the Direct3D interfaces. A surface has a `sync`
function: DirectDraw calls it before it uses the pixels, and the
Direct3D device writes what it drew. Refer to
[direct3d.md](direct3d.md).

## Direct3D 8

`src/d3d/core.c` and `src/d3d/coreres.c` are the core of Direct3D 8
and 9. Their interface is `src/d3d/d3dcore.h`. It includes only
`sgfx_win.h`, because the headers of Direct3D 7 and Direct3D 8 use the
same names for different types. The core keeps a device of Direct3D 7
and draws with it. A core object starts with its vtable, so the
interface pointer of a version is the core object.

`src/d3d/shader.c` changes the shaders of shader model 1 into ARB
programs of softgl, and keeps the GLSL programs. `src/d3d/glsl.c`
changes the shaders of shader models 2 and 3 into GLSL shaders. Refer
to [shaders.md](shaders.md).

`src/d3d8/` gives the interfaces of `d3d8.h` on the core. It keeps the
states that the core does not have: the vertex shader, the streams,
the indices and the shader constants. `tools/gen-d3d8.py` makes
`include/d3d8.h` from the lists of the methods. Refer to
[direct3d8.md](direct3d8.md).

## Direct3D 9

`src/d3d9/` gives the interfaces of `d3d9.h` on the same core. It keeps
the states that the core does not have: the vertex declaration, the
streams with their offsets and frequencies, the indices, the shaders,
the shader constants and the sampler states. Before each draw, it
makes the vertex elements of the core from the declaration and the
streams. A vertex shader reads the elements in the input registers of
its `dcl` instructions. The vertex declarations, the shaders, the
queries and the state blocks are COM objects with two counts: the
references of the program and the bindings of the device.
`tools/gen-d3d9.py` makes `include/d3d9.h`. Refer to
[direct3d9.md](direct3d9.md).

`tools/gen-digenre.py` makes `include/dinputgenre.h`, the genres and
the actions of DirectInput 8 action mapping. Refer to
[directinput.md](directinput.md).

## Direct3D retained mode

`src/d3drm/` implements `d3drm.h` on the public Direct3D interfaces
(`IDirect3D2`, `IDirect3DDevice2` and `IDirect3DViewport3`). It does not
use the internal data of `src/d3d/`.

- `tools/gen-d3drm.py` makes the headers `d3drm.h`, `d3drmobj.h` and
  `d3drmwin.h`, and the files `src/d3drm/thunks.c` and
  `src/d3drm/thunks.h`. `include/d3drmdef.h` is not generated.
- Each object is a structure. Its first field is an `rm_obj`. The other
  interface pointers of the object (for example `IDirect3DRMFrame2`
  and `IDirect3DRMFrame3`) are fields of the structure.
- A thunk in `thunks.c` finds the object of an interface pointer and
  calls an internal function `rm_<kind>_<Method>`. One internal
  function serves all the versions of a method.
- The table `rm_vtbls` gives the kind of object and the offset for
  each vtable. `QueryInterface` uses it.
- `xfile.c` reads DirectX files into a tree of data objects. `xload.c`
  makes mesh builders, frames and animation sets from the tree.
  `xsave.c` writes mesh builders and frames. `deflate.c` decodes and
  encodes the deflate data of the compressed DirectX files.
- `anim.c` implements the animations and the animation sets.
- `clone.c` makes the copies of `Clone`.
- `shadow.c` implements the shadows. `render.c` draws them with a
  projection onto the plane.
- `clip.c` implements the clipped visuals. `render.c` cuts the faces
  with their planes before it draws them.
- `pmesh.c` implements the progressive meshes and calculates their
  edge collapses.
- `ik.c` implements the interpolators: the keys, the key chains and
  `Interpolate`. `tools/gen-d3drm.py` makes the vtables of their
  object interfaces.
- `uvis.c` implements the user visuals. `render.c` calls their
  callbacks.
- `pick.c` sends a ray through the frame tree and makes the picked
  arrays. It cuts the hits with the planes of clipped visuals.
- `render.c` goes through the frame tree. It calculates the lights
  of the vertices in world space and draws `D3DLVERTEX` vertices with
  `DrawIndexedPrimitive`.

Refer to [direct3drm.md](direct3drm.md).

## Glide

`src/glide/` implements `glide.h` and `glideutl.h` on softgl and the
display back end. It does not use DirectDraw. A softgl context draws
into 32-bit color buffers, and `grBufferSwap` shows the front buffer
through the back end. Refer to [glide.md](glide.md).

## Input

`src/core/input.c` is the input core. The back ends send the changes
of the keyboard, the mouse and the joysticks to it, and the input core
sends each change to DirectInput. `src/dinput/` implements `dinput.h`
on the input core. Refer to [directinput.md](directinput.md).

## Sound

`src/dsound/` implements `dsound.h`. It is a software mixer. It writes
the mixed sound to the sound device of the back end
(`src/platform/sound_*.c`, in `libsgfx.a`). Refer to
[directsound.md](directsound.md).

## Network

`src/dplay/` implements `dplay.h` and `dplobby.h`. It does not use the
display. The session layer (`session.c`, `players.c`, `msg.c`) sends
messages through a reliable link layer (`link.c`). The link layer sends
datagrams through a service provider: `sp_udp.c` (sockets),
`ipnet.c` (an IPv4 stack for DOS on the packet driver of `pktdrv.c`) or
`sp_loop.c` (in memory). Refer to [directplay.md](directplay.md).

## 2D drawing

`src/d2d/` implements `d2d1.h`. It does not use softgl. It changes
geometries to lines, and a scan converter (`raster.c`) changes the
lines to the coverage of each pixel. Strokes (`stroke.c`) become
polygons that the scan converter fills. Brushes give the color of each
pixel. The window target and the DC target use GDI on Windows and the
softgfx window and GDI subset on the other systems (`present.c`).
Refer to [direct2d.md](direct2d.md).

The DirectWrite part of `src/d2d/` has a TrueType font engine
(`ttf.c`). The glyphs become paths, and the Direct2D scan converter
fills them. Refer to [directwrite.md](directwrite.md).

`src/wic/` implements a subset of `wincodec.h` in the same library. It
decodes BMP and PNG files (`wicbmp.c`, `wicpng.c` and the zlib decoder
`inflate.c`). Its bitmap sources go into Direct2D through
`CreateBitmapFromWicBitmap`. Refer to [wic.md](wic.md).

`src/core/event.c` implements the event objects of `sgfx_win.h` on the
systems that are not Windows.

## Headers

| Header | Contents |
| --- | --- |
| `include/sgfx_win.h` | The Windows types and the GDI subset for systems other than Windows |
| `include/softgfx.h` | The window and event functions for portable programs |
| `include/wing.h` | WinG 1.0 |
| `include/ddraw.h` | DirectDraw of DirectX 3 to 7 |
| `include/d3d.h`, `include/d3dtypes.h`, `include/d3dcaps.h` | Direct3D immediate mode of DirectX 3 to 7 |
| `include/d3d8.h`, `include/d3d8types.h`, `include/d3d8caps.h` | Direct3D 8 |
| `include/d3d9.h`, `include/d3d9types.h`, `include/d3d9caps.h` | Direct3D 9 and Direct3D 9Ex |
| `include/d3drm.h`, `include/d3drmobj.h`, `include/d3drmdef.h`, `include/d3drmwin.h` | Direct3D retained mode of DirectX 3 to 7 |
| `include/dinput.h` | DirectInput of DirectX 3, 5 and 7 |
| `include/dsound.h` | DirectSound of DirectX 3, 5 and 7 |
| `include/glide.h`, `include/glideutl.h`, `include/3dfx.h`, `include/sst1vid.h`, `include/glidesys.h` | Glide 2.x |
| `include/dplay.h`, `include/dplobby.h` | DirectPlay and the DirectPlay lobby of DirectX 3 to 7 |
| `include/d2d1.h`, `include/d2dbasetypes.h`, `include/dcommon.h`, `include/d2derr.h`, `include/dxgiformat.h`, `include/sgfx_d2d.h` | Direct2D 1.0 and the entry points of softgfx Direct2D |
| `include/dwrite.h` | DirectWrite 1.0 |
| `include/wincodec.h` | The Windows Imaging Component (a subset) |
| `src/sgfx_int.h` | The internal interface of the core and the back ends |
