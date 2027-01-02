#include "gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 Gameplay g;assert(g.spawn({0,1,0}));std::array<ItemStack,46> items{};
 // Initial player inventory can legitimately start at an arbitrary 15-bit ID.
 items[36]={1,1,true};assert(g.open_container(0,32766,46));assert(g.container_snapshot(0,32766,items.data(),items.size()));
 assert(g.player_inventory_slot_known(36));
 assert(g.container_slot(0,32767,36,{1,2,true}));assert(g.container_slot(0,0,36,{1,3,true}));assert(g.container_state()==0&&g.player_inventory()[36].count==3);
 assert(!g.container_slot(0,32767,36,{1,4,true}));assert(!g.container_slot(0,32768,36,{1,4,true}));assert(!g.container_slot(0,-1,36,{1,4,true}));
 assert(g.container_slot(0,1,36,{1,5,true}));assert(g.container_state()==1&&g.player_inventory()[36].count==5);
 assert(!g.player_inventory_slot(32767,36,{1,2,true}));assert(!g.player_inventory_slot(32768,36,{1,2,true}));
 assert(g.player_inventory_slot(2,36,{1,6,true})&&g.player_inventory()[36].count==6);
 assert(!g.open_container(0,32768,46));assert(g.container_state()==1);
 assert(g.open_container(2,32767,45,9,0));std::array<ItemStack,45> chest{};chest[0]={2,1,true};assert(g.container_snapshot(2,32767,chest.data(),chest.size()));
 assert(g.container_slot(2,0,0,{2,2,true}));assert(g.container_slot(2,1,0,{2,3,true}));assert(!g.container_slot(2,32767,0,{2,9,true}));
 assert(g.container_known()&&g.slots()[0].count==3);
 g.reset();assert(g.player_inventory_snapshot(32767,items.data(),items.size()));assert(g.player_inventory_slot(0,36,{1,7,true}));assert(g.player_inventory()[36].count==7);
 std::puts("PASS exact 15-bit menu and player inventory state IDs wrap, malformed/stale refused, initial high ID accepted");
}
