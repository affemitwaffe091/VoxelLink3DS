#include "native_sign_projection.hpp"
#include "mod_texture.hpp"
#include <memory>
#include <new>
namespace mc {
namespace {
struct SignState {uint16_t state;uint8_t facing;};
#include "sign_recipe_779.inc"
}
bool project_native_sign_catalog(const std::string& jar,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out){
 NativeAssetArchive arc;if(!arc.open_verified(jar,protocol,progress))return false;
 return project_native_sign_catalog(arc,protocol,progress,out);
}
bool project_native_sign_catalog(NativeAssetArchive& arc,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out){
 if(!arc.ready(protocol)||progress.cancel.load())return false;
 std::vector<uint8_t> png;if(!arc.read("assets/minecraft/textures/font/ascii.png",pack_png_max_bytes,png))return false;
 auto sheet=std::unique_ptr<ActorSheetPixels>(new(std::nothrow) ActorSheetPixels);
 if(!sheet||!decode_actor_sheet_png(png.data(),png.size(),*sheet)||sheet->width!=128||sheet->height!=128)return false;
 constexpr unsigned states=sizeof(sign_states_779)/sizeof(sign_states_779[0]);
 static_assert(states<=2048&&sizeof(sign_glyph_cells_779)==95,"world sign catalog limits");
 std::vector<uint8_t> data={'V','S','G','1',uint8_t(protocol),uint8_t(protocol>>8),0,0,uint8_t(states),uint8_t(states>>8)};
 data.reserve(10+95*8+states*3);
 for(unsigned cell:sign_glyph_cells_779){
  if(progress.cancel.load())return false;
  unsigned x=cell%16*8,y=cell/16*8;
  for(unsigned dy=0;dy<8;dy++){
   uint8_t row=0;for(unsigned dx=0;dx<8;dx++)if(sheet->rgba[((y+dy)*128+x+dx)*4+3]>127)row|=uint8_t(1u<<dx);
   data.push_back(row);
  }
 }
 for(auto state:sign_states_779){data.push_back(uint8_t(state.state));data.push_back(uint8_t(state.state>>8));data.push_back(state.facing);}
 if(progress.cancel.load())return false;
 out.swap(data);return true;
}
}
