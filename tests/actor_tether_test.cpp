#include "actor_tether.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace mc;
int main(){
 AtlasRect r;r.size=16;r.u0=.1;r.u1=.2;r.v0=.3;r.v1=.4;
 std::vector<TexturedVertex> v;
 assert(append_leash_visual({0,1,0},{4,1,0},r,v,4096)&&v.size()==8*12);
 float low=1;for(auto q:v)low=std::min(low,q.y);assert(low<.7&&low>.4);
 assert(std::abs(v.front().x)<.001f&&std::abs(v.back().x-4.f)<.001f);
 const auto count=v.size();assert(!append_leash_visual({0,0,0},{0,0,0},r,v,4096)&&v.size()==count);
 assert(!append_leash_visual({0,0,0},{40,0,0},r,v,4096)&&v.size()==count);
 assert(!append_leash_visual({0,0,0},{4,0,0},r,v,count+12)&&v.size()==count);
 assert(!append_leash_visual({NAN,0,0},{1,0,0},r,v,4096)&&v.size()==count);
 puts("Bounded original lead visual: observed endpoint span, sag, crossed strips and transactional caps PASS");
}
