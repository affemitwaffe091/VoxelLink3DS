#pragma once
#include "gameplay.hpp"
namespace mc {
class EnchantRules {
public:
 bool load(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
 bool permits(uint32_t)const;
 size_t count()const{return ids_.size();}
 void bind(Gameplay&g){g.set_enchant_item_query(query,this);}
private:
 std::vector<uint32_t> ids_;
 static bool query(void*c,uint32_t id){return static_cast<EnchantRules*>(c)->permits(id);}
};
}
