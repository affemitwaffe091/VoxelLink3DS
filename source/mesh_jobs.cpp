#include "mesh_jobs.hpp"
#include <algorithm>
namespace mc {
bool MeshJobQueue::submit(MeshJob&& job) {
    std::lock_guard<MeshQueueMutex> l(m_);
    if(stopped_||!job.snapshot.valid()||(job.snapshot.states.capacity()>18u*18u*18u||job.snapshot.fluid_cells.capacity()>18u*18u*18u||job.snapshot.light.cells.capacity()>18u*18u*18u)||!job.generation) return false;
    auto pos=job.snapshot.pos;
    auto it=std::find_if(pending_.begin(),pending_.end(),[&](const MeshJob& j){return equal(j.snapshot.pos,pos);});
    if(it!=pending_.end()&&it->generation>=job.generation) return false;
    if(active_&&equal(active_pos_,pos)&&active_generation_>=job.generation) return false;
    for(const auto& r:ready_) if(equal(r.pos,pos)&&r.generation>=job.generation) return false;
    if(it==pending_.end()&&pending_.size()>=pending_cap_) return false;
    for(auto jt=ready_.begin();jt!=ready_.end();){
        if(equal(jt->pos,pos)){ready_bytes_-=charge(*jt);jt=ready_.erase(jt);} else ++jt;
    }
    if(active_&&equal(active_pos_,pos)) active_stale_=true;
    if(it==pending_.end()) pending_.push_back(std::move(job));else *it=std::move(job);
    return true;
}
bool MeshJobQueue::take(MeshJob& job) {
    std::lock_guard<MeshQueueMutex> l(m_);
    if(stopped_||active_||pending_.empty()) return false;
    job=std::move(pending_.front());pending_.pop_front();
    active_=true;active_stale_=false;
    active_pos_=job.snapshot.pos;active_generation_=job.generation;
    return true;
}
MeshPublish MeshJobQueue::complete(MeshResult&& result) {
    std::lock_guard<MeshQueueMutex> l(m_);
    if(!active_||!equal(active_pos_,result.pos)||active_generation_!=result.generation)
        return MeshPublish::invalid;
    active_=false;
    if(stopped_||active_stale_) return MeshPublish::stale;
    const auto bytes=charge(result);
    if(bytes>ready_budget_||ready_bytes_>ready_budget_-bytes||ready_.size()>=ready_cap_)
        return MeshPublish::over_budget;
    ready_bytes_+=bytes;ready_.push_back(std::move(result));
    return MeshPublish::published;
}
bool MeshJobQueue::pop(MeshResult& result) {
    std::lock_guard<MeshQueueMutex> l(m_);
    if(ready_.empty()) return false;
    ready_bytes_-=charge(ready_.front());result=std::move(ready_.front());ready_.pop_front();
    return true;
}
void MeshJobQueue::cancel(SectionPos pos) {
    std::lock_guard<MeshQueueMutex> l(m_);
    for(auto it=pending_.begin();it!=pending_.end();)
        if(equal(it->snapshot.pos,pos))it=pending_.erase(it);else ++it;
    for(auto it=ready_.begin();it!=ready_.end();)
        if(equal(it->pos,pos)){ready_bytes_-=charge(*it);it=ready_.erase(it);}else ++it;
    if(active_&&equal(active_pos_,pos))active_stale_=true;
}
void MeshJobQueue::stop() {
    std::lock_guard<MeshQueueMutex> l(m_);
    stopped_=true;active_stale_=true;pending_.clear();ready_.clear();ready_bytes_=0;
}
std::size_t MeshJobQueue::pending() const {std::lock_guard<MeshQueueMutex> l(m_);return pending_.size();}
std::size_t MeshJobQueue::ready_bytes() const {std::lock_guard<MeshQueueMutex> l(m_);return ready_bytes_;}
}
