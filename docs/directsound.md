# DirectSound

`libsgfx-dsound.a` implements DirectSound of DirectX 3, 5, 7 and 8. The
header is `include/dsound.h`. The library is a software mixer. It plays
the sound through the sound device of each back end.

## Interfaces

| Interface | Version | Notes |
| --- | --- | --- |
| `IDirectSound` | DirectX 3 | `DirectSoundCreate` gives it. |
| `IDirectSoundBuffer` | DirectX 3 | The primary buffer and the secondary buffers. |
| `IDirectSound3DListener` | DirectX 3 | On a primary buffer with `DSBCAPS_CTRL3D`. |
| `IDirectSound3DBuffer` | DirectX 3 | On a secondary buffer with `DSBCAPS_CTRL3D`. |
| `IDirectSoundNotify` | DirectX 5 | On a secondary buffer. |
| `IDirectSoundCapture` | DirectX 5 | `DirectSoundCaptureCreate` gives it. Refer to [Capture](#capture). |
| `IDirectSoundCaptureBuffer` | DirectX 5 | From `CreateCaptureBuffer`. Also `IDirectSoundNotify`. |
| `IDirectSoundCaptureBuffer8` | DirectX 8 | On a capture buffer. There are no capture effects. |
| `IDirectSoundFullDuplex` | DirectX 8 | `DirectSoundFullDuplexCreate` gives it. |
| `IKsPropertySet` | DirectX 5 | Declared only. `QueryInterface` gives `E_NOINTERFACE`. |
| `IDirectSound8` | DirectX 8 | `DirectSoundCreate8` gives it. `VerifyCertification` gives `DS_UNCERTIFIED`. |
| `IDirectSoundBuffer8` | DirectX 8 | On a secondary buffer of an `IDirectSound8` object. |
| `IDirectSoundFXGargle` to `IDirectSoundFXWavesReverb` | DirectX 8 | The nine standard effects, from `GetObjectInPath`. |

All the interfaces of one buffer are one object in memory.
`DSBUFFERDESC` can have the size of DirectX 3 (`DSBUFFERDESC1`) or of
DirectX 7 (with `guid3DAlgorithm`). softgfx has one 3D algorithm for
all the values of `guid3DAlgorithm`.

## How to play a sound

1. Call `DirectSoundCreate` with NULL.
2. Call `SetCooperativeLevel`. `Play` gives `DSERR_PRIOLEVELNEEDED`
   before this call.
3. Call `CreateSoundBuffer` with a PCM format (8 or 16 bits, 1 or 2
   channels, 100 Hz to 100000 Hz).
4. Call `Lock`, write the samples, and call `Unlock`.
5. Call `Play`. With `DSBPLAY_LOOPING`, the buffer plays again and
   again.

## DirectSound 8

`DirectSoundCreate8` accepts NULL, `DSDEVID_DefaultPlayback`,
`DSDEVID_DefaultVoicePlayback` and the device GUID of
`DirectSoundEnumerate`. `GetDeviceID` gives the device GUID of a
playback GUID, and the capture device GUID of a capture GUID.

An object of `DirectSoundCreate8` also gives `IDirectSound`. Its
secondary buffers give `IDirectSoundBuffer8`. An object of
`DirectSoundCreate` does not give `IDirectSound8`, and its buffers do
not give `IDirectSoundBuffer8`.

A program can give an `IDirectSoundBuffer8` pointer where an
`IDirectSoundBuffer` pointer is necessary, for example to
`DuplicateSoundBuffer`.

The rules of DirectSound 8:

- A 3D buffer (`DSBCAPS_CTRL3D`) is mono. A stereo 3D buffer gives
  `DSERR_INVALIDPARAM`.
- `DSBCAPS_CTRLFX` is only for the secondary buffers of
  `IDirectSound8`. The buffer has `DSBSIZE_FX_MIN` (150) milliseconds
  of sound or more, else `DSERR_BUFFERTOOSMALL`. A buffer with
  `DSBCAPS_CTRLFX` has no duplicates.
- `SetFX` needs `DSBCAPS_CTRLFX` and a stopped buffer. Refer to
  [Effects](#effects).
- `AcquireResources` needs `DSBCAPS_LOCDEFER`. All the buffers and all
  the effects are in software.

## Effects

`SetFX` sets the effects of a buffer, in order. Each call replaces all
the effects. `SetFX` with 0 effects removes all of them.

| Class | Interface | What it does |
|---|---|---|
| `GUID_DSFX_STANDARD_GARGLE` | `IDirectSoundFXGargle` | Multiplies the sound by a triangle or a square wave. |
| `GUID_DSFX_STANDARD_CHORUS` | `IDirectSoundFXChorus` | Mixes the sound with a copy at a delay that changes. |
| `GUID_DSFX_STANDARD_FLANGER` | `IDirectSoundFXFlanger` | The same as the chorus, with shorter delays. |
| `GUID_DSFX_STANDARD_ECHO` | `IDirectSoundFXEcho` | Repeats the sound after a delay on each side. |
| `GUID_DSFX_STANDARD_DISTORTION` | `IDirectSoundFXDistortion` | A low-pass filter, a soft clip curve and a band-pass filter. |
| `GUID_DSFX_STANDARD_COMPRESSOR` | `IDirectSoundFXCompressor` | Lowers the gain of loud sound above a threshold. |
| `GUID_DSFX_STANDARD_PARAMEQ` | `IDirectSoundFXParamEq` | A peak filter at a center frequency. |
| `GUID_DSFX_STANDARD_I3DL2REVERB` | `IDirectSoundFXI3DL2Reverb` | A room reverb with the I3DL2 parameters and 30 environments. |
| `GUID_DSFX_WAVES_REVERB` | `IDirectSoundFXWavesReverb` | A music reverb with four parameters. |

The results of `SetFX`:

- Each effect gives `DSFXR_LOCSOFTWARE`.
- An unknown class gives `DSFXR_UNKNOWN`. `DSFX_LOCHARDWARE` gives
  `DSFXR_FAILED`. Then `SetFX` gives `DSERR_FXUNAVAILABLE`, and the
  buffer has no effects.
- When there is no memory for an effect, `SetFX` gives
  `DSERR_OUTOFMEMORY`, and the buffer has no effects.

`GetObjectInPath(class, index, iid)` gives effect `index` of the
class. With `GUID_All_Objects`, it counts all the effects. An effect
gives `IUnknown` and its own interface. An effect that the program
holds stays until its last `Release`, also after `SetFX` removes it.

Each effect starts with its default parameters. `SetAllParameters`
gives `E_INVALIDARG` when a value is out of its range. The ranges are
the `DSFX*_MIN` and `DSFX*_MAX` values of `dsound.h`.
`IDirectSoundFXI3DL2Reverb` also has `SetPreset` (the
`DSFX_I3DL2_ENVIRONMENT_PRESET_` values) and `SetQuality` (0 to 3: 3
to 6 comb filters for each side).

### How the effects operate

The mixer changes the rate of the buffer to the rate of the device.
Then the effects process the sound in order. Then the mixer applies
the volume, the pan and the 3D gains. Thus the effects operate at the
rate of the device, and a change of the frequency of the buffer does
not change the delays of the effects.

The output of the effects is limited to 16-bit values. The effects use
float values and do not use the math library.

The two reverbs use the same reverb: early reflections from a delay
line, 3 to 6 comb filters with a low-pass filter in each, and two
all-pass filters, for each side. The decay time sets the feedback of
each comb filter. The high frequency ratio sets its low-pass filter.
The Waves reverb has no early reflections.

The effects are written for softgfx from the published parameter
descriptions. The sound is not the same as the sound of other
implementations.

A check against a vendor `dsound.h` found the same 18 effect GUIDs,
115 range values, 38 preset values, preset orders and names. The check
compared only SHA-256 hashes. It did not copy a value or a line from
that header. softgfx also has the macros
`IDirectSoundFXI3DL2Reverb_SetQuality` and
`IDirectSoundFXI3DL2Reverb_GetQuality`, which that header does not
have.

### Cost

One effect on one buffer at 44100 Hz stereo uses this part of one
core of a current x86-64 processor (`gcc -O2`):

| Effect | Part of one core |
|---|---|
| Gargle | 0.02% |
| Echo | 0.04% |
| Parametric equalizer | 0.05% |
| Distortion | 0.06% |
| Compressor | 0.11% |
| Chorus | 0.20% |
| Flanger | 0.22% |
| Waves reverb | 0.23% |
| I3DL2 reverb (quality 3) | 0.27% |

The echo keeps 2 seconds of sound for each side (about 700 KiB at
44100 Hz). On Win16 a block of memory is at most 64 KiB, thus the echo
and the reverbs give `DSERR_OUTOFMEMORY` there.

## The mixer

The mixer adds all the playing secondary buffers into the device. It
reads each buffer at its frequency and uses linear interpolation
between two frames. Then it applies the volume, the pan and the 3D
values of the buffer, and the volume and the pan of the primary buffer.

- 16-bit samples are signed and in the byte order of the machine. 8-bit
  samples are unsigned.
- The mixer keeps 100 ms of sound in the queue of the device.
- The device plays only while a buffer plays, or while the program
  plays the primary buffer.
- The default format of the primary buffer is 22050 Hz, 16 bits,
  stereo. `SetFormat` on the primary buffer needs `DSSCL_PRIORITY` or a
  higher level. When the device does not support the format, the mixer
  changes the sound to the format of the device.
- With `DSSCL_WRITEPRIMARY`, the program writes the primary buffer and
  the mixer plays only the primary buffer. The primary buffer has 0.25
  second of sound.

## When the mixer operates

DirectSound has no thread on most systems. The mixer operates:

- in each method of each DirectSound interface,
- in `SgfxPumpEvents` and in `WaitForVerticalBlank` of DirectDraw,
- in `WaitForSingleObject` (on the systems that are not Windows).

On Win32, a thread also operates the mixer each 10 ms, because a
program can wait in a function of Win32. A critical section protects
the state of DirectSound.

A program must call one of these functions at least each 100 ms, or the
device plays silence.

## Cursors

The write cursor is the position of the mixer in the buffer. The play
cursor is the write cursor less the frames in the queue of the device.
Write new data after the write cursor. Data that you write between the
play cursor and the write cursor is not heard until the next loop.

## Controls

| Control | Flag | Range |
| --- | --- | --- |
| Volume | `DSBCAPS_CTRLVOLUME` | -10000 to 0 (1/100 dB). -600 is half. |
| Pan | `DSBCAPS_CTRLPAN` | -10000 (left) to 10000 (right) |
| Frequency | `DSBCAPS_CTRLFREQUENCY` | 100 to 100000, or 0 for the rate of the format |
| 3D | `DSBCAPS_CTRL3D` | Refer to "3D sound" |

A method of a control that the buffer does not have gives
`DSERR_CONTROLUNAVAIL`. A primary buffer can have the volume and the
pan, but not the frequency.

## 3D sound

The listener and each 3D buffer have the values of DirectX:
positions, velocities, the orientation of the listener, the distance
factor, the rolloff factor, the Doppler factor, the minimum and the
maximum distances, the cones and the mode. With `DS3D_DEFERRED`, a
value changes at `CommitDeferredSettings`. A `Get` method gives the
last value that was set.

The mixer calculates three values for each 3D buffer:

- **Gain.** (minimum distance / distance) to the power of the rolloff
  factor. Nearer than the minimum distance, the gain is 1. Farther than
  the maximum distance, the gain does not change (or it is 0 with
  `DSBCAPS_MUTE3DATMAXDISTANCE`). Outside the outside cone angle, the
  gain also has the cone outside volume. Between the two cones, the
  gain changes linearly.
- **Pan.** The direction of the sound to the right of the listener. A
  sound at the right of the listener is 0.2 of the gain in the left
  channel.
- **Doppler.** The frequency changes with the velocities along the line
  from the listener to the sound. The speed of sound is 343.3 m/s,
  divided by the distance factor. The factor is between 0.25 and 4.

A 3D buffer is mixed as mono. A stereo 3D buffer is changed to mono.
`DS3DMODE_DISABLE` stops the 3D calculation, and then the pan of the
buffer applies.

## Notifications

`IDirectSoundNotify::SetNotificationPositions` sets events that the
mixer signals when the play cursor passes an offset. `DSBPN_OFFSETSTOP`
is signaled when the buffer stops. The buffer must be stopped when you
set the positions. On the systems that are not Windows, `sgfx_win.h`
declares the event functions. Win16 has no events: the buffer keeps
the positions, but it does not signal them.

## Sound devices

| Back end | Device | Notes |
| --- | --- | --- |
| `x11` | ALSA, else OSS | ALSA comes from `libasound.so.2` through `dlopen` (Linux only). OSS is `/dev/dsp`. |
| `gdi` | `waveOut` | 16 blocks of 512 frames. Win16 and Win32. |
| `dos` | Sound Blaster | From the `BLASTER` variable. Refer to "DOS". |
| `carbon` | Sound Manager | A sound channel with `bufferCmd` and `callBackCmd`. 8 blocks of 1024 frames. |
| `memory` | A test device | It keeps the frames for the tests. |

When the back end has no device, DirectSound uses a clock device: the
frames go away at the speed of the clock. The play cursors move, but
there is no sound. `DirectSoundEnumerate` gives the primary device
(NULL GUID) and the softgfx device. The description of the softgfx
device has the name of the device.

The environment variable `SGFX_SOUND` selects the device of the `x11`
back end: `alsa`, `oss` or `none`. Set `SGFX_SOUND_DEBUG` to see the
messages of ALSA.

## DOS

The `BLASTER` variable gives the port (`A`), the IRQ (`I`), the 8-bit
DMA channel (`D`) and the 16-bit DMA channel (`H`).

- A Sound Blaster 16 (DSP version 4) plays 16-bit stereo or mono at
  5000 Hz to 44100 Hz through the 16-bit DMA channel.
- A Sound Blaster 2.0 or Pro (DSP version 2 or 3) plays 8-bit mono at
  4000 Hz to 22050 Hz through the 8-bit DMA channel.
- A Sound Blaster 1.x has no auto-initialize mode: there is no device.

The DMA buffer is a ring of 16 KiB in conventional memory. The card
plays the ring again and again. softgfx reads the DMA count register
to find the play position, and writes silence over the played part. A
small interrupt handler acknowledges the interrupt of the card. At the
end of the program, softgfx stops the card and removes the handler.

## Capture

DirectSoundCapture records sound from the input device of the back end.

1. Call `DirectSoundCaptureCreate` (or `DirectSoundCaptureCreate8`) with
   NULL, `DSDEVID_DefaultCapture`, `DSDEVID_DefaultVoiceCapture` or the
   GUID of `DirectSoundCaptureEnumerate`.
2. Call `CreateCaptureBuffer` with a PCM format (8 or 16 bits, 1 or 2
   channels). `DSCBUFFERDESC` can have the size of DirectX 5
   (`DSCBUFFERDESC1`) or of DirectX 8. A description with effects gives
   `DSERR_FXUNAVAILABLE`.
3. Call `Start`. With `DSCBSTART_LOOPING`, the buffer records again at
   its start when it is full. Without it, the buffer stops when it is
   full.
4. Call `GetCurrentPosition`, then `Lock` and `Unlock` to read the
   frames.

The input device records from the call of `Start`. Each DirectSound
call copies the recorded frames into the buffer, so the capture cursor
and the read cursor are the same. The notifications of the buffer
signal their events when the capture cursor passes them, and the stop
positions when the buffer stops.

There is one input device, so there is one capture buffer at a time. A
second capture buffer gives `DSERR_ALLOCATED`. The device opens with
the format of the buffer; when the device cannot record that format,
`CreateCaptureBuffer` gives `DSERR_BADFORMAT`. On Windows the wave
mapper converts the format.

`DirectSoundFullDuplexCreate` makes a capture buffer and a sound buffer
(`IDirectSoundBuffer8`) with one call.

## Limits

- One capture buffer at a time, PCM only. No capture effects (acoustic
  echo cancellation and noise suppression).
- Capture needs an input device: waveIn on Windows (Win16 and Win32)
  and the test device of the memory back end. DOS, X11 and Mac OS have
  no input device: `DirectSoundCaptureCreate` gives `DSERR_NODRIVER`.
- No effects in hardware.
- No hardware buffers. `DSBCAPS_LOCHARDWARE` gives `DSERR_INVALIDCALL`.
- The mixer always makes stereo. `SetSpeakerConfig` keeps the value
  only.
- Win16: a buffer is at most 64 KiB.
- The device rate is 4000 Hz to 48000 Hz.

## The example

`examples/dsplay.c` plays a tone in a 3D buffer that goes around the
listener in 4 seconds, and a melody that it writes into a streaming
buffer in front of the play cursor. The window shows the path of the
tone and the play cursor of each buffer. It writes
`dsplay: device "..."` and, when the play cursors of the two buffers
moved, `dsplay: cursors moved`. The CI runs it on X11 (with the clock
device), in DOSBox-X with a Sound Blaster 16, and in Wine.
