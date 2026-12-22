# Tests

## Unit tests

`make check` builds the tests with the memory back end and runs them.
No display is necessary.

| Test | Contents |
| --- | --- |
| `tests/core_test.c` | Pixel formats, fills, copies with overlap, color keys, stretches, mirrors, bottom-up bitmaps |
| `tests/ddraw_test.c` | Cooperative levels, display modes, flip chains, palettes, color keys, stretched and mirrored blits, 16-bit modes, DirectX 7 interfaces, `DDSURFACEDESC2`, private data, `GetDC` and `ReleaseDC` |
| `tests/wing_test.c` | Top-down and bottom-up WinG bitmaps, color tables, stretches, the halftone palette and brush, 16-bit bitmaps |
| `tests/dinput_test.c` | DirectInput: the interfaces, the enumeration, the keyboard, the mouse and a joystick of the input core, data formats, the buffer and its overflow, properties, cooperative levels, events |
| `tests/dinput8_test.c` | DirectInput 8: the interfaces, the device types and classes, the item of DirectX 8 with `uAppData`, `DIPROP_APPDATA`, key, mouse and genre semantics, `DIA_APPMAPPED`, `DIA_APPNOMAP`, `DIDBAM_PRESERVE`, the state and the buffer of an action map, the axis range, `EnumDevicesBySemantics` |
| `tests/dsound_test.c` | DirectSound: the enumeration, the capabilities, the mixed values, volume, pan, frequency, the cursors, 8-bit stereo, `Lock` with two parts, the end of a buffer, notifications, duplicates, 3D distance, direction, deferred values, Doppler, cones, the primary format, the write-primary level, the clock device, DirectSound 8 (`IDirectSound8`, `IDirectSoundBuffer8`, `GetDeviceID`, the rules of `DSBCAPS_CTRLFX`), the effects (`SetFX`, `GetObjectInPath`, the parameters, the presets, and the sound of each effect), capture (the enumeration, the formats, one buffer at a time, the cursors, the notifications, the end of a buffer, looping, `Lock`) and full duplex |
| `tests/dmusic_test.c` | DirectMusic: the pitch and gain numbers, the built-in instruments (pitch, pitch wheel, volume, sustain, drums, a sound for each program, the voice limit, GM reset), DLS level 1 and level 2 downloads and their errors, unloads, the buffers, the port (interfaces, capabilities, clocks, parameters, priorities, format, downloads, `PlayBuffer` through DirectSound, statistics), the DLS collections (a level 1 and a level 2 instrument written in the test, `IPersistStream::Load`, the names, the patches, the shared waves, the note ranges, `UnloadInstrument`), the loader (a memory block, a file, the cache, the default collection), the performance (a MIDI file written in the test plays to its end and loops until a stop through the test sound device, the notifications, `SendPMsg`, the times, the master tempo and the master volume) |
| `tests/glide_test.c` | Glide: the board, the window, clears, the clip window, the color mask, triangles, the cull mode, the color formats, the lower left origin, the texture memory, downloads, palettes, the alpha 8 format, mipmaps, a level download, the Z buffer, the W buffer, the depth mask, blends, the alpha test, the chroma key, fog tables, the LFB in 16 and 32 bits, the depth buffer through the LFB, swaps, the front buffer, the state blocks, 3DF files, the gu texture memory manager |
| `tests/dplay_test.c` | DirectPlay: the providers, the interfaces, connections, the lobby addresses, sessions on the loopback provider (also with 20 % lost datagrams) on TCP/IP at 127.0.0.1, and on the IP stack of DOS on a hub in memory (also with 10 % lost frames), the IP stack (addresses, DHCP, ARP, UDP, broadcasts, the gateway), the packet driver interface with a packet driver of the test (DOS only), `EnumSessions` with and without wait, passwords, players, groups, groups in groups, group owners, staging areas, data, names, Unicode names, `Send` and `Receive` with their flags, events, a message of 20000 bytes, the order of guaranteed messages, chat, `SendEx`, the session description, full sessions, a client that leaves, a host that leaves |
| `tests/dvoice_test.c` | DirectPlay Voice: the compression types, `IDirectPlayVoiceTest`, voice sessions of the four types on the loopback provider (a full duplex client on the host and a half duplex client on the other peer), the messages of the players, voice activation, the sound on the test output device, targets, 3D buffers, `Disconnect`, `StopSession`; a client and a server with targets that the server controls, a notify mask and the end of the transport session |
| `tests/dplay8_test.c` | DirectPlay 8: address components, URLs, escapes, user data, copies, `IDirectPlay8AddressIP`, DirectPlay 4 addresses; peer sessions on the loopback provider and on TCP/IP at 127.0.0.1: providers, host, enumeration with query and response data, join with connect and reply data, messages, completions, loopback, kept buffers, groups, player and group information, the application description, contexts, a destroyed peer, a refused join (handler, password, full session), an asynchronous join, `TerminateSession`; a client and a server; the lobby: programs, connections, messages, settings, the status of a session after `RegisterLobby`, the end of a connection |
| `tests/d2d_test.c` | Direct2D: the factory, the matrix functions, fills with and without anti-aliasing, blends, the shapes, dashes, the stroke styles, path geometries and their operations (bounds, hit tests, area, length, `CombineWithGeometry`, `Widen`, `Outline`, `CompareWithGeometry`), transformed geometries, gradients, bitmaps, bitmap brushes, transforms, state blocks, clips, layers, compatible targets, meshes, the window target and the DC target (not on Windows) |
| `tests/dwrite_test.c` | DirectWrite: the factories, a font file and a font face (metrics, glyph indices, glyph metrics, outlines), the system font collection with `SGFX_FONTS`, the font selection and the simulations, text formats, text layouts (line breaks, line metrics, hit tests, the minimum width, no wrap), `DrawText`, `DrawTextLayout` with an underline, and `DrawGlyphRun`. The test makes its own small TrueType font, so it needs no font of the system. On Windows (and in Wine), when GDI has a TrueType family (Tahoma when it is there), the test also finds that family in the system collection and measures text with it. The CI installs `fonts-wine` for this. |
| `tests/wic_test.c` | WIC: BMP files (1, 4, 8, 16, 24 and 32 bits, RLE8, bit fields, an alpha mask, top-down rows, bad files), PNG files (all color types, 1, 2, 8 and 16 bits, all filters, Adam7, `tRNS`, `pHYs`, stored, fixed and dynamic Huffman blocks, bad files), bitmaps and locks, the converter, the scaler, the clipper, the flip rotator, palettes, streams in memory and in files, the factory, and Direct2D bitmaps from WIC sources. The test makes all its images in memory. |
| `tests/d3d_test.c` | Devices, clears, screen vertices, culling, the Z-buffer, flat shading, transforms, lights, textures, color keys, fog, the DirectX 3 interfaces, execute buffers, matrix handles, the status, branches, the DirectX 6 interfaces, flexible vertices, texture stages, stencil, vertex buffers, `ProcessVertices`, the DirectX 7 interfaces, the lights of the device, clip planes, vertex blending, texture transforms, state blocks |
| `tests/d3d8_test.c` | Direct3D 8: the adapter, the formats, the capabilities, the device, clears, draws with FVF codes and with vertex shader declarations of two streams, vertex shaders (a matrix, the colors, a relative address), pixel shaders (`ps_1_1` and `ps_1_4`, with pixel checks), a draw with each shader instruction, vertex buffers, index buffers, the base vertex index, textures and their levels, render target textures, `CopyRects`, state blocks with streams and constants, private data, the reference counts |
| `tests/d3d9_test.c` | Direct3D 9: the adapter, the formats, the capabilities, the device, the swap chain, draws with FVF codes, stream offsets, a negative base vertex index, vertex declarations of two streams, a `vs_1_1` shader with `dcl` instructions, a `ps_1_1` shader, `vs_2_0` and `ps_2_0` shaders (a texture read, a mix with the fixed function pipeline), `vs_3_0` and `ps_3_0` shaders (`rep`, `loop` with `aL`, `if` with a boolean constant, a subroutine, a predicate, `texkill`, `vPos`, the semantics), a pixel shader that reads the samplers 2 and 9, multiple render targets of two formats, `GetDC`, shader constants (float, integer and boolean), sampler states, sRGB reads and writes, `D3DTA_CONSTANT`, automatic mipmaps, the scissor test for draws and clears, the two-sided stencil, the depth bias, queries (occlusion with a pixel count, event, time stamp frequency), render target textures, `GetRenderTargetData`, `ColorFill`, `UpdateSurface`, `StretchRect`, state blocks (`Capture`, `Apply`, all the states), instanced draws, lights, materials, clip planes, private data, Direct3D 9Ex, the reference counts |
| `tests/d3drm_test.c` | Direct3D retained mode: the vector, color and quaternion functions, `QueryInterface` of all versions, names, destroy callbacks, the arrays, the frame tree, transforms, positions, orientations, `LookAt`, motion, move callbacks, mesh builders (`AddFaces`, `AddFacesIndexed`, `AddTriangles`, normals, colors, boxes), faces, meshes and groups, wraps, the rendering into a 16-bit surface (background, lights, ambient light, the frame color, textures, `Changed`), `Transform`, `InverseTransform`, user visuals, shadows (black and with alpha), clipped visuals, a progressive mesh, `Tick`, DirectX files (text, binary and compressed with an other encoder, `Load` from memory and from a file, the load options, texture callbacks, `Save` and a second load in the three formats), animations (position, rotation and scale keys, open and closed, splines, the keys of `IDirect3DRMAnimation2`), animation sets (also from a DirectX file), picking (`Pick` and `RayPick`: the order, the paths, the interpolated values, the boxes, a reference frame, `D3DRMFRAME_PICKENABLE`, progressive meshes, clipped visuals), `Clone` (mesh builders, faces, meshes, frames, materials, clipped visuals, interpolators, textures, viewports, devices), the background depth of a scene, interpolators (keys, `AttachObject`, linear, nearest, open, closed and spline interpolation, nested interpolators, frame, light and material interpolators), progressive meshes (the detail ranges, `SetDetail`, `SetFaceDetail`, `SetVertexDetail`, `CreateMesh`, `Duplicate`, `Clone`) |

Each test writes `PASS name` or `FAIL name`.

## Examples as tests

The examples take a number of frames. They stop after that number and
write `ddplasma: N frames`, `wingdemo: N frames`, `d3dcube: N frames`,
`d3dexec: N frames`, `d3dstage: N frames`, `d3dtnl: N frames`,
`d3d8cube: N frames`, `d3d9cube: N frames`, `rmscene: N frames`,
`diinput: N frames`, `dsplay: N frames`, `grdemo: N frames` or
`d2ddemo: N frames`.
`dpchat` does not show frames: it writes `dpchat: done` at the end.

- `tools/run-dosbox.sh EXE PATTERN ARGS` runs a DOS program in
  DOSBox-X and looks for PATTERN in its output.
- `tools/run-wine.sh EXE PATTERN ARGS` runs a Windows program in Wine
  under Xvfb.

Set `SHOT` to a PNG file to get a screenshot. To send input to the
program, set `AUTOTYPE` for `run-dosbox.sh` (the arguments of the
AUTOTYPE command of DOSBox-X), or `INPUT` for `run-wine.sh` (a
command, for example with `xdotool`).

`diinput` writes `diinput: key 0x1e down` when it receives the key A.
The CI sends the key A to it on X11, in DOSBox-X and in Wine.

`dsplay` writes `dsplay: cursors moved` when the play cursors of its two
buffers moved. Set `SB=1` for `run-dosbox.sh` to give DOSBox-X a Sound
Blaster 16. The CI runs `dsplay` on X11 (no sound card: the clock
device), in DOSBox-X with a Sound Blaster 16, and in Wine.

`grdemo` writes `grdemo: lfb ok` when it reads back the bar that it
wrote through the LFB, and `grdemo: drawn` when the cube is on the
screen. The CI runs it on X11, in DOSBox-X and in Wine (Win32).

`dpchat` with no arguments has a host and a guest in one process, on
the loopback provider. The guest sends chat messages and the host sends
each one back. `dpchat host PORT` and `dpchat join HOST PORT` do the
same in two processes on TCP/IP. The CI runs `dpchat` in one process on
Linux, in DOSBox-X and in Wine (Win16 and Win32), and in two processes
on Linux. In DOSBox-X, the CI also runs `dpchat` on an emulated NE2000
card with the NE2000 packet driver of the Crynwr collection (GNU GPL;
the CI downloads it and checks its SHA-256). DHCP of the slirp network
gives the address. A DOS guest joins a Linux host, and a Linux guest
joins a DOS host. It also runs `dplay_test.exe` of Windows 3.x and of Windows 95 in
Wine, for Winsock. On a computer without Winsock, `dplay_test` does not
do the TCP/IP test.

## CI

`.github/workflows/ci.yml` has these jobs. Each job checks out softgl in
`softgl/` and builds it for its target before it builds softgfx.

| Job | Contents |
| --- | --- |
| `linux` | The unit tests with gcc and clang, 64 and 32 bits, and with the sanitizers. The X11 examples under Xvfb. |
| `macos` | The unit tests on macOS. |
| `dos32` | The DOS build. The unit tests and the examples in DOSBox-X, with screenshots. |
| `win16` | The Win16 and Win32 builds. The examples in Wine, with screenshots. The Direct2D test in Wine (Win32). |
| `macosx` | The Carbon back end and the examples, compiled for Mac OS X 10.4 on PowerPC and Intel. |

### The cache

The jobs keep these items in the Actions cache:

- The `.deb` files of the Ubuntu packages (Wine, DOSBox-X, Xvfb and the
  X11 files). The action `.github/actions/apt-install` restores them
  before `apt-get install` and saves them after it. Thus `apt-get`
  downloads only the packages that changed.
- The Wine prefix (`~/.wine`). `wineboot` then only updates it.

The cache keys change each week, so that the cache follows the package
updates. To start a new cache, change `v1` in the key.
