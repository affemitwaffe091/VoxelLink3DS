#include "adaptive_workload.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){mc::AdaptiveWorkload p;mc::WorkloadObservation v{55,12,2,1,1u<<20,48u<<20,40u<<20,324,324,324,0,false};unsigned r=4;for(int i=0;i<7;++i)assert(p.observe(r,0,v).radius==4);r=p.observe(r,0,v).radius;assert(r==6);for(int i=0;i<8;++i)r=p.observe(r,0,v).radius;assert(r==8);v.fps=20;for(int i=0;i<3;++i)r=p.observe(r,0,v).radius;assert(r==6);for(int i=0;i<3;++i)r=p.observe(r,0,v).radius;assert(r==4);for(int i=0;i<20;++i)assert(p.observe(r,0,v).radius==4);assert(p.observe(8,8,v).radius==8);v.fps=60;v.near_resolved=323;for(int i=0;i<20;++i)assert(p.observe(4,0,v).radius==4);v.near_resolved=324;v.fps=std::numeric_limits<double>::quiet_NaN();assert(p.observe(6,0,v).radius==6);std::puts("adaptation hysteresis, four-ring floor, fixed scope, readiness and finite-input checks PASS");}
