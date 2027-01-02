#pragma once
#include <cstdint>
#include <string_view>
namespace mc {
// Factual exact canonical 779 ABI names. Only use numeric IDs already
// translated/validated into that registry; no dynamic server ID assumptions.
std::string_view canonical_item_name_779(uint32_t item);
bool canonical_item_id_779(std::string_view name,uint32_t& item);
std::string_view canonical_potion_name_779(uint32_t potion);
bool canonical_potion_id_779(std::string_view name,uint32_t& potion);
// Default PotionContents RGB from factual local official prototype observations.
bool canonical_potion_color_779(uint32_t potion,uint32_t& rgb);
uint32_t canonical_empty_potion_color_779();
std::string_view canonical_default_cooldown_group_779(uint32_t item);
}
