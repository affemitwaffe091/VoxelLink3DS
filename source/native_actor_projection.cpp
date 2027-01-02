#include "native_actor_projection.hpp"
#include "mod_texture.hpp"
#include <algorithm>
#include <memory>
#include <new>
#include <string_view>
namespace mc {
namespace {
struct ActorCrop{const char* path;uint16_t x,y,right,bottom,width,height;};
#include "actor_recipe_779.inc"
}
bool project_native_actor_catalog(const std::string& jar,uint32_t protocol,ResourceProgress& progress,
                                  std::vector<uint8_t>& out,NativeActorProjectionReport& report){
 NativeAssetArchive archive;if(!archive.open_verified(jar,protocol,progress))return false;
 return project_native_actor_catalog(archive,protocol,progress,out,report);
}
bool project_native_actor_catalog(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeActorProjectionReport& report){
 if(!archive.ready(protocol)||progress.cancel.load())return false;
 auto sheet=std::unique_ptr<ModelSheetPixels>(new(std::nothrow) ModelSheetPixels);
 if(!sheet)return false;
 constexpr unsigned tiles=sizeof(actor_crops_779)/sizeof(actor_crops_779[0]);
 static_assert(tiles<=3136-6*72-24,"actor atlas resident budget");
 std::vector<uint8_t> result(std::begin(actor_layout_779),std::end(actor_layout_779));
 result.reserve(result.size()+tiles*1024);
 std::string last;
 std::vector<uint8_t> png;
 for(const auto& crop:actor_crops_779){
  if(progress.cancel.load())return false;
  if(last!=crop.path){
   const bool block=std::string_view(crop.path).rfind("block/",0)==0;
   if(!archive.read(std::string("assets/minecraft/textures/")+(block?"":"entity/")+crop.path+".png",pack_png_max_bytes,png)
      ||!decode_model_sheet_png(png.data(),png.size(),*sheet))return false;
   last=crop.path;
  }
  // The recipe was projected against exact owner-local matching dimensions.
  // Resource-pack replacements with changed sheet layout must not silently
  // crop unrelated pixels; reject that layer as unsupported transactionally.
  if(sheet->width!=crop.width||sheet->height!=crop.height||crop.x>=crop.right||crop.y>=crop.bottom||crop.right>sheet->width||crop.bottom>sheet->height)return false;
  for(unsigned y=0;y<16;y++)for(unsigned x=0;x<16;x++){
   auto sx=crop.x+(2*x+1)*(crop.right-crop.x)/32;
   auto sy=crop.y+(2*y+1)*(crop.bottom-crop.y)/32;
   const auto* rgba=sheet->rgba.data()+(sy*sheet->width+sx)*4;
   result.insert(result.end(),rgba,rgba+4);
  }
 }
 if(progress.cancel.load())return false;
 report={actor_layout_779[8],actor_layout_779[9],tiles};
 out.swap(result);return true;
}
}
