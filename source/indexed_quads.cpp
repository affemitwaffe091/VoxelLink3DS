#include "indexed_quads.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
namespace mc {
PairedColorVertex pair_color_vertex(CompactVertex c) noexcept{
 auto f=compact_to_float(c);
 return {f.x,f.y,f.z,float(unsigned(c.r)*256u+c.g),float(unsigned(c.b)*256u+c.a),f.u,f.v};
}
bool pair_position_vertex(CompactVertex c,PairedPositionVertex& out) noexcept{
 if(!compact_pad_valid(c)||compact_units(c)>1)return false;
 const int scale=compact_units(c)==1?1:16;
 int x=int(c.x)*scale,y=int(c.y)*scale,z=int(c.z)*scale;
 if(x<0||x>256||y<0||y>256||z<0||z>256)return false;
 auto f=pair_color_vertex(c);
 out={float(y==256?-x-1:x*256+y),f.z,f.rg,f.ba,f.u,f.v};return true;
}
bool aligned_short_vertex(CompactVertex c,AlignedShortVertex& out) noexcept{
 if(!compact_pad_valid(c)||compact_units(c)>1)return false;
 const int scale=compact_units(c)==1?1:16;
 int x=int(c.x)*scale,y=int(c.y)*scale,z=int(c.z)*scale;
 if(x<0||x>256||y<0||y>256||z<0||z>256||c.u<0||c.v<0)return false;
 out={std::int16_t(x),std::int16_t(y),std::int16_t(z),0,c.r,c.g,c.b,c.a,c.u,c.v};return true;
}
bool precise_aligned_short_vertex(CompactVertex c,AlignedShortVertex& out)noexcept{
 if(!compact_pad_valid(c))return false;
 const int scale=compact_units(c)==2?1:compact_units(c)==1?16:256;
 int x=int(c.x)*scale,y=int(c.y)*scale,z=int(c.z)*scale;
 if(x< -256||x>4352||y< -256||y>4352||z< -256||z>4352||c.u<0||c.v<0)return false;
 out={std::int16_t(x),std::int16_t(y),std::int16_t(z),std::int16_t(compact_sky_loss(c)),c.r,c.g,c.b,c.a,c.u,c.v};return true;
}
namespace {
bool equal(CompactVertex a,CompactVertex b) noexcept {
 return a.x==b.x&&a.y==b.y&&a.z==b.z&&a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a&&a.u==b.u&&a.v==b.v&&a.pad==b.pad;
}
}
bool index_quad(const CompactVertex* s,std::array<CompactVertex,4>& dst) noexcept{
 if(!s||!equal(s[0],s[3]))return false;
 if(equal(s[2],s[4])){
   // A B C / A C D
   dst={s[0],s[1],s[2],s[5]};return true;
 }
 if(equal(s[1],s[5])){
   // A C B / A D C. Rotate each triangle cyclically, no winding change.
   // C B A / C A D -> shared 0 1 2 / 0 2 3.
   dst={s[1],s[2],s[0],s[4]};return true;
 }
 return false;
}
bool can_index_quads(const CompactMesh& m) noexcept{
 if(!m.stats.complete||m.vertices.size()>indexed_quad_count_limit*6||m.vertices.size()%6||
    m.stats.opaque_vertices>m.vertices.size()||m.stats.opaque_vertices%6)return false;
 std::array<CompactVertex,4> four{};
 for(std::size_t i=0;i<m.vertices.size();i+=6)if(!index_quad(m.vertices.data()+i,four))return false;
 return true;
}
bool fill_shared_quad_indices(std::uint16_t* out,std::size_t count) noexcept{
 if(!out||!count||count%6||count>indexed_quad_count_limit*6)return false;
 for(std::size_t i=0;i<count/6;++i){
   const auto base=static_cast<std::uint16_t>(i*4);
   out[6*i]=base;out[6*i+1]=base+1;out[6*i+2]=base+2;
   out[6*i+3]=base;out[6*i+4]=base+2;out[6*i+5]=base+3;
 }
 return true;
}
bool sort_precise_quad_indices(const AlignedShortVertex* vertices,std::size_t quads,Vec3 direction,uint16_t* out,std::size_t count){
 if(!vertices||!out||!quads||quads>indexed_quad_count_limit||count!=quads*6)return false;
 const double norm=direction.x*direction.x+direction.y*direction.y+direction.z*direction.z;
 if(!std::isfinite(norm)||norm<.001||norm>4.)return false;
 struct Key{float depth;uint16_t quad;};std::vector<Key> order;order.reserve(quads);
 for(size_t q=0;q<quads;++q){int x=0,y=0,z=0;for(size_t v=0;v<4;++v){const auto& p=vertices[q*4+v];x+=p.x;y+=p.y;z+=p.z;}
  // Translation is common to every face in this section and irrelevant;
  // use the actual camera direction and original exact fractional units.
  const float depth=float(x*direction.x+y*direction.y+z*direction.z);
  order.push_back({depth,uint16_t(q)});
 }
 std::sort(order.begin(),order.end(),[](auto a,auto b){return a.depth>b.depth||(a.depth==b.depth&&a.quad<b.quad);});
 for(size_t i=0;i<quads;++i){const auto base=uint16_t(order[i].quad*4);out[6*i]=base;out[6*i+1]=base+1;out[6*i+2]=base+2;out[6*i+3]=base;out[6*i+4]=base+2;out[6*i+5]=base+3;}
 return true;
}

}
