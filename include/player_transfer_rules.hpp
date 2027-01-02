#pragma once
#include "gameplay.hpp"
namespace mc {
class PlayerTransferRules {
public:
 bool load(const uint8_t*,size_t,uint32_t,const std::array<uint8_t,32>&);
 bool permits(uint32_t)const;
 size_t count()const{return ids_.size();}
 void bind(Gameplay&g){g.set_player_transfer_query(query,this);if(exact779_){g.set_equipment_slot_query(equip_query,this);g.set_storage_fit_query(fit_query,this);g.set_item_max_damage_query(durability_query,this);g.set_item_fuel_query(fuel_query,this);g.set_item_bare_hand_query(bare_query,this);g.set_interaction_queries(item_interaction_cb,block_interaction_cb,this);}}
 int equipment_slot(uint32_t id)const;
 bool storage_fit(uint32_t id)const;
 uint32_t max_damage(uint32_t id)const;
 int fuel(uint32_t id,int kind)const;
 bool bare_hand_equivalent(uint32_t id)const;
 int item_interaction(uint32_t id)const;
 int block_interaction(uint32_t state)const;
private:
 std::vector<uint32_t> ids_;bool exact779_=false;
 static bool query(void*c,uint32_t id){return static_cast<PlayerTransferRules*>(c)->permits(id);}
 static int equip_query(void*c,uint32_t id){return static_cast<PlayerTransferRules*>(c)->equipment_slot(id);}
 static bool fit_query(void*c,uint32_t id){return static_cast<PlayerTransferRules*>(c)->storage_fit(id);}
 static uint32_t durability_query(void*c,uint32_t id){return static_cast<PlayerTransferRules*>(c)->max_damage(id);}
 static int fuel_query(void*c,uint32_t id,int kind){return static_cast<PlayerTransferRules*>(c)->fuel(id,kind);}
 static bool bare_query(void*c,uint32_t id){return static_cast<PlayerTransferRules*>(c)->bare_hand_equivalent(id);}
 static int item_interaction_cb(void*c,uint32_t id){return static_cast<PlayerTransferRules*>(c)->item_interaction(id);}
 static int block_interaction_cb(void*c,uint32_t state){return static_cast<PlayerTransferRules*>(c)->block_interaction(state);}
};
}
