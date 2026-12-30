#include "compact_worker.hpp"
#ifdef __3DS__
#include <algorithm>
namespace mc{
bool CompactWorker::start(const TextureAtlas& a,BlockStyleResolver style,void* sc,FaceTileResolver tile,void* tc,std::uint32_t fallback,AtlasGeometryResolver geometry,void* gc,AtlasAlphaResolver alpha,void* ac,AtlasTintResolver tint,void* tint_ctx,AtlasUVResolver uv_resolve,void* uv_ctx,const BiomeTintTable* biomes,AtlasBiomeKindResolver kind,void* kind_ctx){
 if(thread_||!a.side()||!queue_.reset())return false;
 atlas_=&a;style_=style;style_ctx_=sc;tile_=tile;tile_ctx_=tc;fallback_=fallback;geometry_=geometry;geometry_ctx_=gc;alpha_=alpha;alpha_ctx_=ac;tint_=tint;tint_ctx_=tint_ctx;uv_resolve_=uv_resolve;uv_ctx_=uv_ctx;biomes_=biomes;kind_=kind;kind_ctx_=kind_ctx;
 LightEvent_Init(&wake_,RESET_ONESHOT);stopping_.store(false);
 s32 priority=0x30;if(R_FAILED(svcGetThreadPriority(&priority,CUR_THREAD_HANDLE)))priority=0x30;
 priority=std::min<s32>(0x3f,priority+1);
 core_=2;thread_=threadCreate(entry,this,64*1024,priority,core_,false);
 if(!thread_){core_=0;thread_=threadCreate(entry,this,64*1024,priority,core_,false);}
 if(!thread_){core_=-1;atlas_=nullptr;return false;}return true;
}
bool CompactWorker::submit(MeshSnapshot&& s,std::uint64_t gen,unsigned lod_merge){
 if(!thread_||!queue_.submit(std::move(s),gen,lod_merge))return false;
 LightEvent_Signal(&wake_);return true;
}
bool CompactWorker::poll(CompactMeshResult& r){
 if(!thread_||!queue_.poll(r))return false;
 LightEvent_Signal(&wake_);return true;
}
void CompactWorker::cancel(SectionPos p){
 if(!thread_)return;
 queue_.cancel(p);LightEvent_Signal(&wake_);
}
void CompactWorker::stop(){
 if(!thread_)return;
 stopping_.store(true);queue_.stop();LightEvent_Signal(&wake_);
 threadJoin(thread_,UINT64_MAX);threadFree(thread_);thread_=nullptr;core_=-1;atlas_=nullptr;
}
void CompactWorker::entry(void* p){static_cast<CompactWorker*>(p)->run();}
void CompactWorker::run(){
 while(!stopping_.load()){
   MeshJob job;
   if(!queue_.take(job)){LightEvent_Wait(&wake_);continue;}
   auto mesh=build_compact_mesh(job.snapshot,*atlas_,CompactWorkQueue::vertex_cap,style_,style_ctx_,tile_,tile_ctx_,fallback_,geometry_,geometry_ctx_,alpha_,alpha_ctx_,tint_,tint_ctx_,uv_resolve_,uv_ctx_,job.lod_merge,biomes_,kind_,kind_ctx_);
   queue_.complete({job.snapshot.pos,job.generation,std::move(mesh),job.lod_merge});
 }
}
}
#endif
