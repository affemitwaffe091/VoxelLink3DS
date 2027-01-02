#include "particle_visuals.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool sprite(uint32_t type,double age,uint16_t& tile,const void*){if(type!=120&&type!=21)return false;tile=age<.5?1:2;return true;}
int main(){TextureAtlas atlas;assert(atlas.initialize(64,16));std::array<uint8_t,1024> pixel{};pixel.fill(255);assert(atlas.insert(1,pixel.data(),pixel.size())&&atlas.insert(2,pixel.data(),pixel.size()));ParticleVisuals p;ParticleEvent779 e;e.position={0,0,3};e.count=1;e.options.type=120;assert(!p.add(e,{},1000));assert(p.add(e,{},1000,nullptr,nullptr,sprite)==1);
 e.options.type=21;e.options.color_known=true;e.options.color=0x22ff99;assert(p.add(e,{},1000,nullptr,nullptr,sprite)==1);
 auto frame=p.build_frame({}, {0,0,1},1100,sprite,nullptr,&atlas);assert(frame.fallback.empty()&&frame.sprites.vertices.size()==12&&frame.sprites.stats.opaque_vertices==0);bool white=false,tinted=false;for(auto v:frame.sprites.vertices){white|=v.r==1&&v.g==1&&v.b==1;tinted|=v.r<.2f&&v.g==1&&v.b>.5f;}assert(white&&tinted);
 auto later=p.build_frame({}, {0,0,1},1400,sprite,nullptr,&atlas);assert(later.sprites.vertices.size()==12&&later.sprites.vertices[0].u!=frame.sprites.vertices[0].u);
 assert(p.build({}, {0,0,1},1400).size()==12);assert(p.build_frame({}, {0,0,1},2000,sprite,nullptr,&atlas).sprites.vertices.empty());puts("Actual sprite lookup enables declared types, observed tint, frame progression, blended order and fallback PASS");}
