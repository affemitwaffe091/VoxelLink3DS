#include "native_gameplay_binding.hpp"
#include "legacy_recipe_wire_767.hpp"
namespace mc {
bool NativeGameplayBinding::activate(NativeGameplayFacts& f,World& w,const NativeCompatibilityIdentity& id,std::string_view source,const NativeGameplayAdmission& a,const NativeModuleRegistry& modules){
    retire();
    if(!a.connection||!a.remap_committed||!a.behavior_qualified||!f.receipt_verified()||!f.compatible(id,source)||!f.state_count()||!(modules.world_capabilities(a.connection,a.world)&native_behavior))return false;
    facts_=&f;world_=&w;modules_=&modules;admission_=a;if(f.format()>=4){admission_.mining_tags_match=false;admission_.crafting_rules_match=false;}active_=true;return true;
}
bool NativeGameplayBinding::observe_tags(uint64_t connection,uint64_t world,const NativeFactTagTable& block_tags,const NativeFactTagTable& item_tags){
    if(!active(connection,world))return false;
    const bool match=facts_->matches_tags("minecraft:block",block_tags)&&facts_->matches_tags("minecraft:item",item_tags);
    admission_.mining_tags_match=match;
    if(!match){admission_.crafting_rules_match=false;proven_recipes_.clear();recipe_revision_=0;}
    // Controls already holds the guarded mining callback; it will return
    // unknown until matching tags, and never retain old timing.
    return match;
}
size_t NativeGameplayBinding::observe_recipes(uint64_t connection,uint64_t world,const LegacyRecipeCatalog767& catalog){
    if(!active(connection,world))return 0;
    proven_recipes_.clear();recipe_revision_=0;admission_.crafting_rules_match=false;
    if(!catalog.valid())return 0;
    for(auto& r:catalog.rows())if(r.exact&&facts_->matches_crafting_definition(r.fact))proven_recipes_.push_back(r.fact.id);
    // Catalog rows are sorted by names. No recipe absent from the actual
    // normalized packet may authorize a projected crafting result.
    recipe_revision_=catalog.revision();return proven_recipes_.size();
}
bool NativeGameplayBinding::set_custom_mining_policy(NativeCustomMiningPolicy policy,void* context,uint64_t connection,uint64_t world){
    if(!active(connection,world))return false;
    custom_mining_=policy;custom_mining_context_=context;return true;
}
bool NativeGameplayBinding::advance_world(uint64_t connection,uint64_t world,World& w){
    if(!active_||!facts_||!facts_->receipt_verified()||!modules_||connection!=admission_.connection||world<=admission_.world||!(modules_->world_capabilities(connection,world)&native_behavior))return false;
    world_=&w;admission_.world=world;admission_.mining_tags_match=false;admission_.crafting_rules_match=false;proven_recipes_.clear();recipe_revision_=0;return true;
}
BlockCell NativeGameplayBinding::block(void* p,int32_t x,int32_t y,int32_t z){
    auto* a=static_cast<NativeGameplayBinding*>(p);if(!a||!a->live())return {};
    const bool loaded=a->world_->has_section(section_position(x,y,z));
    return a->facts_->classify(a->world_->block(x,y,z),loaded);
}
size_t NativeGameplayBinding::collision(void* p,uint32_t id,Box* out,size_t cap){
    auto* a=static_cast<NativeGameplayBinding*>(p);if(a&&a->live())return a->facts_->copy_shape(id,false,out,cap);
    if(out&&cap){out[0]={};return 1;}return 0;
}
size_t NativeGameplayBinding::selection(void* p,uint32_t id,Box* out,size_t cap){
    auto* a=static_cast<NativeGameplayBinding*>(p);return a&&a->live()?a->facts_->copy_shape(id,true,out,cap):0;
}
uint32_t NativeGameplayBinding::stack_limit(void* p,uint32_t id){auto* a=static_cast<NativeGameplayBinding*>(p);return a&&a->live()?NativeGameplayFacts::stack_limit_callback(a->facts_,id):0;}
uint32_t NativeGameplayBinding::max_damage(void* p,uint32_t id){auto* a=static_cast<NativeGameplayBinding*>(p);return a&&a->live()?NativeGameplayFacts::max_damage_callback(a->facts_,id):0;}
uint32_t NativeGameplayBinding::mining(void* p,uint32_t state,const ItemStack& item,bool bare,const MovementTuning& t,bool ground,bool eye){
    auto* a=static_cast<NativeGameplayBinding*>(p);if(!a||!a->live()||!a->admission_.mining_tags_match)return 0;
    const auto* fact=a->facts_->state(state);if(!fact)return 0;
    const bool allow=(fact->flags&4)&&a->custom_mining_&&a->custom_mining_(a->custom_mining_context_,state,a->admission_.connection,a->admission_.world);
    return a->facts_->mining_ticks(state,item,bare,t,ground,eye,allow);
}
int NativeGameplayBinding::item_interaction(void* p,uint32_t id){auto* a=static_cast<NativeGameplayBinding*>(p);return a&&a->live()?a->facts_->item_interaction(id):-1;}
int NativeGameplayBinding::block_interaction(void* p,uint32_t id){auto* a=static_cast<NativeGameplayBinding*>(p);return a&&a->live()?a->facts_->block_interaction(id):-1;}
bool NativeGameplayBinding::craft_grid(void* p,const std::array<ItemStack,4>& g,ItemStack r,std::array<ItemStack,4>& out){
    auto* a=static_cast<NativeGameplayBinding*>(p);return a&&a->live()&&(a->admission_.crafting_rules_match||a->recipe_revision_)&&a->facts_->craft_grid_projection(g,r,out,a->admission_.crafting_rules_match?nullptr:&a->proven_recipes_);
}
bool NativeGameplayBinding::craft_table(void* p,const std::array<ItemStack,9>& g,ItemStack r,std::array<ItemStack,9>& out){
    auto* a=static_cast<NativeGameplayBinding*>(p);return a&&a->live()&&(a->admission_.crafting_rules_match||a->recipe_revision_)&&a->facts_->craft_projection(g,3,r,out,a->admission_.crafting_rules_match?nullptr:&a->proven_recipes_);
}
bool NativeGameplayBinding::bind(Gameplay& g,GameplayControls& c,uint64_t connection,uint64_t world){
    if(!active(connection,world))return false;
    // Disable prior-version rule callbacks before installing matching facts.
    // Hardcoded workstation logic is not magically supported by this bridge.
    c.set_bare_hand_mining(nullptr,nullptr,false,false);c.set_tool_mining(nullptr,nullptr,false,false);c.set_dynamic_mining(mining,this,true);
    g.set_stack_limit_query(stack_limit,this);g.set_item_max_damage_query(max_damage,this);
    g.set_interaction_queries(item_interaction,block_interaction,this);
    g.set_item_bare_hand_query(nullptr);g.set_item_fuel_query(nullptr);
    g.set_crafting_rule_query(nullptr);g.set_craft_grid_rule_query(nullptr);g.set_craft_table_rule_query(nullptr);
    g.set_craft_grid_remainder_query(craft_grid,this);g.set_craft_table_remainder_query(craft_table,this);
    return true;
}
}
