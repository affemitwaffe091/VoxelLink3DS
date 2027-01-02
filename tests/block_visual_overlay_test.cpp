#include "block_visual_overlay.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace mc;
static BlockCell block(void*,int32_t x,int32_t y,int32_t z){return {x==2&&y==1&&z==3?7u:0u,true,true,true};}
int main(){
 WorldQuery world{nullptr,block};
 BlockHit h{true,{2,1,3},Face::north,{2.4,1.4,3.0},7,false};
 auto outline=build_block_visual_overlay(world,h,{2,1,0},0.);
 assert(outline.size()==72);
 auto crack=build_block_visual_overlay(world,h,{2,1,0},.8);
 assert(crack.size()>outline.size()&&crack.size()<=2400);
 for(auto v:crack)assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));
 assert(build_block_visual_overlay(world,h,{2,1,0},.8,72).size()==72);
 h.state=8;assert(build_block_visual_overlay(world,h,{2,1,0},1.).empty());
 puts("Selection outline, bounded mining overlay, stale block and geometry limits PASS");
}
