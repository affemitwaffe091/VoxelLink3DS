#include "player_transfer_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}}
bool PlayerTransferRules::load(const uint8_t*p,size_t n,uint32_t protocol,const std::array<uint8_t,32>&digest){
 if(!p||n<44||std::memcmp(p,"VIT1",4)||!protocol||be32(p+4)!=protocol||std::memcmp(p+12,digest.data(),32)||std::all_of(digest.begin(),digest.end(),[](auto v){return v==0;}))return false;
 size_t count=be32(p+8);if(!count||count>16384||n!=44+count*4)return false;
 std::vector<uint32_t> ids;ids.reserve(count);
 for(size_t i=0;i<count;++i){uint32_t v=be32(p+44+i*4);if(!v||v>INT32_MAX||(i&&v<=ids.back()))return false;ids.push_back(v);}ids_.swap(ids);
 // Exact 26.4.1 transfer projection identity already verified by loader.
 static constexpr uint8_t expected[32]={0xdb,0x82,0x33,0x52,0x4a,0xd7,0x3c,0xca,0x97,0x9d,0x9b,0xfc,0x7b,0xee,0x5c,0x1a,0xf4,0xf6,0x05,0x7b,0xd7,0x1b,0xed,0x1c,0x24,0xdf,0x26,0x65,0x7a,0x79,0x4d,0x9d};
 exact779_=protocol==779&&std::equal(digest.begin(),digest.end(),expected);return true;
}
bool PlayerTransferRules::permits(uint32_t id)const{return std::binary_search(ids_.begin(),ids_.end(),id);}
int PlayerTransferRules::equipment_slot(uint32_t id)const{
 if(!exact779_||!id||id>1685)return -1;
 // Factual registry projection: official 26.4.1 server reports equippable
 // slot and player applicability. No proprietary assets or copied engine code.
 switch(id){
 #include "vanilla_equipment_slots.inc"
 default:return permits(id)?0:-1;
 }
}
uint32_t PlayerTransferRules::max_damage(uint32_t id)const{
 if(!exact779_)return 0;
 switch(id){
 #include "vanilla_item_durability.inc"
 default:return 0;
 }
}
int PlayerTransferRules::item_interaction(uint32_t id)const{
 if(!exact779_||!id||id>1685)return -1;
 #include "vanilla_item_interaction.inc"
}
int PlayerTransferRules::block_interaction(uint32_t state)const{
 if(!exact779_||state>=37840)return -1;
 #include "vanilla_block_interaction.inc"
}
bool PlayerTransferRules::bare_hand_equivalent(uint32_t id)const{
 if(!exact779_||!id||id>1685)return false;
 switch(id){
 #include "vanilla_tool_ids.inc"
 default:return true;
 }
}
int PlayerTransferRules::fuel(uint32_t id,int kind)const{
 if(!exact779_||!id||id>1685)return -1;
 #include "vanilla_fuel_ids.inc"
 return -1;
}
bool PlayerTransferRules::storage_fit(uint32_t id)const{
 // Item.canFitInsideContainerItems is true except BlockItem referencing
 // ShulkerBoxBlock, as verified in the official server; 17 box variants.
 return exact779_&&id>0&&id<=1685&&!(id>=678&&id<=694);
}
}
