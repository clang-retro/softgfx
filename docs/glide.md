# Glide

`libsgfx-glide.a` implements the Glide 2.x API (version 2.43). The
headers are `include/glide.h`, `include/glideutl.h`, `include/3dfx.h`,
`include/sst1vid.h` and `include/glidesys.h`. The library draws with
softgl. It does not need a 3D card.

## The device

softgfx has one Glide device. `grSstQueryHardware` gives one Voodoo
Graphics board:

| Value | Setting |
| --- | --- |
| `num_sst` | 1 |
| `type` | `GR_SSTTYPE_VOODOO` |
| `fbRam` | 4 (MiB) |
| `nTexelfx` | 1 (one TMU) |
| `tmuConfig[0].tmuRam` | 4 (MiB) |

`grGlideGetVersion` gives `Glide Version 2.43 (softgfx)`.

On Win32, the Glide functions use `__stdcall`, as in the Glide
libraries of Windows. On the other systems, they use the C calling
convention.

## How to open the screen

1. Call `grGlideInit`.
2. Call `grSstQueryHardware` and `grSstSelect(0)`.
3. Call `grSstWinOpen`. The resolution is one of the
   `GR_RESOLUTION_` values, from 320 x 200 to 1600 x 1200.

`grSstWinOpen` makes a window of the size of the resolution. On DOS it
sets a VESA mode of 16 bits (else 32 bits). On Windows, a program can
give its window in `hWnd`. With 0, softgfx makes a window.

`grBufferSwap` shows the back buffer. It also processes the events of
the window. `grBufferSwap(n)` waits for `n` vertical blanks first.

## How the library draws

The library has two color buffers of 32 bits (front and back) and a
depth buffer. A softgl context draws into the back buffer, or into the
front buffer after `grRenderBuffer(GR_BUFFER_FRONTBUFFER)`.

Each vertex goes to softgl with the position (x, y), the depth and
w = 1 / `oow`. Thus softgl interpolates the texture coordinates with
the correct perspective. The centers of the pixels are at integer
coordinates.

- **Z buffer.** The depth is `ooz` / 65535.
- **W buffer.** The depth is 1 - `oow`. A large `oow` is near.
- `grDepthBiasLevel` adds the bias / 65535 to the depth.
- `grBufferClear` clears the clip window. The color mask and the depth
  mask apply.
- `grCullMode` uses the sign of the area of the triangle on the screen.
  With the y axis down, a clockwise triangle has a positive area.

## Combine units

The color combine unit, the alpha combine unit and the texture combine
unit of TMU0 operate as on the card. softgfx changes them to the
`GL_COMBINE` texture environment of two softgl texture units.

- All the functions, factors, local values and other values are
  available.
- The other value of TMU0 is 0, because there is one TMU. Thus the
  output of the texture combine unit is 0, the texel, or the alpha of
  the texel (and their inverse).
- Each combine function uses one or two stages. With two stages,
  `invert` has no effect.
- `GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA` with a
  factor that is not 0 or 1 gives f x other + (1 - f) x alocal.
- The LOD fraction and the detail factor are 0.
- `grAlphaControlsITRGBLighting` has no effect.

The gu shortcuts `guColorCombineFunction`, `guAlphaSource` and
`guTexCombineFunction` set the combine units.

## Textures

The texture memory of TMU0 is 4 MiB. `grTexMinAddress` gives 0.
`grTexMaxAddress` gives 4 MiB less 8 bytes.

The download functions write the texels to the texture memory. The
levels of a texture are one after the other, from the largest level to
the smallest level. `grTexTextureMemRequired` and
`grTexCalcMemRequired` give the sum of the levels, rounded up to 8
bytes. `evenOdd` selects the levels with an even or an odd
`GrLOD_t` value.

`grTexSource` selects a texture. A cache keeps a softgl texture for
each texture that the program uses (128 textures). The cache converts a
texture again when:

- a download writes to its memory,
- the palette changes (`GR_TEXFMT_P_8` and `GR_TEXFMT_AP_88`),
- the NCC table changes (`GR_TEXFMT_YIQ_422` and
  `GR_TEXFMT_AYIQ_8422`).

All the 13 texture formats are available. `GR_TEXFMT_ALPHA_8` gives
the alpha in the color too. When a texture does not have the levels to
1 x 1, softgfx makes the smaller levels from the smallest level.

| Function | Notes |
| --- | --- |
| `grTexFilterMode` | Point sampled or bilinear |
| `grTexMipMapMode` | `GR_MIPMAP_NEAREST_DITHER` is the same as `GR_MIPMAP_NEAREST`. `lodBlend` gives trilinear filtering. |
| `grTexClampMode` | Wrap or clamp |
| `grTexLodBiasValue` | The LOD bias of softgl |
| `grTexMultibase` | The ranges 256, 128, 64 and 32 to 1 can have different addresses |
| `grTexDetailControl` | No effect |

## Fog

- `GR_FOG_WITH_TABLE` uses the fog table of `grFogTable` with the w of
  each vertex. Between two entries, the value changes linearly.
- `GR_FOG_WITH_ITERATED_ALPHA` uses the alpha of each vertex.
- `GR_FOG_WITH_ITERATED_Z` uses `ooz` / 65535.
- `GR_FOG_ADD2` removes the fog color. `GR_FOG_MULT2` has no effect.

softgfx calculates the fog value at each vertex. softgl interpolates
the value across the triangle.

`guFogTableIndexToW`, `guFogGenerateExp`, `guFogGenerateExp2` and
`guFogGenerateLinear` make fog tables.

## Chroma key

The chroma key operates when the other value of the color combine unit
is the texture. softgfx makes a mask texture with the alpha 0 for the
texels of the key color. Then the alpha test removes these pixels.
When the program also uses the alpha test, the two tests operate
together only for `GR_CMP_GREATER` and `GR_CMP_GEQUAL`.

## The linear frame buffer

`grLfbLock` gives a copy of the buffer with 1024 pixels from one row
to the next (`strideInBytes` is 2048 for 16-bit pixels). A read lock
gives RGB 5:6:5 for a color buffer and 16-bit values for the depth
buffer.

`grLfbUnlock` of a write lock writes each pixel that the program
changed. The other pixels keep their 32-bit colors. These write modes
are available: `565`, `555`, `1555`, `888`, `8888`, `565_DEPTH`,
`555_DEPTH`, `1555_DEPTH` and `ZA16`. The pixel pipeline flag has no
effect: the pixels go directly to the buffer.

`grLfbReadRegion` and `grLfbWriteRegion` copy rectangles.
`GR_LFB_SRC_FMT_RLE16` is not available.

## Other functions

| Function | Notes |
| --- | --- |
| `grGlideGetState`, `grGlideSetState` | Save and restore all the state |
| `grGammaCorrectionValue` | Applies when the front buffer is shown |
| `grSplash` | No effect |
| `grAADraw...` | Draw without antialiasing |
| `grSstPerfStats` | Gives 0 |
| `grTriStats` | The triangles that the program sent and the triangles that were not culled |
| `gu3dfGetInfo`, `gu3dfLoad` | Read 3DF texture files |
| `guTexAllocateMemory` and the other `guTex` functions | The gu texture memory manager (256 textures) |

## Limits

- One TMU. The functions of `GR_TMU1` and `GR_TMU2` have no effect.
- Gouraud colors interpolate with the perspective. On the card, they
  interpolate linearly on the screen.
- The color buffers have 8 bits for each component. `grDitherMode`
  has no effect.
- Win16 has no Glide: the buffers are larger than 64 KiB.

## The example

`examples/grdemo.c` draws a floor with a palette texture and table fog,
a cube with a mipmapped texture in the W buffer, a sprite with a chroma
key, a band with alpha blending, and a bar through the LFB. It writes
`grdemo: lfb ok` when it reads back the bar, and `grdemo: drawn` when
the cube is on the screen. On DOS it uses 320 x 200, on the other
systems 640 x 480. The CI runs it on X11, in DOSBox-X and in Wine
(Win32).
