#include "compact_queue.hpp"
#include <algorithm>
namespace mc {
bool CompactWorkQueue::can_submit(SectionPos p)const{
 std::lock_guard<MeshQueueMutex> l(lock_);
 if(stopped_)return false;
 return pending_.size()<pending_cap||std::any_of(pending_.begin(),pending_.end(),[&](const MeshJob& j){return equal(j.snapshot.pos,p);});
}
bool CompactWorkQueue::submit(MeshSnapshot&& snapshot,std::uint64_t gen,unsigned lod_merge){
 if(!snapshot.valid()||snapshot.states.capacity()>18u*18u*18u||snapshot.fluid_cells.capacity()>18u*18u*18u||snapshot.light.cells.capacity()>18u*18u*18u||!gen||(lod_merge!=1&&lod_merge!=2&&lod_merge!=4))return false;
 std::lock_guard<MeshQueueMutex> l(lock_);
 if(stopped_)return false;
 auto p=snapshot.pos;
 auto pending=std::find_if(pending_.begin(),pending_.end(),[&](const MeshJob& j){return equal(j.snapshot.pos,p);});
 auto ready=std::find_if(ready_.begin(),ready_.end(),[&](const CompactMeshResult& j){return equal(j.pos,p);});
 if((pending==pending_.end()&&pending_.size()>=pending_cap)||
    (pending!=pending_.end()&&pending->generation>=gen)||
    (ready!=ready_.end()&&ready->generation>=gen)||
    (active_&&equal(active_pos_,p)&&active_generation_>=gen))return false;
 if(active_&&equal(active_pos_,p))stale_=true;
 if(ready!=ready_.end()){ready_bytes_-=charge(*ready);ready_.erase(ready);}
 if(pending!=pending_.end())*pending={std::move(snapshot),gen,lod_merge};
 else pending_.push_back({std::move(snapshot),gen,lod_merge});
 return true;
}
bool CompactWorkQueue::take(MeshJob& job){
 std::lock_guard<MeshQueueMutex> l(lock_);
 if(stopped_||active_||pending_.empty()||ready_.size()>=ready_cap)return false;
 job=std::move(pending_.front());pending_.pop_front();
 active_=true;stale_=false;active_pos_=job.snapshot.pos;active_generation_=job.generation;active_lod_=job.lod_merge;
 return true;
}
bool CompactWorkQueue::complete(CompactMeshResult&& result){
 std::lock_guard<MeshQueueMutex> l(lock_);
 if(!active_||!equal(result.pos,active_pos_)||result.generation!=active_generation_||result.lod_merge!=active_lod_)return false;
 active_=false;
 if(stopped_||stale_)return false;
 // Incomplete mesh is still a valid result so owner can record refusal.
 // Reject oversized foreign result without corrupting accounting.
 const auto b=charge(result);
 if(result.mesh.vertices.capacity()>vertex_cap||ready_.size()>=ready_cap||b>max_ready_bytes-ready_bytes_)return false;
 ready_bytes_+=b;ready_.push_back(std::move(result));return true;
}
bool CompactWorkQueue::poll(CompactMeshResult& result){
 std::lock_guard<MeshQueueMutex> l(lock_);
 if(ready_.empty())return false;
 ready_bytes_-=charge(ready_.front());result=std::move(ready_.front());ready_.pop_front();return true;
}
void CompactWorkQueue::cancel(SectionPos p){
 std::lock_guard<MeshQueueMutex> l(lock_);
 for(auto it=pending_.begin();it!=pending_.end();)if(equal(it->snapshot.pos,p))it=pending_.erase(it);else ++it;
 if(active_&&equal(active_pos_,p))stale_=true;
 for(auto it=ready_.begin();it!=ready_.end();)if(equal(it->pos,p)){ready_bytes_-=charge(*it);it=ready_.erase(it);}else ++it;
}
void CompactWorkQueue::stop(){
 std::lock_guard<MeshQueueMutex> l(lock_);
 stopped_=true;stale_=true;pending_.clear();ready_.clear();ready_bytes_=0;
}
bool CompactWorkQueue::reset(){
 std::lock_guard<MeshQueueMutex> l(lock_);
 if(active_)return false;
 stopped_=stale_=false;pending_.clear();ready_.clear();ready_bytes_=0;return true;
}
CompactQueueStats CompactWorkQueue::stats()const{
 std::lock_guard<MeshQueueMutex> l(lock_);
 return {pending_.size(),ready_.size(),ready_bytes_,active_};
}
}
