#include "native_menu_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){NativeMenuSchema schema;schema.module="native_sample";schema.menu_type="sample:machine";schema.slot_count=3;schema.slots={{0,{20,25,24,24},NativeMenuSlotKind::inventory,native_menu_pickup|native_menu_quick},{1,{70,25,24,24},NativeMenuSlotKind::output,native_menu_pickup},{2,{120,25,24,24},NativeMenuSlotKind::read_only,0}};schema.buttons={{"mode","Mode",{180,25,60,24}}};assert(schema.valid());
 auto malformed=schema;malformed.slots[2].rect=malformed.slots[0].rect;assert(!malformed.valid());malformed=schema;malformed.buttons[0].rect.y=210;assert(!malformed.valid());
 NativeMenuObservedState state;state.connection=1;state.world=0;state.revision=7;state.window=2;state.state=4;state.slot_count=3;state.joined=state.ready=true;state.known[0]=state.known[1]=true;state.action_policy[0]=native_menu_pickup;state.action_policy[1]=native_menu_pickup|native_menu_quick;
 NativeMenuUi ui;assert(!ui.open(schema,state,"sample:other",true)&&!ui.open(schema,state,schema.menu_type,false));assert(ui.open(schema,state,schema.menu_type,true));
 assert(!ui.slot_action(state,25,30,native_menu_quick,true)&&!ui.slot_action(state,75,30,native_menu_quick,true)&&!ui.slot_action(state,125,30,native_menu_pickup,true));
 auto event=ui.slot_action(state,25,30,native_menu_pickup,true);assert(event&&event->slot==0&&event->world==0&&event->state==4);
 assert(!ui.slot_action(state,25,30,native_menu_pickup,false));assert(!ui.button_action(state,190,30,true));state.button_allowed[0]=true;auto action=ui.button_action(state,190,30,true);assert(action&&action->button=="mode");
 auto stale=state;stale.world=1;assert(!ui.slot_action(stale,25,30,native_menu_pickup,true));stale=state;stale.state=5;assert(!ui.button_action(stale,190,30,true));
 ui.close();assert(!ui.visible&&action->button=="mode");puts("Bounded compiled custom menu layout, actual authoritative slot policy and generation-scoped explicit intent PASS");}
