#include "vanilla_mining.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <limits>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
uint16_t be16(const uint8_t*p){return uint16_t(uint16_t(p[0])<<8|p[1]);}
float fp(const uint8_t*p){auto n=be32(p);float v;std::memcpy(&v,&n,sizeof(v));return v;}}
bool VanillaToolMiningRules::load_full(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t header=56;
    if(!p||size<header||size>1024*1024||!proto||be32(p+4)!=proto||std::memcmp(p+12,digest.data(),32)||
       std::all_of(digest.begin(),digest.end(),[](auto v){return v==0;}))return false;
    size_t states=be32(p+8),ntags=be32(p+44),ntools=be32(p+48),nprofiles=be32(p+52);
    if(!states||states>65536||!ntags||ntags>128||!ntools||ntools>128||!nprofiles||nprofiles>4096)return false;
    const bool dynamic=p[3]=='5';size_t off=header;
    if(size-off<ntools*8+states*2+nprofiles*(ntools+1)*2)return false;
    std::vector<uint32_t> tools;tools.reserve(ntools);std::map<uint32_t,uint32_t> durability;
    for(size_t i=0;i<ntools;++i){uint32_t item=be32(p+off),maximum=be32(p+off+4);off+=8;
        if(!item||item>INT32_MAX||!maximum||maximum>INT32_MAX||(i&&item<=tools.back()))return false;
        tools.push_back(item);durability[item]=maximum;}
    std::vector<uint16_t> mapping;mapping.reserve(states);
    for(size_t i=0;i<states;++i){uint16_t v=be16(p+off);off+=2;if(v>=nprofiles)return false;mapping.push_back(v);}
    std::vector<uint16_t> profiles;profiles.reserve(nprofiles*(ntools+1));
    for(size_t i=0;i<nprofiles*(ntools+1);++i){uint16_t v=be16(p+off);off+=2;if(v>12000||(i<=ntools&&v))return false;profiles.push_back(v);}
    std::vector<float> hardness,speed;std::vector<uint8_t> suitable;
    if(dynamic){
        if(nprofiles>(size-off)/(4+(ntools+1)*5))return false;
        hardness.reserve(nprofiles);speed.reserve(nprofiles*(ntools+1));suitable.reserve(nprofiles*(ntools+1));
        for(size_t i=0;i<nprofiles;++i){
            float h=fp(p+off);off+=4;if(!std::isfinite(h)||h< -1||h>1000000||(!i&&h!=-1))return false;hardness.push_back(h);
            for(size_t j=0;j<=ntools;++j){float v=fp(p+off);uint8_t correct=p[off+4];off+=5;
                if(!std::isfinite(v)||v<0||(v>1024&&v!=std::numeric_limits<float>::max())||correct>1||(!i&&(v||correct)))return false;
                speed.push_back(v);suitable.push_back(correct);}
        }
    }
    size_t total=0;std::map<std::string,std::vector<uint32_t>> tags;
    for(size_t i=0;i<ntags;++i){
        if(size-off<2)return false;
        size_t len=be16(p+off);off+=2;
        if(!len||len>192||size-off<len+4)return false;
        std::string name(reinterpret_cast<const char*>(p+off),len);off+=len;
        if(tags.count(name)||name.find(':')==std::string::npos)return false;
        size_t count=be32(p+off);off+=4;total+=count;if(total>65536||count>(size-off)/4)return false;
        auto& ids=tags[name];ids.reserve(count);
        for(size_t j=0;j<count;++j){auto id=be32(p+off);off+=4;if(id>INT32_MAX||(j&&id<=ids.back()))return false;ids.push_back(id);}
    }
    if(off!=size)return false;
    rows_.clear();state_profiles_.swap(mapping);profiles_.swap(profiles);profile_tools_.swap(tools);tags_.swap(tags);durability_.swap(durability);hardness_.swap(hardness);speed_.swap(speed);suitable_.swap(suitable);return true;
}

bool VanillaToolMiningRules::load(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t record=12,max_rows=131072;
    if(!p||size<48)return false;
    if(!std::memcmp(p,"VMT4",4)||!std::memcmp(p,"VMT5",4))return load_full(p,size,proto,digest);
    const bool worn=std::memcmp(p,"VMT3",4)==0;const size_t header=worn?52:48;
    if(size<header||(!worn&&std::memcmp(p,"VMT2",4))||!proto||
       be32(p+4)!=proto||std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||std::memcmp(p+12,digest.data(),digest.size()))return false;
    size_t n=be32(p+8),nt=be32(p+44),nd=worn?be32(p+48):0;if(!n||n>max_rows||!nt||nt>128||nd>128||(worn&&!nd)||size<header+n*record)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){auto q=p+header+i*record;Row v{be32(q),be32(q+4),be32(q+8)};
        if(!v.item||v.item>0x7fffffffu||v.state>0x7fffffffu||!v.ticks||v.ticks>12000||
           (i&&(v.item<candidate.back().item||(v.item==candidate.back().item&&v.state<=candidate.back().state))))return false;
        candidate.push_back(v);}
    size_t off=header+n*record,total=0;std::map<std::string,std::vector<uint32_t>> tags;
    for(size_t i=0;i<nt;++i){
        if(size-off<2)return false;
        size_t len=(unsigned(p[off])<<8)|p[off+1];off+=2;
        if(!len||len>192||size-off<len+4)return false;
        std::string name(reinterpret_cast<const char*>(p+off),len);off+=len;
        if(tags.count(name)||name.find(':')==std::string::npos)return false;
        size_t count=be32(p+off);off+=4;total+=count;if(total>65536||count>(size-off)/4)return false;
        auto& ids=tags[name];ids.reserve(count);
        for(size_t j=0;j<count;++j){auto id=be32(p+off);off+=4;if(id>0x7fffffffu||(j&&id<=ids.back()))return false;ids.push_back(id);}
    }
    std::map<uint32_t,uint32_t> durability;
    for(size_t i=0;i<nd;++i){if(size-off<8)return false;auto item=be32(p+off),maximum=be32(p+off+4);off+=8;
        if(!item||item>0x7fffffffu||!maximum||maximum>0x7fffffffu||!durability.emplace(item,maximum).second)return false;}
    if(off!=size)return false;
    if(worn)for(const auto& row:candidate)if(!durability.count(row.item))return false;
    rows_.swap(candidate);tags_.swap(tags);durability_.swap(durability);state_profiles_.clear();profiles_.clear();profile_tools_.clear();hardness_.clear();speed_.clear();suitable_.clear();return true;
}
bool VanillaToolMiningRules::matches_tags(const std::map<std::string,std::vector<uint32_t>>& server)const{
    if(tags_.empty())return false;
    for(const auto& row:tags_){auto it=server.find(row.first);if(it==server.end()||it->second.size()!=row.second.size())return false;
        auto ids=it->second;std::sort(ids.begin(),ids.end());if(ids!=row.second)return false;}
    return true;
}
uint32_t VanillaToolMiningRules::bare_ticks(uint32_t state)const{
    if(state>=state_profiles_.size())return 0;
    return profiles_[size_t(state_profiles_[state])*(profile_tools_.size()+1)];
}
uint32_t VanillaToolMiningRules::ticks(uint32_t state,const ItemStack& stack)const{
    if(stack.count!=1||!stack.item)return 0;
    if(!stack.complete){
        auto it=durability_.find(stack.item);
        if(!stack.only_damage_patch()||it==durability_.end()||stack.damage>=it->second)return 0;
    }else if(stack.component_flags||stack.removed_flags||stack.unknown_removed)return 0;
    if(!state_profiles_.empty()){
        if(state>=state_profiles_.size())return 0;
        auto tool=std::lower_bound(profile_tools_.begin(),profile_tools_.end(),stack.item);
        if(tool==profile_tools_.end()||*tool!=stack.item)return 0;
        return profiles_[size_t(state_profiles_[state])*(profile_tools_.size()+1)+1+size_t(tool-profile_tools_.begin())];
    }
    auto r=std::lower_bound(rows_.begin(),rows_.end(),std::make_pair(stack.item,state),[](const Row&e,const auto& id){return std::make_pair(e.item,e.state)<id;});
    return r!=rows_.end()&&r->item==stack.item&&r->state==state?r->ticks:0;
}
uint32_t VanillaToolMiningRules::dynamic_ticks(uint32_t state,const ItemStack& item,bool bare,const MovementTuning&t,bool on_ground,bool eye_water)const{
    if(!t.mining_known||state>=state_profiles_.size()||hardness_.empty()||!std::isfinite(t.block_break_speed)||t.block_break_speed<0||t.block_break_speed>1024||
       !std::isfinite(t.mining_efficiency)||t.mining_efficiency<0||t.mining_efficiency>1024||!std::isfinite(t.submerged_mining_speed)||t.submerged_mining_speed<0||t.submerged_mining_speed>16||
       t.haste_level>32||t.mining_fatigue_level>32)return 0;
    size_t profile=state_profiles_[state],tool_index=0;
    if(!bare){
        if(item.count!=1||!item.item||!item.hashable()||item.removed_flags||item.unknown_removed||item.extra_removed_flags||item.potion_present||item.stored_enchant_present||item.map_present||item.map_post_present||item.base_color_present||item.dyed_color_present||item.banner_present||
           (item.component_flags&~4u))return 0;
        auto it=std::lower_bound(profile_tools_.begin(),profile_tools_.end(),item.item);
        if(it==profile_tools_.end()||*it!=item.item)return 0;
        auto maximum=durability_.find(item.item);if(maximum==durability_.end()||item.damage>=maximum->second)return 0;
        tool_index=1+size_t(it-profile_tools_.begin());
    }
    const float h=hardness_[profile];size_t at=profile*(profile_tools_.size()+1)+tool_index;
    float speed=speed_[at];if(h<=0||speed<=0)return 0; // zero-hardness/instant is server START only
    // Independently calculated from factual tool speed, hardness and observed
    // effective attributes. Effect levels are zero for no active effect.
    if(speed>1)speed+=float(t.mining_efficiency);
    if(t.haste_level)speed*=1.0f+float(t.haste_level)*.2f;
    if(t.mining_fatigue_level)speed*=float(std::pow(.3,double(t.mining_fatigue_level)));
    speed*=float(t.block_break_speed);
    if(eye_water)speed*=float(t.submerged_mining_speed);
    if(!on_ground)speed/=5.0f;
    const float progress=(speed/h)/(suitable_[at]?30.0f:100.0f);
    if(!(progress>0&&progress<1)||!std::isfinite(progress))return 0;
    double n=std::ceil(1.0/double(progress));if(n>12000)return 0;
    uint32_t count=uint32_t(n);
    while(count>1&&float(count-1)*progress>=1.0f)--count;
    while(count<=12000&&float(count)*progress<1.0f)++count;
    return count<=12000?count:0;
}
bool VanillaMiningRules::load(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t header=44,record=8,max_rows=65536;
    if(!p||size<header||std::memcmp(p,"VMI1",4)||!proto||be32(p+4)!=proto||
       std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||std::memcmp(p+12,digest.data(),digest.size()))return false;
    size_t n=be32(p+8);if(!n||n>max_rows||size!=header+n*record)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){auto q=p+header+i*record;Row v{be32(q),be32(q+4)};
        if(v.state>0x7fffffff||!v.ticks||v.ticks>12000||(i&&v.state<=candidate.back().state))return false;
        candidate.push_back(v);
    }rows_.swap(candidate);return true;
}
uint32_t VanillaMiningRules::ticks(uint32_t state)const{
    auto r=std::lower_bound(rows_.begin(),rows_.end(),state,[](const Row&e,uint32_t id){return e.state<id;});
    return r!=rows_.end()&&r->state==state?r->ticks:0;
}
}
