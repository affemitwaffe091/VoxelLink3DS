# Milestone 2: compact shared atlas renderer

Commits 62f9f86 and 7fb4b77. One persistent GPU atlas and one compact shader; all section VBOs are individually fenced and retired. Aggregate live allocated VBO capacity, including replacement overlap, capped at 8 MiB. Existing adequate VBO capacity is reused. Keep 4 MiB LINEAR guard on new allocation. No implicit eviction; owner uses frustum/distance, section_sizes(), erase() and clear(). Texture is separately 256 KiB by default and bounded at 1 MiB. Geometry is 16-byte aligned layout (three signed-short section-local coordinates, four unsigned byte tint channels, two signed-short UVs, trailing pad). Shader explicitly scales tint by 1/255 and UV by 1/32767. SDK/PICA format sampling still requires visual physical validation. Mesh uses unit quads for atlas correctness; flat greedy remains fallback. Coordinates local 0..16 exact near border; owner builds per-section camera-relative matrix in double precision before casting translation.

Host UBSan fixture 6,456 vertices, 103,296 bytes compared to prior 232,416-byte float textured mesh (55.56% smaller); exact local geometry on origin and coordinates 29,999,999, UV discrepancy under 1/32767. No claim measured device throughput or validated GPU data interpretation. `CompactWorker` ordinary libctru core2 request and core0 fallback with 64 KiB stack, single immutable pending/active/ready slot, bounded max 48k compact vertices, owner must supply immutable atlas and callback context until stop(). Incoming generation can supersede same-section work, owner validates result against current section generation; cancel on eviction, stop before atlas or context mutation. No GPU calls in worker. Actual thread scheduling has not run on hardware. Shader, worker, atlas uploader and draw code linked in isolated standalone test. Build command:

```
DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM make -j2 TARGET=voxellink-compact-prototype BUILD=compact-prototype-build SOURCES="source tests" CPPFILES="compact_pica_main.cpp atlas.cpp mesh.cpp world.cpp textured_mesh.cpp compact_atlas.cpp shared_atlas_pica.cpp compact_worker.cpp" APP_TITLE="VoxelLink3DS Compact Prototype"
```
Private ELF 2,586,884 bytes SHA256 2f2b5b271a60db008e66822f502ce7a7c5db395c91e7e2e349b68b73c69db554; 3DSX 193,864 bytes SHA256 57fe54f55664468f8814ef8ce19372f9c19bb5d322a78ab55a51d811dc2d0fa0. Archived ignored build/compact-prototype-evidence. Compile/link evidence only; do not install. Lead integrates into actual native CIA and coordinates any physical test. Keep ordinary app capabilities; no raw hardware access. Current limitations: no physical texture/color or core2 proof, alpha ordering only per section, no custom model geometry or per-block light propagation in compact cube renderer. No proprietary assets imported.

## Milestone3 bounded CPU worker queue

The worker now permits four pending immutable snapshots, one active build and
two ready CPU meshes. Pending and ready generations are coalesced by section;
an active superseded/cancelled result cannot be published. Worker logic has no
GPU calls. Owner can use can_submit(pos) to avoid capturing the 18³ snapshot
when the queue is full, and stats() to record pressure. The float-only GPU
upload path is unchanged.

Maximum queue occupancy charge: pending snapshots 4×23,328=93,312 bytes;
active snapshot 23,328 bytes; active mesh + two ready meshes at most
3×768,000=2,304,000 bytes; 64 KiB worker stack. The actual ready queue
counts allocated vertex capacity, not just size. Deque/control/allocator
overheads are excluded from this arithmetic; 8 MiB GPU and 12 MiB world budgets
remain separate. No increased GPU resource ownership.

Strict host UBSan queue test validates full/cancel/stale/coalescing/stop/reset,
actual capacity ceiling and 1000 concurrent generations through actual mesh
builds. ARM project links; physical qualification remains lead-owned.

## Milestone3 cuboids and alpha

The new neutral atlas_geometry.hpp describes static unrotated cuboids in
sixteenth-block units. Optional immutable geometry and alpha callbacks feed
build_compact_mesh and CompactWorker::start; model coordinates remain exact
in the fixed-size CPU compact representation (pad==1) then expand into the
existing physically qualified float32 GPU path. No mixed-width GPU path
promotion. Explicit geometry replaces regular cube faces. Boundary cull only
when requested and the adjacent state is explicitly occluding. Face tile,
bounded sub-UV rectangle, per-face shade and fractional positions are emitted;
invalid model/limit fails atomically. Model face orientation is generic
axis-aligned initial mapping; exact arbitrary Minecraft model rotations,
UV-locks, complex models, fluid semantics and intra-section blend depth
sorting are not implemented.

Opaque and alpha-cutout share depth-writing pass, with GPU alpha test >127.
Transparent textures can select blended pass independently of vertex alpha
(BlockStyle::blended). Blended pass depth-tests but does not write depth and
rejects zero alpha. PICA helper uses documented Citro3D AlphaTest; no physical
test has been run for this new behavior.

Host strict UBSan verifies one half-height slab plus neighboring cube plus
blended cube: 17 total quads, 60 opaque/cutout vertices, 102 total vertices;
east boundary face culled; slab Y spans 1..1.5 exactly, blend top plane Y=1.5;
malformed element and total vertex-limit refusal atomic. Existing regular cube
and threaded queue tests passed. ARM build passed.

## Milestone3 conservative empty-mesh preflight

Owner can call definitely_empty_section_mesh before snapshot capture and queue
submission. It immediately proves invisible palette sections empty, or fully
occluding ordinary cube palettes with all six known occluding neighbor face
planes. No allocation, no frustum assumption, no rejection of unknown/missing
neighbors or custom geometry. Unknown/direct-state palettes conservatively
remain in normal queue. Owner must remove an old mesh when true and retain
existing center/neighbor invalidation on updates.

Strict UBSan generated original forest/cave/water landscape, 17×17 columns,
24 section heights each (6936 sections), 3,207,524 bytes charged:

| radius | skipped / total | nonempty | full mesh faces |
|---|---:|---:|---:|
| 4 | 1446/1944 | 498 | 150446 |
| 6 | 3097/4056 | 959 | 282321 |
| 8 | 5038/6936 | 1898 | 641835 |

Every skipped mesh was independently confirmed empty by full reference meshing.
The preflight took 4.83ms for entire host workload; full reference sweep
including checking preflight again took 4264.28ms host. No physical timing or
FPS prediction. Boundary edits, hole, missing neighbor tests pass. ARM link
passes. This is safe workload elimination, not approximate portal occlusion.
