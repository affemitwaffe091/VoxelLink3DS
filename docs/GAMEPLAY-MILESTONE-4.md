# Milestone 4 — actual controlled integrated gameplay
Baseline v12/2fb83a3, separate voxel/gameplay-m4, original MIT project code.
No external assets, no copied server implementation, no public-server or physical access.

Run tests/run_gameplay_session.sh. It compiles actual normal ClientSession / GameplayControls /
protocol/world/mod integration with strict warnings and UBSan, runs a private loopback
session through the existing independently authored 779 fixture handshake and a new
bounded peer callback. The peer sends a 24-section original neutral column with exact
known cells and actual health/food/inventory/entity data. The client uses the same
touch and action control paths intended for the application. Peer verifies exact packets:
held slot 54, whole-stack pickup 18, start/finish 41, punch 46, use block 66, attack 1.
Client verifies authoritative server slot9 removal/cursor update, cumulative acknowledgement
before any block removal (sequence receipts do not mutate), subsequent actual block update,
placement update, entity removal, system chat and health18.5/food15. The fixture
is neither vanilla nor real multiplayer. It does not claim general survival semantics,
automatic crafting or prediction authority. Existing terrain fixture is untouched; P2 owns it.

Additive ControlFrame explicit attack_pressed + caller-selected attack_entity_id and punch_pressed
are available only outside inventory mode. No automatic entity selection, reach extension or
unrequested attacks. ClientSession::gameplay_vitals() exposes existing parsed values for HUD.
Actual v12 main unchanged in this worktree. Lead may wire these fields to explicit manual
UI actions only after suitable entity selection. Full normal integrated session test passed,
strict host UBSan, ARM make -j2 linked v12 plus changes (not installed).

## Physical keyboard qualification plan (lead only)
Use the verified installed candidate CIA identity/version and HOME Menu launching only,
after current physical workload has exited safely. Preserve v12 rollback and raw startup log.
1. Open from local demo, press SELECT. Verify 400x240 world and bottom console keyboard,
   no APT applet/capture fault. Do not invoke old software keyboard.
2. Touch digits/period/letters and symbol page, colon; verify displayed text equals the
   chosen private fixture endpoint. Exercise shift, backspace, X and B cancel. Cancel must
   not open any network connection. Repeat SELECT after cancellation.
3. Enter a known authorized private fixture endpoint. A or DONE submits ordinary status
   (no login). Verify status result and clean return to demo; malformed text is rejected
   without connection. Preserve screenshot and response evidence, omit credentials.
4. Repeat with empty text (no submit), 3 cycles of open/cancel, and clean START exit.
   If input mode is open while a fixture session streams, either pump bounded network
   during modal editing or deliberately close that fixture before editing. Avoid accidental
   movement/action on accept/cancel by consuming the modal frame. Observe no queue starvation.
5. For gameplay fixture, qualify L+Y inventory, touch ordinary slot 9, held hotbar selection,
   R-start + X-finish against the known target where the server independently sends receipt
   then mutation. Do not count receipt as block changed. Existing terrain fixture receipt
   only is a separate test. New dedicated peer currently has host-only automated driver;
   physical qualification needs explicit run mode/ordinary connection to the same neutral peer.
6. No public login, no borrowed credentials or unsigned chat fallback. Actual chat sending,
   recipe/crafting result actions and arbitrary component handling remain incomplete.

## Server container inspection follow-up
Previously active nonplayer menus were falsely displayed as cached player slots. Now the
actual server-owned container contents are rendered in a separate read-only 36-slot page,
up to 256 slots, with cursor knowledge, page count, bounded touch paging (y184..215,
left x<80 / right x>=240), and close via existing normal control. The caller should pass
controls.container_page() to inventory_console(game,true,page). Only ordinary player
inventory pickup remains actionable; unknown container type/rules and recipe result slots
are not silently made interactive. Background player inventory cache remains independent.
Tests cover 90 slots, partial final page, page boundaries and reset on new container.
The private integrated peer now opens a 54-slot server menu, sends a distinct background
player inventory update, verifies the client reads page 2 item slot53 and sends exact close,
then system chat. UI/control strict UBSan and full private TCP test passed; ARM make passed.

## Bounded UI responsiveness helper
TouchKeyboard::revision() increments on visible editing/state changes only.
The owner can skip consoleClear/draw on equal revision (force first redraw on entry).
UiEdgeLatch retains one whitelisted local UI edge across an unavailable render frame,
captures the original held/chord and touch coordinates, and expires after 100ms.
No gameplay actions or network requests should be queued through it; clear on modal/session
transition. Later edges do not merge chords; coalesced and expired counts are exposed.
Owner integration must capture at scan time, consume at render-ready time and not process
the same edge twice. Strict keyboard, UI, controls, private TCP regressions and ARM build
passed. This is a semantic host proof, not a physical latency measurement.
