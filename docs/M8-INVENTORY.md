# M8 inventory/container implementation

Generic storage QUICK_MOVE and SWAP use exact installed official 779
ContainerInput IDs 1/2. Only exact known generic 9-row-width storage layouts,
empty complete cursor, full component-free bounded snapshots. QUICK_MOVE uses
verified max stack and merges first, then empty slots, storage forward/player
reverse. SWAP explicit hotbar target 0–8. Shared projection computes changed
slots for wire and local application; no fabricated state or ACK. Full
component-bearing/unknown stacks and unknown menu policies remain blocked.
Strict wire and normal ClientSession TCP test validates exact multi-slot packets,
no-echo chains and actual peer correction; ARM compile passed. Actual official
owner-local server verification is a separate pending milestone.

Furnace, blast furnace and smoker exact type IDs15/11/23 and slot count39
establish player inventory mapping (3 storage +36 player), ordinary player
slots and known output/input removal with empty cursor, not insertion until
exact per-slot eligibility is available. Property ID20 public official STREAM_CODEC
witness 05000204d2 (window5, key2, value1234) decoded as VarInt + signed shorts;
bounded active menu properties exposed and stale/closed states rejected. Furnace
cook progress displayed from known properties 2/3. Strict exact wire, neutral
TCP regression and ARM compile; actual server qualification pending.

Optional exact furnace slot eligibility (`FurnaceRules` VFM1, local reviewed
cooking recipes and actual cooking_fuel components) allows known input/fuel
ordinary clicks with actual cursor stacks and standard hash projection.
Unknown/wrong menu or slot remains refused; result remains server-owned.
Private 14-row local table includes representative iron, beef, coal/charcoal
and oak plank fuel; no remainder or arbitrary modded recipes presumed.
Strict wire test confirms slot eligibility and no guessed same-item stack limit;
ARM compile passed. Actual full smelting loop still needs server witness.

Bounded durability observation: exact official local 779 DataComponentPatch
public codec witness `0300030702ac0204` (damage7, max damage300, Unit
unbreakable); max stack ID1 verified registry. ItemStack now stores explicit
patch flags and known values, unknown additions fail transactionally, known
removals separate. Component-bearing stacks remain incomplete for click hashing,
not falsely encoded as empty patch. Equipment parser can consume public stack
metadata when shared read_slot is used. Known patches display numeric item ID;
strict wire/truncation/ARM pass. Full hashed components not yet implemented.

Exact bounded component hash projection: installed public HashOps and
HashedPatchMap codecs independently established integer CRC32C over type byte8
plus little-endian 32-bit value (multiple neutral samples) and Unit constant
c574b4c8. Hashed wire map serializes known additions and removals, not guessed
unknown components; compatibility predicate separate from component-free
`complete` used by tool/recipe semantics. Ordinary pickup/swap and generic
transfers preserve complete known component values; merge requires equal patch
and trusted max count. Strict exact wire test and ARM compile; actual damaged
stack click witness still pending. Unknown additions/removals hold safely.

Actual owner server confirmed raw iron and coal insertion and autonomous fuel
consumption, ultimately one iron ingot produced; client intentionally rejected
stale projection on conflicting fuel slot update. Menu now explicitly indicates
normal close/reopen when authority is stale. Strict fixture validates autonomous
fuel conflict, safe refusal, ordinary close/new OpenScreen/full content, then
output collection and transfer. No speculative state ACK. Actual full-cycle
collect after re-open remains the next owner-server qualification.

3x3 crafting table type13 + exact 46 slots: actual result0, inputs1..9,
player10..45. Grid input ordinary click and server-owned result with known rule;
collection consumes exact one-count reviewed ingredients, no remainder assumed,
changed-slot list includes observed result and all used grid slots, cursor
gets server result. Local VCT1 generator supports shaped translation/mirror,
shapeless multiset and bounded recursive local tag closure, explicitly reviewed
names, homogeneous tag alternatives, no unsupported component/remainder or
mixed variant guesses. Actual private metadata 8 recipe names /36 candidate
variants /39 patterns (furnace, wood/stone/iron pickaxe, bread, chest, ladder,
bucket). Strict generator and all real local table rows; exact neutral 8-input
furnace-result packet and player hotbar mapping, normal TCP regression and ARM
compile passed. Actual owner server 3x3 collection witness pending.

Server recipe discovery and stonecutter: actual installed official public
UpdateRecipes ID137 neutral witnesses establish property-set name/direct IDs,
ordered selectable ingredient holder sets and Item/ItemStackTemplate displays
(types4/5, component-free). Transactionally bounded map/list parsing; unknown
display invalidates previous catalog rather than shifting selectable indexes.
Named holder sets require current exact registry tag callback (-1 unknown;
unknown membership blocks entire filtered selection). Exact stonecutter type25
38 slots input0/result1/player2..37; explicit filtered server recipe button
ID17, actual result required to match selected display; one-count input and
empty cursor only, changed hashes clear input/result and carry observed output.
No guessed discovery or server result. Strict official neutral payload/token
fixture validates selection, actual peer-shaped result and output transfer;
ARM and normal TCP prior regression pass. UI exposes count and explicit option
API; owner main must bind exact tags and give selection control. Actual server
ID137 and stonecutting not yet qualified. Other display/component types hold.

Brewing stand type12 exact41 slots: bottles0..2, reagent3, fuel4, player5..40.
Actual server recipe-property sets (`brewing_inputs`, `brewing_reagents`) and
reviewed local brewing_fuel component gate eligible inputs; bottle slot cap1,
unknown/custom potion metadata held. Base potion contents component54 exact
public installed codec neutral samples water0100000000 and awkward0103000000;
local VPH1 table all48 exact registry IDs and corresponding public HashOps
observations. Bind after session reset with verified source/file hash, no
proprietary material exported. Actual potion IDs/hashes preserved through
ordinary click; custom colors/effects/names and unknown removals unsupported.
Brewing result remains server-owned; autonomous correction invalidates stale
menu, normal close/reopen refresh required as with furnace. Exact neutral
wire includes bottle/reagent/fuel, actual server-shaped potion change, strict
loader/ARM/TCP regression passed; genuine brewing not yet qualified. Brew/fuel
local VFM1 now 15 rows including verified blaze powder. UI displays actual
brew time/fuel and ordinary eligible slots.

Optional 3x3 remainder projection (VCT2 backward-compatible VCT1 loader):
explicit reviewed default `minecraft:use_remainder` simple item ID only;
requires single-count ingredients so each remainder can be put in the vacated
input slot, no inventory overflow or implicit item transfer. Exact per-pattern
remainders preserved through mirror/translation/shapeless sorting; output is
still server-observed, changed-slot hashes contain returned items rather than
false empties. Actual local metadata 47 patterns /41 variants including cake
(three milk buckets -> three empty buckets) and honey bottle recipes (glass
bottle), strict exact local rules and neutral wire/ARM; real server remainder
collection pending. Unknown/complex remainder and stacked inputs held.

Smithing type22 exact40 slots template0/base1/addition2/result3/player4..39.
Reviewed local 9 netherite `smithing_transform` recipes in VSM1, direct tag
membership and explicit default template/addition; component-free or exactly
known damage-only base. All three input stacks must count1; observed actual
hashable output matching result identity, no fabricated component transfer or
trim semantics. Ordinary input pickup/place, output click clears three input
slots plus result, actual cursor gets observed output. Strict exact neutral
netherite-pickaxe wire, loader actual 9-row metadata and ARM/TCP regression.
Actual server smithing witness pending; unknown transforms, trim, enchantments,
complex patches, stacks/remainders, anvil/enchanting/villager menus not claimed.

## Integration ordering and qualification status

Chronological commits on isolated `voxel/inventory-m8` from c54f0a6:

- 7b192bb generic storage shift/swap: genuine owner-local server verified.
- 1c42052 furnace property and output/player clicks; 869842a exact input/fuel:
  genuine owner-local smelt, collect, reconnect and persisted inventory verified
  after normal close/reopen on autonomous fuel conflict (6ada59c).
- 8df5444/b36647e durability observation; 63b524f exact known patch hashing:
  public codec witnesses and host/ARM, actual damaged-stack click pending.
- 64c490a 3x3 menu; 66f6900 VCT2 simple known remainder support: exact local
  rules and neutral wire/ARM; actual server 3x3/remainder witnesses pending.
- e3504a1 server recipe catalog/stonecutter; b7c9249 brewing with base-potion
  hashes; smithing final: neutral public codec / actual local metadata, host
  and ARM; genuine live menu qualification pending.

Known limits: unsupported component additions and unknown removals, signed chat,
unknown dynamic registry/tag identity, complete recipe book, stacked ingredient
consumption or complex/conditional remainders, shift/swap outside exact generic
storage, drag/double-click, anvil/enchanting/merchant trades, smithing trims,
custom potion effects/colour/name, special menu policies. Unknown results must
not authorize user actions. No publication or physical console operation by this
specialist; owner lead integrates and controls all hardware/server slots.

## Anvil rename-only follow-up

Exact type9/39 slots base0, secondary1, result2, player3..38. Explicit typed
ASCII 1..50 character rename ID49 through `Gameplay::request_anvil_rename` /
`GameplayControls::submit_anvil_rename`, no automated rename. Only single base,
empty secondary/cursor, actual server result with exact requested literal
name and unchanged other known components, actual property0 level cost 1..39
and independently observed sufficient XP authorize result click. Projection
clears base/result, gets actual hashable output, and invalidates local XP
knowledge until next authoritative XP packet. No repair/combine/enchanting
or rename removal inference. Actual public installed neutral custom_name6 /
repair_cost19 patch codec and literal HashOps hashes (ASCII marker12 + LE32
UTF-16 count + LE16 code units, independent CRC32C) verified. UI exposes cost
and actual result name; main owns app-native keyboard invocation. Strict
exact neutral rename/output packet, XP/cost gating, normal TCP regression and
ARM compile pass; actual owner-server anvil witness still needed. Unknown
styled/non-ASCII names, complex components and unsafe combinations remain held.
Packet content snapshot temporary moved from fixed stack array to bounded
heap vector (max256) as richer fixed-size component metadata increases native
stack size; measured ARM apply moved from 24,968 bytes to the reported smaller
stack usage. No physical or live server access.

## Rich item metadata stack audit

Measured exact candidate production ARM `-fstack-usage` with normal project
ARMv6K/O2/no-RTTI/no-exception flags. The previous packet decoder full content
snapshot was 24,968 bytes; bounded transient 256-element max heap vector
already reduced that to 464 bytes at anvil checkpoint. Two remaining concrete
stack regressions introduced by rich ItemStack: `InventoryView` inline 50-cell
array inflated `inventory_console` to 8,208 bytes, and inline two 9-stack
crafting/remainer arrays inflated even movement events (~2.7 KiB/event frame).
Changed only these bounded layouts: 50-cell vector retains same logical size
and UI indexing; crafting payload vector cardinality exactly one only during
explicit 3x3/smithing, empty for ordinary control/movement. No persistent heap
or unbounded growth. Exact ARM before/after: inventory_console 8,208→2,032 B;
prepare_craft_take 3,248→1,504 B; request_click 3,112→1,392 B;
Gameplay::update 2,712→992 B. The remaining largest inspected production TU
frame is inventory_console 2,032B; packet apply remains small. Owner main also
benefits because returning InventoryView no longer embeds 50 large cells.
Strict malformed zero/multi crafting payload cardinality, exact wire, UI and
normal ClientSession TCP tests pass. No physical or live server access.

## Villager trading follow-up

Actual installed official 779 MerchantOffers ID54 and SelectTrade ID52 public
neutral codec witnesses with two ordinary offers; base costs, optional second
cost, actual result, out-of-stock, uses/max, XP, signed special/demand, float
multiplier and villager level/XP/restock observed. Cost formula matches public
`MerchantOffer.getCostA` witness: base3,demand4,multiplier.25,special−1 →5;
base5,demand2,multiplier.1,special+2 →8. Requires exact local stack max to clamp
and refuses unknown price. Bounded max256 offers; only default empty item-cost
predicate and component-free results supported. Unknown offer shape invalidates
entire prior catalog, not silently shifted indexes. Exact menu type20/39 slots,
input0/1, result2, player3..38. Native top row left/right browse local only,
center touch selects explicit server offer; no automatic purchase or autofill
prediction. Actual server input and matching result receipt required, scoped
single transaction with exact input counts and empty cursor; changed hashes
clear used input/result, carry observed result. Bulk/repeat, swapped cost slots,
unknown components/complex predicates remain held. Actual new full menu state
or ordinary close/reopen required if autofill conflicts with previous no-echo
projection. Strict official neutral one/two-cost and out-of-stock wire tests,
truncation/unsupported invalidation, explicit touch, normal TCP regression and
ARM passed (apply stack 672B; no large local arrays). Real villager server
qualification still pending; no physical/server interaction by this agent.

## Consolidated later Vanilla inventory batch

This batch is implementation and offline qualification, not an actual new
Vanilla server acceptance. Existing actual chest, furnace, crafting and pickup
receipts remain separate. The pinned installed 26.4.1 protocol 779 public codec
and component/registry reports are the factual basis; no proprietary source,
metadata archives, game assets or raw decompilation is included.

- Enchanting menu type14/38 slots, exact properties 0..2 costs, 3 seed, 4..6
  clues and 7..9 levels. Explicit top-row option touch emits ID17 only after
  actual offer, current XP, sufficient lapis and reviewed enchantable input.
  No local enchantment, XP or lapis result is manufactured. Component13 and
  46 bounded enchantment maps support exact current registry-name hashes;
  map encoding CRC32C marker2, unsigned sorted LE32 key/value hashes, marker3
  verified against public neutral hash/wire oracle (two-entry hash1db8ae84).
  Bind `set_enchantment_name_query` to exact current session enchantment IDs,
  not stale data. Unknown names/components remain read-only.
- Simple anvil one-material repair and same-item combine with actual cost
  and actual result validation. Reviewed max durability/repair material table,
  quarter-durability repair and 12% combine bonus. No enchanted combine,
  multi-material, complex rename/repair or speculative output.
- Ordinary explicit left/right drag mode5 start/add/end, no mutation before
  end; bounded selected slots and exact changed/cursor hashes. Corrections
  retire active selection; normal menu close/reopen refreshes state. This is
  generic storage and player main/hotbar only, no creative cloning/equipment.
  Lead maps `ControlFrame.drag_pressed/held/released/one` to deliberate touch
  gesture. `shift_click` and `hotbar_swap_index` are explicit tap modifiers;
  player mode1 only verified non-equippable items in slots9..44, mode2 swaps
  ordinary player main/hotbar only. Chest behavior retained.
- Known crafting result projection decrements each ingredient one at a time.
  If every used ingredient remains and no remainder applies, the unchanged
  previously observed result stays projected, never a new inferred recipe.
  Binding still requires exact reviewed rules and real observed result.
  Remainder-bearing patterns conservatively require single-count ingredients;
  no remainder overflow into storage, arbitrary recipe book, bulk shift-craft,
  or dynamic special recipe prediction.

Private local table inputs (bind object lifetime to gameplay/session):

| File | Rows | Source fingerprint | Table SHA256 |
|---|---:|---|---|
| enchant-rules-local.vet (VET1, EnchantRules) | 77 | 904f6c4bc927c460a618c499174377dcb70ce022494e7eef1451fb20ed2b7399 | 5a65b1cfa5ce1bbfd51e23647f72abd103f908dc92af1f2dcc652612f7c1fb46 |
| player-transfer-local.vit (VIT1, PlayerTransferRules) | 1601 | db8233524ad73cca979d9bfc7bee5c1af4f6057bd71bed1c24df26657a794d9d | 4d2284f643a0e858cecd3de41ee7c8ef1a26c80dd956671d557a6584f487934f |
| anvil-repair-local.vra (VRA1, AnvilRepairRules) | 255 | 79edf1220ea8dcc70e097b46906e6097e0aba05362824e4acce4908cb3b00eab | 2f2e9f7ca65ae991ad1c2b95aec537f3fcedad2821693500a5d02b337648cf7b |

Use each `.load(bytes,size,779,source_fingerprint)` then `.bind(gameplay)`
with the matching private table and supported server version. The generators
independently project the exact local component reports, resolve repair tags
and reject unsupported cases. Files are in ignored build/ and not published.
Other unsupported menu families and arbitrary item components remain held;
new actual enchanting, repair, drag, repeated crafting and villager acceptance
must be established separately in the next coordinated broad qualification.

Strict UBSan gameplay wire, controls, UI, movement/state, grid and table
rules, three exact local table/hash tests, generator and normal ClientSession
private synthetic TCP tests pass. Actual ARM strict affected translation units
and full native ELF/3DSX link pass; largest measured affected frame 2,680 B
(inventory_console), request_click 1,968 B. No console or genuine server test.
