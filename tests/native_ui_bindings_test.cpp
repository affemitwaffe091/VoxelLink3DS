#include "native_ui_bindings.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool authority(void*,const NativeUiEvent& event,bool){return event.connection!=0;}
static bool dispatch(void* data,const NativeUiEvent& e){auto* n=static_cast<int*>(data);*n+=e.pressed?1:10;return true;}
int main(){NativeUiRegistry registry;int calls=0;NativeUiModule module{"example_native","Native","Compiled",NativeUiSupport::native_ready,{{"hold","Hold","Actual",NativeUiActionKind::hold,NativeUiContext::authenticated_world,{}},{"mode","Mode","Actual",NativeUiActionKind::choice,NativeUiContext::authenticated_world,{"One"}}}};assert(registry.register_module(module,dispatch,&calls,nullptr,authority,nullptr)&&registry.activate(module.id,7,0,true));
 NativeUiBindingEditor edit;assert(edit.assign(module,"hold",4)&&!edit.assign(registry,module.id,"mode",5));
 assert(validate_native_ui_binding_changes({},edit.draft,{module})&&!validate_native_ui_binding_changes({},edit.draft,{}));
 assert(validate_native_ui_binding_changes(edit.draft,edit.draft,{})&&validate_native_ui_binding_changes(edit.draft,{},{}));
 auto changed=edit.draft;changed[0].hid_usage=6;assert(!validate_native_ui_binding_changes(edit.draft,changed,{}));
 const auto bytes=serialize_native_ui_bindings(edit.draft);std::vector<NativeUiBinding> parsed;assert(!bytes.empty()&&parse_native_ui_bindings(bytes,parsed)&&parsed.size()==1&&parsed[0].hid_usage==4);
 assert(!parse_native_ui_bindings("VLNUI1 1\n../x action 4\nEND\n",parsed)&&parsed[0].module==module.id);
 NativeUiKeyRouter router;assert(!router.edge(registry,parsed,4,true,false,NativeUiContext::authenticated_world,7,0));assert(router.edge(registry,parsed,4,true,true,NativeUiContext::authenticated_world,7,0));assert(!router.edge(registry,parsed,4,true,true,NativeUiContext::authenticated_world,7,0));
 assert(edit.assign(registry,module.id,"hold",5));assert(router.edge(registry,edit.draft,4,false,true,NativeUiContext::authenticated_world,7,0)&&calls==11);
 assert(router.edge(registry,edit.draft,5,true,true,NativeUiContext::authenticated_world,7,0));router.focus_lost(registry);assert(calls==22);
 assert(router.edge(registry,edit.draft,5,true,true,NativeUiContext::authenticated_world,7,0));registry.disconnect();router.disconnected();assert(calls==23&&!router.edge(registry,edit.draft,5,false,true,NativeUiContext::authenticated_world,7,0));
 puts("Native extension bindings durable exact IDs, explicit keyboard edges, held release and disconnect cleanup PASS");}
