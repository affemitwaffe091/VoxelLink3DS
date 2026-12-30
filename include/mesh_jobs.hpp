#pragma once
#include "mesh.hpp"
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#ifdef __3DS__
#include <3ds.h>
#endif

namespace mc {
#ifdef __3DS__
// libctru LightLock keeps ownership entirely within our process, avoids relying
// on console pthread link behavior.
class MeshQueueMutex {
public:
    MeshQueueMutex(){LightLock_Init(&lock_);}
    void lock(){LightLock_Lock(&lock_);}
    void unlock(){LightLock_Unlock(&lock_);}
private: LightLock lock_{};
};
#else
using MeshQueueMutex = std::mutex;
#endif
struct MeshJob { MeshSnapshot snapshot; std::uint64_t generation=0; unsigned lod_merge=1; };
struct MeshResult { SectionPos pos{}; std::uint64_t generation=0; Mesh mesh; };
enum class MeshPublish { published, stale, over_budget, invalid };
// Bounded producer/worker/consumer mailbox, one worker at a time.
// The main thread captures immutable snapshots before mutating World, assigns
// monotonic generations (including neighbor changes), submits and consumes.
// A worker calls take(), runs build_snapshot_mesh outside the mutex, then
// complete(). Caller validates publication generation before uploading.
// No GPU operations or World access on the worker. Join worker before destroy.
class MeshJobQueue {
public:
    explicit MeshJobQueue(std::size_t pending_cap=12,std::size_t ready_cap=4,
        std::size_t ready_bytes=6u*1024u*1024u)
        : pending_cap_(pending_cap),ready_cap_(ready_cap),ready_budget_(ready_bytes){}
    MeshJobQueue(const MeshJobQueue&)=delete;
    MeshJobQueue& operator=(const MeshJobQueue&)=delete;
    MeshJobQueue(MeshJobQueue&&)=delete;
    MeshJobQueue& operator=(MeshJobQueue&&)=delete;
    bool submit(MeshJob&& job);
    bool take(MeshJob& job);
    MeshPublish complete(MeshResult&& result);
    bool pop(MeshResult& result);
    void cancel(SectionPos pos);
    void stop();
    std::size_t pending() const;
    std::size_t ready_bytes() const;
private:
    static bool equal(SectionPos a,SectionPos b) noexcept {return a.x==b.x&&a.y==b.y&&a.z==b.z;}
    static std::size_t charge(const MeshResult& r) noexcept {return r.mesh.vertices.capacity()*sizeof(MeshVertex);}
    mutable MeshQueueMutex m_;
    std::deque<MeshJob> pending_;
    std::deque<MeshResult> ready_;
    std::size_t pending_cap_,ready_cap_,ready_budget_,ready_bytes_=0;
    bool stopped_=false,active_=false,active_stale_=false;
    SectionPos active_pos_{};
    std::uint64_t active_generation_=0;
};
}
