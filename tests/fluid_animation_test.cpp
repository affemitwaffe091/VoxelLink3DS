#include <algorithm>
#include "fluid_animation.hpp"
#include "full_vanilla_materials.hpp"
#include "animated_atlas.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);FullVanillaMaterials m;std::ifstream pack(argv[1],std::ios::binary);assert(m.load(pack,779));
 FluidAnimation anim;std::ifstream file(argv[2],std::ios::binary);assert(anim.load(file,779,m.atlas())&&anim.count()==2);
 FluidAnimationFrame water,lava;assert(anim.frame(0,0,water)&&water.index==0&&anim.frame(1,0,lava)&&lava.index==0&&water.tile!=lava.tile);
 assert(anim.frame(0,1,water)&&water.index==0&&anim.frame(0,2,water)&&water.index==1);
 assert(anim.frame(0,62,water)&&water.index==31&&anim.frame(0,64,water)&&water.index==0);
 assert(anim.frame(1,38,lava)&&lava.index==19&&anim.frame(1,40,lava)&&lava.index==18&&anim.frame(1,74,lava)&&lava.index==1&&anim.frame(1,76,lava)&&lava.index==0);
 assert(anim.frame(0,2,water)&&anim.frame(1,4,lava));
 std::vector<uint8_t> packed(m.atlas().pixels().size());assert(pack_pica_atlas_rgba8(m.atlas(),packed.data(),packed.size()));
 TexturePatchSpans spans;assert(pack_pica_atlas_tile_rgba8(m.atlas(),water.tile,water.rgba,1024,packed.data(),packed.size(),spans));assert(pack_pica_atlas_tile_rgba8(m.atlas(),lava.tile,lava.rgba,1024,packed.data(),packed.size(),spans));
 // Independent complete pack oracle: reproduce original sequential IDs with
 // exactly the two changed frame inputs, preserving every other original tile.
 TextureAtlas expected;assert(expected.initialize(m.atlas().side(),16));
 for(unsigned id=0;id<m.stats().tiles;id++){
  AtlasRect r;assert(m.atlas().find(id,r));std::array<uint8_t,1024> px{};
  for(unsigned y=0;y<16;y++)std::copy_n(m.atlas().pixels().data()+(size_t(r.y+y)*m.atlas().side()+r.x)*4,64,px.data()+y*64);
  assert(expected.insert(id,id==water.tile?water.rgba:id==lava.tile?lava.rgba:px.data(),1024));
 }
 std::vector<uint8_t> oracle(packed.size());assert(pack_pica_atlas_rgba8(expected,oracle.data(),oracle.size())&&oracle==packed);
 std::istringstream wrong("VFA1");assert(!anim.load(wrong,779,m.atlas())&&anim.count()==2);
 puts("Actual 32 water/20 lava cells and 64/76 tick schedule, exact 4MiB packed two-frame patch versus full oracle PASS");
}
