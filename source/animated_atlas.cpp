#include "animated_atlas.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
bool pack_pica_atlas_tile_rgba8(const TextureAtlas& a,uint32_t id,const uint8_t* rgba,size_t rgba_bytes,uint8_t* texture,size_t texture_bytes,TexturePatchSpans& spans){
 AtlasRect r;const unsigned side=a.side();
 if(!rgba||rgba_bytes!=1024||!texture||!side||side%8||texture_bytes!=size_t(side)*side*4||!a.find(id,r)||r.size!=16||r.x<1||r.y<1||r.x+16>=side||r.y+16>=side)return false;
 std::array<uint8_t,1024> src{};std::memcpy(src.data(),rgba,src.size());
 const unsigned x0=r.x-1,y0=r.y-1,x1=r.x+16,y1=r.y+16;
 TexturePatchSpans ranges;
 for(unsigned row=y0/8;row<=y1/8;row++){
  if(ranges.count>=ranges.rows.size())return false;
  ranges.rows[ranges.count++]={(size_t(row)*(side/8)+x0/8)*256,size_t(x1/8-x0/8+1)*256};
 }
 for(unsigned y=y0;y<=y1;y++)for(unsigned x=x0;x<=x1;x++){
  unsigned morton=0;
  for(unsigned bit=0;bit<3;bit++){morton|=((x>>bit)&1u)<<(bit*2);morton|=((y>>bit)&1u)<<(bit*2+1);}
  auto dest=(size_t(y/8)*(side/8)*64+(x/8)*64+morton)*4;
  const auto sx=std::min(15u,x>r.x?x-r.x:0u),sy=std::min(15u,y>r.y?y-r.y:0u);
  auto source=(size_t(sy)*16+sx)*4;
  for(unsigned c=0;c<4;c++)texture[dest+c]=src[source+3-c];
 }
 spans=ranges;return true;
}
}
