#pragma once
#include "native_gameplay_facts.hpp"
#include "gameplay_controls.hpp"
#include "world.hpp"
#include "native_module_registry.hpp"
namespace mc {
class LegacyRecipeCatalog767;
// Owner-thread, generation-scoped bridge from REMAPPED native world states
// to independently verified reference facts. No wire IDs are accepted here.
// An unavailable fact, invalid receipt or stale generation is a barrier,
// never a fabricated air/block/item. Existing vanilla mode stays separate.
using NativeCustomMiningPolicy=bool(*)(void*,uint32_t,uint64_t connection,uint64_t world);
struct NativeGameplayAdmission {
    uint64_t connection=0,world=0; // world0 is legitimate
    bool remap_committed=false,behavior_qualified=false;
    // Exact server tag/recipe identity must be independently established.
    // Unknown server datapacks cannot enable speculative tool/crafting outcomes.
    bool mining_tags_match=false,crafting_rules_match=false;
};
class NativeGameplayBinding {
    NativeGameplayFacts* facts_=nullptr;
    World* world_=nullptr;const NativeModuleRegistry* modules_=nullptr;
    NativeGameplayAdmission admission_{};
    bool active_=false;
    NativeCustomMiningPolicy custom_mining_=nullptr;void* custom_mining_context_=nullptr;
    std::vector<std::string> proven_recipes_;uint64_t recipe_revision_=0;
    bool live()const{return active_&&facts_&&facts_->receipt_verified()&&world_&&modules_&&(modules_->world_capabilities(admission_.connection,admission_.world)&native_behavior);}
    static BlockCell block(void*,int32_t,int32_t,int32_t);
    static size_t collision(void*,uint32_t,Box*,size_t);
    static size_t selection(void*,uint32_t,Box*,size_t);
    static uint32_t stack_limit(void*,uint32_t);
    static uint32_t max_damage(void*,uint32_t);
    static uint32_t mining(void*,uint32_t,const ItemStack&,bool,const MovementTuning&,bool,bool);
    static int item_interaction(void*,uint32_t);
    static int block_interaction(void*,uint32_t);
    static bool craft_grid(void*,const std::array<ItemStack,4>&,ItemStack,std::array<ItemStack,4>&);
    static bool craft_table(void*,const std::array<ItemStack,9>&,ItemStack,std::array<ItemStack,9>&);
public:
    bool activate(NativeGameplayFacts&,World&,const NativeCompatibilityIdentity&,std::string_view expected_source,const NativeGameplayAdmission&,const NativeModuleRegistry&);
    // Live server registries must already be remapped to this selected
    // native instance. Updates invalidate old matched determinations.
    bool observe_tags(uint64_t connection,uint64_t world,const NativeFactTagTable& block_tags,const NativeFactTagTable& item_tags);
    size_t observe_recipes(uint64_t connection,uint64_t world,const LegacyRecipeCatalog767& actual);
    bool set_custom_mining_policy(NativeCustomMiningPolicy,void* context,uint64_t connection,uint64_t world);
    bool advance_world(uint64_t connection,uint64_t world,World&);
    bool active(uint64_t connection,uint64_t world)const{return live()&&admission_.connection==connection&&admission_.world==world;}
    void retire(){active_=false;facts_=nullptr;world_=nullptr;modules_=nullptr;admission_={};proven_recipes_.clear();recipe_revision_=0;custom_mining_=nullptr;custom_mining_context_=nullptr;}
    WorldQuery query(){return {this,block,collision,selection};}
    // Binding owns no gameplay/world objects and must outlive registered
    // callbacks. On disconnect retire first, then ordinary Gameplay reset;
    // stale calls fail closed rather than use old state.
    bool bind(Gameplay&,GameplayControls&,uint64_t connection,uint64_t world);
};
}
