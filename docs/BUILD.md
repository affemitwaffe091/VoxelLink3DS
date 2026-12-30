# Building and testing

Prerequisites: a Linux development environment, GNU make (4.3+), Python 3, devkitPro devkitARM, libctru, Citro3D, zlib (3DS port), and devkitPro tools (picasso, bin2s, smdhtool, 3dsxtool, tex3ds). Install dependencies from upstream. No proprietary game data is needed.

From the repository root:

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM="$DEVKITPRO/devkitARM"
make -j2
```

This produces a development 3DSX. For CIA packaging, obtain makerom (Project_CTR) and bannertool separately from upstream. Add them to PATH or specify their locations:

```sh
make -j2 cia MAKEROM=/path/to/makerom BANNERTOOL=/path/to/bannertool
```

The build checks ordinary service declarations and CIA integrity. The title ID is provisional; check for conflicts before installing a development build. Only use on an authorized New Nintendo 3DS. Build outputs are not tracked.

Host regression tests additionally require a C++17 compiler with UBSan, pkg-config, zlib, OpenSSL and libcurl development libraries, Python cryptography, and the openssl command. The full suite also uses devkitARM and tex3ds.

```sh
make host-test
```

Tests use original generated fixtures and loopback network services. No Microsoft account, live game login, external server or proprietary game assets are required. The optional credential-free TLS diagnostic and separate experimental identity provider are not enabled in the ordinary build. Do not configure unrelated application IDs or weaken TLS verification.

The ordinary v15 CIA retains the 124 MiB application mode. The packed render paths are opt-in, not the default. Milestone 4 targeted regressions can also be run with `sh tools/check-m4-host.sh`. The top-screen comparison utility additionally needs NumPy.
