# Atlas sampling isolation after physical v7

Physical evidence supplied by lead: float no-bind and float bind-no-sample
rendered green at roughly 60 submitted frames/s. Float normal texture sampling
rendered a black terrain silhouette but remained responsive. Do not equate
sampling failure with the earlier queue retirement freeze.

Compared installed devkitPro examples/3ds/graphics/gpu/textured_cube and
loop_subdivision: normal Citro3D public texture allocation/bind/filter and
GPU_TEXTURE0 + GPU_PRIMARY_COLOR MODULATE are established usage. Texture-only
REPLACE is also an established usage. The float shader uses the same standard
texcoord0 semantic, though declaration order differs (ours position/color/UV;
textured_cube position/UV/color). No source evidence establishes that this
difference causes black output. No SDK code or assets copied.

Test one independent transition per stage, at real GPU-idle owner boundary.
All probes use the float vertex path and unchanged shader. These are diagnostic
options, not product presets:

- solid_replace: entire RGBA8 allocation has opaque magenta texels in native
  ABGR bytes, UV fixed at 0.5/0.5, TEV texture-only REPLACE. Expected all
  opaque magenta. No tile layout or actual vertex UV dependence.
- atlas_center_replace: original packed atlas; fixed center of existing tile
  ID 0, same REPLACE. Expected uniform tile-0 color (not black).
- atlas_uv_replace: original packed atlas, actual UV, REPLACE. Expected visible
  neutral patterned tiles (not terrain lighting).
- normal: original UV, original atlas, texture * vertex RGB and alpha.
  Expected same geometry with material tint. Only after float normal
  physically works should compact attribute path be enabled.

If a stage is black stop progression and record stage, screenshot and frame
receipts: a black solid stage implicates sampling/shader/bind state, not tile
swizzling or variable UV. A successful solid stage but black atlas-center stage
implicates atlas contents/addressing or actual coordinate values. A successful
center stage but black actual UV stage implicates UV origin/encoding; REPLACE
success followed by normal failure implicates combiner/color path.

No change to queue retirement contract, no device access in this branch.
Host strict UBSan compact mesh test passed; native ARM build passed.

## v8: concrete atlas packing error

Lead's physical v8 solid opaque magenta succeeded; fixed atlas tile0 center
was black. Installed devkitPro tex3ds raw RGBA8 output on a generated asymmetric
PNG begins with ABGR of CPU pixel (0,0), not (0,height-1). This is an independent
SDK oracle: the previous row reversal was incorrect, causing the tile at
top-left to occupy the bottom-left region while UV uses bottom-up V. Most of
the atlas is empty, so tile-center fetches are consistent with black.

Correction: retain top-down storage rows and existing bottom-up texture V.
No shader, TEV, GPU ownership, memory-cap or compact changes. Exact byte
comparison against actual tex3ds raw uncompressed payload (skip 4-byte header)
passes 32x32 (4096), 256x256 (262144), and 512x512 (1048576), with independent
original generated asymmetric RGBA tiles. Host strict UBSan mesh/layout
and ARM full link pass. Physical verification remains lead-only.

Reproduction:
  g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -Iinclude tests/atlas_tex3ds_fixture.cpp source/world.cpp source/mesh.cpp source/mesh_jobs.cpp source/atlas.cpp source/textured_mesh.cpp -pthread -o /tmp/voxel-atlas-tex3ds-fixture
  python3 tests/atlas_tex3ds_reference.py /tmp/voxel-atlas-tex3ds-fixture
