#include "native_menu_gameplay.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Source {
    NativeMenuObservedState actual{};std::string type="fixture:screen";unsigned sends=0;bool mutating=true;
    static bool observe(void* p,std::string& t,NativeMenuObservedState& out){auto& a=*static_cast<Source*>(p);out=a.actual;t=a.type;return true;}
    static bool dispatch(void* p,const NativeMenuIntent&,const NativeMenuObservedState&,bool& receipt){auto& a=*static_cast<Source*>(p);++a.sends;receipt=a.mutating;return true;}
};
int main(){
    NativeCompatibilityIdentity id{"1.21.1","0.16.0","0.100.0",767,{{"fixture","1.0",1024,std::string(40,'a'),std::string(128,'b')}}};
    NativeFabricProfile profile{true,"1.21.1","0.16.0","0.100.0",{"fixture"}};
    NativeModuleRegistry modules;NativeModuleHooks hooks{};hooks.configure=[](void*,const NativeModuleContext&){return true;};hooks.disconnect=[](void*,const NativeModuleContext&){};
    constexpr uint32_t mask=native_behavior|native_ui|native_network;
    assert(modules.add_compiled({"fixture",id,mask,mask},hooks)&&modules.configure(profile,id,7,8)&&modules.enter_world(7,0,8));
    NativeMenuSchema schema;schema.module="fixture";schema.menu_type="fixture:screen";schema.title="Fixture";schema.slot_count=2;
    schema.slots={{0,{10,30,24,24},NativeMenuSlotKind::inventory,native_menu_pickup|native_menu_quick},{1,{40,30,24,24},NativeMenuSlotKind::read_only,0}};
    schema.buttons={{"fixture:toggle","Toggle",{10,70,50,24}}};assert(schema.valid());
    Source s;s.actual.connection=7;s.actual.world=0;s.actual.revision=1;s.actual.window=2;s.actual.state=32767;s.actual.slot_count=2;s.actual.joined=s.actual.ready=true;
    s.actual.known[0]=s.actual.known[1]=true;s.actual.action_policy[0]=native_menu_pickup;s.actual.button_allowed[0]=true;
    NativeMenuGameplay domain;NativeMenuSource source{&s,Source::observe,Source::dispatch};assert(domain.open(schema,"fixture",modules,source,mask,7,0));
    NativeMenuUi ui;assert(ui.open(schema,s.actual,s.type,true));auto click=ui.slot_action(s.actual,20,40,native_menu_pickup,true);assert(click);
    assert(!domain.dispatch(*click,false)&&s.sends==0);
    auto stale=*click;stale.revision=0;assert(!domain.dispatch(stale,true));
    auto forged=*click;forged.slot=1;assert(!domain.dispatch(forged,true));forged=*click;forged.action=native_menu_quick;assert(!domain.dispatch(forged,true));
    assert(domain.dispatch(*click,true)&&s.sends==1&&domain.pending()&&!domain.dispatch(*click,true));
    domain.tick(100);assert(domain.timed_out()&&!domain.pending()&&!domain.dispatch(*click,true));
    // Actual wrapped state and revision only settle the pending/timeout.
    s.actual.state=0;s.actual.revision=2;domain.tick(1);assert(!domain.timed_out()&&!domain.dispatch(*click,true));assert(ui.open(schema,s.actual,s.type,true));
    auto button=ui.button_action(s.actual,20,80,true);assert(button);s.mutating=false;assert(domain.dispatch(*button,true)&&!domain.pending());
    s.actual.button_allowed[0]=false;assert(!domain.dispatch(*button,true));s.actual.button_allowed[0]=true;
    s.mutating=true;assert(domain.dispatch(*button,true)&&domain.pending());
    s.actual.window=3;domain.tick(1);assert(!domain.pending()&&!domain.dispatch(*button,true));
    modules.leave_world();assert(!domain.open(schema,"fixture",modules,source,mask,7,0));
    modules.disconnect();assert(!domain.open(schema,"fixture",modules,source,mask,7,0));
    std::puts("PASS compiled native custom menu actual open/revision/window/action gate, no duplicate mutation or fabricated receipt");
}
