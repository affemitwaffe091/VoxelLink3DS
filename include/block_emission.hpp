#pragma once
#include "world.hpp"
#include <istream>
namespace mc {
// Factual emission per locally verified matching vanilla state ID (0..15).
// Unknown is explicit. Never infer custom server state IDs.
class BlockEmissionTable {
    std::vector<uint8_t> states_;
public:
    bool load(std::istream&,uint32_t expected_protocol,bool verified_matching);
    bool emission(BlockState,uint8_t&)const;
    size_t entries()const{return states_.size();}
};
}
