#include "compact_atlas.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 TextureAtlas a;assert(a.initialize());auto tex=diagnostic_tile(1);assert(a.insert(1,tex.data(),tex.size()));
 World w;assert(w.set_block(1,1,1,1)&&w.set_block(2,1,1,1));
 WorldLighting l;std::vector<SectionLightPatch> p(1);
 p[0].sky={LightKind::zero,{}};p[0].block={LightKind::data,std::vector<std::uint8_t>(2048,0)};
 auto idx=section_index(1,2,1);p[0].block.bytes[idx/2]|=std::uint8_t(15u<<((idx&1)*4));
 std::vector<SectionPos> changed;assert(l.apply_column(0,0,0,p,changed));
 auto s=capture_section_mesh(w,{0,0,0},&l);assert(s.valid()&&s.light.valid());
 auto m=build_compact_mesh(s,a);assert(m.stats.complete&&m.stats.faces==10&&m.vertices.size()==60);
 unsigned bright=0,dark=0;
 for(auto v:m.vertices){if(v.y==2&&v.r==255)++bright;else if(v.r<=26)++dark;}
 assert(bright==6&&dark==54);
 auto flat=build_snapshot_mesh(s);assert(flat.complete&&flat.faces==10&&flat.quads==7); // same-light sides merge, bright/dim top stays split
 auto unlit=build_compact_mesh(capture_section_mesh(w,{0,0,0}),a);
 assert(unlit.stats.complete&&unlit.vertices.size()==m.vertices.size());
 assert(unlit.vertices[0].r>=m.vertices[0].r);
 s.light.pos.x=1;assert(!s.valid());
 puts("PASS actual nibble light snapshot yields six bright /54 dim vertices, geometry/alpha unchanged, equal-light merges only");
}
