# Major launcher and native client overhaul — engineering status

This is an evolving implementation matrix, not a feature-complete claim. A
native ARM build or deterministic fixture is not equivalent to a genuine
authenticated server session, and Azahar is not physical New Nintendo 3DS.
Only 178 MiB application mode is maintained. No original account credentials,
owner resources, private save files, or test evidence containing identity are
part of this source distribution.

## Launcher

| System | Actual evidence / limitation |
|---|---|
| Fresh installation | v78 exact CIA installed to empty isolated Azahar title/SD, clean archive, account chooser and missing-data guidance; unsigned resource setup refused. Owner device authorization is separate and not automated. |
| Account | Existing authorized Microsoft/Java identity recovered repeatedly in ordinary v76–v80, genuine secure-profile server admission. Up to three title-private account slots and selector; individual multi-account onboarding/switching not yet live-tested. |
| Instance profiles | v76 actual create/rename/duplicate/retire/cleanup and restart. v78 actual portable export/import with exact settings; account data not transferred. Later VLE2 file SHA256 manifest exact before/after import, same-size corruption and malformed/traversal refusal host-qualified; legacy bundles identified without checksum claim. |
| Version browser | v76 actual official manifest refresh (936 entries, 105 releases), incompatible entry refused, 26.4.1 accepted. Later selected-version receipts, exact archive checks, version removal when unused. 26.4 / 778 genuine secure-profile session now qualified in v79; 26.3 and 1.21.11 partial, not playable. |
| Standalone resources | v78 ordinary signed-in native V7 generation/repair with authorized existing source cache; 37,376 bound visual states, 461 explicit unknown, 1,664 item icons, 21 factual tables, 22 approximate actor models. V12 host independently verified source: 37,825 visual states, 3 air, 12 unsupported moving-piston states, 1,685 non-air icons, 131 dynamic icon frames, 163 model variants / 30 gear IDs, 329 actual weighted visual selections, 22 facts, 2,414 Unicode glyphs. Actual ordinary v80 fresh acquisition from empty canonical source cache downloaded and verified the official metadata, asset index and 42,629,497-byte client JAR. Native V12 generated all 38 files (12,873,472 bytes) and exact receipt, byte-identical to independent host projection. Original source cache restored exactly; V7 retained. Actual v81 recovery from a 262,144-byte partial official asset index published the exact 626,816-byte file and migrated V12→V15: all 41 files (13,564,995 bytes) and receipt byte-identical independent host. V15 adds 190 actor models, 503 GUI sprites, 18 trim patterns/16 palette selectors and 51 painting variants; V12/V7 retained. Prior verified roots remain usable. |
| Storage/error recovery | Source and derived cache separated; exact receipt checks, safe explicit repair/retirement, missing-source detection, portable profiles, cancellation, typed local recovery logs; selected host regressions and actual v76 retirement. |
| Resource packs | Native V6 isolated actual ARM two-layer model/texture projection and loader validation, distinct priority verified: half-height model and highest green texture. v78 ordinary Modrinth MIT resource pack downloaded, native full-model projection, saved selection, genuine 779 server join with active projected pack, then explicit disable/retire/restore. Per-instance stack, ordered SHA256 source identity, no lost baseline states/icons; legacy static fallback explicitly limited. |
| Modrinth | v78 genuine ordinary public catalog retrieval, verified MIT resource-pack ZIP download. Code supports filtering, coherent same-loader dependency closure, required/optional and conflicts, enabled archives distinct from disabled, exact SHA1+SHA512 receipts, staged recovery, retirement/restore. Permanent regressions additionally cover VSR2 exact dependency metadata, previously pinned reverse dependencies, disabled receipt hash budget, verified before/after update marker transaction, and durable interruption recovery (no archive deleted). Current archive library is not a Java execution runtime. |
| Native data mods | Explicit local bounded static texture/model catalog inspection; neutral fixture production atlas binding. Java classes are not executed or extracted, arbitrary Fabric/Forge/NeoForge/Cobblemon not claimed. Optional native notice and local script extensions independently scoped. |
| App updates | TLS release check, exact checksum and CIA identity/178MiB stage, local history and explicit manual install. No publisher signature or automatic self-install claim. No new release published during work. |

## Native gameplay and presentation

| System | Actual evidence / limitation |
|---|---|
| Authenticated Vanilla | v75 ordinary genuine logs-to-stone progression; v76/v77/v78 real normal online-mode secure-profile local server. No relay and no disabled authentication. Public MC-Complex status only; operator restrictions prohibit automated gameplay/account sharing, so genuine public admission is owner-operated. |
| Signed chat | v76 actual two messages accepted and incoming signature verified. Signed command grammar and independent neutral encrypted TCP signatures implemented; actual native v79 26.4 signed /me accepted with no signature mismatch. |
| Protocol versions | 779 / 26.4.1 genuinely verified. 778 / 26.4 selected protocol transcript defect found by real server and corrected; actual v79 normal online-mode secure-profile official 26.4 session joined, signed command accepted, ordinary death/respawn, 5.125-block server-observed movement and normal disconnect. Public status only. 777 / 26.3 normalized partial legacy RSA transport, item/hash and chunk mappings; 774 / 1.21.11 partial factual mapping and terrain; production admission deliberately disabled for both. |
| Inventory/survival | v77 authentic offhand/armor equip/remove. v78 actual hopper deposit/withdraw verified in server NBT, grindstone 40+45 damage yielded server-authoritative repair to 24, 2x2/3x3 guide actual 485/1206 default-component recipes. v79 genuine Touch Quick bulk craft, creative 64 stone, double-jump flight flag/altitude and actual cow health reduction verified. v80 actual synchronized unlocked Recipe Book Fill1 and no-material ghost, no item grant on ghost; inventory restored. Broad inventory, cursor, recipe book and workshop predictors validated by neutral fixtures; unknown components conservatively limited, not all recipes or menus genuinely qualified. |
| Movement and interaction | Native server-observed abilities, environmental surfaces, contextual collision, tool and held-item routing, server reconciliation; VCS2 37,570 exact-reviewed static geometry and VMT5 dynamic mining host-qualified. Broader interactions and riding partial; current ordinary gameplay still needs practical testing. |
| Rendering | v77 actual textured cow/stand, held pick/drop/sign and real chest lid opening/closing (private absent-only legacy migration). v80 actual V12 Unicode sign, full leather armor stand and real shulker open/reclosed via ordinary container interaction. Native isolated PICA proof shows 22 models, variants, particles, daytime vs night sky-lit surface without dimming block light. Actual isolated proof6 163 approximate model variants/125 names; native PICA matched near/far fog and alpha blend ordering; found full layered leather actor vertex cap and corrected host/native source. Exact all models/poses not claimed. |
| World geometry | Managed projection derives native block-state models and transparent/animated surfaces from verified authorized client resources. Actual V12 leaves only 12 moving-piston states explicitly unsupported; portal and crop model proxies are present; models and item swatches can be approximate. No proprietary game art embedded in checked-in sources. |
| Sound | NDSP spatial bounded voices, expanded optional verified nonmusical effect metadata, bounded async decode/weighted choice, local/server overlay layering. Actual isolated native extended audio proof: OpenDSP, asynchronous decoded stone/wood short effects and two concurrent NDSP voices. Music, records, arbitrary sound definitions not implemented. |
| UI / controls | v76 actual touch drag/resize/remap and persisted restart; actual graphical version/server/account/instance screens. Later touchscreen Quick/One/Spread, configurable native shortcuts, German/English and accessibility-size layout; newer features require practical qualification. |

## Connection regression and recovery

Ordinary v81 introduced credential-free cancellable asynchronous DNS/TCP dialing.
Actual private local 779 status succeeded, but the first normal login was closed
by the server because the already-connected socket waited during lengthy material
admission. No player was admitted; no retry or weakened authentication occurred.
The next source separates read-only receipt and ordered pack verification onto a
cancellable worker, completes material admission with the GPU owner, and only
then opens the exact matching login socket. This correction was host/ARM compiled;
genuine integrated qualification remains a separate required step.

## Reproducing builds and installation

1. Install devkitPro ARM toolchain, libctru, Citro3D and configured 3DS portlibs
   used by the Makefile. Supply the project's approved public OAuth application
   ID through its documented build setting. Do not copy private session material.
2. Run `make -j1 cia` from the exact integration source checkpoint. Inspect the
   packaging verification output for 178 MiB New3DS mode and service permissions.
   The target produces both CIA and 3DSX; use CIA for ordinary Azahar or New3DS
   installation because a generic homebrew launch environment may not grant
   the required memory mode.
3. Install CIA using the normal title installer. Open through the title menu.
   First launch creates its own title-private account archive. Use the official
   Microsoft authorization flow personally, never share device codes or tokens.
4. Choose/create a profile, select a genuinely supported version, and explicitly
   use Resources > Install/Repair to obtain authorized files and produce native
   catalogs. Resources are version- and receipt-bound, not prepackaged.
5. The launcher can report and repair missing verified data. Only the user's
   authorized source archives and compatible optional packs should be acquired.
   Connect to an ordinary allowed authenticated server; no companion required.
6. Run `tools/check-overhaul-host.sh` with host jansson/minizip/OpenSSL/zlib
   dependencies. Optional owner-local client archive and exact version metadata
   inputs are explicit environment variables. Host fixtures are not production
   resources and are not an authentication bypass.

Exact checkpoint hashes, emulator screenshots and server observations are
retained in a separate private engineering journal. No public push or physical
console installation took place during this assignment.

Build packaging note: the installed host makerom produced TMD 4096 when
requested 4112 (including explicit component flags). Verification rejected it.
Revision 80 therefore uses independently verified monotonic TMD 5120
(major 5, minor 0, micro 0), while NCCH RemasterVersion and application
revision remain 80. Never install a lower or unverified TMD. Future builds use
monotonic major/micro fields until the local tool is separately corrected.

### Native startup regression after revision 82

Exact v82 CIA installed in Azahar but failed before user input and before
authentication, immediately after the stock NDSP startup marker. Actual
main-thread SP was 0x07FFFF70 near the historical lower stack boundary;
PC was zero and LR resolved to the newlib return after a successful TLS
getreent lookup. The linked main frame consumed 15,848 bytes, leaving
insufficient nested libc/NDSP headroom under the historical launcher guard.
The corrective source uses reusable owner-static modal/inspection/inventory
view storage and moves the 4KiB diagnostic histogram off the main frame.
The compile-time main stack budget is tightened to 12KiB. Genuine startup
and online admission still require ordinary emulator verification; no repeat
launch of the failing immutable build was attempted.

### v83 ordinary emergency correction

Exact immutable 7b54c59 starts in Azahar with the saved approved profile, no new sign-in, and genuinely joins the owner-controlled online-mode secure-profile protocol 779 server. The server independently reports one admitted player (21:08 CET). Main stack frame 8752 bytes vs failed v82 15848 bytes, and verified game-data admission completes before online TCP establishment. Explicit cancel attempt reached already-admitted Play; cancellation is not claimed as practically qualified. Actual touch Quick moved a neutral rich styled written book, deliberately unhashable by local prediction, to the controlled chest and back; server exact book NBT and slot receipts verified both directions. No invented hashes or local grant. Physical hardware remains off.

The same exact v83 then passed ordinary actual server stonecutter 3 stone to 6 slabs, Loom red stripe-bottom banner, and copper/sentry smithing trim. Lectern selection exposed missing fractional/protruding bounds (all 16 states); exact scoped host geometry fix is a later source checkpoint, not a practical result yet. All temporary fixtures and original inventory, equipment, position, rotation and selected slot were restored; server independently zero. V83 also passed native touchscreen signed Unicode `/me Grüß dich`, exact secure server receipt 21:18:16 CET, no signature error; normal disconnect zero online.

### v84 immutable build

Source e866ad8, CIA SHA256 `b81a9678ac801fb9f321703a91c715cd1ddb790b0d9d953b8fdb914e29452ce4` (3,588,544 bytes), CXI `83d5b91f2eab84779eee815c953aa941b0d8eb6815ce07f7b9dfc4b7da18bfe1`, 3DSX `603e68a563476ddf035afa0c1e3c86824af0d5416ce71bbb3ab432b5020deb62`; ordinary 178 MiB/TMD5124, all 28 service calls declared, exact ARM main 8,952-byte static frame. Unified interface host eleven executables and targeted ARM objects passed; V17 resource generator host and ARM passed separately; protected catalog receipt neutral test passed. Ordinary V84 installation/migration and new runtime features are ongoing and not inferred from build success.

Actual ordinary v84 startup and installation of exact CXI passed. One explicit Resources Install/Repair from existing authorized source cache migrated V15 to V17 in 79.5 seconds; all 46 files including receipt match the independently generated private host baseline byte-for-byte, old V15 retained. No repeat source acquisition or new sign-in. Subsequent combined authenticated rendering qualification is separate.

Genuine ordinary v84 secure 779 combined rendering demonstrated original kebab painting, textured oak stair block display, actual literal Unicode text display, turquoise custom-potion item display, server-origin heart particle sprites, ordinary-created filled map with actual received terrain/marker and two-hand viewmodel, and local custom skin full leather rear/front perspectives. All five temporary tagged fixtures and wall block removed/restored, exact original inventory/equipment/position/rotation/selection restored, normal disconnect server zero at 21:33:20 CET. This exposed three practical defects, not passes: server-confirmed armor trim remained visually indistinguishable from plain iron; original sun had an opaque black border square; lower-screen Map button did not activate despite validated touch. Renderer/UI specialists are correcting these in the next source checkpoint. No public admission or physical console claimed.

### v85 source freeze scope

Cancellable receipt and ordered archive checks, exact managed file set/generation filenames, CPU terrain preparation and exact receipt VFT digest before owner GPU admission/TCP, protected retired/legacy rollback roots, typed privacy-safe lifecycle logs, extracted launcher view helpers. Host actual V17 parser and six focused lifecycle tests passed; targeted native worker/owner main 9,000-byte frame. New deliberate rich mode0 actual prior-only neutral TCP cursor/slot correction, exact fractional lectern geometry and protruding wire, structured item component observation, hunger/use effects and movement attributes; actual neutral encrypted server links and coherent UI host/ARM qualification. Trim and additive celestial corrections independently host/targeted ARM passed, actual v85 qualification remains pending. Config-only/offline strict server full-model audited candidate preparation host/ARM passed; no owner GPU application or ordinary server-loaded ACK asserted. Current physical remains OFF.

Source aae0756 immutable v85: CIA SHA256 `df401ae95ff8a6936b2cea235982d030f336ffc01245c46b26c69d29e25f8026` (3,632,064 bytes), CXI `96d6f2b7a1f94c7fa3a0a4feeec8a096ee46262c6d79cf7b158213e5c7769361`, 3DSX `b188cbee636bc16c475bff9f034dccb3bce2e112465870da8816ffd586baf297`; ordinary 178 MiB/TMD5125, 28/28 declared service calls and 9,328-byte main frame. Exact join digest/cancellation regression passed before package. Actual ordinary installation and native startup saved account recovery passed, no new sign-in. Ordinary cancellation and genuine new gameplay qualification are separate ongoing observations.

V84 actual server details and Player Status passed. Ordinary sign placement reached actual server block data but the early sign modal left a stale lower HUD; held Book/Map shortcuts similarly did not open a visible editor/view. Normal emulator GUI stop/exit verified actual process absent and server zero; temporary inventory/position/rotation/air restored. No editor acceptance. Lower-only framebuffer publish and shared held-action availability guards are a subsequent source correction, not part of immutable v85.

V85 actual ordinary cancellation: checking screen, explicit Cancel once, ordinary server browser Cancelled, independent genuine server zero players 21:45:50 CET. The frozen screen did not show the exact preparation stage; no stage-specific cancellation claim. Subsequent ordinary join and affected workstation/inventory tests are separate.

### v86 urgent modal correction source

Bottom-only explicit framebuffer publication on changed modal pixels once per HID iteration; restored ordinary HUD on expired/interrupted modal; shared exact observed held Book/Map availability for both drawing and input; actual connection-phase notice; read-only item detail snapshots and sleeping-screen presentation foundation. Targeted host/ARM interface passed (main 9,428 bytes in specialist common); actual integrated editor/Map qualification pending. Bounded credential-free server model job source adds exact local/archive/ticket/config/instance/current CPU VFT guard, but ordinary model owner activation is not enabled. Existing V17 assets retained; no new generation needed for these UI fixes.

Genuine ordinary v85 secure 779 join after explicit cancellation and worker retirement passed at 21:47:19 CET, native Play, no new sign-in. This qualifies the prepared CPU terrain/receipt-bound async admission path on the exact installed v85. Native ordinary lectern targeting now passed after the exact 16-state fractional protruding geometry correction: page1 visible, touchscreen Next independently changed actual BlockEntity Page to 1 (21:48:23), explicit Take review/confirm gave actual writable book with both raw pages and cleared server Book/has_book (21:48:45). The lectern modal was visible and usable. Cleanup and further rich cursor tests follow separately.

V85 genuine ordinary rich-stack mode0 round trip passed with Quick OFF throughout. Styled unhashable neutral written book picked up from hotbar to actual server cursor, deposited in empty chest with exact rich NBT, picked up from chest (actual slot empty), then deposited to empty hotbar with exact original rich NBT and cleared cursor. Independently verified authoritative receipts at 21:49:21, 21:49:33, 21:49:45, 21:49:56 CET. This is general explicit server-directed no-prediction interaction, not a local fake hash/grant. Exact original inventory/equipment/position/rotation/selected2 and temporary lectern/chest/light fixture cells restored, normal disconnect21:50:34 and server0 at21:50:35. No new sign-in, physical remains off.

### V86 actual and V87 correction
The exact 178 MiB V86 ordinary CIA started normally, and the explicit connection
preflight showed its real preparation phase. One ordinary owner-local login
attempt ended in session authorization refusal while the saved account remained
ready; one separately authorized explicit retry succeeded, no renewed sign-in.
V86 actual server-authenticated iron armor trim regression passed with genuine
gold/spire and redstone/coast equipment, distinct rendered colors and two bound
trim overlays. Sun additive composition remains host/native-code qualified;
actual sky was raining, so no clear-sky claim.
The actual initial-world held Book/Map and Sign modals exposed a separate
generation invariant bug: initial world generation 0 is legitimate, but the
UI rejected it. V87 fixes all six affected modal owners while retaining exact
nonzero connection and stale-world equality guards. Six targeted host cases
and the native UI translation units passed; V87 ordinary practical editor
acceptance remains pending.

### Native Fabric compatibility workstream (not yet playable)
Per-instance Fabric preference is persisted in VLS6 with legacy VLS1–5 read and
Vanilla-default serialization compatibility. Explicit unqualified Fabric profile
admission is blocked, never silently downgraded to Vanilla. Public official
Fabric Meta 1.21.1 response (255 loader rows) and Modrinth Fabric API project
P7dR8mSH response (38 exact version rows) parsed under bounded host regression;
list choices do not establish native runtime support. Exact sorted archive
identity binds game/protocol/loader/API, mod ID/version/length and SHA1+SHA512;
generated factual NFG1/NFG2 payloads separately bind runtime witness. Compiled
module lifecycle/capability classification and active inert archive audit have
independent neutral host tests. Unknown requirements are unresolved rather than
guessed. No compiled native Fabric module yet admitted.
New streaming Minizip archive path accepts a narrowly bounded 192 MiB JAR,
64 MiB non-JAR and 512 MiB aggregate; host neutral 142.6 MB archive indexed and
selected lazily without inflating ignored bytes, ~13.6 MiB max host RSS. Actual
static importer reuses the same reader. Portable profile transfers use 520 MiB
bounded storage including receipts and configuration. Exact 1.21.1 Fabric channel
and registry fragment parsing/remap and official protocol work remain pre-play
foundations; no Fabric acknowledgement or 767 actual native admission claim.

V87 exact immutable CIA ea5f2d9: 3,701,184 B, SHA256
2b23e38bd50a7179e408ac6f00e8ae77906e208f84a995ea188d1f713a779b0e;
CXI ae558d8b67595fc220fdd2c9bb3b46a1b2af0431fbcd1404bb692f3f36407e05,
TMD 5127, 178 MiB and 9976-byte guarded main frame. Native install/start and
ordinary first authenticated 779 owner-local admission passed. The previously invisible initial-world modals now work: ordinary native
writable book multiline editing, explicit save and signing, held read-only
viewer, native front sign editing and explicit save (back unchanged), and
actual held map preview with all 16,384 observed pixels passed against
independent server receipts. Controlled fixtures were restored, and the
normal disconnect left zero online players.

### Actual development-time Fabric reference
The matching official 1.21.1 Java server with Fabric Loader 0.15.11 and Fabric
API 0.116.19+1.21.1 booted in a separate loopback development directory with
online-mode and secure profile configured. No player account/login was used.
An original lightweight reference mod's actual runtime exported registrations,
StateManager order/defaults, shape/mining/interaction facts, recipes, components,
and tags from the real initialized environment. NFG4 contains 26,690 exact
ordered states, 78 registries, 720 tags and explicit unknown cases, 2,280,793 B.
The source report SHA256 is
333e9701686c6da651c8182adbabc455ea08b54476dcd7cd74640085d596d526.
Native host launcher independently audited both exact active archives,
verified the reviewed VNF receipt and installed the NFG payload transactionally
into an isolated managed root, then parsed it with the native fact reader:
26,690 states, 78 registries, estimated retained 6,943,618 B. This is a
real matching runtime witness, not an actual native modded server session.
The independent neutral encrypted TCP protocol767 fixture passed ordinary
secure login/config/chunks/movement and legacy full-stack inventory wire.
Production 767/Fabric admission remains explicitly incomplete.
The exact launcher profile UI actions (save first, target-bound loader/API
metadata, pinned API dependency review, cancellable archive audit) and native
main/draw/worker objects compiled; main frame 10,000 B, host metadata/receipt
and actual reference installation qualification passed. Ordinary emulator
qualification of the new Fabric launcher UI is pending.


### V88 preparation and earlier-protocol boundary

The combined Fabric preflight verifies the complete reviewed NFG4 receipt
and actual active archive set, using the same open verified lazy archive for
visual preparation. On the original 1.0 reference it prepared six native
state bindings, two item icons and one additional terrain tile, with 5,616 B
of estimated retained external visuals. Native VLS7 explicit key bindings,
custom native menu and status primitives are bounded and generation-checked.
The exact 1.1 development reference independently produced 26,698 ordered
states, 1,292 official recipe records and 889 matched crafting definitions;
its original custom switch and compatibility identity handshake are not yet
qualified in a native authenticated modded session.

Private 767 candidate authenticated through the real official local secure
session process and was admitted to the server, but disconnected at terrain
decode. Four separately generated actual official chunk codec payloads
revealed and validated the old BE64 light mask format. The corrected
candidate passed those replays but a subsequent actual authenticated server
admission still failed on another chunk edge; terrain and gameplay therefore
remain unqualified and ordinary production admission remains disabled.
Temporary test profiles and the isolated server were retired normally.

An independent native 178 MiB skeletal rendering proof demonstrated numeric
bone animation and additive celestial blending on PICA with actual pixels;
this is not evidence that arbitrary downloaded mod code executes.
