#include "gameplay.hpp"
#include <cassert>
#include <cmath>
#include <limits>
#include <cstdio>
using namespace mc;
int main(){Gameplay g;assert(!g.server_rotation(1,false,2,false)&&!g.server_look_at({1,1,1},true));assert(g.spawn({1,2,3},10,20));const auto pos=g.player().position;assert(g.server_rotation(20,true,-30,true)&&g.player().yaw==30&&g.player().pitch==-10);assert(g.server_rotation(450,false,120,false)&&g.player().yaw==90&&g.player().pitch==90);assert(!g.server_rotation(std::numeric_limits<float>::quiet_NaN(),false,0,false)&&g.player().yaw==90);assert(g.server_look_at({1,2,4},false)&&std::abs(g.player().yaw)<.001f&&std::abs(g.player().pitch)<.001f);assert(g.server_look_at({2,g.eye_y(),3},true)&&std::abs(g.player().yaw+90)<.001f&&std::abs(g.player().pitch)<.001f);assert(g.server_look_at({1,g.eye_y()+3,3},true)&&g.player().yaw==-90&&g.player().pitch==-90);assert(g.server_look_at({1,2,3},false)&&g.player().yaw==-90);assert(g.player().position.x==pos.x&&g.player().position.y==pos.y&&g.player().position.z==pos.z);std::puts("PASS exact absolute/relative server rotation and anchored look-at, no position mutation");}
