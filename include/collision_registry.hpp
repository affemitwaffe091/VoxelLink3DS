#pragma once
#include "gameplay.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mc {
// Compact version-tagged collision metadata, supplied by a reviewed, matching local data source.
// Unknown/unsupported states fail conservatively; selection is an approximation, not a model.
class CollisionRegistry {
public:
    bool load(const uint8_t* data,size_t bytes,uint32_t expected_protocol);
    void clear();
    uint32_t protocol()const {return protocol_;}
    size_t state_count()const {return states_.size();}
    size_t storage_bytes()const;
    BlockCell classify(uint32_t state,bool loaded=true)const;
    bool exact_collision(uint32_t state) const;
    size_t shapes(uint32_t state,Box* out,size_t cap)const;
private:
    struct Group {uint32_t start;uint16_t count;};
    struct PackedBox {uint16_t value[6];};
    std::vector<uint16_t> states_;
    std::vector<Group> groups_;
    std::vector<PackedBox> boxes_;
    uint32_t protocol_=0;
};
}
