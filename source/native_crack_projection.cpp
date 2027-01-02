#include "native_crack_projection.hpp"
#include "mod_texture.hpp"
namespace mc {
bool project_native_crack_art(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out){
 if(protocol!=779||!archive.ready(protocol)||progress.cancel.load())return false;
 std::vector<uint8_t> next={'V','C','R','1',11,3,0,0,10};next.reserve(9+10*1024);std::vector<uint8_t> png;ModTexturePixels pixels{};
 for(unsigned stage=0;stage<10;++stage){if(progress.cancel.load()||!archive.read("assets/minecraft/textures/block/destroy_stage_"+std::to_string(stage)+".png",pack_png_max_bytes,png)||!decode_pack_png16(png.data(),png.size(),pixels))return false;next.insert(next.end(),pixels.begin(),pixels.end());}
 if(progress.cancel.load())return false;
 out.swap(next);return true;
}
}
