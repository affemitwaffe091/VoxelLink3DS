#pragma once
#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
namespace mc {
// The policy only selects representations of already-loaded data. It never
// asks the server for fabricated terrain and never reduces the near radius.
enum class MeshQuality : unsigned { full=0, coarse2=1, coarse4=2 };
enum class LodReason : unsigned { hold=0, fixed=1, near_pending=2, gpu_pressure=3, memory_pressure=4, cpu_pressure=5, headroom=6, server_limit=7 };
struct LodObservation {
    double fps=0,gpu_ms=0,owner_mesh_ms=0,net_ms=0;
    size_t near_loaded=0,near_full=0,near_expected=0;
    size_t geometry_bytes=0,geometry_cap=0,linear_free=0;
    size_t queue_pending=0,queue_ready=0,receive_pending=0;
    bool queue_active=false,admission_limited=false;
};
struct LodChoice {unsigned radius=4;LodReason reason=LodReason::hold;};
inline unsigned horizontal_distance(SectionPos p,SectionPos center)noexcept {
    auto x=std::int64_t(p.x)-center.x,z=std::int64_t(p.z)-center.z;
    auto ax=x<0?-x:x,az=z<0?-z:z;
    return unsigned(std::max(ax,az));
}
inline MeshQuality mesh_quality_for(unsigned distance,bool lod_enabled)noexcept {
    // All within four chunks remain full regardless of performance.
    if(!lod_enabled||distance<=4)return MeshQuality::full;
    return distance<=6?MeshQuality::coarse2:MeshQuality::coarse4;
}
class LodWorkload {
public:
    LodChoice observe(unsigned current,unsigned fixed,unsigned received_limit,const LodObservation& v)noexcept {
        const unsigned upper=received_limit>=8?8:received_limit>=6?6:4;
        if(fixed){reset();return {fixed,LodReason::fixed};}
        if(current>upper){reset();return {upper,LodReason::server_limit};}
        current=std::max(4u,std::min(upper,current));
        if(!std::isfinite(v.fps)||!std::isfinite(v.gpu_ms)||!std::isfinite(v.owner_mesh_ms)||!std::isfinite(v.net_ms)||v.fps<=0||!v.geometry_cap){reset();return {current,LodReason::hold};}
        const bool near=v.near_expected==0||v.near_loaded<v.near_expected||v.near_full<v.near_loaded;
        const bool mem=v.admission_limited||v.geometry_bytes>=v.geometry_cap-v.geometry_cap/10||v.linear_free<8u*1024u*1024u;
        const bool gpu=v.fps<23.0||v.gpu_ms>39.;
        const bool cpu=v.owner_mesh_ms+v.net_ms>15.||v.queue_pending>=4||v.queue_ready>=2||v.receive_pending>65536;
        if(mem||gpu){fast_=0;if(slow_<3)++slow_;if(slow_>=3&&current>4){slow_=0;return {current>6?6u:4u,mem?LodReason::memory_pressure:LodReason::gpu_pressure};}return {current,mem?LodReason::memory_pressure:LodReason::gpu_pressure};}
        slow_=0;
        if(near||cpu){fast_=0;return {current,near?LodReason::near_pending:LodReason::cpu_pressure};}
        const bool fast=v.fps>=30.&&v.gpu_ms<28.&&v.owner_mesh_ms+v.net_ms<10.&&v.geometry_bytes<v.geometry_cap*3/4&&v.linear_free>=16u*1024u*1024u&&v.queue_pending<2;
        if(fast){if(fast_<8)++fast_;if(fast_>=8&&current<upper){fast_=0;return {current<6?6u:8u,LodReason::headroom};}}
        else fast_=0;
        return {current,LodReason::hold};
    }
    void reset()noexcept{fast_=slow_=0;}
private: unsigned fast_=0,slow_=0;
};
}
