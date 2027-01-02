#include "native_effect_icon_projection.hpp"
#include "effect_icon_catalog.hpp"
#include "mod_texture.hpp"
#include <memory>
#include <new>
namespace mc { namespace {
void put(std::vector<uint8_t>& b,uint32_t value,unsigned n){for(unsigned i=0;i<n;++i)b.push_back(uint8_t(value>>(8*i)));}
}
bool project_native_effect_icons(NativeAssetArchive& arc,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeEffectIconReport& report){if(protocol!=779||!arc.ready(protocol)||progress.cancel.load())return false;NativeEffectIconReport next;std::vector<uint8_t> data={'V','M','E','1'};put(data,protocol,4);put(data,effect_icon_count_779,2);std::unique_ptr<ModelSheetPixels> sheet(new(std::nothrow) ModelSheetPixels);if(!sheet)return false;data.reserve(10+effect_icon_count_779*(2+effect_icon_side*effect_icon_side*4));
 for(uint32_t id=0;id<effect_icon_count_779;++id){if(progress.cancel.load())return false;auto name=canonical_mob_effect_name_779(id);if(name.rfind("minecraft:",0)!=0)return false;std::string path="assets/minecraft/textures/mob_effect/"+std::string(name.substr(10))+".png";if(arc.contains(path+".mcmeta"))return false;std::vector<uint8_t> png;if(!arc.read(path,pack_png_max_bytes,png)||!decode_model_sheet_png(png.data(),png.size(),*sheet)||sheet->width!=sheet->height)return false;unsigned w=sheet->width;next.resampled+=w!=effect_icon_side;put(data,id,2);for(unsigned y=0;y<effect_icon_side;++y)for(unsigned x=0;x<effect_icon_side;++x){unsigned sx=((2*x+1)*w)/(2*effect_icon_side),sy=((2*y+1)*w)/(2*effect_icon_side);auto* pixel=sheet->rgba.data()+(sy*w+sx)*4;data.insert(data.end(),pixel,pixel+4);}++next.represented;}
 if(progress.cancel.load())return false;
 next.bytes=data.size();out.swap(data);report=next;return true;
}
}
