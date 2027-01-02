#pragma once
#include "mod_texture.hpp"
#include <istream>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
enum class ItemStyleTint:uint8_t {none=0,dye=1,potion=2};
// Matching authorized original generated item model layers, with actual
// observed dye/potion RGB and exact trim-material selector supplied by caller.
// Unknown component variants remain the existing static representative icon.
class ItemStyleCatalog {
 struct Row{uint32_t item=0,rgb=0xffffff;std::string selector;ItemStyleTint tint=ItemStyleTint::none;std::vector<uint16_t> layers;};
 std::vector<Row> rows_;std::vector<ModTexturePixels> tiles_;
public:
 bool load(std::istream&,uint32_t protocol);
 bool render(uint32_t item,std::string_view trim_material,ItemStyleTint observed_tint,uint32_t observed_rgb,ModTexturePixels&)const;
 bool has(uint32_t item,std::string_view trim_material={})const;
 bool covers(const ItemStyleCatalog& baseline)const;
 size_t count()const{return rows_.size();}size_t tiles()const{return tiles_.size();}
};
}
