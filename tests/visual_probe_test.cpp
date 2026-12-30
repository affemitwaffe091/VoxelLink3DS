#include "bench_worlds.hpp"
#include "bench_material.hpp"
#include "indexed_quads.hpp"
#include "mesh_empty.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace mc;World w(12u*1024u*1024u,8192);std::array<BlockState,SECTION_VOLUME>a{},b{};bool states[10]={};
 for(int x=-1;x<=1;++x)for(int z=-1;z<=2;++z)for(int y=0;y<2;++y){SectionPos p{x,y,z};generate_visual_probe_section(p,a);generate_visual_probe_section(p,b);assert(a==b&&w.put_section(p,a.data()));for(auto s:a){assert(s<10);states[s]=true;}}
 for(unsigned i=0;i<10;++i)assert(states[i]);
 TextureAtlas atlas;assert(bench_atlas(atlas));std::size_t verts=0,blended=0,fractional=0;
 for(auto& row:w.sections()){
  if(definitely_empty_section_mesh(w,row.first,bench_style,nullptr,bench_geometry,nullptr))continue;
  auto m=build_compact_mesh(capture_section_mesh(w,row.first),atlas,48000,bench_style,nullptr,nullptr,nullptr,0,bench_geometry,nullptr,bench_alpha,nullptr);
  assert(m.stats.complete&&can_index_quads(m));verts+=m.vertices.size();blended+=m.vertices.size()-m.stats.opaque_vertices;
  for(auto v:m.vertices){PairedPositionVertex p{};assert(pair_position_vertex(v,p));AlignedShortVertex q{};assert(aligned_short_vertex(v,q));auto f=compact_to_float(v);assert(q.x/16.f==f.x&&q.y/16.f==f.y&&q.z/16.f==f.z&&q.pad==0);assert(q.r==v.r&&q.g==v.g&&q.b==v.b&&q.a==v.a&&q.u==v.u&&q.v==v.v);if(v.pad)++fractional;}
 }
 auto cam=visual_probe_camera();assert(cam.x==8&&cam.y==6&&cam.z==6&&cam.yaw==0&&cam.pitch==9);
 assert(w.section_count()==24&&verts&&blended&&fractional);
 std::printf("PASS fixed visual oracle: %zu sections, %zu vertices, %zu blended, %zu fractional, aligned16 source exact, camera frozen\n",w.section_count(),verts,blended,fractional);
}
