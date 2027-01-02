#pragma once
#include "mods_wire.hpp"
namespace mc {
// Independent optional VoxelLink native extension handshake, NOT Fabric or
// Forge impersonation. A server plugin must explicitly offer this schema.
inline constexpr const char* native_capability_channel="voxellink:capabilities/v1";
inline constexpr const char* native_notice_channel="voxellink:hud_notice/v1";
struct NativeExtensionDiagnostics {
    uint32_t fabric_offers=0,fabric_missing=0;
    bool fabric_required=false;
    ModNegotiation negotiation=ModNegotiation::accepted;
};
struct NativeExtensionInput {
    ModDispatch dispatch=ModDispatch::unsupported;
    Bytes reply; // raw payload; send only via negotiated capability channel
    bool has_reply=false;
};
class NativeExtensionSession {
    ChannelRegistry channels_;
    uint64_t generation_=0,tick_=0,expires_=0;
    bool enabled_=false,negotiated_=false;
    std::string notice_;
    NativeExtensionDiagnostics diagnostics_;
    static bool cap_handler(void*,ModPhase,const uint8_t*,size_t);
    static bool notice_handler(void*,ModPhase,const uint8_t*,size_t);
public:
    NativeExtensionSession()=default;
    NativeExtensionSession(const NativeExtensionSession&)=delete;
    NativeExtensionSession& operator=(const NativeExtensionSession&)=delete;
    void begin(uint64_t connection_generation,bool owner_enabled);
    void clear(){begin(0,false);}
    // Compiled native extension registrations only. No package metadata may
    // invoke this or advertise arbitrary Java mods. Before negotiation.
    bool add_channel(const ChannelSpec&);
    NativeExtensionInput receive(uint64_t generation,ModPhase,const Bytes&,uint64_t game_tick);
    const ChannelRegistry& channels()const{return channels_;}
    const NativeExtensionDiagnostics& diagnostics()const{return diagnostics_;}
    std::string notice(uint64_t game_tick)const{return expires_>game_tick?notice_:std::string{};}
};
bool decode_native_capability_offer(const Bytes& raw,std::vector<ChannelOffer>&);
bool encode_native_capabilities(const std::vector<ChannelOffer>&,Bytes&);
}
