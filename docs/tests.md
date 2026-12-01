# Tests

## Unit tests

`make check` builds the tests with the memory back end and runs them.
No display is necessary.

| Test | Contents |
| --- | --- |
| `tests/core_test.c` | Pixel formats, fills, copies with overlap, color keys, stretches, mirrors, bottom-up bitmaps |
| `tests/ddraw_test.c` | Cooperative levels, display modes, flip chains, palettes, color keys, stretched and mirrored blits, 16-bit modes |
| `tests/wing_test.c` | Top-down and bottom-up WinG bitmaps, color tables, stretches, the halftone palette and brush, 16-bit bitmaps |

Each test writes `PASS name` or `FAIL name`.

## Examples as tests

The examples take a number of frames. They stop after that number and
write `ddplasma: N frames` or `wingdemo: N frames`.

- `tools/run-dosbox.sh EXE PATTERN ARGS` runs a DOS program in
  DOSBox-X and looks for PATTERN in its output.
- `tools/run-wine.sh EXE PATTERN ARGS` runs a Windows program in Wine
  under Xvfb.

Set `SHOT` to a PNG file to get a screenshot.

## CI

`.github/workflows/ci.yml` has these jobs:

| Job | Contents |
| --- | --- |
| `linux` | The unit tests with gcc and clang, 64 and 32 bits, and with the sanitizers. The X11 examples under Xvfb. |
| `macos` | The unit tests on macOS. |
| `dos32` | The DOS build. The unit tests and the examples in DOSBox-X, with screenshots. |
| `win16` | The Win16 and Win32 builds. The examples in Wine, with screenshots. |
| `macosx` | The Carbon back end and the examples, compiled for Mac OS X 10.4 on PowerPC and Intel. |
