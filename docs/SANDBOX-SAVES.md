# v47 local sandbox persistence

Home > Play loads the active instance's independent native sandbox. It is
48x48x32 with three placeable block types, not Minecraft Java singleplayer.
The existing terrain is generated on first play. Block edits, player pose
(millimeter precision), orientation and selected hotbar slot persist.
Positions beyond the playable area save a default safe pose.

Storage: /voxellink-sandbox-0.a and .b (other instances use suffix 1-3).
VSB1 records are exactly 18472 bytes, two-bit block states, generation,
CRC32. The newest valid generation loads; a torn inactive slot cannot damage
the previous valid slot. Unrecognized or corrupt files are never silently
overwritten. An identical saved snapshot does not write another generation.
If recovery finds a corrupt sibling, changed saves are refused until the
owner backs it up and removes it. No arbitrary Java/Anvil import/export.
Autosave runs every 20 seconds, on returning to launcher, before leaving for
diagnostics or a server, and on orderly app shutdown. A failed manual save
retains the active world and prevents leaving via normal navigation. APT
forced termination is not a guaranteed save. Only explicitly opened local
sandbox sessions are eligible; multiplayer, fixtures, benchmarks and visual
probes never write these saves. Existing diagnostic mode remains separate.

Host tests verified block/pose/slot round trip, idempotent writes, newer
generation selection, recovery from a torn slot, refusal to overwrite
unknown files and refusal to save nonlocal block IDs. Physical N3DS save
and restore have not been qualified.
