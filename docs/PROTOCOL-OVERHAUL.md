# Networking overhaul — exact 26.4 adapter

## Version-specific handshake, shared wire/data ABI

Official Minecraft 26.4 server metadata identifies protocol 778/world version
5136; 26.4.1 identifies protocol 779/world version 5141. Both declare
resource pack 104.0 and data pack 129.0. The official manifest and 26.4 server
artifact (SHA-1 61082a6d523bb729ae1e775a0c3c74bdee576c27) were used locally
under the existing owner-authorized development workflow. No game code,
assets, or server JAR are incorporated or redistributed.

The installed JDK25 and existing official 26.4.1 libraries were reused:
version metadata lists identical library coordinates. Actual independent
26.4 server data reports generated using net.minecraft.data.Main --reports
match the previously generated 26.4.1 reports byte for byte:

* packets.json: 299c0c398becf1978978e3a4d8a364a0a6fd01809d44e08cc67788b5214cd321
* blocks.json: 0d77188e52156b52e77e90d706071add8d1873a6f3af673f73535eca1629f2c4
* registries.json: de18f1950162ddd3546d9d0e1b6adf9160b471f70773b196a3a632c7ed88c8d3

All 97 registries and 1,311 block definitions match. Independent local
binary comparison found identical login (23), configuration (14), chat
(125), paletted-container (8), and entity-data serializer (4) classes.
251 game packet classes are identical; only ServerboundSetGameRulePacket
and its Entry helper differ, neither implemented/advertised. This is
factual protocol compatibility evidence, not copied implementation.

A supported adapter selects its own handshake number; the shared 779
wire/data ABI is explicit. Unknown protocols are refused. Status probe
selection is bound to the exact endpoint and explicit version requests
cannot contradict its advertised protocol. The 778 adapter does not
rewrite 779 packet payloads or pretend unsupported game-rule writes.
Resource versions remain distinct; the exact matched registry ABI
supports sharing prepared native factual tables. Original resources
remain owner-provided/private.

Host qualification uses independent TCP neutral encrypted, authenticate=true
fixtures with synthetic identities, packet framing, key exchange, secure
join receipt, configuration, registries, chunks and server-observed
movement/teleport/ready. The 778 fixture checks actual 778 handshake selected
from its own status response and refuses an explicitly contradictory 779
selection. Both adapters passed; devkitARM objects compiled. This is
not proof of live account admission to 26.4: capability records whether
native authenticated gameplay has been separately qualified.

    python3 tests/mc_fixture_779.py build/host/online_client_session --neutral-online --encrypted
    python3 tests/mc_fixture_779.py build/host/online_client_session --neutral-online --encrypted --protocol-778

The normal 779 authenticated path is preserved. No new account or
login credentials, proprietary resources, or private QA data are exported.

### 26.4 / protocol 778 genuine native qualification (v79)
- Immutable integrated source 7abd114; exact remaster79/178 MiB CXI SHA-256 `61df9c47fcd2cdf2653fc8c6dd127e59816224688824b550613100cdb337fafa`.
- Ordinary Azahar application, approved existing account recovered after normal title restart, no new sign-in or credential transfer; isolated owner-controlled official 26.4 server bound loopback, online-mode=true, enforce-secure-profile=true, whitelist enabled.
- Status 26.4, 26 ms. Corrected runtime-protocol integrity transcript and HKDF (80a5ac5): authenticated entity admission and actual join, no signature mismatch, live world rendered and HUD PLAY confirmed.
- Ordinary keyboard typed `/me proof`, accepted by server at 19:45:49 local; no signature validation failure. Earlier independent RSA oracle verified the signed command bytes; this run established actual server acceptance.
- A natural mob attack killed the local test player; actual native death screen displayed, touch Respawn returned to PLAY. Touch movement independently confirmed server position displaced 5.125 blocks. Normal disconnect left zero players.
- Isolated server stopped normally; temporary test profile removed through ordinary UI, active profile readback retained original local server. No public admission attempted. Physical console off/not tested.
- 778 adapter native-live-qualified now true. Other versions remain partial until their exact wire/data semantics and native admission are qualified.
- Public MC-Complex status/pong previously observed only. Operator published rules prohibit sharing account, automation and unapproved advantages (https://www.mc-complex.com/forums/vanilla/wiki-page/69/complex-gaming-rules-and-allowed-mods-2026/). Agent-run authenticated lobby automation intentionally not attempted; owner manual/operator-authorized test pending.

### 26.4.1 / protocol 779 native Unicode signed command (v83)
- Immutable integrated checkpoint 7b54c59, exact installed ordinary CXI SHA-256 499888672bba50b396e497970646e2c20314f79ac6b50d42ed4f989d4d2cb9da. Existing approved account recovered normally; not logged in by copying account data.
- Real owner-local vanilla normal online authentication and enforced secure profile joined 21:17:20 local. Native on-screen accent keyboard entered `/me Grüß dich`; server independently accepted the exact Unicode action at 21:18:16 without observed signature rejection. Native play continued; normal disconnect 21:19:02, server list zero.
- Neutral RSA oracle separately verifies unnormalized exact original UTF-8 bytes and UTF-16 limits; actual native test confirms legitimate signed command acceptance. No physical or public server qualification.

### Additional data and transport coverage
- Host and ARM tested the cancellable credential-free DNS/TCP adoption, exact endpoint/generation, session-only bounded cookies, explicit transfer and conduct permission, actual recipe UI packets, sign editing, held written-book opening, maps, death and rotation, cooldown and potion color observation, exact literal book/name hashes, boat/vehicle changes, world-clock/last-death state, and bounded block destruction. Most of these are host/neutral packet acceptance only unless separately noted.
- Actual v83 native rich component-bearing written-book Quick roundtrip verified by separate gameplay acceptance, server receipts retained. Structural observation of known-length nested components preserves unknown hashes rather than pretending exact prediction. Exact lodestone target and known CRC, legitimate protruding block-hit coordinates (actual outline up to 1.5 relative), ARM compiled and host tested.
- 26.3/777 and 1.21.11/774 remain partial, despite factual mapping, legacy encryption and neutral TCP world/movement tests; no public playable claim. Private exact owner-local 777 qualification candidate preparation is separate, not distributable.

## 1.21.1 / protocol 767 and native Fabric work (January 1)
- Factual registry and packet IDs are normalized separately. The official
  1.21.1 map contains all 26,684 Vanilla block states, 1,060 blocks and
  1,333 items; explicitly unsupported legacy aggregate/unknown codecs remain
  rejected. Neutral encrypted TCP tests qualified the older RSA exchange,
  signed session digest, configuration, terrain, teleports, movement and
  raw default/damage stack transactions. These are not live world evidence.
- Private exact candidate `aecb3c5` (CXI SHA-256
  `73ac5250faf15d1c2eee5198657ea82cb875f4e1d053d7d332d4fe025b34d628`)
  compiled ARM and verified 178 MiB. On the existing authorized Azahar
  profile, a separate official 1.21.1 local server with online-mode=true,
  enforce-secure-profile=true and whitelist enabled confirmed genuine
  session identity and admitted a player at 22:34:24; the native client
  correctly disconnected at 22:34:25 with invalid chunk. No world ready.
- Identified one genuine old lighting difference from four actual official
  chunk STREAM_CODEC outputs: 767 uses length-prefixed BE64 bitset words,
  unlike modern byte-array masks. Production neutral encrypted replay
  accepted four columns/96 sections/22 nonempty lighting planes.
- Corrected private `07b4627` (CXI
  `cb77313395417c84ead153b41b9061fc06de0c16e8c3fd343ee56861a54cff68`)
  compiled with the lighting fix. A single explicit ordinary retry admitted
  at 22:46:03 then still failed chunk at 22:46:05. Separate owner-local
  fixtures and original account state were restored; no same-build retry.
- A broader official encoder oracle from 81 matching-seed real loaded chunks
  identified the second precise cause: the legacy BlockCounter increments
  the same nonEmptyBlockCount for both non-air blocks and nonempty fluids.
  Spawn-center (-1,0) section -3 contains actual count 4166; 178 sections
  exceed 4096, maximum 7680. Independently all 81 packets parse to their
  exact final byte with bound 8192. The palette remains 4096 actual states.
  Fixed this bound only for factual old layouts (767 and 774), not modern;
  official 1.21.11 bytecode independently confirms both old count and BE64
  light masks. Complete production-region replay passed 81 columns, 1,944 sections and
  478 nonempty light planes over neutral encrypted production Protocol.
  Revised native qualification remains a separate gate; 767 is still not
  marked playable.
- Native Fabric wire implementation was independently derived from actual
  Fabric API 1.21.1 open-source code, commit
  `97e03c4dd0c0133e471dd56fb24b0d9cae91c836`
  (Apache-2.0; https://github.com/FabricMC/fabric/tree/1.21.1).
  Uses actual phase-specific NUL channel registration, direct registry
  fragmented grouped delta format, terminal empty fragment, exact bounded
  raw↔stable native map and authoritative StateManager order. No complete
  acknowledgment unless receipt-verified native facts, active compiled
  module identity, remap, and exact owner hook have succeeded.
- Current original controlled Fabric reference 1.0/1.1 contains genuinely
  registered blocks/items and actual generated NFG4 facts; native module
  identity and actual mod-specific artifact/ordered-state digest gates
  distinguish executable support from downloadable JARs. The linked
  production Fabric socket/config/recipe replay is under qualification;
  **no authenticated Fabric gameplay is claimed yet**. No Java runtime,
  external proxy or remote rendering is used by the native architecture.
