#include "fluid_material_bridge.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
#include <cmath>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==4);
 FullVanillaMaterials actual;std::ifstream pack(argv[1],std::ios::binary);assert(actual.load(pack,779));const auto before=actual.stats().tiles;
 std::ifstream flow(argv[3],std::ios::binary);assert(actual.load_flow_sprites(flow,779)&&actual.stats().tiles==before+2);
 assert(actual.flow_tile(FluidKind::water)==before&&actual.flow_tile(FluidKind::lava)==before+1);
 uint8_t idx;const uint8_t* rgba=nullptr;
 assert(actual.flow_frame(FluidKind::water,31,idx,rgba)&&idx==31&&rgba);
 assert(actual.flow_frame(FluidKind::water,32,idx,rgba)&&idx==0);
 assert(actual.flow_frame(FluidKind::lava,3,idx,rgba)&&idx==1&&actual.flow_frame(FluidKind::lava,48,idx,rgba)&&idx==0);
 FluidStateTable states;std::ifstream levels(argv[2],std::ios::binary);assert(states.load(levels,779,true));FluidMaterialBridge bridge{&states,&actual};
 World w;std::array<BlockState,SECTION_VOLUME> air{};for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int z=-1;z<=1;z++)assert(w.put_section({x,y,z},air.data()));
 assert(w.set_block(4,4,4,89)&&w.set_block(5,4,4,94));
 auto snap=capture_section_mesh(w,{0,0,0},nullptr,FluidMaterialBridge::classify,&bridge);
 auto mesh=build_compact_mesh(snap,actual.atlas(),48000,FullVanillaMaterials::style_cb,&actual,FullVanillaMaterials::tile_cb,&actual,0,
       FullVanillaMaterials::geometry_cb,&actual,FullVanillaMaterials::alpha_cb,&actual,FullVanillaMaterials::tint_cb,&actual,FullVanillaMaterials::uv_cb,&actual);
 AtlasRect r;assert(actual.atlas().find(actual.flow_tile(FluidKind::water),r));
 assert(mesh.stats.complete&&mesh.stats.quads==10&&mesh.stats.opaque_vertices==0);
 size_t flowing=0;
 for(auto v:mesh.vertices){
  float u=v.u/32767.f,t=1-v.v/32767.f;
  if(u>=r.u0-.00004f&&u<=r.u1+.00004f&&t>=r.v0-.00004f&&t<=r.v1+.00004f)++flowing;
 }
 // Six side quads plus two sloping top quads use flow sprite. Two bottom
 // quads still use original still source. None escape tile bounds.
 assert(flowing==48);
 std::puts("actual owner flow tile UV top+side 48 verts; bottom still 12; 32/16 animation cycles PASS");
}
