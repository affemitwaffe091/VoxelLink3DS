#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
// A metadata download is not a gameplay implementation. Keep the accepted
// protocol set explicit; new adapters must provide matching wire and registries.
enum class AdapterState { unsupported, partial, implemented };
// Wire/data ABI is separate from network handshake version. 26.4 and
// 26.4.1 have identical official packet/block/registry reports; the only
// changed play packet codec is unsupported ServerboundSetGameRulePacket.
// Future non-identical adapters must implement their own normalization.
struct VersionCapability {
    uint32_t protocol;
    const char* display_name;
    AdapterState adapter_state;
    uint32_t wire_abi;
    bool native_live_qualified;
    constexpr bool playable() const { return adapter_state==AdapterState::implemented; }
};
constexpr VersionCapability version_capability(uint32_t protocol) {
    return protocol==779 ? VersionCapability{779,"26.4.1",AdapterState::implemented,779,true}
         : protocol==778 ? VersionCapability{778,"26.4",AdapterState::implemented,779,true}
         : protocol==777 ? VersionCapability{777,"26.3",AdapterState::partial,777,false}
         : protocol==774 ? VersionCapability{774,"1.21.11",AdapterState::partial,774,false}
                         : protocol==767 ? VersionCapability{767,"1.21.1",AdapterState::partial,767,false}
                         : VersionCapability{protocol,"Unsupported",AdapterState::unsupported,0,false};
}
constexpr VersionCapability version_capability_for_id(std::string_view id){
    return id=="26.4.1"?version_capability(779):id=="26.4"?version_capability(778):id=="26.3"?version_capability(777):id=="1.21.11"?version_capability(774):id=="1.21.1"?version_capability(767):version_capability(0);
}
struct ServerStatus {
    int32_t protocol=-1;
    std::string version_name,description;
    int32_t online=-1,max_players=-1;
    std::vector<uint8_t> favicon_png; // Optional validated 64x64 PNG envelope; pixel decode belongs to UI.
};
bool parse_server_status(std::string_view,ServerStatus&);
}
