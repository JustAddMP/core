# Multiplayer-first game modules

## Startup

Override `GameModule::AutoHost() const` to return true. An explicit lobby,
address or host request takes priority. Otherwise Core starts a session on
an ephemeral UDP port bound to 127.0.0.1. The host occupies the only slot.
There is no Steam lobby or LAN advertisement for this session.

The menu stays idle so the player can host or join. Either action replaces
the private session. Leaving co-op restores a fresh private session on the
next tick. Each transition discards the previous session's rules and state.
The game module takes a new baseline from the engine. Use `auto_host = 0`
to disable automatic hosting. This setting leaves game matching enabled.

## Add a game

1. Give the module a unique stable `GameInfo::modName` and bump its build on
   incompatible changes. Modules opting into automatic hosting use this name
   for the game ID in all native joins. Scoped Hello uses magic 0x504D414A
   (JAMP) and a game ID of up to 128 bytes immediately after modBuild.
   Legacy sessions retain 0x504F434D (MCOP) and omit the ID. Mixed scopes
   and unequal game IDs are rejected. These checks prevent accidental joins.
2. In `OnSessionStart`, create one rules object and install
   `Session::authorizeApp`. This callback is registered before the session
   starts. Inspect `Session::IsPrivate()` once hosting has begun. Use it for
   game decisions such as applying solo save rules.
3. Validate the route, delivery mode and full payload before updating accepted
   state. Core supplies the sender slot from the connection. The policy runs
   before guest messages reach handlers or other players and before host
   sends. Returning false drops the message. With no policy installed the
   existing routing behaviour is preserved.
4. Use `net::authority::World` on the session thread for slot lifecycle,
   health, exclusive seats and sequenced position samples. Game code owns
   entity keys, movement allowances, exceptions for loading, consequences of
   rejected input and which snapshots a joining player receives. Release state
   on disconnect and clear the rules object at session end.

The [Mafia DE implementation](https://github.com/JustAddMP/MafiaDE)
keeps missions, character models, clothing and vehicle behaviour inside its
own repository. Its host validates accepted updates while the game engine
continues to simulate the world.

## Offline verification

Run `build.cmd`, then `out\net_private.exe` and `out\net_server.exe`. The
first test uses a stub module with Steam disabled. The second uses local UDP
peers to check admission, game separation and filtering before relay.

## Dedicated hosts

Use `net::Dedicated` from `net/dedicated.h` with `NativeConfig("Server")`
to host native UDP players without a retail game installation. Install the
game policy on `session.authorizeApp` before calling `Start(port, mode)`.
Use `Poll()`, apply game decisions and call `session.Flush()` on one thread.
Slot zero belongs to the server. The lobby advertises the chosen mode.
Binding is loopback by default. Enable LAN only on a trusted network.
Run `out/net_dedicated.exe` to check the native handshake and lobby.

Sessions default to four slots. Set `SessionConfig::maxPlayers` before host
creation for up to eight, including the authority. Increase the per-address
limit when testing multiple guests on one machine. Check each game's
slot-indexed data structures before opting in. The generic standalone TCP
worker uses `authority::BasicWorld<16>` independently of the native cap.

The optional `Session::accountPassword` callback requires a registered name
and its session password. Returning an empty string refuses access. Duplicate
logins are refused, including while a reconnect slot is held. Leave this
callback unset to retain normal shared-password behaviour.

Use `net::Discovery` after the session has bound its UDP port. Call
`Open` with the public room metadata and poll it on the session thread.
Loopback and private IPv4 clients may send `JAMP/1?` to UDP 27962. The
reply includes v, game, name, port, capacity, version, mode and players.
Only one process can bind that query port per interface. A bind failure
leaves direct connections available.

[Mafia DE Free Ride](https://github.com/JustAddMP/MafiaDE/tree/main/standalone)
implements the game rules and command handlers. Story sessions still need
an embedded game host. The [server CLI](https://github.com/JustAddMP/server)
can start a native executable and run [SDK](https://github.com/JustAddMP/sdk)
plugins. Its generic TCP developer room uses a separate adapter protocol.
