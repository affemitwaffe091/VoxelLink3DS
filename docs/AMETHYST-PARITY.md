# VoxelLink3DS native launcher feature parity

Reference: https://github.com/AngelAuraMC/Amethyst-Android and its public release
notes (2026-12-31). VoxelLink is an independent native C++ client, not an Android
JVM launcher. Preserve the 178 MiB N3DS-only mode, native PICA200 renderer,
400x240 game display, approved Microsoft identity, and ordinary HOME Menu
lifecycle. Do not copy Amethyst source or imply JVM compatibility.

| Feature | Actual v47 status | Remaining acceptance condition |
| --- | --- | --- |
| Account | Microsoft sign-in, profile, private title-save renewal | Multiple accounts, explicit selection/removal, physical persistence across restart |
| Multiplayer | Saved Java server list, status, add/edit/confirmed remove, 779 login | Complete ordinary gameplay: actors, sound, item use, inventory, menus, chat, real server compatibility |
| Version management | Native 26.4.1/779 only | Version manifest, isolated native protocol/registry adapters, installation/selection, compatible assets; never list an unimplemented version as playable |
| Instances | Four selectable slots with independent server/settings journals and persistent selection; original Default files preserved | Named profiles with version/resources/worlds and atomic migration; create, duplicate, rename, delete |
| Game assets | Direct official version metadata, asset index, client JAR and nine sound effects; exact size/SHA-1 checks, cached file revalidation, private host graphics projection | Native model/texture and gameplay-table projection, full relevant external asset selection, partial-file resume, storage accounting; never redistribute proprietary assets |
| Singleplayer | Per-instance persistent 48x48x32 three-block native sandbox, pose/hotbar, autosave and CRC journal | Vanilla world generation, authoritative local simulation, seed and game mode, import/export and wider world support |
| Resource packs | Local ZIP pack selection saved per instance, on-device static 16x16 texture projection for exact VFT4 base, reversible atlas update, server offer review | Full automatic base catalog generation, higher resolution, custom model/animation support, multi-pack order and verified server-pack activation |
| Mods/modpacks | Native registry/channel and host import foundations; per-instance native mods, bounded local Lua HUD/FOV extensions, local JAR/MRPACK/ZIP metadata library; live Modrinth category browsing and verified archive acquisition; required client file acquisition from .mrpack | Version-specific Java mod adapters; CurseForge API integration, optional file selection, configuration overrides, general dependency resolution, resource/model and gameplay integration; no false arbitrary JAR runtime support |
| Controls | Physical/touch input, settings, sprint/sneak, volume | Full remapping and editable per-instance touchscreen layouts |
| Rendering and audio | Native PICA200 + NDSP, existing adaptive workload; nine official effects can be decoded to PCM and used when routed | User graphics/audio options, actual actor visuals, broader sound mixing and physical sound validation, stable 10-minute physical session |
| Logs/recovery | Startup receipt; v42 numeric gameplay error | Bounded privacy-preserving local logs, user-visible diagnostics, crash recovery, backup/export |
| Updates | CIA and 3DSX built, external installation | Explicit version check, verified update package, recovery; no remote-launch automation |
| Java runtimes, JVM args, Forge/Fabric Java mods, OpenGL/Vulkan shaders | Not implemented by native architecture | Separate feasibility and functional native equivalents; exact arbitrary Java binary/mod compatibility is not a supported claim |

Completion means behavior demonstrated, not UI placeholders: native host
regression tests plus ARM/CIA verification and physical owner-approved
qualification on local controlled servers/worlds. The current public Java
protocol remains the only supported protocol until a different version passes
its own tests. The original 178 MiB launch/exit soft reboot is expected;
allow reconnect and verify HOME read-only before any further input.

Priority order: (1) reproduce and resolve v41 server regression; (2) reliable
vanilla interaction, actor visuals and audio; (3) instances and native version
management; (4) game assets/resource packs; (5) persistent local worlds;
(6) native mod adapters, controls, diagnostics and update management.

## v55 acceptance ledger (2027-01-01)

The preceding v47 table is a historical baseline, not a current acceptance claim.
Current base: v54 (6330d08), with v55 notice handling. Evidence lives locally
in `/var/log/voxellink-qa/` and `build/azahar-qa/`; keep account screenshots private.

| Status | Behavior and evidence |
| --- | --- |
| Practically verified in Azahar | Vulkan startup of byte-verified v55 CIA, existing account-ready state across v54/v55 launches, slot selection and local server list navigation by emulated touchscreen. |
| Practically verified against controlled synthetic TCP peer | Login/configuration/play; server title, subtitle, action bar and health/hotbar visible (`v55-dsu-gameplay.png`); sneak toggle and hotbar selection packet 54 (`v55-dsu-toggle.png`); unsupported container pagination and close packet 19 (`v55-dsu-chest-page2.png`, `v55-dsu-chest-close.png`). This is not a vanilla public-server qualification. |
| Implemented; host verified | Bounded system-chat and title component projection, including literal/extra components checked against official 26.4.1 codec bytes; expiry/reset; ARM CIA identity/version 3079, 178 MiB and ordinary ABI checks. |
| Partially implemented | Notice timing redraw, normal chat presentation under active action bar, actor appearance, audio, inventory and workstation interactions; prior v54 work remains subject to practical requalification. Four fixed instance slots, resource/mod import and native extensions exist; not a full launcher. |
| Missing | Signed online chat/commands, complete scoreboards, multiple accounts, named lifecycle-managed instances, generalized native protocol version selection, dependency resolver and full Java mod compatibility, comprehensive controller remapping. |
| Blocked | Public-server address is absent from inspected emulator server lists; existing account-ready state is not evidence of fresh authenticated gameplay. Desktop-wide input permission not granted; supported loopback Cemuhook touchscreen works without it. Controller-axis gameplay remains unverified. |

Next: immediate notice refresh and concurrent chat/action display, valid chest
transaction with server receipt, persistent named instances, then remaining
multiplayer gaps. Preserve existing authentication and GPU settings.

## v56 acceptance ledger (2027-01-01)

- **Practically verified:** actual emulated touchscreen editing of instance 3 to `Instance 3 QA`, persisted journal and display after restarting (`v56-rename-keyboard.png`, `v56-restart.png`). The four pre-existing slots remain isolated; creation/deletion/duplication are not yet implemented.
- **Practically verified, controlled peer:** simultaneous title/subtitle/action bar and multipart system chat (`v56-chat.png`), exact valid 90-slot chest display, touch pickup/return with server-authoritative slot/cursor corrections (`v56-fixed-pickup.png`, `v56-fixed-return.png`; `build/azahar-qa/v56-fixed-fixture.log`).
- **Fixed regression found by actual testing:** selecting a stack caused a crash before packet transmission when missing icons forced an 18px cursor label to truncate to two characters. Bounded fallback truncation now handles widths <=3. Both repeated clicks succeeded on the corrected CIA, with exact packet receipt and visible item restoration.
- **Host verified:** name journal defaults, persistence and torn-write refusal, UI navigation, framebuffer bounds including cursor fallback, notice revision/expiry. Corrected CIA version 3080, SHA-256 `0cdc6aabf14a0e172d27b4fe7d23b9cddb6f51c6758d79dd624ed1fa63474c70`; installed CXI byte match `e61d87c66154a4aa9cd6db27952bc5329232a1ab90056fb7dcb35d1ce472a76f`. GPU configuration unchanged.
- **Remaining:** actual online Vanilla server qualification, player visibility, asset projection for icons, audible spatial audio, controller-axis test, version compatibility and other unfinished v55 items. Plain text fallback remains when icons unavailable; signed chat and full component styling remain missing.

## Major six-programmer overhaul (v79 and subsequent integration)

See [current launcher/native feature matrix](OVERHAUL-FUNCTIONAL.md) for
specific actual versus host-qualified results. Earlier baseline tables above
are retained as history.

- Actual v76 instance create/rename/duplicate/retire/cleanup, controller and
  touchscreen remapping persisted across restart, official 936-entry version
  manifest, compatible selection and unsupported refusal.
- Actual v78 portable instance export/import, authorized native resource
  Install/Repair with existing source cache, real Modrinth verified resource
  archive download, native complete model projection for that supported pack,
  activation in genuine normal authenticated multiplayer, removal/restoration.
- Actual v79 ordinary native **26.4 / 778** as well as prior **26.4.1 / 779**
  secure-profile genuine server admission, saved account recovery, signed
  command, death/respawn, motion and disconnect. Other versions remain partial
  or unsupported; metadata alone does not grant playability.
- Subsequent integrated code adds bounded storage preflight, exact SHA256
  layered assets, version/root and cache repair, VSR2 Modrinth dependency
  receipts, coherent Any-loader closure, reverse-dependency protection,
  inactive/live distinction, recoverable package marker transaction, data-only
  mod inspection and staged updates. Neutral and ARM tests support these claims;
  newest ordinary emulator acceptance remains separately recorded.
- No arbitrary Java mod runtime, full offline Vanilla world simulation, or
  physical console deployment is claimed during this assignment. Public
  multiplayer status was checked, but automated admission was not performed
  under server operator rules. 178 MiB remains exclusive.

### Ordinary v80 standalone acquisition evidence

In the authorized existing-account Azahar profile, the three raw version source
files were staged reversibly outside their canonical names. Ordinary
Resources > Install/Repair fetched exact official 26.4.1 metadata, asset
index and client archive without development-only paths, then generated the
V12 native catalog from those files. All 38 derived files (12,873,472 bytes)
and the receipt exactly matched the independent host projection. Existing V7
was retained and the original source files were restored byte-for-byte. This
qualifies fresh resource acquisition and generation, not new Microsoft
authorization or a physical console installation.
