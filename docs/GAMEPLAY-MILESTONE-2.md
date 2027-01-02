# Gameplay milestone 2

Adds a caller-owned per-frame control adapter. In normal integrated session,
pass the existing movement Input, R held (mine), X edge (use), explicit
finish edge (e.g. R+X, suppress use in this combination), inventory toggle,
close and touch edges. Reset the controller between session identities.
Call GameplayControls::update instead of Gameplay::update for network play.
Use action_failed for rejected actions, aim for crosshair/target display,
mining for status, inventory for bottom-screen state. No auto mining/attacking.
Release or aim change cancels a held mine (unless the server already changed
the block); explicitly finish only while the same target is held. Do not
interpret this as complete survival mining: actual block hardness and tool
rules are not yet available. No local speculative changes to remote world.

The bottom-screen player inventory uses a 9x4 grid at x=7..312 and y=30..165,
with 34px cells, slots 9..44; touch outside inventory mode at y>=180 selects
one of nine hotbar slots. Nonplayer menus are display-only until their
slot rules and component hash semantics are known. A separate bounded
46-slot player inventory cache consumes authoritative background updates
without replacing the currently active window. It is read-only and does
not authorize clicks. Unknown/malformed component patches invalidate it.
Keyboard submit is explicitly passed to the gameplay transport; signing
remains unsupported, no invented credentials/signatures.

Water coverage and floor slipperiness are additive BlockCell fields. Only
a caller possessing verified material metadata should populate water_height;
default is dry/unknown. Simple 20Hz water acceleration/drag/ascent/descent,
slipperiness-scaled movement, and sprint-jump boost are independent
approximations guided by Azalea travel.rs (source provenance previously
recorded in GAMEPLAY-MILESTONE-1). Full fluid surfaces, collision/step in
fluids, swimming pose, effects and authoritative movement attributes remain
unknown. Actual 779 state IDs/materials are not guessed.

Validation on DroidDeck: strict host C++17 -Wall -Wextra -Werror -pedantic
-fsanitize=undefined -fno-sanitize-recover=all, running test_gameplay,
test_gameplay_wire and test_gameplay_controls, all passed. ARM project make
-j2 compiled and linked 3DSX. Neutral fixtures only, no physical/public
server tests; no proprietary assets, new upstream code, or final license
choice. Lead owns CIA integration and physical tests.

## Follow-up native UX
`gameplay_ui.hpp` adds pure device-input normalization (bounded deadzone,
sensitivity, invert-y, swap jump/sprint), validated versioned profile text
(no implicit filesystem writes), a fixed-size touchscreen view, and
`inventory_console(game,true)` for the bottom 40-column console. The
existing touchscreen slot grid is shared geometrically (x7..312 and
y30..165). Read-only 2x2 crafting displays server inventory slots 1..4 and
output slot 0. No recipe prediction, unsupported item actions or simulated
crafting; output is not touch-actionable. The lightweight libctru software
keyboard is an optional explicit user operation and submits through the
existing chat intent only. Current 779 transport rejects unsigned chat;
the function returns rejected rather than claiming delivery.
Strict UBSan input/profile/slot layout/console tests and ARM build pass.
No physical UI test, no direct server or authentication.
