#pragma once
#include "mod_texture.hpp"
#include <istream>
#include <map>
#include <vector>
namespace mc {
// Actual ordered owner-local sprite frame data; a renderer chooses an observed
// particle type and normalized presentation age. Block/item-debris models and
// absent dynamic effects remain explicit fallback, not invented textures.
class ParticleSpriteCatalog {
 std::map<uint16_t,std::vector<uint16_t>> records_;std::vector<ModTexturePixels> tiles_;
public:
 bool load(std::istream&,uint32_t expected_protocol);
 bool frame(uint32_t particle_type,double normalized_age,uint16_t& tile)const;
 size_t count()const{return records_.size();}
 const std::vector<ModTexturePixels>& tiles()const{return tiles_;}
};
}
