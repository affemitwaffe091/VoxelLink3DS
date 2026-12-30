# Development status — v15 / Milestone 4

Clean source snapshot of the v15 pre-alpha implementation (source checkpoint afb5029, qualification checkpoint 14cc9e2). No playable public release or actual Minecraft-server compatibility is claimed. Original project code is MIT-licensed.

## Physical New Nintendo 3DS qualification

Native 400 × 240, 124 MiB application mode; baseline float renderer remains the ordinary default. Indexed and packed geometry candidates were tested explicitly.

- Equivalent complete plains/entity workloads at fixed radius four: geometry capacity 14,845,896 to 7,793,872 bytes (47.50% reduction) with paired-color indexed rendering.
- Frozen mixed-material visual test: indexed renderer matched 95,979 of 96,000 RGB pixels against baseline float; both packed variants matched the indexed renderer exactly in this test. This is not a universal bit-identical rendering claim.
- Fixed radius six, local plains: 676/676 current target sections resolved, 900/900 tour-union sections, 24/24 steady full-visible windows, 58.23 settled submitted FPS.
- Fixed radius six, generated private TCP streaming: 600.00 seconds completed, 23,568 sections sent, 5,570 movement receipts, 31.55 submitted FPS, worst 1% 14.96 FPS, P99 66.851 ms, no dropped trace rows or frame-start failures. Peak geometry 16 MiB, minimum free linear memory 13.71 MiB. No full-visible windows in the dense stream; final visible resolution 52/358. Complete geometry and stable 30 FPS targets remain unmet.
- Fixed radius eight, 60-second generated stream: 18.26 submitted FPS, incomplete geometry; not qualified for playable performance.
- Native touchscreen keyboard opening, digit entry and cancellation physically demonstrated. More advanced gameplay/container interaction remains synthetic host-tested.
- Raw timing data was independently recomputed. Submitted-frame timing is not physical LCD cadence. Post-test CSV export took about 264 seconds and delayed UI interaction; this needs improvement.

## Protocol and authentication

Java transport/gameplay development continues using original synthetic fixtures. Live account authorization, ownership verification, actual server compatibility and signed chat are outstanding. Bedrock world and actor adapters have passed host tests; no Bedrock wire transport, live authorization or real-server connection is established. See [Bedrock feasibility](BEDROCK-FEASIBILITY.md).

## Next engineering goals

Improve complete visible geometry coverage, meshing reuse, occlusion and draw cost without silently reducing workload. Measure memory modes and geometry budgets separately; 178 MiB is not qualified for this snapshot. Improve bounded benchmark export and qualify actual gameplay only with appropriate authorization.

Private raw logs, research archives, credentials, device information, crash dumps, proprietary assets and compiled binaries are not included.
