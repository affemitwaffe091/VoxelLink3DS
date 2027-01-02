#include "banner_patterns.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace mc;
static void name(std::string& b,const std::string& n){b+=char(n.size());b+=n;}
static void le(std::string& b,unsigned v,int n){for(int i=0;i<n;++i)b+=char(v>>(8*i));}
static void pixels(std::string& b,unsigned r,unsigned g,unsigned bl,unsigned a){for(unsigned i=0;i<256;++i){b+=char(r);b+=char(g);b+=char(bl);b+=char(a);}}
static std::string fixture(){
 std::string b="VBP1";le(b,779,4);le(b,2,2);
 for(auto n:{"white","orange","magenta","light_blue","yellow","lime","pink","gray","light_gray","cyan","purple","blue","brown","green","red","black"}){
   name(b,n);
   if(std::string(n)=="red"){b+=char(255);b+=char(0);b+=char(0);}
   else if(std::string(n)=="black"){b+=char(0);b+=char(0);b+=char(0);}
   else{b+=char(255);b+=char(255);b+=char(255);}
 }
 pixels(b,200,200,200,255);name(b,"minecraft:stripe_top");pixels(b,100,100,100,128);
 name(b,"minecraft:border");pixels(b,255,255,255,64);return b;
}
int main(int argc,char** argv){
 auto bytes=fixture();std::istringstream input(bytes);BannerPatternCatalog catalog;assert(catalog.load(input,779)&&catalog.patterns()==2);
 BannerVisual visual;visual.present=true;visual.patterns={{"minecraft:stripe_top","white"},{"minecraft:border","black"}};
 BannerTile tile{};assert(catalog.compose("red",visual,tile)==BannerComposeStatus::ok);
 // Base red200; alpha128 white(gray100) -> (150,50,50);
 // alpha64 black -> (112,37,37). All output alpha stays opaque.
 for(size_t i=0;i<tile.size();i+=4)assert(tile[i]==112&&tile[i+1]==37&&tile[i+2]==37&&tile[i+3]==255);
 BannerTile reversed{};std::swap(visual.patterns[0],visual.patterns[1]);assert(catalog.compose("red",visual,reversed)==BannerComposeStatus::ok&&reversed!=tile);
 std::swap(visual.patterns[0],visual.patterns[1]);BannerTileCache cache;assert(cache.resolve(catalog,"red",visual,reversed)==BannerComposeStatus::ok&&reversed==tile);
 assert(cache.resolve(catalog,"red",visual,reversed)==BannerComposeStatus::ok&&cache.stats().hits==1);
 for(unsigned i=0;i<40;++i){visual.patterns.assign(i,{"minecraft:border","black"});assert(cache.resolve(catalog,"red",visual,reversed)==BannerComposeStatus::ok);}
 assert(cache.stats().entries==32&&cache.stats().evictions==9);
 visual.patterns={{"example:unknown","white"}};auto before=reversed;assert(cache.resolve(catalog,"red",visual,reversed)==BannerComposeStatus::unknown&&before==reversed);
 visual.patterns.assign(65,{"minecraft:border","black"});assert(cache.resolve(catalog,"red",visual,reversed)==BannerComposeStatus::invalid);
 for(size_t i=0;i<bytes.size();++i){std::istringstream truncated(bytes.substr(0,i));assert(!catalog.load(truncated,779)&&catalog.patterns()==2&&catalog.generation()==1);}
 std::istringstream second(bytes);assert(catalog.load(second,779)&&catalog.generation()==2);visual.patterns.clear();assert(cache.resolve(catalog,"red",visual,reversed)==BannerComposeStatus::ok&&cache.stats().entries==1&&cache.stats().hits==0);
 if(argc==3){BannerPatternCatalog actual;std::ifstream artifact(argv[1],std::ios::binary);assert(actual.load(artifact,779)&&actual.patterns()==43);
  visual.patterns={{"minecraft:stripe_top","white"},{"minecraft:border","black"}};
  assert(actual.compose("red",visual,tile)==BannerComposeStatus::ok);
  BannerTile oracle{};std::ifstream expected(argv[2],std::ios::binary);assert(expected.read(reinterpret_cast<char*>(oracle.data()),oracle.size())&&tile==oracle);
  puts("actual 43 server-mapped owner patterns, two-layer 1,024-byte RGBA exact independent integer reference PASS");
 }
 printf("generated ordered alpha/dye, bounded 32-entry cache, %zu truncations, unknown unchanged, reload invalidation PASS\n",bytes.size());
}
