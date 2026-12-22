# DirectDraw

`libsgfx-ddraw.a` implements DirectDraw of DirectX 3 to 7 (`ddraw.h`).

## Interfaces

| Interface | Status |
| --- | --- |
| `IDirectDraw`, `IDirectDraw2` | Implemented |
| `IDirectDrawSurface`, 2 and 3 | Implemented, but overlays. `GetDC` operates on Win32 only. |
| `IDirectDrawPalette` | Implemented |
| `IDirectDrawClipper` | Implemented. softgfx clips each blit to the surface. |
| `IDirectDraw4`, `IDirectDraw7` | Implemented, but `GetSurfaceFromDC` |
| `IDirectDrawSurface4` and 7 | Implemented, but overlays. `GetDC` operates on Win32 only. |

## Surfaces

- All surfaces are in system memory. A surface is never lost.
- A primary surface with `DDSCAPS_FLIP` and 1 to 3 back buffers makes a
  flip chain. `Flip` exchanges the memory of the surfaces.
- softgfx shows the primary surface after `Unlock`, `Blt`, `BltFast`,
  `Flip` and `SetEntries` of its palette.
- In exclusive mode, the primary surface has the size of the display
  mode. In normal mode, it has the size of the client area of the
  window. Use client coordinates (0, 0 is the top-left of the window).
- The pixel formats are 8 bits with a palette, 16 bits (5-6-5 by
  default), 24 bits and 32 bits.
- `SetSurfaceDesc` (IDirectDrawSurface3) can give a surface the memory
  of the program.
- Each surface has 5 interface pointers: 1 for each version (1, 2, 3,
  4 and 7).
  `QueryInterface` gives the pointer of the version that you ask for.
  `GetAttachedSurface` gives a pointer of the same version as the
  caller. You can give a surface pointer of any version to `Blt`,
  `BltFast` and `Flip`.

## DirectX 6 and 7

- `DirectDrawCreateEx` makes a DirectDraw object and gives its
  `IDirectDraw7` interface. The interface ID must be `IID_IDirectDraw7`.
  `QueryInterface` of any version gives the other versions.
- `IDirectDraw4` and `IDirectDraw7` use `DDSURFACEDESC2` and
  `DDSCAPS2`. `CreateSurface` of these versions gives a surface pointer
  of the same version.
- To make a Z-buffer, set `DDSD_PIXELFORMAT` with `DDPF_ZBUFFER` and
  `dwZBufferBitDepth` (16, 24 or 32). `DDSD_ZBUFFERBITDEPTH` is not in
  `DDSURFACEDESC2`.
- The surface keeps `dwCaps2` of `DDSCAPS2`. `GetCaps` and
  `GetSurfaceDesc` give it back. softgfx does not use it.
- `SetPrivateData`, `GetPrivateData` and `FreePrivateData` keep data
  with a GUID tag. With `DDSPD_IUNKNOWNPOINTER`, the surface keeps a
  reference to the object and releases it when the surface is freed.
  With `DDSPD_VOLATILE`, `GetPrivateData` gives `DDERR_EXPIRED` after a
  change of the surface uniqueness value.
- `GetUniquenessValue` gives a value that changes after a change of the
  pixels. `ChangeUniquenessValue` changes it.
- `SetPriority` and `SetLOD` (version 7) keep their values. softgfx
  does not use them.
- `GetDeviceIdentifier` gives the driver name `softgfx`.
- `TestCooperativeLevel` and `RestoreAllSurfaces` give `DD_OK`.
  `StartModeTest` and `EvaluateMode` give `DDERR_TESTFINISHED`.

## Blits

| Operation | Status |
| --- | --- |
| Copy and stretch (`Blt`, `BltFast`, `BltBatch`) | Implemented |
| Source color key (`DDBLT_KEYSRC`, `DDBLT_KEYSRCOVERRIDE`, `DDBLTFAST_SRCCOLORKEY`) | Implemented |
| Color fill and depth fill | Implemented |
| Mirrors (`DDBLTFX_MIRRORLEFTRIGHT`, `DDBLTFX_MIRRORUPDOWN`, `DDBLTFX_ROTATE180`) | Implemented |
| `BLACKNESS` and `WHITENESS` raster operations | Implemented |
| Destination color key (`DDBLT_KEYDEST`, `DDBLT_KEYDESTOVERRIDE`, `DDBLTFAST_DESTCOLORKEY`) | Implemented |
| Source and destination color keys in one `Blt` | Implemented |
| Blits between different pixel formats | Implemented |
| Alpha, Z and rotation (`DDBLT_ALPHA...`, `DDBLT_ZBUFFER`, `DDBLT_ROTATIONANGLE`) | Not implemented (`DDERR_UNSUPPORTED`). The emulation layer of DirectX also does not do them. |

- A destination color key is a range of destination values. The blit
  writes a pixel only where the destination value is in the range.
- `BltFast` takes the source key or the destination key, not the two.
- A blit between two formats changes each pixel to the destination
  format. An 8-bit source uses its palette. An 8-bit destination gets
  the nearest entry of its palette. When the destination has alpha bits
  and the source has none, the alpha bits are 1. The color keys use the
  values of the format of their surface.
- A blit from a color surface to a Z-buffer gives
  `DDERR_INVALIDPIXELFORMAT`.
- A blit in one surface with a destination key or a change of format
  reads a copy of the source rectangle. Thus the rectangles can overlap.

The time of a blit of 640 x 480 pixels with a change of format is
approximately 2 to 4 ms on a 2020 x86-64 processor (8 to 32 bits,
16 to 32 bits, 32 to 16 bits). A blit to 8 bits can take more time, because
each new color must find its nearest palette entry. A blit in one
format without a destination key is a copy of the memory.

## Surface lists and duplicates

- `EnumSurfaces` with `DDENUMSURFACES_DOESEXIST` gives the surfaces of
  the object: all (`DDENUMSURFACES_ALL`), the surfaces that agree with
  the description (`DDENUMSURFACES_MATCH`), or the surfaces that do not
  agree (`DDENUMSURFACES_NOMATCH`). The description agrees when each
  field that its flags name is equal. Its caps must all be in the caps
  of the surface. Each callback gets a reference to the surface: release
  it.
- `EnumSurfaces` with `DDENUMSURFACES_CANBECREATED` and
  `DDENUMSURFACES_MATCH` makes a surface from the description. When
  softgfx can make it, the callback gets the new surface.
- `DuplicateSurface` makes a surface that uses the memory of the first
  surface. The memory stays until the two are released. A surface of a
  flip chain, a complex surface and a Direct3D texture give
  `DDERR_CANTDUPLICATE`. A later `SetSurfaceDesc` of the first surface
  does not change the duplicate.

## Display modes

`EnumDisplayModes` gives the modes of the back end. On a window system,
a mode is a size of the client area. On DOS, a mode is a VGA or VESA
video mode. On Win16, only 8-bit modes are available, because a surface
is at most 64 KiB.

softgfx has no beam to read. `GetScanLine` and `GetVerticalBlankStatus`
calculate the scan line from the time, as for a display of 60 Hz with a
vertical blank of 1/16 of the frame. In the vertical blank,
`GetScanLine` gives `DDERR_VERTICALBLANKINPROGRESS`.
