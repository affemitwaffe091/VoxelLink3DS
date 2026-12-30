# Reference research — 2026-12-29
Scope: native N3DS C++ Java-compatible multiplayer client, 400x240 first, legitimate Microsoft login, broad mod compatibility. Public documentation review only; no third-party code imported or cross-compiled.

## Primary sources and decisions
- Mojang release https://www.minecraft.net/sv-se/article/minecraft-java-edition-26-4-1 — 26.4.1, December 17.
- https://github.com/PrismarineJS/minecraft-data/blob/master/data/pc/common/protocolVersions.json — 26.4.1 protocol 779, 26.4 778, 26.3 777. Version listing confirmed; complete schema coverage not yet validated. MIT subject to source-specific provenance. Use host-side schema/data generation, not Node on device.
- https://github.com/adepierre/Botcraft/blob/master/CMakeLists.txt — explicit 26.4.1/779 build selection. C++17 GPLv3; reference for modern wire types, world state and gameplay, not wholesale adoption until licensing decision.
- https://github.com/adepierre/Botcraft/wiki/Mod-support — custom payload descriptors, raw payload handling; design reference only.
- https://github.com/PommeMC/Client — native Rust/Vulkan client, advertises 1.20–26.3, GPLv3-or-later. Reference for gameplay architecture, generated per-version data, server comparison tests. No proof of 26.4.1 or 3DS capability. Upstream describes porting behavior from decompiled game; review provenance before reuse.
- https://github.com/azalea-rs/azalea — MIT Rust client libraries; secondary reference for modular protocol/world/registry handling, no automation functionality needed for our game.
- https://github.com/GeyserMC/MCProtocolLib — MIT Java protocol library; independent interoperability oracle on host, not device runtime.
- https://github.com/Lea-fish/Leafish — older Rust multi-version client, architectural reference only.
- https://github.com/ViaVersion/ViaVersion and https://github.com/ViaVersion/ViaFabricPlus — GPLv3 ecosystem for protocol translation and version-specific behavioral differences. Reference only; no runtime proxy needed.
- https://github.com/SomeRandoLameo/mclib-3ds — 1.10–1.12.2, encryption/compression, no Microsoft login. Platform reference, not modern protocol base; respect upstream contribution policies.
- https://github.com/ClassiCube/ClassiCube and https://www.classicube.net/download/3ds — C engine with native 3DS backend; study compact meshes, graphics, UI and memory. Review per-file license and third-party assets.
- https://github.com/CrossCraft/CrossCraft — current Zig/Aether Classic client, GPLv2 terms as documented. Study runtime memory profiles, jobs and platform abstractions; not a modern protocol engine. Do not mix GPLv2-only and GPLv3 code without review.
- https://github.com/RSDuck/craftus_reloaded and https://github.com/RSDuck/Craftus3DS — native voxel rendering, visibility and controls. Check code and asset licenses.
- https://github.com/smealum/3dscraft — noncommercial custom license, historical reference only.
- https://github.com/PrismarineJS/prismarine-chunk — chunk storage/fixtures.
- https://github.com/PrismarineJS/minecraft-data/blob/master/doc/blockCollisionShapes.md — collision shape deduplication.
- https://github.com/FabricMC/fabric-api and https://docs.neoforged.net/docs/networking/payload/ — actual loader payload and registry mechanisms, version-specific. Do not claim unsupported capabilities.
- https://github.com/Patbox/polymer — vanilla-compatible server-side modded content.
- https://support.modrinth.com/en/articles/8802351-modrinth-modpack-format-mrpack — modpack manifests and dependency/asset acquisition.
- https://modrinth.com/mod/cobblemon — MPL2.0 code/binaries; check assets separately. Complex representative mod, not sole target.
- https://learn.microsoft.com/en-gb/entra/identity-platform/msal-authentication-flows and https://minecraft.wiki/w/Microsoft_authentication — legitimate device authorization and Minecraft service access. App registration/API eligibility remains unresolved; never reuse unrelated client credentials.
- https://www.minecraft.net/en-us/eula — branding, asset and distribution review.

## Engineering recommendation
Retain C++17/libctru/Citro3D. Generate compact version-specific packets and registries on host, cross-check independently with protocol references. Begin 779 and a controlled matching vanilla server. Add sparse 16-cube section storage, paletted block states, immutable meshing jobs and bounded uploads. Separate collision/physics from rendering; avoid greedy merge of incompatible UV, transparency and light. Resource pack resolver with bounded parsing, on-demand conversion, original or legitimately obtained assets only. For mods distinguish vanilla-compatible content, loader negotiation, data-driven custom assets and actual required client logic. Implement versioned extension handlers and honest compatibility diagnostics; arbitrary Java mods not implied. Support widely-used older modern versions once base is qualified.

## Gates
1. Freeze public reference revisions, check complete schema coverage and licenses, choose project license.
2. Confirm installed SDK dependencies and build memory mode; do not install during other QA.
3. Local authorized server status, login/configuration/play state fixtures, then read/render a real chunk.
4. Establish legitimate application authentication eligibility early; verify TLS and credential storage.
5. Controlled gameplay tests, resource packs, Fabric server-only mods, NeoForge/Fabric custom payload fixtures, selected representative client-required mods.
6. Physical 400x240 frame time and high-water memory tests; aim 30 FPS, 178 MiB application mode, not guaranteed.

Limitations: no repository checkout, exhaustive source audit, dependency build, auth approval, physical tests or license decision in this research pass.
