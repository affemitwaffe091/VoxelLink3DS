#include "native_banner_projection.hpp"
#include "mod_texture.hpp"
#include <cstring>
#include <memory>
#include <new>
namespace mc {
namespace {
struct BannerPatternRecipe {const char* name;const char* asset;};
struct BannerStateRecipe{uint16_t state;uint8_t dye,facing;};
#include "banner_recipe_779.inc"
constexpr const char* dyes779[]={"white","orange","magenta","light_blue","yellow","lime","pink","gray","light_gray","cyan","purple","blue","brown","green","red","black"};
void put_name(std::vector<uint8_t>& out,const char* s){const size_t n=std::strlen(s);out.push_back(uint8_t(n));out.insert(out.end(),s,s+n);}
}
bool project_native_banner_catalog(const std::string& jar,uint32_t protocol,ResourceProgress& progress,
                                   std::vector<uint8_t>& patterns,std::vector<uint8_t>& dyes){
 NativeAssetArchive arc;if(!arc.open_verified(jar,protocol,progress))return false;
 return project_native_banner_catalog(arc,protocol,progress,patterns,dyes);
}
bool project_native_banner_catalog(NativeAssetArchive& arc,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& patterns,std::vector<uint8_t>& dyes){
 if(!arc.ready(protocol)||progress.cancel.load()||&patterns==&dyes)return false;
 auto sheet=std::unique_ptr<ActorSheetPixels>(new(std::nothrow) ActorSheetPixels);if(!sheet)return false;
 constexpr unsigned count=sizeof(pattern_recipe_779)/sizeof(pattern_recipe_779[0]);
 constexpr unsigned states=sizeof(state_recipe_779)/sizeof(state_recipe_779[0]);static_assert(count<=64&&states==320);
 std::vector<uint8_t> p={'V','B','P','2',uint8_t(protocol),uint8_t(protocol>>8),0,0,uint8_t(count),uint8_t(count>>8)};
 std::vector<uint8_t> d={'V','B','D','2',uint8_t(protocol),uint8_t(protocol>>8),0,0,uint8_t(states),uint8_t(states>>8)};
 p.reserve(10+16*20+2048+count*2176);d.reserve(10+states*4);
 std::vector<uint8_t> png;
 auto read=[&](const std::string& name){
  return !progress.cancel.load()&&arc.read(name,pack_png_max_bytes,png)&&decode_actor_sheet_png(png.data(),png.size(),*sheet);
 };
 for(auto name:dyes779){
  if(!read(std::string("assets/minecraft/textures/block/")+name+"_wool.png")||sheet->width!=16||sheet->height!=16)return false;
  put_name(p,name);
  for(unsigned c=0;c<3;c++){unsigned sum=0;for(unsigned i=0;i<256;i++)sum+=sheet->rgba[i*4+c];p.push_back(uint8_t(sum/256));}
 }
 auto cloth=[&](const char* asset,bool base){
  if(!read(std::string("assets/minecraft/textures/entity/banner/")+asset+".png")||sheet->width!=64||sheet->height!=64)return false;
  for(unsigned back=0;back<2;back++)for(unsigned y=0;y<16;y++)for(unsigned x=0;x<16;x++){
   const unsigned sy=1+(2*y+1)*40/32,sx=(back?22:1)+(2*x+1)*20/32;
   const auto* pixel=sheet->rgba.data()+(sy*64+sx)*4;
   if(base&&pixel[3]!=255)return false;
   p.insert(p.end(),pixel,pixel+4);
  }
  return true;
 };
 if(!cloth("banner_base",true))return false;
 for(auto row:pattern_recipe_779){put_name(p,row.name);if(!cloth(row.asset,false))return false;}
 for(auto row:state_recipe_779){d.push_back(uint8_t(row.state));d.push_back(uint8_t(row.state>>8));d.push_back(row.dye);d.push_back(row.facing);}
 if(progress.cancel.load())return false;
 patterns.swap(p);dyes.swap(d);return true;
}
}
