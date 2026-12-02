# DirectDraw

`libsgfx-ddraw.a` implements DirectDraw of DirectX 3 to 7 (`ddraw.h`).

## Interfaces

| Interface | Status |
| --- | --- |
| `IDirectDraw`, `IDirectDraw2` | Implemented, but `EnumSurfaces` and `DuplicateSurface` |
| `IDirectDrawSurface`, 2 and 3 | Implemented, but overlays and `GetDC` |
| `IDirectDrawPalette` | Implemented |
| `IDirectDrawClipper` | Implemented. softgfx clips each blit to the surface. |
| `IDirectDraw4`, `IDirectDraw7` | Implemented, but `EnumSurfaces`, `DuplicateSurface` and `GetSurfaceFromDC` |
| `IDirectDrawSurface4` and 7 | Implemented, but overlays and `GetDC` |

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
| Destination color key, alpha, Z, rotation by 90 degrees | Not implemented (`DDERR_UNSUPPORTED`) |
| Blits between different pixel formats | Not implemented (`DDERR_INVALIDPIXELFORMAT`) |

## Display modes

`EnumDisplayModes` gives the modes of the back end. On a window system,
a mode is a size of the client area. On DOS, a mode is a VGA or VESA
video mode. On Win16, only 8-bit modes are available, because a surface
is at most 64 KiB.
