#include "bedrock_actors.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace mc;
int main(){
    Gameplay gameplay;
    BedrockActorAdapter actors(gameplay);
    constexpr uint64_t a=0xfedcba9800000007ull,b=7,session=2;
    assert(actors.begin(session));
    assert(actors.spawn(session,a,3,{1,2,3},90,0));
    assert(actors.spawn(session,b,4,{4,5,6},0,0));
    assert(!actors.spawn(session,a,3,{1,2,3},0,0));
    int32_t ia=0,ib=0;uint64_t reverse=0;
    assert(actors.local(session,a,ia)&&actors.local(session,b,ib)&&ia!=ib);
    assert(actors.runtime(session,ia,reverse)&&reverse==a);
    assert(!actors.update(session+1,a,{2,3,4},0,0));
    assert(!actors.update(session,a,{std::numeric_limits<double>::quiet_NaN(),0,0},0,0));
    assert(actors.update(session,a,{2,3,4},45,0));
    assert(gameplay.entities()[0].position.x==2&&gameplay.entities()[0].type==3);
    assert(actors.remove(session,a)&&!actors.local(session,a,ia));
    assert(!actors.update(session,a,{0,0,0},0,0));
    assert(actors.spawn(session,a,5,{0,1,2},0,0));
    int32_t next=0;assert(actors.local(session,a,next)&&next!=ia&&next!=ib);
    for(size_t n=0;n<Gameplay::max_entities-2;++n)
        assert(actors.spawn(session,100+n,1,{0,0,0},0,0));
    assert(!actors.spawn(session,999,1,{0,0,0},0,0));
    assert(gameplay.entities().size()==Gameplay::max_entities);
    actors.clear();
    assert(gameplay.entities().empty()&&!actors.begin(session));
    assert(actors.begin(session+1));
    assert(!actors.spawn(session,a,1,{0,0,0},0,0));
    std::cout<<"decoded actor runtime IDs -> shared Gameplay bounded stable handles PASS\n";
}
