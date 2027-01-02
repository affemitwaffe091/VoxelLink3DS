# M5 gameplay and distance-dependent neutral entity presentation
Baseline 14cc9e2. Independent MIT implementation; no third-party model assets.
WoW3DS public documentation/release notes (https://github.com/ponuno/WoW3DS,
https://github.com/ponuno/WoW3DS/releases) describe tile streaming, custom
touch controls and reduced distant animation/skeleton cost. GPL project:
reviewed architectural ideas only, no source or assets copied or linked.
VoxelLink3DS actual entity registry/model schemas remain incomplete;
independent neutral visual proxies only, not a claim of vanilla character fidelity.

build_entity_parts takes caller-owned buffers and nearest-first deterministic
distance sort. Up to 256 input entities, output budget in parts (each 36
vertices for current EntityBatch). Reserve one part per visible admitted model,
6 near (<=12 blocks) animated axis-aligned limbs, 3 mid (<=24), 1 far;
unknown type remains one-box fallback. Default 48-block distance cull,
caller-supplied neutral dimensions/phase only. No gameplay hitbox or
authoritative position change. O2+UBSan host 96 moving neutral entities
10,000 frames ~6.042us/frame, 256 output parts, no malloc. ARM routine
stack report 4488B static + bounded std::sort stack; use static owner
input/output arrays. Physical renderer performance not measured.

Component-free ordinary player slots 9..44 now support left-click whole stack
swap with a different item ID. The exact changed-slot/carried hashed payload
is asserted in the wire test, and the private original TCP peer checks
touch click plus server-owned state/slot/cursor update. Same-item merge,
split, unknown components, recipes and nonplayer menu rules remain
unsupported; no local speculative inventory update. No genuine server/account.

Strict UBSan entity model/wire and actual integrated private gameplay session
tests passed. Full ARM build linked. No physical access, no publishing.

## Known-limit same-item merge (second increment)
Same complete component-free item in ordinary player slots can now merge only
if the owning session supplies an explicit item max-stack callback. It is
cleared on Gameplay reset; unknown or invalid limits, full target, oversized
source and unsupported components fail before emission. No shipped guessed
vanilla metadata; no source of exact 779 item limits currently established.
Left-click computes exact bounded amount, emits post-click hashed slot and
cursor remainder (empty when fully consumed), then waits for actual server
slot/cursor state without local prediction mutation. Neutral fixture item4
deliberately uses known max4 (not a Minecraft item rule). Wire tests prove
partial/full/unknown/full-target/oversized cases; actual private TCP touch
sequence verifies partial then full merge, no packet for unknown/full.
Strict wire/gameplay/control/UI/session tests passed; ARM build linked.
Recipes remain unsupported until exact registry/recipe and result semantics
are independently known. No native online identity or signed chat changes.

## Direct inventory packet / partial hotbar
Protocol 779 clientbound ID111 (network inventory index VarInt and Slot) verified
in pinned Botcraft packet metadata and independently reviewed factual index
mapping in InventoryManager.cpp at eb8e3da251681eb0486393fd7bdb20c0b713574c
(reference only, no GPL code copied). Network hotbar 0..8 maps player menu
36..44, main 9..35 same, armor 36..39 maps menu 8..5, offhand 40 maps45.
Direct updates retain per-slot knowledge even without a complete inventory
snapshot (actual HUD no longer shows all unknown). Unsupported slot components
invalidate that slot. Direct packet has no active window state ID, so do not
fabricate new click authorization; active player container needs a fresh
complete snapshot if changed via this packet. Other active menu unaffected.
Strict wire/gameplay/control/UI/private TCP and ARM build passed.
Owner-only vanilla server actual witness is a separate ongoing qualification,
not yet claimed by this checkpoint.

## Relative pose and velocity correction
Independent Gameplay::server_teleport_motion accepts validated low9
relative bits and bounded delta movement (blocks/tick). Low5 pose resolves as
before, bits5..7 add old velocity components, bit8 rotates previous velocity
by old-minus-new pitch around X then yaw around Y before component adds.
Factual semantics cross-checked against pinned Botcraft PhysicsManager.cpp
at eb8e3da251681eb0486393fd7bdb20c0b713574c; no implementation copied.
Unknown bits, nonfinite or velocity beyond current sweep model bounds
reject transactionally (no pose changes or fake acknowledgement). Initial
relative correction requires existing player state. Strict host correction
tests and normal private TCP regression and ARM build passed. Protocol
owner must wire this API into normal packet dispatch separately; no actual
high-flag vanilla witness claimed here.

## Real Vanilla click no-echo interoperability correction
Owner-only official 26.4.1 test independently observed successful pickup
server inventory stone3->[] but no new content/slot/cursor packet for 8s.
Pinned Botcraft InventoryManager.cpp (eb8e3da251681eb0486393fd7bdb20c0b713574c,
SendInventoryTransaction) documents the modern client projection model:
modern transaction has no separate click ACK; clients update their local
projected slots and carried value, server sends corrections if needed.
No GPL source copied. A new shared, independent pure prediction function
ensures wire changed-slot hashes and local projection use identical bounded
rules. Only supported zero-component ordinary player slots9..44, left click,
one empty/different IDs or explicit known-limit same-ID merge are projected.
After successful transport enqueue, retain projected slot/cursor marker;
last observed server menu state ID is unchanged. No server receipt or cache
knowledge is fabricated. A matching server echo clears that marker; a
divergent correction overwrites the observed value and disables subsequent
clicks until fresh full snapshot. Unsupported component/close/reset clears
projection eligibility. Server cache marks a predicted slot unobserved, not
authoritative. UI displays * for local projection. Additional clicks may
use the projected slots without waiting for a nonexistent receipt.
Private neutral TCP tests cover actual no-echo pickup then place back with
same observed state ID, exact wire bytes and matching corrections. Unit tests
cover divergent correction, fresh snapshot recovery and failed transport
(no local edit). Strict tests + ARM build pass. Actual owner server retest
must demonstrate pickup+placeback independently, not count client projection
as confirmation. Recipe/shift-click/complex components remain unimplemented.
