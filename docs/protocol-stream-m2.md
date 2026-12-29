# Milestone 2 protocol stream / lifecycle qualification
Baseline 1c4498e, independent worktree voxel-protocol-m2. Uses factual Botcraft pin eb8e3da251681eb0486393fd7bdb20c0b713574c for protocol 779 ChunkPos, ClientboundSectionBlocksUpdate and ClientboundRespawn packet fields and packet ordering, independently implemented; existing gameplay wire remains separate.

Implemented bounded max 8 packet decode per SocketSession::pump (pending stream remains queued; direct feed remains unbounded by packet count for controlled standalone test). Added single and multi-block changes with validated signed position and transactionally parsed packet; unload with Z-before-X order, stale/unloaded updates ignored by ClientSession rather than manufacturing partial sections. Existing World erases sections and emits dirty/retire notification. On unsupported keep-data respawn flags fail closed; supported no-keep respawn clears world/player state and accepts new dimension, and configuration restart clears registries and requires a newly established dimension. Other reconfiguration/respawn cases still need genuine server qualification.

Host results with strict C++17 UBSan:
- 3x3 columns, 72 retained sections, 294,912 initial block values, full synthetic TCP stream through actual ClientSession/World/GameplayWire.
- Single and multi-block update, corner unload/reload, entity add/relative movement, held slot and complete component-free inventory snapshots/slot change verified.
- Long loopback benchmark: 200 post-update movement packets received by server, 202 client fixed simulation ticks over 10.10s, 24 section erasures, 132 dirty/retire notifications, final 72 retained sections, 19,032 B peak compact-world estimate on simple synthetic terrain. This is not a full memory benchmark nor physical render timing.
- Malformed multi-update atomically rejected, negative coordinates and normal no-keep respawn/configuration reset callbacks verified, bounded 20-packet drain verified 8+8+4. Existing encrypted visual loopback regression passes.
- ARM protocol (29,431 text B) and client-session (8,846 text B) compile strict; no physical execution.

Reproduction from this checkout:
```
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude source/wire.cpp source/mc_protocol.cpp source/client_session.cpp source/gameplay.cpp source/gameplay_wire.cpp source/world.cpp source/mods.cpp tests/stream_fixture_test.cpp -lz -pthread -o build/stream_fixture_test
python3 tests/mc_fixture_779.py build/stream_fixture_test --stream --long
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude source/wire.cpp source/mc_protocol.cpp tests/protocol_updates_test.cpp -lz -pthread -o build/protocol_updates_test
build/protocol_updates_test
```
Controlled physical workload when explicitly authorized by lead: existing fixture server now accepts `--serve-fixture --visual --stream --stream-ticks 200 --duration 15 --bind <explicit private IPv4> --port <port>`. Never bind public addresses. Ordinary status proof and fixed synthetic identity remain. No actual LAN listen, Mojang server, real-account session or physical test performed. Renderer must retire dirty absent sections. Further entity interpolation, complete inventory component schema, chunk lighting, online session authorization, real-server qualification remain distinct.
