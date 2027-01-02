#pragma once
#include "gameplay.hpp"
namespace mc {
class PotionHashRules {
public:
 bool load(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
 bool lookup(uint32_t,uint32_t&)const;
 size_t count()const{return rows_.size();}
 void bind(Gameplay&g){g.set_potion_hash_query(query,this);}
private:
 struct Row{uint32_t id,hash;};std::vector<Row> rows_;
 static bool query(void*c,uint32_t id,uint32_t&h){return static_cast<PotionHashRules*>(c)->lookup(id,h);}
};
}
