# Milestone 3 — physical qualification of VoxelLink3DS v12

## Exact identity and fault correction

- Source `2bd5b26`; v10 rollback `c0e8432`; v11 failing baseline `3538237`. See `MILESTONE-3-STARTUP.md` for exact app stack fault and correction; no new firmware or hardware permission changes.
- 124MiB New3DS CIA v12 `000400000a3e7d00`, 385984 bytes SHA-256 `56a0aa4e5fcc85d91f88e9c660d3d6246ac830f306084a0959b94f00ae82ffbd`, NCCH `ddf788e7910bd9306d2ab6517a7e06cfb678b5f2ed5394a6932183904908899a`. Exact SD readback equal before ordinary installation and HOME Menu launch. Artifact manifest `build/checkpoints/124MiB-milestone3-v12/SHA256SUMS`, SHA-256 `57f70044da5bbe8d3348e12da08d1d21c4b1cffae7baaa3a98d8e40d13161951`, all 8 entries checked.
- Actual 130023424-byte application region, 400x240 output, float GPU textured renderer, accepted preferred ordinary core2 worker request (not independently measured hardware residency). 804MHz/L2 package declarations; no direct frequency/cache measurement. Verified startup receipts and visible correct textured terrain. Compact mixed attribute GPU path stays disabled; applet-free input and auth readiness compiled/tested on host, not separately physically exercised. No real account calls.

## Six generated local benchmark scenes

One native run, deterministic original terrain and camera sequences; 15s steady tours with load period preceding each. These are synthetic representative scenes, not original Minecraft worlds. Exact successful submitted-and-VBlank-completed frame timing (not LCD scanout), independent recomputation from raw intervals; no dropped trace samples or frame-start failures. Visual screenshots include foliage, mountains/caves, dense geometry and 96 moving box entities. These are render workload proxies, not full mob animation/AI.

|Scene|Load submitted FPS|Steady submitted FPS|Steady P95 ms|Steady P99 ms|Steady worst 1% FPS|Observed radius|
|---|---:|---:|---:|---:|---:|---|
|Plains|56.624|58.075|16.721|33.428|26.922|4–8|
|Forest|46.824|58.081|16.726|33.425|28.342|2–4|
|Mountains|56.869|58.073|16.720|33.427|28.339|2|
|Caves|56.312|58.139|16.724|33.427|29.913|2|
|Buildings|48.953|58.147|16.727|33.424|29.915|2|
|Entities|57.247|58.073|16.725|33.428|28.336|2–3|

Local high waters: world 836784B caves, GPU allocated geometry 8386416B forest, minimum LINEAR free 23027456B (21.96MiB); regular heap allocation peak 1561560B caves. Actual 3456 entity vertices. Dense workload radius shrank under the 8MiB float mesh cap; forest/buildings/caves have deferred sections and mesh admission refusals, so this is not full-complex-geometry rendering at radius 6 or 8. Plains sustained broader radius intermittently, no fixed-radius acceptance claimed. Synchronized matched new workload comparison not performed; v10 comparison is a distinct lighter fixture.

## Continuous private TCP stream, seventh workload

Native physical console connected to original synthetic fixture only through the dedicated explicitly chosen `L+ZR` path. Server radius4 (9x9 columns, 24 sections per column) with 50ms delay plus 15ms jitter, burst4. Exact server `complete:true` after **600.070733573s**, 9536 movement messages, 765 batch ACKs, 596 keepalive/light messages, 28008 sections delivered, 1089 column unloads, 81 peak columns. Client decoded 28008 sections, 1944 max retained, actual received 1192045B and sent 453277B by final active telemetry window (server has its separate payload/full-wire accounting). No fake server success: observed peer FIN, completed independent physical capture, normal exit.

|Metric|Physical result|
|---|---:|
|Submitted intervals|33714|
|Interval duration|600.522515s|
|Equivalent submitted FPS|56.141|
|P50 / P95 / P99 / max|16.714 / 33.412 / 33.443 / 66.854ms|
|Average worst 1% FPS|20.469|
|Intervals >33.333ms|1904|
|Dropped trace samples / frame-start failures|0 / 0|
|World memory estimate peak|1260992B|
|GPU mesh bytes peak|8388576B|
|LINEAR free minimum|22767488B (21.71MiB)|
|Regular heap allocated peak / final active|4067312 / 3527424B|
|Max pending / ready / ready bytes|4 / 2 / 524288B|
|Max sampled receive / send queue|2611 / 0B|
|Max window mean owner mesh / network|2.130 / 4.256ms|
|Max window mean Citro3D GPU time|11.198ms|

990 active telemetry windows. Per-minute allocated heap maxima were 3.80–4.07MB (nonmonotonic), LINEAR minima 22.767–22.774MB, world estimate plateau near 1.26MB; no observed sustained memory growth beyond bounded warm-up. Query reports zero uncommitted application-region bytes throughout, despite separate free heap/LINEAR space, so distinguish region reservation from exhaustion. Last active LINEAR free 22805248B. Render-radius adaptation ranged 2–8, concluded at 2; 7668 additional mesh admission refusals (cumulative attempts, not unique sections), max 128 deferred and final 112 deferred, so incomplete mesh coverage and visibly sparse geometry in parts of the stream are limitations; not all received terrain rendered. Full 10-minute objective completed, but worst1% is below 30FPS and not stable guaranteed 30FPS. Queue idle refusal/recovery events logged during render, distinct from frame-start failure count.

## Shutdown / reproducibility

Observed fixture peer closed, verified exact VoxelLin app title, normal single START press; shutdown receipt and app `none`, mem_app_kb 0, no new crash dump after v11 #7, no fixture process remaining. HOME screenshot and readbacks retained. v12 remains installed, no unrelated title touched. 72% battery post-exit. No account login/real vanilla/Forge/Fabric server tested.

Independent P2 host-only radius6 run: server 600.0089s, client600.062s, 12001 movements, 4056 peak sections, 34656 received and 30600 erased, world estimate2694952B, 596 light updates. Not physical. Main physical evidence `build/physical-m3/v12-physical-sha256.txt`. Raw summary recompute command:

```
python3 tools/verify-m3-trace.py build/physical-m3/v12-stream-summary.csv build/physical-m3/v12-stream-raw.csv
```

Remaining development: validate applet-free keyboard physically, genuine current Minecraft server and legitimate owned approved Microsoft/Mojang app, actual mod packet semantics; address 8MiB float VBO cap/mesh admissions before increasing complexity or fixed distance (safe indexed quads or further geometry reuse merit investigation, not yet implemented/qualified). Preserve v10/v12 rollback and ordinary service/memory guards. No publication or final license selection.
