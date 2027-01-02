#include "native_module_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool authority(void*,const NativeUiEvent& event,bool){return event.connection!=0;}
static bool dispatch(void* opaque,const NativeUiEvent& e){++*static_cast<int*>(opaque);return e.action=="view"||e.action=="mode";}
static void reset(void* opaque){*static_cast<int*>(opaque)+=100;}
int main(){NativeUiRegistry registry;int calls=0;
 NativeUiModule module{"example_native","Native example","Compiled witness",NativeUiSupport::native_ready,{{"view","View","Open native UI",NativeUiActionKind::hold,NativeUiContext::authenticated_world,{}},{"mode","Mode","Choose actual mode",NativeUiActionKind::choice,NativeUiContext::authenticated_world,{"One","Two"}}}};
 assert(registry.register_module(module,dispatch,&calls,reset,authority,nullptr)&&!registry.register_module(module,dispatch,&calls));
 assert(!registry.dispatch({"example_native","view",NativeUiContext::authenticated_world,5,0,true},true));
 assert(registry.activate("example_native",5,0,true));
 assert(!registry.dispatch({"example_native","view",NativeUiContext::authenticated_world,5,0,true},false));
 assert(!registry.dispatch({"example_native","view",NativeUiContext::authenticated_world,5,1,true},true));
 assert(registry.dispatch({"example_native","view",NativeUiContext::authenticated_world,5,0,true},true));
 assert(registry.dispatch({"example_native","view",NativeUiContext::authenticated_world,5,0,false},true));
 assert(!registry.dispatch({"example_native","mode",NativeUiContext::authenticated_world,5,0,true,2},true));
 assert(registry.dispatch({"example_native","mode",NativeUiContext::authenticated_world,5,0,true,1},true)&&calls==3);
 registry.disconnect();assert(calls==103);assert(!registry.dispatch({"example_native","view",NativeUiContext::authenticated_world,5,0,true},true));
 module.id="archive_only";module.support=NativeUiSupport::archive_only;assert(registry.register_module(module,dispatch,&calls)&&!registry.activate(module.id,5,0,true));
 module.id="partial_native";module.support=NativeUiSupport::partial;module.actions[1].supported=false;
 assert(registry.register_module(module,dispatch,&calls,reset,authority,nullptr)&&registry.activate(module.id,6,9,true));
 assert(!registry.dispatch({"partial_native","mode",NativeUiContext::authenticated_world,6,9,true,1},true));
 assert(registry.dispatch({"partial_native","view",NativeUiContext::authenticated_world,6,9,true},true));
 assert(registry.activate(module.id,6,10,true)&&calls==204); // prior world cleanup exactly once
 registry.deactivate_all();assert(calls==304);
 assert(!valid_native_ui_bindings({{"example_native","view",4},{"example_native","mode",4}}));
 assert(valid_native_ui_bindings({{"example_native","view",4},{"example_native","mode",5}}));
 puts("Native compiled module UI readiness, explicit action, generation and key binding bounds PASS");}
