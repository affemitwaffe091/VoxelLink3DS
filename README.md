# VoxelLink3DS

VoxelLink3DS is an experimental, independently developed native C/C++ client for the New Nintendo 3DS, intended to interoperate with Minecraft: Java Edition servers.

**Status: experimental v12 source preview / pre-alpha.** The project is not yet a playable public release. Successful hardware qualification and authorization to access the relevant game services are prerequisites for release.

## Project goals

- Native ARM11 implementation with PICA200 hardware-accelerated rendering.
- Initial 400 × 240 presentation and a bounded 124 MiB application memory budget.
- Efficient voxel storage, chunk meshing, movement and touchscreen controls.
- Direct, authenticated multiplayer interoperability using the Java Edition network protocol, without requiring a gameplay proxy or companion application.
- Version-aware protocol support and an extensible architecture for compatible server extensions.

## Current development

Native application builds and host-side tests cover rendering, world storage, gameplay logic and protocol handling. On physical New Nintendo 3DS hardware, v12 completed a 600-second synthetic TCP streaming test at approximately 56.14 submitted FPS in 124 MiB mode, with no frame-start failures. The workload used original generated terrain; incomplete mesh coverage under the current geometry cap and frame-time variation remain known limitations. Real Minecraft-server interoperability and live account authentication have not been qualified. See [development status](docs/STATUS.md) and [build instructions](docs/BUILD.md).

## Account authentication and game ownership

The intended production client will use Microsoft's documented device authorization flow and the appropriate authorized Minecraft game services to authenticate users, verify legitimate Java Edition ownership, retrieve player profiles and establish authenticated multiplayer sessions.

Valid authentication and game ownership will be required before enabling gameplay or access to servers. VoxelLink3DS is not intended to bypass authentication, ownership, licensing or other safety checks. The client will not collect Microsoft account passwords. Live game-service integration is subject to the applicable application review and approval process.

## Distribution and affiliation

VoxelLink3DS is an independent homebrew research and development project. It is not an official Minecraft product and is not affiliated with or endorsed by Mojang Studios, Microsoft or Nintendo.

No proprietary Minecraft game files or assets will be distributed with the client. This repository contains a cleaned v12 development source snapshot, tests and original diagnostic artwork. No binaries or private development records are published. Original project source and documentation are available under the [MIT License](LICENSE). Third-party dependencies retain their respective licenses; see [provenance and licensing](docs/PROVENANCE.md).

Development and any future distribution are intended to comply with the applicable [Minecraft EULA](https://www.minecraft.net/eula) and [Minecraft Usage Guidelines](https://www.minecraft.net/usage-guidelines).
