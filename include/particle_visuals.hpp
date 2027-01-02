#pragma once
#include "gameplay_wire.hpp"
#include "mesh.hpp"
#include "textured_mesh.hpp"
#include <vector>
namespace mc {
// Bounded presentation of received protocol-779 events. No gameplay effects.
struct ParticleFrame {std::vector<MeshVertex> fallback;TexturedMesh sprites;};
class ParticleVisuals {
 struct Particle {Vec3 start,velocity;uint64_t born=0;float lifetime=0,size=0,gravity=0;uint32_t color=0,to=0,type=0;bool transition=false,tinted=false,dynamic_sprite=false;uint16_t debris_tile=UINT16_MAX;uint8_t fragment=0;uint64_t debris_generation=0;};
 std::vector<Particle> pool_;
 uint32_t random_=0x6d2b79f5;uint64_t window_=0;size_t admitted_=0;
 double uniform();double normal();
 public:
 static constexpr size_t capacity=256,burst_cap=64;
 using ColorLookup=bool(*)(const ParticleOptions779&,uint32_t&,void*);
 using SpriteLookup=bool(*)(uint32_t,double,uint16_t&,const void*);
 void clear(){pool_.clear();window_=0;admitted_=0;}
 size_t size()const{return pool_.size();}
 size_t add(const ParticleEvent779&,Vec3 eye,uint64_t now,ColorLookup=nullptr,void* context=nullptr,SpriteLookup sprite=nullptr,const void* sprite_context=nullptr,uint16_t debris_tile=UINT16_MAX,uint64_t debris_generation=0);
 std::vector<MeshVertex> build(Vec3 eye,Vec3 direction,uint64_t now);
 ParticleFrame build_frame(Vec3 eye,Vec3 direction,uint64_t now,SpriteLookup=nullptr,const void* sprite_context=nullptr,const TextureAtlas* atlas=nullptr,uint64_t debris_generation=0);
};
}
