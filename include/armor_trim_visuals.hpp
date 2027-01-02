#pragma once
#include "mod_texture.hpp"
#include <array>
#include <istream>
#include <string_view>
#include <vector>
namespace mc {
// Optional owner-local palette-indexed trim sheets and exact palette colors.
// This catalog has no proprietary pixels compiled into the application.
class ArmorTrimCatalog {
 struct Pattern {std::string name;std::array<uint8_t,4096> pixels{};};
 struct Palette {std::string name;std::array<uint8_t,32> rgba{};};
 std::vector<Pattern> patterns_;std::vector<Palette> palettes_;
public:
 bool load(std::istream&,uint32_t expected_protocol);
 size_t patterns()const{return patterns_.size();}size_t palettes()const{return palettes_.size();}
 // Pattern/material are observed exact registry names. Armor item is the
 // exact item registry name; matching metal uses its authored darker palette.
 // Faces use existing actor gear UV basis and actual sheet alpha.
 bool tile(std::string_view pattern,std::string_view material,std::string_view armor_item,
           unsigned slot,unsigned role,unsigned face,ModTexturePixels&)const;
};
}
