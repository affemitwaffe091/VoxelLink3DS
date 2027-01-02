#include "vanilla_registry_names.hpp"
#include <algorithm>
#include <iterator>
namespace mc { namespace {
struct Entry{uint32_t id;const char* name;};constexpr Entry entries[]={
#include "vanilla_item_ids_779.inc"
};
constexpr Entry potions[]={
#include "vanilla_potion_names_779.inc"
};
struct ColorEntry{uint32_t id,rgb;};constexpr ColorEntry colors[]={
#include "vanilla_potion_colors_779.inc"
};
constexpr Entry cooldown_groups[]={
#include "vanilla_cooldown_groups_779.inc"
{UINT32_MAX,""}
};
}
std::string_view canonical_item_name_779(uint32_t item){auto at=std::lower_bound(std::begin(entries),std::end(entries),item,[](const Entry& e,uint32_t n){return e.id<n;});return at!=std::end(entries)&&at->id==item?std::string_view(at->name):std::string_view{};}
bool canonical_item_id_779(std::string_view name,uint32_t& item){for(const auto& e:entries)if(name==e.name){item=e.id;return true;}return false;}
std::string_view canonical_potion_name_779(uint32_t potion){auto at=std::lower_bound(std::begin(potions),std::end(potions),potion,[](const Entry& e,uint32_t n){return e.id<n;});return at!=std::end(potions)&&at->id==potion?std::string_view(at->name):std::string_view{};}
bool canonical_potion_id_779(std::string_view name,uint32_t& potion){for(const auto& e:potions)if(name==e.name){potion=e.id;return true;}return false;}
bool canonical_potion_color_779(uint32_t potion,uint32_t& rgb){auto at=std::lower_bound(std::begin(colors),std::end(colors),potion,[](const ColorEntry& e,uint32_t n){return e.id<n;});if(at==std::end(colors)||at->id!=potion)return false;rgb=at->rgb;return true;}
uint32_t canonical_empty_potion_color_779(){return VCL_POTION_EMPTY_RGB;}
std::string_view canonical_default_cooldown_group_779(uint32_t item){auto at=std::lower_bound(std::begin(cooldown_groups),std::end(cooldown_groups),item,[](const Entry& e,uint32_t n){return e.id<n;});return at!=std::end(cooldown_groups)&&at->id==item?std::string_view(at->name):canonical_item_name_779(item);}
}
