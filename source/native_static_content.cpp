#include "native_static_content.hpp"
#include "mods.hpp"
#include <algorithm>
namespace mc {
namespace {
bool owned(std::string_view ns,std::string_view id){return valid_mod_id(id)&&id.size()>ns.size()+1&&id.substr(0,ns.size())==ns&&id[ns.size()]==':';}
bool unique_sorted(std::vector<uint32_t>& ids){std::sort(ids.begin(),ids.end());return std::adjacent_find(ids.begin(),ids.end())==ids.end();}
}
void NativeStaticContentModule::clear(){
    facts_=nullptr;identity_={};source_.clear();states_.clear();items_.clear();custom_mining_states_.clear();connection_=world_=0;prepared_=world_active_=false;
}
bool NativeStaticContentModule::prepare(const NativeStaticContentContract& c,NativeGameplayFacts& f,const NativeCompatibilityIdentity& id,std::string_view source){
    if(connection_)return false;
    clear();
    if(!native_fabric_module_id(c.module_id)||!native_fabric_module_id(c.name_space)||!f.receipt_verified()||f.format()<3||!f.compatible(id,source)||
       c.blocks.empty()||c.blocks.size()>64||c.items.empty()||c.items.size()>128||c.recipes.size()>256)return false;
    bool artifact=false;for(auto& a:id.artifacts)if(a.mod_id==c.module_id)artifact=true;if(!artifact)return false;
    std::vector<uint32_t> expected_blocks,expected_items,expected_states,custom_mining,actual;
    for(auto& d:c.blocks){
        uint32_t local=0;if(!owned(c.name_space,d.identifier)||!d.expected_states||d.expected_states>4096||d.interaction<0||d.interaction>1||(d.server_authoritative_custom&&d.interaction!=1)||(d.static_mining&&!d.server_authoritative_custom)||!f.entry("minecraft:block",d.identifier,local))return false;
        auto* b=f.block(local);if(!b||b->states.size()!=d.expected_states)return false;expected_blocks.push_back(local);
        for(auto& s:b->states){
            // Exact shapes and fluid facts, not guessed from a visual JSON.
            const auto* env=f.environment(s.id);
            if(((s.flags&4)&&!d.server_authoritative_custom)||!(s.flags&2)||s.hardness< -1||!f.shape(s.id,false)||!f.shape(s.id,true)||!env||env->water<0||env->lava<0||env->interaction!=d.interaction)return false;
            if(s.flags&4){
                // A custom interaction is still server-authoritative. The
                // compiled contract can opt into ordinary mining only when
                // this exact class/state has complete static witness data.
                if(d.static_mining){if(s.hardness<=0||!f.mining(s.id,0))return false;custom_mining.push_back(s.id);}
            }
            expected_states.push_back(s.id);if(expected_states.size()>16384)return false;
        }
    }
    for(auto& d:c.items){
        uint32_t local=0;if(!owned(c.name_space,d.identifier)||!d.max_stack||d.max_stack>99||d.interaction<0||d.interaction>3||!f.entry("minecraft:item",d.identifier,local))return false;
        auto* i=f.item(local);if(!i||i->custom||i->max_stack!=d.max_stack||i->max_damage!=d.max_damage||f.item_interaction(local)!=d.interaction)return false;
        expected_items.push_back(local);
    }
    // A reference cannot silently omit additional content in its namespace.
    if(!unique_sorted(expected_blocks)||!unique_sorted(expected_items)||!unique_sorted(expected_states)||!unique_sorted(custom_mining)||
       !f.namespace_entries("minecraft:block",c.name_space,actual)||actual!=expected_blocks||
       !f.namespace_entries("minecraft:item",c.name_space,actual)||actual!=expected_items||
       !f.namespace_entries("minecraft:entity_type",c.name_space,actual)||!actual.empty())return false;
    std::vector<std::string> wanted=c.recipes,observed;
    std::sort(wanted.begin(),wanted.end());if(std::adjacent_find(wanted.begin(),wanted.end())!=wanted.end())return false;
    for(auto& r:f.recipes())if(owned(c.name_space,r.id)){
        if(r.category||r.kind>1||(r.kind==0?r.serializer!="minecraft:crafting_shaped":r.serializer!="minecraft:crafting_shapeless"))return false;
        observed.push_back(r.id);
    }
    if(wanted!=observed)return false;
    facts_=&f;identity_=id;source_=source;states_=std::move(expected_states);items_=std::move(expected_items);custom_mining_states_=std::move(custom_mining);prepared_=true;return true;
}
bool NativeStaticContentModule::configure(const NativeModuleContext& ctx){
    if(connection_||!prepared_||!ctx.connection||!ctx.work_budget||!facts_||!facts_->receipt_verified()||!facts_->compatible(identity_,source_))return false;
    connection_=ctx.connection;world_=0;world_active_=false;return true;
}
void NativeStaticContentModule::enter(const NativeModuleContext& ctx){if(connection_&&ctx.connection==connection_&&ctx.work_budget){world_=ctx.world;world_active_=true;}}
void NativeStaticContentModule::leave(const NativeModuleContext& ctx){if(ctx.connection==connection_&&ctx.world==world_)world_active_=false;}
void NativeStaticContentModule::disconnect(const NativeModuleContext& ctx){if(ctx.connection==connection_){connection_=world_=0;world_active_=false;}}
NativeModuleHooks NativeStaticContentModule::hooks(){
    NativeModuleHooks h{};h.user=this;
    h.configure=[](void* p,const NativeModuleContext& c){return static_cast<NativeStaticContentModule*>(p)->configure(c);};
    h.world_enter=[](void* p,const NativeModuleContext& c){static_cast<NativeStaticContentModule*>(p)->enter(c);};
    h.world_leave=[](void* p,const NativeModuleContext& c){static_cast<NativeStaticContentModule*>(p)->leave(c);};
    h.disconnect=[](void* p,const NativeModuleContext& c){static_cast<NativeStaticContentModule*>(p)->disconnect(c);};
    return h;
}
bool NativeStaticContentModule::ready(uint64_t connection,uint64_t world)const{return prepared_&&facts_&&facts_->receipt_verified()&&facts_->compatible(identity_,source_)&&connection_&&connection==connection_&&world_active_&&world==world_;}
bool NativeStaticContentModule::supports_state(uint32_t id)const{return prepared_&&facts_&&facts_->receipt_verified()&&facts_->compatible(identity_,source_)&&std::binary_search(states_.begin(),states_.end(),id);}
bool NativeStaticContentModule::supports_item(uint32_t id)const{return prepared_&&facts_&&facts_->receipt_verified()&&facts_->compatible(identity_,source_)&&std::binary_search(items_.begin(),items_.end(),id);}
bool NativeStaticContentModule::custom_mining(uint32_t state,uint64_t c,uint64_t world)const{return ready(c,world)&&std::binary_search(custom_mining_states_.begin(),custom_mining_states_.end(),state);}
bool NativeStaticContentModule::custom_mining_callback(void* p,uint32_t state,uint64_t c,uint64_t world){return p&&static_cast<NativeStaticContentModule*>(p)->custom_mining(state,c,world);}
bool NativeStaticContentModule::request_use(Gameplay& g,const WorldQuery& w,int hand,uint64_t c,uint64_t world)const{
    if(!ready(c,world)||!g.ready()||g.dead()||g.container_id()>0||(hand!=0&&hand!=1))return false;
    auto hit=g.target(w);if(!hit.hit||!supports_state(hit.state))return false;
    return g.use_block(hit,hand);
}
}
