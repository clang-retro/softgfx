# Direct3D retained mode

`libsgfx-d3drm.a` implements Direct3D retained mode of DirectX 3, 5, 6
and 7 (`d3drm.h`, `d3drmobj.h`, `d3drmdef.h` and `d3drmwin.h`). It
draws through the Direct3D immediate mode of `libsgfx-d3d.a`. Thus it
operates on the same systems as Direct3D (32-bit systems only).

This is part 1 of milestone 6. Part 2 adds DirectX files (`.x`),
animations, picking, shadows, user visuals and progressive meshes.

## Interfaces

| Interface | Status |
| --- | --- |
| `IDirect3DRM`, `IDirect3DRM2`, `IDirect3DRM3` | Implemented, but `Load`, `CreateAnimation`, `CreateAnimationSet`, `CreateShadow`, `CreateUserVisual`, `CreateProgressiveMesh`, `CreateClippedVisual` and `CreateDevice` |
| `IDirect3DRMObject`, `IDirect3DRMVisual` | Implemented, but `Clone` |
| `IDirect3DRMFrame`, `IDirect3DRMFrame2`, `IDirect3DRMFrame3` | Implemented, but `Load`, `Save`, `RayPick` and `SetSceneBackgroundDepth` |
| `IDirect3DRMMesh` | Implemented |
| `IDirect3DRMMeshBuilder`, `IDirect3DRMMeshBuilder2`, `IDirect3DRMMeshBuilder3` | Implemented, but `Load` and `Save` |
| `IDirect3DRMFace`, `IDirect3DRMFace2` | Implemented |
| `IDirect3DRMLight` | Implemented |
| `IDirect3DRMMaterial`, `IDirect3DRMMaterial2` | Implemented |
| `IDirect3DRMTexture`, `IDirect3DRMTexture2`, `IDirect3DRMTexture3` | Implemented. Refer to [Textures](#textures). |
| `IDirect3DRMWrap` | Implemented |
| `IDirect3DRMDevice`, `IDirect3DRMDevice2`, `IDirect3DRMDevice3`, `IDirect3DRMWinDevice` | Implemented |
| `IDirect3DRMViewport`, `IDirect3DRMViewport2` | Implemented, but `Pick` |
| The arrays (`IDirect3DRMDeviceArray`, `ViewportArray`, `FrameArray`, `VisualArray`, `LightArray`, `FaceArray`, `ObjectArray`) | Implemented |
| `IDirect3DRMAnimation`, `IDirect3DRMAnimationSet`, `IDirect3DRMShadow`, `IDirect3DRMUserVisual`, `IDirect3DRMProgressiveMesh`, `IDirect3DRMClippedVisual`, the picked arrays | Part 2 |

A method that is not implemented gives `E_NOTIMPL`.
`LoadTextureFromResource` gives `D3DRMERR_FILENOTFOUND`, because the
library has no resources.

The functions `D3DRMVector*`, `D3DRMQuaternion*`, `D3DRMMatrixFromQuaternion`,
`D3DRMCreateColorRGB*` and `D3DRMColorGet*` are implemented.

## How to get the interfaces

1. Call `Direct3DRMCreate` to make an `IDirect3DRM` object. To get
   `IDirect3DRM2` or `IDirect3DRM3`, call `QueryInterface`.
2. Make a device. Use one of these methods:
   - `CreateDeviceFromSurface` with a DirectDraw object and a render
     target surface (16, 24 or 32 bits for each pixel). Usually it is
     the back buffer of the primary surface. When the surface has no
     Z-buffer, the library attaches a 16-bit Z-buffer.
   - `CreateDeviceFromClipper` with a DirectDraw clipper and a size.
     The library draws into a surface in memory. `Update` copies it to
     the window of the clipper.
   - `CreateDeviceFromD3D` with an `IDirect3D` and an
     `IDirect3DDevice`, or `CreateDeviceFromD3D` of `IDirect3DRM2`
     with an `IDirect3D2` and an `IDirect3DDevice2`.
3. Make a scene frame with `CreateFrame(NULL, ...)`, and a camera frame
   that is a child of the scene.
4. Make a viewport with `CreateViewport` (the device, the camera and a
   rectangle).
5. Add visuals (meshes, mesh builders, textures) and lights to frames.
6. For each frame of the program, call `Tick`. Or call `Move` of the
   scene, `Clear` and `Render` of the viewport, and `Update` of the
   device. Then flip the surfaces.

## Linking

Link `libsgfx-d3drm.a` first, then the Direct3D libraries:

    cc -Isoftgfx/include game.c softgfx/build/libsgfx-d3drm.a \
      softgfx/build/libsgfx-d3d.a softgfx/build/libsgfx-ddraw.a \
      softgfx/build/libsgfx.a softgl/build/libsoftgl.a -lX11 -lm

## Frames

- The matrices use row vectors. The translation is in row 3. The
  coordinates are left-handed.
- `AddTransform`, `AddTranslation`, `AddScale` and `AddRotation` use
  `D3DRMCOMBINE_REPLACE`, `D3DRMCOMBINE_BEFORE` and
  `D3DRMCOMBINE_AFTER`.
- `SetPosition`, `GetPosition`, `SetOrientation`, `GetOrientation`,
  `SetVelocity`, `SetRotation` and `LookAt` use a reference frame. A
  NULL reference frame is the scene.
- `Move` (and `Tick`) applies the rotation and the velocity of each
  frame, then calls the move callbacks.
- A frame tree can have a maximum depth of 64 frames. The renderer
  does not draw deeper frames.
- `SetSortMode`, `SetInheritAxes`, `SetAxes` and `SetBox` keep their
  values. The renderer does not use them.

## Meshes and mesh builders

- `AddFaces` reads the face data of the DirectX 3 format: the vertex
  count, then the vertex index and the normal index for each vertex.
  When there are no normals, there is only the vertex index.
- `AddFacesIndexed` and `AddTriangles` (lists, strips and fans) are
  implemented.
- `GenerateNormals` and `GenerateNormals2` (with a crease angle) make
  vertex normals.
- A mesh (`IDirect3DRMMesh`) has groups. A group has a maximum of
  65535 vertices.
- The quality of a mesh builder (the default is Gouraud) and the
  quality of the device (the default is flat) combine: the shade mode
  and the fill mode are the lower of the two. The lights operate only
  when the two qualities turn the lights on.

## Lights and materials

- The light types are ambient, directional, point, spot and parallel
  point. The library uses a parallel point light as a point light.
- The library calculates the light of each vertex in world space. A
  point light and a spot light use the range and the 3 attenuation
  values. A spot light uses the umbra and the penumbra angles.
- A material gives the specular power, the specular color, the
  emissive color and (`IDirect3DRMMaterial2`) the ambient color.
- `SetMaterialMode(D3DRMMATERIAL_FROMFRAME)` uses the color, the
  material and the texture of the frame for all the visuals of the
  frame.

## Textures

- `CreateTexture` uses a `D3DRMIMAGE` with 1 to 32 bits for each
  pixel, with RGB masks or with a palette.
- `LoadTexture` reads BMP files (1, 4, 8, 24 and 32 bits, not
  compressed) and binary PPM files (`P6`). It also looks in the paths
  of `SetSearchPath` and `AddSearchPath`.
- `CreateTextureFromSurface` and `InitFromSurface` copy the pixels of a
  DirectDraw surface.
- After a change to the image, call `Changed`. The library sends the
  pixels to the device again.
- With `SetDecalTransparency`, the transparent color gets alpha 0.
  The library then draws with the alpha test.
- A texture as a visual of a frame is a decal: a rectangle that faces
  the camera.
- Wraps: flat, cylinder, sphere and chrome. A box wrap is a flat wrap.

## Viewports

- The default front clipping plane is 1, the back clipping plane is
  100, and the field is 0.5. The field is half the size of the view at
  a distance of 1, on the longer axis.
- The projections are perspective, orthographic and the two
  right-handed projections.
- `Clear` fills the viewport with the background color of the scene,
  and draws the background image when there is one.
- `Transform` and `InverseTransform` change points between world
  space and screen space.

## Fog

`SetSceneFogEnable`, `SetSceneFogColor`, `SetSceneFogMode` and
`SetSceneFogParams` of the scene frame use the table fog of the
Direct3D device. The modes are linear, exponential and exponential
squared.

## Example

`examples/rmscene.c` sets a 16-bit mode and makes a device on the back
buffer. The scene has a turning cube with a checker texture, a pyramid
with vertex colors and a specular material that goes around the cube,
and a floor in fog. It has an ambient light, a directional light and a
point light. `Tick` moves the frames and draws the scene.
