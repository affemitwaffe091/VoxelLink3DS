#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace mc {
// This owner-side guard is independent of pack-ticket and content validation;
// caller must additionally prove an actual configuration phase and exact
// current ordered server tickets before and after the renderer transaction.
struct ConfigVisualOwnerFacts {
    bool world_empty=false,dimension_known=false,online_unknown=false,gameplay_verified=false,texture_patch=false,item_overlay=false;
};
struct ConfigVisualBindingView {
    std::string_view root,base_root,sha256;
    unsigned generation=0;
    std::array<uint8_t,32> item_digest{};
    bool direct_base=false;
};
inline bool config_visual_owner_ready(const ConfigVisualOwnerFacts& facts,std::string_view asset_root,const ConfigVisualBindingView& target,std::string_view prepared_root,unsigned prepared_generation,std::string_view prepared_sha256){
    if(!facts.world_empty||facts.dimension_known||facts.online_unknown||!facts.gameplay_verified||facts.texture_patch||facts.item_overlay||asset_root.empty()||target.generation==0||target.base_root!=asset_root||target.root.empty()||target.direct_base!=(target.root==asset_root)||target.generation!=prepared_generation||target.root!=prepared_root||target.sha256!=prepared_sha256||target.sha256.size()!=64)return false;
    for(char c:target.sha256)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    for(uint8_t b:target.item_digest)if(b)return true;
    return false;
}
}
