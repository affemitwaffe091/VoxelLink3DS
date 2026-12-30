#include "item_icons.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <zlib.h>
using namespace mc;
using Bytes=std::vector<uint8_t>;
void be(Bytes&b,uint32_t n){b.insert(b.end(),{uint8_t(n>>24),uint8_t(n>>16),uint8_t(n>>8),uint8_t(n)});}
void chunk(Bytes& b,const char* type,Bytes v){
    be(b,uint32_t(v.size()));size_t start=b.size();b.insert(b.end(),type,type+4);b.insert(b.end(),v.begin(),v.end());
    be(b,uint32_t(crc32(0,b.data()+start,uInt(v.size()+4))));
}
int main(int argc,char**argv){
    Bytes png={137,80,78,71,13,10,26,10},hdr;be(hdr,16);be(hdr,16);hdr.insert(hdr.end(),{8,6,0,0,0});chunk(png,"IHDR",hdr);
    Bytes raw;
    for(int y=0;y<16;++y){raw.push_back(0);for(int x=0;x<16;++x)raw.insert(raw.end(),{255,0,0,128});}
    uLongf n=compressBound(raw.size());Bytes def(n);assert(compress2(def.data(),&n,raw.data(),raw.size(),9)==Z_OK);def.resize(n);
    chunk(png,"IDAT",def);chunk(png,"IEND",{});
    Bytes b{'V','I','I','1'};be(b,779);be(b,1);be(b,png.size());
    std::array<uint8_t,32> hash{};hash[0]=42;b.insert(b.end(),hash.begin(),hash.end());
    be(b,9);be(b,0);be(b,png.size());b.insert(b.end(),{1,0,0,0});b.insert(b.end(),png.begin(),png.end());
    static ItemIcons icons;assert(icons.load(b.data(),b.size(),779,hash)&&icons.count()==1);
    ModTexturePixels im{};ItemIconKind kind=ItemIconKind::block_swatch;
    assert(icons.lookup(9,im,kind)&&kind==ItemIconKind::flat&&im[0]==255&&im[3]==128);
    auto old=im;assert(!icons.lookup(8,im,kind)&&im==old);
    assert(!icons.load(b.data(),b.size()-1,779,hash)&&icons.count()==1);
    assert(!icons.load(b.data(),b.size(),778,hash)&&icons.lookup(9,im,kind));
    UiCell cell{};cell.known=true;cell.item={9,1,true};cell.x=8;cell.y=2;cell.w=32;cell.h=14;
    ItemIconPlacement p{};assert(item_icon_placement(cell,p)&&p.size==14&&p.x==17&&p.y==2);
    std::array<uint8_t,40*20*4> canvas{};assert(composite_item_icon(im,p,canvas.data(),canvas.size(),40,20,160));
    assert(canvas[(2*40+17)*4]==255&&canvas[(2*40+17)*4+3]==128&&canvas[0]==0);
    auto saved=canvas;assert(!composite_item_icon(im,{39,0,16},canvas.data(),canvas.size(),40,20,160)&&canvas==saved);
    cell.kind=UiCellKind::inventory;cell.x=7;cell.y=30;cell.w=34;cell.h=34;
    assert(console_icon_placement(cell,p)&&p.x==16&&p.y==40&&p.size==16);
    std::vector<uint16_t> fb(320*240,0);assert(composite_console_icon(im,p,fb.data(),fb.size()));
    assert(fb[16*240+199]==0x8000&&fb[31*240+184]==0x8000&&fb[15*240+199]==0&&fb[16*240+200]==0);
    auto fb_saved=fb;assert(!composite_console_icon(im,{310,230,16},fb.data(),fb.size())&&fb==fb_saved);
    assert(!composite_console_icon(im,p,fb.data(),fb.size()-1)&&fb==fb_saved);
    cell.item.count=100;assert(!console_icon_placement(cell,p));
    cell.item.complete=false;assert(!item_icon_placement(cell,p));
    std::puts("PASS approved icon decode, cache, exact bounded layout and alpha composite");
    if(argc==3){
        std::string hex=argv[2];assert(hex.size()==64);std::array<uint8_t,32> expected{};
        for(size_t i=0;i<32;++i){auto nibble=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};expected[i]=uint8_t(nibble(hex[2*i])*16+nibble(hex[2*i+1]));}
        std::ifstream f(argv[1],std::ios::binary);assert(f);Bytes real((std::istreambuf_iterator<char>(f)),{});
        assert(icons.load(real.data(),real.size(),779,expected));
        size_t flat=0,swatch=0;
        for(uint32_t id=1;id<1686;++id)if(icons.lookup(id,im,kind)){if(kind==ItemIconKind::flat)++flat;else ++swatch;}
        assert(icons.lookup(1,im,kind)&&kind==ItemIconKind::block_swatch);
        std::printf("Actual authorized local item icons: rows=%zu decoded flat=%zu swatch=%zu failures=%zu storage=%zu B\\n",
            icons.count(),flat,swatch,icons.count()-flat-swatch,icons.storage_bytes());
        assert(flat+swatch==icons.count());
    }
}
