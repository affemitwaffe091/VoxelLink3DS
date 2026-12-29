#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <vector>
namespace mc {
struct TraceSummary{
    size_t count=0,dropped=0;uint64_t total_us=0;uint32_t p50_us=0,p95_us=0,p99_us=0,max_us=0;double worst1_low_fps=0.;size_t over33=0;
};
// Bounded exact submitted interval trace, represented in integer microseconds.
// A 10-minute 60Hz run fits in 36k of 65,536 samples. Count over-cap samples explicitly.
class FrameTrace{
public:
    static constexpr size_t capacity=65536;
    void reset(){samples_.clear();dropped_=0;samples_.reserve(capacity);}
    void add(double us){if(!std::isfinite(us)||us<0)return;if(samples_.size()==capacity){++dropped_;return;}
        samples_.push_back(us>=double(UINT32_MAX)?UINT32_MAX:static_cast<uint32_t>(us+.5));}
    const std::vector<uint32_t>& samples()const{return samples_;}
    TraceSummary summary()const{
        TraceSummary o{};o.count=samples_.size();o.dropped=dropped_;if(!o.count)return o;
        auto sorted=samples_;std::sort(sorted.begin(),sorted.end());
        auto p=[&](size_t pct){return sorted[(o.count*pct+99)/100-1];};
        o.p50_us=p(50);o.p95_us=p(95);o.p99_us=p(99);o.max_us=sorted.back();
        const size_t worst=(o.count+99)/100;uint64_t tail=0;
        for(size_t i=0;i<o.count;++i){auto n=sorted[i];o.total_us+=n;if(n>33333)++o.over33;if(i>=o.count-worst)tail+=n;}
        o.worst1_low_fps=tail?1e6*worst/static_cast<double>(tail):0.;return o;
    }
private:std::vector<uint32_t> samples_;size_t dropped_=0;
};
}
