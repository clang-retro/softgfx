# DirectWrite

`libsgfx-d2d.a` also implements the `IDWriteFactory` API of DirectWrite
1.0 (`dwrite.h`) in software. It has its own TrueType font engine. It
does not use FreeType, GDI or the DirectWrite of the system. The
Direct2D text functions (`DrawText`, `DrawTextLayout` and
`DrawGlyphRun`) use it.

It operates on Windows XP and later, in Wine without a GPU, on DOS and
on the Unix systems of softgfx.

## Headers

| Header | Contents |
| --- | --- |
| `include/dwrite.h` | The interfaces, the enumerations and the structures of DirectWrite 1.0 |
| `include/sgfx_d2d.h` | `SgfxDWriteCreateFactory` |

The header is clean-room. The script `tools/gen-d2d1.py` makes the
interface part of `dwrite.h` and the method tables of `src/d2d/`. Do
not edit the generated parts by hand. Change the script and run it:

```sh
python3 tools/gen-d2d1.py
```

C programs define `COBJMACROS` before they include `dwrite.h`. In C++,
the classes have the usual form. A method of `IDWriteTextLayout` that
has the same name as a method of `IDWriteTextFormat` (for example
`GetFontWeight`) has two forms in C++. In C, the macro of the layout
(`IDWriteTextLayout_GetFontWeight`) takes the text position.

## Entry points

| Function | Description |
| --- | --- |
| `SgfxDWriteCreateFactory` | Makes a factory. Only `IID_IDWriteFactory` is supported. A shared factory is one static object. An isolated factory is a new object. |

On systems other than Windows, the library also gives
`DWriteCreateFactory`. On Windows, it gives only the `Sgfx` name, so
that a program can also load `dwrite.dll`.

### Use as a fallback on Windows

A program can use the system DirectWrite when it is available and use
softgfx when it is not available:

```c
typedef HRESULT(WINAPI *PFN_CREATE)(DWRITE_FACTORY_TYPE, REFIID, IUnknown **);

IDWriteFactory *f = NULL;
HMODULE dll = LoadLibraryA("dwrite.dll");
PFN_CREATE create = dll ? (PFN_CREATE)GetProcAddress(dll, "DWriteCreateFactory") : NULL;
if (!create || FAILED(create(DWRITE_FACTORY_TYPE_SHARED, &IID_IDWriteFactory, (IUnknown **)&f)))
  SgfxDWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, &IID_IDWriteFactory, (IUnknown **)&f);
```

### Mixed objects

The Direct2D render targets of softgfx accept the text objects of a
different DirectWrite (for example `dwrite.dll`). They use only the
public methods of these objects:

- `DrawText` reads a text format of a different DirectWrite through
  its `Get` methods. Then it makes a layout of softgfx.
- `DrawTextLayout` calls the `Draw` method of the layout with a text
  renderer of softgfx. Thus a layout of a different DirectWrite also
  operates.
- `DrawGlyphRun` gets the outlines of a font face of a different
  DirectWrite through `GetGlyphRunOutline`.

## Fonts

The font engine reads TrueType fonts (`.ttf`) and TrueType collections
(`.ttc`). It reads these tables: `head`, `hhea`, `hmtx`, `maxp`,
`cmap`, `loca`, `glyf`, `name`, `OS/2`, `post`, `vhea` and `vmtx`.

| Part | Status |
| --- | --- |
| Character maps | Formats 0, 4, 6, 12 and 13. Symbol fonts (Windows platform, encoding 0) are supported. |
| Glyph outlines | Simple and composite glyphs. Quadratic curves become cubic curves. |
| Hinting | Not supported. The engine ignores the instructions of the font. |
| CFF outlines (`.otf`) | Not supported. `Analyze` gives `DWRITE_FONT_FILE_TYPE_CFF` and "not supported". |
| Font metrics | The ascent and the descent come from the `OS/2` table (`usWinAscent`, `usWinDescent`). The line gap is the part of the `hhea` line height that is more than these values. |
| Simulations | Bold (a second copy of each glyph a small distance to the right, and a larger advance) and oblique (a slant of 20 degrees) |

### The system font collection

`GetSystemFontCollection` reads the fonts in these folders one time:

1. The folders in the environment variable `SGFX_FONTS`. The separator
   is `;` on Windows and DOS, and `:` on the other systems.
2. On Windows: `%WINDIR%\Fonts`.
3. On Windows: the TrueType families that GDI knows and that steps 1
   and 2 did not find. The collection selects the regular, bold,
   italic and bold italic font of each family into a memory DC, and
   `GetFontData` gives the data of the font file. The collection keeps
   this data in memory. Wine keeps its own fonts out of the Fonts
   folder, and Windows 10 can install fonts for one user. This step
   finds these fonts.
4. On DOS: `C:\FONTS`.
5. On the other systems: `/usr/share/fonts`, `/usr/local/share/fonts`,
   the usual X11 font folders, `/Library/Fonts`,
   `/System/Library/Fonts`, and the font folders in the home folder.

The collection reads only the table directory and the `head`, `hhea`,
`maxp`, `name` and `OS/2` tables of each file. It reads the glyphs when
a program uses a font face.

A family name comes from name ID 16 (the typographic family), or from
name ID 1 when name ID 16 is not there. The collection keeps all the
languages of the names.

### Font selection

A text format names a family. When the family is not in the
collection, softgfx uses a family of the system with similar glyphs.
For example, "Arial" can become "Liberation Sans" or "DejaVu Sans", and
"Courier New" can become a monospace font.

In a family, the selection compares the stretch first, then the style,
then the weight. When the program asks for bold (600 or more) and the
font is not bold (less than 500), the font gets the bold simulation.
When the program asks for italic or oblique and the font is normal, the
font gets the oblique simulation.

When the font has no glyph for a character, the layout looks for the
character in a fallback family of the system.

When the system has no fonts (for example DOS without `C:\FONTS`), the
text functions draw nothing. They do not fail.

## Text layout

| Interface | Status |
| --- | --- |
| `IDWriteTextFormat` | Implemented |
| `IDWriteTextLayout` | Implemented, with ranges for the font, the size, underline, strikethrough, drawing effects, inline objects, typography and the locale |
| `IDWriteTypography` | Implemented. The layout keeps the features, but it does not apply them. |
| `IDWriteInlineObject` | Implemented for the objects of the program, and for the ellipsis trimming sign (`CreateEllipsisTrimmingSign`) |
| `IDWriteRenderingParams` | Implemented. The values have no effect on the drawing. |
| `IDWriteNumberSubstitution` | Implemented. The layout does not change digits. |
| `IDWriteFontCollection`, `IDWriteFontFamily`, `IDWriteFont`, `IDWriteFontList`, `IDWriteLocalizedStrings` | Implemented |
| `IDWriteFontFile`, `IDWriteFontFileLoader`, `IDWriteLocalFontFileLoader`, `IDWriteFontFileStream` | Implemented. Custom loaders and custom collections (`CreateCustomFontCollection`) are supported. |
| `IDWriteFontFace` | Implemented, with `GetGlyphRunOutline`, `TryGetFontTable` and the GDI-compatible metrics |
| `IDWriteGdiInterop` | Not supported. `GetGdiInterop` gives `E_NOTIMPL`. |
| `IDWriteTextAnalyzer` | Not supported. `CreateTextAnalyzer` gives `E_NOTIMPL`. |
| `IDWriteGlyphRunAnalysis` | Not supported. `CreateGlyphRunAnalysis` gives `E_NOTIMPL`. |

The layout does these steps:

- Each character (or surrogate pair) is one cluster with one glyph.
- A line can break after white space, after a hyphen and between two
  ideographs. When a word is wider than the line, the line breaks in
  the word.
- The layout supports tabs, all the newline characters, the text
  alignments, the paragraph alignments, uniform line spacing and
  trimming (with or without a trimming sign).
- `CreateGdiCompatibleTextLayout` and the GDI measuring modes round the
  advances to whole pixels.
- The hit-test methods (`HitTestPoint`, `HitTestTextPosition` and
  `HitTestTextRange`) and the metrics methods are implemented.

## Limits

- No shaping: no ligatures, no kerning and no complex scripts (for
  example Arabic or Devanagari).
- No bidirectional text. The layout keeps the reading direction, but
  it puts all characters from left to right.
- Vertical text is not supported.
- No hinting and no ClearType. Text is anti-aliased with gray levels.
  `D2D1_TEXT_ANTIALIAS_MODE_ALIASED` gives text without
  anti-aliasing.
- No CFF fonts and no color fonts.
- The system font collection does not change after the first read.

## Files

| File | Contents |
| --- | --- |
| `src/d2d/ttf.c`, `src/d2d/ttf.h` | The TrueType font engine |
| `src/d2d/dwfont.c` | Font files, the local file loader, file streams, font faces and localized strings |
| `src/d2d/dwcoll.c` | Font collections, families, fonts, font lists, the system collection and the font selection |
| `src/d2d/dwlayout.c` | Text formats, text layouts, typography and the ellipsis trimming sign |
| `src/d2d/dwfactory.c` | The factory, rendering parameters and number substitutions |
| `src/d2d/text.c` | The Direct2D text functions |
| `src/d2d/dw_int.h` | The internal interface of DirectWrite |
| `src/d2d/dwrite_thunks_*.h` | The method tables (made by `tools/gen-d2d1.py`) |
