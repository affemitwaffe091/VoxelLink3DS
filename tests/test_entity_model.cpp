#include "entity_model.hpp"
#include "demo_entities.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <chrono>
#include <cstdio>
using namespace mc;
int main(){
    EntityState item;item.id=77;item.visual_position={2,4,6};item.visual_yaw=45;
    auto unknown=entity_proxy(nullptr,item);assert(unknown.id==77&&unknown.width==.30f&&unknown.height==.30f&&!unknown.articulated);
    auto drop=entity_proxy("minecraft:item",item);assert(drop.width==.25f&&drop.height==.25f&&!drop.articulated);
    assert(proxy_contains_camera(drop,{2,4.14,6}));assert(!proxy_contains_camera(drop,{2,5.62,6}));
    assert(proxy_contains_camera(drop,{2.16,4.2,6}));assert(!proxy_contains_camera(drop,{2.17,4.2,6}));
    auto zombie=entity_proxy("minecraft:zombie",item);assert(zombie.articulated&&std::abs(zombie.height-1.95f)<.001f);
    assert(proxy_contains_camera(zombie,{2,5.62,6}));assert(!proxy_contains_camera(zombie,{2,6,6}));
    auto cow=entity_proxy("minecraft:cow",item);assert(std::abs(cow.width-.9f)<.001f&&std::abs(cow.height-1.4f)<.001f&&!cow.articulated);
    assert(entity_proxy("minecraft:ender_dragon",item).width>5.);
    assert(!entity_proxy("malicious:zombie",item).articulated);assert(!entity_proxy("minecraft:item_extra",item).articulated);
    std::array<EntityModelInput,96> in{};std::array<EntityPart,256> out{};
    in[0]={{2,0,0},.6f,1.8f,0,1,0x44aaccff,1,true,true};
    in[1]={{16,0,0},.6f,1.8f,90,1,0x44aaccff,2,true,true};
    in[2]={{30,0,0},.6f,1.8f,0,1,0x44aaccff,3,true,true};
    in[3]={{1,0,0},.6f,1.8f,0,1,0x44aaccff,4,false,true};
    in[4].position={50,0,0};in[5].width=-1;
    EntityModelStats stats;
    auto n=build_entity_parts(in.data(),6,{},out.data(),out.size(),stats);
    assert(n==11&&stats.near_count==1&&stats.mid_count==1&&stats.far_count==2&&stats.culled==1&&stats.invalid==1);
    assert(out[0].id==4&&out[0].detail==EntityDetail::far);
    assert(out[3].position.z!=out[4].position.z); // opposing limb stride
    n=build_entity_parts(in.data(),4,{},out.data(),4,stats);assert(n==4&&stats.far_count==4);
    n=build_entity_parts(in.data(),4,{},out.data(),2,stats);assert(n==2&&stats.budget_dropped==2&&out[0].id==4&&out[1].id==1);
    std::array<DemoEntity,96> demo{};
    auto start=std::chrono::steady_clock::now();size_t parts=0;
    for(unsigned t=0;t<10000;++t){
        sample_demo_entities(t*16,{8,9,8},demo.data(),demo.size());
        for(size_t i=0;i<demo.size();++i){auto&e=demo[i];in[i]={e.position,e.width,e.height,e.yaw,e.pose,e.color,int32_t(i),true,true};}
        n=build_entity_parts(in.data(),in.size(),{8,9,8},out.data(),out.size(),stats);
        assert(n<=256&&stats.near_count+stats.mid_count+stats.far_count==96);parts+=n;
    }
    auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/10000.;
    std::printf("PASS bounded 96-entity LOD/animation workload: %.3f us/frame host, parts=%zu\n",us,parts);
}
