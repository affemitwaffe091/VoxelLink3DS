# VoxelLink3DS protocol 779 checkpoint

## Verified target and source provenance
Mojang's public release announcement identifies Java Edition 26.4.1 (2026-12-17): https://www.minecraft.net/ja-jp/article/minecraft-java-edition-26-4-1 . The PrismarineJS minecraft-data version list independently reports 26.4.1 as protocol 779 and data version 5141; its full 26.4.1 schema path returned HTTP 404, so it was not treated as a full schema oracle. https://github.com/PrismarineJS/minecraft-data/blob/master/data/pc/common/protocolVersions.json.

Factual packet-order/field observations were checked against Botcraft/ProtocolCraft pin eb8e3da251681eb0486393fd7bdb20c0b713574c, AllClientboundPackets.hpp and AllServerboundPackets.hpp preprocessed for PROTOCOL_VERSION=779, the corresponding selected type definitions, NetworkManager.cpp and Chunk.cpp. https://github.com/adepierre/Botcraft/tree/eb8e3da251681eb0486393fd7bdb20c0b713574c . Botcraft is GPLv3; no implementation code or asset copied. The new implementation is independent C++17 using existing project wire helpers, standard POSIX/libctru sockets and installed zlib. Final project license remains owner's decision. Packet indices and field layouts are protocol facts; this is not a full generated schema or a claim of full vanilla interoperability.

## Implemented
- Incremental bounded frame handling (2 MiB maximum body; bounded transport buffers), strict compressed packet accounting and zlib stream termination.
- Explicit user-selected status requests and a local-only controlled test login path. SocketSession connect() is only for status until approved online auth; connect_local() gates local gameplay fixtures.
- Modern 26.4 pending-compression and apply/ack transition, configuration hello with actual VoxelLink3DS brand and empty installed-mod list, registry entry IDs/names and bounded network NBT, known packs empty response when no shared packs are available.
- Dimension height/min-Y from registry, join validation, 26.4 chunk-fluid counts, implicit packed word length, one biome per block, singleton/indirect/direct palettes with y,z,x block state delivery. Block entities and light arrays validated and skipped, not rendered yet.
- Keepalive/ping and chunk-batch reply; explicitly exposed movement, input, teleport-ack and player-loaded wrappers. Other play packets surfaced for future typed handlers. Required server resource pack/transfer/respawn/conduct approval stops rather than pretending acceptance.
- Auth/encryption challenge fails closed; no credentials, no impersonation, no public-server login. Actual encryption key exchange and approved Microsoft session join are future work (coordinated with auth specialist).

## Evidence
Host:
```
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude source/wire.cpp source/mc_protocol.cpp tests/mc_protocol_test.cpp -lz -pthread -o build/mc_protocol_test
python3 tests/mc_fixture_779.py build/mc_protocol_test
```
Result: loopback status, login, option activation, registry, exact negative-coordinate chunk's two sections (8192 IDs), teleport-ack, movement, input and loaded bytes independently checked by Python fixture server. Wrong frame length, truncated response, unsupported auth challenge/options, invalid compression and nonlocal login rejected. Fixture is generated and artificial; not a Mojang/vanilla server or actual Minecraft world.

ARM: compiled source/mc_protocol.cpp with devkitARM C++17, SDK and portlibs headers, existing ARM11 flags, -Werror and disabled RTTI/exceptions; object text 24,393 bytes. Final link needs portlibs include/lib and -lz. No physical test. No Minecraft server JAR or existing EULA file found in project parent at max depth 3; no third-party software terms accepted/changed, no new server downloaded. Full actual 26.4.1 controlled-server qualification and live approved auth remain unresolved.

## Controlled visual fixture extension
The dedicated fixture API requires a completed status response from the exact synthetic marker, bound to the same numeric loopback/RFC1918 IPv4 and port. begin_fixture_login(status) uses one fixed local test identity, and connect_fixture(status) only authorizes the corresponding fixture transport. Ordinary SocketSession::connect remains status-only. This is intentionally not an Internet offline-login mode, and a real encryption/auth challenge still stops. UI must require an explicit user choice of fixture mode.

```
python3 tests/mc_fixture_779.py build/mc_protocol_test --visual
```
Pass: eight sections (32,768 block IDs), neutral floor and pillars at a synthetic spawn, actual TCP teleport confirm, loaded and movement. For later authorized physical testing, the fixture has a separate `--serve-fixture --visual --bind PRIVATE_IPV4 --port PORT --duration SECONDS` option; default bind is loopback, explicit private numeric bind only, one status + one play session. It was not started on LAN. No external servers contacted. Updated ARM object 25,763 text bytes.

## Optional encrypted transport (not approved online authentication)
Wire behavior of protocol 779 cross-checked from the pinned factual reference [AESEncrypter.cpp](https://github.com/adepierre/Botcraft/blob/eb8e3da251681eb0486393fd7bdb20c0b713574c/botcraft/src/Network/AESEncrypter.cpp) and login state packets. The implementation uses standard X25519 ephemeral key agreement, HKDF-SHA256, HMAC-SHA256 transcript integrity and the protocol's AES-CFB8 stream with distinct directions plus 40-character unpadded uppercase base32hex session digest. It does NOT join any account/session service. Auth-required challenge is refused. No private application credentials, no third-party token or key reused. No GPL implementation imported.

Compile-time opt-in `VOXELLINK_TRANSPORT_CRYPTO` must be consistently defined across translation units; ordinary builds leave this feature disabled. ARM uses installed Mbed TLS 2.28.8 and normal PS random bytes; host uses OpenSSL. ARM needs `-lmbedcrypto` and the normal supported PS service for secure randomness when eventually reviewing an enabled CIA; no resource declaration or deployment changed in this checkpoint. The PS/mbedTLS path compiled but has not run on the console. No weak RNG fallback. The host implementation was independently checked with Python cryptography for transcript integrity, derived session hash, bidirectional segmented AES-CFB8, malformed DER and all-zero peer key rejection. Controlled encrypted TCP fixture additionally checks combined pending-compression/encryption activation and coalesced plaintext switch + encrypted packet, registry, exact chunk state and client responses. Standard no-crypto and visual paths still pass.

```
g++ -DVOXELLINK_TRANSPORT_CRYPTO -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude source/mc_crypto779.cpp tests/mc_crypto779_test.cpp -lcrypto -o build/mc_crypto779_test
python3 tests/mc_crypto779_oracle.py build/mc_crypto779_test
g++ -DVOXELLINK_TRANSPORT_CRYPTO -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude source/wire.cpp source/mc_protocol.cpp source/mc_crypto779.cpp tests/mc_protocol_test.cpp -lz -lcrypto -pthread -o build/mc_protocol_crypto_test
python3 tests/mc_fixture_779.py build/mc_protocol_crypto_test --encrypted
python3 tests/mc_fixture_779.py build/mc_protocol_crypto_test --encrypted --visual
```
Both encrypted local TCP fixtures passed; optional ARM protocol object 27,815 text bytes and crypto object 7,837 text bytes. Fixture marker is a bounded test-mode discriminator, not cryptographic server authentication. Fixed fixture profile and server online/secure-chat checks are strict; actual public login requires the separate authorized account provider and current Minecraft service validation. Prior unencrypted fixture path remains default. No LAN listener, real Mojang server, actual account, physical test or public connection performed.
