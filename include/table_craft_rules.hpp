#pragma once
#include "gameplay.hpp"
namespace mc {
class TableCraftRules {
public:
 bool load(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
 bool permits(const std::array<ItemStack,9>&,ItemStack)const;
 bool project(const std::array<ItemStack,9>&,ItemStack,std::array<ItemStack,9>&)const;
 size_t count()const{return rows_.size();}
 void bind(Gameplay&g){g.set_craft_table_remainder_query(query,this);}
private:
 struct Row{std::array<uint32_t,9> pattern,remainders;uint32_t output;uint16_t amount;bool shapeless;};std::vector<Row> rows_;
 static bool query(void*c,const std::array<ItemStack,9>& grid,ItemStack out,std::array<ItemStack,9>& remainder){return static_cast<TableCraftRules*>(c)->project(grid,out,remainder);}
};
}
