#include "fluid_material_bridge.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);FullVanillaMaterials actual;std::ifstream pack(argv[1],std::ios::binary);assert(actual.load(pack,779));
 FluidStateTable states;std::ifstream levels(argv[2],std::ios::binary);assert(states.load(levels,779,true)&&states.water_source()==89);FluidMaterialBridge bridge{&states,&actual};
 size_t eligible=0,held=0;
 for(BlockState state=0;state<states.entries();state++){
  auto c=states.lookup(state);if(c.kind!=FluidKind::waterlogged_bottom_slab&&c.kind!=FluidKind::waterlogged_top_slab)continue;
  auto verified=FluidMaterialBridge::classify(state,&bridge);if(verified.kind==FluidKind::complex){++held;continue;}
  assert(verified.kind==c.kind&&verified.overlay_tile);++eligible;
 }
 assert(eligible&&eligible+held==212);
 World w;std::array<BlockState,SECTION_VOLUME> air{};for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int z=-1;z<=1;z++)assert(w.put_section({x,y,z},air.data()));
 auto build=[&](){auto snap=capture_section_mesh(w,{0,0,0},nullptr,FluidMaterialBridge::classify,&bridge);return build_compact_mesh(snap,actual.atlas(),48000,FullVanillaMaterials::style_cb,&actual,FullVanillaMaterials::tile_cb,&actual,0,FullVanillaMaterials::geometry_cb,&actual,FullVanillaMaterials::alpha_cb,&actual,FullVanillaMaterials::tint_cb,&actual,FullVanillaMaterials::uv_cb,&actual);};
 assert(w.set_block(4,4,4,16004));auto bottom=build();assert(bottom.stats.complete&&bottom.stats.opaque_vertices==36&&bottom.vertices.size()==66);
 for(size_t i=36;i<bottom.vertices.size();i++)assert(bottom.vertices[i].y>=4*256+128&&bottom.vertices[i].y<=4*256+227);
 assert(w.set_block(4,4,4,16002));auto top=build();assert(top.stats.complete&&top.stats.opaque_vertices==36&&top.vertices.size()==66);
 for(size_t i=36;i<top.vertices.size();i++)assert(top.vertices[i].y>=4*256&&top.vertices[i].y<=4*256+128);
 assert(w.set_block(5,4,4,16002));auto seam=build();assert(seam.stats.complete&&seam.vertices.size()-seam.stats.opaque_vertices==48);
 // Mixed pure-fluid boundary: never invent unsupported shape; original solid
 // remains, while neighbor's existing pure-water fallback is unchanged.
 assert(w.set_block(5,4,4,89));auto held_mesh=build();assert(held_mesh.stats.complete&&held_mesh.stats.opaque_vertices>=36);
 for(size_t i=held_mesh.stats.opaque_vertices;i<held_mesh.vertices.size();i++)assert(held_mesh.vertices[i].x>=5*256);
 assert(w.set_block(5,4,4,0));assert(w.set_block(4,4,4,16004));assert(w.set_block(4,5,4,1));auto cover=build();assert(cover.stats.complete&&cover.vertices.size()==cover.stats.opaque_vertices);
 printf("actual %zu/212 verified half-cube slab states, held %zu. Solid model retained; top/bottom complement bounds, same slab seam cull, mixed/covered hold PASS\n",eligible,held);
 std::array<std::array<float,2>,4> uv{};FluidSurface surface;surface.known_corners=15;surface.heights={.8f,.2f,.2f,.8f};assert(fluid_downhill_uv(surface,uv));for(auto p:uv)assert(p[0]>=0&&p[0]<=1&&p[1]>=0&&p[1]<=1);
 assert((uv[0]==std::array<float,2>{.75f,.25f}&&uv[1]==std::array<float,2>{.75f,.75f}&&uv[2]==std::array<float,2>{.25f,.75f}&&uv[3]==std::array<float,2>{.25f,.25f}));
 surface.heights={.8f,.8f,.2f,.2f};assert(fluid_downhill_uv(surface,uv));assert((uv[0]==std::array<float,2>{.25f,.25f}&&uv[2]==std::array<float,2>{.75f,.75f}));
 surface.heights.fill(.5f);assert(!fluid_downhill_uv(surface,uv));
}
