#pragma once
#include <array>
#include <cstdint>
#include <cmath>
namespace mc {
// Fixed one-millisecond histogram. Last bin saturates at 1000ms; raw maximum
// is retained separately. No allocation, no timing extrapolation.
struct FrameMetrics{
    std::array<uint32_t,1001> bins{};uint32_t count=0,over33=0;double sum=0.,maximum=0.;
    void reset(){bins.fill(0);count=over33=0;sum=maximum=0.;}
    void add(double ms){if(!std::isfinite(ms)||ms<0)return;unsigned idx=ms>=1000?1000:static_cast<unsigned>(ms);++bins[idx];++count;sum+=ms;if(ms>maximum)maximum=ms;if(ms>33.333)++over33;}
    unsigned percentile(unsigned pct) const{if(!count||!pct||pct>100)return 0;uint64_t rank=(uint64_t(count)*pct+99)/100,seen=0;for(unsigned i=0;i<bins.size();++i){seen+=bins[i];if(seen>=rank)return i;}return 1000;}
};
}
