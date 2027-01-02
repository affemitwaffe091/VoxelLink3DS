#include "banner_preview.hpp"
#include "item_icons.hpp"
#ifdef __3DS__
#include <3ds.h>
#endif
namespace mc {
bool composite_banner_console_preview(const BannerTile& tile,int x,int y,std::uint16_t* dst,std::size_t pixels){
 return composite_console_icon(tile,{x,y,16},dst,pixels);
}
bool draw_bottom_banner_preview(const BannerTile& tile,int x,int y,const void* console_fb){
#ifdef __3DS__
 if(!console_fb||gfxGetScreenFormat(GFX_BOTTOM)!=GSP_RGB565_OES)return false;
 u16 width=0,height=0;auto* fb=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&width,&height);
 if(!fb||fb!=console_fb||width!=240||height!=320)return false;
 if(!composite_banner_console_preview(tile,x,y,reinterpret_cast<uint16_t*>(fb),std::size_t(width)*height))return false;
 GSPGPU_FlushDataCache(fb,std::uint32_t(width)*height*2);return true;
#else
 (void)tile;(void)x;(void)y;(void)console_fb;return false;
#endif
}
}
