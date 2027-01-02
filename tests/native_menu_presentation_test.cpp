#include "native_menu_presentation.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){NativeMenuPresentation presentation;presentation.state.slot_count=2;presentation.items={{0x10000001u,16,true},{0x20000001u,1,true}};presentation.state.known[0]=presentation.state.known[1]=true;assert(presentation.valid()&&presentation.items[0].item==0x10000001u);
 NativeMenuSchema schema;schema.module="native_sample";schema.menu_type="sample:machine";schema.slot_count=2;schema.slots={{0,{20,25,24,24},NativeMenuSlotKind::inventory,native_menu_pickup},{1,{70,25,24,24},NativeMenuSlotKind::output,native_menu_pickup}};schema.buttons={{"mode","Mode",{120,25,60,24}}};assert(schema.valid());
 auto& state=presentation.state;state.connection=1;state.world=0;state.revision=1;state.window=2;state.state=0;state.joined=state.ready=true;state.action_policy[0]=native_menu_pickup;state.button_allowed[0]=true;
 NativeMenuUi ui;assert(ui.open(schema,state,schema.menu_type,true));NativeMenuFocus focus;assert(focus.activate(ui,state,native_menu_pickup,true));assert(focus.move(schema,1,0)&&focus.kind==NativeMenuFocusKind::slot&&focus.index==1&&!focus.activate(ui,state,native_menu_pickup,true));assert(focus.move(schema,1,0)&&focus.kind==NativeMenuFocusKind::button&&focus.activate(ui,state,0,true)->button=="mode");assert(!focus.move(schema,1,0));
 puts("Native custom menu full-width mod item snapshots and deterministic physical focus / actual action policy PASS");}
