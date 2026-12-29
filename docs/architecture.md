# Architecture and acceptance gates
- Versioned wire schemas, bounded incremental parsing and compression; target latest stable 26.4.1 once exact packet/registry data are verified. Test fixture protocol 765 is not a supported release claim.
- Status request against local fixture, then authorized controlled server: configuration, registry synchronization, chunks, movement, inventory, entities, chat. No live public server tests without permission.
- Microsoft device authorization using an approved client registration, TLS validation, ownership, encrypted session and protected refresh storage. Never collect passwords or ship borrowed application credentials.
- Sparse palette chunks, bounded mesh queues, face culling, adaptive view distance; PICA200 400x240 first. Worker core affinity after platform validation.
- Generic namespaced registries, resource-pack and mod asset import with bounded decompression and validation, versioned custom message handlers, capability negotiation for Fabric/NeoForge. Arbitrary Java mod execution is not assumed. Unknown required behavior must report incompatibility, not fake support.
- Original assets or user-provided legitimately obtained assets only. Preserve licenses.
- CIA: verify title ID uniqueness and N3DS memory mode; do not install or launch while other physical QA is active.
