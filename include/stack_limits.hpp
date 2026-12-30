#pragma once
#include "gameplay.hpp"
#include <array>
namespace mc {
// Caller verifies session registry identity and local report provenance before binding.
// No default or guessed values. Load requires exact expected source digest and protocol.
class StackLimits {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    uint32_t limit(uint32_t item)const;
    size_t count()const{return rows_.size();}
    void bind(Gameplay&g){g.set_stack_limit_query(query,this);}
private:
    struct Row {uint32_t item;uint16_t limit;};
    std::vector<Row> rows_;
    static uint32_t query(void* p,uint32_t item){return static_cast<StackLimits*>(p)->limit(item);}
};
}
