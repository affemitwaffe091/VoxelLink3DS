#pragma once
#include "mod_actor_presentation.hpp"
#include "native_entity_gameplay.hpp"
namespace mc {
// A compiled module selects only one of its own audited model keys, and
// explicit known clip/time/weights. No resource path or expression from a
// wire packet can instantiate a model or execute code.
struct NativeActorAttachmentSelection {size_t model=0;std::string bone,locator;float scale=1;std::vector<ModActorAnimationObservation> animations;};
struct NativeActorSelection {
 size_t model=0;bool visible=false;float scale_multiplier=1;
 std::vector<ModActorAnimationObservation> animations;std::vector<NativeActorAttachmentSelection> attachments;
};
using NativeActorSelector=bool(*)(void*,const NativeEntityRuleContext&,NativeActorSelection&);
class NativeEntityVisualRegistry {
 struct Rule {std::string module,type;std::vector<ModSkeletalAssetKey> keys;NativeActorSelector select=nullptr;void* context=nullptr;uint32_t local=0;bool active=false;};
 std::vector<Rule> rules_;
 const NativeGameplayFacts* facts_=nullptr;const NativeModuleRegistry* modules_=nullptr;
 NativeCompatibilityIdentity identity_{};std::string digest_;NativeEntityObservationSource source_{};
 uint64_t connection_=0,world_=0,asset_epoch_=0;
public:
 bool add_compiled(std::string_view module,std::string_view canonical_type,std::vector<ModSkeletalAssetKey>,NativeActorSelector,void* context=nullptr);
 // Exact audit-time list for a module artifact. All keys bound to the selected
 // manifest and verified archive, even before a server connection exists.
 bool required_assets(std::string_view module,const NativeCompatibilityIdentity&,std::string_view source_digest,std::vector<ModSkeletalAssetKey>&)const;
 bool activate(const NativeGameplayFacts&,const NativeCompatibilityIdentity&,std::string_view digest,const NativeModuleRegistry&,NativeEntityObservationSource,uint64_t connection,uint64_t world,uint64_t asset_epoch);
 bool advance_world(uint64_t connection,uint64_t world);
 void retire();
 // Only actual active-world entities and observed typed metadata. Key pointers
 // remain valid until registry destruction; consume observations immediately.
 bool collect(const std::vector<EntityState>&,std::vector<ModActorVisualObservation>&)const;
};
}
