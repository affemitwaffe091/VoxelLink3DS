#include "ui_sprite_blit.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>
using namespace mc;
int main(){
    std::array<uint8_t,16> pixels{255,0,0,255,0,255,0,128,0,0,255,0,255,255,255,255};
    std::vector<uint16_t> fb(320*240+2,0);fb.front()=123;fb.back()=234;
    auto read=[&](int x,int y){return fb[size_t(x)*240+239-y+1];};
    assert(blit_ui_sprite565(pixels.data(),pixels.size(),2,2,fb.data()+1,320*240,5,7,4,4));
    assert(read(5,7)==0xf800&&read(6,8)==0xf800&&read(7,7)==0x0400&&read(5,9)==0&&read(8,10)==0xffff);
    assert(blit_ui_sprite565(pixels.data(),pixels.size(),2,2,fb.data()+1,320*240,-2,-2,4,4)&&read(0,0)==0xffff);
    assert(blit_ui_sprite565(pixels.data(),pixels.size(),2,2,fb.data()+1,320*240,319,239,2,2)&&read(319,239)==0xf800);
    assert(!blit_ui_sprite565(pixels.data(),15,2,2,fb.data()+1,320*240,0,0,4,4));
    assert(!blit_ui_sprite565(pixels.data(),pixels.size(),2,2,fb.data()+1,320*240,-2147483647,0,4,4));
    // Actual supported wide-sheet dimensions, isolated selected source rectangle.
    std::vector<uint8_t> wide(512*256*4);const size_t at=(size_t(254)*512+510)*4;wide[at]=255;wide[at+3]=255;wide[at+4+1]=255;wide[at+4+3]=255;
    assert(blit_ui_sprite_region565(wide.data(),wide.size(),512,256,510,254,2,1,fb.data()+1,320*240,20,20,2,1));assert(read(20,20)==0xf800&&read(21,20)==0x07e0);
    assert(!blit_ui_sprite_region565(wide.data(),wide.size(),512,256,511,254,2,1,fb.data()+1,320*240,20,20,2,1));
    assert(!blit_ui_sprite_region565(wide.data(),wide.size(),512,256,0,0,UINT32_MAX,1,fb.data()+1,320*240,20,20,2,1));
    assert(fb.front()==123&&fb.back()==234);
    puts("Bounded rotated RGB565 GUI sprite alpha blend, clip and sentinel guards PASS");
}
