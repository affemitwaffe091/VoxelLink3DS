#pragma once
#include "gameplay.hpp"
#include <array>
namespace mc {
class GridCraftRules {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    bool permits(const std::array<ItemStack,4>& grid,ItemStack result)const;
    size_t count()const{return rows_.size();}
    void bind(Gameplay&g){g.set_craft_grid_rule_query(query,this);}
private:
    struct Row {std::array<uint32_t,4> pattern;uint32_t output;uint16_t amount;bool shapeless;};
    std::vector<Row> rows_;
    static bool query(void*p,const std::array<ItemStack,4>&g,ItemStack r){return static_cast<GridCraftRules*>(p)->permits(g,r);}
};
}
