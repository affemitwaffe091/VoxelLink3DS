#pragma once
#include "native_compatibility_identity.hpp"
#include <array>
namespace mc {
// Capabilities must be reviewed independently. Downloaded data and generated
// facts are not executable behavior or negotiated network support.
enum NativeCapability:uint32_t {
    native_resources=1u<<0,native_gameplay_facts=1u<<1,native_registry=1u<<2,
    native_network=1u<<3,native_behavior=1u<<4,native_render=1u<<5,native_ui=1u<<6
};
inline constexpr uint32_t native_all_capabilities=(1u<<7)-1;
enum class NativeCompatibilityClass { archive_only,resource_only,partial,native_module,unsupported_required,server_side_compatible };
struct NativeModuleDescriptor {
    std::string id;
    NativeCompatibilityIdentity identity;
    uint32_t implemented=0;
    uint32_t qualified=0; // actual independently qualified subset, never inferred
    std::vector<std::string> dependencies; // explicit compiled-module IDs, not Maven/JAR execution
    NativeModuleDescriptor()=default;
    NativeModuleDescriptor(std::string name,NativeCompatibilityIdentity identity_in,uint32_t implemented_in,uint32_t qualified_in,std::vector<std::string> deps={}):
        id(std::move(name)),identity(std::move(identity_in)),implemented(implemented_in),qualified(qualified_in),dependencies(std::move(deps)){}
    bool valid()const{
        if(!native_fabric_module_id(id)||!identity.valid()||!implemented||(implemented&~native_all_capabilities)||(qualified&~implemented))return false;
        bool owns=false;for(const auto& a:identity.artifacts)if(a.mod_id==id)owns=true;
        if(!owns||dependencies.size()>=native_fabric_module_cap)return false;
        for(size_t i=0;i<dependencies.size();++i){
            if(!native_fabric_module_id(dependencies[i])||dependencies[i]==id||(i&&dependencies[i-1]>=dependencies[i]))return false;
            bool exists=false;for(const auto& a:identity.artifacts)if(a.mod_id==dependencies[i])exists=true;if(!exists)return false;
        }
        return true;
    }
};
struct NativeModuleEvidence {
    std::string id;
    uint32_t verified_data=0,required=0;
    bool archive_verified=false,server_requirement_known=false,client_required=false,server_vanilla_compatible=false;
};
inline NativeCompatibilityClass classify_native_module(const NativeModuleEvidence& e,const NativeCompatibilityIdentity& actual,const NativeModuleDescriptor* module){
    if(e.server_requirement_known&&!e.client_required&&e.server_vanilla_compatible)return NativeCompatibilityClass::server_side_compatible;
    const auto data=e.verified_data&(native_resources|native_gameplay_facts);
    const bool match=e.archive_verified&&module&&module->valid()&&module->id==e.id&&module->identity==actual;
    const uint32_t supported=data|(match?module->qualified:0u);
    if(e.server_requirement_known&&e.client_required){
        if(!e.required||(e.required&~native_all_capabilities)||(supported&e.required)!=e.required||!match)return NativeCompatibilityClass::unsupported_required;
        return NativeCompatibilityClass::native_module;
    }
    if(match||(data&native_gameplay_facts))return NativeCompatibilityClass::partial;
    if(data&native_resources)return NativeCompatibilityClass::resource_only;
    return NativeCompatibilityClass::archive_only;
}
// Runtime lifecycle hooks are compiled-in, owner-thread only. Each module
// receives bounded explicit budget and exact connection/world generation.
// World zero is a legitimate first world. No arbitrary JAR code is loaded.
struct NativeModuleContext {uint64_t connection=0,world=0;uint32_t work_budget=0;};
struct NativeModuleHooks {
    void* user=nullptr;
    bool(*configure)(void*,const NativeModuleContext&)=nullptr;
    void(*world_enter)(void*,const NativeModuleContext&)=nullptr;
    void(*world_leave)(void*,const NativeModuleContext&)=nullptr;
    void(*tick)(void*,const NativeModuleContext&)=nullptr;
    void(*disconnect)(void*,const NativeModuleContext&)=nullptr;
};
class NativeModuleRegistry {
    struct Entry {NativeModuleDescriptor descriptor{};NativeModuleHooks hooks{};bool active=false;};
    std::array<Entry,native_fabric_module_cap> entries_{};
    std::array<size_t,native_fabric_module_cap> activation_order_{};
    size_t count_=0,active_count_=0;uint64_t connection_=0,world_=0;bool world_active_=false,world_seen_=false;
public:
    NativeModuleRegistry()=default;
    NativeModuleRegistry(const NativeModuleRegistry&)=delete;
    NativeModuleRegistry& operator=(const NativeModuleRegistry&)=delete;
    // Hook-owned context must outlive the registry; explicit session retirement is preferred.
    ~NativeModuleRegistry(){disconnect();}
    bool matches_active_identity(uint64_t connection,const NativeCompatibilityIdentity& identity)const{
        if(!connection_||connection!=connection_||!active_count_||!identity.valid())return false;
        size_t active=0;for(size_t i=0;i<count_;++i)if(entries_[i].active){if(!(entries_[i].descriptor.identity==identity))return false;++active;}
        return active==active_count_;
    }
    uint32_t active_capabilities(uint64_t connection)const{
        if(!connection_||connection!=connection_)return 0;
        uint32_t mask=0;for(size_t i=0;i<count_;++i)if(entries_[i].active)mask|=entries_[i].descriptor.qualified;return mask;
    }
    uint32_t module_capabilities(uint64_t connection,std::string_view id)const{
        if(!connection_||connection!=connection_)return 0;
        for(size_t i=0;i<count_;++i)if(entries_[i].active&&entries_[i].descriptor.id==id)return entries_[i].descriptor.qualified;
        return 0;
    }
    bool active_world(uint64_t connection,uint64_t world)const{return world_active_&&connection_&&connection==connection_&&world==world_;}
    uint32_t world_capabilities(uint64_t connection,uint64_t world)const{return active_world(connection,world)?active_capabilities(connection):0;}
    bool active_module(std::string_view id,uint64_t connection,uint64_t world,uint32_t capability)const{
        return active_world(connection,world)&&capability&&!(capability&~native_all_capabilities)&&
            (module_capabilities(connection,id)&capability)==capability;
    }
    bool add_compiled(const NativeModuleDescriptor& d,NativeModuleHooks hooks){
        if(connection_||count_>=entries_.size()||!d.valid()||!hooks.configure||!hooks.disconnect)return false;
        for(size_t i=0;i<count_;++i)if(entries_[i].descriptor.id==d.id)return false;
        entries_[count_++]={d,hooks,false};return true;
    }
    bool configure(const NativeFabricProfile& profile,const NativeCompatibilityIdentity& identity,uint64_t connection,uint32_t budget){
        if(connection_||!connection||!budget||budget>4096||!identity.matches_profile(profile)||profile.modules.empty())return false;
        std::array<bool,native_fabric_module_cap> selected{},ordered{};
        for(const auto& id:profile.modules){
            bool found=false;for(size_t i=0;i<count_;++i){const auto& d=entries_[i].descriptor;if(d.id==id&&d.identity==identity&&d.qualified==d.implemented){found=true;selected[i]=true;}}
            if(!found)return false;
        }
        // Small bounded topological order; absent selected dependency or cycle
        // is a hard refusal, not implicit activation or arbitrary fallback.
        size_t ready=0;
        while(ready<profile.modules.size()){
            bool progress=false;
            for(size_t i=0;i<count_;++i){
                if(!selected[i]||ordered[i])continue;
                bool dependencies_ready=true;
                for(const auto& dep:entries_[i].descriptor.dependencies){
                    bool matched=false;
                    for(size_t k=0;k<count_;++k)if(entries_[k].descriptor.id==dep&&selected[k]&&ordered[k])matched=true;
                    if(!matched){dependencies_ready=false;break;}
                }
                if(dependencies_ready){activation_order_[ready++]=i;ordered[i]=true;progress=true;}
            }
            if(!progress)return false;
        }
        if(budget<ready)return false;
        connection_=connection;active_count_=ready;
        NativeModuleContext ctx{connection_,0,uint32_t(budget/active_count_)};
        for(size_t i=0;i<active_count_;++i){
            auto& e=entries_[activation_order_[i]];e.active=true;
            if(!e.hooks.configure(e.hooks.user,ctx)){disconnect();return false;}
        }
        return true;
    }
    bool enter_world(uint64_t connection,uint64_t world,uint32_t budget){
        if(!connection_||connection!=connection_||!budget||budget>4096||budget<active_count_||(world_seen_&&world<=world_))return false;
        if(world_active_)leave_world();
        world_=world;world_active_=world_seen_=true;
        NativeModuleContext ctx{connection_,world_,uint32_t(budget/active_count_)};
        for(size_t i=0;i<active_count_;++i){auto& e=entries_[activation_order_[i]];if(e.active&&e.hooks.world_enter)e.hooks.world_enter(e.hooks.user,ctx);}
        return true;
    }
    bool tick(uint64_t connection,uint64_t world,uint32_t budget){
        if(!world_active_||connection!=connection_||world!=world_||!budget||budget>4096||budget<active_count_)return false;
        NativeModuleContext ctx{connection_,world_,uint32_t(budget/active_count_)};
        for(size_t i=0;i<active_count_;++i){auto& e=entries_[activation_order_[i]];if(e.active&&e.hooks.tick)e.hooks.tick(e.hooks.user,ctx);}
        return true;
    }
    void leave_world(){
        if(!world_active_)return;
        NativeModuleContext ctx{connection_,world_,0};
        for(size_t i=active_count_;i>0;--i){auto& e=entries_[activation_order_[i-1]];if(e.active&&e.hooks.world_leave)e.hooks.world_leave(e.hooks.user,ctx);}
        world_active_=false;
    }
    void disconnect(){
        leave_world();NativeModuleContext ctx{connection_,world_,0};
        for(size_t i=active_count_;i>0;--i){auto& e=entries_[activation_order_[i-1]];if(e.active){e.hooks.disconnect(e.hooks.user,ctx);e.active=false;}}
        connection_=world_=0;world_seen_=false;active_count_=0;
    }
};
}
