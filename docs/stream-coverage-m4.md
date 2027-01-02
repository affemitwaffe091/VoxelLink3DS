# M4 authoritative terrain coverage

Fixed radius 4/6/8 means 81/169/289 desired chunk columns, 1944/4056/6936 sections respectively (24 sections, -64..319). Independent of renderer requested radius, frustum, uploaded meshes, and adaptive GPU budget. Do not equate complete world coverage with complete mesh coverage.

`ClientSession::stream_coverage(center_chunk_x,center_chunk_z,radius)` returns complete received columns in target square, missing, outside, total, expected/loaded sections, advertised radius, section count, cumulative column receive/retire events and peak. Complete column only published after all section callbacks; failed insertion never advances it. Sample on telemetry interval, not per frame. Current owner exclusively mutates world, no external eviction; retain separate coverage if future local eviction implemented. No change to fixture auth/transport.

Server recognizes actual batch ACKs and tracks sent and ACKed columns independently. Near-ring first, view direction tie within ring. Coverage sampled once per second after ready (including initial loading); reports expected, final acknowledged/sent, outside, full sample count, central 3x3 coverage, mean/min/max, first full sample time. Samples include movement streaming gaps. Fixed radius must not silently reduce. Duration success remains distinct from coverage success. Graceful FIN and bounded final drain preserved.

Optional `ClientSession::set_chunk_batch_rate(float)` accepts finite 0.25..4 chunks/tick and produces exact ordinary packet11 float. Default4 preserves original fixture timing; lower values cause additional elapsed pacing on server after batch receipt, without removing requested columns. Qualify adaptive separately from fixed defaults. Rejected invalid values leave existing setting.

Initial 10s host UBSan fixed radius4: actual 201 movement packets, 99 received/18 retired columns, 81 complete final/peak, 0 missing/outside, 1944 retained sections, 1,297,708 B World estimate. Server final ACKed81/81, first full sample4.0102s, near9/9, full5/9, mean69 including loading. Client sampled full6/11 (different clocks/start), 102269 RX/7959 TX B, max host pump3.535ms. Independent server/client counts matched. No physical or rendering performance claim. Strict malformed light, batch rate exact byte tests and full ARM link passed.

Reproduce in existing build tree:
```
g++ -O2 -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all -Iinclude source/wire.cpp source/mc_protocol.cpp source/client_session.cpp source/gameplay.cpp source/gameplay_wire.cpp source/world.cpp source/mods.cpp tests/terrain_client_test.cpp -lz -pthread -o build/terrain_client_test
python3 tests/mc_terrain_fixture.py --host-client build/terrain_client_test --radius 4 --duration 10
# Same arguments at radius6/8 for matched comparison. Physical owned private fixture:
python3 tests/mc_terrain_fixture.py --bind PRIVATE_IPV4 --port PORT --radius 8 --duration 600 --delay-ms 50 --jitter-ms 15 --burst 4
```

## Serial matched 30-second coverage qualification (e94a774, before palette/invalidation optimizations)

All three strict UBSan controlled TCP runs completed actual ~30 seconds and 601 received movement packets. Server and client final loaded/ACKed columns agreed; zero missing or outside at final sample. Sampling includes loading and movement gaps; host not hardware.

| Fixed radius | Complete columns / sections | Peak World estimate (B) | First full (s) | Full server samples /29 | Near samples /29 | Server framed bytes | Max host pump (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 4 | 81 / 1944 | 1300332 | 4.019 | 23 | 29 | 134246 | 3.114 |
| 6 | 169 / 4056 | 2694436 | 8.070 | 18 | 29 | 223915 | 4.502 |
| 8 | 289 / 6936 | 4604304 | 13.109 | 14 | 29 | 340775 | 3.863 |

Logs: build/m4-radius4.log, build/m4-radius6.log, build/m4-radius8.log. All fixed default batch rate4.0, delay50ms, jitter15ms, burst4. No adaptive coverage reduction or real-server qualification.

## Compact palette fast path (02cca4f)

Collect <=16 sorted distinct IDs without allocating/sorting 4096 elements; retain original wider palette fallback and identical packed state representation. Strict UBSan test 150 assignments per cardinality 1,2,3,5,8,16,17,64,256,4096; every block read matched original input, baseline/current packed bits, byte-accounting and deterministic verification hashes equal. Illustrative host wall 2-state case 14.435→7.327ms including verification; broader widths approximately unchanged, no physical timing claim. Reproduce `tests/world_palette_m4.cpp` with `source/world.cpp`, baseline using `git show 2fb83a3:source/world.cpp`; strict ARM object compile passed.

## Precise invalidation (fc87e36)

Optional `ClientSession::block_changed(x,y,z)` for actual state change; legacy section_changed fallback. Whole-section insert/retire retains broad callback. Identical full section replacement still counts arrival/column receipt, but leaves data unchanged and skips unnecessary invalidation. Identical block update skips dirty. Query getters unchanged_sections/unchanged_blocks. Reproduce intentional duplicate neutral regression:
```
python3 tests/mc_terrain_fixture.py --host-client build/terrain_client_test --radius 4 --duration 10 --duplicates
```
Loopback-only duplicate mode; physical benchmark default unchanged. Actual 24 duplicate sections suppressed,14 no-op block messages of18,4 precise callbacks. 100 received/18 retired columns,81/81 complete, 201 movements, 1,297,708 B World. Legacy 40-movement fixture 72 sections/92 dirties preserved and full ARM link passed.
