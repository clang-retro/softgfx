# DirectPlay 8

softgfx has the DirectPlay 8 interfaces of DirectX 8 and DirectX 9:
addresses, peer-to-peer sessions, client and server sessions, and the
lobby. The headers are `dplay8.h`, `dpaddr.h` and `dplobby8.h`. Link with `libsgfx-dplay.a`, as
for DirectPlay 4. Refer to [directplay.md](directplay.md) for the
service providers and the network engine.

## Interfaces

| Interface | Made with | Notes |
| --- | --- | --- |
| `IDirectPlay8Address` | `DirectPlay8AddressCreate` | All methods |
| `IDirectPlay8AddressIP` | `QueryInterface` of an address | IPv4 only |
| `IDirectPlay8Peer` | `DirectPlay8Create(&IID_IDirectPlay8Peer, ...)` | All methods |
| `IDirectPlay8Client` | `DirectPlay8Create(&IID_IDirectPlay8Client, ...)` | All methods |
| `IDirectPlay8Server` | `DirectPlay8Create(&IID_IDirectPlay8Server, ...)` | All methods |
| `IDirectPlay8ThreadPool` | `DirectPlay8Create(&IID_IDirectPlay8ThreadPool, ...)` | `DoWork` gives the messages. |
| `IDirectPlay8LobbyClient` | `DirectPlay8LobbyCreate(&IID_IDirectPlay8LobbyClient, ...)` | In the same process only. Refer to [Lobby](#lobby). |
| `IDirectPlay8LobbiedApplication` | `DirectPlay8LobbyCreate(&IID_IDirectPlay8LobbiedApplication, ...)` | In the same process only |

`DirectPlay8Create` takes the interface ID, not the class ID. Each
object has one interface: a peer gives `E_NOINTERFACE` for
`IID_IDirectPlay8Client`. `DirectPlay8Create` also makes an address for
`IID_IDirectPlay8Address` and `IID_IDirectPlay8AddressIP`.

## Addresses

An address is a list of components and a block of user data. Each
component has a name, a type (`DPNA_DATATYPE_`) and a value. An ANSI
string becomes a Unicode string. The provider is the GUID component
`provider` and the device is the GUID component `device`.

The URL form is `x-directplay:/name=value;name=value#userdata`:

- A GUID value is `%7BXXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX%7D`.
- A DWORD value is a decimal number.
- Other characters that are not safe in a URL are `%XX`.
- `provider=IP` is the TCP/IP provider.

`BuildFromURLW` and `BuildFromURLA` find the type of each value from its
text: a GUID, then a number, then a string. `IsEqual` compares the URLs.
`BuildFromDirectPlay4Address` reads the provider, `DPAID_INet`,
`DPAID_INetW` and `DPAID_INetPort`.

## Service providers

| DirectPlay 8 provider | Engine provider |
| --- | --- |
| `CLSID_DP8SP_TCPIP` | `DPSPGUID_TCPIP` (UDP) |
| `CLSID_DP8SP_SGFXLOOPBACK` | `DPSPGUID_SGFXLOOPBACK` (in one process) |

The IPX, modem and serial providers are not available. Each provider
has one device, with the GUID of the provider. The `port` component of
the device address of `Host` is the port of the session. The `hostname`
and `port` components of the host address of `EnumHosts` and `Connect`
select the host. With no host name, the TCP/IP provider uses a
broadcast.

## Messages

The message handler receives the `DPN_MSGID_` messages at these times:

- during each call to a DirectPlay 8 method,
- while the program waits in softgfx,
- in `IDirectPlay8ThreadPool::DoWork`,
- on Win32, also on the network thread.

Only one message of an object goes to its handler at a time. A handler
can call DirectPlay 8 methods, except `Close` and `Release`.

| Message | Peer | Client | Server |
| --- | --- | --- | --- |
| `CREATE_PLAYER`, `DESTROY_PLAYER` | Yes | No | Yes |
| `CREATE_GROUP`, `DESTROY_GROUP`, `ADD_PLAYER_TO_GROUP`, `REMOVE_PLAYER_FROM_GROUP`, `GROUP_INFO` | Yes | No | Yes |
| `PEER_INFO` | Yes | No | No |
| `CLIENT_INFO` | No | No | Yes |
| `SERVER_INFO` | No | Yes | No |
| `INDICATE_CONNECT`, `INDICATED_CONNECT_ABORTED`, `ENUM_HOSTS_QUERY` | Host | No | Yes |
| `ENUM_HOSTS_RESPONSE`, `CONNECT_COMPLETE` | Yes | Yes | No |
| `RECEIVE`, `SEND_COMPLETE`, `ASYNC_OP_COMPLETE`, `RETURN_BUFFER`, `APPLICATION_DESC`, `TERMINATE_SESSION` | Yes | Yes | Yes |

The local player of a peer receives `CREATE_PLAYER` before
`CONNECT_COMPLETE`. A peer that joins also receives `CREATE_PLAYER`,
`CREATE_GROUP` and `ADD_PLAYER_TO_GROUP` for the players, groups and
members of the session. `Close` gives `DESTROY_PLAYER` and
`DESTROY_GROUP` for each player and group before it returns.

When the handler gives `DPNSUCCESS_PENDING` for `RECEIVE`, the program
keeps the buffer until `ReturnBuffer`. The reply data of
`INDICATE_CONNECT` and the response data of `ENUM_HOSTS_QUERY` come back
in `RETURN_BUFFER`.

## Operations

- An operation without its `_SYNC` flag ends before the method returns.
  The method gives `DPNSUCCESS_PENDING` and a handle. The completion
  message comes later, from the next pump.
- `Connect` waits for the host in each mode. With `DPNCONNECT_SYNC`, the
  messages of the connection (with `CONNECT_COMPLETE`) go to the handler
  before `Connect` returns.
- `EnumHosts` with `DPNENUMHOSTS_SYNC` gives the responses while it
  waits. Without the flag, the enumeration continues on each pump until
  its last retry and its timeout. A count of `INFINITE` continues until
  `CancelAsyncOperation`.
- `SendTo` gives a message to the local player when the target is the
  local player, all the players or a group of the local player, unless
  `DPNSEND_NOLOOPBACK` is set. `DPNSEND_GUARANTEED` uses the reliable
  messages of the engine. A message is at most 64 KiB (16 KiB on
  Windows 3.x).
- `SEND_COMPLETE` comes when the engine has the message in its queue.
- `DestroyPeer` and `DestroyClient` end the session of the player:
  `TERMINATE_SESSION` with `DPNERR_HOSTTERMINATEDSESSION`. The other
  players receive `DESTROY_PLAYER` with
  `DPNDESTROYPLAYERREASON_HOSTDESTROYEDPLAYER`.
- A group with `DPNGROUP_AUTODESTRUCT` is destroyed when the player that
  made it leaves.

## How it operates

A DirectPlay 8 object holds a session object of the DirectPlay 4
engine. The engine does the network work, and the DirectPlay 8 object
changes the system messages of the engine into `DPN_MSGID_` messages.
The engine has these extensions for DirectPlay 8:

- The host gives each join request to the object. `INDICATE_CONNECT`
  accepts or refuses it, with reply data.
- The host gives each enumeration request to the object.
  `ENUM_HOSTS_QUERY` answers it, with response data.
- The session description has the application data.
- A destroyed player has a reason, and a lost session tells if the host
  closed it.
- DirectPlay 8 rules let each peer change a group, and let the host
  destroy each player.

The engine keeps the strings of DirectPlay 8 in UTF-8, so Unicode names
come back unchanged.

## Lobby

A lobby client starts a game, gives it the settings of the session and
receives the status of the session. The game is a lobbied application.
softgfx does not start programs. The lobby client and the lobbied
application must be in the same process.

1. The game calls `Initialize` of `IDirectPlay8LobbiedApplication`. The
   connection handle is 0, because no lobby started the program.
2. The game calls `RegisterProgram`. The list of the programs is in
   the memory of the process. The last program that an object
   registered is the program of that object.
3. The game calls `SetAppAvailable(TRUE)`.
4. The lobby client calls `ConnectApplication` with the GUID of the
   program. The game receives `DPL_MSGID_CONNECT` before the call
   returns. The game can set `pvConnectionContext`. The game is then
   not available, unless it set `DPLAVAILABLE_ALLOWMULTIPLECONNECT`.
5. The two sides use `Send`, `GetConnectionSettings` and
   `SetConnectionSettings`. Each message goes to the handler of the
   other side before the call returns.
6. The game calls `RegisterLobby(handle, lobby, DPNLOBBY_REGISTER)` on
   its peer, client or server. The object then sends the status of the
   session to the lobby client:

| Event | Status |
| --- | --- |
| `Host` succeeds | `DPLSESSION_CONNECTED` |
| `Host` fails | `DPLSESSION_COULDNOTCONNECT` |
| `DPN_MSGID_CONNECT_COMPLETE` with success | `DPLSESSION_CONNECTED` |
| `DPN_MSGID_CONNECT_COMPLETE` with an error | `DPLSESSION_COULDNOTCONNECT` |
| `DPN_MSGID_TERMINATE_SESSION` | `DPLSESSION_TERMINATED` |
| `Close` in a session | `DPLSESSION_DISCONNECTED` |

7. `ReleaseApplication` or `Close` ends the connection. The other side
   receives `DPL_MSGID_DISCONNECT`.

`GetConnectionSettings` writes one block: the structure, the strings,
the data and the address pointers. The addresses are copies. The caller
must release them.

`ConnectApplication` gives these errors:

| Error | Cause |
| --- | --- |
| `DPNERR_CANTLAUNCHAPPLICATION` | The program is registered, but no object of it is available, or `DPLCONNECT_LAUNCHNEW` is set. |
| `DPNERR_INVALIDAPPLICATION` | The program is not registered and no object of it is available. |

## Cost

A peer sent 20000 messages of 64 bytes to the host on the loopback
provider, in one process (gcc -O2, one core of a server):

| Messages | Messages each second |
| --- | --- |
| Not guaranteed | about 975000 |
| `DPNSEND_GUARANTEED` | about 700000 |

The cost is the engine of DirectPlay 4 and one copy of each message.

## Limits

- The host connects to each peer, and the peers connect only to the
  host. The host forwards the messages between the peers.
  `GetPeerAddress` gives the address of a player only on the host, and
  of the host on a peer.
- No host migration: when the host leaves, the session ends
  (`DPNSESSION_MIGRATE_HOST` has no effect).
- The data of `TerminateSession`, `DestroyPeer` and `DestroyClient`
  goes only to the local handler.
- No security (`DPN_SECURITY_DESC` is ignored) and no signed sessions.
- No NAT traversal and no DPNSVR: `DPNSESSION_NODPNSVR` has no effect.
- The lobby works only in one process. softgfx does not start
  programs, and the list of the programs is not kept after the process
  stops. `DPL_PROGRAM_DESC` keeps only the GUID and the name.
- `ConnectApplication` ignores its time-out. Lobby messages are not
  queued: they go to the handler during the call.
- No `DPLSESSION_HOSTMIGRATED` status, because there is no host
  migration.
- DirectPlay Voice is a separate library. Refer to
  [directplayvoice.md](directplayvoice.md).
- `GetConnectionInfo` gives only the round trip time.
- `GetLocalHostAddresses` gives one address: the provider and the port.
- A DirectPlay 4 program cannot join a DirectPlay 8 session.

## Headers

The GUIDs of `dplay8.h`, `dpaddr.h` and `dplobby8.h` come from the published API
reference. No vendor header was available to check them.
