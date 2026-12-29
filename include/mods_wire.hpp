#pragma once
#include "mods.hpp"
#include "wire.hpp"
namespace mc {
// Input is the already frame-validated CUSTOM_PAYLOAD packet body (without
// packet id), not a whole transport frame. No loader offers are inferred from
// arbitrary payloads; negotiation must separately establish capability.
// No automatic reply; each actual native adapter owns its outbound encoder.
ModDispatch dispatch_mod_payload(const ChannelRegistry&, ModPhase, const Bytes&);
}

namespace mc {
// Fabric API 0.169.x+26.4 Mod Protocol request diagnostics. Input is the
// custom payload body including its namespaced channel. No claim/response
// is generated: version predicates and actual implementations must be
// independently checked before any future negotiation adapter replies.
struct FabricProtocolOffer { std::string id,name,version,requirement; };
struct FabricProtocolRequest { std::vector<FabricProtocolOffer> offers; bool disconnect_on_missing=false; };
enum class FabricRequestRead { valid, unrelated, malformed };
FabricRequestRead decode_fabric_protocol_request(const Bytes&,FabricProtocolRequest&);
}
