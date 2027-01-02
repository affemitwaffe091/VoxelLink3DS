#pragma once
#include "gameplay.hpp"
namespace mc {
class FurnaceRules {
public:
 bool load(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
 bool permits(uint32_t menu_type,size_t slot,uint32_t id)const;
 size_t count()const{return rows_.size();}
 void bind(Gameplay&g){g.set_furnace_slot_query(query,this);}
private:
 std::vector<uint64_t> rows_;
 static bool query(void*c,uint32_t t,size_t s,uint32_t i){return static_cast<FurnaceRules*>(c)->permits(t,s,i);}
};
}
