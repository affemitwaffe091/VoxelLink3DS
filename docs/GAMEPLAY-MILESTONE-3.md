# Milestone 3 gameplay / native UX
Independent worktree baseline 1b9cdd7. Physical v10 baseline retained by lead.

- Applet-free TouchKeyboard: explicit endpoint/chat editing modes, only printable ASCII,
  endpoint-specific characters, 260/256 byte limits, touch down (no repeat), shift/symbol pages,
  backspace, space (chat), accept (A/DONE), cancel (B), clear on close.
  Bottom console uses 29 rows, <=39 printable columns; keys at y80..199 with 24px
  row height; x32 cells and final action row x64. No applet, network, GPU state,
  credentials or auth. Caller validates accepted endpoint and initiates requested ordinary
  status only. Chat acceptance is not delivery; existing signed-chat transport is unsupported.
- gameplay_hud uses authoritative health/food when supplied by caller; unknown is explicit.
- Entity server position retained; separate visual interpolation moves toward endpoint over
  100ms, shortest yaw path; explicit teleport snaps. No collision/animation/AI claim.
- Neutral deterministic demo entity workload: caller-provided array, max96, 12x8 grid,
  triangle-wave movement, three sizes/colors; no allocation or trigonometry. Host
  sample generation (10,000 loops, 96 samples each) ~0.981us/frame on this host,
  UBSan enabled at -O2. Not physical PICA performance.
- Strict UBSan gameplay, controls, wire, UI, keyboard and entity demo regressions passed;
  ARM make -j2 linked. Physical testing and integrated UI/graphics ownership remain lead-only.

Known limits: no actual server recipe/crafting semantics, no signed chat, no complete item
component support, no font beyond console ASCII, no actual vanilla-server proof. This change
does not use swkbd or alter any physical device settings.

## Authoritative action receipts and climbable materials
Clientbound block acknowledgement is protocol 779 ID 5, one VarInt sequence,
verified against the factual packet tuple/preprocessing and
ClientboundBlockChangedAckPacket.hpp at Botcraft pin
eb8e3da251681eb0486393fd7bdb20c0b713574c. No third-party implementation copied.
Cumulative sequence receipt is monitored in Gameplay; duplicate/stale receipt
never regresses, future sequence ignored, malformed payload rejected. This
does NOT imply successful destruction/placement: only the server block update
changes the world. Exposes pending count without sending automatic retries.
No fixture server modified here; controlled packet fixture proves parsing and
state, lead/protocol coordinator owns integrated network fixture.

Optional explicit BlockCell.climbable (default false) permits bounded descent,
sneak hold and jump/collision ascent; no arbitrary state ID assumed. Water is
separate. Neutral material tests pass. No claim of exact server physics or
real registry coverage. Strict gameplay/control/wire/UI/keyboard UBSan tests
and ARM make -j2 passed.
