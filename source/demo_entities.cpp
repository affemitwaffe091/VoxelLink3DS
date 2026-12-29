#include "demo_entities.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
size_t sample_demo_entities(uint64_t ms,Vec3 center,DemoEntity*out,size_t count){
    if(!out||!std::isfinite(center.x)||!std::isfinite(center.y)||!std::isfinite(center.z))return 0;
    count=std::min(count,demo_entity_max);
    for(size_t i=0;i<count;++i){
        // 12x8 bounded grid; triangle wave along one horizontal axis, no trig/allocations.
        uint32_t phase=(uint32_t(ms%4000)+uint32_t(i)*137)%4000;
        float offset=phase<2000?float(phase)/1000.f-1.f:3.f-float(phase)/1000.f;
        float sway=phase<2000?offset:-offset;
        DemoEntity e{};
        e.position={center.x+double(i%12)*2-11,center.y,center.z+double(i/12)*2-7};
        if(i&1){e.position.x+=offset;e.yaw=phase<2000?-90.f:90.f;}
        else {e.position.z+=offset;e.yaw=phase<2000?0.f:180.f;}
        e.pose=sway;
        switch(i%3){
            case 0:e.width=.6f;e.height=1.8f;e.color=0x44aaccff;break;
            case 1:e.width=.9f;e.height=1.4f;e.color=0x55cc77ff;break;
            default:e.width=.5f;e.height=.9f;e.color=0xeebb77ff;break;
        }
        out[i]=e;
    }
    return count;
}
}
