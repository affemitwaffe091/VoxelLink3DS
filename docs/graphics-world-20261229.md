# Graphics/world implementation, 2026-12-29

## Source review (reference only)

The earlier project reference survey is retained by the principal. This specialist fetched the public GitHub tree and individual blob objects (no full clone, no upstream code or assets imported). The recorded tree and blob identities are exact for the source excerpts reviewed:

| Project | Tree | File / blob | Source-level conclusion |
|---|---|---|---|
| ClassiCube | 25a9f75c0edaa71efaf987be6d7ea6a4755fa422 | src/3ds/Graphics_3DS.c / 1bb826ed63f6721ee4369e255bf319972cee417a | Native linear command/vertex/index buffers, cache flush before draw, configurable hardware culling. Indexed quads are a plausible later memory reduction. |
| Craftus Reloaded | dae6e3ecc22bdb69d0105d175225c229888636b0 | source/rendering/VBOCache.c / ab947dc8cf6e833a8c1e1996be15ea6195211e1b; source/world/ChunkWorker.c / 1c228b3fec49fc63a18b192721085f807add9b2c | Reuses linear vertex buffers, separates worker work from rendering and joins worker at teardown. |
| Craftus3DS | 8e2505b2c0d99d182fbfa0ffc94c2dc8c070eb1d | source/craftus/render/vbocache.c / 743040ebefda80d810c65892ebd12bb570ed08e4 | Employs similar recycled linear-buffer approach. |
| CrossCraft | f97342ba6a7a184b03dae005a73812ae4e04d4d8 | src/core/world/ChunkPool.zig / 6e89439fb6509f8777c90988e3e8d48da5dc7e88 | Explicit fixed-budget page-pool design, distinct runtime memory policy. Our initial sparse loaded-only world avoids disk cache. |
| 3dscraft | 852466def34e8a3c3425369941042c4db4b48967 | source/block.c / cb5698c04f4f1cb5917c3fe82fb614f2ed6bb007; source/job.c / 283c2687dedc5d4abb0c34ffa73c445094a3680f | Neighbor face visibility, bounded vertex output, reusable job records. Historical rather than modern protocol compatibility. |

Source URLs: https://github.com/ClassiCube/ClassiCube, https://github.com/RSDuck/craftus_reloaded, https://github.com/RSDuck/Craftus3DS, https://github.com/CrossCraft/CrossCraft, https://github.com/smealum/3dscraft.

All new code independently implements common data-structure/graphics techniques. No license selected; no copied source, proprietary assets, third-party textures or code reuse requiring obligation analysis. Existing upstream project-specific licenses and assets must be reviewed before any future import.

## Implemented and tested

- 16x16x16 sections keyed by signed section coordinates. Input indexing is Y/Z/X, matching the network callback contract.
- Uniform state represented without a heap palette; dynamic packed palette widths with cross-word lookup; dense 32-bit fallback for adversarial broad palettes where packing does not save bytes.
- Transactional section replacement rejects exhausted section/estimated byte budgets without overwriting existing state. Negative block coordinates, edits, erase and camera-relative eviction supported.
- Neighbor-aware six-face meshing with greedy rectangular merging exclusively for identical flat-color state; separate opaque/translucent subranges, explicit output cap refusing partial geometry.
- Original diagnostic colors, no packaged Minecraft assets. Material callback controls visibility/occlusion/merge/alpha; registry descriptors can replace it.
- Immutable 18-cube CPU state snapshot including border, independent from live World. Optional bounded worker mailbox with per-section generation, queued coalescing, pending/ready caps, ready capacity byte accounting, active cancellation and stale publication rejection; actual host concurrency test. Uses libctru LightLock on ARM, not OS pthread reliance. Integration owns worker scheduling, thread join, epoch validation and GPU publication.
- Baseline shader's seven-float MeshVertex layout maintained. Lead's renderer owns one-per-frame upload, GPU linear budget, PICA200 draw and synchronization; this specialist does not modify main.cpp.

## Reproducible tests

From isolated graphics checkout, using the installed C++ compiler:
```
mkdir -p build
c++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -pthread -Iinclude tests/world_mesh_test.cpp source/world.cpp source/mesh.cpp -o build/world_mesh_test
./build/world_mesh_test
c++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -pthread -Iinclude tests/mesh_jobs_test.cpp source/world.cpp source/mesh.cpp source/mesh_jobs.cpp -o build/mesh_jobs_test
./build/mesh_jobs_test
DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM make -j2
```

development host host, AArch64: a uniform full section exposes 1,536 unit faces reduced to 6 quads/36 vertices (99.61% quad-count reduction); adjacent commensurate full section exposes 1,280 faces reduced to 5; 32 deterministic randomized sections produce 196,768 visible faces and 166,653 greedy quads, with exact independent brute-force and triangle-area match on all. Uniform section object 56 bytes on host; 2-state case 576 bytes; 5-state 1,612; broad 4,096 states 16,440 bytes. Model world charged average 1,160 bytes/section for 4-state random fixture, including node allowance. ~52.7 ms aggregate host random test including compaction, brute-force and verification; **not N3DS frame-time evidence**. ARM object and complete baseline 3DSX linked; renderer execution not physical-tested.

Limits: absolute world coordinates in float vertices eventually lose precision near the Java border; camera/section rebasing remains necessary. Other minecraft air states and complex/cutout geometry require registry/model traits; collision is separate. Flat greedy faces do not yet support repeated atlas UVs, per-block lights, AO or smooth light boundaries. Transparency depth sort, entity animation, resource-pack model rendering, hierarchical visibility/occlusion, background job integration and actual physical profiling remain open. No 30/60 FPS claim, no actual server data or physical test performed by this specialist.

## 124 MiB N3DS memory target (owner clarification)

Generated deterministic 9x9 columns / 24 sections (height -64..319) with hills, underground cave pockets and sparse ore; these are synthetic independent data, not a server/world asset. The 1,944 stored sections charged 880,784 bytes, 558 nonempty meshes, no mesh failures, 196,410 visible faces became 55,105 quads (all uploaded vertex bytes would be 9,257,640, largest individual section 85,344). For a player at (8,80,8), vertical +/-3 sections, FOV 65 degrees, aspect 400/240 and far=80:

| Horizontal section radius | Distance-only section count / vertex bytes | With frustum count / vertex bytes | Visible quads |
|---|---:|---:|---:|
| 1 | 30 / 601,776 | 8 / 220,920 | 1,315 |
| 2 | 65 / 1,171,128 | 22 / 469,392 | 2,794 |
| 3 | 121 / 2,467,752 | 34 / 730,128 | 4,346 |
| 4 | 231 / 4,834,872 | 70 / 1,543,752 | 9,189 |

Measured host generation ~161ms and all mesh builds ~1,208ms aggregate, no device execution. Section count cap 2,048 accommodates radius 4 for 24-section dimension, but not radius 5. Lower dimension-specific dynamic admission is needed for taller modded worlds. Initial radius 3 with adaptive max 4 is reasonable; 24 MiB estimated world budget is a ceiling, not reservation, and heap/LINEAR must both be profiled separately on hardware. Lead's 12 MiB linear GPU budget and bounded CPU ready queue (6 MiB max plus a single working mesh and ~0.3 MiB snapshots) are essential to hold worst-case geometry. A pathological one-section checkerboard consumes only 640 charged world bytes but 73,728 mesh vertices = 2,064,384 GPU bytes; lowering per-section cap to 48k refuses rather than displaying incomplete geometry. Full 124 MiB budget includes other application components/network/asset storage; these measurements alone do not prove physical memory mode, 30/60 FPS or server compatibility.

Pure CPU frustum uses conservative AABB support-radius plane tests; opaque sort near-first, transparent section sort far-first (not per-face sort). Host tests cover side, far, vertical, yaw/pitch, edge and invalid parameters, then ARM link passes. Owner can use mc::ViewCamera, mc::SectionFrustum, mc::sort_section_positions. Existing per-frame GPU renderer is not modified here.

Additional reproducible tests:
```
c++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -Iinclude tests/visibility_test.cpp source/visibility.cpp source/world.cpp -o build/visibility_test
./build/visibility_test
c++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -Iinclude tests/world_mesh_benchmark.cpp source/world.cpp source/mesh.cpp source/visibility.cpp -o build/world_mesh_benchmark
./build/world_mesh_benchmark
```
