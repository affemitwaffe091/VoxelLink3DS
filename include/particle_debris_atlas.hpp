#pragma once
#include "atlas.hpp"
#include "mod_texture.hpp"
#include <array>
namespace mc {
// Reserve a bounded set of immutable-in-flight dynamic tile slots in the
// particle atlas. A slot is not retired before every admitted lifetime has
// elapsed; generation invalidates live references on resource reload.
class ParticleDebrisAtlas {
 struct Slot {ModTexturePixels pixels{};uint64_t used_until=0;bool valid=false;};
 std::array<Slot,24> slots_{};unsigned base_=0,count_=0;uint64_t generation_=0,revision_=0;
public:
 static constexpr unsigned capacity=24;
 bool initialize(TextureAtlas&,unsigned static_count);
 void reset(){base_=count_=0;for(auto& x:slots_)x.valid=false;++generation_;++revision_;}
 bool bind(TextureAtlas&,const ModTexturePixels&,uint64_t now,uint16_t& tile);
 uint64_t generation()const{return generation_;}uint64_t revision()const{return revision_;}
};
}
