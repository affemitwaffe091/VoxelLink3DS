#pragma once
#include "gameplay.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
// This catalog is for actual user aiming, not approximate rendering geometry.
// Mode 0 adult stable; 1 observed baby bool; 2 armor stand flags; 3 vehicle;
// 4 adult-only of potentially age-dependent type. Unknown poses and sizes
// fail closed. EntityType IDs are usable only under exact registry identity.
struct EntityTargetFacts779 {uint32_t type;double width,height,baby_width,baby_height;int16_t metadata_index;uint8_t mode;bool scaled;};
inline const EntityTargetFacts779* entity_target_facts779(uint32_t type){
    static constexpr EntityTargetFacts779 facts[]={
    #include "entity_target_facts_779.inc"
    };
    auto row=std::lower_bound(std::begin(facts),std::end(facts),type,[](const auto& a,uint32_t b){return a.type<b;});
    return row!=std::end(facts)&&row->type==type?row:nullptr;
}
inline bool resolve_entity_target779(uint32_t type,uint32_t pose,double scale,int32_t metadata,Box& out){
    const auto* row=entity_target_facts779(type);
    if(!row||pose!=0||!std::isfinite(scale)||scale<.0625||scale>16)return false;
    double w=row->width,h=row->height;
    if(row->mode==1){if(metadata<0||metadata>1)return false;if(metadata){w=row->baby_width;h=row->baby_height;}}
    else if(row->mode==2){if(metadata<0||metadata>255||(metadata&16))return false;if(metadata&1){w=row->baby_width;h=row->baby_height;}}
    else if(row->mode==4&&metadata!=0)return false;
    if(row->scaled){w*=scale;h*=scale;}else if(scale!=1)return false;
    if(!(w>0&&h>0&&w<=64&&h<=64))return false;
    out={-w*.5,0,-w*.5,w*.5,h,w*.5};return true;
}
}
