#include "compact_atlas.hpp"
#include "atlas_fixture.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
int main(){World w;TextureAtlas a;assert(mc_test::atlas_fixture(w,a));auto s=capture_section_mesh(w,{0,0,0});auto m=build_compact_mesh(s,a);auto f=build_textured_snapshot_mesh(s,a);assert(m.stats.complete&&m.vertices.size()==f.vertices.size());for(size_t i=0;i<m.vertices.size();i++){auto c=m.vertices[i];auto v=f.vertices[i];auto f32=compact_to_float(c);assert(f32.x==v.x&&f32.y==v.y&&f32.z==v.z);assert(std::abs(f32.r-v.r)<.004f&&std::abs(f32.g-v.g)<.004f&&std::abs(f32.b-v.b)<.004f&&std::abs(f32.a-v.a)<.004f);assert(c.u>=0&&c.v>=0);assert(std::abs(c.u/32767.f-v.u)<.000032f);assert(std::abs(c.v/32767.f-v.v)<.000032f);} World huge;assert(huge.set_block(29999999,0,29999999,1));auto n=build_compact_mesh(capture_section_mesh(huge,section_position(29999999,0,29999999)),a);assert(n.stats.complete&&n.vertices.size()==36);for(auto c:n.vertices)assert(c.x>=15&&c.x<=16&&c.z>=15&&c.z<=16);printf("PASS compact exact local positions/UV, %zu vertices %zu bytes vs %zu float bytes\n",m.vertices.size(),m.vertices.size()*16,f.vertices.size()*36);}
