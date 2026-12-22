# DirectPlay Voice

softgfx has DirectPlay Voice of DirectX 8 and DirectX 9: voice
communication in a DirectPlay 8 session. The header is `dvoice.h`. Link
with `libsgfx-dvoice.a`, `libsgfx-dplay.a`, `libsgfx-dsound.a` and
`libsgfx.a` (the make variable `DVOICE_LINK`). The library is built
when `DPLAY=1` and `DSOUND=1`.

## Interfaces

| Interface | Made with | Notes |
| --- | --- | --- |
| `IDirectPlayVoiceClient` | `DirectPlayVoiceCreate(&IID_IDirectPlayVoiceClient, ...)` | All methods |
| `IDirectPlayVoiceServer` | `DirectPlayVoiceCreate(&IID_IDirectPlayVoiceServer, ...)` | All methods |
| `IDirectPlayVoiceTest` | `DirectPlayVoiceCreate(&IID_IDirectPlayVoiceTest, ...)` | Opens the devices and gives the result. No setup wizard. |

softgfx has no COM registry. `DirectPlayVoiceCreate` takes the interface
ID. The class IDs are in `dvoice.h` for programs that compare them.

## How to use it

1. Make a DirectPlay 8 session (`IDirectPlay8Peer`, or
   `IDirectPlay8Server` and `IDirectPlay8Client`).
2. On the host: make the voice server, call `Initialize` with the
   transport of the host, then `StartSession`.
3. On each player (the host too): make a voice client, call
   `Initialize` with its transport, then `Connect`.
4. Call `Disconnect` and `StopSession`, then `Release`, before you close
   the transport.

The voice objects keep a reference to the transport. The engine pumps
them: on Win32 the network thread does it every 5 ms; on the other
systems a call of DirectPlay or `IDirectPlay8ThreadPool::DoWork` does
it. The message handler of a voice object receives its messages from
the same pump.

## Sessions

| Session type | What the server does |
| --- | --- |
| `DVSESSIONTYPE_PEER` | Nothing with speech. Each client sends its frames to its targets. Only with `IDirectPlay8Peer`. |
| `DVSESSIONTYPE_FORWARDING` | Sends each frame to the clients that the speaker targets. |
| `DVSESSIONTYPE_MIXING` | Mixes the speakers that each client hears into one stream, every 40 ms. The stream comes from `DVID_SERVERPLAYER`. |
| `DVSESSIONTYPE_ECHO` | Sends each frame back to its speaker. |

The server tells each new client about all the voice players
(`DVMSGID_CREATEVOICEPLAYER`, with `DVPLAYERCAPS_LOCAL` for the client
itself) and tells the other clients about the new client. With
`DVSESSION_SERVERCONTROLTARGET`, only the server sets the targets of a
client (`IDirectPlayVoiceServer::SetTransmitTargets`); the client
receives `DVMSGID_SETTARGETS`.

A target is a player, a group or `DVID_ALLPLAYERS`. The targets of a new
client are `DVID_ALLPLAYERS`. With no targets, the client sends
nothing.

## Sound

The voice format is 8 kHz, 16-bit, mono, in frames of 40 ms.

- **Recording.** The client opens a DirectSoundCapture buffer of one
  second. Without an input device, or with `DVSOUNDCONFIG_HALFDUPLEX`,
  the client is half duplex: it only listens.
- **Voice activation.** A frame is voice when its peak level is more
  than the threshold: `dwThreshold` with
  `DVCLIENTCONFIG_MANUALVOICEACTIVATED`, otherwise 10 (of 99). The
  client sends for 400 ms after the last voice frame.
  `DVMSGID_RECORDSTART` and `DVMSGID_RECORDSTOP` tell the handler.
- **Playback.** The frames of each player go into a queue of 8 frames.
  A queue plays when it has 2 frames, or 1 frame that waited 40 ms. The
  client mixes the queues into a looping buffer of one second, 160 ms
  ahead of the play position. A player stops speaking
  (`DVMSGID_PLAYERVOICESTOP`) 200 ms after its last frame.
- **3D buffers.** `Create3DSoundBuffer` gives a player a buffer of its
  own with `DSBCAPS_CTRL3D`. A buffer of the program must have the voice
  format and one second of sound.
- **Levels.** With `dwNotifyPeriod` (20 ms or more), the handler
  receives `DVMSGID_INPUTLEVEL`, `DVMSGID_OUTPUTLEVEL` and
  `DVMSGID_PLAYEROUTPUTLEVEL`.

When the client makes the DirectSound object, it sets
`DSSCL_PRIORITY` with `hwndAppWindow`.

## Codecs

| Compression type | Coder | Bits each second |
| --- | --- | --- |
| `DPVCTGUID_NONE` | 16-bit PCM | 128000 |
| `DPVCTGUID_ADPCM` | 4-bit IMA ADPCM | 32800 |
| `DPVCTGUID_SC03` (`DPVCTGUID_DEFAULT`), `DPVCTGUID_SC06`, `DPVCTGUID_VR12`, `DPVCTGUID_GSM`, `DPVCTGUID_TRUESPEECH` | 4-bit IMA ADPCM | 32800 |

Each ADPCM frame holds its first sample and its step index. Thus a lost
frame does not change the frames after it.

## Transport

Voice messages travel on a voice channel of the session engine
(`DP_M_VOICE`), not as DirectPlay 8 data. The message handler of the
transport does not receive them. Control messages are guaranteed;
speech is not. The host forwards the speech of peer sessions without
acknowledgement. The first byte of a voice message is its type; bit 7
set sends it to the server. The voice client and the voice server of
the host use the same player: a message from a player to itself goes
into its own queue. The wire format is a format of softgfx. Refer to
`src/dvoice/dvoice_int.h`.

## Cost

The ADPCM coder encodes a frame in about 3.6 µs and decodes it in about
1.6 µs (one core of the build computer, `-O2`), with a signal-to-noise
ratio of about 31 dB on a test tone. A frame is 40 ms of sound.

## Limits

- No host migration of the voice session (`DVMSGID_HOSTMIGRATED` is not
  sent). When the host leaves, the clients receive
  `DVMSGID_SESSIONLOST`.
- The SC03, SC06, VR12, GSM and TrueSpeech compression types use the
  ADPCM coder. A program that sends these frames to another
  implementation cannot interoperate.
- The wire format is not the format of other implementations: all the
  players must use softgfx.
- No automatic gain control: `DVCLIENTCONFIG_AUTORECORDVOLUME` and
  `lRecordVolume` have no effect. `DVCLIENTCONFIG_ECHOSUPPRESSION` has
  no effect.
- The buffer quality and the buffer aggressiveness are kept, but the
  queue sizes do not change.
- `Create3DSoundBuffer` with `DVID_REMAINING` gives
  `DVERR_NOTSUPPORTED`.
- `GetSoundDeviceConfig` gives interface pointers without a new
  reference.
- `IDirectPlayVoiceTest::CheckAudioSetup` shows no wizard and keeps no
  results.
- Focus messages (`DVMSGID_LOSTFOCUS`, `DVMSGID_GAINFOCUS`) and
  `DVMSGID_LOCALHOSTSETUP` are not sent.

## Headers

The GUIDs and the constant values of `dvoice.h` come from the published
API reference and the documented DirectX 8 and DirectX 9 interfaces. No
vendor header was available to check them.
