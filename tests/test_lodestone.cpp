#include "gameplay.hpp"
#include "item_extra_hash.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {bool send(void*,const GameplayEvent&){return true;}uint32_t limit(void*,uint32_t){return 64;}}
int main(){uint32_t h=0;
 assert(lodestone_component_hash(false,"",0,0,0,true,h)&&h==0xc574b4c8u);
 assert(lodestone_component_hash(false,"",0,0,0,false,h)&&h==0x5f1bf4d3u);
 assert(lodestone_component_hash(true,"minecraft:overworld",12,-54,-21,true,h)&&h==0xe050a221u);
 assert(lodestone_component_hash(true,"minecraft:overworld",12,-54,-21,false,h)&&h==0x6a5d96b7u);
 assert(lodestone_component_hash(true,"minecraft:the_nether",-1024,64,2048,true,h)&&h==0x541d9652u);
 assert(!lodestone_component_hash(true,"bad",0,0,0,true,h)&&!lodestone_component_hash(false,"",0,1,0,true,h)&&!lodestone_component_hash(true,"minecraft:overworld",0,2048,0,true,h));
 Gameplay g;g.set_emitter(send,nullptr);g.set_stack_limit_query(limit);assert(g.spawn({0,1,0}));auto target=std::make_shared<LodestoneTarget>();target->target_known=true;target->dimension="minecraft:overworld";target->pos={12,-54,-21};assert(target->bounded());
 std::array<ItemStack,46> slots{};slots[36]={1,1,false};slots[36].lodestone=target;assert(!slots[36].hashable());assert(g.open_container(0,0,46)&&g.container_snapshot(0,0,slots.data(),slots.size()));assert(g.slots()[36].hashable()&&g.slots()[36].lodestone_hash==0xe050a221u);
 assert(g.request_click(36,0,0)&&g.cursor().lodestone&&g.request_click(37,0,0)&&g.slots()[37].lodestone_hash==0xe050a221u&&!g.slots()[36].count);
 auto bad=std::make_shared<LodestoneTarget>(*target);bad->pos.y=3000;slots[36].lodestone=bad;assert(!g.container_snapshot(0,1,slots.data(),slots.size()));
 std::puts("PASS exact 5 official LodestoneTracker CRC witnesses, bounded target/position and ordinary component-bearing inventory preservation");
}
