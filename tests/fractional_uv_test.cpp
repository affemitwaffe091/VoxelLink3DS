#include "compact_atlas.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace mc;
static const std::vector<AtlasGeometryElement>* geometry(BlockState id,void* p){return id==1?static_cast<std::vector<AtlasGeometryElement>*>(p):nullptr;}
int main(){
 TextureAtlas a;assert(a.initialize());auto tex=diagnostic_tile(1);assert(a.insert(1,tex.data(),tex.size()));
 AtlasGeometryElement e;e.from={0,0,0};e.to={16,8,16};e.shade=false;
 auto& face=e.faces[0];face.tile=1;face.uv={0,0,15,16};face.uv_q4={8,4,248,252};face.precise_uv=true;face.uv_corners=0xe4;
 std::vector<AtlasGeometryElement> elems{e};
 World w;assert(w.set_block(1,1,1,1));auto snap=capture_section_mesh(w,{0,0,0});
 auto m=build_compact_mesh(snap,a,48000,nullptr,nullptr,nullptr,nullptr,0,geometry,&elems);
 assert(m.stats.complete&&m.vertices.size()==6);AtlasRect rect;assert(a.find(1,rect));
 for(auto v:m.vertices){assert(v.r==255&&v.g==255&&v.b==255);auto f=compact_to_float(v);float u0=rect.u0+(rect.u1-rect.u0)*8.f/256.f,u1=rect.u0+(rect.u1-rect.u0)*248.f/256.f;
 assert(std::abs(f.u-u0)<.000032f||std::abs(f.u-u1)<.000032f);}
 elems[0].shade=true;auto shaded=build_compact_mesh(snap,a,48000,nullptr,nullptr,nullptr,nullptr,0,geometry,&elems);
 assert(shaded.vertices.size()==6&&shaded.vertices[0].r==191);
 puts("PASS precise fractional UV and explicit unshaded face, no position/alpha change");
}
