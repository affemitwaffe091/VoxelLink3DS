#include "compact_atlas.hpp"
#include "indexed_quads.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static size_t index(int x,int y,int z){return ((y+1)*18+z+1)*18+x+1;}
static BlockStyle opaque(BlockState s,void*){return s?BlockStyle{1,1,1,1,true,true,true}:BlockStyle{0,0,0,0,false,false,false};}
static uint8_t shade(const CompactMesh& m,int x,int z){
 for(size_t i=0;i<m.vertices.size();i+=6){
  bool target=true;for(size_t k=0;k<6;k++){auto v=m.vertices[i+k];target&=v.y==2&&v.x>=1&&v.x<=2&&v.z>=1&&v.z<=2;}
  if(target)for(size_t k=0;k<6;k++){auto v=m.vertices[i+k];if(v.x==x&&v.z==z)return v.r;}
 }assert(false);return 0;
}
int main(){
 MeshSnapshot s;s.states.resize(5832);s.light.cells.resize(5832,783); // known sky15, block0
 s.states[index(1,1,1)]=1;s.states[index(0,2,1)]=2;s.states[index(1,2,0)]=2;s.states[index(0,2,0)]=2;
 TextureAtlas a;assert(a.initialize(64,16));auto t=diagnostic_tile(1);assert(a.insert(1,t.data(),t.size()));assert(a.insert(2,t.data(),t.size()));
 auto m=build_compact_mesh(s,a,48000,opaque,nullptr,nullptr,nullptr,1);
 assert(m.stats.complete&&can_index_quads(m));
 assert(shade(m,1,1)==163&&shade(m,2,2)==255);
 assert(shade(m,1,2)==224&&shade(m,2,1)==224);
 s.light.cells[index(0,2,1)]=0;s.light.cells[index(1,2,0)]=0;s.light.cells[index(0,2,0)]=0;
 auto unknown=build_compact_mesh(s,a,48000,opaque,nullptr,nullptr,nullptr,1);
 assert(unknown.stats.quads==m.stats.quads&&shade(unknown,1,1)==255);
 printf("Known corner AO 163/224/255, unknown neighbors fail open, same geometry and indexed topology PASS\n");
}
