#pragma once
#include "atlas.hpp"
#include <array>
#include <istream>
namespace mc {
struct BlockAnimationFrame {uint32_t tile;uint8_t index;const uint8_t* rgba;};
using BlockAnimationUpload=bool(*)(void*,const BlockAnimationFrame&);
class BlockTextureAnimations {
    struct Step{uint8_t index;uint16_t duration;};
    struct Entry {
        uint32_t tile=0,total=0;
        uint8_t last=255;
        std::vector<Step> sequence;
        std::vector<std::array<uint8_t,1024>> frames;
    };
    std::vector<Entry> entries_;
    size_t cursor_=0;
public:
    static constexpr unsigned tile_cap=128,frame_cap=4096;
    bool load(std::istream&,uint32_t protocol,const TextureAtlas& atlas);
    // Fenced render owner only. Bounded actual changed uploads, round-robin,
    // advances a tile's current state only after the caller confirms upload.
    // Tick is game tick (50ms); static first frame matches installed atlas.
    size_t changed(uint64_t tick,BlockAnimationUpload,void* context,size_t max_uploads=4);
    void reset(){for(auto& e:entries_)e.last=255;cursor_=0;}
    size_t count()const{return entries_.size();}
};
}
