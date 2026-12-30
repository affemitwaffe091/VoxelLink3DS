# Milestone 4 shared indexed float quads
Baseline: 2fb83a3 v12. New candidate float_indexed is opt-in. No mixed-width
GPU vertex attributes, shader changes, quality reductions or skipped faces.
Keep baseline float32 for matched physical comparison until candidate passes.
Each six-corner quad maps to four unique per-face vertices. Cyclic triangle
rotation handles reverse winding. One 96,000-byte immutable u16 index buffer
is reused by every section/pass, maximum 8,000 quads / 32,000 vertices.
Transparent VBO base advances to its four-corner boundary, 144 bytes/quad;
the shared index buffer begins at zero for both passes. Original CPU source
vertices and opaque split remain unchanged. VBO capacity and index allocation
both charged to mesh_cap; default 8 MiB, controlled maximum 16 MiB. Owner
must establish actual queue retirement before uploads/retirement/release.
No device access by graphics worker.

Strict host UBSan coverage across exact v12 six scenes, fixed square radii
4/6/8, all 4 section heights, actual benchmark styles and geometry. Independent
index expansion verifies every triangle's original cyclic order and exact
all attributes after float conversion, including cutout/blended/cuboids.
4,235,955 quads total; zero incomplete mesh builds. Memory totals below are
all complete resident geometry plus shared index, not measured physical usage
or selective admission. Entity batch excluded (unchanged).

| Scene | R4 baseline/indexed bytes | R6 baseline/indexed bytes | R8 baseline/indexed bytes |
|---|---:|---:|---:|
| plains / entities terrain | 10813824 / 7305216 | 21970224 / 14742816 | 37085472 / 24819648 |
| forest | 26335800 / 17653200 | 54865512 / 36673008 | 93426264 / 62380176 |
| mountains | 18447696 / 12394464 | 38533968 / 25785312 | 61675344 / 41212896 |
| caves | 24412320 / 16370880 | 49433760 / 33051840 | 82222992 / 54911328 |
| buildings | 49150368 / 32862912 | 101982240 / 68084160 | 174740976 / 116589984 |

Storage reduction 32.45–33.28%. Full radius4 plains/entities meet 8 MiB only
with indexed. Radius4 mountains meets 12 MiB indexed, caves meets 16 MiB
indexed. Radius6 plains/entities meets 16 MiB indexed. Most high complexity
workloads still require cache admission/retirement, visibility, or another
architecture. Do not equate any incomplete admitted view with full geometry.
Host times are not physical FPS. ARM full link verified; physical render and
index-base correctness still require lead qualification.

## Paired-color all-float candidate

Optional paired_color_indexed uses 28B homogeneous floats (xyz3, RG/BA2,
uv2), separate shader and same 96KB shared index buffer. Color pairs encode
two exact byte values as one unsigned integer 0..65535 represented in
GPU_FLOAT. Shader FLR(power-of-two scale) and subtraction decode the integers.
Strict UBSan exhaustively tests 65,536 pairs in both orders under a conservative
16-fraction-bit PICA FP24 truncation model; reconstructed integers exact, max
modeled normalized channel difference 0.000007629 vs baseline normalization.
Fractional position and texture UV values unchanged. This is a model, not
physical raster/color equivalence. Actual picasso shader assembly and ARM
link passed. Keep separately opt-in and test only after baseline indexed
candidate succeeds. No mixed-width GPU attrs or omitted faces.

Complete six-scene matched totals project 47.26–48.09% geometry savings
including shared indices. E.g. R4 forest 26,335,800→13,751,600 bytes (fits 16
MiB), mountains 18,447,696→9,661,472 (fits 12 MiB), caves
24,412,320→12,754,240 (fits 16 MiB), buildings 49,150,368→25,581,376
(still exceeds cap). R6 plains 21,970,224→11,487,968 (fits12MiB).
No claim of full scene admission in physical workload.

## Paired-position all-float candidate

Further optional paired_position_indexed uses 24B homogeneous floats
(XY pair and Z, RG/BA, UV), three GPU_FLOAT vec2 attributes. No change to
primitive or texture UVs. Sixteenth-block positions x,y from 0..256 encode
x*256+y when y<256, else -(x+1); packed range -257..65791 within exact
PICA FP24 integer domain. Shader floor/div256, subtract and SLT mask restores
exact positions; power-of-two /16 restores world coordinates. Z remains float.
CPU validates all position range/format before replacing old VBO. Invalid
coordinates fail rather than clamp/omit geometry. Actual PICA shader compiled
with installed picasso and ARM full link passed. Strict UBSan conservative
FP24 arithmetic test checked all 66,049 possible XY pairs incl 257 upper-edge
sentinels, integer/fractional equality, color/UV unchanged and invalid bounds.
Physical GPU not qualified; opt-in only after first two candidate modes.

Complete geometry savings projected 54.67–55.50% including shared indices:
R4 plains 4,902,144B, forest11,800,800B, mountains8,294,976B,
caves10,945,920B, buildings21,940,608B.
R6 plains9,860,544B; R8 plains16,578,432B. The latter is narrowly within
16MiB static geometry, but replacement transient/other allocations may still
refuse. No physical FPS or full-admission claim.

## Negative exact cross-quad welding study

Independent canonical full-attribute comparison per section and material pass
(including fixed-point position, 4 RGBA bytes, 2 UV values), standard 6-scenes
× 3-radii input. Reproduce with indexed_quads_test --weld-study.
In plains/forest/mountains/caves/entities there were zero cross-quad equal
vertices beyond the existing two-triangle reuse. Buildings had modest reuse:
R4 892,696 unique / 910,192 quad corners = 1.92% fewer; R8
3,173,520 / 3,235,944 = 1.93%. Repeated atlas tile seams require distinct UVs
and face-specific shading; position-only welding would not be equivalent.
Per-section indices required for arbitrary vertex reuse would increase total
24B indexed storage 10.09–12.24% compared with single shared index pattern,
even with exact dedup in buildings. Therefore do not implement this as a
production optimization; no lossless savings from tested workloads.

## Persistent page pool admission study (not promoted)

A deterministic host model uses actual per-section 24B indexed geometry
capacities from all six radius8 benchmark scenes (3380 nonempty section
records). Compare existing exact section allocations against best-fit page
suballocation, coalescing returned ranges, retaining empty pages for reuse and
reclaiming where necessary at cap. 64/128/256KiB minimum pages, larger dedicated
requests, 8/12/16MiB cap including immutable 96KB shared index allocation.
Same 25-step moving window in identical scene (radius4/6/8); nearest-first
requests and out-of-window retirement. This is a fixed synthetic admission
schedule, not current renderer's exact temporal visibility policy, allocator
timing, physical fragmentation, or complete geometry result. Equal geometry
sizes do not imply same admitted sections in a constrained candidate.

54 matched cases (6 scenes × 3 radii × 3 caps):
| page | fewer admitted cases | more admitted | equal | mean alloc calls vs direct | peak reserved-unused bytes |
|---|---:|---:|---:|---:|---:|
|64KiB|22|17|15|37.78%|7184832|
|128KiB|19|19|16|22.79%|7199168|
|256KiB|19|19|16|11.20%|7234240|

Total admitted counts relative to direct 97.80%,99.25%,100.98%; small aggregate
gains reflect changed allocation order, not coverage equivalence. R4 forest
12MiB: direct 4016/4016 requested samples; pooled 64KiB 4015/4016, 128KiB
3994/4016, 256KiB 3970/4016. 16MiB all four complete; 256KiB pool reduced
allocation calls 590→57 but peak reserved 14,942,208 vs active/direct peak
11,643,936 B (pool peak slack 4,831,776 B). R4 buildings16MiB direct 3178/4050
admitted, pooled 3110,3163,3074. Allocation savings alone insufficient: pool
does not remove vertex conversion writes and can materially worsen admission.
Keep direct fenced per-section allocations with existing adequate-capacity
reuse as initial production architecture. No GPU pool implementation or
performance claim based solely on model; revisit if measured allocator stalls
or fragmentation become a demonstrated bottleneck.

Reproduction: compile tests/indexed_quads_test.cpp with the existing source
set and run --pool-sizes | grep '^SIZE,' > sizes.csv; python3
tests/mesh_pool_model.py sizes.csv. Model output independently rerun and
byte-identical for all 54 cases.
