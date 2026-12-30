# Provenance and license status

The v15 snapshot is an independently developed C/C++ and Python implementation. The historical initial scaffold was based on an installed devkitPro simple-triangle example; the current main build and flat-transform shader were rewritten during integration. Internal development history is not included in this public snapshot.

The project uses separately installed devkitARM, libctru, Citro3D and zlib. Optional tests use libcurl, OpenSSL, Python cryptography and devkitPro tools. CIA packaging requires separately installed makerom and bannertool. Each dependency retains its own upstream license; this repository does not redistribute those toolchains or libraries. Review the applicable upstream terms before redistributing any compiled binaries.

Public protocol and engine references are documented in [reference research](reference-research-20261229.md), [protocol notes](protocol-779.md), [graphics notes](graphics-world-20261229.md), [authentication notes](authentication.md) and [mod compatibility](mod-compatibility.md). GPL and other reference implementations were consulted for factual or architectural information; no implementation code from those projects was intentionally imported. Packaging artwork and synthetic terrain are original diagnostic content, and the banner audio is silence.

No Minecraft game code, assets, server JAR, live account credentials or private keys are included. User-supplied resource packs are not redistributed.

The project owner has selected the [MIT License](../LICENSE) for original VoxelLink3DS source code and documentation. Preserve its copyright and permission notices when redistributing copies or substantial portions. Third-party dependencies and materials retain their own licenses. Compiled binary distribution remains subject to dependency-license review and applicable game-service requirements.
