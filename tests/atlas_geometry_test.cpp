#include "compact_atlas.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static BlockStyle style(BlockState id,void*){
 if(!id)return {0,0,0,0,false,false,false};
 if(id==1)return {1,1,1,1,true,true,false};
 if(id==2)return {1,1,1,1,true,false,false}; // half-block model
 if(id==3)return {1,1,1,1,true,false,false,true}; // per-block blended
 return {1,1,1,1,true,false,false}; // cutout
}
static const std::vector<AtlasGeometryElement>* geometry(BlockState id,void* ctx){
 return id==2?static_cast<std::vector<AtlasGeometryElement>*>(ctx):nullptr;
}
static AtlasAlpha alpha(std::uint32_t id,void*){
 return id==3?AtlasAlpha::blended:id==4?AtlasAlpha::cutout:AtlasAlpha::opaque;
}
int main(){
 TextureAtlas atlas;assert(atlas.initialize());
 for(unsigned id=0;id<5;++id){auto pixels=diagnostic_tile(id);assert(atlas.insert(id,pixels.data(),pixels.size()));}
 AtlasGeometryElement slab;slab.from={0,0,0};slab.to={16,8,16};
 for(auto& face:slab.faces)face={4,{0,0,16,16},true};
 slab.faces[3]={3,{4,2,12,14},false}; // blended top
 std::vector<AtlasGeometryElement> g{slab};
 World w;assert(w.set_block(1,1,1,2));assert(w.set_block(2,1,1,1));assert(w.set_block(4,1,1,3));
 auto snap=capture_section_mesh(w,{0,0,0});
 auto mesh=build_compact_mesh(snap,atlas,48000,style,nullptr,nullptr,nullptr,0,geometry,&g,alpha);
 // Neighbor cube 6 opaque, model 4 cutout faces + blended top; east culled.
 // Transparent cube 6 faces. Custom slab must not be emitted as full cube.
 assert(mesh.stats.complete&&mesh.stats.quads==17&&mesh.stats.opaque_vertices==60&&mesh.vertices.size()==102);
 unsigned custom=0,top=0;
 for(std::size_t i=0;i<mesh.vertices.size();++i){
  auto c=mesh.vertices[i];auto v=compact_to_float(c);
  if(!c.pad)continue;
  ++custom;assert(v.x>=1&&v.x<=2&&v.y>=1&&v.y<=1.5&&v.z>=1&&v.z<=2&&v.a==1);
  if(i>=mesh.stats.opaque_vertices){++top;assert(v.y==1.5f);}
 }
 assert(custom==30&&top==6);
 auto overflow=build_compact_mesh(snap,atlas,100,style,nullptr,nullptr,nullptr,0,geometry,&g,alpha);
 assert(!overflow.stats.complete&&overflow.vertices.empty());
 g[0].to[1]=0;
 auto supported_plane=build_compact_mesh(snap,atlas,48000,style,nullptr,nullptr,nullptr,0,geometry,&g,alpha);
 assert(supported_plane.stats.complete&&!supported_plane.vertices.empty());
 g[0].to[2]=0; // two flat axes are degenerate, unlike VFT4 plane geometry
 auto bad=build_compact_mesh(snap,atlas,48000,style,nullptr,nullptr,nullptr,0,geometry,&g,alpha);
 assert(!bad.stats.complete&&bad.vertices.empty());
 puts("PASS explicit half-block model, boundary cull, exact sixteenth positions, cutout/blended split, atomic limits");
}
