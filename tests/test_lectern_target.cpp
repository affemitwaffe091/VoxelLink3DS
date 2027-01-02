#include "gameplay.hpp"
#include "vanilla_collision.hpp"
#include "context_collision.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
namespace {struct World{VanillaCollision collision;uint32_t state=24982;bool owner_loaded=true;};BlockCell cell(void* p,int32_t x,int32_t y,int32_t z){auto& w=*static_cast<World*>(p);if(x==0&&y==0&&z==0)return w.collision.classify(w.state,w.owner_loaded);return {0,true,false,false};}size_t shape(void*p,uint32_t id,Box*out,size_t cap){return static_cast<World*>(p)->collision.selection(id,out,cap);}bool send(void*,const GameplayEvent&){return true;}}
int main(int argc,char**argv){assert(argc==2);World w;std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});std::array<uint8_t,32> hash{};assert(bytes.size()>44);std::copy(bytes.begin()+12,bytes.begin()+44,hash.begin());assert(w.collision.load(bytes.data(),bytes.size(),779,hash));Box b[16]{};for(uint32_t s=24970;s<=24985;++s){auto c=w.collision.classify(s);assert(c.solid&&c.selectable&&c.fluid_metadata_known);assert(w.collision.collision(s,b,16)==2&&b[1].max_y==.875);auto n=w.collision.selection(s,b,16);assert(n==((s>=24978&&s<=24981)?11u:9u));bool protrudes=false;for(size_t i=0;i<n;++i)protrudes|=b[i].max_y==1.125;assert(protrudes);assert(w.collision.selection(s,b,1)==n);}
 WorldQuery query{&w,cell,nullptr,shape};Gameplay g;g.set_emitter(send,nullptr);assert(g.spawn({1.7,-.57,.5},90,0));auto hit=g.target(query);assert(hit.hit&&hit.state==24982&&hit.block.x==0&&hit.block.y==0&&hit.block.z==0&&hit.point.y>1&&hit.point.y<1.125&&g.use_block(hit));
 assert(g.spawn({1.7,0,.5},90,32));hit=g.target(query);assert(hit.hit&&hit.block.x==0&&hit.block.y==0&&hit.point.y<1&&g.use_block(hit));
 w.owner_loaded=false;assert(!g.target(query).hit);
 std::puts("PASS exact 16 lectern collision/selection states, ordinary and protruding owner-block rays, unknown owner refused");
}
