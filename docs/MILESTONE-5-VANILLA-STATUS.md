# M5 actual Vanilla status-only qualification

## Official artifact and permitted scope

[Official 26.4.1 release](https://www.minecraft.net/de-de/article/minecraft-java-edition-26-4-1) links the [server download](https://piston-data.mojang.com/v1/objects/20079a472e74225dc17f924ae69eb7710b372f58/server.jar). The official version manifest ([public metadata](https://piston-meta.mojang.com/mc/game/version_manifest_v2.json)) reported 26.4.1 as latest stable. Its version metadata was independently hash checked against the manifest; required Java major 25; official server size 64,187,408 bytes, SHA-1 20079a472e74225dc17f924ae69eb7710b372f58. Download verified actual SHA-1 and exact length, SHA-256 ca9ff6a1b27e603d4abb3660eb00884019675471f8cfe99a4f4659d2c79ffa96.

The project owner explicitly accepted the [Minecraft EULA](https://www.minecraft.net/en-us/eula) and authorized one official local development server. [Minecraft Usage Guidelines](https://www.minecraft.net/de-de/usage-guidelines), Servers and Hosting, restrict access to legitimate paid Minecraft users. No documented exception for synthetic unowned clients on official Vanilla was found. Consequently no login, account spoofing, disabling authentication, or access-control workaround was attempted. Neutral independently implemented fixtures remain the gameplay qualification route until legitimate account eligibility and approval are available. No server JAR, generated world, proprietary asset, or vendor log is committed or redistributed.

## Actual result

DroidDeck OpenJDK 25.0.5.1; one server instance with 512 MiB initial heap, 1024 MiB max heap, ActiveProcessorCount=2. Before start ~4.2 GiB available memory, ~3.4 GiB swap already occupied by host workloads, 138 GiB free disk. Final server artifact + generated files occupied 133 MiB total. Normal online mode, secure profile and enforced empty whitelist retained. RCON/query disabled. Exact loopback bind 127.0.0.1:25579, no external listener intended. `ss` netlink introspection denied by host; configuration and actual server bind log both confirm loopback, not an independent kernel socket listing. Default ordinary vendor discovery environment was reported in startup log; no personalized/authenticated service requests or player sessions initiated.

The actual existing VoxelLink3DS C++ host protocol stack connected to the genuine official server in STATUS state only. It returned 136 bytes of valid JSON, version name **26.4.1**, protocol **779**, players online **0**. Two short sequential startups (same installation) ended with server console stop and rc0. Port confirmed closed after final shutdown. The status probe compares receipt via JSON parser, never prints untrusted raw terminal text. Independently authored loopback fixture checks exact handshake protocol, host, port and next-state STATUS plus status request, fragmented response and client close without second connection. No account credentials or protected service responses involved.

Private generated evidence: ignored build/status/vanilla-26.4.1/status-run.log, status-confirmed.log, status-receipt.json and server.properties. This is actual native C++ host-to-Vanilla status interoperability, **not gameplay, official authentication, N3DS network performance, or physical console qualification**. The first generated flat-world configuration reported a missing-layer warning, but status service started; no world generation correctness is claimed.

## Reproducible neutral test

From project root:

```sh
mkdir -p build/status
c++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/vanilla_status_only.cpp source/mc_protocol.cpp source/wire.cpp source/mc_crypto779.cpp -lz -lcrypto -o build/status/vanilla_status_only
PYTHONDONTWRITEBYTECODE=1 python3 tests/run_vanilla_status_fixture.py build/status/vanilla_status_only
```

The status executable permits only numeric loopback and a port, never a login or gameplay transition. Output is bounded hex for safe machine parsing. Do not infer identity or entitlement from any status response. For additional actual-server status checks only, use the same verified official distribution, keep owner EULA acceptance and ordinary authentication configuration, explicitly bind loopback, verify startup, run the status-only tool, and stop the process cleanly. Do not run continuously or connect synthetic identities; legitimate account-based testing requires the separate approved client and owner consent.
