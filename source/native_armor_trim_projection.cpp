#include "native_armor_trim_projection.hpp"
#include "mod_texture.hpp"
#include <algorithm>
#include <cstring>
#include <memory>
#include <new>
namespace mc {
namespace {
constexpr const char* patterns[]={"bolt","coast","dune","eye","flow","host","raiser","rib","sentry","shaper","silence","snout","spire","tide","vex","ward","wayfinder","wild"};
constexpr const char* palettes[]={"amethyst","copper","copper_darker","diamond","diamond_darker","emerald","gold","gold_darker","iron","iron_darker","lapis","netherite","netherite_darker","quartz","redstone","resin"};
void name(std::vector<uint8_t>& out,const char* s){const size_t n=std::strlen(s);out.push_back(uint8_t(n));out.insert(out.end(),s,s+n);}
}
bool project_native_armor_trims(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeArmorTrimReport& report){
 if(!archive.ready(protocol)||protocol!=779||progress.cancel.load())return false;
 auto sheet=std::unique_ptr<ModelSheetPixels>(new(std::nothrow) ModelSheetPixels);if(!sheet)return false;std::vector<uint8_t> png;
 auto load=[&](std::string path,unsigned w,unsigned h){return !progress.cancel.load()&&archive.read("assets/minecraft/textures/"+path+".png",pack_png_max_bytes,png)&&decode_model_sheet_png(png.data(),png.size(),*sheet)&&sheet->width==w&&sheet->height==h;};
 if(!load("palettes/trim_base",8,1))return false;
 std::array<uint8_t,32> base{};std::copy_n(sheet->rgba.data(),32,base.data());
 for(unsigned i=0;i<8;++i){if(base[i*4+3]!=255)return false;for(unsigned j=0;j<i;++j)if(!std::memcmp(base.data()+i*4,base.data()+j*4,3))return false;}
 std::vector<uint8_t> data={'V','T','R','1',11,3,0,0,uint8_t(std::size(patterns)),uint8_t(std::size(palettes))};data.reserve(76000);
 for(auto n:patterns){name(data,n);for(auto layer:{"humanoid/","humanoid_leggings/"}){
  if(!load(std::string("trims/entity/")+layer+n,64,32))return false;
  for(unsigned i=0;i<2048;++i){const auto* p=sheet->rgba.data()+i*4;if(!p[3]){data.push_back(0);continue;}if(p[3]!=255)return false;
   unsigned k=0;while(k<8&&std::memcmp(p,base.data()+k*4,3))++k;if(k==8)return false;data.push_back(uint8_t(k+1));}
 }}
 for(auto n:palettes){name(data,n);if(!load(std::string("palettes/trim/")+n,8,1))return false;for(unsigned i=3;i<32;i+=4)if(sheet->rgba[i]!=255)return false;data.insert(data.end(),sheet->rgba.begin(),sheet->rgba.begin()+32);}
 if(progress.cancel.load())return false;
 report={unsigned(std::size(patterns)),unsigned(std::size(palettes)),data.size()};out.swap(data);return true;
}
}
