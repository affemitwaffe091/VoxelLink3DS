#include "common_view.hpp"
#include "mesh.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace companion;
 CommonMaps maps;maps.block[0]=0;maps.block[3]=43;maps.item[0]=0;maps.item[1]=65;maps.entity[2]=17;
 CommonView view;assert(view.begin(1,maps));assert(!view.begin(2,maps));
 FixtureState s;s.generation=1;FixtureState::Section c{};c[0]=3;s.sections[{0,0,0}]=c;
 s.entities[1]={100,200,300,2};s.inventory[36]={1,3};s.inventory_known[36]=true;
 assert(view.neutral_snapshot(1,1,s));assert(view.world().section_count()==1&&view.world().block(0,0,0)==43);
 auto& g=view.gameplay();assert(!g.ready()&&!g.container_known()&&g.entities().size()==1&&g.entities()[0].type==17&&g.entities()[0].position.x==.1);
 assert(g.player_inventory_slot_known(36)&&g.player_inventory()[36].item==65&&g.player_inventory()[36].count==3&&!g.player_inventory_slot_known(37));
 // Stable IDs are only session-local. Repeated/stale snapshots do not mutate.
 s.entities[1]={200,400,600,2};s.inventory[36].count=2;assert(!view.neutral_snapshot(1,1,s));assert(g.player_inventory()[36].count==3);
 assert(view.neutral_snapshot(1,2,s));assert(g.entities()[0].position.x==.2&&g.player_inventory()[36].count==2);
 s.generation=2;s.sections.clear();s.entities.clear();s.inventory={};s.inventory_known={};assert(view.neutral_snapshot(1,3,s));assert(view.world().section_count()==0&&g.entities().empty()&&!g.player_inventory_slot_known(36));
 view.close();assert(!view.begin(1,maps)&&view.begin(2,maps));assert(!view.neutral_snapshot(1,4,s));
 s.generation=1;assert(view.neutral_snapshot(2,1,s));s.sections[{0,0,0}][0]=200;assert(!view.neutral_snapshot(2,2,s)&&!view.session()&&view.world().section_count()==0);
 std::puts("Common World/Gameplay neutral mapping, exact coordinates, read-only actor/inventory, generation, replay, reconnect, unknown-map failure PASS");
}
