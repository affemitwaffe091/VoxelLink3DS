#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
namespace mc {
// Bounded nearest-neighbor and alpha-over for the ordinary rotated 320x240
// RGB565 lower screen. The source remains caller-owned; no GPU/VRAM access.
inline bool blit_ui_sprite_region565(const uint8_t* src,size_t source_bytes,unsigned sw,unsigned sh,
        unsigned source_x,unsigned source_y,unsigned source_w,unsigned source_h,
        uint16_t* dst,size_t destination_pixels,int x,int y,int w,int h){
    // Wide exact GUI sheets (512x256) can be retained once, then bounded
    // subregions drawn without copying or scaling unused atlas content.
    if(!src||!dst||destination_pixels!=320*240||!sw||!sh||sw>512||sh>256||size_t(sw)*sh>131072||
        source_bytes!=size_t(sw)*sh*4||!source_w||!source_h||source_x>=sw||source_y>=sh||source_w>sw-source_x||source_h>sh-source_y||
        w<=0||h<=0||w>1024||h>1024)return false;
    const int64_t right=std::min<int64_t>(320,int64_t(x)+w),bottom=std::min<int64_t>(240,int64_t(y)+h);
    const int begin_x=std::max(0,x),begin_y=std::max(0,y);
    if(right<=begin_x||bottom<=begin_y)return false;
    for(int px=begin_x;px<right;++px){
        const unsigned sx=source_x+unsigned((int64_t(px)-x)*source_w/w);
        for(int py=begin_y;py<bottom;++py){
            const unsigned sy=source_y+unsigned((int64_t(py)-y)*source_h/h);
            const auto* rgba=src+(size_t(sy)*sw+sx)*4;
            const unsigned a=rgba[3];if(!a)continue;
            auto& target=dst[size_t(px)*240+239-py];
            unsigned sr=rgba[0]>>3,sg=rgba[1]>>2,sb=rgba[2]>>3;
            if(a!=255){
                const unsigned old=target,b=255-a;
                sr=(sr*a+((old>>11)&31)*b+127)/255;
                sg=(sg*a+((old>>5)&63)*b+127)/255;
                sb=(sb*a+(old&31)*b+127)/255;
            }
            target=uint16_t((sr<<11)|(sg<<5)|sb);
        }
    }
    return true;
}
inline bool blit_ui_sprite565(const uint8_t* src,size_t source_bytes,unsigned sw,unsigned sh,
        uint16_t* dst,size_t destination_pixels,int x,int y,int w,int h){
    return blit_ui_sprite_region565(src,source_bytes,sw,sh,0,0,sw,sh,dst,destination_pixels,x,y,w,h);
}
}
