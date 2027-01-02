#pragma once
#include "gameplay_wire.hpp"
#include <cmath>
#include <string>
#include <vector>
namespace mc {
inline bool status_attribute(const EntitySurvival779* meta,uint32_t id,double& value){
    if(!meta)return false;
    const auto it=meta->attributes.find(id);
    if(it==meta->attributes.end())return false;
    const auto& a=it->second;double added=a.base;for(const auto& m:a.modifiers)if(m.operation==0)added+=m.amount;
    value=added;for(const auto& m:a.modifiers)if(m.operation==1)value+=added*m.amount;
    for(const auto& m:a.modifiers)if(m.operation==2)value*=1+m.amount;
    return std::isfinite(value)&&value>=0;
}
struct PlayerStatusEffectUi {std::string name;uint32_t amplifier=0;int32_t reported_ticks=0;uint8_t flags=0;};
struct PlayerStatusUi {
    static constexpr size_t effects_per_page=5;
    PlayerVitals vitals;
    bool max_health_known=false,armor_known=false,air_known=false,flying_known=false,flying=false;
    double max_health=0,armor=0;int32_t air=0;
    std::vector<PlayerStatusEffectUi> effects;
    bool effects_observed=false;
    uint32_t protocol=0;std::string version;
    size_t scroll=0;
    void clamp_scroll(){scroll=std::min(scroll,effects.size()>effects_per_page?effects.size()-effects_per_page:0);}
    std::string key()const{
        std::string key=version;const auto append=[&](auto n){key+=':';key+=std::to_string(n);};
        append(protocol);append(scroll);append(vitals.known);append(vitals.health);append(vitals.food);append(vitals.saturation);append(max_health_known);append(max_health);append(armor_known);append(armor);append(air_known);append(air);append(flying_known);append(flying);append(vitals.experience_known);append(vitals.experience_level);append(vitals.experience_progress);append(effects_observed);
        for(const auto& e:effects){key+='\n';append(e.name.size());key+=e.name;append(e.amplifier);append(e.reported_ticks);append(e.flags);}
        return key;
    }
    void observed(const PlayerVitals& v,const EntitySurvival779* meta,const PlayerAbilities779& a){
        vitals=v;max_health_known=status_attribute(meta,23,max_health)&&max_health>0;
        armor_known=status_attribute(meta,1,armor);air_known=meta&&meta->visual.air_known;air=air_known?meta->visual.air:0;
        flying_known=a.known;flying=a.flying;effects_observed=meta!=nullptr;
    }
};
}
