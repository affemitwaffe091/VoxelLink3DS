# M7 gameplay — factual local recipe rules
Baseline 20a2dbb lacked the private owner-verified result collection patch
1e23762; recovered independently as 97017ba. M6 actual owner server
oak_log1→planks4 output collection/saved inventory verified; no pickup claim.
SingleCraftRules VCR1 table is explicit authorized local metadata only:
protocol + exact source digest, sorted input/output/count, bounded 4096,
transactional decode. Caller validates file SHA and exact vanilla session
registry/recipe identity, owns data lifetime and binds after session reset.
No implicit recipe or ID mapping on unknown/modded servers.

Generator reads authorized installed server recipe/tag data in a supplied
jar with matching expected SHA, exact generated numeric registry and item
components. Explicit recipe=input allowlist (caller independently verifies
single consumed item/no remainder); direct tag membership only, single
shapeless ingredient, simple count/id result, known max-stack and no
remainder component, no copied raw game files or hardcoded live IDs.
Actual local table: 3 rules oak/spruce/birch, 74 B, source/table SHA in
private ignored receipt. Official numeric IDs validated locally:
oak175→75×4, spruce176→76×4, birch177→77×4.
Runtime requires each result genuinely received from server before taking.
M6 actual oak collection proved; spruce/birch actual server qualification
requested separately; neutral generator and table unit tests, actual local
metadata table load, normal private TCP gameplay and ARM build passed.
No physical access, no account bypass or publication.

## General exact 2x2 shaped/shapeless grid
Additional caller-owned GridCraftRules VCP1 table checks protocol/source
digest and bounded sorted exact numeric patterns. Local generator validates
explicit allowed recipe ingredient IDs against authorized official shaped
or shapeless recipe/tag metadata, handles trimmed <=2x2 shapes, horizontal
mirror and grid offsets, shapeless multiset; rejects complex inputs/results
and known remainder components. Caller must independently verify no remainder
behavior; no default recipe guess. No raw metadata copied.
Gameplay now accepts an exact grid rule only with genuine server-observed
result, every occupied input count1, cursor empty, complete component-free
slots. Output click hashes empty result and all consumed inputs, carried
observed result, bounded local projection without fictitious ACK. Grid edits
invalidate stale output projection so a newly observed different recipe
result does not falsely invalidate click authority.
Local actual metadata table contains crafting table (four oak planks75
→ item417 count1 shaped) plus birch log177→77×4 shapeless; 92 B private
table, digest in ignored build receipt. Actual owner server qualification
requested; private TCP fixture validates four secondary-click placements,
authoritative result, exact five changed slots and output placement.
Neutral generator mirror/offset/remainder guards, runtime exact local
table load, strict gameplay/wire/UI/control and ARM builds passed.
Remainder-producing, stacked input, arbitrary modded or complex component
recipes remain held; no result inferred merely from visible models.

## Local item icons for bottom UI
Private authorized complete client resource archive plus generated item ID
registry, exact archive/registry/source SHA binding. Independent item
definition/model resolver selects only known simple model type, verified
generated/handheld single layer0 or uniform cube_all block swatch,
bounded parent/texture references, 16x16 nonanimated PNG; complex/tinted/
layered/model variants unknown (numeric fallback). Block swatch is not a
true rendered 3D icon. No assets or generated bundle tracked.
Actual local 1686 items: 930 resolved (660 flat, 270 swatch), 756 unknown,
886 unique PNGs, 205532 B private bundle, all 930 decoded exactly through
existing own PNG decoder. Runtime 238636 B including 32 decoded icon cache.
ItemIcons::load requires expected source digest and matching protocol,
caller verifies file SHA/session registry identity; lookup copies pixels
and returns kind. ItemIconPlacement respects existing touch bounds;
composite_item_icon draws alpha over caller-owned RGBA canvas only, with
full buffer/bounds checks; no physical GPU or framebuffer ownership.
Neutral generator (animation/complex fallback, dedup, digest), actual
local full decode, cache/layout/alpha tests and ARM build passed.
Owner main can render icon pixels on bottom UI at safe frame boundary;
physical UI rendering remains lead-only.

## Actual entity position synchronization
Official 26.4.1 generated packet registry ID36 entity_position_sync was
previously ignored; owner public STREAM_CODEC neutral witnesses establish
linear path type0 and stepped path type1 fields (bounded <=64 positions,
tick offsets), rotations incl head yaw and onGround. Independent parser
uses exact absolute endpoint, retains authoritative entity coordinates
separate from visual interpolation, no auto target or local pickup inference.
Malformed packet leaves previous position unchanged; unknown entity ignored
after validation. Compressed LPVec3 motion packets remain unsupported rather
than guessed. Host exact 40/68-byte installed-codec neutral tests, private
TCP and ARM pass. Actual dropped entity movement/pickup retest still owner.

## Exact reviewed local collision and selection shapes
Independent offline Java helper uses only public APIs in authorized installed
server jar and ordinary classpath; does not launch server or copy implementation.
Explicitly reviewed stable state names (common cubes, slabs/stairs/fences/walls,
ladder, water, carpets, panes, trapdoors, etc) from exact generated blocks.json.
Observed Block.stateById, state identity, Block.getFriction, collision and
selection AABBs in EmptyBlockGetter at ZERO. Pure water own height and
ladder flag preserved; water surface adjacent-state/context and other
context-dependent collision remain unqualified. Unknown loaded state
conservative solid and nonselectable; don't infer collision from visual models.
Local 1110 states queried in ~4.5s, heap512MiB/2 cores, all encoded within
8 boxes and 1/4096 geometry bounds. VCS1 protocol+source digest, private
79,148B table, runtime83,544B. Distinct actual slab y=.5, fence collision1.5
selection1, ladder, water own-height, ice friction and cave-air validated.
Caller must verify file digest and exact session state registry before
binding; Scene WorldQuery can call classify/collision/selection. No physical
test or complete all-state collision claim. Neutral generator bounds and
identity/complete-row tests, runtime actual local-table test and ARM compile passed.

Reproduce with authorized official extracted server jar and libraries:
generate input state IDs using tools/vanilla_collision/build_table.py
--report [official blocks.json] --protocol 779 --list [private state IDs].
Compile ExportReviewedShapes.java with server jar + ordinary library classpath;
run java -Xmx512m -XX:ActiveProcessorCount=2 with IDs on stdin, capture stdout.
Generate table with --report, --protocol, --raw [output], --jar,
--expected-jar-sha and --output in private build. Exact source/table digest
receipt printed; no raw observations/resources tracked.

### Expanded reviewed recipe variants (follow-up)
`--reviewed-recipe` expands exact direct local ingredient metadata from an
explicit reviewed recipe-name set, including homogeneous same-tag alternatives
while mixed material combinations remain explicit allowlist entries. Rejects
unsupported shape/ingredient forms, remainders and unbounded expansion. Local
metadata test generated 47 concrete variants, 63 distinct 2x2 patterns, 14
reviewed recipe names, 1,556 bytes. All rows verified through runtime loader and
matching strict host test. Actual prior owner server verified oak/spruce/birch
single input and four oak planks -> crafting table; remaining expanded rules are
metadata-supported, not all independently server-qualified. No raw resources or
expanded private table committed; output still must be actual server-observed,
unknown/stacked input/remainder and unknown components stay held. Existing wire
and runtime unchanged; no physical claim.

### Ordinary vanilla storage menus
Exact 779 local registry IDs 0..5 denote generic 9x1..9x6 storage menus. An
open menu becomes actionable solely if its content count equals storage +36
player inventory slots. Same ordinary left/right component-free click rules
with actual window/state and changed-slot hashes, no fabricated ACK; unknown
menu or mismatched count stays inspect-only. Mapped player slots preserve
independent cache and authoritative corrections. Any disagreeing projection
invalidates menu clicks until a new full snapshot; UI pages now support normal
touch actions for verified generic menus and display projection markers.
Private neutral TCP through normal ClientSession transferred a stack from slot0
storage to hotbar using two exact actual window packets, no echo until delayed
authoritative correction. Strict malformed/mismatch and ARM TU compile pass.
Real owner-only vanilla confirmation remains pending; shift-click, drag, special
menu rules, complex item patches and signed chat not claimed.

### Expanded city collision and ordinary interactable states
Reviewed expanded exact state classes using the same offline installed public API
observer, including common city materials/doors, pressure plates, beds, plants
in pots, walls, stairs and regular storage/work stations. Raised explicit shape
limit 8→16 for actual cauldron 15-box collision/selection; callers need up to
192 outline edges (12 per box, smaller buffers intentionally reject the entire
outline). Exact private output 4,984 supported states, 303,900 B file /323,792 B
runtime; on retained persisted city 152/154 actual numeric states and
1,658,876/1,658,880 cells supported. Unknown offset poppy/short grass remain
conservative until runtime position offset is supported. Waterlogged fluid
context and entity-dependent geometry remain incomplete. Strict generator and
actual private runtime, gameplay tests, ARM TU compile pass; not physical.

### Native bottom inventory icon rendering
Uses ordinary libctru console framebuffer ownership and checks actual bottom
RGB565 format, 240×320 returned dimensions, and pointer equality with active
PrintConsole. Local libctru ref/console.c confirms single-buffer format and
column-major x*240+(239-y); no direct arbitrary VRAM or special mapping.
Only after the caller's ordinary text redraw, 16px icons occupy the right-hand
portion of count/marker rows, leaving numeric ID, count and markers intact.
Small crafting cells, unknown or incomplete items and count>99 remain text.
Single ordinary cache flush after successful writes. Host exact orientation,
alpha and bounds passed; native ARM compile passed, physical visual test pending.

### Verified held-input bare-hand mining
Offline installed public BlockState APIs observed hardness and tool requirement
for the reviewed 4,984 state set. Exact local VMI1 table contains 4,966
positive bounded entries (39,772B; source/digest bound); ordinary unmodified
bare-hand tick model ceil(hardness × 30 when suitable, ×100 otherwise), dirt15,
stone150, oak planks60, bedrock unknown/unbreakable. Instant/unknown states held.
An optional GameplayControls binding requires actual survival mode, known-clear
mining modifiers, confirmed empty selected hotbar (not a local projection),
grounded/dry/non-climbing player, stable target, and explicit held mine input.
Counts actual simulation ticks only after start, sends stop when minimum
qualified ticks reached, then requires release. Existing explicit finish remains
for unknown tools/modifiers. No invented block mutation or server ACK.
Strict control fixture checks timing, disabled context, release/cancel and
runtime actual-data loader/ARM compile. Physical/actual server mining witness
pending; tool efficiency, effects, underwater and air penalties not inferred.

### Authoritative death and user-requested respawn
Only actual SetHealth zero enters death state, suppresses local simulation and
ordinary actions, invalidates inventory/menu predictions and retires old actions.
`Gameplay::request_respawn()` / explicit `ControlFrame.respawn_pressed` emits
779 ClientCommand ID12 PERFORM_RESPAWN action0 once, only while dead. No
automatic respawn, fabricated health or inventory retention. Validated server
respawn/dimension lifecycle clears death and waits for authoritative teleport.
Strict neutral wire/control tests and ARM compile; actual owner-server death
transition witness pending. Separate exact owner-local QA chat encoding and XP
ID106 source codec witnesses passed; no production unsigned chat dispatch.

### Explicit item and entity interaction; actual LP motion states
Official installed 779 public codec neutral witnesses confirmed use-item ID67
(hand/sequence/yaw/pitch), interact ID26 (entity/hand/LP vector/secondary),
and respawn ID12 action0. Independently implemented bounded LP vector wire
layout (factual cross-reference Botcraft `eb8e3da251681eb0486393fd7bdb20c0b713574c`,
`protocolCraft/Types/LpVec3.hpp`; no copied implementation), exact official
neutral encode and motion decode samples including extension scale and truncation.
Authoritative entity motion IDs104/2 stored separately from positions; additive
updates require known prior velocity; no speculative movement or pickup.
`Gameplay::use_item` requires explicit user intent and complete known held item;
release requires pending explicit use, clears on normal lifecycle. Interact
requires an explicit tracked entity and supplied bounded relative hit point
within reach; no auto-targeting or guessed entity hitbox. ControlFrame adds
separate explicit item-use/release/entity-interact fields. Neutral strict wire,
controls and normal TCP fixture + ARM tests pass; actual owner-server item use
and entity interact remain pending. No signed chat/session bypass.
