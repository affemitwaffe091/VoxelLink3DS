#include "piston_visual_tracker.hpp"
#include <cmath>
namespace mc {
size_t PistonVisualTracker::marked()const noexcept{size_t count=0;for(const auto* groups:{&flight_,&resident_})for(const auto& row:*groups)count+=row.second.marks.size();return count;}
bool PistonVisualTracker::replace(const std::vector<PistonVisualInstance>& instances,std::vector<BlockPos>& output){
 if(instances.size()>capacity)return false;
 std::map<Key,PistonVisualInstance> next;
 for(const auto& e:instances){if(!moving_piston_state779(e.state)||e.plan.count<1||e.plan.count>2||!World::valid_position(section_position(e.pos.x,e.pos.y,e.pos.z)))return false;for(unsigned i=0;i<e.plan.count;++i){if(!e.plan.parts[i].state||moving_piston_state779(e.plan.parts[i].state))return false;for(float d:e.plan.parts[i].offset)if(!std::isfinite(d)||std::abs(d)>1.f)return false;}if(!next.emplace(key(e.pos),e).second)return false;}
 std::vector<BlockPos> changed;for(const auto& row:wanted_){auto i=next.find(row.first);if(i==next.end()||i->second.state!=row.second.state)changed.push_back(row.second.pos);}for(const auto& row:next){auto i=wanted_.find(row.first);if(i==wanted_.end()||i->second.state!=row.second.state)changed.push_back(row.second.pos);}wanted_.swap(next);output.swap(changed);return true;
}
bool PistonVisualTracker::capture(MeshSnapshot& snapshot,uint64_t generation){
 if(!snapshot.valid()||!generation||flight_.count(snapshot.pos)||flight_.size()>=marked_capacity||marked()>=marked_capacity)return false;
 Flight next;next.generation=generation;std::vector<size_t> hide;const auto current=marked();
 for(const auto& row:wanted_){const auto& e=row.second;const int64_t x=int64_t(e.pos.x)-int64_t(snapshot.pos.x)*16,y=int64_t(e.pos.y)-int64_t(snapshot.pos.y)*16,z=int64_t(e.pos.z)-int64_t(snapshot.pos.z)*16;
  if(x< -1||x>16||y< -1||y>16||z< -1||z>16)continue;
  const size_t index=(size_t(y+1)*18+size_t(z+1))*18+size_t(x+1);if(snapshot.states[index]!=e.state)continue;
  const bool center=x>=0&&x<16&&y>=0&&y<16&&z>=0&&z<16;
  if(center){if(current+next.marks.size()>=marked_capacity)continue;next.marks.push_back({e.pos,e.state});}
  hide.push_back(index);
 }
 // Store matching generation before mutation. Unknown/no NBT remains original.
 if(!flight_.emplace(snapshot.pos,std::move(next)).second)return false;
 for(auto i:hide){snapshot.states[i]=0;if(!snapshot.fluid_cells.empty())snapshot.fluid_cells[i]={};}return true;
}
bool PistonVisualTracker::publish(SectionPos section,uint64_t generation){auto i=flight_.find(section);if(i==flight_.end()||i->second.generation!=generation)return false;if(i->second.marks.empty())resident_.erase(section);else resident_[section]=std::move(i->second);flight_.erase(i);return true;}
bool PistonVisualTracker::reject(BlockPos p){return wanted_.erase(key(p))!=0;}
std::vector<PistonVisualInstance> PistonVisualTracker::drawable(const World& world)const{
 std::vector<PistonVisualInstance> out;out.reserve(capacity);
 for(const auto& section:resident_)for(const auto& mark:section.second.marks){auto i=wanted_.find(key(mark.pos));if(i==wanted_.end()||i->second.state!=mark.state||!world.has_section(section.first)||world.block(mark.pos.x,mark.pos.y,mark.pos.z)!=mark.state)continue;out.push_back(i->second);if(out.size()>=capacity)return out;}
 return out;
}
}
