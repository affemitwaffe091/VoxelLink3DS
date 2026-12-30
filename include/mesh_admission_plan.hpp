#pragma once
#include "mesh_work_priority.hpp"
#include "mesh_admission.hpp"
namespace mc {
enum class AdmissionState {ready,retire_then_try,blocked,invalid};
struct MeshAdmissionPlan {
    AdmissionState state=AdmissionState::invalid;
    std::vector<SectionPos> victims;
    size_t required_retire_bytes=0,planned_retire_bytes=0,considered=0;
};
// Sizes are actual allocated VBO capacities, not logical vertices. Current
// includes immutable shared index bytes. Does not allocate, mutate or fence.
MeshAdmissionPlan plan_mesh_admission(const std::map<SectionPos,size_t>& resident,
 SectionPos target,size_t demand,size_t current,size_t cap,size_t linear_free,
 const MeshWorkRegion& protected_near,const ViewCamera&,bool fixed_radius,
 const ViewCamera* predicted=nullptr,unsigned max_victims=16);
}
