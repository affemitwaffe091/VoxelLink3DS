#include "actor_skins.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cmath>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);ActorSkinCatalog a;std::ifstream in(argv[1],std::ios::binary);assert(a.load(in,779)&&a.models()==32);
 const char* names[]={"minecraft:wolf","minecraft:cat","minecraft:fox","minecraft:rabbit","minecraft:horse","minecraft:bee","minecraft:squid","minecraft:iron_golem","minecraft:snow_golem","minecraft:slime"};
 for(auto name:names){ActorSkinInput v;v.exact_name=name;v.default_adult_scale_verified=true;v.position={0,0,3};v.moving=true;v.walk_phase=2.2f;
 auto m=a.build(v,{});assert(m.supported&&m.mesh.stats.complete&&m.mesh.vertices.size()>=72);
 float lo=20,hi=-20;for(auto q:m.mesh.vertices){assert(std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z));lo=std::min(lo,q.y);hi=std::max(hi,q.y);}
 assert(hi>lo&&hi-lo<5);
 printf("%s %zu vertices height %.2f\n",name,m.mesh.vertices.size(),hi-lo);
 }
}
