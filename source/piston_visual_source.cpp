#include "piston_visual_source.hpp"
#include "vanilla_blockstate_names.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
bool resolve(std::string_view name,const std::vector<PistonStateProperty>& props,bool exact_default,uint32_t& out,const void*){if(exact_default)return canonical_default_blockstate_779(name,out);std::vector<BlockStatePropertyView> views;views.reserve(props.size());for(const auto& p:props)views.push_back({p.key,p.value});return canonical_blockstate_id_779(name,views,out);}
}
std::vector<PistonVisualInstance> collect_moving_piston_visuals779(const BlockEntityStore779::Records& records,const ModRegistry& registry,const LocalVisualTypes& local,const World& world,const FullVanillaMaterials& materials,Vec3 eye){
 struct Entry {double distance;PistonVisualInstance instance;};std::vector<Entry> candidates;candidates.reserve(PistonVisualTracker::capacity);
 if(!std::isfinite(eye.x)||!std::isfinite(eye.y)||!std::isfinite(eye.z))return {};
 for(const auto& row:records){const auto& e=row.second;const auto* named=registry.find_id("minecraft:block_entity_type",e.type);const char* type=named?named->name.c_str():local.name("minecraft:block_entity_type",e.type);if(!type||std::string_view(type)!="minecraft:piston"||!e.tag_retained||e.tag.empty()||!world.has_section(section_position(e.x,e.y,e.z)))continue;
  const double dx=e.x+.5-eye.x,dy=e.y+.5-eye.y,dz=e.z+.5-eye.z,d=dx*dx+dy*dy+dz*dz;if(d>32.*32.||(candidates.size()==PistonVisualTracker::capacity&&d>=candidates.back().distance))continue;
  PistonVisualInstance instance;instance.pos={e.x,e.y,e.z};instance.state=world.block(e.x,e.y,e.z);if(!moving_piston_state779(instance.state))continue;
  MovingPistonVisual visual;if(!decode_moving_piston_visual(e.tag.data(),e.tag.size(),visual)||!plan_moving_piston_visual(visual,resolve,nullptr,instance.plan))continue;
  bool known=true;for(unsigned i=0;i<instance.plan.count;++i){const auto state=instance.plan.parts[i].state;known&=materials.has_asset(state)&&!materials.invisible_model(state)&&!moving_piston_state779(state);}
  if(!known)continue;
  auto where=std::upper_bound(candidates.begin(),candidates.end(),d,[](double a,const Entry& b){return a<b.distance;});candidates.insert(where,{d,std::move(instance)});if(candidates.size()>PistonVisualTracker::capacity)candidates.pop_back();
 }
 std::vector<PistonVisualInstance> out;out.reserve(candidates.size());for(auto& row:candidates)out.push_back(std::move(row.instance));return out;
}
}
