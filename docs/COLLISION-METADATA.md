# Compact collision metadata cache

Separate optional component: `CollisionRegistry` in `include/collision_registry.hpp` and `source/collision_registry.cpp`. It accepts explicit version-matched local collision metadata, not Minecraft code or assets. No game-specific table is embedded. Data acquisition/redistribution rights and protocol identity must be independently reviewed before shipping a real table.

## Why this format

A modern block-state table may contain tens of thousands of states sharing a much smaller set of shapes. Use 16-bit state entries to deduplicate geometry, bounded packed 1/4096-coordinate boxes, and a version-matched cache instead of a JSON parser and object graph on the 3DS. Maximum 262,144 states, 16,383 groups and 65,536 boxes: approximately 1.38 MiB retained storage at the absolute bounds (plus vector allocator overhead); a transactional replacement temporarily holds both old and new valid storage. The neutral fixture is 144 bytes packed, 120 bytes retained, 10 states / 5 groups / 5 boxes. Fits the New3DS 124 MiB target without depending on larger memory configuration.

Header 24 bytes little-endian: ASCII VLC1, protocol u32, state count u32, group count u32, box count u32, zero reserved u32. Then one uint16 per state: lower 14 bits group index, bit 14 selectable, bit 15 approximate collision (must map canonical cube), 0xffff unknown. Then group rows (start u32, count u16, reserved=0 u16). Groups must cover boxes once in order, at most eight boxes per group. Group 0 empty; group 1 canonical full cube. Finally six u16 coordinates per AABB, quantized at 1/4096. X/Z 0..1, Y 0..2; malformed/unsupported shapes conservatively use a full cube. Unknown IDs are loaded but solid/nonselectable if the corresponding world chunk is known loaded; genuinely unloaded cells keep loaded=false. Unknown solid states also block targeting through them. Non-solid selectable states use an approximate full-cell hit outline unless actual selection shapes separately supplied. Do not equate collision boxes with exact selection geometry.

The parser validates version, exact byte length, all caps, range/cardinality, flags and canonical fallback before replacing prior valid data. `classify(state,loaded)` and `shapes(state,boxes,cap)` plug directly into the Gameplay WorldQuery callbacks using the world registry's numeric state IDs. `exact_collision` distinguishes geometry encoded without approximating from fallback, not proof of vanilla game conformance.

## Reproducible generator and tests

`tools/generate_collision_table.py` accepts explicit local files in the documented minecraft-data flattened block collision structure: block records with name/minStateId/maxStateId, and geometry blocks mapping names to shape id or state-indexed ids plus shape arrays. It requires explicit protocol and source note, checks duplicate JSON keys, exact cardinality and non-overlapping state ranges, deduplicates geometry, and emits a source/output SHA-256 receipt and exact/approx/unknown counts. It performs no automatic external downloads.

```sh
python3 tools/generate_collision_table.py \
  --blocks tests/fixtures/collision-neutral-blocks.json \
  --shapes tests/fixtures/collision-neutral-shapes.json \
  --protocol 779 --version neutral-fixture-not-vanilla \
  --source-note 'Original synthetic fixture only; no Minecraft assets' \
  --output build/collision-neutral.vlc
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
  -fno-sanitize-recover=all -Iinclude source/gameplay.cpp source/collision_registry.cpp \
  tests/test_collision_registry.cpp -o build/test_collision_registry
build/test_collision_registry build/collision-neutral.vlc
```

Actual result: 7 exact, 1 conservative approximate, 2 unknown states. SHA-256 `6a09a7c9cbfb453e0113efbe1c006bec47390c628c070ed33b823101eef651d5`. Strict UBSan test passed all malformed-table refusals and transactional persistence, plus Gameplay walk through non-solid plant, step onto lower slab and stop at unknown barrier. Standalone ARM object compilation and baseline application link also passed; no physical/runtime budget measurement claimed.

## Source evidence and current blocker

Reviewed upstream [minecraft-data collision shape format and provenance](https://github.com/PrismarineJS/minecraft-data/blob/master/doc/blockCollisionShapes.md): block-to-shape id mapping is per-state in modern versions, collision boxes differ from click hitboxes, and some shapes extend outside the unit cube. The source documents extraction from game data. The accessible repository's [dataPaths.json](https://github.com/PrismarineJS/minecraft-data/blob/master/data/dataPaths.json) returned only PC 26.1 among 26.x versions on the development host during this checkpoint. The requested 26.4.1 data path was absent (404), and a root LICENSE file request on the data-only repository also returned 404. The broader project's research says MIT where applicable, but no source-specific license/asset redistribution conclusion is made here; no upstream table was copied, distributed, or used to label 779 vanilla. The fixture uses 779 only as a test of tag matching. A reviewed matching snapshot/version source remains necessary before loading actual vanilla block-state IDs. Mod-specific collision geometry can later be added through independently validated registry data, not blindly inferred from model appearance.
