#include "banner_preview.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 BannerTile tile{};for(size_t i=0;i<tile.size();i+=4){tile[i]=255;tile[i+3]=255;}
 std::vector<uint16_t> fb(320*240,0x07e0);
 assert(composite_banner_console_preview(tile,20,30,fb.data(),fb.size()));
 unsigned changed=0;for(int x=0;x<320;x++)for(int y=0;y<240;y++){
  bool inside=x>=20&&x<36&&y>=30&&y<46;auto p=fb[size_t(x)*240+239-y];assert(p==(inside?0xf800:0x07e0));changed+=inside;
 }
 assert(changed==256);
 auto before=fb;assert(!composite_banner_console_preview(tile,-1,0,fb.data(),fb.size())&&!composite_banner_console_preview(tile,305,0,fb.data(),fb.size())&&!composite_banner_console_preview(tile,0,0,fb.data(),fb.size()-1)&&fb==before);
 assert(!draw_bottom_banner_preview(tile,0,0,fb.data()));
 puts("banner CPU preview exact 256 RGB565 pixels; bounds and host-native refusal PASS");
}
