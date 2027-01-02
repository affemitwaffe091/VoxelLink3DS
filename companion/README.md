# Optional companion, M8 synthetic prototype
This is separate from the independent native client. It cannot reach a game service, arbitrary destination, or Minecraft process. No game installation, account, token or proprietary asset is needed.

## Architecture recommendation
Use an owner-installed, legitimately authenticated Java client instance only if the intended companion use is permitted by Mojang and the participating server. A launcher such as Prism starts/manages instances; it does not itself execute Minecraft gameplay. Prism documents ARM Linux support and Java configuration; its launcher code is GPL-3.0-only, so keep it independent rather than importing its source/branding/API credentials into this MIT project. Existing Linux host is AArch64 with OpenJDK 25.0.5.1; Prism not found on PATH. No client runtime installed or tested here. A full desktop client still needs its normal rendering/runtime prerequisites; a supported vanilla headless or renderer-disabled multiplayer client was not established. Do not equate dedicated Java server's nogui with client support. A client-side mod might instead export already acquired world/entity/inventory state and accept explicit local player input; Fabric 26.4.1 and NeoForge document typed networking hooks but these do not automatically provide a universal offscreen renderer or cross-game relay. Any real mod integration needs version-specific, supported APIs, user opt-in, server permission, account ownership, and authorization for API use. No implementation using a live launcher is present.

References (primary sources, reviewed M8):
* https://prismlauncher.org/wiki/getting-started/installing-java/ and https://www.prismlauncher.org/news/release-5.0/ — Java configuration and ARM support.
* https://github.com/PrismLauncher/PrismLauncher — GPL-3.0-only launcher.
* https://docs.fabricmc.net/develop/networking — Fabric's 26.4.1 networking API, not a headless client guide.
* https://github.com/FabricMC/fabric-api — independent Apache-2.0 API; no imported code.
* https://docs.neoforged.net/docs/networking/payload/ — versioned typed payload and thread handling.
* https://www.minecraft.net/en-us/eula and https://www.minecraft.net/en-us/usage-guidelines — owner must use legitimate assets/account and observe applicable terms.
* https://help.minecraft.net/hc/en-us/articles/16254801392141-New-Java-Edition-Game-Service-API-Review-or-Application-Process — official review reference from prior auth research. Current US page returned navigation only, not a current approval receipt. Existing project application approval is still pending. Using a different launcher or companion does not resolve or authorize our service integration.

## Implemented protocol, scope and qualification
Host-only Python standard library UNIX connected socketpair (no listener/network address), per-session random 32-byte key, mutual nonce challenge and HMAC-SHA256 with separate directional keys; exact typed, sequenced, authenticated frames and bounded reads, socket timeout 2s, no reconnect or credential persistence. No confidentiality claim beyond same-host process isolation, no LAN deployment. Frame body types: world generation/reset, 4096 neutral 16-bit cells section, unload, fixed-point entity, ordinary inventory slot, explicit input, resource digest plus size and one original synthetic RGBA16 tile (digest checked before native delivery), receipt, close. No raw command, executable, mesh upload, Java object, external resource fetch or arbitrary packet forwarding. Synchronous bounded send/receive, no queued unbounded backlog. Malformed/invalid messages rejected, caller closes channel. Native C++ state decoder accepts only validated complete provider payloads (no transport/auth implementation on ARM); 256 sections (2 MiB cell payload), 256 entities, 46 inventory slots, monotonic generation/receipt, one fixed 1,024-byte resource and close clears fixture state. Python verifies resource SHA-256 before forwarding complete frame; native decoder has no separate cryptographic provider. Fixture ranges not modern Minecraft ID limits; real integration must negotiate versioned resource registries. No gameplay or proprietary resource access claim.

Run from repository:
```
mkdir -p build/companion
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined companion/test_state.cpp companion/fixture_state.cpp -o build/companion/test_state
build/companion/test_state
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined companion/consume.cpp companion/fixture_state.cpp -o build/companion/consume
PYTHONDONTWRITEBYTECODE=1 python3 companion/test_neutral.py
PYTHONDONTWRITEBYTECODE=1 python3 companion/neutral.py build/companion/consume
```
Actual authenticated synthetic socketpair plus native host decoder passed (1 section, sample3, item count3, original 16×16 RGBA tile, input receipt tick1, unload/close); approximately 3 ms total including consumer process launch on development host, not a hardware/network or gameplay measurement. Strict host UBSan, truncated section lengths, cap, incorrect pairing secret, invalid direction/schema, forged frame, sequence mismatch, and ARMv6K decoder object build passed. No CIA, physical interaction, server login, game launch, actual companion renderer-off mode, or publication.

Future authorized implementation: negotiate explicit data schema and ownership boundary; authoritative player state remains in the normal authenticated game client. Use standard authenticated encrypted transport with local device consent, independent service eligibility review, no credential forwarding, bounded queues, generation invalidation and user-controlled disconnect. Preserve standalone mode. Do not attempt external multiplayer relay until permitted.

## Integration boundary review
Ordinary app build sources are selected from source/*.cpp, and this entire
prototype lives in companion/. No production symbol, menu, endpoint or
authentication provider is changed. The host prototype is not shipped in
the CIA. A later integration should be opt-in, a separate session backend
exposing the same authoritative World/Gameplay/WorldLighting ownership
boundary, not a bypass of the existing direct ClientSession authorization.
Never mix simultaneous direct-server and companion world owners.
Generation change must clear section/entity/light/biome and pending input
state before consuming new snapshots; a disconnect destroys the session
and the ephemeral pairing key. Reconnect creates a new key and native state,
then obtains fresh authoritative snapshots; it must not replay old actions.
The current fixed fixture has no actual registry sync, dimension identities,
biomes/light, general models, authoritative item components, entity motion
prediction, or real inventory transactions. In particular its 16-bit cells
are only the neutral fixture encoding, not an unrestricted modded-server
state-ID contract; real integration need checked versioned registry and
palette ranges, actual dimension boundaries and format negotiation. Treat
resource bytes as inert local data (verified hash plus bounded format), not
executable scripts. A real network transport requires separately reviewed
standard mutual authentication, encryption, key lifecycle and device consent;
the prototype's MAC over AF_UNIX is not that network implementation.

## M8 follow-up: actual neutral localhost TCP/native receiver
This extends only the synthetic prototype, not the native game executable.
`TcpFixtureClient` accepts an explicitly owned connected `Stream` and vetted
`Crypto`: no endpoint discovery, arbitrary relay, remote commands or game
service. `socket_loopback.cpp` is a host-only test executable that can connect
only to the numeric IPv4 loopback address, validates the connected peer/port,
uses nonblocking sockets with absolute read/write deadlines, and reads one
32-byte ephemeral synthetic pairing key from its private stdin pipe. It
cannot connect to LAN or external destinations. The Python harness owns only
an ephemeral `127.0.0.1` listener, one connection, and random session key.
The key is never written to a file, command line, log or source. Nonces and
separate directional HMAC keys authenticate the established stream. HMAC
provides integrity, not confidentiality; this remains a same-host test, not
an approved LAN/network transport. Any later network integration must use a
reviewed standard encrypted channel, explicit local trust and opt-in pairing,
with the legitimate authorized game client remaining the sole owner of its
account/session. No direct or companion production admission change.

The native client now implements the exact previous VLC1 handshake/framing,
validates sequence and direction-specific exact known sizes before body read,
verifies MAC before decode, checks the resource SHA-256, keeps a fixed 8,213B
frame buffer, monotonic input ticks and no queued writes. No hidden fallback.
Per read/write stage is bounded to 1s (at most three frame read stages); the
loopback socket adapter uses monotonic per-call deadlines, nonblocking I/O
and closes the stream on any failure. Malformed frames, stale generations,
sequence/MAC/digest failures, EOF or timeout clear state and keys. Normal
close keeps only the closed-state receipt, with zero retained sections,
entities, inventory/resource. New pairing resets all session state. Fresh
reconnect requires a new ephemeral key; stale authenticated bytes are
rejected even if their sequence matches the new stream. No secret persistence.
`platform_crypto()` uses OpenSSL on host and ordinary mbedTLS SHA-256/HMAC on
ARM. Random generation is an explicit supplied CSPRNG callback; no weak
fallback. ARM compile proves the portable frame and crypto objects, NOT SOC
transport, random provider, device pairing/TLS, CIA, or any physical test.

Reproduce the neutral localhost tests (no Minecraft process/account):
```
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -Iinclude companion/socket_loopback.cpp companion/tcp_client.cpp companion/fixture_crypto.cpp companion/fixture_state.cpp companion/common_view.cpp source/world.cpp source/gameplay.cpp -lcrypto -o build/companion/tcp-client
PYTHONDONTWRITEBYTECODE=1 python3 companion/test_tcp.py build/companion/tcp-client
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -fsanitize=undefined -Iinclude companion/test_socket_backpressure.cpp companion/tcp_client.cpp companion/fixture_crypto.cpp companion/fixture_state.cpp companion/common_view.cpp source/world.cpp source/gameplay.cpp -lcrypto -o build/companion/test-socket-backpressure
build/companion/test-socket-backpressure
```
Actual localhost TCP native consumer passed fragmented authenticated sections,
entity update (100,200,300→101,202,303), inventory 3→2, validated RGBA tile,
input receipt tick1, generation reset and subsequent inventory1, terminal
zero resource ownership, fresh session reconnect, rejected replay of previous
session's authenticated frame, stale generation and cleared state, invalid
4GiB advertised length (rejected before allocation), partial-read timeout,
wrong digest. Actual TCP writer with non-draining peer refused within 100ms
configured deadline; no unsent input queue. Prior socketpair regression passed.
The ordinary client is unchanged; future integration must use separate
approved session ownership and World/Gameplay/WorldLighting adapters only
once versioned real registries and authorization exist. This does not authorize
Minecraft game-service use or solve pending Mojang approval.

## Common application view adapter
`CommonView` owns an independent real `mc::World` (8MiB budget, 256
sections) and `mc::Gameplay`, exposed only by const accessors. No existing
direct-session object can be supplied, and no emitter, player readiness,
container authority or real input authorization is installed. `CommonMaps`
requires explicit neutral block/item/entity registry mapping; unknown values
fail closed instead of treating numeric fixture IDs as game IDs. Fixed-point
fixture entity coordinates are explicitly milliblocks. Inventory tracks
observed-known slots separately (unknown is not empty). Snapshot projection
is transactional, bounded and clears on malformed/unmapped/stale generation
or transport termination; stale other-session/sequence does not mutate.
Fresh monotonically increasing local ownership ID required on reconnect.
The current snapshot implementation intentionally rebuilds bounded views;
real integration needs efficient delta handoff, versioned registry and light/
biome ownership, resource/render fences, and secure approved transport.
The native loopback test now actually projects decoded frame state through
these common application classes: block3 maps103, entity2 maps17 and x
0.100→0.101, inventory1 maps65 count3→2, generation reset and item2 maps66
count1, then all common state empties on close. Targeted strict UBSan
state/snapshot regression verifies unknown mapping and stale owner refusal;
ARMv6K adapter object compiles. This is not a real gameplay connection.
