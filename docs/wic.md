# WIC

`libsgfx-d2d.a` also implements a subset of the Windows Imaging
Component (WIC) in software (`wincodec.h`). It decodes BMP and PNG
files. It does not use COM, GDI+, zlib, libpng or the WIC of the
system.

Use it on Windows XP before service pack 3 (these systems have no
`windowscodecs.dll`), in Wine, on DOS and on the Unix systems of
softgfx. The bitmaps that it makes go into Direct2D through
`CreateBitmapFromWicBitmap`.

## Headers

| Header | Contents |
| --- | --- |
| `include/wincodec.h` | The interfaces, the enumerations, the GUIDs, the error codes and `SgfxWICCreateImagingFactory` |

The header is clean-room. The script `tools/gen-d2d1.py` makes the
interface parts of `wincodec.h` and `sgfx_objidl.h`, and the method
tables of `src/wic/`. Do
not edit the generated parts by hand. Change the script and run it:

```sh
python3 tools/gen-d2d1.py
```

On Windows, `wincodec.h` includes `objbase.h` for `IStream`. On the
other systems, it includes `sgfx_objidl.h`, which declares `IStream`,
`ISequentialStream`, `IPersist`, `IPersistStream`, `STATSTG` and the
other COM types that WIC and DirectMusic use.

C programs define `COBJMACROS` before they include `wincodec.h`. In
C++, the classes have the usual form.

## Entry point

| Function | Description |
| --- | --- |
| `SgfxWICCreateImagingFactory` | Makes an imaging factory. Only `IID_IWICImagingFactory` and `IID_IUnknown` are supported. Each call makes a new object. |

The function does not use COM. Do not call `CoInitialize` for it.

### Use as a fallback on Windows

A program can use the system WIC when it is available and use softgfx
when it is not available:

```c
IWICImagingFactory *f = NULL;
if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                            &IID_IWICImagingFactory, (void **)&f)))
  SgfxWICCreateImagingFactory(&IID_IWICImagingFactory, (void **)&f);
```

The Direct2D of softgfx accepts the bitmaps of each WIC. It uses only
`GetSize`, `GetPixelFormat` and `CopyPixels` of a bitmap source.

## Example

```c
IWICImagingFactory *f = NULL;
IWICBitmapDecoder *dec = NULL;
IWICBitmapFrameDecode *frame = NULL;
IWICFormatConverter *conv = NULL;
ID2D1Bitmap *bmp = NULL;

SgfxWICCreateImagingFactory(&IID_IWICImagingFactory, (void **)&f);
IWICImagingFactory_CreateDecoderFromFilename(f, L"logo.png", NULL, GENERIC_READ,
                                             WICDecodeMetadataCacheOnDemand, &dec);
IWICBitmapDecoder_GetFrame(dec, 0, &frame);
IWICImagingFactory_CreateFormatConverter(f, &conv);
IWICFormatConverter_Initialize(conv, (IWICBitmapSource *)frame, &GUID_WICPixelFormat32bppPBGRA,
                               WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom);
ID2D1RenderTarget_CreateBitmapFromWicBitmap(rt, (IWICBitmapSource *)conv, NULL, &bmp);
```

On systems other than Windows, `wchar_t` can have 32 bits. Then `L""`
strings are not `WCHAR` strings. Make the file name in a `WCHAR` array.

## Decoders

### BMP

| Part | Status |
| --- | --- |
| Headers | Core (12 bytes), info (40 bytes), the headers with masks (52 and 56 bytes), OS/2 2.x (64 bytes), V4 (108 bytes) and V5 (124 bytes) |
| 1, 2, 4 and 8 bits | `1bppIndexed`, `2bppIndexed`, `4bppIndexed` and `8bppIndexed`, with the palette of the file |
| RLE8 and RLE4 | `8bppIndexed`. Pixels that the data does not set have the index 0. |
| 16 bits | `16bppBGR555` or `16bppBGR565`. Other masks give `32bppBGR` or `32bppBGRA`. |
| 24 bits | `24bppBGR` |
| 32 bits | `32bppBGR`, or `32bppBGRA` when the header has an alpha mask |
| Row order | From the bottom up (a positive height) and from the top down (a negative height) |
| Resolution | From the pixels for each metre of the header. 0 gives 96 DPI. |
| Not supported | JPEG and PNG data in a BMP, OS/2 Huffman and RLE24 |

### PNG

| Part | Status |
| --- | --- |
| Color types | Gray, RGB, palette, gray with alpha, RGBA |
| Bit depths | 1, 2, 4, 8 and 16 |
| Interlace | None and Adam7 |
| Filters | None, Sub, Up, Average and Paeth |
| Compression | zlib with stored, fixed Huffman and dynamic Huffman blocks |
| Chunks | `IHDR`, `PLTE`, `tRNS`, `pHYs`, `IDAT` and `IEND`. Other chunks are ignored. |
| Check values | The decoder does not examine the CRC and Adler-32 values. |

The PNG decoder gives these pixel formats:

| PNG image | Pixel format |
| --- | --- |
| Palette | `8bppIndexed`. The palette has the alpha of `tRNS`. |
| Gray, 8 bits or less, no `tRNS` | `8bppGray` |
| RGB, 8 bits, no `tRNS` | `24bppBGR` |
| All other images | `32bppBGRA` (16-bit samples keep the high 8 bits) |

## Objects

| Object | Status |
| --- | --- |
| `IWICImagingFactory` | Decoders from a file name, a stream or a file handle (Windows only). `CreateDecoder` for BMP and PNG. Bitmaps, palettes, streams, converters, scalers, clippers and flip rotators. |
| `IWICBitmapDecoder` | One frame. `QueryCapability`, `Initialize`, `GetContainerFormat`, `CopyPalette`, `GetFrameCount` and `GetFrame`. |
| `IWICBitmapFrameDecode` | The pixels, the palette and the resolution of the image. It keeps the decoder alive. |
| `IWICBitmap`, `IWICBitmapLock` | Bitmaps in memory. A lock for write, or many locks for read, at one time. |
| `IWICFormatConverter` | Conversions between the formats in the table below. Indexed formats and gray formats of less than 8 bits are read only. |
| `IWICBitmapScaler` | Nearest neighbor for all formats. The other modes use a tent filter for formats with 8-bit channels. |
| `IWICBitmapClipper` | A rectangle of the source |
| `IWICBitmapFlipRotator` | Rotations of 90, 180 and 270 degrees, then a horizontal or vertical flip |
| `IWICPalette` | The predefined palettes, custom palettes, palettes from a bitmap (the most frequent colors), and copies |
| `IWICStream` | Memory, files, other streams, and regions of other streams |

### Pixel formats

The converter and the bitmaps know these formats:

- `1bppIndexed`, `2bppIndexed`, `4bppIndexed`, `8bppIndexed`
- `BlackWhite`, `2bppGray`, `4bppGray`, `8bppGray`, `16bppGray`
- `16bppBGR555`, `16bppBGR565`, `16bppBGRA5551`
- `24bppBGR`, `24bppRGB`
- `32bppBGR`, `32bppBGRA`, `32bppPBGRA`, `32bppRGB`, `32bppRGBA`, `32bppPRGBA`
- `48bppRGB`, `48bppBGR`
- `64bppRGBA`, `64bppPRGBA`, `64bppBGRA`, `64bppPBGRA`
- `8bppAlpha`

All conversions go through straight blue, green, red and alpha bytes.

## Limits

- No encoders. `CreateEncoder` gives `WINCODEC_ERR_COMPONENTNOTFOUND`.
- No GIF, JPEG, TIFF, ICO or HD Photo decoders.
- No metadata. `GetMetadataQueryReader` gives
  `WINCODEC_ERR_UNSUPPORTEDOPERATION`.
- No component information and no component enumerator.
- No color contexts and no color transforms.
- `CreateBitmapFromHBITMAP` and `CreateBitmapFromHICON` give
  `E_NOTIMPL`.
- The converter does not dither and does not make palettes.
- An image is at most 32768 x 32768 pixels and 1 GiB.
- The objects have no lock. Use each object in one thread at a time.

## Files

| File | Contents |
| --- | --- |
| `src/wic/wicformat.c` | The pixel formats and the conversion of rows |
| `src/wic/wicsource.c` | Bitmaps, frames, locks, the converter, the scaler, the flip rotator and the clipper |
| `src/wic/inflate.c` | The zlib decoder |
| `src/wic/wicpng.c` | The PNG decoder |
| `src/wic/wicbmp.c` | The BMP decoder |
| `src/wic/wicdecode.c` | The decoder object |
| `src/wic/wicfactory.c` | The imaging factory, palettes and streams |
| `src/wic/wicguids.c` | The GUIDs of `wincodec.h` |
| `src/wic/wic_int.h` | The internal declarations |
| `src/wic/wic_thunks_*.h` | The method tables (made by `tools/gen-d2d1.py`) |
