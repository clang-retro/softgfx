# Direct2D

`libsgfx-d2d.a` implements the `ID2D1Factory` API of Direct2D 1.0
(`d2d1.h`) in software. It does not use a GPU, DXGI or Direct3D. It
operates on Windows XP and later, in Wine without a GPU, on DOS and on
the Unix systems of softgfx.

The library draws with an anti-aliased scan converter. All pixels are
32-bit BGRA with premultiplied alpha.

## Headers

| Header | Contents |
| --- | --- |
| `include/d2d1.h` | The interfaces, the enumerations and the structures of Direct2D 1.0 |
| `include/d2dbasetypes.h` | Points, rectangles, sizes, colors and the 3 x 2 matrix |
| `include/dcommon.h` | `D2D1_PIXEL_FORMAT`, `D2D1_ALPHA_MODE` and `DWRITE_MEASURING_MODE` |
| `include/d2derr.h` | The `D2DERR_` error codes |
| `include/dxgiformat.h` | The `DXGI_FORMAT` enumeration |
| `include/sgfx_d2d.h` | The entry points of softgfx: `SgfxD2D1CreateFactory` and the other functions in this document |
| `include/dwrite.h` | DirectWrite 1.0. Refer to [directwrite.md](directwrite.md). |

The headers are clean-room. The script `tools/gen-d2d1.py` makes the
interface part of `d2d1.h` and the method tables of `src/d2d/`. Do not
edit the generated parts by hand. Change the script and run it:

```sh
python3 tools/gen-d2d1.py
```

C programs define `COBJMACROS` before they include `d2d1.h`. A method
that gives a structure (for example `GetSize`) has the form of the
Microsoft compiler in C: the last argument is a pointer to the result.
The `COBJMACROS` macros hide this. In C++, the classes have the usual
form.

## Entry points

| Function | Description |
| --- | --- |
| `SgfxD2D1CreateFactory` | Makes a factory. Only `IID_ID2D1Factory` is supported. |
| `SgfxD2D1CreateMemoryRenderTarget` | Makes a render target that draws into memory of the caller (32-bit BGRA rows, with a pitch). |
| `SgfxD2D1MakeRotateMatrix`, `SgfxD2D1MakeSkewMatrix`, `SgfxD2D1IsMatrixInvertible`, `SgfxD2D1InvertMatrix` | The matrix functions of `d2d1.dll` |
| `SgfxDWriteCreateFactory` | Makes a DirectWrite factory. Refer to [directwrite.md](directwrite.md). |

On systems other than Windows, the library also gives `D2D1CreateFactory`
and the matrix functions with their usual names. On Windows, it gives
only the `Sgfx` names, so that a program can also load `d2d1.dll`.

### Use as a fallback on Windows

A program can use the system Direct2D when it is available and use
softgfx when it is not available:

```c
typedef HRESULT(WINAPI *PFN_CREATE)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS *, void **);

ID2D1Factory *f = NULL;
HMODULE dll = LoadLibraryA("d2d1.dll");
PFN_CREATE create = dll ? (PFN_CREATE)GetProcAddress(dll, "D2D1CreateFactory") : NULL;
if (!create || FAILED(create(D2D1_FACTORY_TYPE_SINGLE_THREADED, &IID_ID2D1Factory, NULL, (void **)&f)))
  SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &IID_ID2D1Factory, NULL, (void **)&f);
```

Do not mix the objects of the two factories. A softgfx render target
accepts only brushes, bitmaps, geometries and layers of softgfx.

## Render targets

| Target | Status |
| --- | --- |
| `ID2D1HwndRenderTarget` | Implemented. `EndDraw` sends the pixels to the window. `Resize` changes the size. `CheckWindowState` gives `D2D1_WINDOW_STATE_NONE`. |
| `ID2D1DCRenderTarget` | Implemented. `BindDC` attaches a DC and a rectangle. `BeginDraw` reads the pixels of the DC, and `EndDraw` writes them back. |
| `ID2D1BitmapRenderTarget` | Implemented (`CreateCompatibleRenderTarget`). `GetBitmap` gives the pixels as a bitmap. |
| WIC bitmap target | Implemented for `IWICBitmap` objects with a 32-bit BGRA format (`CreateWicBitmapRenderTarget`) |
| Memory target | Implemented (`SgfxD2D1CreateMemoryRenderTarget`) |
| `ID2D1GdiInteropRenderTarget` | Implemented on targets with `D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE`. On Windows, `GetDC` gives a memory DC with a DIB section. |
| DXGI surface target | Not supported. `CreateDxgiSurfaceRenderTarget` gives `D2DERR_UNSUPPORTED_OPERATION`. |

The largest size of a target or a bitmap is 16384 x 16384 pixels.

### The GDI path

On Windows, the window target and the DC target use GDI. They do not
use Direct3D:

- The window target copies its pixels to the DC of the window with the
  GDI present function of the softgfx core. If the client area has a
  different size, GDI stretches the pixels.
- The DC target copies the rectangle of the DC into a DIB section in
  `BeginDraw` (`BitBlt`). It draws into the DIB section. It copies the
  result back in `EndDraw`.

This path operates on Windows 95 and later, on Windows XP, and in Wine
without a GPU.

On systems other than Windows, a window is a softgfx window
(`SgfxCreateWindow`). The DC target accepts the DCs of the GDI subset of
`sgfx_win.h`: the DC of a window (`GetDC`) and a memory DC with a
32-bit bitmap.

## Drawing

| Function | Status |
| --- | --- |
| `Clear`, `DrawLine`, `DrawRectangle`, `FillRectangle`, `DrawRoundedRectangle`, `FillRoundedRectangle`, `DrawEllipse`, `FillEllipse`, `DrawGeometry`, `FillGeometry` | Implemented |
| `FillMesh` | Implemented |
| `FillOpacityMask` | Implemented |
| `DrawBitmap` | Implemented, with nearest-neighbor and linear interpolation and opacity |
| `SetTransform`, `GetTransform` | Implemented |
| `SetAntialiasMode` | Implemented. `D2D1_ANTIALIAS_MODE_ALIASED` samples the center of each pixel. |
| `PushAxisAlignedClip`, `PopAxisAlignedClip` | Implemented, with and without anti-aliasing |
| `PushLayer`, `PopLayer` | Implemented: geometric mask, opacity, opacity brush and content bounds |
| `SaveDrawingState`, `RestoreDrawingState` | Implemented (`ID2D1DrawingStateBlock`) |
| `Flush`, `SetTags`, `GetTags` | Implemented |
| `DrawText`, `DrawTextLayout`, `DrawGlyphRun` | Implemented with the DirectWrite of softgfx. They also accept the text formats, the layouts and the font faces of a different DirectWrite. Refer to [directwrite.md](directwrite.md). |
| `SetTextAntialiasMode` | Implemented. `D2D1_TEXT_ANTIALIAS_MODE_ALIASED` gives text without anti-aliasing. The other modes give gray anti-aliasing. |

## Resources

| Resource | Status |
| --- | --- |
| `ID2D1SolidColorBrush` | Implemented |
| `ID2D1LinearGradientBrush`, `ID2D1RadialGradientBrush` | Implemented, with the clamp, wrap and mirror extend modes. The gradient origin offset is supported. |
| `ID2D1GradientStopCollection` | Implemented. Interpolation in gamma 2.2 and in gamma 1.0. |
| `ID2D1BitmapBrush` | Implemented, with the extend modes and the interpolation modes |
| `ID2D1Bitmap` | Implemented. `CreateBitmap`, `CreateBitmapFromWicBitmap`, `CreateSharedBitmap` (softgfx bitmaps only), `CopyFromBitmap`, `CopyFromRenderTarget` and `CopyFromMemory`. |
| `ID2D1StrokeStyle` | Implemented: caps, joins, the miter limit, the dash styles, custom dashes and the dash offset |
| `ID2D1Layer` | Implemented |
| `ID2D1Mesh` | Implemented |

Bitmaps accept these pixel formats:

| Format | Alpha modes |
| --- | --- |
| `DXGI_FORMAT_B8G8R8A8_UNORM` | Premultiplied, ignore |
| `DXGI_FORMAT_R8G8B8A8_UNORM` | Premultiplied, ignore |
| `DXGI_FORMAT_A8_UNORM` | Premultiplied, straight |

## Geometries

| Geometry | Status |
| --- | --- |
| `ID2D1RectangleGeometry`, `ID2D1RoundedRectangleGeometry`, `ID2D1EllipseGeometry` | Implemented |
| `ID2D1PathGeometry` with `ID2D1GeometrySink` | Implemented: lines, quadratic and cubic Bezier curves, arcs, figures, fill modes and segment flags |
| `ID2D1GeometryGroup` | Implemented |
| `ID2D1TransformedGeometry` | Implemented |

All geometries implement these methods:

- `GetBounds`, `GetWidenedBounds`
- `FillContainsPoint`, `StrokeContainsPoint`
- `CompareWithGeometry`
- `Simplify`, `Tessellate`, `Outline`, `Widen`
- `CombineWithGeometry` (union, intersect, XOR and exclude)
- `ComputeArea`, `ComputeLength`, `ComputePointAtLength`

The results of `Outline`, `Widen` and `CombineWithGeometry` contain only
lines. The library changes curves to lines with the flattening
tolerance.

## Limits

- Text has the limits of the DirectWrite of softgfx. Refer to
  [directwrite.md](directwrite.md).
- The WIC of softgfx decodes only BMP and PNG files. Refer to
  [wic.md](wic.md). A program can also give bitmaps from the WIC of
  the system or from memory.
- No `ID2D1Factory1` and no Direct2D 1.1 (device contexts and effects).
- The factory is single-threaded. `D2D1_FACTORY_TYPE_MULTI_THREADED`
  is accepted, but the library has no lock.
- `D2D1_ANTIALIAS_MODE_PER_PRIMITIVE` uses 16 sub-scanlines with exact
  horizontal coverage. Thin lines can look a little different from
  the lines of `d2d1.dll`.
- The functions of the GDI path need `gdi32` and `user32`. Link
  `-lgdi32 -luser32` on Windows.

## Files

| File | Contents |
| --- | --- |
| `src/d2d/math.c` | Matrices |
| `src/d2d/path.c` | The path of a geometry, arcs, and the change of curves to lines |
| `src/d2d/raster.c` | The scan converter: coverage of each pixel, nonzero and even-odd rules |
| `src/d2d/stroke.c` | Strokes: segments, joins, caps and dashes |
| `src/d2d/geometry.c` | The geometries, the geometry sink and the geometry operations |
| `src/d2d/brush.c` | The brushes and the gradient stops |
| `src/d2d/bitmap.c`, `src/d2d/wic.c` | Bitmaps, and the read of WIC bitmaps |
| `src/d2d/target.c` | The render targets, layers and clips |
| `src/d2d/present.c` | The system part of the window and DC targets (GDI on Windows) |
| `src/d2d/text.c` | The text functions (the DirectWrite files are in [directwrite.md](directwrite.md)) |
| `src/d2d/factory.c` | The factory, stroke styles and state blocks |
| `src/d2d/*_thunks.h` | The method tables (made by `tools/gen-d2d1.py`) |
