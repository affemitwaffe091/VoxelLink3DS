#include "frame_metrics.hpp"
#include <cassert>
#include <cstdio>
int main(){mc::FrameMetrics f;for(int i=0;i<90;++i)f.add(16.7);for(int i=0;i<9;++i)f.add(33.8);f.add(1200.);f.add(-1);assert(f.count==100&&f.over33==10&&f.percentile(50)==16&&f.percentile(95)==33&&f.percentile(99)==33&&f.percentile(100)==1000&&f.maximum==1200.);puts("bounded submitted interval histogram PASS");}
