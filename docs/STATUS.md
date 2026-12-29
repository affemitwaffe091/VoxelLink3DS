# Development status — v12

Clean source snapshot of the v12 pre-alpha implementation, based on private development checkpoint 2bd5b26 (qualification checkpoint 2fb83a3). No released playable Minecraft client is claimed.

## Physical New Nintendo 3DS evidence

- 124 MiB application mode, native 400 × 240, textured float-vertex renderer with bounded asynchronous meshing.
- Six generated scenes (plains, forest, mountains, caves, buildings and moving entity proxies) achieved approximately 58 submitted FPS after loading; render distance adapted to geometry pressure.
- A 600.07-second synthetic TCP streaming session completed with 28,008 sections delivered, 9,536 movement messages, 56.14 equivalent submitted FPS, zero frame-start failures and clean exit.
- Submitted interval median 16.714 ms, p99 33.443 ms, maximum 66.854 ms, average worst 1% 20.469 FPS. These measurements do not establish LCD presentation cadence.
- Minimum free linear memory 21.71 MiB; geometry allocation reached the 8 MiB cap. Dense scenes and the stream experienced incomplete mesh coverage and reduced render distance. Stable 30 FPS and complete rendering at radius 6–8 are not yet qualified.

The synthetic server and generated terrain are development fixtures, not a way to connect to genuine servers without account authorization.

## Outstanding

Complete geometry coverage and efficient buffer reuse; physical keyboard qualification; actual vanilla and modded server interoperability; authorized Microsoft/Minecraft account and ownership verification. The default live account transport remains disabled. No project-specific account IDs, tokens, private keys, raw console logs or crash dumps are included.
