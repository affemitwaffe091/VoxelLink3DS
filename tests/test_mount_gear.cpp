#include "gameplay.hpp"
#include "vanilla_mount_gear.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {
int tags(void*,std::string_view tag,uint32_t type){
    if(tag=="minecraft:can_equip_saddle")return type==68||type==91||type==37;
    if(tag=="minecraft:can_wear_horse_armor")return type==68;
    if(tag=="minecraft:can_wear_nautilus_armor")return type==91;
    return 0;
}
int gear(void*,int32_t,uint32_t type,uint8_t kind,size_t slot,uint32_t item){return vanilla_mount_gear_eligibility(type,kind,slot,item,1,true,tags,nullptr);}
bool name(void*,uint32_t id,std::string& out){out=id==5?"minecraft:binding_curse":"minecraft:protection";return true;}
struct Sink {std::vector<GameplayEvent> events;};
bool send(void* p,const GameplayEvent& e){static_cast<Sink*>(p)->events.push_back(e);return true;}
uint32_t limit(void*,uint32_t){return 64;}
}
int main(){
    assert(vanilla_mount_gear_eligibility(68,1,0,972,1,true,tags,nullptr)==1);
    assert(vanilla_mount_gear_eligibility(68,1,1,1432,1,true,tags,nullptr)==1);
    assert(vanilla_mount_gear_eligibility(68,1,1,611,1,true,tags,nullptr)==0);
    assert(vanilla_mount_gear_eligibility(81,1,1,611,1,true,tags,nullptr)==1);
    assert(vanilla_mount_gear_eligibility(81,1,0,972,1,true,tags,nullptr)==0);
    assert(vanilla_mount_gear_eligibility(91,2,1,1511,1,true,tags,nullptr)==1);
    assert(vanilla_mount_gear_eligibility(91,2,1,1511,-1,true,tags,nullptr)==-1);
    assert(vanilla_mount_gear_eligibility(68,1,0,972,1,false,tags,nullptr)==-1);
    assert(vanilla_mount_gear_eligibility(68,1,0,972,1,true,nullptr,nullptr)==-1);
    Gameplay g;Sink sink;g.set_emitter(send,&sink);g.set_stack_limit_query(limit);g.set_enchantment_name_query(name);
    assert(g.spawn({0,1,0}));EntityState horse{};horse.id=10;horse.type=68;horse.position={0,1,0};assert(g.upsert_entity(horse,true)&&g.open_mount_container(3,0,0,10,1));
    std::array<ItemStack,38> slots{};slots[0]={972,1,true};
    assert(g.container_snapshot(3,0,slots.data(),slots.size()));assert(!g.mount_gear_actionable(0)); // no actual active slot provider
    g.set_mount_gear_query(gear);assert(g.mount_gear_actionable(0)&&g.menu_slot_actionable(0));
    assert(!g.request_click(0,0,1,true)&&!g.request_click(0,0,2,true)&&!g.request_click(0,0,4,true));
    assert(g.request_click(0,0,0)&&sink.events.back().mount_gear_verified&&!g.slots()[0].count&&g.cursor().item==972);
    assert(g.container_slot(3,1,0,{})&&g.server_cursor({972,1,true})&&g.container_known());
    assert(g.request_click(0,0,0)&&g.slots()[0].item==972&&!g.cursor().count&&g.container_slot(3,2,0,{972,1,true})&&g.server_cursor({}));
    assert(g.container_snapshot(3,3,slots.data(),slots.size(),{611,2,true})&&!g.mount_gear_actionable(1)&&!g.request_click(1,0,0));
    assert(g.container_snapshot(3,4,slots.data(),slots.size(),{1432,1,true})&&g.mount_gear_actionable(1)&&g.request_click(1,0,0)&&g.slots()[1].item==1432);
    ItemStack cursed{1432,1,false};cursed.enchant_present=true;cursed.enchant_hash_known=true;cursed.enchantments.push_back({5,1});cursed.enchant_hash=123;
    slots[1]=cursed;assert(g.container_snapshot(3,5,slots.data(),slots.size())&&!g.mount_gear_actionable(1));
    assert(g.server_close_container(3));EntityState llama{};llama.id=11;llama.type=81;llama.position={0,1,0};assert(g.upsert_entity(llama,true)&&g.open_mount_container(4,0,0,11,1));
    slots={};assert(g.container_snapshot(4,0,slots.data(),slots.size(),{611,3,true})&&!g.mount_gear_actionable(0)&&g.mount_gear_actionable(1));
    assert(g.request_click(1,0,0)&&g.slots()[1].count==1&&g.slots()[1].item==611&&g.cursor().count==2);
    std::puts("PASS exact mount gear active/type tags and prototype predicates, saddle ordinary remove/replace, horse armor and binding restriction, llama stack capacity1");
}
