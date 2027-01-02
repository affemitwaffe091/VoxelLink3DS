# VoxelLink3DS v46 Modrinth acquisition

Home > Mods > Packages > Modrinth. X cycles modpacks, resource packs and Java
mods. Up/down and left/right select from up to 12 popular projects matching
Java 26.4.1. A resolves a primary matching archive (stable preferred). A
second explicit confirmation starts acquisition. Back cancels the worker;
completed files are retained and reverified on retry. Account clock/TLS
initialization is required; no account credentials are sent to Modrinth.

The archive is stored in the active instance package directory with a generated
project/version identity name. HTTPS only, reviewed CA, no redirects/proxy,
exact CDN host/path, per-file 64 MiB cap, streamed writes and SHA-1 + SHA-512
verification before publishing the local file. Existing invalid content is
not replaced. Public metadata only; no external execution.

In Packages, select a recognized .mrpack and press A to review required files.
The planner accepts exact version 26.4.1, at most 512 manifest entries and
512 MiB total supported bytes. Optional and server-only entries are skipped.
Unsupported paths/hosts/file types are reported; unsafe paths, case-insensitive
duplicates and malformed metadata reject the plan. Required supported
mods/*.jar and resourcepacks/*.zip are downloaded into the separate
archive-name.mrpack.files directory, retaining those paths. No arbitrary
archive extraction. Configuration overrides and Java execution are not
implemented; successful acquisition is not a playable modpack installation.
Only explicit supported CDN mirrors are used, not arbitrary manifest URLs.
Do not publish downloaded assets or redistribute third-party code.

## Evidence (2026-12-31)

Live host test with the same downloader and reviewed CA:
- 12 Modrinth project results, Fabulously Optimized selected.
- Fabulously.Optimized-v16.1.0-alpha.3.mrpack, 216621 bytes, verified.
- Fabric loader 0.20.1, 26.4.1; 45 required files (43 JARs, 2 resource ZIPs).
- All 45 required files acquired, 43979368 bytes, both hashes verified.
- 62 archive override entries not extracted or applied.
- Host metadata and launcher tests passed; ARM CIA compiled. No physical
  N3DS network or mod execution qualification.

## Java feasibility evidence

Official client 26.4.1 metadata selects Java 25 and contains 115 library
declarations. Client JAR has 11761 class files, all class major version 69,
61984197 bytes uncompressed. The 43 required mod JARs have another 8832
top-level class files, 33034151 uncompressed bytes, including 7157 major 69.
35 of the 43 archives contain Mixin configuration filenames (60 total).
111 nested JAR entries were observed; their classes are not included in the
top-level count. These are storage/file measurements, not RAM estimates.
A JVM alone is insufficient: Fabric loader, Mixin, Minecraft API/class
bridges, JNI/libraries, and rendering/runtime semantics remain necessary.

Ristretto (https://github.com/theseus-rs/ristretto) offers modern Java/JNI
and embedding but has no demonstrated N3DS port. TeaVM
(https://teavm.org/docs/runtime/java-classes.html) uses a partial class library
and AOT is not drop-in dynamic mod execution. Full OpenJDK 25 plus current
Minecraft rendering is not established within 178 MiB. Keep native renderer
and protocol; investigate selected Java code/adapters independently. No
claim of existing Fabric or Forge mod execution.


## v47
The browser now supports a 50-character search, relevance ordering and remote
pages of up to 12 results. R opens the in-app keyboard; X changes category;
Y returns to popular projects; previous/next are touchscreen buttons (ZL/SELECT).
The search remains constrained to the supported Minecraft version, and the
browser caps the result offset at 1200. Real host searches/downloads for
Simple Outlined Ores and Ashen 16x passed. See NATIVE-RESOURCE-PACKS.md for
native static texture application; other Java content remains unsupported.
