#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}uint32_t limit(void*,uint32_t){return 64;}bool permit_slot(void*,size_t slot,uint32_t id){return id==slot+10;}bool permit_recipe(void*,const std::array<ItemStack,3>& grid,ItemStack out){return grid[0].item==10&&grid[1].item==11&&grid[2].item==12&&out.item==13;}}
int main(){Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));g.set_stack_limit_query(limit);g.set_smithing_queries(permit_slot,permit_recipe);std::array<ItemStack,40>s{};s[4]={10,3,true};s[5]={11,1,true};s[6]={12,4,true};assert(g.open_container(2,0,40,0,22)&&g.container_snapshot(2,0,s.data(),40,{}));
 assert(g.request_click(4,0,0)&&g.request_click(0,0,0)&&g.slots()[0].count==3&&!g.cursor().count);
 assert(g.request_click(5,0,0)&&g.request_click(1,0,0)&&g.request_click(6,0,0)&&g.request_click(2,0,0)&&g.slots()[2].count==4);
 assert(g.container_slot(2,1,3,{13,1,true})&&g.can_take_smithing_result());assert(g.request_click(3,0,0));assert(g.slots()[0].count==2&&!g.slots()[1].count&&g.slots()[2].count==3&&!g.slots()[3].count&&g.cursor().item==13);
 ItemStack result{};auto e=sink.events.back();assert(predict_smith_take(e,result)&&result.item==13);e.craft_table[0].grid[1].count=2;assert(!predict_smith_take(e,result));std::puts("PASS smithing template/addition stacks consume exactly one per authoritative observed upgrade");}
