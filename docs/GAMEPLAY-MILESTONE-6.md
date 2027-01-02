# M6 gameplay — exact 779 actions and local registry limits
Baseline a266c8d, no physical access by this worker.

The owner-only official Vanilla 26.4.1 metadata inspection (P5, javap enum
and normal generated packet report, no copied implementation) established
PlayerAction enum START0, CHANGE_DIRECTION1, ABORT2, STOP3, DROP_ALL4,
DROP_ITEM5, RELEASE6, CANCEL_USE7, SWAP8, STAB9. Corrects prior cancel/finish
encoding (old 1/2 was wrong; creative start0 success was unaffected).
Protocol packet IDs 41 player_action and 128 take_item_entity verified in
actual report; prior reference packet tuple likewise. Drop uses explicit
ordinary selected known item, status5 single or4 entire stack, dummy zero
position/direction/sequence (non-block action), no local decrement or retries.
Owner actual server test remains separate, neutral fixture confirms exact
packet and authoritative slot change. Pickup notification stores item entity,
player entity, amount only; no fabricated inventory change or entity removal.
Potential partial pickup and other players kept distinct.

Selection outline uses exact current loaded selectable shape, 12 edges
per box, max96, small outward epsilon, no stale/unloaded target and no partial
output if buffer too small. Caller renders via ordinary PICA path;
host tests check full cube, half slab and stale rejection. No physical overlay claim.

Local stack-limit tooling takes explicitly supplied authorized generated report,
checks all item IDs unique, bounds files/paths and records unknown as absent.
VSL1 format binds protocol and exact source SHA-256, sorted numeric ID/limit
records, runtime transactional validation. Caller must independently verify
table SHA and session item registry identity before binding; no automatic
vanilla assumptions for a modded server. StackLimits::bind(game) retains a
caller-owned lookup; owner must keep it alive and rebind after session reset.
No raw reports or table included in tracked source. Private owner-generated
26.4.1 table 1686 known / 0 unknown, 10160 bytes; source digest and table digest
recorded in private ignored build receipt. Exact server stone item1 limit64.
Neither this table nor static vanilla limits authorizes arbitrary component
patches (existing click guards retained).

Strict UBSan gameplay/control/UI/wire/stack-limit/actual TCP fixture tests
and ARM make passed. MIT independent implementation; no third-party code,
game assets, public gameplay, or official account operations. Actual vanilla
drop/pickup and physical outline qualification remain owner-specific milestones.

## Secondary click and actual local stack table verification
Extended shared bounded predictor to ordinary component-free right-click:
empty cursor takes ceiling half, empty slot receives one, same item receives
one only with trusted exact stack limit and space. Different-item secondary
swap, recipe slots, shift-click and complex components stay held. Existing
left-click semantics unchanged. ControlFrame.secondary_click explicitly
selects button1 for inventory touch, owner may bind L+touch; model does not
invent input. Exact hashed changed-slot and cursor payload asserted, private
TCP peer validates two no-echo right-clicks (split then restore), no state
ID fabricated, and normal correction behavior remains. Optional local
stack-limit host test loads generated 1686 records with exact caller
source digest and confirms stone ID1 limit64; private reports/table not
shipped. Strict tests + ARM build pass. Actual recipe result/crafting still
requires exact recipe and result prediction semantics, not inferred from
item components alone.

## Manual 2x2 crafting inputs (server-owned result)
Ordinary zero-component player crafting input slots1..4 now accept existing
bounded left/right click rules, but result slot0 is still held. Input click
updates only the projected input/cursor and invalidates recipe-result knowledge;
no recipe output is guessed or included in changed-slot hashes. Server
content or slot0 packet marks the actual result known. UI has explicit input
hitboxes x8..71/y0..27 (32x14 rows), output at x88..135; unknown result
shows ?. Result is read-only until exact recipe consumption/remainder semantics
qualified. Neutral private TCP test places one input, peer returns a distinct
real packet result, removes input, peer returns empty result, restores item.
Strict gameplay/control/UI/wire/private TCP and ARM build pass. Owner official
26.4.1 test can use exact report IDs oak_log175, oak_planks75, but actual result
must be observed from the server; no raw reports or guessed recipe data stored.

## Observed Vanilla drop and local no-echo projection
Owner official server test independently confirmed stone3->stone2 saved player
inventory, item entity spawn and dropped-stone statistic1 after explicit
drop packet; client received no decrement echo. This matches the modern local
projection model. After successful send, decrement a known hotbar stack (or
clear whole stack) in local projection only, mark it *, keep last observed
state ID and mark authoritative cache unknown. No predicted item entity,
pickup or server ACK. Repeated explicit user drops are bounded by projected
count, no automatic retry. Matching correction clears marker; independent
isolated drop slot correction with state ID can replace count (e.g. pickup)
without invalidating unrelated click authority. If later click depends on that
slot, normal conservative click-correction behavior applies. Partial direct
hotbar observations also support separate bounded nine-slot projection.
Strict tests cover single/whole/no-empty-drop, authoritative correction,
and exact private TCP fixture. ARM build passes. Actual movement pickup
qualification remains with owner server specialist.

## Single verified recipe result collection
Actual owner official 26.4.1 host preview confirmed one oak_log (item175)
in input1 and genuine slot0 oak_planks (item75) count4. Independently
inspected normal licensed server recipe metadata: shapeless single
oak_logs ingredient, output4 oak_planks; oak_log no remainder component.
No raw recipe or game asset imported. A caller-owned verified rule callback
can now authorize a narrowly scoped output click: complete player menu,
server-observed result, exactly one known input count1, three empty
known grid slots, empty cursor, left button, exact rule returns true.
No default hard-coded vanilla/modded recipe. Encoder sends changed slots0
and consumed input both empty, carried observed output. Local projection
after successful send only, no ACK or authoritative state ID fabricated.
Unknown rule or output, multipart input, remainder, multiple crafts,
nonempty cursor, right-click output, and unsupported components reject.
New server correction or full snapshot remains authoritative. Touch output
is actionable only when verified rule accepts; projected empty result is
marked and cannot be collected again without a new server-observed result.
Private TCP test validates exact output packet and subsequent placement
into ordinary inventory, strict host/ARM build passed. Actual owner server
collection and saved output inventory still require separate qualification.
