#pragma once
#include <array>
#include <cstdint>
#include <istream>
#include <string_view>
#include <vector>
namespace mc {
constexpr unsigned effect_icon_side=18,effect_icon_count_779=41;
using EffectIconPixels=std::array<uint8_t,effect_icon_side*effect_icon_side*4>;
std::string_view canonical_mob_effect_name_779(uint32_t);
// Exact original raster dimensions, top-down unpremultiplied RGBA. Resolve
// an actual dynamic registry name or use a validated canonical adapter ID.
class EffectIconCatalog {
    std::vector<EffectIconPixels> sprites_;
public:
    bool load(std::istream&,uint32_t expected_protocol);
    const EffectIconPixels* lookup_name(std::string_view exact_name)const;
    const EffectIconPixels* lookup_canonical_id(uint32_t canonical_id)const;
    size_t size()const{return sprites_.size();}
};
}
