#include "gameplay.hpp"
#include "component_hash.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}uint32_t limit(void*,uint32_t){return 64;}bool material(void*,uint32_t id,std::string& n){if(id>1)return false;n=id?"minecraft:copper":"minecraft:gold";return true;}bool pattern(void*,uint32_t id,std::string& n){if(id>1)return false;n=id?"minecraft:coast":"minecraft:sentry";return true;}}
int main(){uint32_t h=0,h2=0,h3=0;assert(ComponentHash::armor_trim("minecraft:gold","minecraft:sentry",h));assert(ComponentHash::armor_trim("minecraft:gold","minecraft:coast",h2));assert(ComponentHash::armor_trim("minecraft:copper","minecraft:sentry",h3));std::printf("trim hashes %08x %08x %08x\n",h,h2,h3);assert(h==0x8c9319e2u&&h2==0x999b3d8du&&h3==0x27c19349u&&!ComponentHash::armor_trim("unknown","minecraft:sentry",h));
 Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));g.set_stack_limit_query(limit);g.set_trim_queries(material,pattern);g.set_recipe_catalog({{"minecraft:smithing_template",{10}},{"minecraft:smithing_base",{11}},{"minecraft:smithing_addition",{12}}},{});
 std::array<ItemStack,40>s{};s[4]={10,3,true};s[5]={11,1,true};s[5].complete=false;s[5].component_flags=4;s[5].damage=3;s[6]={12,4,true};assert(g.open_container(2,0,40,0,22)&&g.container_snapshot(2,0,s.data(),40,{}));
 assert(g.request_click(4,0,0)&&g.request_click(0,0,0)&&g.request_click(5,0,0)&&g.request_click(1,0,0)&&g.request_click(6,0,0)&&g.request_click(2,0,0));
 auto result=s[5];result.trim_present=true;assert(!result.hashable());assert(g.container_slot(2,1,3,result)&&g.slots()[3].trim_hash_known&&g.slots()[3].hashable()&&g.slots()[3].trim_hash==h&&g.can_take_smithing_result());
 result.damage=4;assert(g.container_slot(2,2,3,result)&&!g.can_take_smithing_result());result.damage=3;result.trim_material=99;assert(g.container_slot(2,3,3,result)&&!g.slots()[3].hashable()&&!g.can_take_smithing_result());result.trim_material=0;
 assert(g.container_slot(2,4,3,result)&&g.request_click(3,0,0)&&g.cursor().trim_present&&g.cursor().trim_hash_known&&g.slots()[0].count==2&&g.slots()[2].count==3);
 assert(g.request_click(5,0,0)&&g.request_click(5,0,0)&&g.request_click(1,0,0));assert(g.container_slot(2,5,3,result)&&!g.can_take_smithing_result()); // same trim must not fabricate a new operation
 result.trim_pattern=1;assert(g.container_slot(2,6,3,result)&&g.can_take_smithing_result());g.set_trim_queries(nullptr,nullptr);assert(!g.slots()[3].hashable()&&!g.can_take_smithing_result());
 std::puts("PASS exact registry-bound trim hash, ordinary server observed smithing trim and component preservation");}
