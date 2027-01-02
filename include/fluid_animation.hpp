#pragma once
#include "atlas.hpp"
#include <array>
#include <istream>
namespace mc {
struct FluidAnimationFrame {uint32_t tile=0;uint8_t index=0;const uint8_t* rgba=nullptr;};
class FluidAnimation {
public:
 bool load(std::istream&,uint32_t expected_protocol,const TextureAtlas& matching_atlas);
 bool frame(unsigned entry,uint64_t tick,FluidAnimationFrame&)const;
 size_t count()const{return entries_.size();}
private:
 struct Step{uint8_t frame;uint16_t duration;};
 struct Entry{uint32_t tile=0,total=0;std::vector<Step> sequence;std::vector<std::array<uint8_t,1024>> frames;};
 std::vector<Entry> entries_;
};
}
