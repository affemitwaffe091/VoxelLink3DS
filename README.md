# VoxelLink3DS

Independent native C++ Minecraft Java-compatible client and launcher for **New Nintendo 3DS**. Not an official Minecraft product, not a JVM/Android launcher, and not a distribution of Minecraft's original assets. MIT-licensed independent code.

## v89 development snapshot

This source builds the v89 candidate. Its package and focused host tests passed. The latest emulator installation tested before this snapshot was v87. Physical New 3DS testing of v89 is pending.

Fabric profiles support preparation and archive inspection. Minecraft 1.21.1 (protocol 767) and authenticated Fabric gameplay remain experimental and disabled for ordinary connections. Downloading a mod does not enable its Java code.

## Current development state

The native overhaul implements ordinary Microsoft-account multiplayer, version-specific Java networking, PICA200 world and entity rendering, touchscreen/controller gameplay, inventory and workstation interactions, native resource projection, per-instance launcher settings and package management. The ordinary client supports **26.4 (protocol 778)** and **26.4.1 (protocol 779)**; both were admitted by genuine owner-controlled official Vanilla servers with online mode and secure profiles enabled. The older 26.3/777 and 1.21.11/774 adapters are partial transport/registry implementations and are not enabled for ordinary gameplay.

Actual integrated emulator qualification includes server-confirmed survival crafting, inventory/storage, hopper, grindstone, stonecutter, loom, smithing, creative/flight, combat, signed Unicode chat, normal disconnect/recovery and real resource acquisition. Exact resource and presentation coverage, approximations and remaining functionality are tracked separately. This does **not** establish completion of all Vanilla features, arbitrary Java mod execution, unrestricted public-server compatibility, or current physical-hardware qualification.

- [Launcher acceptance and deliberate limits](docs/LAUNCHER-OVERHAUL-MATRIX.md)
- [Integrated functional evidence and exact immutable builds](docs/OVERHAUL-FUNCTIONAL.md)
- [Native resource coverage and generation history](docs/RESOURCE-OVERHAUL-MATRIX.md)
- [Protocol adapters and qualification](docs/PROTOCOL-OVERHAUL.md)
- [Amethyst functional reference and historical milestones](docs/AMETHYST-PARITY.md)
- [Licensing and account privacy](docs/LICENSE-STATUS.md), [local privacy](docs/ACCOUNT-LOCAL-PRIVACY.md)

## Build and installation

Only the **178 MiB** New3DS application mode is maintained; the 124 MiB historical research checkpoints are not alternate supported builds. The native upper game screen is 400×240. The application uses ordinary platform services, not a modified system driver or a gameplay relay.

Install devkitPro/devkitARM, libctru, Citro3D and compatible 3DS portlibs (libcurl, mbedTLS, zlib, minizip, Jansson, Lua 5.1, libogg and Tremor/vorbisidec). Put makerom and bannertool on PATH or set the MAKEROM and BANNERTOOL Makefile variables. The Microsoft application ID is a public client identifier. Forks should use their own approved registration.

```sh
make -j1 cia
python3 tools/verify-cia.py voxellink3ds.cia
python3 tools/check-ordinary-abi.py voxellink3ds.elf packaging/app.rsf
```

This produces a CIA and 3DSX. Ordinary CIA title `000400000a3e7d00` is the primary target; a generic 3DSX launch environment may not grant the required application memory. Install the CIA through the normal title installer and launch from HOME Menu. The 178 MiB transition can temporarily restart the system/remote connection; allow it to settle and verify current HOME/application state before further input.

Use the account panel to personally complete the official Microsoft authorization flow, choose an instance and supported resource version, then select **Resources → Install / Repair**. The app verifies the authorized official metadata and client resource archive, generates private native catalogs on the user's own SD card, and never requires bundled proprietary textures, models, audio or user credentials. Nonmusical effects are separate optional verified acquisitions. Local archive/pack and native extension activation is explicit; downloaded Java mod archives are not executed.

## Functional verification

```sh
make host-test
tools/check-launcher-acceptance-focused.sh
tools/check-network-overhaul.sh
tests/run_overhaul_gameplay_domain.sh
tools/check-rendering-overhaul-host.sh
tools/check-native-resource-extended.sh
tools/check-native-mod-data.sh
```

Host tests include neutral independent fixtures; optional owner-provided resource paths exercise exact private generated data without publishing it. Ordinary authenticated Azahar and official server results are identified separately in the evidence documents. The current development artifacts and private resource files are not public releases.
