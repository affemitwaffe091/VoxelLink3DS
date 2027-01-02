#include "native_extension_key_routing.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
namespace {bool authority(void* ptr,const NativeUiEvent&e,bool){return *static_cast<bool*>(ptr)&&e.connection==7&&e.world==0;}bool dispatch(void* p,const NativeUiEvent&e){*static_cast<int*>(p)+=e.pressed?1:10;return true;}}
int main(){NativeUiRegistry registry;bool ready=true;int calls=0;NativeUiModule module{"example_native","Native","Compiled",NativeUiSupport::native_ready,{{"hold","Hold","Actual",NativeUiActionKind::hold,NativeUiContext::authenticated_world,{}}}};assert(registry.register_module(module,dispatch,&calls,nullptr,authority,&ready)&&registry.activate(module.id,7,0,true));
 static NativeExtensionKeyRouting router;const std::vector<NativeUiBinding> bindings{{module.id,"hold",4},{"missing","unused",5}};using D=ExtensionKeyDisposition;
 assert(router.route(registry,bindings,{4,true,0},false,true,7,0)==D::ignored);
 assert(router.route(registry,bindings,{4,true,0},true,true,7,0)==D::native_dispatched&&calls==1);
 assert(router.route(registry,bindings,{4,true,0},true,true,7,0)==D::native_claimed&&calls==1);
 assert(router.route(registry,{}, {4,false,0},true,true,7,0)==D::native_dispatched&&calls==11);
 assert(router.route(registry,bindings,{5,true,0},true,true,7,0)==D::native_claimed);
 assert(router.route(registry,{}, {5,false,0},true,true,7,0)==D::native_claimed);
 assert(router.route(registry,bindings,{6,true,0},true,true,7,0)==D::local_script);
 assert(router.route(registry,{{module.id,"hold",6}},{6,false,0},true,true,7,0)==D::local_script);
 assert(router.route(registry,bindings,{6,false,0},true,true,7,0)==D::ignored);
 assert(router.route(registry,bindings,{4,true,0},true,true,7,0)==D::native_dispatched);ready=false;
 assert(router.route(registry,bindings,{4,false,0},true,true,7,1)==D::native_claimed&&calls==12);
 ready=true;assert(router.route(registry,bindings,{4,true,0},true,true,7,0)==D::native_dispatched);router.focus_lost(registry);assert(calls==23);
 router.disconnected();assert(router.route(registry,bindings,{4,false,0},true,true,7,0)==D::ignored);
 puts("Native extension key claim, explicit dispatch, no duplicate Lua fallback, stale release, local down/up pairing PASS");}
