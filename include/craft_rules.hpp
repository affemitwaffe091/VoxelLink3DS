#pragma once
#include "gameplay.hpp"
#include <array>
namespace mc {
// Caller owns exact authorized recipe provenance and verifies session's
// registry/recipe identity. This table is only for single consumed item
// count1, observed server result, no remainder (Gameplay enforces the rest).
class SingleCraftRules {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    bool permits(uint32_t input,uint32_t output,int32_t count)const;
    size_t count()const{return rows_.size();}
    void bind(Gameplay&g){g.set_crafting_rule_query(query,this);}
private:
    struct Row {uint32_t input,output;uint16_t amount;};
    std::vector<Row> rows_;
    static bool query(void*p,uint32_t in,uint32_t out,int32_t n){return static_cast<SingleCraftRules*>(p)->permits(in,out,n);}
};
}
