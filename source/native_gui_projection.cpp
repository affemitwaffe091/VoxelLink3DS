#include "native_gui_projection.hpp"
#include "mod_texture.hpp"
#include <memory>
#include <new>
#include <cstring>
namespace mc { namespace {
constexpr const char* names[]={
#include "gui_sprite_paths_779.inc"
};
void put(std::vector<uint8_t>& out,uint32_t n,unsigned count){for(unsigned i=0;i<count;++i)out.push_back(uint8_t(n>>(8*i)));}
}
bool project_native_gui_sprites(NativeAssetArchive& arc,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeGuiReport& report){if(protocol!=779||!arc.ready(protocol)||progress.cancel.load())return false;NativeGuiReport next;next.unsupported=1; // official villager sheet 512x256 exceeds native per-sprite budget
 std::vector<uint8_t> v={'V','G','U','1'};put(v,protocol,4);put(v,0,4);std::unique_ptr<ModelSheetPixels> sheet(new(std::nothrow) ModelSheetPixels);if(!sheet)return false;
 for(auto* key:names){if(progress.cancel.load())return false;std::vector<uint8_t> png;const std::string asset="assets/minecraft/textures/gui/"+std::string(key)+".png";if(!arc.read(asset,pack_png_max_bytes,png)||!decode_model_sheet_png(png.data(),png.size(),*sheet))return false;if(png.size()>2*1024*1024-next.png_bytes)return false;next.png_bytes+=png.size();put(v,std::strlen(key),2);put(v,png.size(),4);v.insert(v.end(),key,key+std::strlen(key));v.insert(v.end(),png.begin(),png.end());++next.sprites;}
 if(!next.sprites||progress.cancel.load())return false;
 for(unsigned i=0;i<4;++i)v[8+i]=uint8_t(next.sprites>>(8*i));
 out.swap(v);report=next;return true;}
}
