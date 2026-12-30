#include "compact_atlas.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
using namespace mc;
static BlockStyle opaque(BlockState s,void*){return {1,1,1,1,s!=0,s!=0,s!=0};}
static uint32_t tile(BlockState,int,int,void*){return 1;}
static AtlasAlpha alpha(uint32_t,void*){return AtlasAlpha::opaque;}
static AtlasFaceTint fallback(BlockState,int,int,void*){return {145,194,88};}
static BiomeTintKind kind(BlockState,int axis,int dir,uint8_t index,void*){return axis==1&&dir==1&&index==255?BiomeTintKind::grass:BiomeTintKind::none;}
int main(){
 TextureAtlas a;assert(a.initialize(32,16));std::array<uint8_t,1024> pixels{};pixels.fill(255);assert(a.insert(1,pixels.data(),pixels.size()));
 World w;assert(w.set_block(2,0,0,1)&&w.set_block(3,0,0,1));
 auto s=capture_section_mesh(w,{0,0,0});s.light.has_biomes=true;std::vector<uint32_t> values(biome_cells,0);values[section_index(3,0,0)]=1;assert(s.light.biomes.assign(values.data(),values.size()));
 BiomeTintTable b;std::istringstream input("VBT1 779\ndemo:a ff0000 - - - -\ndemo:b 00ff00 - - - -\nEND\n");assert(b.load(input,779));
 ModRegistry registry;assert(registry.replace_ordered("minecraft:worldgen/biome",{"demo:a","demo:b"}));assert(b.bind(registry,true));
 auto build=[&](unsigned lod,const BiomeTintTable* t){return build_compact_mesh(s,a,48000,opaque,nullptr,tile,nullptr,1,nullptr,nullptr,alpha,nullptr,fallback,nullptr,nullptr,nullptr,lod,t,kind,nullptr);};
 auto full=build(1,&b),far=build(4,&b),legacy=build(4,nullptr);
 assert(full.stats.complete&&far.stats.complete&&legacy.stats.complete);
 assert(full.stats.faces==10&&far.stats.faces==10&&far.stats.quads==legacy.stats.quads+1);
 unsigned red=0,green=0;for(auto v:far.vertices){red+=v.r==255&&v.g==0&&v.b==0;green+=v.r==0&&v.g==255&&v.b==0;}assert(red==6&&green==6);
 assert(s.light.biomes.try_set_existing(section_index(3,0,0),0));auto same=build(4,&b);assert(same.stats.quads==legacy.stats.quads);
 s.light.has_biomes=false;auto absent=build(4,&b);assert(absent.vertices.size()==legacy.vertices.size());for(size_t i=0;i<absent.vertices.size();++i){auto x=absent.vertices[i],y=legacy.vertices[i];assert(x.r==y.r&&x.g==y.g&&x.b==y.b&&x.a==y.a);}
 printf("Biome actual per-block RGB separates adjacent LOD faces, same tint merges, unknown fallback exact: full=%zu far=%zu same=%zu\n",full.stats.quads,far.stats.quads,same.stats.quads);
}
