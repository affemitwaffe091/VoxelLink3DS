#include "full_vanilla_materials.hpp"
#include "mod_texture.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace mc;
static std::uint32_t get32(std::istream& s){std::uint32_t v=0;for(int i=0;i<4;i++){int b=s.get();assert(b>=0);v|=std::uint32_t(b)<<(8*i);}return v;}
int main(int argc,char** argv){
 assert(argc==3);FullVanillaMaterials m;std::ifstream f(argv[1],std::ios::binary);assert(m.load(f,779));
 std::ifstream in(argv[2],std::ios::binary);unsigned count=0;
 while(in.peek()!=EOF){
  auto id=get32(in),n=get32(in);assert(n&&n<=65536);
  std::vector<std::uint8_t> data(n);assert(in.read(reinterpret_cast<char*>(data.data()),n));
  ModTexturePixels oracle{};assert(decode_mod_png16(data.data(),n,oracle));AtlasRect rect;assert(m.atlas().find(id,rect));
  for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x)for(unsigned c=0;c<4;++c)
   assert(m.atlas().pixels()[((rect.y+y)*m.atlas().side()+rect.x+x)*4+c]==oracle[(y*16+x)*4+c]);
  ++count;
 }
 printf("PASS %u static owner PNG tiles independently decoded, all source pixels exact\n",count);
}
