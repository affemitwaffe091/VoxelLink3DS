#include "native_sky_art_projection.hpp"
#include "sky_art_catalog.hpp"
#include <memory>
#include <new>
namespace mc {
bool project_native_sky_art(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeSkyArtReport& report){
 if(protocol!=779||!archive.ready(protocol)||progress.cancel.load())return false;
 static constexpr const char* names[]={"celestial/sun","celestial/moon/full_moon","celestial/moon/waning_gibbous","celestial/moon/third_quarter","celestial/moon/waning_crescent","celestial/moon/new_moon","celestial/moon/waxing_crescent","celestial/moon/first_quarter","celestial/moon/waxing_gibbous","end_sky","rain","snow","celestial/end_flash"};
 auto sheet=std::unique_ptr<ModelSheetPixels>(new(std::nothrow)ModelSheetPixels);if(!sheet)return false;std::vector<uint8_t> png;
 auto read=[&](const char* name,unsigned w,unsigned h){return !progress.cancel.load()&&archive.read(std::string("assets/minecraft/textures/environment/")+name+".png",pack_png_max_bytes,png)&&decode_model_sheet_png(png.data(),png.size(),*sheet)&&sheet->width==w&&sheet->height==h;};
 std::vector<uint8_t> result={'V','S','K','1',11,3,0,0,uint8_t(sky_art_tile_count),0,0,1};result.reserve(12+sky_art_tile_count*1024+sky_cloud_bytes);
 for(unsigned i=0;i<std::size(names);++i){auto r=sky_sheet(SkyArt(i));if(!read(names[i],r.width*16,r.height*16))return false;
  for(unsigned ty=0;ty<r.height;++ty)for(unsigned tx=0;tx<r.width;++tx)for(unsigned y=0;y<16;++y){const auto* row=sheet->rgba.data()+((ty*16+y)*sheet->width+tx*16)*4;result.insert(result.end(),row,row+64);}}
 if(!read("clouds",sky_cloud_side,sky_cloud_side)||progress.cancel.load())return false;
 result.insert(result.end(),sheet->rgba.begin(),sheet->rgba.begin()+sky_cloud_bytes);
 if(result.size()!=12+sky_art_tile_count*1024+sky_cloud_bytes)return false;
 report={14,unsigned(sky_art_tile_count),result.size()};out.swap(result);return true;
}
}
