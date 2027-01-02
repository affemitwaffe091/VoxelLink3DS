#include "actor_motion.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace mc;
int main(){
 ActorMotion m;auto a=m.sample(1,{0,0,0},{},false,100);auto b=m.sample(2,{0,0,0},{},false,100);
 assert(a.gait!=b.gait&&a.ambient!=b.ambient&&!a.moving&&!b.moving);
 auto step=m.sample(1,{.25,0,0},{},false,150);
 assert(step.moving&&std::abs(std::remainder(double(step.gait-a.gait)-2.,6.28318530718))<.001);
 auto still=m.sample(1,{.25,0,0},{.4,0,0},true,200);assert(!still.moving&&still.gait==step.gait);
 auto warp=m.sample(1,{20,0,0},{},false,250);assert(!warp.moving&&warp.gait==still.gait);
 auto idle=m.sample(1,{20,0,0},{},false,2000);assert(!idle.moving&&idle.ambient!=warp.ambient);
 for(int i=3;i<300;i++)m.sample(i,{double(i),0,0},{},false,2001+i);
 m.clear();auto again=m.sample(1,{0,0,0},{},false,100);assert(again.gait==a.gait&&!again.moving);
 puts("Actual displacement gait, independent actor phases, ambient idle, teleport suppression and bounded retirement PASS");
}
