#include "native_entity_gameplay.hpp"
#include "mods.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
bool bounded(const Box& b){
    return std::isfinite(b.min_x)&&std::isfinite(b.min_y)&&std::isfinite(b.min_z)&&std::isfinite(b.max_x)&&std::isfinite(b.max_y)&&std::isfinite(b.max_z)&&
       b.min_x>=-64&&b.min_y>=-64&&b.min_z>=-64&&b.max_x<=64&&b.max_y<=64&&b.max_z<=64&&b.min_x<b.max_x&&b.min_y<b.max_y&&b.min_z<b.max_z;
}
}
bool NativeEntityRuleContext::attribute(std::string_view name,double& out)const{
    uint32_t local=0;double v=0;
    if(!facts||!entity||!source.attribute||!facts->entry("minecraft:attribute",name,local)||!source.attribute(source.context,entity->id,local,v)||!std::isfinite(v))return false;
    out=v;return true;
}
bool NativeEntityRuleContext::scalar(uint8_t index,uint32_t serializer,int64_t& out)const{
    return entity&&observed.metadata_reliable&&source.scalar&&source.scalar(source.context,entity->id,index,serializer,out);
}
bool NativeEntityGameplay::add_compiled(std::string_view module,std::string_view type,NativeDynamicEntityBounds fn,void* context){
    if(connection_||rules_.size()>=128||!native_fabric_module_id(module)||!valid_mod_id(type)||!fn)return false;
    for(auto& row:rules_)if(row.type==type)return false;
    rules_.push_back({std::string(module),std::string(type),context,fn,0,false});return true;
}
bool NativeEntityGameplay::activate(NativeGameplayFacts& f,const NativeCompatibilityIdentity& id,std::string_view source,const NativeModuleRegistry& modules,NativeEntityObservationSource observed,uint64_t c,uint64_t world){
    retire();
    if(!c||!observed.observe||!f.receipt_verified()||!f.compatible(id,source)||!(modules.world_capabilities(c,world)&native_behavior))return false;
    for(auto& row:rules_){
        if(!modules.active_module(row.module,c,world,native_behavior))continue;
        if(!f.entry("minecraft:entity_type",row.type,row.local)||!f.entity(row.local)){retire();return false;}
        row.active=true;
    }
    facts_=&f;identity_=id;source_sha_=source;modules_=&modules;source_=observed;connection_=c;world_=world;return true;
}
bool NativeEntityGameplay::advance_world(uint64_t c,uint64_t world){
    if(!connection_||c!=connection_||world<=world_||!modules_||!(modules_->world_capabilities(c,world)&native_behavior))return false;
    world_=world;return true;
}
bool NativeEntityGameplay::resolve(const EntityState& entity,Box& out)const{
    if(!facts_||!facts_->receipt_verified()||!facts_->compatible(identity_,source_sha_)||!modules_||!(modules_->world_capabilities(connection_,world_)&native_behavior)||entity.id<0)return false;
    const auto* fact=facts_->entity(entity.type);auto name=facts_->name("minecraft:entity_type",entity.type);
    if(!fact||name.empty())return false;
    NativeEntityObservation observed{};
    if(!source_.observe(source_.context,entity,observed)||observed.connection!=connection_||observed.world!=world_||observed.entity!=entity.id||observed.type!=entity.type||!observed.spawn_known)return false;
    if(observed.scale_known&&(!std::isfinite(observed.scale)||observed.scale<.0625||observed.scale>16))return false;
    Box candidate{};
    for(auto& row:rules_)if(row.active&&row.local==entity.type){
        if(!modules_->active_module(row.module,connection_,world_,native_behavior)||!observed.metadata_reliable||
           !row.resolve(row.context,{facts_,fact,&entity,observed,source_},candidate)||!bounded(candidate))return false;
        out=candidate;return true;
    }
    if(fact->dynamic||!observed.static_shape_confirmed||!observed.metadata_reliable){
        // A version-specific verified Vanilla resolver may supply the actual
        // dynamic geometry. A missing custom rule is never treated as vanilla.
        if(name.rfind("minecraft:",0)==0&&vanilla_&&vanilla_(vanilla_context_,entity,candidate)&&bounded(candidate)){out=candidate;return true;}
        return false;
    }
    if(fact->width<=0||fact->height<=0)return false;
    double scale=observed.scale_known?observed.scale:1.0;
    double half=fact->width*scale*.5,height=fact->height*scale;
    candidate={-half,0,-half,half,height,half};if(!bounded(candidate))return false;
    out=candidate;return true;
}
bool NativeEntityGameplay::bounds_callback(void* p,const EntityState& e,Box& out){return p&&static_cast<NativeEntityGameplay*>(p)->resolve(e,out);}
}
