#include "animated_atlas.hpp"
#include "textured_mesh.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 for(unsigned side:{32,256,1024}){
  TextureAtlas a,b;assert(a.initialize(side,16)&&b.initialize(side,16));const unsigned n=std::min<unsigned>(a.capacity(),23);
  auto changed=diagnostic_tile(200);for(unsigned i=0;i<n;i++){auto t=diagnostic_tile(i);assert(a.insert(i,t.data(),t.size()));assert(b.insert(i,i==n-1?changed.data():t.data(),t.size()));}
  std::vector<uint8_t> before(a.pixels().size()),expected(b.pixels().size());assert(pack_pica_atlas_rgba8(a,before.data(),before.size())&&pack_pica_atlas_rgba8(b,expected.data(),expected.size()));
  TexturePatchSpans spans;assert(pack_pica_atlas_tile_rgba8(a,n-1,changed.data(),changed.size(),before.data(),before.size(),spans));assert(before==expected&&spans.count<=4);
  for(unsigned i=0;i<spans.count;i++)assert(spans.rows[i].offset%256==0&&spans.rows[i].bytes<=1024&&spans.rows[i].offset+spans.rows[i].bytes<=before.size());
  auto prior=before;assert(!pack_pica_atlas_tile_rgba8(a,999999,changed.data(),changed.size(),before.data(),before.size(),spans)&&before==prior);
 }
 puts("Exact tile+gutter partial swizzle vs complete pack at 32/256/1024, bounded spans, unknown unchanged PASS");
}
