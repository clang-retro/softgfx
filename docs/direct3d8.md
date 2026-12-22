# Direct3D 8

`libsgfx-d3d8.a` implements Direct3D 8 (`d3d8.h`, `d3d8types.h` and
`d3d8caps.h`) with the fixed function pipeline. It uses the device of
Direct3D 7 in `libsgfx-d3d.a` to draw, and the device draws with
[softgl](https://github.com/clang-retro/softgl).

## Interfaces

| Interface | Status |
| --- | --- |
| `IDirect3D8` | Implemented. One adapter. The HAL and the reference devices are the same. |
| `IDirect3DDevice8` | Implemented, but the programmable shaders, the patches and the hardware cursor. Refer to "Limits". |
| `IDirect3DSwapChain8` | Implemented, with one back buffer |
| `IDirect3DTexture8`, `IDirect3DCubeTexture8`, `IDirect3DVolumeTexture8` | Implemented |
| `IDirect3DVertexBuffer8`, `IDirect3DIndexBuffer8` | Implemented. The data is in system memory. |
| `IDirect3DSurface8`, `IDirect3DVolume8` | Implemented |

## How to get the interfaces

1. Call `Direct3DCreate8(D3D_SDK_VERSION)`.
2. Fill `D3DPRESENT_PARAMETERS`. For a window, set `Windowed` to `TRUE`.
   A width and a height of 0 use the client area of the window.
   `D3DFMT_UNKNOWN` uses the format of the display.
3. Call `CreateDevice` with `D3DCREATE_SOFTWARE_VERTEXPROCESSING`,
   `D3DCREATE_HARDWARE_VERTEXPROCESSING` or
   `D3DCREATE_MIXED_VERTEXPROCESSING`. The three types are the same in
   softgfx.
4. Draw between `BeginScene` and `EndScene`, then call `Present`.

`examples/d3d8cube.c` shows these steps.

## Formats

| Use | Formats |
| --- | --- |
| Display | `X8R8G8B8`, `R5G6B5`, `X1R5G5B5` |
| Back buffer and render target | `X8R8G8B8`, `A8R8G8B8`, `R5G6B5`, `X1R5G5B5`, `A1R5G5B5` |
| Textures | The back buffer formats, `R8G8B8`, `A4R4G4B4`, `R3G3B2`, `A8`, `A8R3G3B2`, `X4R4G4B4`, `A2B10G10R10`, `A8B8G8R8`, `X8B8G8R8`, `G16R16`, `A2R10G10B10`, `A8P8`, `P8`, `L8`, `A8L8`, `A4L4`, `L16`, `DXT1` to `DXT5` |
| Cube textures | The texture formats |
| Volume textures | The texture formats, but `DXT1` to `DXT5` |
| Depth and stencil | `D16`, `D16_LOCKABLE`, `D15S1`, `D24S8`, `D24X8`, `D24X4S4`, `D32` |
| Indices | `INDEX16`, `INDEX32` |

The largest 2D texture is 1024 x 1024. The largest cube texture is
256 x 256. The largest volume texture is 64 x 64 x 64.

## Vertex shaders

`SetVertexShader` accepts two types of values:

- An FVF code (`D3DFVF_`). The vertices are in stream 0.
- The handle of a shader from `CreateVertexShader` with a declaration
  and no function. The declaration connects the values of the streams
  to the input registers (`D3DVSDE_`) of the fixed function pipeline.
  `D3DVSD_SKIP` and `D3DVSD_CONST` are supported.

`SetIndices` sets the base vertex index. The indices of
`DrawIndexedPrimitive` count from the base vertex index.

## State blocks

A state block keeps the states of Direct3D 7 (render states, texture
stage states, textures, transforms, the viewport, the material, the
lights and the clip planes). It also keeps the states of Direct3D 8:

| Block type | States of Direct3D 8 |
| --- | --- |
| `D3DSBT_ALL` | The vertex shader, the pixel shader, the streams, the indices and the shader constants |
| `D3DSBT_VERTEXSTATE` | The vertex shader and the vertex shader constants |
| `D3DSBT_PIXELSTATE` | The pixel shader and the pixel shader constants |
| A recorded block | The states that the program set between `BeginStateBlock` and `EndStateBlock` |

While the device records a block, the setters change only the block.

## References

The device keeps a reference to each texture, stream, index buffer,
render target and depth stencil surface that the program sets. A
resource keeps a reference to its device. Before the last `Release` of
the device, set the textures, the streams and the indices to `NULL`, and
delete the state blocks.

The back buffer gives its references to its swap chain. The automatic
depth stencil surface gives its references to the device.

## Limits

- The programmable vertex shaders and the pixel shaders are not
  supported yet. `CreateVertexShader` with a function and
  `CreatePixelShader` give `D3DERR_INVALIDCALL`. The capabilities give
  version 0.
- `DrawRectPatch`, `DrawTriPatch` and `DeletePatch` give
  `D3DERR_INVALIDCALL`.
- There is no multisampling.
- A swap chain has one back buffer. `GetBackBuffer` gives the same
  surface for each index.
- `GetFrontBuffer` copies the last frame that the device drew.
- The device keeps the gamma ramp, but it does not change the colors.
- The cursor methods keep the values. softgfx does not show a cursor.
- The world matrices 1 to 3 are used for vertex blending. The world
  matrices above 3 are ignored.
- The point scale states and the point size of each vertex are ignored.
- `D3DTOP_MULTIPLYADD` is not supported. `D3DTADDRESS_MIRRORONCE` is
  the same as `D3DTADDRESS_MIRROR`.
- The depth and stencil values are in the softgl context. A depth
  stencil surface tells the device to test the depth, but it does not
  keep the values after a change of the render target.
- A change of the texels loads all the levels of the texture into softgl
  again before the next draw.
