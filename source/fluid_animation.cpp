#include "fluid_animation.hpp"
#include <cstring>
namespace mc {
namespace {
bool u8(std::istream& i,uint8_t& v){int x=i.get();if(x<0)return false;v=uint8_t(x);return true;}
bool u16(std::istream& i,uint16_t& v){uint8_t a,b;if(!u8(i,a)||!u8(i,b))return false;v=uint16_t(a|(unsigned(b)<<8));return true;}
bool u32(std::istream& i,uint32_t& v){uint16_t a,b;if(!u16(i,a)||!u16(i,b))return false;v=uint32_t(a)|(uint32_t(b)<<16);return true;}
}
bool FluidAnimation::load(std::istream& in,uint32_t expected,const TextureAtlas& a){
 char h[4];uint32_t protocol;uint8_t count;
 if(!expected||!in.read(h,4)||h[0]!='V'||h[1]!='F'||h[2]!='A'||h[3]!='1'||!u32(in,protocol)||protocol!=expected||!u8(in,count)||count!=2)return false;
 std::vector<Entry> entries(count);
 for(unsigned n=0;n<count;n++){
  auto& e=entries[n];uint8_t frames,steps;AtlasRect rect;
  if(!u32(in,e.tile)||!e.tile||!a.find(e.tile,rect)||rect.size!=16||!u8(in,frames)||!frames||frames>64||!u8(in,steps)||!steps||steps>128)return false;
  if(n&&entries[0].tile==e.tile)return false;
  e.sequence.resize(steps);
  for(auto& step:e.sequence){if(!u8(in,step.frame)||step.frame>=frames||!u16(in,step.duration)||!step.duration||step.duration>1200)return false;e.total+=step.duration;}
  e.frames.resize(frames);
  for(auto& f:e.frames)if(!in.read(reinterpret_cast<char*>(f.data()),f.size()))return false;
  const auto& first=e.frames[e.sequence[0].frame];
  for(unsigned y=0;y<16;y++){
   auto src=a.pixels().data()+(size_t(rect.y+y)*a.side()+rect.x)*4;
   if(std::memcmp(src,first.data()+y*64,64)!=0)return false;
  }
 }
 if(in.peek()!=EOF||in.bad())return false;
 entries_.swap(entries);return true;
}
bool FluidAnimation::frame(unsigned entry,uint64_t tick,FluidAnimationFrame& out)const{
 if(entry>=entries_.size())return false;
 const auto& e=entries_[entry];auto t=tick%e.total;
 for(auto step:e.sequence){if(t<step.duration){out={e.tile,step.frame,e.frames[step.frame].data()};return true;}t-=step.duration;}
 return false;
}
}
