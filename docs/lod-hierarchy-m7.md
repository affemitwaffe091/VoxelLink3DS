# M7 exact-surface geometry hierarchy
Independent original LOD implementation. Conceptual comparison only: WoW3DS static world packs/LOD, Distant Horizons hierarchy concepts. No GPL source/assets copied. Unlike static or invented distant chunks, these tiers consume only actual immutable received/loaded 18³ snapshots. No new terrain generation or changed server view.

- Near0–4: merge1, original exact unit UV repetition and geometry; independent baseline20a2dbb compact implementation compared with current default across six generated worlds, 324 sections each. Identical vertex field/order/material/UV/stats hashes and counts (logs build/lod-full-baseline.log and current).
- Medium5–6: merge<=2×2 same-state coplanar rectangles.
- Strong7–8: merge<=4×4 same-state coplanar rectangles.
- Only caller-certified full opaque cube, original merge flag, all six resolved actual tiles present + alpha opaque, constant state/face tint; partial/custom/cutout/blend/unknown keep original geometry. No joins across section boundaries. Surface union exact, including silhouette/stitches; far UV stretch approximate; never claim identical far texture pixels. Actual per-cell lighting must disable merge unless equal visual values independently established.
- Main owns immutable generation/fence-safe replacement, quality tier and coverage telemetry. Keep older surface until replacement to avoid holes; count near as unresolved full-detail until tier1 published. No hidden adaptive radius change. Queue4 pending/1 active/2 ready unchanged; exact snapshot state payload 23,328B each (max five snapshots116,640B excluding metadata), max ready vertex capacity1,536,000B; tier metadata appended to jobs/results, exact generation/quality stale rejection. No whole-world duplicate mesh cache needed.

Strict UBSan all-tier oracle canonical unit surface axis/normal/plane/position/color/material atlas extents, exact custom/alpha vertices and unit face count. Point-sample RGB texture model 4×4 samples per original unit on merged rectangles, not physical raster or perceptual validation. Full-radius8 six generated worlds1156 sections each:
|Scene|All full source|All medium|All strong|Hierarchy near4/medium6/strong8|
|---|---:|---:|---:|---:|
|plains|1030152|299814|92652|401940|
|forest|2595174|1797642|1553298|1901862|
|mountains|1713204|943260|812610|1056330|
|caves|2283972|658212|203952|856194|
|buildings|4853916|2588778|2011020|2958918|
|entities|1030152|299814|92652|401940|
|total|13506570|6587520|4766184|7577184|

Hierarchy total56.10% of all-full source (43.90% fewer source vertices; not physical draw or VBO benchmark). All-medium48.77%, strong35.29%; merged-face model RGB MAE22.710/20.450 (0..255). Independent exact surface oracle passed after edits across horizontal/vertical seams, neighbor removal and reload. Strict ARM mesh/compact/queue/worker compilation pass. Existing full-detail compact geometry regression and queue1000 concurrent generations pass.

`lod_merge_for_section` optional pure policy: fixed quality exact distance tiers; bounded one-horizontal-section predicted camera may request only higher detail; one-ring outward hysteresis retains higher quality (near always1). 289 positions exact tier test, 100 oscillating boundary transitions fixed100 vs adaptive0; no region change. Host/ARM pass.
