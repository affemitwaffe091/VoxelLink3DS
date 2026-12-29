# Gameplay wire adapter: protocol 779

Independent C++17 bounded gameplay packet subset, no third-party implementation imported. `encode_gameplay779(event,id,payload)` is a pure encoder returning false on unsupported events, leaving output unchanged. Call through the negotiated Play-state Protocol transport only. Movement/input/teleport confirm remain core protocol's responsibility; plug this encoder into the normal Gameplay emitter for other explicit user actions. No automated gameplay.

`GameplayWire779::apply(id,payload,gameplay)` handles bounded clientbound packet subset and returns handled, ignored, unsupported, malformed or limit. The caller routes only Play packets and owns disconnection/error handling. State is session scoped; reset on disconnect. The adapter does not replace world block-update logic in ClientSession.

## Factual schema evidence

Source pin [Botcraft/ProtocolCraft eb8e3da251681eb0486393fd7bdb20c0b713574c](https://github.com/adepierre/Botcraft/tree/eb8e3da251681eb0486393fd7bdb20c0b713574c), GPLv3 reference only. Queried exact `protocolCraft/include/protocolCraft/AllServerboundPackets.hpp` and `AllClientboundPackets.hpp`, preprocessed conditionals at PROTOCOL_VERSION=779 with includes removed, counted tuple entries; checked matching selected packet headers and nested field types. No GPL implementation copied. Reference sources establish field facts, not an actual official server trace.

| Direction | IDs and implemented subset |
|---|---|
| Serverbound | Attack 1 (entity ID); Container Click 18 (strict ordinary inventory whole-stack pickup/placement only); Container Close 19; Player Action 41; Punch 46 (empty, explicit user action only); Set Carried Item 54; Use Item On 66 |
| Clientbound | Add Entity 1; Container Close 18; Container Content 19; Container Slot 21; Move Entity 55/56/58; Open Screen 61; Remove Entities 79; Set Cursor Item 99; Health 107; Held Slot 108; System Chat 125; Teleport Entity 129 |

779 no longer defines Serverbound Swing; the existing visual Swing event refuses rather than substituting attack. Explicit Punch and Attack events remain distinct. The field observation for modern Interact 26 is entity ID, hand, packed location, secondary flag, not the old combined action enum; this interaction is deferred. Position packing uses signed 26/12/26 wire fields, with local bounds checked. Block-use requires ordinary valid normalized cursor coordinates and includes inside/world-border flags (local target has no world-border hit). Entity add consumes newer compressed movement field without inferring velocities; relative movement supports one or bounded up to 64 stepped deltas, applies endpoint only and ignores interpolation/duration; exact fixed-point base quantization not established. Teleport updates position/rotation only. Health/food and authoritative selected slot are retained.

Inventory reads zero-added-component Slot format (count, item ID, added/removed counts); removed-component IDs may be safely consumed but mark incomplete, unknown added components are not length-prefixed and invalidate matching container's click eligibility rather than fake parsing. Ordinary zero-component player storage/hotbar inventory slots 9..44, left click, one side empty: encode one exact changed slot and carried-item hashed slot using zero component hashes (no manufactured arbitrary hashes). No local speculative mutation; another click waits for authoritative complete snapshot or both newer slot state and cursor receipt. Other menus only display bounded component-free data, no speculative crafting/recipe or click support. No general player-inventory update mapping, additional component schemas or complex menu semantics yet. Chat uses bounded modern NBT parsing, retains plain string or simple root compound text only, not styling/translation/signing or click events. Overlay omitted. Outgoing chat remains unsupported at wire boundary until legitimate session/signing layer exists.

Direct source evidence includes selected packet headers under [Game/Serverbound](https://github.com/adepierre/Botcraft/tree/eb8e3da251681eb0486393fd7bdb20c0b713574c/protocolCraft/include/protocolCraft/Packets/Game/Serverbound) and [Game/Clientbound](https://github.com/adepierre/Botcraft/tree/eb8e3da251681eb0486393fd7bdb20c0b713574c/protocolCraft/include/protocolCraft/Packets/Game/Clientbound), plus NetworkPosition, LpVec3, PositionMoveRotation, Slot, HashedSlot, DataComponents and NBT Tag. Botcraft InventoryTasks source explicitly uses container-input 0 for normal left/right pickup after 775; no implementation imported.

## Verified host/ARM

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
  -fno-sanitize-recover=all -Iinclude source/wire.cpp source/gameplay.cpp source/gameplay_wire.cpp \
  tests/test_gameplay_wire.cpp -o build/test_gameplay_wire
build/test_gameplay_wire
```

All strict UBSan tests pass: independently written expected exact bytes for signed-position dig, held slot, explicit attack, punch, zero-patch inventory click and close; use payload shape; entity add/relative/stepped/remove, held/health/chat/window state; malformed trailing movement leaves state unchanged; normal click waits for both slot/cursor update; unsupported added components invalidate click state. Prior gameplay fixtures also pass and baseline ARM 3DSX compiles/links. The lead integrates normal ClientSession; this branch deliberately leaves main unchanged. No vanilla Minecraft server or actual physical 3DS test, no direct claim of playability.
