#include "lod_policy.hpp"
#include <algorithm>
#include <cstdlib>
namespace mc {
namespace {
int64_t distance(SectionPos a,SectionPos b){return std::max(std::llabs(int64_t(a.x)-b.x),std::llabs(int64_t(a.z)-b.z));}
unsigned tier(int64_t d){return d<=4?1u:d<=6?2u:4u;}
}
unsigned lod_merge_for_section(SectionPos p,SectionPos c,const SectionPos* predicted,
                               unsigned resident,bool enabled,bool fixed)noexcept{
    if(!enabled)return 1;
    const auto d=distance(p,c);unsigned quality=tier(d);
    if(fixed)return quality;
    // Prediction is deliberately bounded to one horizontal section; a future
    // estimate cannot drop current near detail or invent distant geometry.
    if(predicted&&distance(*predicted,c)<=1)quality=std::min(quality,tier(distance(p,*predicted)));
    // Keep higher detail through one-section outward boundary. This affects
    // upgrade/downgrade churn only; full near is always requested.
    if(d==5&&resident==1)quality=1;
    if(d==7&&(resident==1||resident==2))quality=std::min(quality,2u);
    return quality;
}
}
