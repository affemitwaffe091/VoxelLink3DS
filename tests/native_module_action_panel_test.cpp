#include "native_module_action_panel.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool authority(void*,const NativeUiEvent& event,bool){return event.connection!=0;}
struct Result{int count=0;size_t choice=99;};
static bool send(void* p,const NativeUiEvent& e){auto& r=*static_cast<Result*>(p);r.count+=e.pressed?1:10;r.choice=e.choice;return true;}
int main(){NativeUiRegistry registry;Result result;NativeUiModule m{"native_example","Native Example","Compiled actual",NativeUiSupport::partial,{{"hold","Hold","Actual",NativeUiActionKind::hold,NativeUiContext::authenticated_world,{}},{"mode","Mode","Actual",NativeUiActionKind::choice,NativeUiContext::authenticated_world,{"One","Two"}},{"missing","Missing","Unsupported",NativeUiActionKind::press,NativeUiContext::authenticated_world,{},false}}};assert(registry.register_module(m,send,&result,nullptr,authority,nullptr)&&registry.activate(m.id,2,0,true));
 NativeModuleActionPanel panel;std::vector<NativeUiObservedAction> v{{"hold","Ready",true,false,false,0},{"mode","Observed",true,true,false,0},{"missing","Unavailable",true,false,false,0}};assert(panel.open(registry,m.id,NativeUiContext::authenticated_world,2,0,v));
 assert(!panel.input(registry,NativeActionPanelKey::accept,true));assert(panel.touch(registry,240,225,true,false)&&panel.holding&&!panel.input(registry,NativeActionPanelKey::press,true));panel.touch(registry,0,0,false,true);assert(result.count==11);
 assert(panel.touch(registry,100,75,true,false)&&result.count==11);assert(panel.touch(registry,240,225,true,false)&&panel.choosing&&result.count==11);panel.touch(registry,100,75,true,false);assert(!panel.input(registry,NativeActionPanelKey::accept,false)&&panel.input(registry,NativeActionPanelKey::accept,true)&&result.choice==1&&result.count==12);
 panel.input(registry,NativeActionPanelKey::down,true);assert(!panel.input(registry,NativeActionPanelKey::accept,true));registry.disconnect();assert(!panel.input(registry,NativeActionPanelKey::accept,true)&&!panel.visible);puts("Native module action panel actual state, held edges, explicit choice and unsupported partial actions PASS");}
