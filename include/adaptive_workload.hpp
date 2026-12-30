#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
namespace mc {
// Conservative radius policy. Full-detail fixed tests never enter adaptation.
// A nearby four-chunk ring is the invariant even under severe pressure.
struct WorkloadObservation {
    double fps=0,gpu_ms=0,mesh_ms=0,net_ms=0;
    std::size_t mesh_bytes=0,mesh_cap=0,linear_free=0,near_loaded=0,near_resolved=0,near_expected=0;
    std::size_t deferred=0; bool cap_limited=false;
};
enum class WorkloadReason : unsigned { hold=0, fixed=1, gpu_pressure=2, cache_pressure=3, loading=4, headroom=5 };
struct WorkloadChoice { unsigned radius=4; WorkloadReason reason=WorkloadReason::hold; };
class AdaptiveWorkload {
public:
    WorkloadChoice observe(unsigned current,unsigned fixed,const WorkloadObservation& v) noexcept {
        if(fixed) { reset(); return {fixed,WorkloadReason::fixed}; }
        current=std::max(4u,std::min(8u,current));
        if(!std::isfinite(v.fps)||!std::isfinite(v.gpu_ms)||!std::isfinite(v.mesh_ms)||!std::isfinite(v.net_ms)||v.fps<=0||!v.mesh_cap) { reset(); return {current,WorkloadReason::hold}; }
        const bool cache=v.cap_limited||v.mesh_bytes>=v.mesh_cap-v.mesh_cap/10||v.linear_free<8u*1024u*1024u;
        const bool gpu=v.fps<23.0||v.gpu_ms>39.0;
        const bool loading=v.near_loaded==0||v.near_loaded<v.near_expected||v.near_resolved<v.near_loaded||v.deferred!=0;
        const bool fast=!cache&&!gpu&&!loading&&v.fps>=32.0&&v.gpu_ms<23.0&&v.mesh_ms+v.net_ms<10.0&&v.mesh_bytes<v.mesh_cap*3/4&&v.linear_free>=16u*1024u*1024u;
        if(cache||gpu) { fast_=0; if(slow_<4)++slow_; if(slow_>=3&&current>4){slow_=0;return {current>=7?6u:4u,cache?WorkloadReason::cache_pressure:WorkloadReason::gpu_pressure};} return {current,cache?WorkloadReason::cache_pressure:WorkloadReason::gpu_pressure}; }
        slow_=0;
        if(fast){if(fast_<8)++fast_;if(fast_>=8&&current<8){fast_=0;return {current<6?6u:8u,WorkloadReason::headroom};}}
        else fast_=0;
        return {current,loading?WorkloadReason::loading:WorkloadReason::hold};
    }
    void reset()noexcept{slow_=fast_=0;}
private: unsigned fast_=0,slow_=0;
};
}
