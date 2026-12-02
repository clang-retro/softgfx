# Direct3D retained mode

`libsgfx-d3drm.a` implements Direct3D retained mode of DirectX 3, 5, 6
and 7 (`d3drm.h`, `d3drmobj.h`, `d3drmdef.h` and `d3drmwin.h`). It
draws through the Direct3D immediate mode of `libsgfx-d3d.a`. Thus it
operates on the same systems as Direct3D (32-bit systems only).

Part 1 of milestone 6 is done. Part 2 adds DirectX files (`.x`),
animations, interpolators, picking, user visuals, shadows, clipped
visuals and progressive meshes. These parts are done.

## Interfaces

| Interface | Status |
| --- | --- |
| `IDirect3DRM`, `IDirect3DRM2`, `IDirect3DRM3` | Implemented. `CreateDevice` gives `E_NOTIMPL`, as in the original library on Windows. |
| `IDirect3DRMObject`, `IDirect3DRMVisual` | Implemented. Refer to [Copies](#copies). |
| `IDirect3DRMFrame`, `IDirect3DRMFrame2`, `IDirect3DRMFrame3` | Implemented |
| `IDirect3DRMMesh` | Implemented |
| `IDirect3DRMMeshBuilder`, `IDirect3DRMMeshBuilder2`, `IDirect3DRMMeshBuilder3` | Implemented |
| `IDirect3DRMFace`, `IDirect3DRMFace2` | Implemented |
| `IDirect3DRMLight` | Implemented |
| `IDirect3DRMMaterial`, `IDirect3DRMMaterial2` | Implemented |
| `IDirect3DRMTexture`, `IDirect3DRMTexture2`, `IDirect3DRMTexture3` | Implemented. Refer to [Textures](#textures). |
| `IDirect3DRMWrap` | Implemented |
| `IDirect3DRMDevice`, `IDirect3DRMDevice2`, `IDirect3DRMDevice3`, `IDirect3DRMWinDevice` | Implemented. `Init` gives `E_NOTIMPL`, as in the original library on Windows. |
| `IDirect3DRMViewport`, `IDirect3DRMViewport2` | Implemented |
| The arrays (`IDirect3DRMDeviceArray`, `ViewportArray`, `FrameArray`, `VisualArray`, `LightArray`, `FaceArray`, `ObjectArray`) | Implemented |
| `IDirect3DRMPickedArray`, `IDirect3DRMPicked2Array` | Implemented. Refer to [Picking](#picking). |
| `IDirect3DRMAnimation`, `IDirect3DRMAnimation2`, `IDirect3DRMAnimationSet`, `IDirect3DRMAnimationSet2`, `IDirect3DRMAnimationArray` | Implemented. Refer to [Animations](#animations). |
| `IDirect3DRMUserVisual` | Implemented. Refer to [User visuals](#user-visuals). |
| `IDirect3DRMShadow`, `IDirect3DRMShadow2` | Implemented. Refer to [Shadows](#shadows). |
| `IDirect3DRMClippedVisual` | Implemented. Refer to [Clipped visuals](#clipped-visuals). |
| `IDirect3DRMProgressiveMesh` | Implemented. Refer to [Progressive meshes](#progressive-meshes). |
| `IDirect3DRMInterpolator` | Implemented. Refer to [Interpolators](#interpolators). |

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
- `SetSceneBackgroundDepth` of the scene frame sets a surface with a
  depth for each point of the background. When `Clear` clears the
  Z-buffer, it writes these depths to the Z-buffer of the viewport.
  The surface stretches over the viewport. The surface can have 8, 16,
  24 or 32 bits for each point. 0 is the front plane and the largest
  value is the back plane. The device writes the depths with one point
  for each pixel. Thus this operation is slow for large viewports.
- `Transform` and `InverseTransform` change points between world
  space and screen space.

## DirectX files

The `Load` methods read DirectX files (`.x`) in the text format and in
the binary format, with 32-bit or 64-bit floats, and in the compressed
formats (`tzip` and `bzip`). A compressed file has the header, the size
of the file and blocks. Each block has its size, the size of its data,
the letters `CK` and deflate data (RFC 1951). A block can use the bytes
of the blocks before it. `src/d3drm/deflate.c` decodes the deflate
data.

The loaders use these standard templates: `Mesh`, `MeshNormals`,
`MeshTextureCoords`, `MeshVertexColors`, `MeshMaterialList`,
`Material`, `TextureFilename`, `Frame` and `FrameTransformMatrix`. They
ignore the other data objects and all template definitions. A
reference to a data object (`{ Name }`) uses that data object.

| Method | What it loads |
| --- | --- |
| `IDirect3DRM::Load` | Each top level `Frame` and `Mesh`. A frame goes to the callback with the first frame interface of the IID list, and a mesh with the first mesh builder interface. A frame becomes a child of the parent frame, when there is a parent frame. |
| `IDirect3DRMFrame::Load` | Each top level `Frame` becomes a child frame, and each top level `Mesh` becomes a visual. |
| `IDirect3DRMMeshBuilder::Load` | The first `Mesh` of the file. The loader also looks in the frames. The method removes the old contents of the mesh builder first. |

- The sources are `D3DRMLOAD_FROMFILE` (a file name, also in the search
  path) and `D3DRMLOAD_FROMMEMORY` (a `D3DRMLOADMEMORY`).
  `D3DRMLOAD_FROMRESOURCE` gives `D3DRMERR_FILENOTFOUND`. The other
  sources give `E_NOTIMPL`.
- `D3DRMLOAD_BYNAME`, `D3DRMLOAD_BYPOSITION` and `D3DRMLOAD_BYGUID`
  select one object. The position counts the objects of the same kind
  (frames or meshes). `D3DRMLOAD_FIRST` loads only the first object.
- With `D3DRMLOAD_INSTANCEBYREFERENCE`, a mesh uses an existing mesh
  builder with the same name.
- When no object is found, the methods give `D3DRMERR_NOTFOUND`.
- For each texture file name, the loader calls the texture callback.
  When there is no callback, or the callback fails, the loader reads
  the file. It looks in the folder of the `.x` file too. A texture that
  is not found does not stop the load. A loaded texture gets the file
  name as its name.
- A `Material` gives the face color, a material (power, specular color
  and emissive color) and the texture of the faces.
- `MeshVertexColors` sets the color source of the mesh builder to
  `D3DRMCOLOR_FROMVERTEX`.

`IDirect3DRMMeshBuilder::Save` and `IDirect3DRMFrame2::Save` write the
text format (`D3DRMXOF_TEXT`), the binary format (`D3DRMXOF_BINARY`) or
the compressed binary format (`D3DRMXOF_COMPRESSED`, `bzip`). The
compressed format has blocks of 32768 bytes. The encoder uses the fixed
Huffman codes of deflate, and each block uses only its own bytes.

- A frame writes its transform, its mesh builders, its meshes and its
  child frames. It does not write lights.
- `D3DRMXOFSAVE_NORMALS` writes the normals. A face vertex without a
  normal gets the normal of its face.
- `D3DRMXOFSAVE_TEXTURECOORDINATES` writes the texture coordinates.
- `D3DRMXOFSAVE_MATERIALS` writes one material for each set of face
  color, material and texture. `D3DRMXOFSAVE_TEXTURENAMES` writes the
  name of the texture.
- The library always writes the vertex colors of a mesh builder with
  the color source `D3DRMCOLOR_FROMVERTEX`.
- The library does not write template definitions.
  `D3DRMXOFSAVE_TEMPLATES` has no effect.

## Animations

An animation (`IDirect3DRMAnimation`) has keys and one frame. An
animation set (`IDirect3DRMAnimationSet`) has animations.

- The keys are rotation keys (quaternions), scale keys and position
  keys. `IDirect3DRMAnimation2` adds `AddKey`, `ModifyKey`,
  `DeleteKeyByID` and `GetKeys`. `AddKey` writes the ID of the new key
  into `dwID`.
- `SetTime` calculates the keys of each kind at the time, and sets the
  transform of the frame. Rotation keys use spherical interpolation.
  Scale keys and linear position keys use linear interpolation.
  `D3DRMANIMATION_SPLINEPOSITION` uses a Catmull-Rom spline through the
  position keys.
- Rotation keys and scale keys replace the orientation and the size of
  the frame. When there are scale keys and no rotation keys, the frame
  keeps its orientation. Position keys replace the position of the
  frame. A kind of key that the animation does not have does not
  change the frame.
- `D3DRMANIMATION_OPEN` stops the time at the first key and at the last
  key. `D3DRMANIMATION_CLOSED` (the default) starts the time again at
  the first key after the last key.
- `D3DRMANIMATION_POSITION` and `D3DRMANIMATION_SCALEANDROTATION` have
  no effect.
- `IDirect3DRMAnimationSet::SetTime` sets the time of all its
  animations.

DirectX files give animations with `AnimationSet`, `Animation`,
`AnimationKey` (the key types 0 (rotation), 1 (scale), 2 (position) and
4 (matrix)) and `AnimationOptions`. The frame of an animation is the
frame that the same load made from the `Frame` data object, or an
existing frame with the same name.

- `IDirect3DRMAnimationSet::Load` loads one animation set. With a
  parent frame, the frames of the file become children of the parent
  frame first.
- `IDirect3DRM::Load` gives the animation sets to the callback when the
  IID list has `IID_IDirect3DRMAnimationSet` or
  `IID_IDirect3DRMAnimationSet2`. It loads them after the frames.

## Copies

`Clone` makes a new object with a copy of the data of the object. The
copy has the name and the application data of the object. It does not
have the destroy callbacks or the move callbacks.

- A frame: the copy has no parent. It has copies of the child frames,
  and it shares the visuals and the lights.
- A mesh builder: the copy has its own vertices, normals, faces and
  sub-meshes.
- A face: the copy keeps its own vertices. It is not in a mesh
  builder.
- A mesh: the copy has its own groups.
- An animation: the copy has its own keys and moves the same frame. An
  animation set: the copy has copies of the animations.
- Lights, materials, wraps, user visuals and shadows: the copy has the
  same values.
- A progressive mesh: the copy shares the levels of detail and has its
  own detail.
- A clipped visual: the copy has its own planes, and shares the visual
  and the reference frames.
- An interpolator: the copy has the keys and the index. It has no
  attached objects.
- A texture: the copy has its own pixels and the same decal values. If
  the texture has an image of the program, the copy uses the same
  image memory.
- A viewport: the copy uses the same device and camera, and has the
  same rectangle and projection. A viewport without a device gives
  `D3DRMERR_BADOBJECT`.
- A device: the copy of a device from a clipper draws to a new surface
  for the same clipper. The copy of another device uses the same
  Direct3D device. The copy has the same settings and no viewports.
- The arrays give `E_NOTIMPL`.
- `Clone` with an outer object gives `CLASS_E_NOAGGREGATION`.

## Interpolators

An interpolator (`IDirect3DRMInterpolator`) records keys and sets the
values of the keys on objects. Make it with
`IDirect3DRM3::CreateObject` and one of these classes:

| Class | Object interface | Methods that make keys |
| --- | --- | --- |
| `CLSID_CDirect3DRMFrameInterpolator` | `IDirect3DRMFrame` (all versions) | `SetPosition`, `SetRotation`, `SetVelocity`, `SetOrientation`, `SetQuaternion`, `SetColor`, `SetColorRGB`, `SetSceneBackground`, `SetSceneBackgroundRGB`, `SetSceneFogColor`, `SetSceneFogParams` |
| `CLSID_CDirect3DRMMeshInterpolator` | `IDirect3DRMMesh` | `Translate`, `SetVertices`, `SetGroupColor`, `SetGroupColorRGB` |
| `CLSID_CDirect3DRMLightInterpolator` | `IDirect3DRMLight` | `SetColor`, `SetColorRGB`, `SetRange`, `SetUmbra`, `SetPenumbra`, `SetConstantAttenuation`, `SetLinearAttenuation`, `SetQuadraticAttenuation` |
| `CLSID_CDirect3DRMMaterialInterpolator` | `IDirect3DRMMaterial` (all versions) | `SetPower`, `SetSpecular`, `SetEmissive` |
| `CLSID_CDirect3DRMTextureInterpolator` | `IDirect3DRMTexture` (all versions) | `SetDecalSize`, `SetDecalOrigin`, `SetDecalTransparentColor` |
| `CLSID_CDirect3DRMViewportInterpolator` | `IDirect3DRMViewport` (all versions) | `SetFront`, `SetBack`, `SetField`, `SetPlane` |

To record a key:

1. Call `SetIndex` with the index of the key.
2. Get the object interface with `QueryInterface`.
3. Call a method of the table. The interpolator keeps the values with
   the current index. It does not change an object.

The other methods of the object interface give `D3DRMERR_BADOBJECT`.

- The keys of one method make a key chain. The keys of one method with
  a different reference frame (frames), group (meshes) or vertex range
  (`SetVertices`) make different key chains. A key with the same chain
  and the same index replaces the old key.
- `AttachObject` attaches an object of the kind of the interpolator, or
  an interpolator. An interpolator cannot contain itself.
  `DetachObject` and `GetAttachedObjects` operate on the same list.
- `SetIndex` also sets the index of the attached interpolators.
  `Interpolate` does not change the index.
- `Interpolate` calculates the value of each key chain at an index and
  calls the method on the object. If the object is NULL, it calls the
  method on all the attached objects. The attached interpolators
  interpolate their own keys at the same index.
- The span is the range from the lowest index to the highest index of
  the keys.
  - `D3DRMINTERPOLATION_OPEN` (the default): an index out of the span
    gives the value of the first key or the last key.
  - `D3DRMINTERPOLATION_CLOSED`: the index wraps around the span. The
    keys at the end of the span are not used.
- `D3DRMINTERPOLATION_LINEAR` (the default) interpolates in a line.
  `D3DRMINTERPOLATION_NEAREST` uses the nearest key.
  `D3DRMINTERPOLATION_SPLINE` uses a uniform cubic B-spline of the four
  nearest keys. A B-spline does not always go through the keys.
- Colors interpolate each part (red, green, blue and alpha).
  Quaternions interpolate each part and then the library normalizes
  them.
- `SetVertices` interpolates the positions, the normals and the
  texture coordinates. The colors come from the key before the index.
  `D3DRMINTERPOLATION_VERTEXCOLOR` also interpolates the colors.
  `D3DRMINTERPOLATION_SLERPNORMALS` has no effect, as in the original
  library.

## Shadows

A shadow (`IDirect3DRMShadow`, `IDirect3DRMShadow2`) is a visual. It
has a visual, a light and a plane. Add the shadow to the frame of the
visual.

- `CreateShadow` and `Init` set the visual, the light, a point of the
  plane and the normal of the plane. The plane is in world coordinates,
  thus the shadow of a visual that moves stays on the same plane. A
  normal of length 0 gives `D3DRMERR_BADVALUE`.
- The visual can be a mesh, a mesh builder, a progressive mesh or a
  frame (with its visuals and its child frames). Other visuals give `D3DRMERR_BADOBJECT`.
- The renderer projects the faces of the visual onto the plane, away
  from the light. A point light and a spotlight project from their
  position. A directional light projects along its direction. The
  light must be in the scene. An ambient light gives no shadow.
- The shadow is black. `D3DRMSHADOW_TRUEALPHA` makes it black with
  50% alpha.
- The shadow is a small distance in front of the plane, on the side of
  the normal. The renderer does not clip the shadow to a surface.

## Clipped visuals

A clipped visual (`IDirect3DRMClippedVisual`, from
`IDirect3DRM3::CreateClippedVisual`) has a visual and planes. The
renderer draws only the parts of the visual on the side of each plane
that the normal of the plane points to.

- `AddPlane` gives an ID for the plane. `DeletePlane`, `GetPlane` and
  `SetPlane` use the ID. `GetPlaneIDs` gives the count of planes when
  the ID array is NULL.
- The point and the normal are in the coordinates of the reference
  frame. A reference frame of NULL is the world. The plane moves with
  the reference frame.
- The renderer cuts the faces of meshes, mesh builders, shadows and
  decals in the visual. It does not cut user visuals.
- A clipped visual in a clipped visual uses the planes of the two
  clipped visuals. The renderer uses at most 32 planes at a time.
- Picking finds the visual of a clipped visual. A hit on the removed
  side of a plane is not a pick.

## Progressive meshes

A progressive mesh (`IDirect3DRMProgressiveMesh`, from
`IDirect3DRM2::CreateProgressiveMesh`) is a mesh with a level of
detail.

- `Load` reads a `Mesh` from a DirectX file, with the same sources and
  options as `IDirect3DRMMeshBuilder::Load`. The library does not read
  the progressive mesh data of other libraries. It calculates its own
  levels of detail.
- The library cuts the faces into triangles. Then it calculates an
  order of edge collapses with quadric error metrics. Each collapse
  moves one vertex onto a neighbor vertex. The triangles that become
  lines go away. A collapse that turns a triangle over is not used. The
  least detail keeps at least one triangle.
- The face counts of `GetFaceDetail`, `SetFaceDetail` and
  `GetFaceDetailRange` are triangle counts. `SetFaceDetail` sets the
  most detail with at most the count (and not less than the least
  detail). `SetVertexDetail` does the same with vertices.
- `SetDetail` and `GetDetail` use values from 0 (the least detail) to 1
  (all the vertices).
- `Load` is complete when it returns. `GetLoadStatus` gives
  `D3DRMPMESHSTATUS_COMPLETE`. `RegisterEvents`, `Abort` and
  `SetMinRenderDetail` have no effect.
- `CreateMesh` gives a mesh of the triangles at the level of detail.
  `Duplicate` gives a progressive mesh with the same levels of detail.
- Picking finds progressive meshes at their current level of detail.

## User visuals

A user visual (`IDirect3DRMUserVisual`) has a callback of the program.
`CreateUserVisual` and `Init` set the callback and its argument. A
callback of NULL gives `D3DRMERR_BADVALUE`.

When the renderer gets to a user visual of a frame, it does these
steps:

1. It sets the world transform of the Direct3D device to the transform
   of the frame. The view and the projection transforms are those of
   the viewport.
2. It calls the callback with `D3DRMUSERVISUAL_CANSEE`.
3. When the callback gives a value that is not 0, it calls the callback
   with `D3DRMUSERVISUAL_RENDER`.

The callback gets the `IDirect3DRMDevice` and the `IDirect3DRMViewport`
interfaces. It can draw with the Direct3D device of
`GetDirect3DDevice`. The scene is open (`BeginScene`) during the call.
After the `D3DRMUSERVISUAL_RENDER` call, the renderer sets the
viewport, the transforms and its render states again. Picking does not find user visuals, as in the original library: the
callback has no reason for a pick.

## Picking

`IDirect3DRMViewport::Pick` and `IDirect3DRMFrame2::RayPick` send a
ray through a frame hierarchy. They give a picked array with one pick
for each visual that the ray hits.

- Each pick is the nearest hit on its visual. The picks are sorted by
  distance, nearest first.
- `GetPick` gives the visual, the frames from the root frame to the
  frame of the visual, and the pick description.
- The library tests the faces of mesh builders, the groups of meshes
  and the triangles of progressive meshes (at their current level of
  detail), on the two sides of each face. A clipped visual adds its
  visual, and removes the hits on the removed side of its planes. A
  frame that is a visual of a frame adds its visuals. Other visuals are
  not picked.
- `lGroupIdx` of a progressive mesh is the index of the group of the
  mesh that `CreateMesh` gives.
- The position in the pick description is in world coordinates.
- `ulFaceIdx` is the index of the face in the mesh builder, or in the
  group of the mesh. `lGroupIdx` is the index of the group of a mesh,
  or -1 for a mesh builder.
- `Pick` sends the ray from the camera through the pixel (x, y) of the
  viewport. The scene is the root frame of the camera.
- `RayPick` uses the ray in the coordinates of the reference frame
  (NULL is the world). It picks the frame and its children. The length
  of the direction can be any value but 0.
- `D3DRMRAYPICK_ONLYBOUNDINGBOXES` tests the boxes of the visuals in
  the coordinates of their frames.
  `D3DRMRAYPICK_IGNOREFURTHERPRIMITIVES` gives only the nearest pick.
  `D3DRMRAYPICK_INTERPOLATEUV`, `D3DRMRAYPICK_INTERPOLATECOLOR` and
  `D3DRMRAYPICK_INTERPOLATENORMAL` calculate the texture coordinates,
  the color and the normal (in world coordinates) at the hit. Without
  these flags, the values are 0.
- A frame without `D3DRMFRAME_PICKENABLE` and its children are not
  picked. A mesh builder without `D3DRMMESHBUILDER_PICKENABLE` is not
  picked.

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
point light. The cube and the pyramid have shadows on the floor. A
ball is a progressive mesh from a DirectX file in memory. An animation
with spline position keys moves the ball, and the detail of the ball
changes in each frame. The ball also has a shadow. `Tick` moves the
frames and draws the scene.
