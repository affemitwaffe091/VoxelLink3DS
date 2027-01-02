# Physical milestone 2: VoxelLink3DS v10

Exact source c0e8432, CIA 355776 bytes SHA256 929152495066a3387047baf006cf4374bc3b69ee30091990fcbf2d5c44d1e0c1, manifest d599788a3257669d97814e1e2488d4dd605e3f49b7180ba7b9f1de785a74271c. Verified byte-for-byte SD readback, AM installation, correct title 000400000a3e7d00, version10 package TMD. Reversible v9/v6 packages retained. Ordinary main priority 0x30, declared 804MHz/L2/Core2, hardware observed region 130023424B (124MiB). No direct actual clock measurement.

## Physical results
- Current default float textured renderer (CPU compact mesh expanded into 36-byte float GPU vertices) visible diagnostic green terrain. Explicit movement controls. Normal fixture through validated SD private endpoint, no keyboard applet. Actual direct private TCP, original generated version 779 synthetic server (not Minecraft vanilla); registry, chunks, title-independent fixture marker, authoritative teleport, block updates, unload/reload, entity/basic inventory packets through existing engine. Server confirmed teleport/ready, 200 post-update movement packets in both synchronous and optional worker trial. 72 retained sections, 96 received, zero frame-start failures. Actual textured synthetic pillars/floor observed; no full image oracle or complete draw coverage claim. Later screenshots after movement show partial sky/pillars; renderer view or capture artifacts require separate verification.
- Synchronous trial clean START exit and app none. Second trial after idle authorized reboot: explicit L+A native worker creation accepted with requested core2 (UI C2), safe queue gate, same fixture server acceptance and actual textured world. Normal Y return and START exit succeeded with worker join; app none. No kernel-level core residency count measured, no software fallback asserted outside normal Core0 fallback behavior for failed creation.
- Corrected v9 texture packing has full SDK tex3ds byte-exact host oracle. Physical v9 stages solid magenta, tile-center grey, variable UV pattern, float modulation passed; compact mixed-width GPU format stalled queue and is disabled in v10 normal app. No compact GPU performance claim. Prior shared menu crash resolved by ordinary priority correction; ZR applet capture crash independently pinpointed libctru aptConvertScreenForCapture unmapped VRAM; keyboard remains gated, no mapping change. Real Microsoft/Minecraft authorization still unavailable.

## Measured submitted interval telemetry (not LCD FPS)
Same private synthetic fixture, separate normal launches, 200 server-verified post-update movement packets each. Phase split uses actual uploaded VBO threshold 1,195,128B. One-ms histogram window percentile maxima are not global percentiles; stale disconnected view appears in settled range. No absolute host/emulator extrapolation.

| Metric | synchronous float | optional Core2 CPU mesh / float upload |
|---|---:|---:|
| Loading intervals | 36 | 34 |
| Loading mean ms | 170.139 | 17.706 |
| Loading max ms | 987 | 43 |
| Loading worst-window P95 ms | 987 | 33 |
| Settled intervals | 1058 | 1573 |
| Settled mean ms | 17.486 | 17.210 |
| Settled equivalent submitted FPS | 57.19 | 58.11 |
| Settled worst-window P95 ms | 34 | 27 |
| Settled worst-window P99 ms | 61 | 48 |
| Peak charged world bytes | 17304 | 17304 |
| Peak mesh VBO bytes | 1195344 | 1198800 |
| Minimum LINEAR free bytes | 30220800 | 30217344 |
| Frame start failures | 0 | 0 |

Initial loading durations differ; the two runs are useful engineering evidence of avoided synchronous stalls, not identical time-window global FPS comparisons. Actual camera/capture/pixel oracle, broader realistic workload, general gameplay and complete real server qualification remain pending. User-approved dedicated Entra configuration remains separate; no live auth calls.

## Reproduction and evidence
DroidDeck private `build/checkpoints/124MiB-float-v10/` and `build/physical-m2/v10-*`. v10 baseline startup receipt, default and fixture screenshots, telemetry/server log; second trial worker startup, worker screenshots and telemetry suffix split by exact byte prefix comparison. Both server logs show 200 packets; all generated neutral fixtures only. `build/physical-m2/v10-physical-sha256.txt` pins outputs. Normal app exit verified, no lingering listener, no firmware modifications or other project accesses.
