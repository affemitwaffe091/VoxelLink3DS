# VoxelLink3DS

Independent native C++ research client for the New Nintendo 3DS targeting Minecraft Java Edition 26.4.1 (protocol 779). Not affiliated with Mojang or Microsoft.

## Development status

This is an experimental client, not a fully compatible Minecraft replacement. Native 400×240 PICA200 rendering, bounded paletted chunk storage, geometry LOD, gameplay controls, inventory, and versioned protocol handling are implemented. Private licensed testing has demonstrated genuine Vanilla local server chunk streaming, movement, block interactions, item pickup, ordinary chest interaction, bounded crafting, per-block biome data, dimension transitions, neutral sign/banner metadata, and survival mining and respawn. These are bounded implementation witnesses, not full Vanilla compatibility. They were obtained through separate private QA; no private admission mechanism is included here. Public multiplayer login, arbitrary Java mod execution, exact model/lighting parity, and a guaranteed frame-rate target remain unqualified. Microsoft device authorization has an experimental provider; game-service access requires applicable official authorization and is disabled by default.

No proprietary Minecraft game code, assets, generated owner metadata, account tokens or server software are included. Original neutral diagnostic artwork is provided. If you have legitimate local resources and permission to use them, the independent local projector accepts an authorized matching resource archive and a matching state report. It does not download assets. See the tool's help for input formats and documentation under docs/. Generated bundles are for local use, not redistribution.

## Build

Install the official devkitPro ARM toolchain with libctru, Citro3D, zlib, picasso, bin2s, smdhtool and 3dsxtool. CIA builds also require makerom and bannertool. Ensure the tools are on PATH or pass their absolute paths as Make variables.

```sh
make -j2 cia
make host-test
```

For extra synthetic geometry, protocol and gameplay regression coverage run applicable tools/check-m*-host.sh scripts. No live account or external server requests are needed for these local synthetic tests.

Ordinary candidate v20 (TMD 1028, RemasterVersion 20) is New3DS 178 MiB application mode only, provisional title ID 000400000a3e7d00. Verify the CIA before installation. This application memory mode may trigger a soft reboot on open/close; preserve save data and allow the device to recover normally. Do not use a remote title launch mechanism. Private hardware testing has additionally demonstrated item pickup, ordinary chest interactions in both directions, and movement in the Nether. Full physical return-to-Overworld qualification remains separate; the full roundtrip was verified on host. This source snapshot is not itself a packaged release.

## License

MIT for independently authored project code (see LICENSE). Preserve applicable dependency notices and requirements for separately distributed binaries. Historical technical notes document reference provenance and earlier limitations; they are not a guarantee of current compatibility. This snapshot includes no private test artifacts or proprietary resources.
