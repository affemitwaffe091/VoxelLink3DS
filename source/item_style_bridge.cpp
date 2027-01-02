#include "item_style_bridge.hpp"
#include "vanilla_registry_names.hpp"
namespace mc { namespace {
// Prior protocol adapters without explicit custom color retain a representative
// static potion icon. Never infer a color from unknown numeric IDs.
template<class Stack> auto potion_tint(const Stack& s,PotionVisualColor779 colors,uint32_t& rgb,int)->decltype(s.potion_color_present,s.potion_base_present,s.potion_simple,bool()){
 if(!s.potion_present)return false;
 if(s.potion_color_present){rgb=s.potion_color&0xffffffu;return true;}
 if(s.potion_simple){if(s.potion_base_present)return colors&&colors(s.potion_id,rgb);rgb=canonical_empty_potion_color_779();return true;}
 return false;
}
template<class Stack> bool potion_tint(const Stack&,PotionVisualColor779,uint32_t&,long){return false;}
}}
namespace mc {
bool lookup_observed_item_style779(const ItemStyleCatalog& catalog,const ModRegistry& registry,const ItemIcons& icons,const ItemStack& stack,ModTexturePixels& out,ItemIconKind& kind,PotionVisualColor779 potion){
 if(!stack.item||stack.count<=0||icons.has_overlay(stack.item))return false;
 if(!potion)potion=canonical_potion_color_779;
 std::string_view selector;
 if(stack.trim_present){const auto* key=registry.find_id("minecraft:trim_material",stack.trim_material);if(!key)return false;selector=key->name;}
 ItemStyleTint tint=ItemStyleTint::none;uint32_t rgb=0;
 if(stack.dyed_color_present&&stack.dyed_color<=0xffffffu){tint=ItemStyleTint::dye;rgb=stack.dyed_color;}
 else if(potion_tint(stack,potion,rgb,0)){tint=ItemStyleTint::potion;}
 if(!catalog.render(stack.item,selector,tint,rgb,out))return false;
 kind=ItemIconKind::flat;return true;
}
}
