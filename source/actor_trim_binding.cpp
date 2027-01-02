#include "actor_trim_binding.hpp"
#include "vanilla_registry_names.hpp"
namespace mc {
ActorTrimBind bind_observed_actor_trim779(const ModRegistry& registry,const ArmorTrimCatalog& trims,ActorSkinCatalog& actors,const ItemStack& item,unsigned slot,ActorTrimLayers& out){
 if(!item.trim_present||!item.item||item.count<=0)return ActorTrimBind::none;
 if(item.trim_material>0x7fffffffu||item.trim_pattern>0x7fffffffu)return ActorTrimBind::registry_unknown;
 const auto* palette=registry.find_id("minecraft:trim_material",item.trim_material);const auto* motif=registry.find_id("minecraft:trim_pattern",item.trim_pattern);
 if(!palette||!motif)return ActorTrimBind::registry_unknown;
 const auto* live=registry.find_id("minecraft:item",item.item);
 // Vanilla configuration does not necessarily transmit static item names.
 // LocalVisualTypes only carries entity/block-entity names, so use the
 // exact matching canonical item ABI already validated by the session.
 const std::string_view armor=live?std::string_view(live->name):canonical_item_name_779(item.item);
 if(armor.empty())return ActorTrimBind::item_unknown;
 return actors.bind_trim(trims,motif->name,palette->name,armor,item.item,slot,out)?ActorTrimBind::bound:ActorTrimBind::unavailable;
}
}
