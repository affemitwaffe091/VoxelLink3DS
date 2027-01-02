# Native local resource packs in v47

Home > Mods > Packages. Select a local or downloaded resource ZIP and press A
to review its compatible replacements. A second confirmation saves the pack
for the active instance. SELECT in Packages disables the selection even when
the selected archive is absent. Settings VLS3 preserves this field together
with input, volume and native mod bits; VLS1/VLS2 are still readable.

The static texture mapper is generated from the existing original projector
with --tile-map. It contains only 1170 tile-ID / resource-name associations,
not game image pixels. Independently regenerated VFT4 base SHA-256 matched
the prior M8 animated base byte-for-byte:
a95db8ed2578df39d28c12c3f3335dac05182f3d30b02df4b2b9b0bf2a2087d3.
The base must already be installed on SD. The pack must be a local ZIP (up to
64 MiB, 16384 entries); no extraction or Java code. The loader reads only
known static PNG members, validates ZIP bounds/CRC and the existing bounded
16x16 PNG decoder, skips animation metadata, refuses alpha-class changes and
records unsupported/other entries. It creates a bounded reversible patch
using exact base tile bytes. This is a partial resource-pack implementation:
models, larger textures, custom shaders, entity textures, derived sheet tiles,
music, languages, and arbitrary animation are not applied.

The selected pack is rebuilt and applied at ordinary verified vanilla
protocol-779 connection setup, under the existing GPU owner fence. Existing
appended fluid tiles remain untouched and the stock animation path stays
enabled. No resource pack acknowledgement is fabricated; server-required
packs retain existing review/refusal handling. Disable the selection for
future sessions, or use the existing in-session restore action for the
current session only. If pack preparation fails, the original textures
remain in use if safe renderer recovery succeeds; otherwise connection setup
fails. Archive processing is currently synchronous at review/join; physical
latency and GPU cache activation have not been tested.

## Host qualification
Synthetic pack: stone and dirt replaced, incompatible glass alpha skipped;
path escape and wrong base rejected; entire atlas exactly restored.
Real Modrinth Simple Outlined Ores (26.4.x, 27636 bytes): 18 replacements,
0 incompatible, 1 other entry. Ashen 16x (12679614 bytes): 1087 replacements,
64 incompatible, 9320 other entries. Both actual packs applied and restored
byte-for-byte in the native CPU atlas with the two appended flow sprites
present. All downloads verified SHA-1 and SHA-512 using the previous downloader.
No physical PICA200 or SD performance result is claimed.
