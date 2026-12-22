# Direct3D 9

`libsgfx-d3d9.a` implements Direct3D 9 and Direct3D 9Ex (`d3d9.h`,
`d3d9types.h` and `d3d9caps.h`). It has the fixed function pipeline,
the vertex declarations, the vertex shaders (`vs_1_1` to `vs_3_0`) and
the pixel shaders (`ps_1_1` to `ps_3_0`). It uses the core of Direct3D 8 and 9 in
`libsgfx-d3d.a` to draw, and the core draws with
[softgl](https://github.com/clang-retro/softgl).

## Interfaces

| Interface | Status |
| --- | --- |
| `IDirect3D9`, `IDirect3D9Ex` | Implemented. One adapter. The HAL, the reference and the null reference devices are the same. |
| `IDirect3DDevice9`, `IDirect3DDevice9Ex` | Implemented, but the patches and `ComposeRects`. Refer to "Limits". |
| `IDirect3DSwapChain9`, `IDirect3DSwapChain9Ex` | Implemented, with one back buffer |
| `IDirect3DTexture9`, `IDirect3DCubeTexture9`, `IDirect3DVolumeTexture9` | Implemented, with `D3DUSAGE_AUTOGENMIPMAP` |
| `IDirect3DVertexBuffer9`, `IDirect3DIndexBuffer9` | Implemented. The data is in system memory. |
| `IDirect3DSurface9`, `IDirect3DVolume9` | Implemented. `GetDC` operates on Win32 only (see "GDI"). |
| `IDirect3DVertexDeclaration9` | Implemented |
| `IDirect3DVertexShader9`, `IDirect3DPixelShader9` | Implemented (shader models 1 to 3) |
| `IDirect3DStateBlock9` | Implemented |
| `IDirect3DQuery9` | Implemented. Refer to "Queries". |

## How to get the interfaces

1. Call `Direct3DCreate9(D3D_SDK_VERSION)`, or
   `Direct3DCreate9Ex(D3D_SDK_VERSION, &d3d)`. The SDK version of
   Direct3D 9.0b (31) is also accepted.
2. Fill `D3DPRESENT_PARAMETERS`. For a window, set `Windowed` to `TRUE`.
   A width and a height of 0 use the client area of the window.
   `D3DFMT_UNKNOWN` uses the format of the display.
3. Call `CreateDevice` (or `CreateDeviceEx`) with
   `D3DCREATE_SOFTWARE_VERTEXPROCESSING`,
   `D3DCREATE_HARDWARE_VERTEXPROCESSING` or
   `D3DCREATE_MIXED_VERTEXPROCESSING`. The three types are the same in
   softgfx.
4. Draw between `BeginScene` and `EndScene`, then call `Present`.

`examples/d3d9cube.c` shows these steps.

## Formats

The formats are the formats of Direct3D 8. Refer to
[direct3d8.md](direct3d8.md). The floating point formats and the
vertex textures are not available: `CheckDeviceFormat` gives
`D3DERR_NOTAVAILABLE` for them.

## sRGB

- `D3DSAMP_SRGBTEXTURE` changes the texels of the texture from sRGB to
  linear values before the filter. `D3DUSAGE_QUERY_SRGBREAD` is
  available for `D3DFMT_A8R8G8B8`, `D3DFMT_X8R8G8B8` and the DXT
  formats.
- `D3DRS_SRGBWRITEENABLE` changes the colors of a draw from linear to
  sRGB values before the blend writes them. `D3DUSAGE_QUERY_SRGBWRITE`
  is available for `D3DFMT_A8R8G8B8` and `D3DFMT_X8R8G8B8`. Clears do
  not change their color.
- softgl does the two changes (`GL_EXT_texture_sRGB` and
  `GL_EXT_framebuffer_sRGB`). A texture that changes between linear
  and sRGB reads is sent to softgl again.

## Vertex declarations

`SetVertexDeclaration` sets the layout of the vertices.
`SetFVF` makes a declaration from an FVF code and sets it.
`GetVertexDeclaration` gives this declaration after `SetFVF`.

The declaration types are `FLOAT1` to `FLOAT4`, `D3DCOLOR`, `UBYTE4`,
`SHORT2`, `SHORT4`, `UBYTE4N`, `SHORT2N`, `SHORT4N`, `USHORT2N`,
`USHORT4N`, `UDEC3`, `DEC3N`, `FLOAT16_2` and `FLOAT16_4`. The method
must be `D3DDECLMETHOD_DEFAULT`.

The fixed function pipeline reads the usages `POSITION`, `POSITIONT`,
`BLENDWEIGHT`, `BLENDINDICES`, `NORMAL`, `PSIZE`, `COLOR` and
`TEXCOORD`. It ignores the other usages.

## Streams and draws

- `SetStreamSource` has an offset in bytes. The vertex 0 of the stream
  starts at this offset.
- The base vertex index is a parameter of `DrawIndexedPrimitive`. It can
  be less than 0.
- `SetStreamSourceFreq` gives instanced draws. Set
  `D3DSTREAMSOURCE_INDEXEDDATA | n` on stream 0 to draw `n` instances.
  Set `D3DSTREAMSOURCE_INSTANCEDATA | d` on a stream with one value for
  each `d` instances. Instanced draws must use indices.

## Shaders

`CreateVertexShader` and `CreatePixelShader` accept the shaders of
shader models 1, 2 and 3: `vs_1_1`, `vs_2_0`, `vs_2_x`, `vs_3_0`,
`ps_1_1` to `ps_1_4`, `ps_2_0`, `ps_2_x` and `ps_3_0`. The `dcl`
instructions of a vertex shader connect the usages of the declaration
to the input registers. Refer to [shaders.md](shaders.md) for the
translation and the limits.

The device keeps 256 float, 16 integer and 16 boolean vertex shader
constants, and 224 float, 16 integer and 16 boolean pixel shader
constants. The shaders of shader model 1 use the first 96 vertex
shader constants and the first 8 pixel shader constants. The shaders
of shader models 2 and 3 use all of them.

The capabilities give `VertexShaderVersion` 3.0 and
`PixelShaderVersion` 3.0, with predication, 32 temporary registers,
the gradient instructions and a flow control depth of 24. Vertex
texture fetch is not available (`VertexTextureFilterCaps` is 0).

## States

- The sampler states (`SetSamplerState`) and the texture stage states
  are separate. The device has 16 samplers, the displacement map
  sampler and 4 vertex texture samplers. The fixed function pipeline
  and shader model 1 use the first 8 samplers. A pixel shader of shader
  model 2 or 3 can read all 16 samplers (see "Shaders").
- `D3DRS_SCISSORTESTENABLE` and `SetScissorRect` cut the draws and the
  clears. `SetRenderTarget` sets the scissor rectangle and the viewport
  to the full target.
- `D3DRS_TWOSIDEDSTENCILMODE` and the `D3DRS_CCW_STENCIL` states give
  a separate stencil test for the counterclockwise triangles.
- `D3DRS_DEPTHBIAS` and `D3DRS_SLOPESCALEDEPTHBIAS` move the depth of
  the triangles.
- `D3DRS_SEPARATEALPHABLENDENABLE` and `D3DRS_BLENDFACTOR` are
  supported.
- `D3DTSS_CONSTANT` and `D3DTA_CONSTANT` give a constant color for each
  texture stage.

## Surfaces

- `StretchRect` copies and scales a part of a surface into an other
  surface, with `D3DTEXF_POINT` or `D3DTEXF_LINEAR`.
- `ColorFill` fills a rectangle of a surface with a color.
- `UpdateSurface` and `UpdateTexture` copy from system memory.
- `GetRenderTargetData` copies a render target into a surface in
  system memory.
- `CreateOffscreenPlainSurface`, `CreateRenderTarget` and
  `CreateDepthStencilSurface` make surfaces.

## Textures with automatic mipmaps

A texture with `D3DUSAGE_AUTOGENMIPMAP` gives one level to the program.
The device makes the other levels from level 0 with
`D3DTEXF_LINEAR` or `D3DTEXF_POINT` (`SetAutoGenFilterType`), after a
change of level 0 or after `GenerateMipSubLevels`. For the DXT formats,
`CheckDeviceFormat` gives `D3DOK_NOAUTOGEN`.

## Queries

| Query type | Result |
| --- | --- |
| `D3DQUERYTYPE_EVENT` | `TRUE` |
| `D3DQUERYTYPE_OCCLUSION` | The number of pixels that passed the depth and stencil tests between `D3DISSUE_BEGIN` and `D3DISSUE_END` |
| `D3DQUERYTYPE_TIMESTAMP` | The time in nanoseconds |
| `D3DQUERYTYPE_TIMESTAMPFREQ` | 1000000000 |
| `D3DQUERYTYPE_TIMESTAMPDISJOINT` | `FALSE` |
| `D3DQUERYTYPE_VCACHE` | The values of a device with no vertex cache |
| `D3DQUERYTYPE_VERTEXSTATS` | 0 for each value |

The other types give `D3DERR_NOTAVAILABLE`. All results are available
at once.

## State blocks

`IDirect3DStateBlock9` keeps the states of Direct3D 8 and the states of
Direct3D 9: the vertex declaration, the FVF code, the stream offsets and
frequencies, the sampler states, the scissor rectangle and the integer
and boolean shader constants. `Capture` gets the current values of the
states in the block. `Apply` sets them.

## References

The device keeps a reference to each resource that the program sets.
A vertex declaration, a shader or a state block that the program
releases is freed when the device does not use it. The device does not
keep a reference to these objects that the program can see. A
resource, a declaration, a shader, a query and a state block keep a
reference to the device.

## Direct3D 9Ex

`IDirect3DDevice9Ex` adds `PresentEx`, `ResetEx`, `CheckDeviceState`,
the GPU thread priority, the maximum frame latency and
`GetDisplayModeEx`. `CreateDeviceEx` needs a display mode for a full
screen device and no display mode for a window. Shared resources
(`pSharedHandle` not `NULL`) give `D3DERR_INVALIDCALL`.

## Multiple render targets

`SetRenderTarget` accepts the render targets 0 to 3
(`NumSimultaneousRTs` is 4).

- A pixel shader writes `oC0` to `oC3` to the render targets 0 to 3.
- Without a pixel shader, or with a shader that writes `oC0` only, the
  render targets 1 to 3 get the color of render target 0.
- Each render target has its own format
  (`D3DPMISCCAPS_MRTINDEPENDENTBITDEPTHS`) and its own blend
  (`D3DPMISCCAPS_MRTPOSTPIXELSHADERBLENDING`).
- `Clear` clears all the render targets.
- A render target after a missing one, or with a size that is not the
  size of render target 0, is not used.
- `D3DRS_COLORWRITEENABLE1` to `3` are kept, but the draw uses the mask
  of render target 0 for all the targets.

softgl draws into a 32-bit buffer for each render target
(`sgl_set_color_buffers`). The device writes the buffers to the
surfaces as for render target 0.

## GDI

`IDirect3DSurface9::GetDC` gives a GDI device context on a copy of the
pixels of a surface of `D3DFMT_R5G6B5`, `D3DFMT_X1R5G5B5`,
`D3DFMT_R8G8B8` or `D3DFMT_X8R8G8B8`. The surface is locked until
`ReleaseDC`, which writes the pixels of the DC back to the surface.
Only Win32 has device contexts for memory: on the other systems and on
Win16, `GetDC` gives `D3DERR_INVALIDCALL`. DirectDraw surfaces use the
same code (`src/core/bitsdc.c`).

## Limits

- `texldd` does not use its gradients. It reads the texture like
  `texld`.
- There is no multisampling.
- `DrawRectPatch`, `DrawTriPatch` and `DeletePatch` give
  `D3DERR_INVALIDCALL`. `ComposeRects` gives `D3DERR_NOTAVAILABLE`.
- The fixed function pipeline draws with 8 texture stages. A pixel
  shader can read at most 8 different samplers.
- The limits of [direct3d8.md](direct3d8.md) for the swap chains, the
  gamma ramp, the cursor and the point sprites also apply.
