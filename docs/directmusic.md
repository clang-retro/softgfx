# DirectMusic

`libsgfx-dmusic.a` implements the core layer of DirectMusic of DirectX 6,
7 and 8: the ports, the buffers, the clocks, the DLS collections and the
downloads of DLS instruments. The headers are `include/dmusicc.h`, `include/dmusbuff.h`,
`include/dmdls.h`, `include/dls1.h`, `include/dls2.h` and
`include/dmerror.h`. The library has a software synthesizer. It plays
the music through DirectSound, so a program also links
`libsgfx-dsound.a`.

## Interfaces

| Interface | Version | Notes |
| --- | --- | --- |
| `IDirectMusic` | DirectX 6 | A separate table of methods on the same object. |
| `IDirectMusic2`, `IDirectMusic8` | DirectX 6.1, 8 | One table of methods. |
| `IDirectMusicPort` | DirectX 6 | The software synthesizer. |
| `IDirectMusicPortDownload` | DirectX 6 | On the port. |
| `IDirectMusicDownload` | DirectX 6 | From `AllocateBuffer`. |
| `IDirectMusicCollection` | DirectX 6 | A DLS file (level 1 or level 2). Also `IPersistStream`. |
| `IDirectMusicInstrument` | DirectX 6 | From `GetInstrument`. |
| `IDirectMusicDownloadedInstrument` | DirectX 6 | From `DownloadInstrument`. |
| `IDirectMusicBuffer` | DirectX 6 | From `CreateMusicBuffer`. |
| `IReferenceClock` | DirectX 6 | The master clock and the latency clock. |

## How to create the object

softgfx has no COM registry and no `CoCreateInstance`. Use
`SgfxDirectMusicCreate`:

    IDirectMusic8 *dm;
    SgfxDirectMusicCreate(&CLSID_DirectMusic, &IID_IDirectMusic8,
                          (void **)&dm);

`CLSID_DirectMusicCollection` gives an empty collection. The function
gives `CLASS_E_CLASSNOTAVAILABLE` for other classes.

## How to play notes

1. Call `SetDirectSound` with a DirectSound object, or with NULL. With
   NULL, the port makes its own DirectSound object.
2. Call `CreatePort` with `GUID_NULL` or with the GUID that
   `GetDefaultPort` gives.
3. Call `Activate` with TRUE.
4. Call `CreateMusicBuffer`, then `PackStructured` for each MIDI
   message. Set the time of each message from the latency clock
   (`GetLatencyClock`) or later.
5. Call `PlayBuffer`.

## The port

- The synthesizer has 1 to 256 voices (default 32) and 1 to 64 channel
  groups. The rate is 8000 to 48000 Hz (default 22050). `CreatePort`
  gives `S_FALSE` when it changes a parameter.
- The port writes 16-bit stereo samples into a DirectSound buffer of
  500 ms. It writes before each mix of DirectSound, 140 ms ahead.
- The latency clock is the time of the next sample that the port
  writes. A message with an earlier time plays at once.
- When the clock of the sound device and the master clock are more than
  100 ms apart, the port sets the time of the samples again.
- `GetRunningStats` gives the voices, the peak level and the lost notes.

## The synthesizer

- The pitch, the volume and the pan follow the DLS level 1 and level 2
  articulation: two envelopes, two LFOs, the key and velocity
  connections, the pitch wheel, the modulation wheel and the controllers
  7, 10, 11 and 64.
- The controls change each 32 samples, with linear ramps of the gain.
- All the calculations use integers. The wave samples have linear
  interpolation.
- The synthesizer accepts the GM reset and the GS reset messages.
- When all the voices are used, a new note stops the voice with the
  lowest priority. The lost notes count these.

## The downloads

`IDirectMusicPortDownload` accepts DLS instruments (level 1 and level 2)
and PCM waves (8 or 16 bits, one channel). Filters, reverb and chorus
connections of DLS level 2 have no effect. An ID that is downloaded
again gives `DMUS_E_ALREADY_DOWNLOADED`. `Unload` stops the voices that
use the instrument or the wave.

## The collections

1. Call `SgfxDirectMusicCreate` with `CLSID_DirectMusicCollection`.
2. Get `IPersistStream` and call `Load` with a stream on a DLS file.
   The collection reads the whole file and keeps a copy.
3. Call `GetInstrument` with a patch, or `EnumInstrument` to find the
   patches and the names.
4. Call `SetPatch` on the instrument to play it with a different patch.
5. Call `DownloadInstrument` on the port. Note ranges limit the regions
   (and thus the waves) that go to the port.

The collection converts the instrument to a DLS level 2 download and
each wave to a wave download. A port downloads each wave of a
collection one time: the instruments that use it share it. The port
unloads the wave when the last of these instruments unloads.

The release of the last reference to a downloaded instrument does not
unload it. Call `UnloadInstrument`. A downloaded instrument does not
need its collection: release the collection when you want.

`IPersistStream::Save` and `GetSizeMax` give `E_NOTIMPL`.

## The built-in instruments

softgfx does not use `gm.dls` from Microsoft, and it does not include
it. The synthesizer makes its own General MIDI set when the port
starts:

- 128 melodic programs in 16 families. Each program has a wave of one
  cycle for each of 4 key ranges, made from harmonics. Higher ranges
  have fewer harmonics, so the sound has no aliasing.
- A drum kit on channel 10 for the GM keys 35 to 81. The drum sounds
  are noise and swept sine waves.

A downloaded instrument with the same bank and program replaces the
built-in instrument.

## Cost

The synthesizer mixes a voice for each sample. Measured on one x86-64
core with gcc -O2 and a sustained note on each voice:

| Rate | Voices | Time of one core |
| --- | --- | --- |
| 22050 Hz | 32 | 0.4% |
| 22050 Hz | 64 | 0.9% |
| 44100 Hz | 32 | 0.8% |
| 44100 Hz | 64 | 1.6% |

The time increases linearly with the rate and the number of voices.

## Limits

- No reverb, no chorus and no DLS level 2 filter.
- No `IDirectMusicPort8`, no waves on the port and no audio paths.
- The loader and the performance layer (`dmusici.h`) are part 2 of
  milestone 14. Until then, load a collection through `IPersistStream`.
- The clocks have no `AdvisePeriodic` or `AdviseTime`.
- No `IKsControl` and no GS sysex messages for the drum parts.
- There is one port: the software synthesizer. There are no MIDI input
  or output ports.
