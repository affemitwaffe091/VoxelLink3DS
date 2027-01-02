#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}uint32_t limit(void*,uint32_t id){return id==9?1:64;}uint32_t durability(void*,uint32_t id){return id==9?59:0;}bool enchant(void*,uint32_t id){return id==9;}int tag(void*,const std::string& n,uint32_t id){return n=="minecraft:beacon_payment_items"?id==101?1:0:-1;}int fuel(void*,uint32_t id,int kind){return kind==1&&id==111?1:0;}}
int main(){Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));g.set_stack_limit_query(limit);g.set_item_max_damage_query(durability);g.set_enchant_item_query(enchant);g.set_recipe_tag_query(tag);g.set_item_fuel_query(fuel);g.set_recipe_catalog({{"minecraft:smithing_template",{10}},{"minecraft:smithing_base",{9}},{"minecraft:smithing_addition",{11}},{"minecraft:brewing_input",{12}},{"minecraft:brewing_reagent",{13,111}}},{});
 std::array<ItemStack,46>s{};int menu=0;auto open=[&](uint32_t type,size_t n){assert(g.open_container(++menu,0,n,0,type)&&g.container_snapshot(menu,0,s.data(),n,{}));};auto shift=[&](int slot){assert(g.request_click(slot,0,1));assert(sink.events.back().mode==1);};
 s[10]={2,3,true};open(13,46);shift(10);assert(g.slots()[1].count==3&&!g.slots()[10].count);shift(1);assert(!g.slots()[1].count&&g.slots()[10].count==3);
 s={};s[10]={2,3,true};for(size_t i=1;i<10;++i)s[i]={3,64,true};open(13,46);shift(10);assert(g.slots()[37].count==3&&!g.slots()[10].count);
 s={};s[2]={1037,5,true};open(14,38);shift(2);assert(g.slots()[1].count==5);shift(1);assert(g.slots()[37].count==5);
 s={};s[2]={9,1,true};open(14,38);shift(2);assert(g.slots()[0].item==9);shift(0);assert(g.slots()[37].item==9);
 s={};s[4]={10,3,true};s[5]={9,1,true};s[6]={11,4,true};open(22,40);shift(4);shift(5);shift(6);assert(g.slots()[0].count==3&&g.slots()[1].item==9&&g.slots()[2].count==4);shift(0);assert(g.slots()[4].count==3);
 s={};s[3]={5,4,true};open(9,39);shift(3);assert(g.slots()[0].count==4);shift(0);assert(g.slots()[3].count==4);
 s={};s[3]={5,4,true};open(20,39);shift(3);assert(g.slots()[30].count==4);s={};s[0]={5,2,true};open(20,39);shift(0);assert(g.slots()[3].count==2);
 s={};s[4]={1223,5,true};open(19,40);shift(4);assert(g.slots()[1].count==5);shift(1);assert(g.slots()[4].count==5);
 s={};s[3]={1169,8,true};open(24,39);shift(3);assert(g.slots()[1].count==8);shift(1);assert(g.slots()[3].count==8);
 s={};s[1]={101,1,true};open(10,37);shift(1);assert(g.slots()[0].count==1);shift(0);assert(g.slots()[36].count==1);
 s={};s[1]={101,2,true};open(10,37);shift(1);assert(!g.slots()[0].count&&g.slots()[28].count==2);
 s={};s[3]={9,1,true};open(16,39);shift(3);assert(g.slots()[0].item==9);shift(0);assert(g.slots()[3].item==9);
 s={};s[5]={12,3,true};open(12,41);shift(5);assert(g.slots()[0].count==1&&g.slots()[5].count==2&&!g.slots()[1].count);shift(5);assert(g.slots()[1].count==1&&g.slots()[5].count==1);shift(0);assert(g.slots()[5].count==2);
 s={};s[5]={111,3,true};s[4]={111,64,true};open(12,41);shift(5);assert(g.slots()[4].count==64&&g.slots()[3].count==3);shift(3);assert(g.slots()[40].count==3);
 std::puts("PASS exact guarded workstation quick transfers: crafting, enchanting, smithing, anvil, merchant, loom, cartography, beacon, grindstone, brewing");
}
