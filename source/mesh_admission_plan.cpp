#include "mesh_admission_plan.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
namespace mc {
MeshAdmissionPlan plan_mesh_admission(const std::map<SectionPos,size_t>& resident,
 SectionPos target,size_t demand,size_t current,size_t cap,size_t free,
 const MeshWorkRegion& region,const ViewCamera& cam,bool fixed_radius,const ViewCamera* predicted,unsigned max_victims){
    MeshAdmissionPlan plan{};
    if(!World::valid_position(target)||!max_victims||max_victims>32||current>cap||
       demand>cap||demand>std::numeric_limits<size_t>::max()-mesh_linear_guard)return plan;
    size_t accounted=0;
    for(const auto& row:resident){
        if(!row.second||row.second>current-accounted)return plan;
        accounted+=row.second;
    }
    const auto old=resident.find(target);
    if(!demand||(old!=resident.end()&&old->second>=demand)||
       (mesh_linear_admissible(demand,current,cap,free)&&mesh_section_admissible(resident.size(),old!=resident.end()))){
        plan.state=AdmissionState::ready;return plan;
    }
    plan.state=AdmissionState::blocked;
    const auto cap_deficit=demand>cap-current?demand-(cap-current):0;
    const auto need=demand+mesh_linear_guard;
    const auto free_deficit=need>free?need-free:0;
    plan.required_retire_bytes=std::max(cap_deficit,free_deficit);
    const bool section_deficit=old==resident.end()&&resident.size()>=max_resident_mesh_sections;
    auto outside=[&](SectionPos p){return p.x<region.min.x||p.x>region.max.x||p.y<region.min.y||p.y>region.max.y||p.z<region.min.z||p.z>region.max.z;};
    // Fixed-radius controls never evict for admission. Adaptive mode protects
    // every resident of the caller's full near region, and only admits a
    // near-target by evicting outside that same region.
    if(fixed_radius||outside(target))return plan;
    SectionFrustum fr,preview;fr.initialize(cam);if(predicted)preview.initialize(*predicted);
    struct Candidate{SectionPos p;size_t bytes;unsigned tier;double distance;};
    auto preferred=[](const Candidate&a,const Candidate&b){
        if(a.tier!=b.tier)return a.tier<b.tier;
        if(a.distance!=b.distance)return a.distance>b.distance;
        return a.p<b.p;
    };
    std::vector<Candidate> options;options.reserve(max_victims);
    for(const auto& row:resident){
        const auto p=row.first;++plan.considered;
        if(!outside(p))continue;
        // Outside near: off-current-and-predicted view first, then predicted
        // only, then currently visible; all tiers are explicit adaptive losses.
        unsigned tier=fr.visible(p)?2u:predicted&&preview.visible(p)?1u:0u;
        Candidate candidate{p,row.second,tier,section_distance_squared(p,cam)};
        auto at=std::lower_bound(options.begin(),options.end(),candidate,preferred);
        if(options.size()==max_victims){
            if(at==options.end())continue;
            // Keep at most max_victims candidates, no large temporary sort.
            auto index=size_t(at-options.begin());options.pop_back();at=options.begin()+index;
        }
        options.insert(at,candidate);
    }
    for(const auto& option:options){
        if(plan.victims.size()>=max_victims)break;
        plan.victims.push_back(option.p);plan.planned_retire_bytes+=option.bytes;
        if(plan.planned_retire_bytes>=plan.required_retire_bytes&&(!section_deficit||!plan.victims.empty())){
            plan.state=AdmissionState::retire_then_try;return plan;
        }
    }
    // Never partially retire for an impossible admission.
    plan.victims.clear();plan.planned_retire_bytes=0;return plan;
}
}
