#include "native_block_observation.hpp"
#include "mods.hpp"
#include <algorithm>
namespace mc {
namespace {
constexpr uint32_t need=native_network|native_behavior;
bool position_ok(BlockPos p){return p.x>=-30000000&&p.x<=30000000&&p.z>=-30000000&&p.z<=30000000&&p.y>=-2048&&p.y<=2047;}
bool same(BlockPos a,BlockPos b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
bool token(std::string_view s){if(s.empty()||s.size()>64)return false;for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;return true;}
}
bool NativeBlockPropertyCache::add_compiled(std::string_view module,std::string_view block,std::string_view property){
    if(connection_||specs_.size()>=16||!native_fabric_module_id(module)||!valid_mod_id(block)||!token(property))return false;
    for(auto& row:specs_)if(row.module==module&&row.block==block&&row.property==property)return false;
    specs_.push_back({std::string(module),std::string(block),std::string(property),0,false});return true;
}
void NativeBlockPropertyCache::retire(){
    facts_=nullptr;modules_=nullptr;identity_={};source_.clear();connection_=world_=revision_=0;rows_.clear();for(auto& x:specs_)x.active=false;
}
bool NativeBlockPropertyCache::live()const{return facts_&&facts_->receipt_verified()&&facts_->compatible(identity_,source_)&&modules_&&modules_->active_world(connection_,world_);}
bool NativeBlockPropertyCache::activate(NativeGameplayFacts& f,const NativeCompatibilityIdentity& id,std::string_view source,const NativeModuleRegistry& modules,uint64_t c,uint64_t w){
    retire();
    if(!c||!f.receipt_verified()||!f.compatible(id,source)||!modules.active_world(c,w))return false;
    size_t active=0;
    for(auto& row:specs_){
        if(!modules.active_module(row.module,c,w,need))continue;
        if(!f.entry("minecraft:block",row.block,row.id)){retire();return false;}
        auto* b=f.block(row.id);if(!b||std::none_of(b->properties.begin(),b->properties.end(),[&](const auto& p){return p.name==row.property;})){retire();return false;}
        row.active=true;++active;
    }
    if(!active)return false;
    facts_=&f;identity_=id;source_=source;modules_=&modules;connection_=c;world_=w;return true;
}
bool NativeBlockPropertyCache::advance_world(uint64_t c,uint64_t w){
    if(!facts_||!facts_->receipt_verified()||!modules_||c!=connection_||w<=world_||!modules_->active_world(c,w))return false;
    rows_.clear();revision_=0;world_=w;return true;
}
const NativeBlockPropertyCache::Spec* NativeBlockPropertyCache::spec(std::string_view m,std::string_view b,std::string_view key,size_t* index)const{
    if(!live())return nullptr;
    for(size_t i=0;i<specs_.size();++i){auto& row=specs_[i];if(row.active&&row.module==m&&row.block==b&&row.property==key&&modules_->active_module(row.module,connection_,world_,need)){if(index)*index=i;return &row;}}
    return nullptr;
}
bool NativeBlockPropertyCache::observe(std::string_view m,std::string_view b,std::string_view key,BlockPos pos,std::string_view value,uint64_t c,uint64_t w){
    if(c!=connection_||w!=world_||!position_ok(pos)||!token(value)||revision_==UINT64_MAX)return false;
    size_t index=0;auto* s=spec(m,b,key,&index);if(!s)return false;auto* block=facts_->block(s->id);if(!block)return false;
    bool allowed=false;for(auto& p:block->properties)if(p.name==key&&std::find(p.values.begin(),p.values.end(),value)!=p.values.end())allowed=true;
    if(!allowed)return false;
    auto row=std::find_if(rows_.begin(),rows_.end(),[&](const auto& q){return q.spec==index&&same(q.data.pos,pos);});
    if(row==rows_.end()){
        if(rows_.size()<64){rows_.push_back({index,{pos,std::string(value),++revision_}});return true;}
        row=std::min_element(rows_.begin(),rows_.end(),[](const auto& a,const auto& b){return a.data.revision<b.data.revision;});
    }
    *row={index,{pos,std::string(value),++revision_}};return true;
}
NativePropertyReceipt NativeBlockPropertyCache::read(const World& world,std::string_view m,std::string_view b,std::string_view key,BlockPos pos,uint64_t c,uint64_t w,NativePropertyObservation& out)const{
    if(c!=connection_||w!=world_||!position_ok(pos))return NativePropertyReceipt::missing;
    size_t index=0;auto* s=spec(m,b,key,&index);if(!s)return NativePropertyReceipt::missing;
    auto row=std::find_if(rows_.begin(),rows_.end(),[&](const auto& q){return q.spec==index&&same(q.data.pos,pos);});if(row==rows_.end())return NativePropertyReceipt::missing;
    if(!world.has_section(section_position(pos.x,pos.y,pos.z)))return NativePropertyReceipt::pending;
    uint32_t state=world.block(pos.x,pos.y,pos.z);const NativeBlockFact* owner=nullptr;
    if(!facts_->state(state,&owner)||!owner||owner->id!=s->id)return NativePropertyReceipt::missing;
    std::string_view actual;if(!facts_->property_value(state,key,actual)||actual!=row->data.value)return NativePropertyReceipt::pending;
    out=row->data;return NativePropertyReceipt::confirmed;
}
}
