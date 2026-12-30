#include "compact_atlas.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static AtlasFaceTint top(BlockState,int axis,int dir,void*){return axis==1&&dir==1?AtlasFaceTint{128,255,64}:AtlasFaceTint{255,255,255};}
int main(){
 TextureAtlas a;assert(a.initialize());auto p=diagnostic_tile(1);assert(a.insert(1,p.data(),p.size()));
 World w;assert(w.set_block(1,1,1,1));auto snap=capture_section_mesh(w,{0,0,0});
 auto ref=build_compact_mesh(snap,a);
 auto tinted=build_compact_mesh(snap,a,48000,nullptr,nullptr,nullptr,nullptr,0,nullptr,nullptr,nullptr,nullptr,top,nullptr);
 assert(ref.stats.complete&&tinted.stats.complete&&ref.vertices.size()==36&&tinted.vertices.size()==36);
 unsigned changed=0;
 for(size_t i=0;i<36;++i){auto x=ref.vertices[i],y=tinted.vertices[i];
  assert(x.x==y.x&&x.y==y.y&&x.z==y.z&&x.u==y.u&&x.v==y.v&&x.a==y.a);
  if(x.r!=y.r||x.g!=y.g||x.b!=y.b){assert(y.y==2&&y.r==128&&y.g==255&&y.b==64);++changed;}
 }
 assert(changed==6);puts("PASS top-only tint changes six color vertices, exact geometry/UV/alpha preserved");
}
