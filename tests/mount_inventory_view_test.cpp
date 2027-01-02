#include "gameplay_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {bool send(void*,const GameplayEvent&){return true;}uint32_t limit(void*,uint32_t){return 64;}}
int main(){Gameplay g;g.set_emitter(send,nullptr);g.set_stack_limit_query(limit);assert(g.spawn({0,1,0}));EntityState horse{};horse.id=10;horse.type=68;horse.position={0,1,0};assert(g.upsert_entity(horse,true)&&g.server_vehicle(10)&&g.set_mount_capabilities(10,true,true,1));assert(g.request_mount_inventory()&&g.open_mount_container(3,0,5,10,1));
 std::array<ItemStack,53> slots{};slots[0]={972,1,true};slots[2]={100,2,true};slots[17]={101,3,true};assert(g.container_snapshot(3,0,slots.data(),slots.size()));
 InventoryView view;inventory_view_into(g,true,0,view);assert(view.station==Workstation::mount&&view.mount_kind==1&&view.mount_columns==5&&view.mount_entity==10&&view.count==53&&view.pages==1);
 assert(view.cells[0].known&&!view.cells[0].actionable&&view.cells[0].item.item==972&&view.cells[2].actionable&&view.cells[2].item.count==2&&view.cells[17].actionable);
 for(size_t i=0;i<view.count;++i){const auto& cell=view.cells[i];const auto* hit=touch_cell(view,cell.x+cell.w/2,cell.y+cell.h/2);assert(hit&&hit->slot==int(i));assert(menu_hit_slot(g,0,cell.x+cell.w/2,cell.y+cell.h/2)==int(i));}
 puts("Actual mount menu view full equipment/storage/player slots, read-only gear and exact touch mapping PASS");}
