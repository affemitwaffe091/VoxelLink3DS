#include "touch_hud.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 Vec3 eye{.5,2.62,.5},forward{0,0,1};
 WorldQuery clear_world{nullptr,[](void*,int32_t,int32_t,int32_t){return BlockCell{0,true,false,false};}};
 assert(follow_camera(Perspective::rear,eye,forward,clear_world).delta.z==-3.5);
 assert(follow_camera(Perspective::rear,eye,forward,clear_world,2.).delta.z==-7.);
 assert(follow_camera(Perspective::rear,eye,forward,clear_world,16.).delta.z==-56.);
 assert(follow_camera(Perspective::rear,eye,forward,clear_world,.0625).delta.z==-.21875);
 assert(!follow_camera(Perspective::rear,eye,forward,clear_world,17.).external());
 assert(!follow_camera(Perspective::first,eye,forward,clear_world,4.).external());
 int barrier=-5;
 WorldQuery world{&barrier,[](void* ptr,int32_t,int32_t,int32_t z){const bool solid=z==*static_cast<int*>(ptr);return BlockCell{solid?1u:0u,true,solid,solid};}};
 auto rear=follow_camera(Perspective::rear,eye,forward,world,2.);
 assert(rear.external()&&eye.z+rear.delta.z>-3.81&&rear.delta.z>-7.);
 puts("Scale-aware third-person sweep .0625..16, original normal view, actual shape/wall collision and invalid refusal PASS");
}
