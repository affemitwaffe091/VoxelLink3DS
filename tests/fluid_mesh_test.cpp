#include "compact_atlas.hpp"
#include "fluid_material_bridge.hpp"
#include <fstream>
#include <cassert>
#include <set>
#include <cstdio>
using namespace mc;
static BlockStyle style(BlockState s,void*){
 if(!s)return {0,0,0,0,false,false,false};
 if(s==1)return {1,1,1,1,true,true,false};
 return {1,1,1,1,true,false,false};
}
static FluidCell classify(BlockState s,void*){
 if(!s)return {FluidKind::open,0};
 if(s==1)return {FluidKind::solid,0};
 if(s==2)return {FluidKind::water,0};
 if(s==3)return {FluidKind::water,5};
 if(s==4)return {FluidKind::lava,0};
 return {FluidKind::complex,0};
}
struct Materials {std::vector<AtlasGeometryElement> water,flow,lava;};
static const std::vector<AtlasGeometryElement>* geometry(BlockState s,void* context){
 auto& m=*static_cast<Materials*>(context);
 return s==2?&m.water:s==3?&m.flow:s==4?&m.lava:nullptr;
}
static AtlasAlpha alpha(uint32_t id,void*){return id==2?AtlasAlpha::blended:AtlasAlpha::opaque;}
static AtlasGeometryElement cuboid(int h,unsigned tile,bool blended){
 AtlasGeometryElement e;e.precise_pos=true;e.from_q4={0,0,0};e.to_q4={256,int16_t(h),256};
 for(auto& f:e.faces){f.tile=tile;f.uv={0,0,16,16};f.precise_uv=true;f.uv_q4={0,0,256,256};f.alpha_override=blended?2:0;f.cull=true;}
 return e;
}
int main(int argc,char** argv){
 TextureAtlas atlas;assert(atlas.initialize());
 for(unsigned i=0;i<4;++i){auto rgba=diagnostic_tile(i);assert(atlas.insert(i,rgba.data(),rgba.size()));}
 Materials m{{cuboid(224,2,true)},{cuboid(80,2,true)},{cuboid(224,3,false)}};
 World w;
 std::array<BlockState,SECTION_VOLUME> air{};
 for(int x=-1;x<=2;++x)for(int y=-1;y<=1;++y)for(int z=-1;z<=2;++z)assert(w.put_section({x,y,z},air.data()));
 assert(w.set_block(15,2,15,2)&&w.set_block(16,2,15,3)&&w.set_block(16,2,16,2));
 auto mesh=[&](SectionPos p,bool exact=true){
  auto s=capture_section_mesh(w,p,nullptr,exact?classify:nullptr);
  assert(s.valid());
  return build_compact_mesh(s,atlas,48000,style,nullptr,nullptr,nullptr,0,geometry,&m,alpha);
 };
 auto left=mesh({0,0,0}),right=mesh({1,0,0});
 assert(left.stats.complete&&right.stats.complete&&left.stats.quads==5&&right.stats.quads==4);
 assert(left.stats.opaque_vertices==0&&right.stats.opaque_vertices==0);
 // Shared edge top vertices from both sections quantize to bit-identical q4 values.
 std::set<std::pair<int,int>> l,r;
 for(auto v:left.vertices)if(v.pad==2&&v.x==4096&&v.y>512)l.insert({v.z,v.y});
 for(auto v:right.vertices)if(v.pad==2&&v.x==0&&v.y>512)r.insert({v.z,v.y});
 assert(l.size()==2&&l==r);
 auto static_left=mesh({0,0,0},false);
 assert(static_left.stats.quads==6); // absent optional classifier uses historical path
 // Unloaded diagonal invalidates completeness; no invented water topology.
 assert(w.erase_section({1,0,1}));
 auto fallback=mesh({0,0,0});assert(fallback.stats.quads==6&&fallback.stats.complete);
 assert(w.put_section({1,0,1},air.data()));
 auto loaded=mesh({0,0,0});assert(loaded.stats.quads==5);
 // Isolated opaque lava remains in opaque draw range, not water's blended pass.
 assert(w.set_block(4,4,4,4));auto mixed=mesh({0,0,0});
 assert(mixed.stats.complete&&mixed.stats.opaque_vertices==36&&mixed.stats.quads==11);
 for(unsigned i=0;i<36;++i)assert(mixed.vertices[i].pad==2);
 if(argc==3){
  FullVanillaMaterials actual;std::ifstream bundle(argv[1],std::ios::binary);
  assert(actual.load(bundle,779));
  FluidStateTable states;std::ifstream levels(argv[2],std::ios::binary);
  assert(states.load(levels,779,true));FluidMaterialBridge bridge{&states,&actual};
  World known;for(int x=-1;x<=2;++x)for(int y=-1;y<=1;++y)for(int z=-1;z<=2;++z)assert(known.put_section({x,y,z},air.data()));
  assert(known.set_block(15,2,15,89)&&known.set_block(16,2,15,94)&&known.set_block(16,2,16,89));
  auto real_mesh=[&](SectionPos p){
   auto s=capture_section_mesh(known,p,nullptr,FluidMaterialBridge::classify,&bridge);
   return build_compact_mesh(s,actual.atlas(),48000,FullVanillaMaterials::style_cb,&actual,FullVanillaMaterials::tile_cb,&actual,0,
       FullVanillaMaterials::geometry_cb,&actual,FullVanillaMaterials::alpha_cb,&actual,FullVanillaMaterials::tint_cb,&actual,FullVanillaMaterials::uv_cb,&actual);
  };
  auto lmesh=real_mesh({0,0,0}),rmesh=real_mesh({1,0,0});
  assert(lmesh.stats.complete&&rmesh.stats.complete&&lmesh.stats.quads==5&&rmesh.stats.quads==4);
  assert(lmesh.stats.opaque_vertices==0&&rmesh.stats.opaque_vertices==0);
  l.clear();r.clear();
  for(auto v:lmesh.vertices)if(v.pad==2&&v.x==4096&&v.y>512)l.insert({v.z,v.y});
  for(auto v:rmesh.vertices)if(v.pad==2&&v.x==0&&v.y>512)r.insert({v.z,v.y});
  assert(l.size()==2&&l==r);
  assert(known.set_block(4,4,4,105));auto lava=real_mesh({0,0,0});
  assert(lava.stats.opaque_vertices==36&&lava.stats.quads==11);
  std::puts("Private matching VFT4 owner bundle + verified actual water/lava state IDs: exact q4 seam/cull/alpha PASS");
 }
 std::puts("fluid precise mesh: diagonal snapshot, same-fluid cull, bit-identical cross-section top seam, static fallback, lava/water alpha PASS");
}
