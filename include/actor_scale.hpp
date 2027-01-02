#pragma once
#include "gameplay_wire.hpp"
#include <cmath>
namespace mc {
inline constexpr double actor_scale_min779=.0625,actor_scale_max779=16.;
inline bool valid_actor_scale779(double value)noexcept{return std::isfinite(value)&&value>=actor_scale_min779&&value<=actor_scale_max779;}
// Canonical protocol779 attribute registry ID30 (minecraft:scale), actual
// observed operations. Absence uses the matched native default (1); reject
// malformed/out-of-range scale, do not invent a replacement value.
inline bool actor_attribute_scale779(const EntitySurvival779* meta,double& value)noexcept{
    if(!meta){value=1.;return true;}
    auto found=meta->attributes.find(30);if(found==meta->attributes.end()){value=1.;return true;}
    const auto& a=found->second;double sum=a.base;
    if(!std::isfinite(sum))return false;
    for(const auto& m:a.modifiers){if(m.operation>2||!std::isfinite(m.amount))return false;if(m.operation==0)sum+=m.amount;}
    double actual=sum;
    for(const auto& m:a.modifiers)if(m.operation==1)actual+=sum*m.amount;
    for(const auto& m:a.modifiers)if(m.operation==2)actual*=1.+m.amount;
    if(!valid_actor_scale779(actual))return false;
    value=actual;return true;
}
}
