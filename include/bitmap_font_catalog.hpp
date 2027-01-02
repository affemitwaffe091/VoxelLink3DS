#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <istream>
#include <vector>
namespace mc {
struct BitmapGlyph {uint32_t codepoint=0;uint8_t width=0,height=0,ascent=0,advance=0;std::array<uint16_t,16> rows{};};
// Strict scalar lookup, no replacement of the prior catalog on invalid input.
class BitmapFontCatalog {
 std::vector<BitmapGlyph> glyphs_;
public:
 bool load(std::istream&,uint32_t protocol);
 const BitmapGlyph* lookup(uint32_t codepoint)const;
 size_t size()const{return glyphs_.size();}
 bool covers(const BitmapFontCatalog& baseline)const;
};
}
