#include "gameplay.hpp"
#include "vanilla_collision.hpp"
#include "context_collision.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
namespace {struct World{VanillaCollision collision;uint32_t state=2399;BlockPos owner{};bool loaded=true;};BlockCell cell(void*p,int32_t x,int32_t y,int32_t z){auto&w=*static_cast<World*>(p);if(x==w.owner.x&&y==w.owner.y&&z==w.owner.z)return w.collision.classify(w.state,w.loaded);return {0,true,false,false};}size_t selection(void*p,uint32_t id,Box*out,size_t cap){return static_cast<World*>(p)->collision.selection(id,out,cap);}size_t collision(void*p,uint32_t id,Box*out,size_t cap){return static_cast<World*>(p)->collision.collision(id,out,cap);}bool send(void*,const GameplayEvent&){return true;}bool near(double a,double b){return std::abs(a-b)<1e-6;}}
int main(int argc,char**argv){assert(argc==2);World w;std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});std::array<uint8_t,32> hash{};assert(bytes.size()>44);std::copy(bytes.begin()+12,bytes.begin()+44,hash.begin());assert(w.collision.load(bytes.data(),bytes.size(),779,hash));Box b[16]{};for(uint32_t s:{2387u,2388u,2391u,2392u,2395u,2396u,2399u,2400u,2403u,2404u,17606u,17608u,17610u,17612u,17614u}){auto c=w.collision.classify(s);assert(c.solid&&c.selectable&&c.fluid_metadata_known&&c.shape_overhang);assert(w.collision.collision(s,b,16)>0&&w.collision.selection(s,b,16)>0);}
 WorldQuery query{&w,cell,collision,selection};Gameplay g;g.set_emitter(send,nullptr);assert(g.spawn({2,-1.12,.5},90,0));auto hit=g.target(query);assert(hit.hit&&hit.state==2399&&hit.block.x==0&&near(hit.point.x,1.25)&&g.use_block(hit));
 w.state=2391;assert(g.spawn({-1,-1.12,.5},-90,0));hit=g.target(query);assert(hit.hit&&hit.block.x==0&&near(hit.point.x,-.25)&&g.use_block(hit));
 w.state=2387;assert(g.spawn({.5,-1.12,2},180,0));hit=g.target(query);assert(hit.hit&&hit.block.z==0&&near(hit.point.z,1.25)&&g.use_block(hit));
 w.state=2395;assert(g.spawn({.5,-1.12,-1},0,0));hit=g.target(query);assert(hit.hit&&hit.block.z==0&&near(hit.point.z,-.25)&&g.use_block(hit));
 w.state=17608;w.owner.y=1;assert(g.spawn({1.7,-.66,.5},90,0));hit=g.target(query);assert(hit.hit&&hit.block.y==1&&near(hit.point.y,.96)&&near(hit.point.x,.8125)&&g.use_block(hit));
 w.state=2399;w.owner.y=0;assert(g.spawn({2,.38,.5})&&g.server_player_motion({-.6,0,0}));assert(g.update(.05,{},query)==1&&near(g.player().position.x,1.55)&&g.player().horizontal_collision);
 w.loaded=false;assert(g.spawn({2,-1.12,.5},90,0)&&!g.target(query).hit);
 std::puts("PASS exact 15 formerly held piston-head/pitcher shapes, all cardinal owner rays and signed hit offsets, full protruding collision sweep, unloaded owner refused");}
