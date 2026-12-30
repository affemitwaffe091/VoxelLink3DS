#include "mesh_admission_plan.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <vector>
using namespace mc;
static bool same(SectionPos a,SectionPos b){return !(a<b)&&!(b<a);}
int main(){
    const SectionPos target{0,0,0};
    std::map<SectionPos,size_t> resident{{target,100},{{4,0,4},2000},{{-4,-3,-4},2200},{{5,0,0},300},{{-5,0,0},300},{{0,0,8},400}};
    size_t current=1000;for(auto p:resident)current+=p.second;
    const size_t demand=700,cap=current+500,free=mesh_linear_guard+200;
    MeshWorkRegion near{{-4,-3,-4},{4,3,4}};
    ViewCamera cam;cam.x=8;cam.y=8;cam.z=8;cam.far_z=200;ViewCamera predicted=cam;predicted.yaw=3.141592653589793;
    auto fixed=plan_mesh_admission(resident,target,demand,current,cap,free,near,cam,true,&predicted);
    assert(fixed.state==AdmissionState::blocked&&fixed.victims.empty());
    auto far=plan_mesh_admission(resident,{5,0,2},demand,current,cap,free,near,cam,false,&predicted);
    assert(far.state==AdmissionState::blocked&&far.victims.empty());
    auto reuse=plan_mesh_admission(resident,target,50,current,cap,free,near,cam,true);
    assert(reuse.state==AdmissionState::ready&&reuse.victims.empty());
    auto plan=plan_mesh_admission(resident,target,demand,current,cap,free,near,cam,false,&predicted);
    assert(plan.state==AdmissionState::retire_then_try&&plan.required_retire_bytes==500&&plan.planned_retire_bytes>=500);
    size_t released=0;for(auto p:plan.victims){assert(!same(p,target)&& (std::abs(p.x)>4||std::abs(p.y)>3||std::abs(p.z)>4));released+=resident.at(p);}
    assert(released==plan.planned_retire_bytes&&mesh_linear_admissible(demand,current-released,cap,free+released));
    auto insufficient=plan_mesh_admission(resident,target,demand,current,cap,free,near,cam,false,&predicted,1);
    assert(insufficient.state==AdmissionState::blocked&&insufficient.victims.empty()&&insufficient.planned_retire_bytes==0);
    // Exhaustive near-region coverage may use all budget; do not cannibalize it.
    auto onlynear=resident;for(auto it=onlynear.begin();it!=onlynear.end();)if(std::abs(it->first.x)>4||std::abs(it->first.z)>4)it=onlynear.erase(it);else ++it;
    auto impossible=plan_mesh_admission(onlynear,target,demand,current,cap,free,near,cam,false);
    assert(impossible.state==AdmissionState::blocked&&impossible.victims.empty());
    uint32_t seed=8721;
    auto random=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};
    size_t accepted=0,blocked=0;
    for(unsigned test=0;test<100;++test){
        std::map<SectionPos,size_t> rows;
        size_t used=1000;
        for(int x=-8;x<=8;++x)for(int z=-8;z<=8;++z){
            auto bytes=size_t(100+random()%1000);rows.emplace(SectionPos{x,0,z},bytes);used+=bytes;
        }
        size_t bytes=1000+random()%12000, limit=used+500, avail=mesh_linear_guard+100;
        unsigned limit_victims=1+random()%32;
        ViewCamera view=cam;view.yaw=double(random()%628)/100.;
        ViewCamera future=view;future.yaw+=.6;
        auto got=plan_mesh_admission(rows,target,bytes,used,limit,avail,near,view,false,&future,limit_victims);
        SectionFrustum fr,pred;fr.initialize(view);pred.initialize(future);
        struct Entry{SectionPos p;size_t bytes;unsigned tier;double distance;};
        std::vector<Entry> oracle;
        for(auto row:rows)if(std::abs(row.first.x)>4||std::abs(row.first.z)>4)
            oracle.push_back({row.first,row.second,fr.visible(row.first)?2u:pred.visible(row.first)?1u:0u,section_distance_squared(row.first,view)});
        std::sort(oracle.begin(),oracle.end(),[](auto a,auto b){
            if(a.tier!=b.tier)return a.tier<b.tier;
            if(a.distance!=b.distance)return a.distance>b.distance;
            return a.p<b.p;});
        size_t expected=0,actual=0,required=bytes-100;
        if(rows.at(target)>=bytes){assert(got.state==AdmissionState::ready);continue;}
        for(;expected<limit_victims&&actual<required;++expected)actual+=oracle[expected].bytes;
        if(actual<required){
            assert(got.state==AdmissionState::blocked&&got.victims.empty());++blocked;
        }else{
            assert(got.state==AdmissionState::retire_then_try&&got.victims.size()==expected&&got.planned_retire_bytes==actual);
            for(size_t i=0;i<expected;++i)assert(same(got.victims[i],oracle[i].p));
            assert(mesh_linear_admissible(bytes,used-actual,limit,avail+actual));++accepted;
        }
    }
    std::printf("100 bounded top-k admission routes: %zu admitted, %zu blocked, exact exhaustive ranked victim oracle PASS\n",accepted,blocked);
    std::printf("admission: required=%zu planned=%zu victims=%zu full near4 protected; no fixed/far/partial eviction PASS\n",plan.required_retire_bytes,plan.planned_retire_bytes,plan.victims.size());
}
