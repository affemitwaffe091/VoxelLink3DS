#pragma once
#include "gameplay.hpp"
namespace mc {
class AnvilRepairRules {
public:
 bool load(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
 uint32_t durability(uint32_t base,uint32_t material)const;
 size_t count()const{return rows_.size();}
 void bind(Gameplay&g){g.set_anvil_repair_query(query,this);}
private:
 struct Row{uint32_t base,material,max;};std::vector<Row> rows_;
 static uint32_t query(void*c,uint32_t base,uint32_t material){return static_cast<AnvilRepairRules*>(c)->durability(base,material);}
};
}
