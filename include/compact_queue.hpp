#pragma once
#include "compact_atlas.hpp"
#include "mesh_jobs.hpp"
namespace mc {
// Caller owns World and atlas; queue holds deep immutable snapshots and CPU
// results only. Fixed capacities permit predictable 124 MiB budgeting.
struct CompactMeshResult {SectionPos pos{};std::uint64_t generation=0;CompactMesh mesh;unsigned lod_merge=1;};
struct CompactQueueStats {std::size_t pending=0,ready=0,ready_bytes=0;bool active=false;};
class CompactWorkQueue {
public:
 static constexpr std::size_t pending_cap=4,ready_cap=2,vertex_cap=48000;
 static constexpr std::size_t max_ready_bytes=ready_cap*vertex_cap*sizeof(CompactVertex);
 bool can_submit(SectionPos)const;
 bool submit(MeshSnapshot&&,std::uint64_t generation,unsigned lod_merge=1);
 bool take(MeshJob&);
 bool complete(CompactMeshResult&&);
 bool poll(CompactMeshResult&);
 void cancel(SectionPos);
 void stop();
 bool reset();
 CompactQueueStats stats()const;
private:
 static bool equal(SectionPos a,SectionPos b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
 static std::size_t charge(const CompactMeshResult& r){return r.mesh.vertices.capacity()*sizeof(CompactVertex);}
 mutable MeshQueueMutex lock_;
 std::deque<MeshJob> pending_;
 std::deque<CompactMeshResult> ready_;
 bool stopped_=false,active_=false,stale_=false;
 SectionPos active_pos_{};
 std::uint64_t active_generation_=0;unsigned active_lod_=1;
 std::size_t ready_bytes_=0;
};
}
