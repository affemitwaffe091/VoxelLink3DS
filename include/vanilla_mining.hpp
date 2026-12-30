#pragma once
#include "gameplay_controls.hpp"
namespace mc {
class VanillaMiningRules {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    uint32_t ticks(uint32_t state)const;
    size_t count()const{return rows_.size();}
    void bind(GameplayControls& controls,bool survival,bool modifiers_known_clear){controls.set_bare_hand_mining(query,this,survival,modifiers_known_clear);}
private:
    struct Row{uint32_t state,ticks;};std::vector<Row> rows_;
    static uint32_t query(void*p,uint32_t state){return static_cast<VanillaMiningRules*>(p)->ticks(state);}
};
}
