#include "native_module_ui_bridge.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool send(void* p,const NativeUiEvent&){++*static_cast<int*>(p);return true;}
int main(){NativeArtifactIdentity a{"sample_native","1",100,std::string(40,'a'),std::string(128,'b')};NativeCompatibilityIdentity identity{"1.21.1","0.16","0.1",767,{a}};
 NativeModuleRegistry runtime;NativeModuleDescriptor d{"sample_native",identity,native_ui|native_behavior,native_ui|native_behavior};NativeModuleHooks hooks;hooks.configure=[](void*,const NativeModuleContext&){return true;};hooks.disconnect=[](void*,const NativeModuleContext&){};assert(runtime.add_compiled(d,hooks));
 NativeUiRegistry ui;int calls=0;NativeUiModule module{"sample_native","Sample","Compiled exact",NativeUiSupport::native_ready,{{"local_view","View","Known native",NativeUiActionKind::press,NativeUiContext::authenticated_world,{}},{"wire_action","Wire","Requires network",NativeUiActionKind::press,NativeUiContext::authenticated_world,{},true,true}}};assert(register_native_runtime_ui(ui,runtime,module,send,&calls));
 assert(!activate_native_runtime_ui(ui,runtime,module.id,1,0));NativeFabricProfile profile{true,"1.21.1","0.16","0.1",{"sample_native"}};assert(runtime.configure(profile,identity,1,100));assert(!activate_native_runtime_ui(ui,runtime,module.id,1,0));assert(runtime.enter_world(1,0,100)&&activate_native_runtime_ui(ui,runtime,module.id,1,0));
 assert(ui.dispatch({module.id,"local_view",NativeUiContext::authenticated_world,1,0,true},true));assert(!ui.action_ready(module.id,"wire_action",NativeUiContext::authenticated_world,1,0));assert(!ui.dispatch({module.id,"wire_action",NativeUiContext::authenticated_world,1,0,true},true)&&calls==1);
 assert(runtime.enter_world(1,1,100)&&!ui.dispatch({module.id,"local_view",NativeUiContext::authenticated_world,1,0,true},true));assert(activate_native_runtime_ui(ui,runtime,module.id,1,1)&&ui.dispatch({module.id,"local_view",NativeUiContext::authenticated_world,1,1,true},true)&&calls==2);
 runtime.disconnect();assert(!ui.dispatch({module.id,"local_view",NativeUiContext::authenticated_world,1,1,true},true));puts("Native UI single exact runtime module authority, world0/lifecycle and network capability refusal PASS");}
