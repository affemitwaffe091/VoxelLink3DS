# Native launcher acceptance matrix

This matrix distinguishes **ordinary Azahar and actual authorized server**
observations from isolated native proofs, neutral protocol fixtures and source
or host qualification. It does not claim physical N3DS qualification. The
application is a native Java-compatible client/launcher, not a JVM launch
environment. The only maintained memory configuration is New3DS 178 MiB.

| Category | Implemented behavior | Acceptance level / outstanding scope |
|---|---|---|
| First launch | Create private account archive, account chooser, resource guidance, playable version selection, storage checks | Exact clean isolated CIA startup and unsigned-resource refusal observed v78. Owner personally performs Microsoft device authorization; a new account was deliberately not solicited during these tests. |
| Account | Up to three title-private saved account slots, explicit selector/removal, profile label, token renewal, protected provider lifecycle, clear clock/TLS errors | Existing approved Java account repeatedly recovered in ordinary Azahar; secure-profile 779 and 778 accepted. Independent second account and removal have not been tested with owner authorization. No passwords, device codes, keys or tokens copied. |
| Download/install | Explicit verified official metadata, index, client JAR acquisition; bounded staged range/resume, cancel, storage preflight, repair/quarantine, separate optional nonmusical effects | v80 actual fresh source acquisition and V12 generation, all 38 files/receipt byte-exact. v81 actual partial official index recovery and V12→V15 migration, all 41 files/receipt byte-exact. V84 V15→V17 migration all 46 byte-exact in 79.5s, previous root retained. Original owner raw sources retained/restored. Host tests cover wrong range, cancellation, corrupt stage and bounded retained repair. |
| Data projection | Native version-specific block/item geometry, factual gameplay tables, animation, actor, UI/font and optional art catalogs | V12/V15 ordinarily generated on ARM in Azahar; V17 exact ordinary incremental migration also qualified. V16/V17 fresh generation and backward-compatible migration host/ARM-qualified separately. Approximations and explicit missing state/icon counts are documented in RESOURCE-OVERHAUL-MATRIX.md. Proprietary pixels/audio are generated from authorized source archives, never distributed in source/CIA. |
| Version browser | Official manifest/release/snapshot/search, exact adapter capability, compatible version metadata receipts, select or remove unused metadata; shared verified ABI for 26.4/26.4.1 | Real manifest 936 entries/105 releases and unsupported refusal observed v76. Actual official 26.4/778 and 26.4.1/779 secure sessions qualified. 26.3/777 and 1.21.11/774 are partial transport/registry adapters, not playable in ordinary build. No general arbitrary-version support. |
| Connection | Server list/edit/name/status/favicons, actual latency/count/version, automatic matching protocol, explicit cancellation/reconnect/error details, no automatic transfer or external action | Actual local status and both genuine supported protocol sessions qualified before asynchronous dial change. v81 exposed idle-login socket regression, v82 startup exposed main stack boundary; corrected source uses CPU receipt worker, GPU owner admission before asynchronous TCP and 8.7KiB main frame. v83 exact corrected startup and ordinary authenticated 779 join passed, actual signed Unicode /me received by server; cancellation raced completed join and remains unqualified. |
| Instances | Four independently named slots; create/rename/duplicate/retire/default-active selection, version preference, server list, settings, resources, local sandbox, storage usage | Actual v76 lifecycle + restart and v78 portable config export/import. VLE2 exact SHA256 file-list/content integrity before/after import host/ARM-qualified; VLE1 legacy identified, no fabricated checksum. No account data, proprietary base data or executable local script exported. |
| Resource packs | Per-instance ordered local stack, exact SHA256 archive identity, model/texture/blockstate derived generation, optional sound overlay, explicit review/activation; server offer/download and bounded texture/icon/sound stack/rollback | v78 genuine official Modrinth resource ZIP, native model projection, selected pack active during actual normal 779 session, disable/retire/restore. Isolated native two-layer model/texture precedence qualified. Prior V12+ exact compatible pack fallback preserves older verified visuals; cleanup protection conservatively retains referenced bases. Required unsupported server features are not falsely acknowledged; full server model projection and live world-preserving catalog replacement are not yet qualified. |
| Modrinth | Search/filter by selected resource version/loader, project details, compatible archive verification, optional .mrpack, inert overrides, coherent required dependency closure, reverse conflicts, enable/disable, removal/restoration, update markers and crash recovery | Actual v78 resource-pack browsing/download and SHA1+SHA512 match. Permanent regressions address Any-loader mixing, disabled archives in conflict check, multiple active versions, pinned reverse deps, corrupt receipts, interrupted marker transaction. Java archive installation is inert; no generic JVM/Fabric/Forge/NeoForge/Cobblemon execution claim. |
| Native extensions | Bounded local Lua HUD/FOV and keyboard shortcuts, independently negotiated native notice extension, inert static mod-data inspection | Native channel fixture and host/ARM qualification; enabled by explicit user choice only. No arbitrary Java runtime, unsupported mod impersonation, or external network action from local script. |
| Input/UI | Dual-screen native menus, controller remap, deadzone/rates/inversion, sprint/sneak toggle, touchscreen drag/resize/layout profiles, gameplay hotbar/inventory/keyboard/mod shortcuts, English/German | Actual v76 remap/drag/resize and settings after restart. Actual touch survival, inventory/recipe, creative and flight. Physical Circle Pad/C-Stick/buttons remain untested because user console is OFF. |
| Storage/recovery | Per-instance bytes/free-space, source cache, exact verified catalog cleanup, reversible prior repair data, local update history/maintenance log, interrupted-session marker | Actual v76 retired-instance cleanup and restart. Host tests exact source preflight, catalog integrity and protected referenced old pack roots; no unrelated files removed by program. |
| Updates | Anonymous project release lookup, verified checksum/CIA identity/178MiB stage, persistent integrity history, manual title installation | Host/ARM implemented. No new public release was issued, no actual newer online update staged, no publisher-signature or automatic/self-downgrade claim. |
| Standalone local world | Explicit small local sandbox with independent pose/world autosave | Not full offline Vanilla world generation, mob AI or survival simulation. Online normal server authority remains the main native gameplay objective. |

## Ordinary title installation

Build the exact integration checkpoint with the documented devkitPro ARM
compiler, libctru, Citro3D and configured portlibs, using the project's approved
public OAuth app registration. Run make -j1 cia; verify the package's exact
title, monotonic TMD and NCCH exheader 178 MiB mode. The same build produces a
3DSX, but a generic homebrew launch environment may not grant 178 MiB.
Use CIA and the normal title installer. Personally authorize the Microsoft
account, select/create the instance, select a supported resource version, then
Resources > Install/Repair. Keep generated catalogs on the user's own SD.
Normal connection checks server status and the supported negotiated adapter.
Do not install or launch anything on the currently-off physical console.

## Deliberate limits

No public repository push, copyrighted game asset redistribution, protected
music retrieval, external sign-in on the owner's behalf, or physical console
deployment is part of this assignment. Sound effects are bounded nonmusical
authorized samples. Public MC-Complex status was obtained; automated public
lobby navigation is refused under operator restrictions. Owner-operated
admission, if permitted by the operator, is not a result of private local or
neutral protocol tests.
