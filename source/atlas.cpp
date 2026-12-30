#include "atlas.hpp"
#include <algorithm>
#include <cstring>

namespace mc {
bool TextureAtlas::initialize(unsigned side,unsigned tile) {
    if(side<32||side>1024||(side&(side-1))||tile<4||tile>64||tile+2>side)
        return false;
    TextureAtlas fresh;
    fresh.side_=side;fresh.tile_=tile;
    fresh.pitch_=tile+2;fresh.grid_=side/fresh.pitch_;
    fresh.pixels_.assign(std::size_t(side)*side*4,0);
    fresh.slots_.reserve(fresh.capacity());
    *this=std::move(fresh);return true;
}
bool TextureAtlas::find(std::uint32_t id,AtlasRect& rect) const noexcept {
    auto it=std::lower_bound(slots_.begin(),slots_.end(),id,[](const Slot& s,std::uint32_t key){return s.id<key;});
    if(it==slots_.end()||it->id!=id) return false;
    rect=it->rect;return true;
}
bool TextureAtlas::insert(std::uint32_t id,const std::uint8_t* rgba,std::size_t bytes) {
    if(!side_||!rgba||bytes!=std::size_t(tile_)*tile_*4||slots_.size()>=capacity())
        return false;
    AtlasRect tmp;
    if(find(id,tmp))return false;
    // Copy bounded source before writing, even if it aliases our atlas.
    std::vector<std::uint8_t> source(rgba,rgba+bytes);
    const auto index=slots_.size();
    unsigned base_x=static_cast<unsigned>(index%grid_)*pitch_;
    unsigned base_y=static_cast<unsigned>(index/grid_)*pitch_;
    auto clamp=[&](unsigned t){return std::min(tile_-1,t?t-1:0);};
    for(unsigned y=0;y<pitch_;++y)for(unsigned x=0;x<pitch_;++x){
        auto src=(std::size_t(clamp(y))*tile_+clamp(x))*4;
        auto dst=(std::size_t(base_y+y)*side_+base_x+x)*4;
        std::memcpy(pixels_.data()+dst,source.data()+src,4);
    }
    const unsigned x=base_x+1,y=base_y+1;
    slots_.insert(std::lower_bound(slots_.begin(),slots_.end(),id,[](const Slot& s,std::uint32_t key){return s.id<key;}),{id,{x,y,tile_,(x+.5f)/side_,(y+.5f)/side_,
        (x+tile_-.5f)/side_,(y+tile_-.5f)/side_}});
    return true;
}
std::vector<std::uint8_t> diagnostic_tile(std::uint32_t id,unsigned size) {
    if(size<4||size>64) return {};
    std::vector<std::uint8_t> pixels(std::size_t(size)*size*4,255);
    // Colored abstract geometric lattice with varied hues. This intentionally
    // provides a neutral material identity rather than imitating game artwork.
    const std::uint32_t h=id*2654435761u;
    const unsigned rgb[]={80u+(h&127u),80u+((h>>8)&127u),80u+((h>>16)&127u)};
    for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x){
        const unsigned p=(x*3u+y*5u+(h>>24))%11u;
        auto i=(std::size_t(y)*size+x)*4;
        for(unsigned c=0;c<3;++c) pixels[i+c]=static_cast<std::uint8_t>(rgb[c]*(p<3?2u:3u)/3u);
    }
    return pixels;
}
}
