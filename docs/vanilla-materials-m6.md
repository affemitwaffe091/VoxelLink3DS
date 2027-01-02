# M6 local material import and exact state mapping

No proprietary Minecraft client or assets acquired. A VMS1 mapping is projected
from user-authorized matching official server-generated blocks.json (selected
state IDs, canonical property strings, protocol number). Local pack import
requires explicit authorized switch, no network in scripts. The source loader
retains a bounded 196-tile 256² exact RGBA8 atlas, existing PNG16 validation,
exact cube faces and optional supported cuboids. Unknown states are visible
diagnostic fallback, not falsely marked authentic or occluding. Transparent
texture classification supplies blending; cutout uses existing alpha-test
path. State zero must match an explicit air mapping because world missing
neighbors currently use zero sentinel. The immutable set and callbacks must
remain alive until mesh worker stop, and atlas changes require owner GPU fence.

First permitted actual pack: Pixel Perfection Community Edition, CC-BY-SA-4.0,
original XSSheep, community updates credited upstream. Primary source
https://github.com/Athemis/PixelPerfectionCE/tree/28e38cab7c1f03f86364ef704f705bebcc13cb3d
explicitly requires licensed contributions and forbids copying Mojang content.
See upstream attribution/license in separately staged private asset directory,
not MIT project assets. Original source version 1.16.2; compatible common
texture names verified against actual 26.4.1 numeric state table. Full modern
pack semantics not established. The modern Legacy pack metadata API failed
to respond, so the first verified available permitted source was selected.

Existing full model dependency closure selected162 assets/80 unavailable refs;
only one directly supported state because weighted/rotated/missing parent
models unsupported. Independent static cube projection therefore uses verified
common full-block geometry, six face texture choices (grass top/side/dirt,
axis-specific logs, planks, leaves, ores, etc), and exact source PNG pixels.
230 bound states across42 block identities, 44 actual texture images plus
one neutral fallback. 3 air states, 180 explicit diagnostic selected states.
No claim of official model exactness, biome tint, directed log texture
rotation, animated fluids, multipart/cross vegetation or full pack support.
Texture art remains unchanged and separately attributed. Water diagnostic uses
bounded translucent original color, not authored animation.

Scripts:
- tools/project_vanilla_states.py <local blocks.json> <new VMS> --protocol 779
- tools/select_vanilla_assets.py --authorized <authorized archive> <VMS> <new ZIP>
- tools/project_basic_pack.py --authorized <authorized pack> <VMS> <new ZIP>
- tools/import_mod_assets.py --authorized <new ZIP> <new output dir>
- Native VanillaMaterials::load(map,catalog,779,loader,context,true) opts into
  explicitly counted diagnostic fallback. Supply immutable callbacks
  style_cb, tile_cb, geometry_cb, alpha_cb to mesh producer and atlas.
  Worker stop and true queue fence prerequisite for replacement.

Strict host tests: generated local PNG catalog exact raster/face/alpha/model
asset binding, malformed/duplicate/protocol/air validation, no unbounded
state map. Actual private permitted pack generated atlas rows413, bound230,
air3, diagnostic180, 45 tiles, 262144 atlas bytes. Genuine state IDs stone1,
grass9, oak log140 resolve actual distinct faces and 84-vertex complete culled
test mesh. Host tests and ARM application link passed; physical integration
with lead remains to be verified. No private server reports or art committed.

## Material lookup cost
Immutable per-snapshot block-style resolver is cached in 64 direct-mapped
entries, no unbounded table. Actual deterministic generated 4-state fixture:
4 style calls vs 5832 cells (99.93% fewer calls), same exact positions, counts
and colors. Collision in cache simply re-resolves. Atlas IDs stored sorted
for binary lookup while preserving physical insertion slots and texel data.
Out-of-order tile insertion test verifies exact existing UV origins.
Strict host UBSan and full ARM link passed; physical mesh timing pending.

Optional face tint is an immutable callback appended to compact mesh/worker.
It multiplies only vertex RGB, leaving geometry, UV and alpha intact. Local
VanillaMaterials uses one approximate neutral grass/foliage tint only on
grayscale source faces (grass top and leaf faces), preserving precolored
resource pack pixels. This is not biome-exact nor server brightness; light
arrays are not yet retained in World. Generated strict host test changes only
six top-face colors, exact coordinates/UV/alpha retained. Actual permitted pack
regression and full ARM link passed.
