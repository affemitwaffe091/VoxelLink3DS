#include "native_menu_panel.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Source{NativeMenuObservedState actual{};std::vector<ItemStack> items{{0x10000001u,16,true}};unsigned sends=0;bool race=false;
 static bool observe(void* p,std::string& type,NativeMenuObservedState& out){auto& s=*static_cast<Source*>(p);type="sample:machine";out=s.actual;return true;}
 static bool dispatch(void* p,const NativeMenuIntent&,const NativeMenuObservedState&,bool& receipt){++static_cast<Source*>(p)->sends;receipt=true;return true;}
 static bool snapshot(void* p,const NativeMenuObservedState&,std::vector<ItemStack>& items,std::vector<std::string>& status){auto& s=*static_cast<Source*>(p);items=s.items;status={"Observed status"};if(s.race)++s.actual.revision;return true;}};
int main(){NativeArtifactIdentity a{"sample_native","1",100,std::string(40,'a'),std::string(128,'b')};NativeCompatibilityIdentity identity{"1.21.1","0.16","0.1",767,{a}};NativeFabricProfile profile{true,"1.21.1","0.16","0.1",{"sample_native"}};NativeModuleRegistry runtime;NativeModuleHooks hooks;hooks.configure=[](void*,const NativeModuleContext&){return true;};hooks.disconnect=[](void*,const NativeModuleContext&){};const uint32_t mask=native_ui|native_behavior|native_network;assert(runtime.add_compiled({"sample_native",identity,mask,mask},hooks)&&runtime.configure(profile,identity,1,100)&&runtime.enter_world(1,0,100));
 NativeMenuSchema schema;schema.module="sample_native";schema.menu_type="sample:machine";schema.slot_count=1;schema.slots={{0,{20,25,24,24},NativeMenuSlotKind::inventory,native_menu_pickup}};Source source;auto& state=source.actual;state.connection=1;state.world=0;state.revision=1;state.window=2;state.state=0;state.slot_count=1;state.joined=state.ready=true;state.known[0]=true;state.action_policy[0]=native_menu_pickup;
 NativeMenuGameplay domain;assert(domain.open(schema,schema.module,runtime,{&source,Source::observe,Source::dispatch},mask,1,0));NativeMenuPanel panel;assert(panel.open(schema,domain,{&source,Source::snapshot})&&panel.presentation.items[0].item==0x10000001u);
 assert(panel.touch(domain,25,30,native_menu_pickup,true)&&panel.presentation.pending&&source.sends==1&&panel.presentation.items[0].count==16&&!panel.touch(domain,25,30,native_menu_pickup,true));
 state.revision=2;state.state=1;source.items[0].count=15;domain.tick(1);assert(panel.refresh(domain)&&!panel.presentation.pending&&panel.presentation.items[0].count==15&&panel.ui.captured.revision==2);
 assert(panel.activate(domain,native_menu_pickup,true)&&source.sends==2);domain.tick(100);assert(panel.refresh(domain)&&panel.presentation.timed_out&&!panel.activate(domain,native_menu_pickup,true));
 state.revision=3;state.state=2;domain.tick(1);assert(panel.refresh(domain)&&!panel.presentation.timed_out);assert(panel.touch(domain,50,225,0,true)&&panel.presentation.close_requested&&!panel.activate(domain,native_menu_pickup,true));
 panel.close_local();source.race=true;assert(!panel.open(schema,domain,{&source,Source::snapshot})&&!panel.ui.visible);puts("Native custom menu panel actual domain receipt, no optimistic item mutation, pending/timeout and stale snapshot race rejection PASS");}
