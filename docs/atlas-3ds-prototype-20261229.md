# Optional native diagnostic texture prototype

This is an isolated source/ARM-link milestone, **not an executed console or imported-resource display result**. The principal's current flat-color shader and main remain untouched. Existing world/mesh APIs remain source-compatible.

## Implemented pipeline

1. Shared quad visitor extracts the existing world mesher's culled geometry and shading; no duplicate flat mesh allocation. Flat rendering retains greedy merges. Texture variant explicitly disables greedy merging, so each unit face uses a tile's complete UV rectangle instead of incorrectly stretching atlased images. External material/tile resolver callbacks can map block state/axis/direction to a registered texture ID. A missing tile fails atomically unless the caller supplied a registered fallback.
2. Texture variant stores position RGB/alpha UV as nine 32-bit floats (36 bytes). Per-section default cap 48,000 vertices; helper refuses >65,532 to stay within conservative single-draw bounds and has an additional 8 MiB hard geometry cap. Principal renderer must enforce 8 MiB **aggregate** GPU mesh budget across sections; this helper owns only one immutable VBO.
3. Atlas packer converts original top-left RGBA8 to 8x8 Morton tiled ABGR bytes, with row flip and corresponding GPU V coordinate conversion. Distinct exact-size destination required. Host independent inverse-index test checks every pixel, channel and row, not physical sampling. Source reference only: ClassiCube's reviewed Graphics_3DS.c source documents 8x8 tile order and vertical row flip; the installed devkitPro SDK texture and shader example APIs provide platform usage. No source or proprietary artwork imported.
4. ARM helper allocates its own linear C3D texture and vertex memory via libctru, fills and flushes data caches, configures nearest filter and edge clamp, binds original independent transform/color/UV shader, modulates texture with per-face light/tint, and renders ordinary depth-tested triangles. Alpha pass uses depth read/no write and source-alpha blend. No arbitrary memory access, platform configuration change or unsupported services. Release runs outside frame and waits for GPU quiescence. If rendering continues after release, caller passes next live shader, ensuring old shader is replaced before destruction; calling release without fallback is permitted only at final C3D teardown.
5. The standalone optional test scene uses original procedural non-Minecraft tiles and a deterministic 14x14 abstract stepped surface. CPU objects retire after upload. The exact same fixture host test allocates 6,456 vertices = 232,416 bytes of VBO data plus 262,144-byte atlas (~0.47 MiB GPU allocations). No memory-mode or FPS measurement.

## Reproduce

From graphics worktree at the source commit:

```
mkdir -p build
c++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -Iinclude tests/textured_mesh_test.cpp source/world.cpp source/mesh.cpp source/atlas.cpp source/textured_mesh.cpp -o build/textured_mesh_test
./build/textured_mesh_test
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
make -j2
make -j2 TARGET=voxellink-atlas-prototype BUILD=atlas-prototype-build SOURCES='source tests' CPPFILES='atlas_pica_main.cpp atlas.cpp mesh.cpp world.cpp textured_mesh.cpp pica_atlas.cpp' APP_TITLE='VoxelLink3DS Atlas Prototype'
```

Actual host tests: shared unit face count vs flat greedy faces, UVs stay inside exact tile, missing material fails no partial geometry, known fallback succeeds, exact independent inverse Morton pixel/channel/row model, standalone fixture built. Prior world/mesh and concurrent job unit tests remain green after shared visitor refactor. The ARM app links actual PicaAtlasMesh::initialize, PicaAtlasMesh::draw, pack_pica_atlas_rgba8 and build_textured_snapshot_mesh symbols, rather than unused objects. ARM artifact archived under local ignored build/atlas-prototype-evidence:
- ELF 2,092,560 B SHA256 b01c0ea8cdba8b616c753b21e0467a302e155a6fb6574464bb76f6792e69a547
- 3DSX 185,380 B SHA256 51be03e606331cfaab0a3dc78bb0989143cb5ffc9b8e36dc0f6231bcf208bb97
- SMDH 14,016 B SHA256 281cb1b3fb7bd6118b383a02bce25bab0f8a4cfca09d4fe864f23353171cd41e

The archived 3DSX is compile/link evidence only; **do not install or launch it**. Future physical app qualification uses CIA, the established HOME Menu controls and exclusive console ownership.

## Principal integration delta

Retain current flat-color renderer until physical texture layout/scanout verified. Then own one persistent atlas texture shared across section VBOs instead of duplicating atlas/shader per section; this helper is prototype single-mesh ownership. Use TexturedVertex layout, atlas shader attribute order position/color/UV, 8 MiB aggregate geometry budget, bounded texture cache/rebuild generation, per-section frustum and far-to-near transparency. UV interpolation across greedy faces is not supported yet; texture geometry can be substantially larger than flat, so choose adaptive distance and eventually indexed quads or safe tiling strategy. Material properties need to come from registry/model catalog; custom geometry, animated textures and lighting not represented by this cube-only path. Mod agent's bounded PNG16 decoder and original CPU atlas integration fixture pass, but **no imported texture is shown on actual GPU yet**. No shared principal main modifications, physical access, driver changes or release publication.

Correction from v8 investigation (see atlas-sampling-isolation.md): the original
prototype's vertical storage flip was incorrect for GPU V conventions. The
new packer keeps CPU top-down rows and matches SDK tex3ds byte-for-byte; only
mesh coordinates perform bottom-up V conversion.
