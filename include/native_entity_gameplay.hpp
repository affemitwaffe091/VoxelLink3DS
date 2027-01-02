#pragma once
#include "native_gameplay_facts.hpp"
#include "native_module_registry.hpp"
#include <vector>
namespace mc {
// Actual normalized spawn/metadata/attributes for the current connection,
// supplied by the version-specific network owner. Defaults never masquerade
// as observed custom pose, variant, scale or gameplay attributes.
struct NativeEntityObservation {
    uint64_t connection=0,world=0;
    int32_t entity=-1;
    uint32_t type=0;
    bool spawn_known=false,metadata_reliable=false,static_shape_confirmed=false;
    bool pose_known=false,scale_known=false;
    uint32_t pose=0;
    double scale=1;
};
struct NativeEntityObservationSource {
    void* context=nullptr;
    bool (*observe)(void*,const EntityState&,NativeEntityObservation&)=nullptr;
    bool (*attribute)(void*,int32_t,uint32_t,double&)=nullptr; // stable native ID, actual effective value
    bool (*scalar)(void*,int32_t,uint8_t,uint32_t,int64_t&)=nullptr; // actual exact serializer + index
};
struct NativeEntityRuleContext {
    const NativeGameplayFacts* facts=nullptr;
    const NativeEntityFact* type=nullptr;
    const EntityState* entity=nullptr;
    NativeEntityObservation observed{};
    NativeEntityObservationSource source{};
    bool attribute(std::string_view canonical,double& out)const;
    bool scalar(uint8_t index,uint32_t serializer,int64_t& out)const;
};
using NativeDynamicEntityBounds=bool(*)(void*,const NativeEntityRuleContext&,Box&);
class NativeEntityGameplay {
    struct Rule {std::string module,type;void* context=nullptr;NativeDynamicEntityBounds resolve=nullptr;uint32_t local=0;bool active=false;};
    std::vector<Rule> rules_;
    NativeGameplayFacts* facts_=nullptr;
    NativeCompatibilityIdentity identity_{};std::string source_sha_;
    const NativeModuleRegistry* modules_=nullptr;
    NativeEntityObservationSource source_{};
    uint64_t connection_=0,world_=0;
    EntityBoundsResolver vanilla_=nullptr;void* vanilla_context_=nullptr;
public:
    // Only compiled native handlers register, before actual configuration.
    // Unknown downloaded custom types cannot install a callback.
    bool add_compiled(std::string_view module,std::string_view canonical_type,NativeDynamicEntityBounds,void* context=nullptr);
    bool activate(NativeGameplayFacts&,const NativeCompatibilityIdentity&,std::string_view source,const NativeModuleRegistry&,NativeEntityObservationSource,uint64_t connection,uint64_t world);
    bool advance_world(uint64_t connection,uint64_t world);
    void retire(){facts_=nullptr;identity_={};source_sha_.clear();modules_=nullptr;source_={};connection_=world_=0;vanilla_=nullptr;vanilla_context_=nullptr;for(auto& r:rules_)r.active=false;}
    void set_verified_vanilla_fallback(EntityBoundsResolver cb,void* context){vanilla_=cb;vanilla_context_=context;}
    bool resolve(const EntityState&,Box&)const;
    static bool bounds_callback(void*,const EntityState&,Box&);
};
}
