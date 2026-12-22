# DirectPlay

`libsgfx-dplay.a` implements DirectPlay of DirectX 3 to 7 and the
DirectPlay lobby. The headers are `include/dplay.h` and
`include/dplobby.h`.

The network protocol is the protocol of softgfx. It is not the protocol
of the DirectPlay of Windows. A softgfx program can play only with other
softgfx programs.

## Interfaces

| Interface | Version | Notes |
| --- | --- | --- |
| `IDirectPlay` | DirectX 1 | `DirectPlayCreate` gives it. Refer to [DirectPlay 1](#directplay-1). |
| `IDirectPlay2`, `IDirectPlay2A` | DirectX 3 | Sessions, players, groups and messages |
| `IDirectPlay3`, `IDirectPlay3A` | DirectX 5 | Groups in groups, connections, chat, staging areas |
| `IDirectPlay4`, `IDirectPlay4A` | DirectX 6 | Group owners, `SendEx`, the message queue |
| `IDirectPlayLobby`, `IDirectPlayLobbyA` | DirectX 3 | Addresses. Refer to [The lobby](#the-lobby). |
| `IDirectPlayLobby2`, `IDirectPlayLobby2A` | DirectX 5 | `CreateCompoundAddress` |
| `IDirectPlayLobby3`, `IDirectPlayLobby3A` | DirectX 6 | Declared. The new methods give `DPERR_NOTLOBBIED` or `DP_OK`. |

All the interfaces of one object are one object in memory. In C,
`IDirectPlay2`, `IDirectPlay3` and `IDirectPlay4` are one type. Use only
the methods of the interface that `QueryInterface` gave. The same is
true for the three lobby interfaces.

The A interfaces use ANSI strings. The other interfaces use Unicode
strings. softgfx keeps 8-bit strings: a Unicode character above 255
becomes `?`.

DirectX 7 has no new DirectPlay interfaces. DirectX 8 DirectPlay
(`IDirectPlay8Peer` and the other interfaces) is not in scope.

## Service providers

| Provider | GUID | Systems |
| --- | --- | --- |
| TCP/IP | `DPSPGUID_TCPIP` | Linux and other Unix systems, Mac OS X, Win32, Windows 3.x, DOS |
| Loopback | `DPSPGUID_SGFXLOOPBACK` | All systems |

The TCP/IP provider sends UDP datagrams. It uses BSD sockets, or
Winsock 1.1 on Windows, or a packet driver on DOS. Link Win32 programs
with `-lwsock32`.

On Windows 3.x, `WINSOCK.DLL` comes with the network software of the
computer. softgfx loads the DLL when the provider opens. Thus the
program starts on a computer without the DLL. On such a computer, `Open`
and `EnumSessions` on TCP/IP give an error, and the loopback provider
operates.

- The host receives at the port of the session. The default port is
  47624. Set an other port with `DPAID_INetPort` in the address of
  `InitializeConnection`.
- `EnumSessions` sends its requests to the computer of `DPAID_INet` (a
  name or a dotted address). When the address has no `DPAID_INet`, it
  uses the environment variable `SGFX_DPLAY_HOST`. When that variable is
  not set, it sends the requests to the broadcast address and to
  127.0.0.1.
- softgfx shows no dialog box for the address.

The loopback provider connects all the DirectPlay objects of one
process. The tests and the `dpchat` example use it. A program can also
use it for two or more players on one computer.

### TCP/IP on DOS

DOS has no sockets. On DOS, softgfx has a small IPv4 stack
(`src/dplay/ipnet.c`) on a packet driver. The stack has Ethernet II,
ARP, IPv4, UDP, the ICMP echo reply (`ping`) and a DHCP client.

1. Load the packet driver of the network card before the program. The
   packet driver must use an interrupt from 0x60 to 0x80.
2. Set the address of the computer, or let DHCP set it:
   - `SET SGFX_DPLAY_IP=192.168.1.20/24` sets the address and the
     length of the network mask (24 when there is no `/`).
   - `SET SGFX_DPLAY_GATEWAY=192.168.1.1` sets the gateway.
   - When `SGFX_DPLAY_IP` is not set, the provider gets the address,
     the mask and the gateway from a DHCP server. It waits at most 8
     seconds for the server.
3. `DPAID_INet` and `SGFX_DPLAY_HOST` must be dotted addresses. The
   stack has no DNS client.

The stack gets the address when the provider opens the first time.
When there is no packet driver, or no address, `Open` and `EnumSessions`
on TCP/IP give an error, and the loopback provider operates.

The packet driver calls a small real mode receiver in DOS memory. The
receiver writes each frame into a ring of 16 frames. DirectPlay takes
the frames from the ring when it operates (refer to
[When DirectPlay operates](#when-directplay-operates)). Thus the
program needs no real mode callback of DPMI. At the end of the program,
softgfx releases the packet driver.

## How to play

1. Call `DirectPlayCreate` with NULL, then `QueryInterface` for
   `IID_IDirectPlay4A` (or an other interface).
2. Call `EnumConnections`. Give one of the connections to
   `InitializeConnection`. Or make an address with
   `CreateCompoundAddress` of the lobby. Or give the GUID of a provider
   to `DirectPlayCreate` instead of NULL.
3. The host calls `Open` with `DPOPEN_CREATE`. The other computers call
   `EnumSessions`, and then `Open` with `DPOPEN_JOIN` and the
   `guidInstance` of a session.
4. Each computer calls `CreatePlayer` for its local players.
5. Call `Send` and `Receive` for the messages of the game. Call
   `Receive` until it gives `DPERR_NOMESSAGES`.
6. Call `Close` and `Release`.

## The session

The session is a star. The host is the name server. It gives the IDs
of the players and of the groups, and it keeps the true state of the
session. Each other computer (a client) keeps a copy of the state.

- A client sends each change (for example `CreatePlayer`,
  `AddPlayerToGroup` or `SetPlayerData`) to the host and waits for the
  answer. The host checks the change, applies it, and sends it to all
  the clients. Thus the method returns after the change is in the state
  of the client.
- A message from a client to a player of an other client goes through
  the host.
- Only the computer that made a player or a group can change it or
  destroy it. Only the host can call `SetSessionDesc`.
- The computer that does a change does not receive the system message
  of the change. The other computers receive it.
- When a client leaves, the host destroys the players of the client.
  The groups of the client stay.
- When the host leaves, the clients receive `DPSYS_SESSIONLOST`. softgfx
  does not move the host to an other computer
  (`DPSESSION_MIGRATEHOST` has no effect).
- softgfx has no secure sessions. `SecureOpen` with security or
  credentials gives `DPERR_UNSUPPORTED`. `DPSESSION_SECURESERVER` gives
  `DPERR_UNSUPPORTED`.

A session with a password requires the password in `Open`.
`EnumSessions` shows such a session only with
`DPENUMSESSIONS_PASSWORDREQUIRED`. Without `DPENUMSESSIONS_ALL`, it does
not show full sessions and sessions with `DPSESSION_JOINDISABLED` or
`DPSESSION_NEWPLAYERSDISABLED`.

## Messages

`Receive` gives the oldest message that agrees with its flags. Each
message has one recipient: a local player. A message to a group or to
`DPID_ALLPLAYERS` goes into the queue one time for each local player
that receives it. The sender does not receive its own message.

System messages come from `DPID_SYSMSG`. Each local player receives a
copy. When no player is local, one copy has the recipient 0.
`Receive` writes the `DPMSG_` structure of the message and its strings
and data after it, in one buffer. When the buffer is too small, it gives
`DPERR_BUFFERTOOSMALL` and the size, and keeps the message.

When a message arrives for a player with an event (the `hEvent` of
`CreatePlayer`), softgfx sets the event. Windows 3.x has no events.

| Feature | Operation |
| --- | --- |
| `DPSEND_GUARANTEED` | The message arrives one time, in the order of the guaranteed messages. |
| Messages without `DPSEND_GUARANTEED` | A small message (1200 bytes or less) can be lost. A larger message is guaranteed. |
| Message size | At most 65536 bytes (16384 bytes on Windows 3.x) |
| `SendEx` | The priority and the time limit have no effect. With `DPSEND_ASYNC`, it gives `DPERR_PENDING` and the sender receives `DPSYS_SENDCOMPLETE`. |
| `GetMessageQueue` | The send queue is always empty: softgfx sends at once. |
| `CancelMessage`, `CancelPriority` | No message is left to cancel. |
| `SendChatMessage` | The recipients receive `DPSYS_CHAT`. |
| `StartSession` | The players of the staging area receive `DPSYS_STARTSESSION`. |

## When DirectPlay operates

DirectPlay has no thread on most systems. It receives the datagrams and
sends the acknowledgements:

- in each method of each DirectPlay interface,
- in `SgfxPumpEvents` and in `WaitForVerticalBlank` of DirectDraw,
- in `WaitForSingleObject` (on the systems that are not Windows).

On Win32, a thread also operates each 5 ms. A critical section
protects the state.

Call `Receive` (or an other method) at least each second, or the other
computers think that this computer is gone after 10 seconds.

## The link layer

Each datagram has a header of 12 bytes: `SGDP`, the type, three bytes
0 and the connection ID of the client. A guaranteed message goes in
fragments of at most 1200 bytes. Each fragment has a sequence number.
The receiver gives the fragments to the session in the order of the
sequence numbers, and sends the next number that it expects. The sender
sends a fragment again when no acknowledgement comes in 150 ms. It
doubles this time each time, to a maximum of 2 seconds. At most 32
fragments are without acknowledgement.

A computer sends a keepalive when it sent nothing for one second. A
peer that sends nothing for 10 seconds is gone.

## The lobby

softgfx has no lobby server. The lobby object gives the functions of
DirectPlay addresses:

- `CreateAddress` and `CreateCompoundAddress` write `DPAID_TotalSize`
  first. `CreateAddress` writes `DPAID_ServiceProvider` second.
- `EnumAddress` gives each element, `DPAID_TotalSize` too.
- `EnumAddressTypes` gives `DPAID_INet` and `DPAID_INetPort` for
  TCP/IP.
- `InitializeConnection` reads `DPAID_ServiceProvider`, `DPAID_INet`,
  `DPAID_INetW` and `DPAID_INetPort`. The address must start with
  `DPAID_TotalSize`.

`Connect`, `ConnectEx`, `GetConnectionSettings` and the lobby messages
give `DPERR_NOTLOBBIED`. `RunApplication` gives
`DPERR_UNKNOWNAPPLICATION`. `RegisterApplication` and
`UnregisterApplication` give `DP_OK` and do nothing.

## Players of a remote session

`EnumPlayers`, `EnumGroups`, `EnumGroupPlayers` and
`EnumGroupsInGroup` with `DPENUMPLAYERS_SESSION` give the players and
the groups of a session that `EnumSessions` found. The object must not
be in a session.

- The object asks the host of the session for its list. The list comes
  in parts of one datagram. The object asks for each part again until
  it comes. When a part does not come in 1.5 seconds, the method gives
  `DPERR_TIMEOUT`.
- The instance GUID must be the GUID of a session of the last
  `EnumSessions`. An other GUID gives `DPERR_NOSESSIONS`.
- The request has the password of the last `EnumSessions`. A session
  with a password answers only with the correct password.
- The list does not have hidden groups (`DPGROUP_HIDDEN`).
- Each player and group has the flag `DPENUMPLAYERS_REMOTE`. The
  filters `DPENUMPLAYERS_SPECTATOR`, `DPENUMPLAYERS_SERVERPLAYER` and
  `DPENUMGROUPS_STAGINGAREA` operate. `DPENUMPLAYERS_LOCAL` gives no
  players.

## DirectPlay 1

`IDirectPlay` operates on the same object as the later interfaces. Its
strings are ANSI strings.

| Method | Notes |
| --- | --- |
| `EnumSessions` | `guidSession` of the description is the application GUID. Each session gets a number in `dwSession`. The number stays the same while the object exists. The callback gets no password. |
| `Open` | `DPOPEN_OPENSESSION` joins the session `dwSession`. `DPOPEN_CREATESESSION` makes a session for the application `guidSession`. |
| `EnumPlayers`, `EnumGroups` | The first argument is the `dwSession` of a session for `DPENUMPLAYERS_SESSION` or `DPENUMPLAYERS_PREVIOUS`. Both give the players of that session. |
| `CreatePlayer`, `CreateGroup`, `SetPlayerName` | The friendly name is the short name. The formal name is the long name. `CreatePlayer` reads the event from its pointer. |
| `GetPlayerName` | Each length gives the size of the buffer. After the call, it gives the size of the name with its 0. A buffer that is too small gives `DPERR_BUFFERTOOSMALL`. |
| `GetCaps`, `GetPlayerCaps` | A `DPCAPS` of DirectPlay 1 (7 values) or of a later version |
| `EnableNewPlayers` | The host sets or clears `DPSESSION_NEWPLAYERSDISABLED` |
| `SaveSession` | `DPERR_UNSUPPORTED`. The original also does not do it. |
| The other methods | As the methods of `IDirectPlay2A` |

`Receive` gives the system messages in the form of DirectPlay 1:

| Message | Structure |
| --- | --- |
| `DPSYS_ADDPLAYER` (a new player or group) | `DPMSG_ADDPLAYER`. The names are cut to 19 and 51 characters. |
| `DPSYS_DELETEPLAYER` (a player or group goes) | `DPMSG_DELETEPLAYER` |
| `DPSYS_ADDPLAYERTOGROUP`, `DPSYS_DELETEPLAYERFROMGRP` | `DPMSG_GROUPADD`, `DPMSG_GROUPDELETE` |
| `DPSYS_SESSIONLOST` | `DPMSG_GENERIC` |

`Receive` removes the other system messages, because DirectPlay 1 does
not have them.

## Limits

- On DOS, the IP stack does not fragment IP packets and does not
  assemble fragments. A datagram of DirectPlay fits in one Ethernet
  frame. The stack does not renew the DHCP lease.
- `GetPlayerAddress` gives only `DPAID_TotalSize` and
  `DPAID_ServiceProvider`.
- `CoCreateInstance` with `CLSID_DirectPlay` is not available. Use
  `DirectPlayCreate`.
- The IPX, modem and serial providers are not available.
