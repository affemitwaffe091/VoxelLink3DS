#include "bedrock_actors.hpp"
#include <algorithm>
#include <limits>
namespace mc {
bool BedrockActorAdapter::begin(uint64_t session){
    if(!session||session<=last_session_||!entries_.empty()||!gameplay_.entities().empty())return false;
    session_=last_session_=session;next_=1;return true;
}
void BedrockActorAdapter::clear(){
    for(const auto& e:entries_)gameplay_.remove_entity(e.local);
    entries_.clear();session_=0;
}
bool BedrockActorAdapter::local(uint64_t session,uint64_t runtime,int32_t& out)const {
    if(!session||session!=session_)return false;
    auto it=std::find_if(entries_.begin(),entries_.end(),[&](const Entry& e){return e.runtime==runtime;});
    if(it==entries_.end())return false;
    out=it->local;return true;
}
bool BedrockActorAdapter::runtime(uint64_t session,int32_t local,uint64_t& out)const {
    if(!session||session!=session_)return false;
    auto it=std::find_if(entries_.begin(),entries_.end(),[&](const Entry& e){return e.local==local;});
    if(it==entries_.end())return false;
    out=it->runtime;return true;
}
bool BedrockActorAdapter::spawn(uint64_t session,uint64_t runtime,uint32_t canonical_type,Vec3 pos,float yaw,float pitch){
    int32_t unused=0;
    if(!session||session!=session_||entries_.size()>=Gameplay::max_entities||
       local(session,runtime,unused)||next_>std::numeric_limits<int32_t>::max())return false;
    EntityState e{};e.id=static_cast<int32_t>(next_);e.type=canonical_type;e.position=pos;e.yaw=yaw;e.pitch=pitch;
    if(!gameplay_.upsert_entity(e,true))return false;
    entries_.push_back({runtime,e.id});++next_;
    return true;
}
bool BedrockActorAdapter::update(uint64_t session,uint64_t runtime,Vec3 pos,float yaw,float pitch){
    int32_t id=0;
    if(!local(session,runtime,id))return false;
    const auto& entities=gameplay_.entities();
    auto it=std::find_if(entities.begin(),entities.end(),[&](const EntityState& e){return e.id==id;});
    if(it==entities.end())return false;
    EntityState next=*it;next.position=pos;next.yaw=yaw;next.pitch=pitch;
    return gameplay_.upsert_entity(next,false);
}
bool BedrockActorAdapter::remove(uint64_t session,uint64_t runtime){
    if(!session||session!=session_)return false;
    auto it=std::find_if(entries_.begin(),entries_.end(),[&](const Entry& e){return e.runtime==runtime;});
    if(it==entries_.end()||!gameplay_.remove_entity(it->local))return false;
    entries_.erase(it);return true;
}
}
