#include "particle_visuals.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
static bool near(double a,double b){return std::abs(a-b)<.0002;}
static Vec3 center(const std::vector<MeshVertex>& a,size_t i=0){return {(a[i].x+a[i+2].x)*.5,(a[i].y+a[i+2].y)*.5,(a[i].z+a[i+2].z)*.5};}
int main(){
 ParticleVisuals p;ParticleEvent779 e;e.options.type=21;e.options.color_known=true;e.options.color=0xFFFF0000;e.position={0,0,3};e.spread={2,0,0};e.speed={.5,0,0};
 assert(p.add(e,{},100)==1);
 auto v=p.build({},{0,0,1},200);assert(v.size()==6);auto c=center(v);assert(near(c.x,.1)&&near(c.z,3));assert(near(v[0].r,1)&&near(v[0].g,0));
 p.clear();e.count=10;e.randomization=1;e.speed={1,0,0};assert(p.add(e,{},100)==10);v=p.build({},{0,0,1},200);assert(v.size()==60);for(size_t i=0;i<v.size();i+=6){auto x=center(v,i).x;assert(x>=.1&&x<2.1);}
 p.clear();e.randomization=2;e.spread={0,0,0};assert(p.add(e,{},100)==10);v=p.build({},{0,0,1},200);for(size_t i=0;i<v.size();i+=6){auto x=center(v,i).x;assert(x>=0&&x<.1);}
 p.clear();e.randomization=0;e.count=65536;for(int i=0;i<4;i++)assert(p.add(e,{},100)==64);assert(p.size()==256&&!p.add(e,{},100));assert(p.build({},{0,0,1},100).size()==1536);assert(p.build({},{0,0,1},1000).empty());assert(!p.add(e,{},1000));assert(p.add(e,{},1100)==64);
 p.clear();e.options.type=1;e.options.color_known=false;e.options.block_state_known=true;e.options.block_state=3;e.count=1;e.speed={};e.spread={};assert(!p.add(e,{},100));assert(p.add(e,{},100,[](const ParticleOptions779& o,uint32_t& c,void*){assert(o.block_state==3);c=0x3f7129ff;return true;})==1);
 v=p.build({},{0,0,1},100);assert(v.size()==6&&near(v[0].r,63./255));assert(p.build({},{0,0,-1},100).empty());e.options.type=127;assert(!p.add(e,{},100));
 p.clear();e.options.type=22;e.options.color_known=true;e.options.block_state_known=false;e.options.color_to_known=true;e.options.color_to=0x0000ff;assert(p.add(e,{},100)==1);v=p.build({},{0,0,1},400);assert(near(v[0].r,.5)&&near(v[0].b,.5));p.clear();assert(p.size()==0);
 printf("Particle exact count-zero velocity, uniform alternate spread/speed, bounded burst/rate, material lookup, fade and depth culling PASS\n");
}
