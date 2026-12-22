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
| `IDirectSoundCapture` | DirectX 5 | Declared only. `DirectSoundCaptureCreate` gives `DSERR_NODRIVER`. |
| `IKsPropertySet` | DirectX 5 | Declared only. `QueryInterface` gives `E_NOINTERFACE`. |
| `IDirectSound8` | DirectX 8 | `DirectSoundCreate8` gives it. `VerifyCertification` gives `DS_UNCERTIFIED`. |
| `IDirectSoundBuffer8` | DirectX 8 | On a secondary buffer of an `IDirectSound8` object. No effects yet. |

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
playback GUID. The capture GUIDs give `DSERR_NODRIVER`.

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
- `SetFX` needs `DSBCAPS_CTRLFX` and a stopped buffer. softgfx has no
  effects yet: each effect gives `DSFXR_UNKNOWN`, and `SetFX` gives
  `DSERR_FXUNAVAILABLE`. `SetFX` with 0 effects gives `DS_OK`.
- `AcquireResources` needs `DSBCAPS_LOCDEFER`. All the buffers are in
  software.
- `GetObjectInPath` gives `DSERR_OBJECTNOTFOUND`.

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

## Limits

- No capture.
- No effects (`SetFX`).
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
