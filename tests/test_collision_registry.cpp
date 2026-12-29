#include "collision_registry.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <cmath>
#include <algorithm>

using namespace mc;
struct WorldFixture {CollisionRegistry* table;};
BlockCell cell(void* user,int32_t x,int32_t y,int32_t z){
    auto&r=*static_cast<WorldFixture*>(user)->table;
    uint32_t s=0;
    if(y==0)s=1;
    else if(y==1&&z==1&&x==0)s=5;
    else if(y==1&&z==2&&x==0)s=2;
    else if(y>=1&&y<=3&&z==4&&std::abs(x)<2)s=7;
    return r.classify(s);
}
size_t collider(void* user,uint32_t state,Box* boxes,size_t cap){
    return static_cast<WorldFixture*>(user)->table->shapes(state,boxes,cap);
}
int main(int argc,char**argv){
    assert(argc==2);
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
    CollisionRegistry registry;
    assert(!registry.load(bytes.data(),bytes.size(),780));
    assert(registry.load(bytes.data(),bytes.size(),779));
    assert(registry.protocol()==779&&registry.state_count()==10);
    auto air=registry.classify(0);assert(air.loaded&&!air.solid&&!air.selectable&&registry.exact_collision(0));
    auto stone=registry.classify(1);assert(stone.loaded&&stone.solid&&stone.selectable);
    auto bloom=registry.classify(5);assert(!bloom.solid&&bloom.selectable);
    Box b[8];assert(registry.shapes(2,b,8)==1&&b[0].max_y==.5);
    assert(registry.shapes(3,b,8)==1&&b[0].min_y==.5);
    assert(registry.shapes(4,b,8)==1&&b[0].max_y==1);
    auto unsupported=registry.classify(6);assert(unsupported.solid&&unsupported.selectable&&!registry.exact_collision(6));
    assert(registry.shapes(6,b,8)==1&&b[0].max_y==1); // conservative fallback
    for(auto s:{7u,8u,10000000u}){
        auto missing=registry.classify(s);assert(missing.solid&&!missing.selectable&&!registry.exact_collision(s));
        assert(registry.shapes(s,b,8)==1&&b[0].max_y==1);
    }
    assert(registry.shapes(9,b,8)==2);
    assert(registry.shapes(9,b,1)==2); // no partial copy
    assert(!registry.classify(1,false).loaded);
    // Wrong version, length, count, entry, range, geometry all rejected transactionally.
    assert(!registry.load(bytes.data(),bytes.size()-1,779));
    auto broken=bytes;broken[20]=1;assert(!registry.load(broken.data(),broken.size(),779));
    broken=bytes;broken[24]=0xfe;broken[25]=0x3f;assert(!registry.load(broken.data(),broken.size(),779));
    broken=bytes;broken[24+20+8]=0xff;assert(!registry.load(broken.data(),broken.size(),779));
    broken=bytes;broken.back()=0xff;assert(!registry.load(broken.data(),broken.size(),779));
    assert(registry.protocol()==779&&registry.shapes(2,b,8)==1&&b[0].max_y==.5);
    // Actual gameplay must walk through a known non-colliding state, step on a slab,
    // and stop at an unknown conservative barrier without exposing that state as a target.
    WorldFixture fixture{&registry};WorldQuery world{&fixture,cell,collider};
    Gameplay gp;Input forward{};forward.forward=1;
    assert(gp.spawn({.5,1,.5},0,0));
    double peak_y=gp.player().position.y;
    for(int tick=0;tick<40;++tick){assert(gp.update(.05,forward,world)==1);peak_y=std::max(peak_y,gp.player().position.y);}
    assert(std::abs(gp.player().position.z-3.7)<1e-6&&std::abs(peak_y-1.5)<1e-6&&!gp.target(world).hit);
    std::printf("PASS versioned collision registry %zu states, %zu bytes compact storage, %zu file bytes\n",
       registry.state_count(),registry.storage_bytes(),bytes.size());
    registry.clear();assert(registry.protocol()==0&&registry.state_count()==0&&registry.classify(0).solid);
}
