#pragma once
#include "mod_texture.hpp"
#include <istream>
#include <string_view>
#include <vector>
namespace mc {
struct PaintingArt {std::string name;uint8_t width=0,height=0;uint16_t first=0;};
class WorldActorArt {
 std::vector<PaintingArt> paintings_;std::vector<ModTexturePixels> tiles_;uint16_t back_=0,orb_=0;
public:
 bool load(std::istream&,uint32_t expected);
 const PaintingArt* painting(std::string_view exact)const;
 const std::vector<ModTexturePixels>& tiles()const{return tiles_;}
 size_t paintings()const{return paintings_.size();}
 uint16_t back_tile()const{return back_;}uint16_t orb_tile()const{return orb_;}
};
}
