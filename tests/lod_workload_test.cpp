#include "lod_workload.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
int main(){
 using namespace mc;
 for(unsigned d=0;d<=4;++d)assert(mesh_quality_for(d,true)==MeshQuality::full);
 assert(mesh_quality_for(5,true)==MeshQuality::coarse2&&mesh_quality_for(6,true)==MeshQuality::coarse2);
 assert(mesh_quality_for(7,true)==MeshQuality::coarse4&&mesh_quality_for(8,false)==MeshQuality::full);
 assert(horizontal_distance({-3,100,2},{1,-8,-2})==4);
 LodWorkload p;LodObservation v{55,10,2,1,324,324,324,1u<<20,48u<<20,40u<<20,0,0,0,false,false};
 unsigned r=4;for(int i=0;i<8;++i)r=p.observe(r,0,8,v).radius;assert(r==6);
 for(int i=0;i<8;++i)r=p.observe(r,0,6,v).radius;
 assert(r==6);
 for(int i=0;i<8;++i){r=p.observe(r,0,8,v).radius;}assert(r==8);
 r=p.observe(r,0,6,v).radius;assert(r==6);
 v.fps=20;for(int i=0;i<3;++i)r=p.observe(r,0,8,v).radius;assert(r==4);
 for(int i=0;i<10;++i)assert(p.observe(r,0,8,v).radius==4);
 v.fps=55;v.near_full=323;for(int i=0;i<20;++i)assert(p.observe(r,0,8,v).radius==4);
 v.near_full=324;v.queue_pending=4;for(int i=0;i<20;++i)assert(p.observe(r,0,8,v).radius==4);
 v.queue_pending=0;v.receive_pending=65537;for(int i=0;i<20;++i)assert(p.observe(r,0,8,v).radius==4);
 v.receive_pending=0;assert(p.observe(8,8,4,v).radius==8);
 v.fps=std::numeric_limits<double>::quiet_NaN();assert(p.observe(6,0,8,v).radius==6);
 std::puts("near-full invariant, received cap, fixed comparator, pressure and queue hysteresis PASS");
}
