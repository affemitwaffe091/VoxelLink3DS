#include "native_world_actor_art.hpp"
#include "mod_texture.hpp"
#include <cstring>
#include <memory>
#include <new>
namespace mc {
namespace {struct Recipe {const char* name;unsigned w,h;};constexpr Recipe rows[]={
#include "painting_recipe_779.inc"
};void word(std::vector<uint8_t>& out,unsigned v){out.push_back(uint8_t(v));out.push_back(uint8_t(v>>8));}}
bool project_native_world_actor_art(NativeAssetArchive& archive,uint32_t proto,ResourceProgress& progress,std::vector<uint8_t>& out,NativeWorldActorArtReport& report){
 if(proto!=779||!archive.ready(proto)||progress.cancel.load())return false;
 auto sheet=std::unique_ptr<ModelSheetPixels>(new(std::nothrow) ModelSheetPixels);if(!sheet)return false;std::vector<uint8_t> png;unsigned count=17;for(auto& r:rows)count+=r.w*r.h;
 if(count>512||std::size(rows)>64)return false;
 std::vector<uint8_t> result={'V','P','A','1',11,3,0,0,uint8_t(std::size(rows))};word(result,count);result.reserve(4096+count*1024);unsigned first=0;
 for(auto& r:rows){const auto n=std::strlen(r.name);result.push_back(uint8_t(n));result.insert(result.end(),r.name,r.name+n);result.push_back(uint8_t(r.w));result.push_back(uint8_t(r.h));word(result,first);first+=r.w*r.h;}
 auto emit=[&](std::string path,unsigned w,unsigned h){if(progress.cancel.load()||!archive.read("assets/minecraft/textures/"+path+".png",pack_png_max_bytes,png)||!decode_model_sheet_png(png.data(),png.size(),*sheet)||sheet->width!=16*w||sheet->height!=16*h)return false;
  for(unsigned ty=0;ty<h;++ty)for(unsigned tx=0;tx<w;++tx)for(unsigned y=0;y<16;++y){const auto* row=sheet->rgba.data()+((ty*16+y)*sheet->width+tx*16)*4;result.insert(result.end(),row,row+64);}
  return true;};
 for(auto& r:rows)if(!emit(std::string("painting/")+r.name,r.w,r.h))return false;
 if(!emit("painting/back",1,1)||!emit("entity/experience/experience_orb",4,4)||progress.cancel.load())return false;
 report={unsigned(std::size(rows)),count,result.size()};out.swap(result);return true;
}
}
