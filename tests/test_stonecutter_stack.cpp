#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}uint32_t limit(void*,uint32_t){return 64;}}
int main(){
 Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));g.set_stack_limit_query(limit);
 g.set_recipe_catalog({},{{{1},"",{2,2,true}}});std::array<ItemStack,38>s{};s[0]={1,3,true};assert(g.open_container(2,0,38,0,25)&&g.container_snapshot(2,0,s.data(),38,{}));
 assert(g.stonecut_option_count()==1&&g.request_stonecut_option(0));assert(g.container_slot(2,1,1,{2,2,true}));
 assert(g.request_click(1,0,0)&&stonecut_result_stays(sink.events.back())&&g.slots()[0].count==2&&g.slots()[1].count==2&&g.cursor().count==2);
 assert(g.container_slot(2,2,0,{1,2,true})&&g.container_slot(2,3,1,{2,2,true})&&g.container_known());
 assert(g.request_click(2,0,0)&&!g.cursor().count&&g.slots()[2].count==2);
 assert(g.request_click(1,0,1));auto bulk=sink.events.back();std::vector<SlotChange> changes;assert(predict_stonecut_quick_take(bulk,changes)&&g.slots()[0].count==0&&g.slots()[1].count==0&&g.slots()[2].count==6);assert(changes.size()==3);
 bulk.transfer_before[2]={2,63,true};for(size_t i=3;i<38;++i)bulk.transfer_before[i]={3,64,true};assert(!predict_stonecut_quick_take(bulk,changes));
 s={};s[2]={1,4,true};assert(g.open_container(3,0,38,0,25)&&g.container_snapshot(3,0,s.data(),38,{}));
 assert(g.request_click(2,0,1)&&g.slots()[0].count==4&&!g.slots()[2].count&&sink.events.back().stonecut_transfer_route==0);
 assert(g.request_click(0,0,1)&&!g.slots()[0].count&&g.slots()[2].count==4);
 s={};s[2]={3,1,true};assert(g.open_container(4,0,38,0,25)&&g.container_snapshot(4,0,s.data(),38,{}));assert(g.request_click(2,0,1)&&g.slots()[29].item==3&&sink.events.back().stonecut_transfer_route==1);
 std::puts("PASS stonecutter repeated stack consumption, exact shift bulk output, input transfer and unrelated player-range transfer; partial fit refused");
}
