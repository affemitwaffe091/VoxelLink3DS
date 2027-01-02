#include "compact_atlas.hpp"
#include "indexed_quads.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
static size_t index(int x,int y,int z){return ((y+1)*18+z+1)*18+x+1;}
static uint16_t cell(unsigned sky,unsigned block){return uint16_t(768|sky|(block<<4));}
int main(){
 MeshSnapshot s;s.states.resize(5832);s.light.cells.resize(5832);
 s.states[index(1,1,1)]=1;s.states[index(2,1,1)]=1;
 s.light.cells[index(1,2,1)]=cell(15,0);
 s.light.cells[index(2,2,1)]=cell(15,15);
 assert(face_light(s.light,1,1,1,1,1)==face_light(s.light,2,1,1,1,1));
 const auto sky=face_sky_loss(s.light,1,1,1,1,1);
 assert(sky==230&&face_sky_loss(s.light,2,1,1,1,1)==0);
 assert(face_sky_loss(s.light,1,1,1,0,-1)==0);
 TextureAtlas atlas;assert(atlas.initialize(64,16));
 auto rgba=diagnostic_tile(1);assert(atlas.insert(1,rgba.data(),rgba.size()));
 auto mesh=build_compact_mesh(s,atlas,48000,placeholder_style,nullptr,nullptr,nullptr,1,nullptr,nullptr,[](BlockState,void*){return AtlasAlpha::opaque;},nullptr,nullptr,nullptr,nullptr,nullptr,4);
 assert(mesh.stats.complete&&mesh.stats.quads>=6);
 unsigned tops[2]={},encoded=0;
 for(auto v:mesh.vertices){
  if(v.y==2&&compact_sky_loss(v))++encoded;
  if(v.y==2&&compact_sky_loss(v)==230)++tops[0];
  AlignedShortVertex g;assert(precise_aligned_short_vertex(v,g)&&unsigned(g.pad)==compact_sky_loss(v));
  auto f=compact_to_float(v);assert(f.x==v.x&&f.y==v.y&&f.z==v.z);
 }
 assert(tops[0]==6&&encoded==6);
 for(auto v:mesh.vertices)if(v.y==2&&v.x>=2&&v.x<=3&&compact_sky_loss(v)==0)++tops[1];
 assert(tops[1]>=6);
 assert(can_index_quads(mesh));
 CompactVertex c{256,512,768,255,255,255,255,0,32767,compact_pad(2,230)};
 AlignedShortVertex gpu{};assert(precise_aligned_short_vertex(c,gpu)&&gpu.x==256&&gpu.pad==230);
 assert(compact_to_float(c).x==1.f);
 // Quantized shader night values preserve observed torch illumination,
 // day factor 1 gives exactly the existing shade for all vertices.
 assert(std::abs((1.-sky/256.)-.1)<.0025);
 printf("Known sky/torch channels preserved in 16-byte mesh, greedy light split, exact fractional vertex and day/night coefficient PASS\n");
}
