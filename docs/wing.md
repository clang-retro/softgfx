# WinG

`libsgfx-wing.a` implements the WinG 1.0 API of `wing.h`.

## Functions

| Function | Status |
| --- | --- |
| `WinGCreateDC` | Implemented |
| `WinGRecommendDIBFormat` | Implemented. It gives 8 bits and top-down rows. |
| `WinGCreateBitmap` | Implemented for 8, 16, 24 and 32 bits, top-down and bottom-up, `BI_RGB` and `BI_BITFIELDS` |
| `WinGGetDIBPointer` | Implemented |
| `WinGGetDIBColorTable`, `WinGSetDIBColorTable` | Implemented |
| `WinGCreateHalftonePalette` | Implemented |
| `WinGCreateHalftoneBrush` | Implemented, with the three dither types |
| `WinGBitBlt`, `WinGStretchBlt` | Implemented. The destination is a window DC or a WinG DC. |

## The halftone palette

The halftone palette of softgfx has these entries:

| Entries | Colors |
| --- | --- |
| 0 to 9 | The first 10 static colors of the Windows display |
| 10 to 225 | A 6 x 6 x 6 color cube: index = 10 + 36 r + 6 g + b, with r, g and b from 0 to 5 |
| 226 to 245 | 20 grays |
| 246 to 255 | The last 10 static colors of the Windows display |

The halftone brush dithers a color with the colors of the cube.

## The GDI subset

On systems other than Windows, `sgfx_win.h` declares a small GDI:

- `GetDC` and `ReleaseDC` for a softgfx window.
- `CreateCompatibleDC`, `DeleteDC`, `SelectObject` and `DeleteObject`.
- `CreatePalette`, `GetPaletteEntries`, `SetPaletteEntries`,
  `SelectPalette` and `RealizePalette`. The display uses the color
  table of each bitmap, so a palette does not change the display.
- `PatBlt` with `PATCOPY`, `BLACKNESS` and `WHITENESS` on a WinG DC.

## Limits

- On Windows, the GDI functions (for example `TextOut` and `PatBlt`)
  do not draw into a WinG bitmap. They draw into a 1 x 1 bitmap that
  holds the handle. Write the pixels through the pointer.
- On Windows, softgfx frees the pixels of a deleted WinG bitmap when the
  program makes its next WinG bitmap.
- On Win16, a WinG bitmap is at most 64 KiB, and only 8 and 24 bits
  show without a change of format.

## Linking on Win16

The import list of the clang-retro toolchain for Win16
(`lib/win16/windows.lnk`) has the functions of `WING.DLL`. The linker
uses an import before it searches a library. Thus, if you link
`libsgfx-wing.a` as a library, the program calls `WING.DLL` and not
softgfx.

Link the objects of softgfx WinG directly (`src/wing/wing.o` and
`src/wing/wing_gdi.o`), as the `wingdemo` rule of the `Makefile` does.
To make sure, look for the module name `WING` in the program:

```sh
strings wingdemo.exe | grep -x WING
```

This command must find nothing.
