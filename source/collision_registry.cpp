#include "collision_registry.hpp"
#include <cstring>
#include <utility>
namespace mc {
namespace {
constexpr uint16_t unknown=0xffff, selectable=0x4000, approximate=0x8000, group_mask=0x3fff;
constexpr uint32_t max_states=262144,max_groups=16383,max_boxes=65536;
constexpr uint32_t unit=4096;
uint16_t u16(const uint8_t*p){return uint16_t(uint16_t(p[0])|(uint16_t(p[1])<<8));}
uint32_t u32(const uint8_t*p){return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);}
}
bool CollisionRegistry::load(const uint8_t*data,size_t bytes,uint32_t expected){
    constexpr size_t header=24;
    if(!data||bytes<header||!expected||std::memcmp(data,"VLC1",4)!=0||u32(data+4)!=expected)return false;
    uint32_t ns=u32(data+8),ng=u32(data+12),nb=u32(data+16);
    if(u32(data+20)||ns==0||ns>max_states||ng<2||ng>max_groups||nb<1||nb>max_boxes)return false;
    // Explicit caps establish arithmetic bound < 1.5 MiB.
    if(bytes!=header+size_t(ns)*2+size_t(ng)*8+size_t(nb)*12)return false;
    std::vector<uint16_t> states(ns);std::vector<Group> groups(ng);std::vector<PackedBox> boxes(nb);
    size_t pos=header;
    for(uint32_t i=0;i<ns;++i,pos+=2){
        states[i]=u16(data+pos);
        if(states[i]!=unknown&&((states[i]&group_mask)>=ng||
           ((states[i]&approximate)&&(states[i]&group_mask)!=1)))return false;
    }
    uint32_t previous=0;
    for(uint32_t i=0;i<ng;++i,pos+=8){
        uint32_t start=u32(data+pos);uint16_t count=u16(data+pos+4);
        if(u16(data+pos+6)||count>8||start!=previous||start>nb||count>nb-start)return false;
        groups[i]={start,count};previous=start+count;
    }
    if(previous!=nb||groups[0].count!=0||groups[1].count!=1)return false;
    for(uint32_t i=0;i<nb;++i,pos+=12){
        for(unsigned j=0;j<6;++j)boxes[i].value[j]=u16(data+pos+j*2);
        const auto*v=boxes[i].value;
        if(v[0]>=v[3]||v[1]>=v[4]||v[2]>=v[5]||v[3]>unit||v[5]>unit||v[4]>2*unit)return false;
    }
    // Canonical fallback cube group must be exact; malformed input cannot weaken unknown collision.
    const auto*b=boxes[groups[1].start].value;
    if(b[0]||b[1]||b[2]||b[3]!=unit||b[4]!=unit||b[5]!=unit)return false;
    protocol_=expected; states_.swap(states);groups_.swap(groups);boxes_.swap(boxes);return true;
}
void CollisionRegistry::clear(){protocol_=0;std::vector<uint16_t>().swap(states_);std::vector<Group>().swap(groups_);std::vector<PackedBox>().swap(boxes_);}
size_t CollisionRegistry::storage_bytes()const {return states_.size()*sizeof(uint16_t)+groups_.size()*sizeof(Group)+boxes_.size()*sizeof(PackedBox);}
BlockCell CollisionRegistry::classify(uint32_t state,bool loaded)const{
    if(!loaded)return {state,false,false,false};
    if(state>=states_.size()||states_[state]==unknown)return {state,true,true,false};
    uint16_t v=states_[state];return {state,true,groups_[v&group_mask].count!=0,(v&selectable)!=0};
}
bool CollisionRegistry::exact_collision(uint32_t state)const{
    return state<states_.size()&&states_[state]!=unknown&&(states_[state]&approximate)==0;
}
size_t CollisionRegistry::shapes(uint32_t state,Box*out,size_t cap)const{
    if(state>=states_.size()||states_[state]==unknown){if(cap&&out)out[0]=Box{};return 1;}
    auto g=groups_[states_[state]&group_mask];if(g.count>cap||(!out&&g.count))return g.count;
    for(uint32_t i=0;i<g.count;++i){
        const auto*v=boxes_[g.start+i].value;
        out[i]={double(v[0])/unit,double(v[1])/unit,double(v[2])/unit,double(v[3])/unit,double(v[4])/unit,double(v[5])/unit};
    }
    return g.count;
}
}
