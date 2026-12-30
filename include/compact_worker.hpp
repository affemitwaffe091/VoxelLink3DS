#pragma once
#include "compact_queue.hpp"
#ifdef __3DS__
#include <3ds.h>
#include <atomic>
namespace mc {
// Four queued immutable snapshots, one active build and two ready results.
// Atlas and callback contexts must remain immutable and alive until stop().
class CompactWorker {
public:
 CompactWorker()=default;
 CompactWorker(const CompactWorker&)=delete;
 CompactWorker& operator=(const CompactWorker&)=delete;
 bool start(const TextureAtlas&,BlockStyleResolver=nullptr,void* style_ctx=nullptr,
            FaceTileResolver=nullptr,void* tile_ctx=nullptr,std::uint32_t fallback=0,AtlasGeometryResolver geometry=nullptr,void* geometry_ctx=nullptr,
            AtlasAlphaResolver alpha=nullptr,void* alpha_ctx=nullptr,AtlasTintResolver tint=nullptr,void* tint_ctx=nullptr,AtlasUVResolver uv_resolve=nullptr,void* uv_ctx=nullptr,const BiomeTintTable* biomes=nullptr,AtlasBiomeKindResolver kind=nullptr,void* kind_ctx=nullptr);
 bool can_submit(SectionPos p)const{return thread_&&queue_.can_submit(p);}
 bool submit(MeshSnapshot&&,std::uint64_t generation,unsigned lod_merge=1);
 bool poll(CompactMeshResult&);
 void cancel(SectionPos);
 void stop();
 int core()const{return core_;}
 CompactQueueStats stats()const{return queue_.stats();}
private:
 static void entry(void*);
 void run();
 Thread thread_=nullptr;int core_=-1;
 LightEvent wake_{};
 std::atomic<bool> stopping_{false};
 CompactWorkQueue queue_;
 const TextureAtlas* atlas_=nullptr;BlockStyleResolver style_=nullptr;FaceTileResolver tile_=nullptr;
 AtlasGeometryResolver geometry_=nullptr;AtlasAlphaResolver alpha_=nullptr;void* geometry_ctx_=nullptr;void* alpha_ctx_=nullptr;
 AtlasTintResolver tint_=nullptr;void* tint_ctx_=nullptr;AtlasUVResolver uv_resolve_=nullptr;void* uv_ctx_=nullptr;
 const BiomeTintTable* biomes_=nullptr;AtlasBiomeKindResolver kind_=nullptr;void* kind_ctx_=nullptr;
 void* style_ctx_=nullptr;void* tile_ctx_=nullptr;std::uint32_t fallback_=0;
};
}
#endif
