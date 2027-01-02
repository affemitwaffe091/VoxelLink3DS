#pragma once
#include "block_entity_visuals.hpp"
#include "gameplay.hpp"
#include "mesh.hpp"
#include <map>
namespace mc {
constexpr bool moving_piston_state779(BlockState state){return state>=3801&&state<3813;} // exact matching registry range
struct PistonVisualInstance {BlockPos pos{};BlockState state=0;MovingPistonPlan plan{};};
// Only renderer-owned captures omit diagnostic moving-piston geometry, and
// only when actual parsed carried state exists and can be presented. Dynamic
// draw is admitted once the matching immutable mesh is published, not before.
class PistonVisualTracker {
 using Key=std::array<int32_t,3>;
 struct Mark {BlockPos pos{};BlockState state=0;};
 struct Flight {uint64_t generation=0;std::vector<Mark> marks;};
 std::map<Key,PistonVisualInstance> wanted_;
 std::map<SectionPos,Flight> flight_,resident_;
 static Key key(BlockPos p){return {p.x,p.y,p.z};}
 size_t marked()const noexcept;
public:
 static constexpr size_t capacity=8,marked_capacity=64;
 // Input already passed actual type/registry/world/material readiness gates.
 // Returns positions whose geometry omission changed; progress-only updates
 // don't force another section rebuild. Transactional invalid input refusal.
 bool replace(const std::vector<PistonVisualInstance>&,std::vector<BlockPos>& changed);
 bool capture(MeshSnapshot&,uint64_t generation); // generation unique, owner only
 bool publish(SectionPos,uint64_t generation); // only actual worker mesh upload success
 void cancel(SectionPos p){flight_.erase(p);}
 void retire(SectionPos p){flight_.erase(p);resident_.erase(p);}
 void clear(){wanted_.clear();flight_.clear();resident_.clear();}
 bool reject(BlockPos);
 std::vector<PistonVisualInstance> drawable(const World&)const;
};
}
