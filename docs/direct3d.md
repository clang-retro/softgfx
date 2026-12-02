# Direct3D

`libsgfx-d3d.a` implements Direct3D immediate mode of DirectX 5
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
| `IDirect3D`, `IDirect3DDevice` and execute buffers (DirectX 3) | Not yet |
| `IDirect3D3`, `IDirect3D7` and their devices (DirectX 6 and 7) | Not yet |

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
- The Z-buffer surface keeps no depth values. softgl keeps the depth
  values. Do not lock the Z-buffer surface to read or write depth
  values.
- Direct3D is not available for Windows 3.x. Its programs have no
  32-bit pixels.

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
| `DITHERENABLE`, `ANTIALIAS`, `STIPPLE...`, `LINEPATTERN`, `ROP2`, `PLANEMASK`, `ZBIAS`, `WRAPU`, `WRAPV` | Kept, not used |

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

`examples/d3dcube.c` sets a 16-bit mode and draws a cube with a texture
and a light, and a band of screen vertices with alpha blending.
