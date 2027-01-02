#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
namespace mc {
struct BlockStatePropertyView {std::string_view key,value;};
struct CanonicalBlockState779 {std::string_view name;std::vector<BlockStatePropertyView> properties;};
// Matching official factual 779/778 registry only. No arbitrary server IDs,
// partial property inference or guessed defaults. Output unchanged on failure.
bool canonical_blockstate_779(uint32_t canonical_id,CanonicalBlockState779&);
bool canonical_blockstate_id_779(std::string_view exact_name,const std::vector<BlockStatePropertyView>& complete_properties,uint32_t& canonical_id);
// Use only when the actual wire/NBT format explicitly defines omitted state
// as the default. This is the verified official default, not the first state.
bool canonical_default_blockstate_779(std::string_view exact_name,uint32_t& canonical_id);
}
