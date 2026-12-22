# Direct3D

`libsgfx-d3d.a` implements Direct3D immediate mode of DirectX 3, 5, 6 and 7
(`d3d.h`, `d3dtypes.h` and `d3dcaps.h`). It draws with
[softgl](https://github.com/clang-retro/softgl).

## Interfaces

| Interface | Status |
| --- | --- |
| `IDirect3D2` | Implemented |
| `IDirect3DDevice2` | Implemented, but the stipple and the line pattern |
| `IDirect3DViewport2` | Implemented, but `LightElements` and the background depth surface |
| `IDirect3DMaterial2` | Implemented |
| `IDirect3DTexture2` | Implemented, but mipmaps |
| `IDirect3DLight` | Implemented |
| `IDirect3D` (DirectX 3) | Implemented |
| `IDirect3DDevice` (DirectX 3) | Implemented, but `Pick` |
| `IDirect3DExecuteBuffer` | Implemented, but `Validate` |
| `IDirect3DViewport`, `IDirect3DMaterial`, `IDirect3DTexture` (DirectX 3) | Implemented, as the DirectX 5 interfaces |
| `IDirect3D3` (DirectX 6) | Implemented. `EnumZBufferFormats` gives 16, 32 and 24 bits with 8 stencil bits. |
| `IDirect3DDevice3` (DirectX 6) | Implemented, with 8 texture stages |
| `IDirect3DViewport3`, `IDirect3DMaterial3` (DirectX 6) | Implemented. `SetBackgroundDepth2` gives `DDERR_UNSUPPORTED`. |
| `IDirect3DVertexBuffer` (DirectX 6) | Implemented. The vertices are in system memory. |
| `IDirect3D7` (DirectX 7) | Implemented |
| `IDirect3DDevice7` (DirectX 7) | Implemented, with 8 texture stages and 6 user clip planes |
| `IDirect3DVertexBuffer7` (DirectX 7) | Implemented |

## How to get the interfaces

1. Make a DirectDraw object with `DirectDrawCreate`.
2. Call `QueryInterface` of `IDirectDraw` with `IID_IDirect3D2`.
3. Make a render target: a surface with 16, 24 or 32 bits for each
   pixel. Usually it is the back buffer of the primary surface.
4. To use a Z-buffer, make a surface with `DDSCAPS_ZBUFFER` and the
   size of the render target. Attach it to the render target with
   `AddAttachedSurface`. Do this before `CreateDevice`.
5. Call `CreateDevice` with `IID_IDirect3DHALDevice` or
   `IID_IDirect3DRGBDevice`. The two devices are the same in softgfx.
6. Make a viewport, add it to the device and make it the current
   viewport.
7. For a texture, make a surface with `DDSCAPS_TEXTURE`. Call
   `QueryInterface` of the surface with `IID_IDirect3DTexture2`.

DirectX 6 programs use the same steps with these changes:

1. Call `QueryInterface` of `IDirectDraw4` with `IID_IDirect3D3`.
2. To find the pixel format of a Z-buffer, call `EnumZBufferFormats`.
   Make the Z-buffer with `DDSD_PIXELFORMAT` and that format.
3. Call `CreateDevice` with the `IDirectDrawSurface4` of the render
   target. `IID_IDirect3DRefDevice` and `IID_IDirect3DNullDevice` are
   also the same device.
4. For a texture, call `QueryInterface` of the surface with
   `IID_IDirect3DTexture2`, and give it to `SetTexture`.

DirectX 7 programs use these steps:

1. Call `DirectDrawCreateEx` with `IID_IDirectDraw7`, or call
   `QueryInterface` of `IDirectDraw` with `IID_IDirectDraw7`.
2. Call `QueryInterface` of `IDirectDraw7` with `IID_IDirect3D7`.
3. Make the Z-buffer as for DirectX 6, and attach it to the render
   target.
4. Call `CreateDevice` with the `IDirectDrawSurface7` of the render
   target. `IID_IDirect3DTnLHalDevice` is also the same device.
5. A texture is an `IDirectDrawSurface7`. Give it to `SetTexture`.

DirectX 3 programs get the interfaces in a different way:

1. Call `QueryInterface` of `IDirectDraw` with `IID_IDirect3D`.
2. Call `QueryInterface` of the render target with the GUID of the
   device (`IID_IDirect3DHALDevice` or `IID_IDirect3DRGBDevice`). The
   result is an `IDirect3DDevice`.
3. For a texture, call `QueryInterface` of the surface with
   `IID_IDirect3DTexture`.

Each object has the two interfaces. For example, `QueryInterface` of
an `IDirect3DDevice2` with `IID_IDirect3DDevice` gives the
`IDirect3DDevice` of the same device. A handle (material, texture or
matrix) is the same for the two interfaces.

## Linking

Link these libraries in this order:

```sh
cc prog.c -Isoftgfx/include \
  libsgfx-d3d.a libsgfx-ddraw.a libsgfx.a softgl/build/libsoftgl.a -lm
```

`d3d.h` makes a reference to `sgfx_d3d_linked`. Thus the linker always
adds the Direct3D library, and its constructor connects Direct3D to
DirectDraw before `main` starts. The compiler must be GCC or Clang.

## How a device draws

- Each device has a softgl context. All the contexts share the
  textures of one root context.
- The context draws to a shadow buffer with 32 bits for each pixel.
  The device reads the render target into the shadow buffer when the
  pixels of the render target change. Examples are `Lock`, `Blt` and
  `Flip`.
- The device writes the shadow buffer to the render target at
  `EndScene`. DirectDraw also tells the device to write the shadow
  buffer before `Lock`, `Blt`, `BltFast` and `Flip` of the render
  target.
- Each Z-buffer keeps its depth and stencil values in memory that
  softgl draws into, so the values stay when the render target
  changes. The pixels of a lock of the Z-buffer surface are not these
  values. Do not lock the Z-buffer surface to read or write depth
  values.
- Direct3D is not available for Windows 3.x. Its programs have no
  32-bit pixels.

## DirectX 6

### Flexible vertices

`DrawPrimitive`, `DrawIndexedPrimitive`, `Begin` and the vertex
buffers of `IDirect3DDevice3` use a flexible vertex format (FVF).

- Position: `D3DFVF_XYZ`, `D3DFVF_XYZRHW` (screen coordinates) or
  `D3DFVF_XYZB1` to `D3DFVF_XYZB5`. softgfx does not use the blend
  weights.
- `D3DFVF_NORMAL`: the vertex is lit when a material is set and the
  `D3DDP_DONOTLIGHT` flag is not set.
- `D3DFVF_DIFFUSE`, `D3DFVF_SPECULAR`: a vertex without a diffuse color
  is white. When a lit vertex has a diffuse color and the light state
  `D3DLIGHTSTATE_COLORVERTEX` is TRUE, the diffuse color replaces the
  diffuse color of the material.
- `D3DFVF_TEX0` to `D3DFVF_TEX8`: the texture coordinate sets.
  `D3DFVF_TEXCOORDSIZEn` gives 1 to 4 values for each set.
- `DrawPrimitiveStrided` and `DrawIndexedPrimitiveStrided` take a
  pointer and a stride for each component (`D3DDP_PTRSTRIDE`).

### Texture stages

- `SetTexture` and `SetTextureStageState` set 8 stages. softgfx draws
  all 8 stages in one pass (softgl has 8 texture units).
- The operations are all the `D3DTOP_` operations, but the bump
  operations. `ValidateDevice` gives an error for a bump operation and
  for the argument `D3DTA_SPECULAR`.
- The arguments are `D3DTA_DIFFUSE`, `D3DTA_CURRENT`, `D3DTA_TEXTURE`
  and `D3DTA_TFACTOR`, with `D3DTA_COMPLEMENT` and
  `D3DTA_ALPHAREPLICATE`.
- `D3DTSS_TEXCOORDINDEX`, `D3DTSS_ADDRESS`, `D3DTSS_ADDRESSU`,
  `D3DTSS_ADDRESSV`, `D3DTSS_BORDERCOLOR`, `D3DTSS_MAGFILTER` and
  `D3DTSS_MINFILTER` are used. The other stage states are kept.
- Before the first call of `SetTexture` or `SetTextureStageState`, the
  device uses `TEXTUREHANDLE` and `TEXTUREMAPBLEND`. After it, these
  render states change stage 0. A device of `IDirect3D3` always uses
  the stages.

### Vertex buffers

- `CreateVertexBuffer` of `IDirect3D3` makes a buffer of at most
  1048576 vertices.
- `Lock` gives the address of the vertices. The address does not
  change. After `Optimize`, `Lock` gives
  `D3DERR_VERTEXBUFFEROPTIMIZED`.
- `ProcessVertices` transforms and lights the vertices on the CPU into
  a buffer with `D3DFVF_XYZRHW`. It uses the current viewport of the
  device. With `D3DVOP_CLIP`, it changes the clip status.

### Other DirectX 6 functions

- `Clear2` of `IDirect3DViewport3` clears the color, the depth and the
  stencil values.
- `ComputeSphereVisibility` gives `D3DCLIP_` flags for each sphere.
- `GetRenderTarget` gives the `IDirectDrawSurface4` of the render
  target.

## DirectX 7

A device of `IDirect3D7` has no viewport, light or material objects.
The device keeps them.

### Viewport

- The default viewport is the full render target, with z 0 to 1.
- `SetViewport` gives `DDERR_INVALIDPARAMS` when the viewport is not
  in the render target.
- `SetRenderTarget` sets the viewport to the full new render target.
- `Clear` with no rectangles clears the full viewport.

### Lights and the material

- `SetLight` sets a light. The index of a light is less than 4096.
  The types are point, spot and directional.
- `LightEnable` turns a light on or off. For an index without a
  light, it makes a white directional light that points along +z.
- The device uses the first 8 lights that are on, in the order of
  their indices.
- The ambient color of a light adds to the ambient light.
- softgl does not use the range of a light. `ProcessVertices` uses
  it.
- `D3DRENDERSTATE_LIGHTING` turns the lights on. A vertex without a
  normal gets the ambient and the emissive color only.
- With `D3DRENDERSTATE_COLORVERTEX`, the diffuse color of the vertex
  replaces the material color of each material source state that is
  `D3DMCS_COLOR1`. `SPECULARMATERIALSOURCE` is not used.
- `D3DRENDERSTATE_FOGVERTEXMODE` gives the vertex fog. It uses
  `FOGSTART`, `FOGEND` and `FOGDENSITY`.

### Vertex blending

- Set `D3DRENDERSTATE_VERTEXBLEND` to 1, 2 or 3 weights. Use the
  position formats `D3DFVF_XYZB1` to `D3DFVF_XYZB5`.
- softgfx blends the positions and the normals on the CPU with
  `WORLD`, `WORLD1`, `WORLD2` and `WORLD3`. The weight of the last
  matrix is 1 minus the sum of the other weights.

### Texture coordinates

- `D3DTSS_TEXCOORDINDEX` can have `D3DTSS_TCI_CAMERASPACENORMAL`,
  `D3DTSS_TCI_CAMERASPACEPOSITION` or
  `D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR`. softgl makes these
  coordinates.
- `D3DTSS_TEXTURETRANSFORMFLAGS` and the transforms
  `D3DTRANSFORMSTATE_TEXTURE0` to `TEXTURE7` change the coordinates.
  For 2D coordinates, the third row of the matrix moves the
  coordinates, as in Direct3D. `D3DTTFF_PROJECTED` is supported.
- The texture transforms are not used for screen vertices
  (`D3DFVF_XYZRHW`).
- A DirectX 6 device also uses these stage states.

### User clip planes

- `SetClipPlane` sets 6 planes in world space. A point is in when
  a x + b y + c z + d >= 0.
- `D3DRENDERSTATE_CLIPPLANEENABLE` turns the planes on. softgl clips
  the primitives.
- The planes are not used for screen vertices.

### State blocks

- Between `BeginStateBlock` and `EndStateBlock`, the `Set` methods
  record the states in the block. They do not change the device.
- `CreateStateBlock` records the states of a type
  (`D3DSBT_ALL`, `D3DSBT_PIXELSTATE` or `D3DSBT_VERTEXSTATE`) with
  their values now.
- `ApplyStateBlock` sets the states of a block. `CaptureStateBlock`
  copies the values of the device into a block.
- A block keeps render states, texture stage states, textures,
  transforms, the viewport, the material, lights and clip planes.
- `D3DSBT_VERTEXSTATE` keeps the lights that exist when the block is
  made.

### Other DirectX 7 functions

- `Load` copies a rectangle of a texture with `Blt`.
- `PreLoad` and `EvictManagedTextures` do nothing.
- `GetInfo` gives `S_FALSE`.
- `IDirect3DVertexBuffer7` has `ProcessVerticesStrided`.
  `DrawIndexedPrimitiveVB` uses the start vertex as index 0.

## Vertices and transforms

| Vertex type | How softgfx uses it |
| --- | --- |
| `D3DVT_VERTEX` | Transformed by world, view and projection. Lit when the light state `D3DLIGHTSTATE_MATERIAL` has a material. |
| `D3DVT_LVERTEX` | Transformed. Not lit: the color and the specular color of the vertex are used. |
| `D3DVT_TLVERTEX` | Screen coordinates. `rhw` gives perspective correction. The center of the top-left pixel is (0, 0). |

- The clip volume of the projection is 0 to w for z.
- `SetViewport2` gives the clip rectangle (`dvClipX`, `dvClipY`,
  `dvClipWidth` and `dvClipHeight`). softgfx maps it to the full
  viewport.
- `SetViewport` (`D3DVIEWPORT`) uses `dvMaxX` and `dvMaxY`. The clip
  rectangle is `-dvMaxX` to `dvMaxX` and `-dvMaxY` to `dvMaxY`.
  softgfx does not use `dvScaleX` and `dvScaleY`.
- `TransformVertices` uses the matrices of the device. It does not
  write `lpHOut`.

## Execute buffers

An execute buffer holds vertices and instructions. Do these steps:

1. Call `CreateExecuteBuffer` of `IDirect3DDevice`. Set
   `D3DDEB_BUFSIZE` and `dwBufferSize` (16 MB maximum).
2. Call `Lock`. Write the vertices and the instructions to `lpData`.
   Call `Unlock`.
3. Call `SetExecuteData`. Give the vertex offset, the vertex count, the
   instruction offset and the instruction length. Each vertex is 32
   bytes.
4. Call `Execute` between `BeginScene` and `EndScene`. Give a viewport
   of the device.

`Execute` uses the given viewport and its lights. After `Execute`, the
current viewport of the device does not change.

| Instruction | How softgfx runs it |
| --- | --- |
| `D3DOP_PROCESSVERTICES` | Transforms the vertices on the CPU. Writes screen vertices (`D3DTLVERTEX`) to the vertex array of the device, from `wDest`. `TRANSFORMLIGHT` reads `D3DVERTEX` and lights it. `TRANSFORM` reads `D3DLVERTEX`. `COPY` reads `D3DTLVERTEX`. |
| `D3DOP_TRIANGLE`, `D3DOP_LINE`, `D3DOP_POINT` | Draws the screen vertices of the vertex array. The edge flags of the triangles are not used. |
| `D3DOP_SPAN` | Draws each span as a row of points |
| `D3DOP_MATRIXLOAD`, `D3DOP_MATRIXMULTIPLY` | Changes a matrix of `CreateMatrix`. `MATRIXMULTIPLY` sets the destination to source 1 x source 2. |
| `D3DOP_STATETRANSFORM` | Sets the world, view or projection matrix to a matrix handle. A later change of that matrix also changes the transform. |
| `D3DOP_STATELIGHT`, `D3DOP_STATERENDER` | Sets a light state or a render state |
| `D3DOP_TEXTURELOAD` | Copies the source texture to the destination texture |
| `D3DOP_SETSTATUS` | Sets the status and the extents |
| `D3DOP_BRANCHFORWARD` | Compares the status with `dwMask` and `dwValue`. When the branch is taken, the next instruction is at `dwOffset` bytes from the start of the branch instruction. An offset of 0 stops the buffer. |
| `D3DOP_EXIT` | Stops the buffer |

- An unknown instruction, or a vertex index out of range, stops the
  buffer. `Execute` then gives `D3DERR_EXECUTE_FAILED`.
- `D3DOP_PROCESSVERTICES` sets the clip flags of the status
  (`D3DSTATUS_CLIPUNIONALL` and `D3DSTATUS_CLIPINTERSECTIONALL`). With
  `D3DPROCESSVERTICES_UPDATEEXTENTS`, it also adds the vertices to the
  extents. `GetExecuteData` gives the status.
- With lighting, the vertex fog of the light states (`FOGMODE`,
  `FOGSTART`, `FOGEND`, `FOGDENSITY`) goes into the alpha of the
  specular color.
- softgl clips the triangles. The `D3DEXECUTE_CLIPPED` and
  `D3DEXECUTE_UNCLIPPED` flags have no effect.
- `Validate` gives `DDERR_UNSUPPORTED`. `Optimize` does nothing.
- `Pick` does nothing, and `GetPickRecords` gives no records.

## Lights and materials

- A viewport uses its first 8 active lights.
- The light types are point, spot, directional and parallel point.
  softgfx uses a parallel point light as a point light.
- When the 3 attenuation values are 0, softgfx uses 1 for the constant
  attenuation.
- The spot light uses `dvPhi` for its cone. softgfx does not use
  `dvTheta`.
- `D3DLIGHTSTATE_AMBIENT` gives the ambient light.

## Render states

| Render state | Status |
| --- | --- |
| `ZENABLE`, `ZWRITEENABLE`, `ZFUNC` | Implemented. The default of `ZENABLE` is TRUE when the render target has a Z-buffer. |
| `CULLMODE` | Implemented. The default is `D3DCULL_CCW`. |
| `SHADEMODE` | Flat and Gouraud. Flat shading uses the color of the first vertex of each triangle. Phong is Gouraud. |
| `FILLMODE` | Implemented |
| `TEXTUREHANDLE`, `TEXTUREMAPBLEND` | Implemented. `DECALMASK` and `MODULATEMASK` are `MODULATE`. |
| `TEXTUREMAG`, `TEXTUREMIN` | Nearest and linear. The mipmap filters use the first level. |
| `TEXTUREADDRESS`, `TEXTUREADDRESSU`, `TEXTUREADDRESSV`, `BORDERCOLOR` | Implemented |
| `ALPHABLENDENABLE`, `SRCBLEND`, `DESTBLEND` | Implemented, with `BOTHSRCALPHA` and `BOTHINVSRCALPHA` |
| `ALPHATESTENABLE`, `ALPHAREF`, `ALPHAFUNC` | Implemented. An `ALPHAREF` value more than 255 is 16.16 fixed point. |
| `COLORKEYENABLE` | Implemented. The source color key of the texture surface is transparent. |
| `SPECULARENABLE` | Implemented |
| `FOGENABLE`, `FOGCOLOR`, `FOGTABLEMODE`, `FOGTABLESTART`, `FOGTABLEEND`, `FOGTABLEDENSITY` | Implemented. Without table fog, the alpha of the specular color is the fog value of `LVERTEX` and `TLVERTEX` vertices. |
| `TEXTUREPERSPECTIVE` | softgl always corrects the perspective |
| `STENCILENABLE`, `STENCILFAIL`, `STENCILZFAIL`, `STENCILPASS`, `STENCILFUNC`, `STENCILREF`, `STENCILMASK`, `STENCILWRITEMASK` | Implemented, with 8 stencil bits |
| `TEXTUREFACTOR` | Implemented. It is the color of `D3DTA_TFACTOR`. |
| `LIGHTING`, `AMBIENT`, `COLORVERTEX`, `LOCALVIEWER`, `FOGVERTEXMODE`, `DIFFUSEMATERIALSOURCE`, `AMBIENTMATERIALSOURCE`, `EMISSIVEMATERIALSOURCE`, `VERTEXBLEND`, `CLIPPLANEENABLE` | Implemented (DirectX 7) |
| `CLIPPING`, `EXTENTS`, `NORMALIZENORMALS`, `SPECULARMATERIALSOURCE`, `COLORKEYBLENDENABLE`, `RANGEFOGENABLE` | Kept, not used. softgfx always clips and always makes the normals unit vectors. |
| `DITHERENABLE`, `ANTIALIAS`, `STIPPLE...`, `LINEPATTERN`, `ROP2`, `PLANEMASK`, `ZBIAS`, `WRAPU`, `WRAPV`, `WRAP0` to `WRAP7` | Kept, not used |

## Textures

- Formats: 5-6-5, 5-5-5, 1-5-5-5, 4-4-4-4, 8-8-8-8, 8-8-8 and 8 bits
  with a palette (`EnumTextureFormats`).
- A texture can have any size. softgfx changes a size that is not a
  power of two to the next power of two before softgl gets the pixels.
  The maximum size is 1024.
- softgfx sends the pixels to softgl again after a change of the
  surface (`Unlock`, `Blt`, `Load`) or after `PaletteChanged`.
- A texture handle is the same for all devices.

## Example

- `examples/d3dcube.c` sets a 16-bit mode and draws a cube with a
  texture and a light, and a band of screen vertices with alpha
  blending (DirectX 5).
- `examples/d3dexec.c` draws a cube with a texture and a light with
  one execute buffer (DirectX 3).
- `examples/d3dstage.c` draws a cube from a vertex buffer with 2
  texture stages: a checker texture and a light map (DirectX 6).
- `examples/d3dtnl.c` draws a sphere from a vertex buffer with three
  colored point lights, a texture transform and a state block
  (DirectX 7).
