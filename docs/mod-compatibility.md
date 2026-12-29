# VoxelLink3DS — bounded mod/data compatibility, iteration 1
2026-12-29. Original C++17 and Python implementation; no third-party source or assets copied.
Project license remains undecided by the owner.

## Reference evidence
- Fabric API upstream source tree (Apache-2.0): https://github.com/FabricMC/fabric-api
  includes registry synchronization and networking modules. The 26.4 release post
  https://github.com/FabricMC/fabricmc.net/blob/main/_posts/2026-12-08-264.md
  introduces Fabric API's Mod Protocol API for version/presence checks and
  mandatory-vs-optional client/server requirements. These require an actual
  version-specific adapter, not merely a successful vanilla protocol handshake.
- https://docs.neoforged.net/docs/networking/payload/ (docs consulted: 26.1)
  describes registered identifier + codec + handler, a version string and phase
  (configuration/play/common) distinctions. Its wire compatibility with 26.4.1
  was not tested. No NeoForge/Forge implementation or Java code imported.
- https://support.modrinth.com/en/articles/8802351-modrinth-modpack-format-mrpack
  describes file/dependency manifest format. The local tool consumes index version
  1, Minecraft game, exact dependency names/versions and required SHA-1/SHA-512
  metadata. No file downloads or mod execution.
- https://cobblemon.com/en/guides and https://www.cobblemon.com/en: Cobblemon's
  resources and data packs encompass model/texture and animation assets, but its
  custom client logic is not implied by asset import. The advertised supported
  Java Edition 1.21.1 differs from initial VoxelLink protocol 779 / 26.4.1.
- https://reforged.gg/en: Pixelmon 9.4.x currently documents NeoForge on Java
  1.21.1. Its custom UI, entity/model/animation and networking behavior needs
  independent native adapters and version support. No assets/code obtained.

## Actual implementation
`include/mods.hpp` and `source/mods.cpp` have no device external dependency.
- Dynamic namespaced numeric registries: atomic bounded per-registry replace,
  lookup by id/name, generation, duplicate/invalid id rejection. Limits 64
  registries, 65,536 total entries, 4 MiB identifier bytes. This is a decoded
  registry adapter; only actual protocol adapters decide numeric translation and
  whether a given registration is semantically supported.
- Channel registry for explicitly implemented handlers: exact opaque protocol
  version, configuration/play masks, independent local/peer mandatory channels,
  payload limits and per-session negotiation. Unknown optional offers are not
  selected; unknown required ones fail. A handler is only called on a negotiated
  exact channel/phase. No spoofed loader identity, no arbitrary scripts, no
  generated handshake response without a loader-specific codec.
- VLM1 bounded manifest load is transactional and allows namespaced texture
  metadata, model parents, texture slot aliases, exact simple blockstate
  variants, unconditional variants. Parent/alias loops terminate; missing
  metadata is a null/fallback result, never claimed correct geometry. Caller
  invalidates returned pointers on successful replacement and clear. No thread
  synchronization; feed/load on one game/dispatch owner thread.
- Host-only `tools/import_mod_assets.py` projects explicitly authorized local
  resource ZIP/JAR archives into VLM1 plus local copied texture files. It checks
  paths, duplicate names, symlinks, archive sizes, decompression ratio, JSON
  duplicates, PNG signature/IHDR CRC/dimensions; does not execute any archive
  code, decode image contents, access resource URLs, or distribute assets.
  PNG dimensions cap 1024 per axis; actual renderer still needs a bounded image
  decoder, atlas budgets and upload. Geometry `elements` is counted but not yet
  compiled. Weighted variants, rotations, multipart models, and custom fields
  are explicitly unsupported; supported variants do not imply rendered visuals.
- Fabric metadata and Forge/NeoForge TOML produce dependency reports, with no
  arbitrary runtime. The mrpack index yields manifest sizes/hashes/environment
  and loader/game requirements without fetching files or treating a matching
  metadata file as native mod runtime compatibility.

Example:
```
python3 tools/import_mod_assets.py --authorized /path/to/authorized-local-pack.zip /path/to/new-output
```
The output directory must be new; only the freshly created directory is removed
on failure. Do not copy imported third-party assets into the project or release.

## Integration/qualification
Use `ModRegistry::replace` only after a version-specific registry decoder has
validated the server payload. In a fresh per-connection context, map actual
negotiated versions/phases to `ChannelRegistry::negotiate`, fail session on
incompatible required channels and use `dispatch` on actual incoming registered
payloads. Renderer uses `block_model_id` for explicitly known state variants
and `resolve_texture` for inherited bindings; unknown state is placeholder only.
This architecture supports arbitrary new data names and explicit native
extensions without advertising client code that is not implemented.

development host tests:
```
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
    -fno-sanitize-recover=all -Iinclude tests/mods_test.cpp source/mods.cpp -o build/mods_test
./build/mods_test
PYTHONDONTWRITEBYTECODE=1 python3 tests/mods_import_test.py
/opt/devkitpro/devkitARM/bin/arm-none-eabi-g++ -std=gnu++17 -Wall -Wextra -Werror \
    -O2 -fno-exceptions -fno-rtti -march=armv6k -mtune=mpcore -mfloat-abi=hard \
    -mtp=soft -Iinclude -c source/mods.cpp -o build/mods-arm.o
```
Tests pass: registry invalid/duplicate rejection and rollback, mandatory optional
channel/phase/version/size enforcement, alias inheritance/cycle/malformed catalog
checks, actual generated authorized pack ZIP→host importer→native host catalog
roundtrip, exact dependency metadata and 13 malformed archive/metadata refusals,
cleanup/no overwrite. ARM strict compile passed: 32,616 bytes object text
including template instantiations; not actual linked runtime or RAM usage.
ASan runtime order on development host prevented ASan startup, hence strict UBSan
was used and succeeded. No hardware, real server, actual third-party pack,
Fabric/Forge wire negotiation or modded gameplay qualification done.

## Next actual milestones
1. Wire decoded 779 vanilla dynamic registry names to registry adapter and build
   platform atlas pipeline for small local packs.
2. Versioned actual Fabric and NeoForge configuration handshake adapters,
   verified using controlled loader server and independently validated channel
   payloads. Version compatibility needed before Cobblemon/Pixelmon-specific
   test. Server-only mods with vanilla-compatible behavior are distinct from
   client-required mods.
3. Bounded geometry, animation and blockstate composition support, asset
   decoding and texture upload. Data packs are not resource packs and may
   contain behavior needing corresponding gameplay semantics.
4. Only when representative mod requires unsupported native behavior, implement
   specific native channel/logic adapters and report honest coverage; no
   arbitrary JVM mods or script execution in this iteration.

## Protocol adaptation follow-up
Current P2 reference on_registry callback delivers decoded names in server index
order; replace_ordered(registry,names) accepts this directly. Its independent
validation must be checked before continuing the connection, and a failure
invalidates compatibility rather than silently accepting a missing table.
`mods_wire.hpp` adds a small shared-wire adapter to dispatch a frame-validated
CUSTOM_PAYLOAD body's leading bounded VarInt-length resource identifier and
remaining bytes to the explicitly negotiated channel registry. Config and play
phase selection is the version-specific protocol owner's responsibility.
Receive-only helper; no automatic outbound handshake or synthetic response.

Additional current primary API reference:
https://maven.fabricmc.net/docs/fabric-api-0.169.2%2B26.4/net/fabricmc/fabric/api/modprotocol/v1/package-summary.html
(Fabric API 0.169.2+26.4) documents separate client/server version predicates,
and arbitrary protocol identifiers. The exact-version generic registry is not
a Fabric semver predicate interpreter. Loader wire codecs and real controlled
server evidence remain a separate milestone.

```
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
    -fno-sanitize-recover=all -Iinclude tests/mods_wire_test.cpp source/mods.cpp \
    source/mods_wire.cpp source/wire.cpp -o build/mods_wire_test
./build/mods_wire_test
```
Strict host and ARM passes, 33,562 bytes core object text and 200 bytes wire
adapter object text. Tests include ordered registry replacement, rollback on
duplicate identifiers, malformed/truncated/oversized custom payloads, phase
and explicit capability gating, peer close invalidation.

### Fabric source-level request diagnostics
Pinned actual upstream 26.4 branch at
`16c0f48560582d5ef7a8ffc9924ae393684eb03c`; the public API tag
`0.169.2+26.4` resolved to `ecca0f1e285f37ba040de1b93b48d5e11d4dc7a4`
when queried. The actual independently read source at this commit is Apache-2.0:
- [Client request codec](https://github.com/FabricMC/fabric-api/blob/16c0f48560582d5ef7a8ffc9924ae393684eb03c/fabric-mod-protocol-api-v1/src/main/java/net/fabricmc/fabric/impl/modprotocol/payload/ClientboundModProtocolRequestPayload.java)
- [Remote protocol record](https://github.com/FabricMC/fabric-api/blob/16c0f48560582d5ef7a8ffc9924ae393684eb03c/fabric-mod-protocol-api-v1/src/main/java/net/fabricmc/fabric/impl/modprotocol/RemoteModProtocol.java)
- [Actual configuration task and validator](https://github.com/FabricMC/fabric-api/blob/16c0f48560582d5ef7a8ffc9924ae393684eb03c/fabric-mod-protocol-api-v1/src/main/java/net/fabricmc/fabric/impl/modprotocol/ModProtocolManager.java)

Implemented an original bounded read-only decoder for the actual
`fabric:mod_protocol/request/v1` body shape: count, ordered records (id,
display name, remote version, requirement expression), boolean disconnect flag.
Hard caps 2,048 offers and 1 MiB, strict UTF-8/control checks, duplicate IDs
and trailing data rejected. This can surface precise server mod requirements
if the real packet is received. It never advertises Fabric support, evaluates
version predicates, or sends a response. These must be added only with actual
native adapters and controlled server qualification. Source-level reference
inspection found that the upstream task normally disconnects vanilla clients
when required protocols are absent. This behavior must be respected.

Targeted neutral offer fixture parse, mandatory/optional distinction and
invalid boolean/truncation/invalid UTF-8/trailing rejection passed UBSan.
ARM wire adapter compiles to 5,917 bytes object text with diagnostics included.
No real Fabric server qualification. No source lines or assets copied.

## Local texture pipeline to bounded CPU atlas

The next implemented milestone is native local PNG texture loading. Independent
C++ implementation in include/mod_texture.hpp and source/mod_texture.cpp uses
the public PNG specification
https://www.w3.org/TR/2025/REC-png-3-20250624/ for chunk layout, filters,
palette/transparency, and pixel sample conversion. No third-party PNG parser
source copied. Only dependency is zlib already linked by the protocol engine;
development host host and SDK portlib headers both identify 1.3.1, with zlib's permissive
license (https://zlib.net/zlib_license.html). Owner's project license unchanged.

- Exact non-interlaced 16x16 RGBA raster, accepting ordinary 8-bit RGB/RGBA,
  gray/gray-alpha and 1/2/4/8-bit grayscale/indexed samples; valid palette and
  tRNS handling. All five PNG filters, split IDAT stream, exact CRC/stream end.
- Input capped 64 KiB, 128 chunks, output inflate at most 1,041 bytes,
  custom zlib heap allocator globally capped 128 KiB for one decode,
  ~3 KiB stack/output structures, 1,024-byte returned tile. Stream reader
  uses its own bounded 64 KiB+1 allocation (separate from zlib budget).
  Fixed-size limits make this practical for 124 MiB N3DS mode.
- Transactional output: malformed, incomplete or unsupported PNG leaves output
  untouched. Unknown critical/animated/interlaced chunks, invalid palette,
  extra or insufficient inflated data, overlong input and invalid CRC fail.
  Ancillary color/text metadata is not interpreted or decompressed.
  Original unpremultiplied samples are preserved; no gamma transforms or
  arbitrary rescaling. Larger textures, animation strips, 16-bit samples,
  Adam7, geometry and texture selection for complex blockstates require
  later explicit adapters; current fallback is not visual correctness.
- Caller opens authorized local file from validated catalog and passes stream
  (no automatic download or arbitrary path lookup inside decoder). Result
  handed to P3 TextureAtlas::insert(id,rgba.data(),rgba.size()), top-down.

Qualification on development host with neutral original generated assets only:
```
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
    -fno-sanitize-recover=all -Iinclude tests/mod_texture_test.cpp \
    source/mod_texture.cpp -lz -o build/mod_texture_test
./build/mod_texture_test
# After graphics atlas integrated in same tree:
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
    -fno-sanitize-recover=all -Iinclude tests/mod_texture_atlas_test.cpp \
    source/mod_texture.cpp source/mods.cpp source/atlas.cpp -lz \
    -o build/mod_texture_atlas_test
PYTHONDONTWRITEBYTECODE=1 python3 tests/mod_texture_atlas_fixture.py
```
12 independent exact RGBA generated fixtures plus 1,433 truncated prefixes and
malformed test cases pass UBSan. Second genuine path passes generated local ZIP
→ importer → model inheritance/alias → local texture decode → actual P3 CPU
atlas (c0c8b1a source/header verified byte-identical), all 324 texels including
gutter exact. New ARM decoder object 4,533 bytes text
SHA-256 2bffbc4a6b3913aab48c01b2044cf7d9a7e915a9292c1129b22c245c481b33f6;
standalone compiled/linked ARM test ELF
SHA-256 31b30575ffd9411283fc57bfbb11e695e8d2a808d41a72a0bd379f6119ced099.
ELF not run; no physical N3DS or GPU display claim. Prototype actual CPU atlas
materials, not proprietary Minecraft assets or full modded rendering.

### Milestone 2: persistent simple cube materials (124 MiB profile)
Integrated baseline 1c4498e. Additional optional VLM1 geometry and face records
project only one full-block unrotated cube, six explicit cullfaces, standard
whole texture UV, no tint or custom geometry/loader. Any unsupported explicit
geometry stops parent geometry inheritance. Children without elements inherit
geometry and resolve texture aliases from most-derived model. Direction order
X-/X+/Y-/Y+/Z-/Z+; UV orientation and lighting remain renderer responsibilities.
No claim of arbitrary cuboid, multipart, translucent or custom-render support.

ModMaterialAtlas owns a persistent 256x256 RGBA CPU atlas (262,144 pixel bytes),
fallback id 0, up to 195 imported textures and 4096 exact protocol state
bindings. Caller supplies a trusted version-specific state-to-block/properties
mapping and an authorized local raster loader; no arbitrary path lookup or
state-ID inference. The six face textures are validated/decoded before mutation,
with at most six 1024-byte pending raster copies; duplicate textures reuse
their atlas entry. Reinitialize for each pack/catalog change and do not mutate
while mesh jobs or renderer read it. Static ModMaterialAtlas::resolve matches
the graphics FaceTileResolver ABI. Host fixture checks two distinct face
materials, repeated state binding reuse, unsupported partial geometry,
decode failure before insertion, and fallback for unknown state.

Strict UBSan and ARM compile pass. Run the existing atlas fixture command
with source/mod_material.cpp added to the linked sources.
ARM object text: mod_material 5914 bytes, mods 36010 bytes. Existing registry
and importer regressions pass. No physical/GPU or modded server evidence.

### Bounded axis-aligned non-cube element models
Additional VLM1 box/boxface records support 1–16 axis-aligned elements per
model, 8192 total; integer coordinates and explicit UV in [0,16], nonempty
faces, inherited texture alias resolution from child. Cull metadata is only
accepted on actual block-boundary faces with matching direction. Any rotation,
unknown element/face extension, implicit UV, fractional/exterior coordinates
or unsupported variant refuses projection. Geometry with missing texture
refuses resolution; no fallback to parent cube for explicit element geometry.
ModAssetCatalog::resolve_elements fills a transactionally validated vector of
ResolvedModElement with six optional faces including UV, cull and resolved
catalog texture pointer. Pointer lifetime is catalog lifetime (reload invalidates).
This is renderer-neutral: model geometry and UV data only, no claim of
custom mesh emission. Existing ModMaterialAtlas remains cube-only, so existing
renderer fallback cannot misclassify slabs as full-cube assets.
Neutral generated 16x8x16 slab fixture validates top/west face geometry, UV,
boundary culling and absent faces; rotated model is explicitly refused without
mutating prior resolved elements. Strict UBSan importer/atlas regression and
ARM source compilation passed. No device or GPU validation.

M3: `ModMaterialAtlas::bind_elements` resolves exact state/variant into bounded persistent renderer-facing cuboid geometry with per-face atlas IDs, explicit UV and edge cull. Cube and explicit geometry states share the same 256² atlas and unique path table (195 imported textures); combined state cap 4096, element cap 8192; per-bind temporary raster stage at most 96 tiles/96 KiB RGBA. `geometry` returns null for unbound or cube states; zero face tile means absent. `alpha(tile)` classifies decoded pixels opaque, binary cutout, or blended; classification is not automatically a Minecraft render-layer decision. Mutation requires single owner and no active renderer readers; recreate on pack generation change. Original neutral two-element fixture checks UV, cull, missing faces, shared textures, alpha, loader failure transaction, cube/partial distinction, reset. Strict host UBSan and ARMv6K object compilation passed; actual PICA draw, blend ordering and physical results remain renderer/integration qualification.

M3 follow-up: newly imported `match` records provide complete conditional variant inventory (including explicitly unsupported `-` models). Exact canonical state-property names/values can include additional properties; only one whole-pair subset match is accepted. Overlapping matches, matching unsupported entries, malformed/unsorted properties, and mixed legacy/exact vs subset record categories per block refuse. Older VLM1 `state` records retain exact semantics (because older importers could omit unsupported entries); earlier binaries reject new `match` records rather than silently misrender. Reimport using current importer. Weighted choices, rotations, multipart and UV-lock remain unsupported. Strict host UBSan registry/importer and generated partial geometry roundtrip tests passed; ARMv6K compilation passed. No runtime network-state ID discovery or GPU qualification implied.
