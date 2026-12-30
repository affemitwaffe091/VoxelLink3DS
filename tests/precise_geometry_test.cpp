#include "indexed_quads.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static const std::vector<AtlasGeometryElement>* geometry(BlockState id,void* p){return id==1?static_cast<std::vector<AtlasGeometryElement>*>(p):nullptr;}
int main(){
 TextureAtlas a;assert(a.initialize());auto tex=diagnostic_tile(1);assert(a.insert(1,tex.data(),tex.size()));
 AtlasGeometryElement e;e.precise_pos=true;e.from_q4={0,4,0};e.to_q4={256,4,256};e.faces[3].tile=1;e.faces[3].uv={0,0,16,16};e.shade=false;
 std::vector<AtlasGeometryElement> elems{e};World w;assert(w.set_block(1,1,1,1));
 auto m=build_compact_mesh(capture_section_mesh(w,{0,0,0}),a,48000,nullptr,nullptr,nullptr,nullptr,0,geometry,&elems);
 assert(m.stats.complete&&m.vertices.size()==6);std::array<CompactVertex,4> four{};
 assert(index_quad(m.vertices.data(),four));
 for(auto v:four){auto f=compact_to_float(v);assert(v.pad==2&&f.y==1.f+4.f/256.f);AlignedShortVertex q{};assert(precise_aligned_short_vertex(v,q)&&q.y==260);assert(!aligned_short_vertex(v,q));}
 for(int i=0;i<=4096;++i){AlignedShortVertex q{};CompactVertex v{std::int16_t(i),std::int16_t(i),std::int16_t(i),255,255,255,255,0,32767,2};assert(precise_aligned_short_vertex(v,q));assert(q.x/256.f==compact_to_float(v).x);}
 puts("PASS zero-thickness plane exact fractional position, 4097 coordinate values; old aligned16 rejects new units");
}
