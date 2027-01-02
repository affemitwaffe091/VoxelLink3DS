#include "native_map_projection.hpp"
#include "mod_texture.hpp"
#include <algorithm>
#include <memory>
#include <new>
namespace mc { namespace {
struct Row{uint16_t id;const char* registry;const char* asset;};constexpr Row rows[]={
#include "map_art_paths_779.inc"
};
void put(std::vector<uint8_t>& out,uint32_t n,unsigned count){for(unsigned i=0;i<count;++i)out.push_back(uint8_t(n>>(8*i)));}
}
bool project_native_map_art(NativeAssetArchive& arc,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeMapReport& report){if(protocol!=779||!arc.ready(protocol)||progress.cancel.load())return false;NativeMapReport next;std::vector<uint8_t> v={'V','M','A','1'};put(v,protocol,4);put(v,std::size(rows),2);std::unique_ptr<ModelSheetPixels> sheet(new(std::nothrow) ModelSheetPixels);if(!sheet)return false;
 auto image=[&](const std::string& path,unsigned size){if(progress.cancel.load()||arc.contains(path+".mcmeta"))return false;std::vector<uint8_t> png;if(!arc.read(path,pack_png_max_bytes,png)||!decode_model_sheet_png(png.data(),png.size(),*sheet)||sheet->width!=sheet->height)return false;unsigned w=sheet->width;next.resampled+=w!=size;for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x){unsigned sx=((2*x+1)*w)/(2*size),sy=((2*y+1)*w)/(2*size);auto src=sheet->rgba.data()+(sy*w+sx)*4;v.insert(v.end(),src,src+4);}return true;};
 if(!image("assets/minecraft/textures/map/map_background.png",64)||!image("assets/minecraft/textures/map/map_background_checkerboard.png",128))return false;
 next.backgrounds=2;
 for(auto& row:rows){put(v,row.id,2);if(!image("assets/minecraft/textures/map/decorations/"+std::string(row.asset)+".png",8))return false;++next.decorations;}
 if(progress.cancel.load())return false;
 next.bytes=v.size();out.swap(v);report=next;return true;}
}
