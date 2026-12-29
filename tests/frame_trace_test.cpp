#include "frame_trace.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){mc::FrameTrace t;t.reset();for(unsigned i=0;i<98;++i)t.add(16000);t.add(34000);t.add(100000);auto a=t.summary();assert(a.count==100&&a.p50_us==16000&&a.p95_us==16000&&a.p99_us==34000&&a.max_us==100000&&a.worst1_low_fps==10&&a.over33==2);t.reset();for(size_t i=0;i<mc::FrameTrace::capacity+1;++i)t.add(17000);a=t.summary();assert(a.count==mc::FrameTrace::capacity&&a.dropped==1&&a.p99_us==17000);std::puts("exact bounded submitted interval trace and 1% low PASS");}
