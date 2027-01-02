#pragma once
#include "component_hash.hpp"
#include <cmath>
#include <cstring>
namespace mc {
inline bool item_resource_key(std::string_view s){const size_t colon=s.find(':');if(s.empty()||s.size()>192||colon==std::string_view::npos||!colon||colon+1==s.size()||s.find(':',colon+1)!=std::string_view::npos)return false;for(size_t i=0;i<s.size();++i){char c=s[i];if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||(c=='/'&&i>colon)||(c==':'&&i==colon)))return false;}return true;}
inline bool use_effects_component_hash(bool can_sprint,bool vibrations,float speed,uint32_t& result){
    if(!std::isfinite(speed)||speed<0||speed>1)return false;
    std::vector<std::pair<uint32_t,uint32_t>> rows;
    if(can_sprint){ComponentHash yes;yes.byte(13);yes.byte(1);rows.emplace_back(ComponentHash::ascii("can_sprint"),yes.value());}
    if(!vibrations){ComponentHash no;no.byte(13);no.byte(0);rows.emplace_back(ComponentHash::ascii("interact_vibrations"),no.value());}
    if(speed!=.2f){uint32_t bits=0;std::memcpy(&bits,&speed,sizeof(bits));ComponentHash f;f.byte(10);f.le32(bits);rows.emplace_back(ComponentHash::ascii("speed_multiplier"),f.value());}
    return ComponentHash::map(std::move(rows),result);
}
inline bool use_cooldown_component_hash(float seconds,std::string_view group,uint32_t& result){
    if(!std::isfinite(seconds)||seconds<=0||(!group.empty()&&!item_resource_key(group)))return false;
    uint32_t bits=0;std::memcpy(&bits,&seconds,sizeof(bits));ComponentHash f;f.byte(10);f.le32(bits);
    std::vector<std::pair<uint32_t,uint32_t>> rows{{ComponentHash::ascii("seconds"),f.value()}};
    if(!group.empty())rows.emplace_back(ComponentHash::ascii("cooldown_group"),ComponentHash::ascii(group));
    return ComponentHash::map(std::move(rows),result);
}
inline bool lodestone_component_hash(bool has_target,std::string_view dimension,int32_t x,int32_t y,int32_t z,bool tracked,uint32_t& result){
    std::vector<std::pair<uint32_t,uint32_t>> rows;
    if(has_target){
        if(!item_resource_key(dimension)||x< -33554432||x>33554431||z< -33554432||z>33554431||y< -2048||y>2047)return false;
        ComponentHash pos;pos.byte(16);pos.le32(uint32_t(x));pos.le32(uint32_t(y));pos.le32(uint32_t(z));pos.byte(17);
        uint32_t target=0;if(!ComponentHash::map({{ComponentHash::ascii("dimension"),ComponentHash::ascii(dimension)},{ComponentHash::ascii("pos"),pos.value()}},target))return false;
        rows.emplace_back(ComponentHash::ascii("target"),target);
    }else if(!dimension.empty()||x||y||z)return false;
    if(!tracked){ComponentHash f;f.byte(13);f.byte(0);rows.emplace_back(ComponentHash::ascii("tracked"),f.value());}
    return ComponentHash::map(std::move(rows),result);
}
inline bool simple_potion_contents_hash(std::string_view base,bool color_present,uint32_t color,uint32_t& result){
    if(!base.empty()&&!item_resource_key(base))return false;
    std::vector<std::pair<uint32_t,uint32_t>> rows;
    if(!base.empty())rows.emplace_back(ComponentHash::ascii("potion"),ComponentHash::ascii(base));
    if(color_present)rows.emplace_back(ComponentHash::ascii("custom_color"),ComponentHash::integer(color));
    return ComponentHash::map(std::move(rows),result);
}
}
