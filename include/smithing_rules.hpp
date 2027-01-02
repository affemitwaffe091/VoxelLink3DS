#pragma once
#include "gameplay.hpp"
namespace mc {
class SmithingRules {
public:
 bool load(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
 bool permits_slot(size_t,uint32_t)const;
 bool permits(const std::array<ItemStack,3>&,ItemStack)const;
 size_t count()const{return rows_.size();}
 void bind(Gameplay&g){g.set_smithing_queries(slot_query,recipe_query,this);}
private:
 std::vector<std::array<uint32_t,4>> rows_;
 static bool slot_query(void*c,size_t s,uint32_t id){return static_cast<SmithingRules*>(c)->permits_slot(s,id);}
 static bool recipe_query(void*c,const std::array<ItemStack,3>& grid,ItemStack output){return static_cast<SmithingRules*>(c)->permits(grid,output);}
};
}
