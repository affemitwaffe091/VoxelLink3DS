# M5 aligned16 candidate (not promoted)
Baseline 14cc9e2. Physical M4 pairxy remains the vetted image path. The earlier
short3/byte4/short2 compact path stalled and is not restored. New alignment:
short4 at offset0, unsigned byte4 at offset8, short2 at offset12, stride16.
Local position XYZ has exact sixteenth-block representation (0..256).
The fourth short is zero padding; color and UV retain exact source integers.
Independent shader normalizes by 1/16, 1/255, 1/32767 and writes complete
output registers. Same four-corner indexed geometry and true queue fence.
This is opt-in only after the existing frozen-camera comparison and no
persistent GPU-busy behavior on hardware.

Reference architecture only: public GPL-3.0 WoW3DS commit
a366cdc98ff485c012d8b79b81eb92ec6d9d1ea0, render.cpp blob
3405acb78df11245aa855ac8f53ad44ef64179d7, lines2369–72, confirms the
same SDK attribute group widths used by its terrain renderer. Its
terrain.v.pica blob 0181ca09387b89c9522bcc8ff5e16623989f61bd has shader
input aliases for position/color/texture. No GPL source or assets copied;
the VoxelLink vertex structure, conversion, shader and tests were written
independently for our sixteenth-block positions and single atlas.

Host strict UBSan: all 32,768 quantized UV values, all 256 RGBA values,
exact source integers, modeled FP24 UV error zero and normalized channel
max difference 0.000007629. Frozen actual 24-section mixed model fixture
42,840 source vertices (492 blended, 2,124 fractional), each source
value encodes exactly. Actual picasso shader assembly and ARM application
link passed. Color/raster model does not establish hardware equivalence.

Frozen geometry bytes: baseline float 1,542,240; pairxy 781,440; aligned16
552,960 including shared 96,000-byte index allocation. This is 29.24% less
than pairxy and 64.15% less than original baseline. Full workload projection
per quad 64 bytes + shared index vs pairxy 96 bytes + shared index; no
omitted terrain or quality reduction. Actual hardware admission and FPS
are still unmeasured.

Supported geometry cap values now exact 8/12/16/24/32/48 MiB, independent
of application mode. M5 uses 178 MiB application mode only; 8/12 are
historical geometry-cap diagnostics, not legacy app builds. The actual
LINEAR free-memory guard, 4 MiB reserve, capacity accounting and old+new
transient cap remain. No allocation of the full configured cap up front.

## Throughput and texture tradeoffs

Owner may query pass_source_vertices(pos,transparent) before matrix generation
and skip empty section passes without changing the existing geometry or GPU
state. It is the original six-corner index count and can be used to count
actual source vertices per executed pass. This avoids matrix work when no
transparent geometry is present; existing draw_section independently checks
the actual range. Do not claim a GPU speedup without measurements.

WoW3DS's reference texture conversion/streaming architecture was reviewed at
same pinned commit: converter/src/texture.cpp blob623c081f,
common/w3d_format.h blob9a500ffd, proto3ds/source/streamer.cpp blob08df9cd4.
It pre-encodes textures and mip levels on host and uses documented
Citro3D texture formats/levels. Its large asset pack differs from our dynamic
small atlas; no code imported.

Actual installed tex3ds raw uncompressed payload on original 256x256
generated ten-material RGBA test image (includes zero and 144 alpha):
RGBA8 262144B, ETC1 32768B, ETC1A4 65536B, ETC1A4 box mip chain 87360B.
ETC1 loses per-pixel alpha; ETC1A4 cannot represent all 8-bit alpha inputs
(e.g. 144 is not a multiple of 17) and lossy RGB may change oracle.
A global mip chain on an atlas with one-pixel gutters can also mix
neighbor material colors at lower levels; would require tile-isolated
mips and sufficient spacing. The current base atlas is only 256KiB,
and 192KiB savings vs several MiB geometry is not enough to justify an
untested quality change. Keep exact RGBA8 and base filtering; reconsider
per-material compression/mip generation with actual larger asset textures
and independent image oracle. No physical texture speed result inferred.

Multi-section batching requires changing origins and/or packing geometry
into larger shared VBO sections; previous tested exact cross-quad welding
and page-pool model gave negative storage/admission results. Existing
section-local immutable draws and true queue fencing retained. First
measure actual draw/pass counts and owner overhead under new aligned16
before introducing coarser invalidation or new GPU residency architecture.

## Resident section-count bound

The old 1024-entry VBO map could refuse thin section meshes before the byte
cap, especially after moving to 178 MiB and compressed vertices. Match the
owner World capacity (16384) with on-demand map nodes, no preallocated
section arrays or stack growth. Approximate 64B regular-heap node charge
would be ~1MiB for all 16384 renderer entries; actual allocation and other
owner maps are distinct from LINEAR bytes and must be measured. Byte cap
and old+new replacement accounting unchanged; guard now subtraction-safe.
Section key validity, nonempty requirement and 48000 source vertex bound
remain. Pure admission test covers >1024 through16384 tiny valid meshes
at all four M5 caps, rejects new entry at limit, allows already-resident
replacement, and validates exact transient byte/free boundaries. ARM link
passes; no physical allocation claim.
