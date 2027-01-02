#include "entity_target_bounds.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
static bool near(double a,double b){return std::abs(a-b)<1e-5;}
int main(){Box b{};
    assert(entity_target_facts779(30)->metadata_index==16);
    assert(resolve_entity_target779(30,0,1,0,b)&&near(b.max_x,.45)&&near(b.max_y,1.4));
    assert(resolve_entity_target779(30,0,1,1,b)&&near(b.max_x,.225)&&near(b.max_y,.7));
    assert(!resolve_entity_target779(30,0,1,-1,b)&&!resolve_entity_target779(30,2,1,0,b));
    assert(resolve_entity_target779(156,0,1,1,b)&&near(b.max_x,.245)&&near(b.max_y,.98));
    assert(entity_target_facts779(104)->metadata_index==17);
    assert(resolve_entity_target779(5,0,1,1,b)&&near(b.max_y,.9875)&&!resolve_entity_target779(5,0,1,16,b));
    assert(resolve_entity_target779(92,0,1,0,b)&&near(b.max_x,.6875)&&near(b.max_y,.5625));
    assert(!resolve_entity_target779(92,0,2,0,b));
    assert(resolve_entity_target779(145,0,.5,0,b)&&near(b.max_y,.975));
    assert(resolve_entity_target779(147,0,1,0,b)&&!resolve_entity_target779(147,0,1,1,b));
    assert(!resolve_entity_target779(3,0,1,0,b)&&!resolve_entity_target779(999,0,1,0,b));
    size_t count=0;for(uint32_t i=0;i<163;++i)if(entity_target_facts779(i))++count;assert(count==98);
    std::puts("PASS exact reviewed 98 standing mob/vehicle targets, adult/baby/marker/scale, unknown fail closed");
}
