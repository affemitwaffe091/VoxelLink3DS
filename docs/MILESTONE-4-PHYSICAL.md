# Milestone 4 — physical qualification and explicit remaining limitations

Executable checkpoints: v13 `b902dae`, v14 `07e6ffd`, v15 `afb5029`; all built/installed through exact SD readback, ordinary title `000400000a3e7d00`, New3DS 124MiB, 400×240. v12 physically working rollback retained. v13/v14/v15 packages and manifests are pinned separately. No firmware, privilege, clock or unrelated title changes. Normal HOME launch used; known transient HOME icon disappearance handled by one previously authorized idle reboot and read-only recheck. 804MHz/L2 package declarations, ordinary Core2 worker accepted, not independent silicon frequency/residency proof. No public release, no actual Microsoft login/Java/Bedrock server compatibility claim. Bedrock decoded world/actor adapter neutral host only.

## Matched fixed4 (v13, same cap16, scene/camera)

|Scene|Float steady resident range /324|Paired-color resident range /324|Float / paired full-visible samples|Float / paired submitted FPS|
|---|---:|---:|---:|---:|
|Plains|324|324|24/24 • 25/25|55.969 / 55.889|
|Forest|267–271|317–323|0/21 • 5/21|53.832 / 54.615|
|Mountains|296–312|324|0/21 • 24/24|55.598 / 55.479|
|Caves|254–274|324|0/21 • 24/24|55.580 / 55.484|
|Buildings|224|269–274|0/23 • 0/22|51.243 / 39.234|
|Entities|324|324|24/24 • 24/24|55.553 / 55.548|

Four complete paired-color scenes versus two complete float scenes. For equivalent complete plains/entities matched geometry capacity was **14,845,896→7,793,872 B (47.50% reduction)**. Incomplete scenes are not equal-coverage performance comparisons. Max float GPU16,775,640 B, min LINEAR14,631,808 B; paired max16,774,144 B, min LINEAR14,374,272 B (more geometry). No frame-start failures. Worst1% about14.96–15.51 FPS under old synchronous telemetry. All stored v13 summaries match raw independent recomputation. Host exact 4,235,955 indexed quads, model color/coordinate precision, 32.45–33.28/47.26–48.09/54.67–55.50% modeled complete storage reduction including shared index; no unmeasured physical fit claim. Pool model rejected (resident slack worsens admissions); exact cross-quad welding rejected (index cost more than savings).

## Frozen visual oracle (v14)

24/24 every path; original host fixture42,840 source vertices, 492 blended/2124 fractional. Exact 400×240 RGB: baseline repeat96,000/96,000; indexed vs baseline95,979/96,000, same21 raster samples max44, 17 candidate colors equal neighboring baseline pixels; paired-color and paired-position each96,000/96,000 vs indexed, and vs each other. No added paired shader raster error observed, but indexed is not strictly bit-identical to float original. Actual GPU bytes1542240 /1124160 /895680 /781440; pairxy 49.33% saving including96k shared indices. Normal app-native keyboard SELECT/touch `1`/B cancel worked; no network request/account. No physical public TLS request (user-local UTC consent still required). V14 fixed6 plains loaded676/676, 3 full visible load samples, union886/900, peak12237408B; steady zero intervals from phase timing/export defect, forest partial interrupted by normal user Y; no steady result claimed.

## Corrected timing v15, targeted fixed6 and fixed8

No renderer change. Two512KiB bounded telemetry buffers, measured interval uses monotonic ticks, export separately with counts and failure flags. Actual fixed6 pairxy/16MiB plains: entire current676/676 and tour-union900/900, 24/24 steady full-visible windows, peak12349056B. Load58.237, steady58.232 submitted FPS, P99 33.428ms, worst1%29.915 (near but below desired30). Old v14 same load54.956 FPS and worst1%14.957; timings no longer consume steady interval. Actual phase export0.541/0.967s, forest partial0.867s, no dropped rows, raw count checks exact. Normal Y-stop worked. This establishes fixed6 plains, not all dense scenes.

Physical short fixed8 private server, pairxy16MiB visible-first cache, 60.00193s complete; final289/289 ACK columns,6936 peak full sections, first full37.2647s,247 movements. Native1100 submitted intervals over60.236103s,18.261 FPS, P99 100.276ms, worst1%9.539. Final resident252/2023, visible181/578, zero full-visible windows of96; actual world4,430,032B peak, GPU16,775,040B, min free LINEAR14,377,856B, regular heap peak7,192,160B; owner mesh window mean21.553ms max, GPU41.586ms max; frame-start failures0. Not playable fixed8, visible-first re-meshing and geometry pressure. Y return lost twice on slow rendering, normal START exit verified and no forced kill. Exact row/flush receipt accepted.

## Final fixed6 600s — complete independent evidence

Resident pairxy16MiB, fixed radius6, no adaptive reduction. Private synthetic server **600.0019547 seconds complete=true**,5570 actual movement receipts,23568 sections sent,814 column unloads,610 batch ACKs,596 keepalive/light. Final167/169 ACK columns, peak169, first full15.298s, full497/596 server samples. Independent host radius8 600s separate: 12001 movements,46512 sections,6936 peak, world4,604,820B, final289/289, not physical.

|Metric|Physical result|
|---|---:|
|Submitted intervals|18936|
|Interval duration|600.255165s|
|Equivalent submitted FPS|31.547|
|P50 / P95 / P99 / max|33.425 / 50.146 / 66.851 / 66.887ms|
|Average worst1% FPS|14.957|
|Intervals above33.333ms|12830|
|Trace capacity drops / frame-start failures|0 / 0|
|World bytes peak / retained sections peak|2617340 / 4056|
|GPU mesh bytes peak|16777152 (16MiB cap)|
|LINEAR free minimum|14375552B (13.71MiB)|
|Regular heap allocated peak / final active|5323928 / 4706384B|
|Max pending / ready / ready bytes|4 / 2 / 540672B|
|Max sampled receive / send queue|4663 / 0B|
|Max window mean owner mesh / network|9.689 / 3.861ms|
|Max Citro3D window mean GPU|37.204ms|
|Queue-busy events cumulative|12115|
|Mesh admission refusals / peak deferred|11551 / 661|
|Max drawn source vertices|888090|

**976 active windows**, full loaded columns 821/976; current resolved max659 of1183 target, last346/1183 (1148 loaded), last visible52/358 (345 loaded), no full-resident or full-visible windows. Last sampled native columns164/169 versus later server final167/169 ACK, different sampling time. Actual network RX1063680B and TX270665B last sampled,595 light updates. Dense fixed6 remains incomplete: geometry admission/refusal, draw and memory traffic are limiting despite adequate non-geometry heap. Per-minute allocated heap maxima 5.115–5.324MB (nonmonotonic; final4.706MB), LINEAR minima14.375–14.377MB stable, world estimate plateau2.60–2.62MB; no observed sustained unbounded growth, application region reservation separate from heap free. Regular heap arena free max16.260MB; system-region query free0 because reservation, not heap exhaustion. Frame-start failures zero but queue-busy stalls frequent; 31.547 mean is not stable30, worst1%14.957 and incomplete geometry prevent phase success.

Post-run trace export incurred **263.902849s (4m23.9s)** and temporarily blocked UI/cleanup. Initial capture contained2709 final raw rows and one trailing partial record; retained as historical read-in-progress, not used for final results. After bounded wait final export receipt explicitly reports18936/18936 rows,976 telemetry and976 coverage, zero drops and all success flags; independent raw summary/percentile/over33/worst1% recomputation passes on `v15-r6-600-raw-complete.csv`. Phase export outside measured 600s interval; long blocking CSV serialization itself remains a separately demonstrated issue. Future work should batch binary trace export and retain local UI responsiveness without compromising data or ownership; not implemented here.

Normal START after export eventually returned HOME, read-only app `none`, mem_app_kb0, shutdown receipt `normal shutdown requested`, no crash beyond historical v11 #7, no fixture process remaining. v15 remains installed, battery48%. No physical live account/public server calls. The long objective **600s actual synthetic connection completed**, but performance/complete fixed6/8 targets did not. Next actual geometry work should prioritize resident geometry representation beyond per-quad indexed packing, conservative occlusion/visibility with provable no missing visible geometry, bounded CPU mesh reuse and draw-call/transparency cost. Do not silently drop chunks or reduce requested radius to inflate FPS. Full real Minecraft gameplay, authentication approval/provider, signed chat, actual Bedrock network protocol, and generalized mod compatibility remain unverified. Keep proven v12/v15 rollback and quality-approved pairxy opt-in. The exact v15 ordinary default remains baseline float mode; no unreviewed promotion or new deployment performed after qualification.

Evidence: `build/physical-m4/m4-physical-sha256.txt` (private; original screenshots, raw top RGB, all exact traces and initial partial capture, server receipts, SD CIA readbacks, shutdown files and independent host radius8 log). Build checkpoints `build/checkpoints/124MiB-milestone4-v13/`, `...-v14/`, `...-v15/` checked separately. For matched trace recomputation:

```
python3 tools/verify-m3-trace.py build/physical-m4/v15-r6-600-summary.csv build/physical-m4/v15-r6-600-raw-complete.csv
python3 tools/compare-top-rgb.py build/physical-m4/v14-probe-float-check.rgb build/physical-m4/v14-probe-float-repeat.rgb build/physical-m4/v14-probe-indexed.rgb build/physical-m4/v14-probe-paired.rgb build/physical-m4/v14-probe-pairxy.rgb
```

Private six-location hardware review and exact observations retained separately in ignored `build/physical-m4/private-platform-review.md`, not committed or published. Transferable decisions only in project docs. No new hardware experiments on unrelated titles, no privileged resource change, no extra version after final v15.
