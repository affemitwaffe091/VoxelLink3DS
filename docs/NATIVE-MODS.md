# VoxelLink3DS v45 native extensions and package library

The Home > Mods page enables four compiled presentation extensions and a local
Lua extension. Each instance has its own saved settings (VLS2) and package
folder. Old VLS1 settings remain readable and default to no enabled mods.
The existing alternating settings journal is retained.

Built-in mods: coordinates HUD, measured FPS HUD, 85-degree vertical FOV,
classic synthesized audio instead of downloaded game effects. FOV is shared
between projection and renderer visibility calculations.

## Local Lua mod API (version 1)

Open Mods > Packages once to create /voxellink-mods-0 on SD (Default instance;
use suffix 1, 2 or 3 for the other instances). Put a locally authored ASCII
native.lua in that folder, then explicitly enable Native Lua extension and
save. Saving or changing the active instance reloads its script. No downloaded
JAR or script is automatically executed. Example native.lua:

```lua
return function(x, y, z, fps, hp)
    return "Y " .. floor(y) .. " / FPS " .. floor(fps), 75
end
```

The initialization chunk must return a function. Approximately every 600 ms
during ordinary rendering it receives local player position, submitted FPS,
and health (-1 if unavailable). It can return a printable ASCII HUD string
(up to 48 bytes) and an optional vertical FOV from 45 to 85 degrees. Return nil
to leave that result at its default. Closure state survives between calls.
This is a presentation API, not a Java or server-side gameplay runtime.
No standard Lua libraries are opened. Only floor, abs, min and max numeric
helpers are added. There is no filesystem, network, OS, credential, game input
or server mutation API. Source limit 8 KiB, Lua allocator cap 256 KiB,
10,000-instruction execution budget per initialization and invocation.
Invalid results, errors and over-budget execution retire the script for the
session and restore default view behavior. Do not treat this as an independently
audited security sandbox; use trusted locally reviewed scripts only.

## Local package library

The Mods > Packages view scans the active instance directory and lists up to
64 local JAR, MRPACK and ZIP files with detected metadata. It reads bounded
metadata entries using MiniZip and Jansson; no extraction, code execution or
download. Fabric and Quilt JSON, Forge and NeoForge TOML marker recognition,
Modrinth index and CurseForge manifest summary, and resource pack metadata
recognition are implemented. TOML presence is recognition, not validation of
all fields. Manifest file counts and loader/game requirements are informational,
not dependency resolution, verified installation or compatibility claims.
The UI explicitly labels Java packages as unsupported for execution and
resource packs as not activated.

The native client still lacks a JVM, general Fabric/Forge execution, online
modpack acquisition and native gameplay adapters for existing Java mods.
Those are distinct from the new local extension API.

## Qualification

Targeted host fixtures passed for local settings migration/journal, launcher
navigation/framebuffer guards, package metadata recognition and invalid input,
Lua callback/state/return validation and instruction/memory limits. Lua host
tests use LuaJIT's interpreter (JIT disabled); ARM build uses Lua 5.1 from
devkitPro. CIA verified for 178 MiB and normal service ABI. Physical N3DS
mod execution, real Java modpacks, resource application, and gameplay on a
modded server remain unverified.
