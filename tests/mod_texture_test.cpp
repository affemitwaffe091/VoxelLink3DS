#include "mod_texture.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <vector>
#include <zlib.h>

using namespace mc;
using Bytes=std::vector<uint8_t>;
static void u32(Bytes& dst,uint32_t v) {
    dst.insert(dst.end(),{uint8_t(v>>24),uint8_t(v>>16),uint8_t(v>>8),uint8_t(v)});
}
static void chunk(Bytes& out,const char* type,const Bytes& data) {
    u32(out,static_cast<uint32_t>(data.size()));
    auto start=out.size();
    out.insert(out.end(),type,type+4);
    out.insert(out.end(),data.begin(),data.end());
    u32(out,static_cast<uint32_t>(crc32(0,out.data()+start,static_cast<uInt>(4+data.size()))));
}
static Bytes first(unsigned type,unsigned bits,unsigned w=16,unsigned h=16,unsigned interlace=0) {
    Bytes out={137,80,78,71,13,10,26,10},hdr;
    u32(hdr,w);u32(hdr,h);
    hdr.insert(hdr.end(),{uint8_t(bits),uint8_t(type),0,0,uint8_t(interlace)});
    chunk(out,"IHDR",hdr);
    return out;
}
static Bytes deflate_data(const Bytes& raw) {
    uLongf n=compressBound(raw.size());
    Bytes z(n);
    assert(compress2(z.data(),&n,raw.data(),raw.size(),9)==Z_OK);
    z.resize(n);
    return z;
}
static void finish(Bytes& out,const Bytes& raw,bool split=false) {
    auto z=deflate_data(raw);
    if(split) {
        // Individual IDAT bytes force every zlib/defilter boundary.
        // For larger streams split into chunks <=128 total.
        const size_t step=std::max<size_t>(1,z.size()/96+1);
        for(size_t p=0;p<z.size();p+=step)
            chunk(out,"IDAT",Bytes(z.begin()+p,z.begin()+std::min(p+step,z.size())));
    } else chunk(out,"IDAT",z);
    chunk(out,"IEND",{});
}
static int choose(int a,int b,int c) {
    int p=a+b-c;
    const auto da=std::abs(p-a),db=std::abs(p-b),dc=std::abs(p-c);
    return da<=db&&da<=dc?a:db<=dc?b:c;
}
static Bytes filter(const Bytes& unfiltered,size_t row,size_t bpp) {
    Bytes out;
    for(size_t y=0;y<16;++y) {
        const unsigned f=y%5;
        out.push_back(uint8_t(f));
        for(size_t x=0;x<row;++x) {
            auto a=x<bpp?0:unfiltered[y*row+x-bpp];
            auto b=y==0?0:unfiltered[(y-1)*row+x];
            auto c=y==0||x<bpp?0:unfiltered[(y-1)*row+x-bpp];
            const int v=f==0?0:f==1?a:f==2?b:f==3?(a+b)/2:choose(a,b,c);
            out.push_back(uint8_t(unfiltered[y*row+x]-v));
        }
    }
    return out;
}
static void check(const Bytes& png,const ModTexturePixels& expect) {
    ModTexturePixels decoded{};decoded.fill(19);
    assert(decode_mod_png16(png.data(),png.size(),decoded)&&decoded==expect);
    std::istringstream input(std::string(png.begin(),png.end()));
    decoded.fill(20);
    assert(load_mod_png16(input,decoded)&&decoded==expect);
}
static void bad(const Bytes& png) {
    ModTexturePixels out{},before;before.fill(88);out=before;
    assert(!decode_mod_png16(png.data(),png.size(),out)&&out==before);
}
static void pack_scale_test(){
    Bytes raw;ModTexturePixels expected{};
    for(unsigned y=0;y<32;++y){raw.push_back(0);for(unsigned x=0;x<32;++x){raw.insert(raw.end(),{uint8_t(x),uint8_t(y),77,255});}}
    auto png=first(6,8,32,32);finish(png,raw);bad(png);
    for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){auto* v=expected.data()+(y*16+x)*4;v[0]=uint8_t(x*2+1);v[1]=uint8_t(y*2+1);v[2]=77;v[3]=255;}
    ModTexturePixels out{};assert(decode_pack_png16(png.data(),png.size(),out)&&out==expected);
}
static Bytes rgba_test() {
    Bytes image(16*16*4);
    ModTexturePixels expected{};
    for(size_t i=0;i<image.size();++i)
        image[i]=uint8_t(i*13u+(i/29)*29u);
    std::copy(image.begin(),image.end(),expected.begin());
    auto png=first(6,8);
    chunk(png,"tEXt",{'a',0,'b'});
    finish(png,filter(image,64,4),true);
    check(png,expected);
    return png;
}
static void rgb_gray_test() {
    for(unsigned type:{2u,4u,0u}) {
        unsigned channels=type==2?3:type==4?2:1;
        Bytes pix(16*16*channels);
        ModTexturePixels expected{};
        for(size_t i=0;i<256;++i) {
            for(unsigned c=0;c<channels;++c)pix[i*channels+c]=uint8_t(i+11*c);
            auto* p=expected.data()+i*4;
            if(type==2) {
                std::copy_n(pix.data()+i*3,3,p);
                p[3]=i==42?0:255;
            } else {
                p[0]=p[1]=p[2]=pix[i*channels];
                p[3]=type==4?pix[i*2+1]:i==42?0:255;
            }
        }
        auto png=first(type,8);
        if(type==2)chunk(png,"tRNS",{0,42,0,53,0,64});
        if(type==0)chunk(png,"tRNS",{0,42});
        finish(png,filter(pix,16*channels,channels),true);
        check(png,expected);
    }
}
static void packed_test() {
    for(unsigned bits:{1u,2u,4u,8u})for(unsigned type:{0u,3u}) {
        // Independent expected byte construction from logical indices.
        const unsigned states=1u<<bits, row=16*bits/8;
        Bytes pix(16*row,0),pal,alpha;
        ModTexturePixels expected{};
        for(unsigned v=0;v<states;++v) {
            pal.insert(pal.end(),{uint8_t(v),uint8_t(v*3),uint8_t(v*7)});
            alpha.push_back(uint8_t(255-v));
        }
        for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x) {
            const unsigned v=(x+y*17)%states,offset=x*bits;
            pix[y*row+offset/8]|=uint8_t(v<<(8-bits-offset%8));
            auto* p=expected.data()+(y*16+x)*4;
            if(type==0) {
                p[0]=p[1]=p[2]=uint8_t(v*255/(states-1));
                p[3]=v==1?0:255;
            } else {
                std::copy_n(pal.data()+v*3,3,p);
                p[3]=alpha[v];
            }
        }
        auto png=first(type,bits);
        if(type==3){chunk(png,"PLTE",pal);chunk(png,"tRNS",alpha);}
        else chunk(png,"tRNS",{0,1});
        finish(png,filter(pix,row,1),true);
        check(png,expected);
    }
}
static void invalid_test(const Bytes& valid) {
    for(size_t n=0;n<valid.size();++n)bad(Bytes(valid.begin(),valid.begin()+n));
    auto png=valid;png.back()^=1;bad(png);
    png=valid;png.push_back(1);bad(png);
    png=first(6,8,32);finish(png,Bytes(16*65));bad(png);
    png=first(6,8,16,16,1);finish(png,Bytes(16*65));bad(png);
    png=first(6,16);finish(png,Bytes(16*65));bad(png);
    png=first(6,8);finish(png,Bytes(16*65+1));bad(png);
    png=first(6,8);finish(png,Bytes(1024*1024));bad(png);
    png=first(6,8);finish(png,Bytes(16*65-1));bad(png);
    png=first(6,8);Bytes invalid_raw(16*65);invalid_raw[0]=5;finish(png,invalid_raw);bad(png);
    png=first(3,2);finish(png,Bytes(16*5));bad(png);
    png=first(3,2);chunk(png,"PLTE",{0,0,0});Bytes packed(16*5);packed[1]=0x40;finish(png,packed);bad(png);
    png=first(3,2);chunk(png,"PLTE",{0,0,0});chunk(png,"tRNS",{0,1});finish(png,Bytes(16*5));bad(png);
    png=first(6,8);chunk(png,"tRNS",{0,0});finish(png,Bytes(16*65));bad(png);
    png=first(0,1);chunk(png,"tRNS",{0,2});finish(png,Bytes(16*3));bad(png);
    png=first(6,8);chunk(png,"acTL",Bytes(8,0));finish(png,Bytes(16*65));bad(png);
    png=first(6,8);chunk(png,"XXXX",{});finish(png,Bytes(16*65));bad(png);
    png=first(6,8);auto z=deflate_data(Bytes(16*65));z.push_back(0);
    chunk(png,"IDAT",z);chunk(png,"IEND",{});bad(png);
    png=first(6,8);z=deflate_data(Bytes(16*65));chunk(png,"IDAT",Bytes(z.begin(),z.begin()+2));
    chunk(png,"tEXt",{'a',0,'b'});chunk(png,"IDAT",Bytes(z.begin()+2,z.end()));chunk(png,"IEND",{});bad(png);
    png=first(6,8);for(unsigned i=0;i<128;++i)chunk(png,"tEXt",{});finish(png,Bytes(16*65));bad(png);
    bad(Bytes(mod_png16_max_bytes+1,0));
    ModTexturePixels out{},before;before.fill(55);out=before;
    std::istringstream oversize(std::string(mod_png16_max_bytes+1,'x'));
    assert(!load_mod_png16(oversize,out)&&out==before);
}
int main() {
    pack_scale_test();
    const auto example=rgba_test();
    rgb_gray_test();
    packed_test();
    invalid_test(example);
    std::cout<<"bounded PNG16: 12 exact RGBA fixtures and "<<example.size()<<" truncations plus malformed cases PASS\n";
}
