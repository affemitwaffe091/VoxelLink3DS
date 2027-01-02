#include "gameplay.hpp"
#include <cassert>
#include <algorithm>
#include <cstdio>
using namespace mc;
namespace {struct Sink{std::vector<GameplayEvent> events;};bool receive(void*c,const GameplayEvent&e){static_cast<Sink*>(c)->events.push_back(e);return true;}}
int main(){Gameplay g;Sink sink;g.set_emitter(receive,&sink);assert(g.spawn({0,1,0}));std::array<ItemStack,39> slots{};slots[0]={10,1,true};g.server_experience_level(10);assert(g.open_container(2,0,39,0,9)&&g.container_snapshot(2,0,slots.data(),39,{}));std::string name;for(int i=0;i<50;++i)name+="ä";assert(name.size()==100&&g.request_anvil_rename(name)&&sink.events.back().text==name&&!g.request_anvil_rename(name+"x")&&!g.request_anvil_rename("\xe2\x80\xae"));ItemStack named{10,1,false};named.extra_component_flags=1;named.custom_name_length=uint8_t(name.size());std::copy(name.begin(),name.end(),named.custom_name.begin());assert(named.hashable()&&g.container_slot(2,1,2,named)&&g.container_property(2,0,1)&&g.can_take_anvil_result()&&g.request_click(2,0,0)&&g.cursor().custom_name_length==100);
 slots={};slots[0]=named;g.server_experience_level(10);assert(g.open_container(3,0,39,0,9)&&g.container_snapshot(3,0,slots.data(),39,{}));assert(g.request_anvil_rename("")&&sink.events.back().text.empty());assert(g.container_slot(3,1,2,{10,1,true})&&g.container_property(3,0,1)&&g.can_take_anvil_result()&&g.request_click(2,0,0)&&g.cursor().complete&&!g.cursor().custom_name_length);std::puts("PASS exact 50 UTF16 Unicode anvil rename and actual name removal without invented result");}
