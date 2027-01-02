#include "native_module_registry.hpp"
#include <cassert>
using namespace mc;
struct Witness {int config=0,enter=0,tick=0,leave=0,stop=0;bool ok=true;};
int main(){
    NativeArtifactIdentity a{"alpha","1",100,std::string(40,'a'),std::string(128,'b')},b{"beta","2",100,std::string(40,'c'),std::string(128,'d')};
    NativeCompatibilityIdentity identity{"1.21.1","0.16","0.1",767,{a,b}};
    NativeModuleDescriptor one{"alpha",identity,native_network|native_behavior,native_network|native_behavior},two{"beta",identity,native_ui,native_ui};
    NativeModuleEvidence e{"alpha",native_resources,native_network|native_behavior,true,true,true,false};
    assert(classify_native_module(e,identity,&one)==NativeCompatibilityClass::native_module);
    auto stale=identity;stale.artifacts[1].version="3";
    assert(classify_native_module(e,stale,&one)==NativeCompatibilityClass::unsupported_required);
    e.server_requirement_known=false;assert(classify_native_module(e,identity,nullptr)==NativeCompatibilityClass::resource_only);
    e.verified_data=0;assert(classify_native_module(e,identity,nullptr)==NativeCompatibilityClass::archive_only);
    Witness w1,w2;auto hooks=[](Witness& w){return NativeModuleHooks{&w,
       [](void* p,const NativeModuleContext&){auto& w=*static_cast<Witness*>(p);++w.config;return w.ok;},
       [](void* p,const NativeModuleContext&){++static_cast<Witness*>(p)->enter;},
       [](void* p,const NativeModuleContext&){++static_cast<Witness*>(p)->leave;},
       [](void* p,const NativeModuleContext&){++static_cast<Witness*>(p)->tick;},
       [](void* p,const NativeModuleContext&){++static_cast<Witness*>(p)->stop;}};};
    NativeModuleRegistry r;assert(r.add_compiled(one,hooks(w1))&&r.add_compiled(two,hooks(w2))&&!r.add_compiled(two,hooks(w2)));
    NativeFabricProfile profile{true,"1.21.1","0.16","0.1",{"alpha","beta"}};
    assert(!r.configure(profile,stale,7,100));w2.ok=false;assert(!r.configure(profile,identity,7,100)&&w1.stop==1&&w2.stop==1);
    w2.ok=true;assert(r.configure(profile,identity,8,100));assert(r.matches_active_identity(8,identity)&&!r.matches_active_identity(8,stale)&&!r.matches_active_identity(7,identity));assert(r.active_capabilities(8)==(native_network|native_behavior|native_ui)&&r.module_capabilities(8,"alpha")==(native_network|native_behavior)&&!r.active_capabilities(7));assert(!r.active_module("beta",8,0,native_ui));assert(r.enter_world(8,0,100)&&r.tick(8,0,100)&&!r.tick(7,0,100));assert(r.active_world(8,0)&&r.world_capabilities(8,0)==(native_behavior|native_network|native_ui)&&r.active_module("beta",8,0,native_ui)&&!r.active_module("beta",8,0,native_network)&&!r.active_module("beta",8,1,native_ui));
    assert(r.enter_world(8,1,100)&&w1.leave==1&&!r.tick(8,0,100)&&!r.active_world(8,0)&&!r.world_capabilities(8,0));r.disconnect();assert(!r.matches_active_identity(8,identity)&&!r.active_capabilities(8)&&w1.stop==2&&w1.leave==2&&!r.tick(8,1,100));
    one.dependencies={"beta"};std::vector<int> order;
    struct OrderWitness {std::vector<int>* events;int id;};
    OrderWitness oa{&order,1},ob{&order,2};
    auto ordered_hooks=[](OrderWitness& w){return NativeModuleHooks{&w,
        [](void* p,const NativeModuleContext&){auto& w=*static_cast<OrderWitness*>(p);w.events->push_back(w.id);return true;},nullptr,nullptr,nullptr,
        [](void* p,const NativeModuleContext&){auto& w=*static_cast<OrderWitness*>(p);w.events->push_back(-w.id);}};};
    NativeModuleRegistry dependency_registry;
    assert(dependency_registry.add_compiled(one,ordered_hooks(oa))&&dependency_registry.add_compiled(two,ordered_hooks(ob)));
    profile.modules={"alpha"};assert(!dependency_registry.configure(profile,identity,9,100));profile.modules={"alpha","beta"};
    assert(dependency_registry.configure(profile,identity,9,100));dependency_registry.disconnect();assert((order==std::vector<int>{2,1,-1,-2}));
    two.dependencies={"alpha"};NativeModuleRegistry cyclic;
    assert(cyclic.add_compiled(one,hooks(w1))&&cyclic.add_compiled(two,hooks(w2))&&!cyclic.configure(profile,identity,10,100));
}
