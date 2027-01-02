#include "block_texture_animations.hpp"
#include <cstring>
namespace mc {
namespace {
bool u8(std::istream& i,uint8_t& v){int x=i.get();if(x<0)return false;v=uint8_t(x);return true;}
bool u16(std::istream& i,uint16_t& v){uint8_t a,b;if(!u8(i,a)||!u8(i,b))return false;v=uint16_t(a|(unsigned(b)<<8));return true;}
bool u32(std::istream& i,uint32_t& v){uint16_t a,b;if(!u16(i,a)||!u16(i,b))return false;v=uint32_t(a)|(uint32_t(b)<<16);return true;}
unsigned alpha(const std::array<uint8_t,1024>& px){unsigned a=0;for(size_t i=3;i<px.size();i+=4){if(px[i]&&px[i]!=255)return 2;if(!px[i])a=1;}return a;}
}
bool BlockTextureAnimations::load(std::istream& in,uint32_t protocol,const TextureAtlas& atlas){
    char magic[4];uint32_t p;uint16_t n;
    if(!protocol||!in.read(magic,4)||std::memcmp(magic,"VBA1",4)||!u32(in,p)||p!=protocol||!u16(in,n)||n>tile_cap)return false;
    std::vector<Entry> next;next.reserve(n);unsigned frames_total=0;
    for(unsigned i=0;i<n;++i){
        Entry e;uint8_t frames,steps;AtlasRect rect;
        if(!u32(in,e.tile)||!e.tile||!atlas.find(e.tile,rect)||rect.size!=16||(i&&e.tile<=next.back().tile)||
           !u8(in,frames)||!frames||frames>64||frames>frame_cap-frames_total||!u8(in,steps)||!steps||steps>128)return false;
        frames_total+=frames;e.sequence.resize(steps);e.frames.resize(frames);
        for(auto& step:e.sequence){if(!u8(in,step.index)||step.index>=frames||!u16(in,step.duration)||!step.duration||step.duration>1200)return false;e.total+=step.duration;}
        for(auto& frame:e.frames)if(!in.read(reinterpret_cast<char*>(frame.data()),frame.size()))return false;
        const auto& first=e.frames[e.sequence[0].index];auto cls=alpha(first);
        for(auto& frame:e.frames)if(alpha(frame)!=cls)return false;
        for(unsigned y=0;y<16;++y){auto* src=atlas.pixels().data()+(size_t(rect.y+y)*atlas.side()+rect.x)*4;if(std::memcmp(src,first.data()+y*64,64))return false;}
        e.last=e.sequence[0].index;next.push_back(std::move(e));
    }
    if(in.peek()!=EOF||in.bad())return false;
    entries_.swap(next);cursor_=0;return true;
}
size_t BlockTextureAnimations::changed(uint64_t tick,BlockAnimationUpload upload,void* ctx,size_t cap){
    if(entries_.empty()||!upload||!cap)return 0;
    if(cap>tile_cap)cap=tile_cap;
    size_t count=0,visited=0;
    while(visited++<entries_.size()&&count<cap){
        auto& e=entries_[cursor_];auto t=tick%e.total;
        auto frame=e.sequence[0].index;
        for(auto step:e.sequence){if(t<step.duration){frame=step.index;break;}t-=step.duration;}
        if(frame!=e.last){
            if(!upload(ctx,{e.tile,frame,e.frames[frame].data()}))break;
            e.last=frame;++count;
        }
        cursor_=(cursor_+1)%entries_.size();
    }
    return count;
}
}
