#include <3ds.h>
#include <citro3d.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <array>
#include <malloc.h>
#include <cstdlib>
#include <fstream>
#include "world.hpp"
#include "mesh.hpp"
#include "visibility.hpp"
#include "section_connectivity.hpp"
#include "entity_model.hpp"
#include "auth.hpp"
#include "auth_panel.hpp"
#include "gameplay.hpp"
#include "client_session.hpp"
#include "app_endpoint.hpp"
#include "stream_bench.hpp"
#include "frame_metrics.hpp"
#include "frame_trace.hpp"
#include "qa_csv_buffer.hpp"
#include "trace_binary.hpp"
#include "bench_worlds.hpp"
#include "bench_material.hpp"
#include "mesh_empty.hpp"
#include "demo_entities.hpp"
#include "auth_worker.hpp"
#include "shared_atlas_pica.hpp"
#include "compact_worker.hpp"
#include "gameplay_controls.hpp"
#include "gameplay_ui.hpp"
#include "adaptive_workload.hpp"
#include "lod_workload.hpp"
#include "qa_bundle.hpp"
#include "mesh_work_priority.hpp"
#include "mesh_admission_plan.hpp"
#include "mesh_dirty_batch.hpp"
#include "mesh_pass_bounds.hpp"
#include "full_vanilla_materials.hpp"
#include "lod_policy.hpp"
#include "vanilla_collision.hpp"
#include "biome_tints.hpp"
#include "server_profiles.hpp"
#include "item_icons.hpp"
#include "block_emission.hpp"
#include "local_visual_types.hpp"
#include "block_entity_visuals.hpp"
#include "fluid_material_bridge.hpp"
#include <memory>
#include <new>
#include "vshader_shbin.h"

namespace {
u64 monotonic_ms(){return static_cast<u64>(svcGetSystemTick()/CPU_TICKS_PER_MSEC);}
// 1MiB total bounded static QA memory; no SD I/O during a measured phase.
mc::QaCsvBuffer<512u*1024u> qa_telemetry,qa_coverage;
constexpr auto qa_telemetry_header="mode,system_ms,submitted,mean_ms,p50_bin_ms,p95_bin_ms,p99_bin_ms,max_ms,over33,world_bytes,sections,gpu_bytes,linear_free,app_region_bytes,received_sections,frame_failures,radius,core,mesh_pending,mesh_ready,ready_bytes,mesh_active,rx_bytes,tx_bytes,rx_queue,tx_queue,light_packets,owner_mesh_ms,owner_net_ms,citro3d_gpu_ms,entity_vertices,regular_heap_allocated,regular_heap_free_in_arena,app_region_free,app_region_query_ok,mesh_builds,mesh_refusals,empty_skips,drawn_sections,drawn_vertices,deferred_mesh,busy_pumps,busy_ticks,workload_reason,near_expected,near_loaded,near_resolved,adaptive_evictions,coalesced_invalidations\n";
constexpr auto qa_coverage_header="system_ms,mode,loading,fixed_radius,radius,expected,loaded,resolved,nonempty,union_expected,union_loaded,union_resolved,mesh_bytes,mesh_budget,columns_expected,columns_loaded,columns_missing,columns_outside,columns_received,columns_retired,columns_peak,server_radius,visible_expected,visible_loaded,visible_resolved,queue_busy_events,heap_reserved,linear_reserved,vram_free,draw_calls,atlas_bytes,index_bytes,vertex_bytes,pvs_enabled,pvs_valid,pvs_culled,pvs_unknown,pvs_cached,pvs_ms,entity_near,entity_mid,entity_far,pvs_work_bytes,pvs_retained_est,lod_enabled,full_resolved,lod2_resolved,lod4_resolved,near_coarse_resolved,lod_promotions,lod_demotions,server_render_limit,lighting_bytes,lighting_sections,lighting_refusals,dimension_known,min_section_y,max_section_y_exclusive\n";
void flush_qa(const char* mode,u64 begin_tick,u64 run,bool traced,std::string_view summary,const std::vector<uint32_t>& samples,size_t trace_dropped){
    const auto trows=qa_telemetry.rows(),tbytes=qa_telemetry.bytes(),tdrop=qa_telemetry.dropped();
    const auto crows=qa_coverage.rows(),cbytes=qa_coverage.bytes(),cdrop=qa_coverage.dropped();
    mc::QaBundleWrite result{};
    if(auto*f=std::fopen("sdmc:/voxellink-m7-v20-qa.bundle","ab+")){
        result=mc::append_qa_bundle(f,run,traced,summary,qa_telemetry_header,qa_telemetry.view(),trows,tdrop,qa_coverage_header,qa_coverage.view(),crows,cdrop,samples,trace_dropped,32u*1024u*1024u);
        if(std::fclose(f)!=0)result.ok=false;
    }
    qa_telemetry.clear();qa_coverage.clear();
    const auto us=static_cast<unsigned long long>((svcGetSystemTick()-begin_tick)/CPU_TICKS_PER_USEC);
    if(auto*f=std::fopen("sdmc:/voxellink-m7-v20-flush.csv","a+")){
        if(std::fseek(f,0,SEEK_END)==0){long n=std::ftell(f);if(n>=0&&n<256*1024-256){
            if(!n)std::fputs("mode,flush_us,telemetry_rows,telemetry_bytes,telemetry_dropped,telemetry_ok,coverage_rows,coverage_bytes,coverage_dropped,coverage_ok,trace_expected,trace_written,trace_summary_ok,trace_raw_ok,bundle_bytes\n",f);
            std::fprintf(f,"%s,%llu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%u,%lu,%lu,%u,%u,%lu\n",mode,us,(unsigned long)trows,(unsigned long)tbytes,(unsigned long)tdrop,unsigned(result.ok),(unsigned long)crows,(unsigned long)cbytes,(unsigned long)cdrop,unsigned(result.ok),(unsigned long)samples.size(),(unsigned long)result.written,unsigned(result.ok),unsigned(result.ok),(unsigned long)result.bytes);
        }}std::fclose(f);
    }
}
struct TraceCapture{
    mc::FrameTrace trace;std::string mode;u64 started=0,last_tick=0;bool running=false;unsigned core_tag=0;
    void finish(){
        if(!running){if(qa_telemetry.rows()||qa_coverage.rows()||qa_telemetry.dropped()||qa_coverage.dropped())flush_qa("outside_trace",svcGetSystemTick(),monotonic_ms(),false,{}, {},0);return;}
        running=false;const auto flush_tick=svcGetSystemTick();auto stats=trace.summary();char line[512];
        const int n=std::snprintf(line,sizeof(line),"%llu,%s,%u,%lu,%lu,%llu,%lu,%lu,%lu,%lu,%.3f,%lu\n",(unsigned long long)started,mode.c_str(),core_tag,(unsigned long)stats.count,(unsigned long)stats.dropped,(unsigned long long)stats.total_us,(unsigned long)stats.p50_us,(unsigned long)stats.p95_us,(unsigned long)stats.p99_us,(unsigned long)stats.max_us,stats.worst1_low_fps,(unsigned long)stats.over33);
        flush_qa(mode.c_str(),flush_tick,started,true,n>0&&size_t(n)<sizeof(line)?std::string_view(line,size_t(n)):std::string_view{},trace.samples(),stats.dropped);
    }
    void begin(const std::string& name,int core){finish();mode=name;started=monotonic_ms();core_tag=unsigned(core+1);last_tick=0;trace.reset();running=true;}
    void submitted(u64 tick){if(running&&last_tick&&tick>=last_tick)trace.add((tick-last_tick)/CPU_TICKS_PER_USEC);if(running)last_tick=tick;}
};
// App-owned QA CSV, only written for explicit local or private-fixture benchmarks.
// A bounded file with no endpoint, account or private payload contents.
void telemetry_row(const char* mode,u64 now,const mc::FrameMetrics& h,size_t world,size_t sections,size_t gpu,size_t received,unsigned fails,unsigned radius,int core,mc::CompactQueueStats queue,size_t rx,size_t tx,size_t rxq,size_t txq,size_t light,double mesh_ms,double net_ms,double gpu_ms,size_t entity_vertices,unsigned builds,unsigned refusals,unsigned empty_skips,size_t drawn_sections,size_t drawn_vertices,size_t deferred,unsigned busy_pumps,unsigned busy_ticks,unsigned workload_reason,size_t near_expected,size_t near_loaded,size_t near_resolved,unsigned adaptive_evictions,size_t coalesced_invalidations){
    auto heap=mallinfo();s64 used=0;const Result query=svcGetSystemInfo(&used,0,MEMREGION_APPLICATION);const u32 region=osGetMemRegionSize(MEMREGION_APPLICATION);const bool region_ok=R_SUCCEEDED(query)&&used>=0&&u64(used)<=region;
    qa_telemetry.append("%s,%llu,%u,%.3f,%u,%u,%u,%.3f,%u,%lu,%lu,%lu,%lu,%lu,%lu,%u,%u,%d,%lu,%lu,%lu,%u,%lu,%lu,%lu,%lu,%lu,%.3f,%.3f,%.3f,%lu,%lu,%lu,%lu,%u,%u,%u,%u,%lu,%lu,%lu,%u,%u,%u,%lu,%lu,%lu,%u,%lu\n",mode,(unsigned long long)now,static_cast<unsigned>(h.count),h.count?h.sum/h.count:0.,h.percentile(50),h.percentile(95),h.percentile(99),h.maximum,static_cast<unsigned>(h.over33),(unsigned long)world,(unsigned long)sections,(unsigned long)gpu,(unsigned long)linearSpaceFree(),(unsigned long)osGetMemRegionSize(MEMREGION_APPLICATION),(unsigned long)received,fails,radius,core,(unsigned long)queue.pending,(unsigned long)queue.ready,(unsigned long)queue.ready_bytes,unsigned(queue.active),(unsigned long)rx,(unsigned long)tx,(unsigned long)rxq,(unsigned long)txq,(unsigned long)light,mesh_ms,net_ms,gpu_ms,(unsigned long)entity_vertices,(unsigned long)heap.uordblks,(unsigned long)heap.fordblks,(unsigned long)(region_ok?region-u32(used):0),unsigned(region_ok),builds,refusals,empty_skips,(unsigned long)drawn_sections,(unsigned long)drawn_vertices,(unsigned long)deferred,busy_pumps,busy_ticks,workload_reason,(unsigned long)near_expected,(unsigned long)near_loaded,(unsigned long)near_resolved,adaptive_evictions,(unsigned long)coalesced_invalidations);
}
// A bounded, non-sensitive receipt saved only from normal execution of this app.
// A missing receipt is not by itself proof that main was never entered (FS may fail).
void startup_stage(const char* stage,bool initial=false){
    if(auto* f=std::fopen("sdmc:/voxellink-startup-v20.txt",initial?"w":"a")){
        std::fputs(stage,f);std::fputc('\n',f);std::fclose(f);
    }
}
void startup_error(const char* stage){startup_stage(stage);std::printf("Startup failed: %s\nSTART to exit.\n",stage);while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}}
constexpr size_t gpu_budget=16u*1024u*1024u;
// Unlike C3D_FrameSync (VBlank only), an accepted FrameBegin waits and clears
// the previous GX command queue. We close the empty command frame before any
// mutation; no draw/target is submitted in this gate. A busy queue retains all
// previous resources and skips mutations until a later normal iteration.
bool try_gpu_idle(){
    if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK))return false;
    C3D_FrameEnd(GX_CMDLIST_FLUSH);return true;
}
struct DrawMesh { void* vbo=nullptr; size_t bytes=0, vertices=0; std::array<mc::MeshPassBounds,2> bounds{}; };
struct EntityBatch{
    static constexpr size_t capacity=mc::Gameplay::max_entities*36;
    mc::MeshVertex* vbo=nullptr;size_t count=0;
    void begin(){count=0;if(!vbo&&linearSpaceFree()>capacity*sizeof(mc::MeshVertex)+4u*1024u*1024u)vbo=static_cast<mc::MeshVertex*>(linearAlloc(capacity*sizeof(mc::MeshVertex)));}
    void box(mc::Vec3 p,float w,float h,uint32_t color){
        if(!vbo||count+36>capacity||!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return;
        float x=float(p.x),y=float(p.y),z=float(p.z),r=w*.5f;
        const float corners[8][3]={{x-r,y,z-r},{x+r,y,z-r},{x+r,y+h,z-r},{x-r,y+h,z-r},{x-r,y,z+r},{x+r,y,z+r},{x+r,y+h,z+r},{x-r,y+h,z+r}};
        static constexpr unsigned idx[36]={0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,3,2,6,3,6,7,0,3,7,0,7,4,1,5,6,1,6,2};
        for(unsigned i:idx){auto& a=corners[i];vbo[count++]={a[0],a[1],a[2],float(color>>24)/255.f,float((color>>16)&255)/255.f,float((color>>8)&255)/255.f,1.f};}
    }
    void upload(){if(count&&R_FAILED(GSPGPU_FlushDataCache(vbo,count*sizeof(mc::MeshVertex))))count=0;}
    void release(){if(vbo)linearFree(vbo);vbo=nullptr;count=0;}
};
void flat_state(shaderProgram_s& program,int uniform,const C3D_Mtx& mvp){
    C3D_BindProgram(&program);auto* attrs=C3D_GetAttrInfo();AttrInfo_Init(attrs);AttrInfo_AddLoader(attrs,0,GPU_FLOAT,3);AttrInfo_AddLoader(attrs,1,GPU_FLOAT,4);
    for(int i=0;i<6;++i){C3D_TexEnvInit(C3D_GetTexEnv(i));}auto* tev=C3D_GetTexEnv(0);C3D_TexEnvSrc(tev,C3D_Both,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);C3D_TexEnvFunc(tev,C3D_Both,GPU_REPLACE);
    C3D_CullFace(GPU_CULL_NONE);C3D_AlphaTest(false,GPU_ALWAYS,0);C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_ALL);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uniform,&mvp);
}
void auth_worker_entry(void* p){auto& w=*static_cast<mc::AuthWorker*>(p);while(!w.stopped()){w.service(svcGetSystemTick()/SYSCLOCK_ARM11);svcSleepThread(50000000);}}

struct Scene {
    mc::World world{24u*1024u*1024u,16384};
    mc::Gameplay game;
    std::map<mc::SectionPos,DrawMesh> meshes;
    std::set<mc::SectionPos> dirty,deferred,resolved,pending_retirement;
    mc::MeshDirtyBatch dirty_batch;std::set<mc::SectionPos> light_dirty;size_t coalesced_invalidations=0;
    const mc::WorldLighting* lighting=nullptr;bool dimension_known=false;int32_t dimension_min=0,dimension_max=0;
    bool retry_deferred=false;
    std::vector<mc::SectionPos> visible;
    size_t gpu_bytes=0;
    mc::TextureAtlas atlas;
    mc::FullVanillaMaterials vanilla_materials;mc::BiomeTintTable biome_tints;mc::VanillaCollision collision_table;mc::BlockEmissionTable emission_table;mc::FluidStateTable fluid_table;mc::LocalVisualTypes local_visual_types;std::unique_ptr<mc::ItemIcons> item_icons;bool vanilla_assets=false,biome_bound=false,collision_bound=false,emission_bound=false,fluid_bound=false;shaderProgram_s* fallback_program=nullptr;
    const mc::TextureAtlas& active_atlas()const{return vanilla_assets?vanilla_materials.atlas():atlas;}
    mc::SharedAtlasPica textured_cache;
    mc::CompactWorker worker;
    std::map<mc::SectionPos,uint64_t> in_flight;
    std::map<mc::SectionPos,mc::MeshQuality> resident_quality,flight_quality;
    mc::SectionPos quality_center{},quality_prediction{}; bool quality_center_valid=false;
    uint64_t generation=0;
    bool textured=false;unsigned atlas_stage=0;
    mc::AtlasVertexPath vertex_path=mc::AtlasVertexPath::aligned_short_indexed;
    size_t texture_mesh_cap=32u*1024u*1024u;
    const char* path_name()const{return vertex_path==mc::AtlasVertexPath::aligned_precise_indexed?"precise16":vertex_path==mc::AtlasVertexPath::aligned_short_indexed?"align16":vertex_path==mc::AtlasVertexPath::paired_position_indexed?"pairxy":vertex_path==mc::AtlasVertexPath::paired_color_indexed?"paired":vertex_path==mc::AtlasVertexPath::float_indexed?"indexed":"float";}
    std::string run_label(const char* mode)const{return std::string(mode)+"_"+path_name()+"_r"+std::to_string(fixed_radius)+"_cap"+std::to_string(texture_mesh_cap/(1024*1024))+(view_cache?"_view":pvs_enabled?"_pvs":"_resident")+(lod_enabled?"_lod":"");}
    bool init_textured(){
        if(!vanilla_assets&&!mc::bench_atlas(atlas))return false;
        // Physically qualified float32 attribute path. Compact CPU vertices
        // remain an efficient worker result; upload expands into float VBO.
        // Never select the GPU mixed-width compact path in a normal build.
        if(vanilla_assets&&vanilla_materials.requires_precise_positions())vertex_path=mc::AtlasVertexPath::aligned_precise_indexed;
        textured=textured_cache.initialize(active_atlas(),vertex_path,true,false,mc::AtlasSampleProbe::normal,texture_mesh_cap);
        atlas_stage=textured?(vertex_path==mc::AtlasVertexPath::aligned_precise_indexed?9:vertex_path==mc::AtlasVertexPath::aligned_short_indexed?8:vertex_path==mc::AtlasVertexPath::paired_position_indexed?7:vertex_path==mc::AtlasVertexPath::paired_color_indexed?6:vertex_path==mc::AtlasVertexPath::float_indexed?5:4):0;gpu_bytes=textured?textured_cache.mesh_bytes():0;return textured;
    }
    void retire( std::map<mc::SectionPos,DrawMesh>::iterator it){
        retry_deferred=true;resolved.erase(it->first);resident_quality.erase(it->first);
        if(textured){textured_cache.erase(it->first);gpu_bytes=textured_cache.mesh_bytes();}
        else {if(it->second.vbo)linearFree(it->second.vbo);gpu_bytes-=it->second.bytes;}
    }
    unsigned radius=4,fixed_radius=4,lod_limit=8;
    bool lod_enabled=false;
    mc::LodWorkload workload;mc::LodReason workload_reason=mc::LodReason::hold;
    size_t receive_pending=0,lod_promotions=0,lod_demotions=0;
    mc::MeshQuality desired_quality(mc::SectionPos p)const{
        unsigned distance=mc::horizontal_distance(p,center());
        if(bench_union){ // Protect the full four-radius union of the identical benchmark route.
            const auto absx=std::llabs(static_cast<long long>(p.x)),absz=std::llabs(static_cast<long long>(p.z));
            const auto d=std::max(absx,absz);distance=unsigned(d>1?d-1:0);
        }
        if(!lod_enabled||!textured||visual_probe)return mc::MeshQuality::full;
        if(bench_union||fixed_radius)return mc::mesh_quality_for(distance,true);
        const auto c=center(), prediction=predicted_center();
        auto old=resident_quality.find(p);unsigned prior=old==resident_quality.end()?0:merge_factor(old->second);
        const unsigned merge=mc::lod_merge_for_section(p,c,&prediction,prior,true,false);
        return merge==1?mc::MeshQuality::full:merge==2?mc::MeshQuality::coarse2:mc::MeshQuality::coarse4;
    }
    mc::SectionPos predicted_center()const{
        const auto& p=game.player();
        // Velocity is blocks per 20Hz step; extrapolate at most 10 steps,
        // capped to one section by policy and never weakening current near.
        return mc::section_position(static_cast<int32_t>(std::floor(p.position.x+std::clamp(p.velocity.x,-1.,1.)*10)),static_cast<int32_t>(std::floor(p.position.y)),static_cast<int32_t>(std::floor(p.position.z+std::clamp(p.velocity.z,-1.,1.)*10)));
    }
    unsigned merge_factor(mc::MeshQuality quality)const{return quality==mc::MeshQuality::full?1u:quality==mc::MeshQuality::coarse2?2u:4u;}
    bool full_resolved(mc::SectionPos p)const{
        const auto q=resident_quality.find(p);
        return resolved.count(p)&&q!=resident_quality.end()&&q->second==mc::MeshQuality::full;
    }
    void request_quality(mc::SectionPos p,mc::MeshQuality quality){
        // Keep previous geometry until fenced replacement; it is NOT credited
        // as a full near result until the full generation publishes.
        const auto old=resident_quality.find(p);
        if(old!=resident_quality.end()&&old->second==quality)return;
        const auto pending=flight_quality.find(p);if(pending!=flight_quality.end()&&pending->second==quality)return;
        worker.cancel(p);in_flight.erase(p);flight_quality.erase(p);deferred.erase(p);
        dirty.insert(p);
    }
    void refresh_quality(){
        const auto c=center(),prediction=predicted_center();
        if(quality_center_valid&&c.x==quality_center.x&&c.y==quality_center.y&&c.z==quality_center.z&&prediction.x==quality_prediction.x&&prediction.z==quality_prediction.z)return;
        quality_center=c;quality_prediction=prediction;quality_center_valid=true;
        for(const auto& row:resident_quality)
            if(meshes.count(row.first)&&build_nearby(row.first,radius)&&row.second!=desired_quality(row.first))request_quality(row.first,desired_quality(row.first));
        for(auto it=flight_quality.begin();it!=flight_quality.end();){
            if(it->second!=desired_quality(it->first)){auto p=it++->first;worker.cancel(p);in_flight.erase(p);flight_quality.erase(p);dirty.insert(p);}else ++it;
        }
    }
    double observed_gpu=0,observed_mesh=0,observed_net=0;
    size_t near_loaded=0,near_resolved=0,near_expected=0;
    bool bench_union=false,view_cache=false,visual_probe=false,pvs_enabled=false,pvs_valid=false;
    mc::SectionConnectivity connectivity;mc::ConnectivityResult pvs_result;
    mc::SectionPos pvs_center{};unsigned pvs_radius=0;u64 last_pvs=0;double pvs_ms=0.;
    // Only the original known full opaque diagnostic materials. Unknown IDs, cutout,
    // translucent and partial shapes are conservatively open.
    static bool pvs_opaque(mc::BlockState s,void* context){auto& scene=*static_cast<Scene*>(context);return scene.vanilla_assets?(scene.vanilla_materials.style(s).occludes&&scene.vanilla_materials.style(s).merge):s==1||s==2||s==3||s==5||s==6;}
    void refresh_pvs(u64 now){
        if(!pvs_enabled){pvs_valid=false;return;}
        const auto cam=camera();const auto c=mc::section_position(static_cast<int32_t>(std::floor(cam.x)),static_cast<int32_t>(std::floor(cam.y)),static_cast<int32_t>(std::floor(cam.z)));
        if(!mc::World::valid_position(c)||radius>8){pvs_valid=false;return;}
        if(c.x!=pvs_center.x||c.y!=pvs_center.y||c.z!=pvs_center.z||pvs_radius!=radius)pvs_valid=false;
        if(now<last_pvs||now-last_pvs<500)return;
        last_pvs=now;const auto t=svcGetSystemTick();pvs_result=connectivity.visible(world,c,radius,4,pvs_opaque,this,2);
        pvs_ms=(svcGetSystemTick()-t)/CPU_TICKS_PER_MSEC;pvs_center=c;pvs_radius=radius;pvs_valid=true;
    }
    bool budget_limited=false;
    size_t drawn_vertices=0,drawn_sections=0,draw_calls=0;
    unsigned builds=0,refusals=0,empty_skips=0,adaptive_evictions=0;
    void retire_missing(){
        // Network callbacks record only targeted CPU-side invalidation. The
        // owner fence is required before this section can release a VBO.
        for(auto q:pending_retirement){
            if(world.has_section(q))continue; // unloaded then reloaded before fence
            auto it=meshes.find(q);if(it!=meshes.end()){retire(it);meshes.erase(it);}
            connectivity.erase(q);pvs_valid=false;resolved.erase(q);resident_quality.erase(q);dirty.erase(q);deferred.erase(q);
            auto job=in_flight.find(q);if(job!=in_flight.end()){worker.cancel(q);in_flight.erase(job);flight_quality.erase(q);}
        }
        pending_retirement.clear();
    }
    mc::ViewCamera camera() const {
        const auto& p=game.player();constexpr double deg=3.14159265358979323846/180.0;
        return {p.position.x,game.eye_y(),p.position.z,p.yaw*deg+3.14159265358979323846,-p.pitch*deg,65*deg,400.0/240.0,.1,far_distance()};
    }
    mc::SectionPos center() const { const auto& p=game.player().position;return mc::section_position(static_cast<int32_t>(std::floor(p.x)),static_cast<int32_t>(std::floor(p.y)),static_cast<int32_t>(std::floor(p.z))); }
    bool nearby(mc::SectionPos q,unsigned r,unsigned ry=3) const { const auto p=center();return std::llabs(static_cast<long long>(q.x)-p.x)<=r&&std::llabs(static_cast<long long>(q.y)-p.y)<=ry&&std::llabs(static_cast<long long>(q.z)-p.z)<=r; }
    bool build_nearby(mc::SectionPos q,unsigned r,unsigned ry=3)const{
        if(bench_union&&fixed_radius)return std::abs(q.x)<=int(r+1)&&std::abs(q.z)<=int(r+1)&&q.y>=0&&q.y<4;
        return nearby(q,r,ry);
    }
    struct Coverage {size_t expected=0,loaded=0,resolved=0,nonempty=0,visible_expected=0,visible_loaded=0,visible_resolved=0,full=0,lod2=0,lod4=0,near_coarse=0;};
    Coverage coverage(bool union_target=false,unsigned target_radius=0,bool full_only=false)const{
        Coverage cov;mc::SectionFrustum frustum;frustum.initialize(camera());const auto c=center();const int rr=int(target_radius?target_radius:radius)+(union_target?1:0);
        const int cx=union_target?0:c.x,cz=union_target?0:c.z;
        int min_y=bench_union?0:c.y-3,max_y=bench_union?3:c.y+3;
        if(dimension_known&&!bench_union){min_y=std::max<int>(min_y,dimension_min);max_y=std::min<int>(max_y,dimension_max-1);}
        for(int x=cx-rr;x<=cx+rr;++x)for(int z=cz-rr;z<=cz+rr;++z)for(int y=min_y;y<=max_y;++y){mc::SectionPos p{x,y,z};++cov.expected;const bool vis=frustum.visible(p);if(vis)++cov.visible_expected;if(!world.has_section(p))continue;++cov.loaded;if(vis)++cov.visible_loaded;if(resolved.count(p)){auto q=resident_quality.find(p);if(q!=resident_quality.end()){if(q->second==mc::MeshQuality::full)++cov.full;else if(q->second==mc::MeshQuality::coarse2)++cov.lod2;else ++cov.lod4;if(q->second!=mc::MeshQuality::full&&nearby(p,4))++cov.near_coarse;}}if(resolved.count(p)&&(!full_only||full_resolved(p))){++cov.resolved;if(vis)++cov.visible_resolved;if(meshes.count(p))++cov.nonempty;}}
        return cov;
    }
    double far_distance()const{return std::max(96.0,16.0*(radius+1)*1.414214+16.0);}
    void adapt(double submitted_fps){
        const auto q=worker.stats();
        const auto choice=workload.observe(radius,fixed_radius,lod_limit,{submitted_fps,observed_gpu,observed_mesh,observed_net,near_loaded,near_resolved,near_expected,gpu_bytes,texture_mesh_cap,linearSpaceFree(),q.pending,q.ready,receive_pending,q.active,budget_limited});
        if(radius!=choice.radius){quality_center_valid=false;}radius=choice.radius;workload_reason=choice.reason;
        bool any=false;for(const auto& row:meshes)if(!build_nearby(row.first,radius+(bench_union?0:1),4)){any=true;break;}
        if(any){for(auto iter=meshes.begin();iter!=meshes.end();){if(!build_nearby(iter->first,radius+(bench_union?0:1),4)){dirty.insert(iter->first);retire(iter);iter=meshes.erase(iter);}else ++iter;}}
        if(retry_deferred){if(!view_cache){for(auto p:deferred)if(world.has_section(p))dirty.insert(p);deferred.clear();}retry_deferred=false;}
        budget_limited=false;
    }
    static mc::BlockCell block_query(void* p,int32_t x,int32_t y,int32_t z){
        auto& self=*static_cast<Scene*>(p);
        const auto section=mc::section_position(x,y,z);
        auto id=self.world.block(x,y,z);
        const bool loaded=self.world.has_section(section);
        if(self.collision_bound)return self.collision_table.classify(id,loaded);
        const bool empty=self.vanilla_assets?self.vanilla_materials.is_air(id):id==0;
        return {id,loaded,!empty,!empty};
    }
    static size_t collision_shapes(void* p,uint32_t id,mc::Box* out,size_t cap){return static_cast<Scene*>(p)->collision_table.collision(id,out,cap);}
    static size_t selection_shapes(void* p,uint32_t id,mc::Box* out,size_t cap){return static_cast<Scene*>(p)->collision_table.selection(id,out,cap);}
    mc::WorldQuery query(){ return {this,block_query,collision_bound?collision_shapes:nullptr,collision_bound?selection_shapes:nullptr}; }
    bool load_collision(const std::string& path,const std::array<uint8_t,32>& digest,bool verified_local){
        if(!verified_local)return false;
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;
        const auto n=in.tellg();if(n<=0||n>2*1024*1024)return false;
        std::vector<uint8_t> data(static_cast<size_t>(n));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(data.data()),data.size()))return false;
        mc::VanillaCollision candidate;if(!candidate.load(data.data(),data.size(),779,digest))return false;
        collision_table=std::move(candidate);collision_bound=true;return true;
    }
    bool load_local_types(const std::string& path,bool verified_local){
        if(!verified_local)return false;
        std::ifstream in(path,std::ios::binary);return bool(in)&&local_visual_types.load(in,779,true);
    }
    const char* visual_type(const mc::ModRegistry& registry,std::string_view kind,uint32_t id)const{
        const auto* t=registry.find_id(kind,id);return t?t->name.c_str():local_visual_types.name(kind,id);
    }
    bool load_fluid(const std::string& path,bool verified_local){
        if(!verified_local||!vanilla_assets||!vanilla_materials.requires_precise_positions())return false;
        std::ifstream in(path,std::ios::binary);mc::FluidStateTable candidate;
        if(!in||!candidate.load(in,779,true))return false;
        // Caller is the fenced owner. Retire previous representations and
        // change diagonal dependency coverage only with empty pending batches.
        worker.stop();clear();fluid_table=std::move(candidate);fluid_bound=true;
        if(!dirty_batch.set_diagonal(true)){fluid_bound=false;fluid_table={};return false;}
        for(const auto& row:world.sections())dirty.insert(row.first);
        if(textured)start_worker();
        return true;
    }
    bool load_emission(const std::string& path,bool verified_local){
        if(!verified_local)return false;
        std::ifstream in(path,std::ios::binary);mc::BlockEmissionTable candidate;
        if(!in||!candidate.load(in,779,true))return false;
        emission_table=std::move(candidate);emission_bound=true;return true;
    }
    bool load_item_icons(const std::string& path,const std::array<uint8_t,32>& digest,bool verified_local){
        if(!verified_local)return false;
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;
        const auto n=in.tellg();if(n<=0||n>8*1024*1024+256*1024)return false;
        std::vector<uint8_t> data(static_cast<size_t>(n));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(data.data()),data.size()))return false;
        std::unique_ptr<mc::ItemIcons> candidate(new(std::nothrow) mc::ItemIcons);
        if(!candidate||!candidate->load(data.data(),data.size(),779,digest))return false;
        item_icons=std::move(candidate);return true;
    }
    // Local exact registry identity verified by the calling session. This
    // mutation is allowed only at the owner queue fence and with worker joined.
    bool bind_biomes(const mc::ModRegistry& registry,bool verified_local,const std::string& root="sdmc:/voxellink-assets"){
        if(!verified_local||!vanilla_assets)return false;
        if(biome_bound&&biome_tints.generation()==registry.generation())return true;
        mc::BiomeTintTable candidate;std::ifstream in(root+"/vanilla-779-v2.vbt",std::ios::binary);
        if(!in||!candidate.load(in,779)||!candidate.bind(registry,true))return false;
        worker.stop();clear();biome_tints=std::move(candidate);biome_bound=true;
        for(const auto& row:world.sections())dirty.insert(row.first);
        if(textured)start_worker();
        return true;
    }
    static mc::BlockStyle style(mc::BlockState s,void* p){auto& self=*static_cast<Scene*>(p);return self.vanilla_assets?self.vanilla_materials.style(s):mc::bench_style(s,nullptr);}
    static mc::AtlasAlpha alpha(uint32_t s,void* p){auto& self=*static_cast<Scene*>(p);return self.vanilla_assets?mc::FullVanillaMaterials::alpha_cb(s,&self.vanilla_materials):mc::bench_alpha(s,nullptr);}
    static const std::vector<mc::AtlasGeometryElement>* geometry(uint32_t s,void* p){auto& self=*static_cast<Scene*>(p);return self.vanilla_assets?mc::FullVanillaMaterials::geometry_cb(s,&self.vanilla_materials):mc::bench_geometry(s,nullptr);}
    static uint32_t tile(uint32_t s,int axis,int dir,void* p){return mc::FullVanillaMaterials::tile_cb(s,axis,dir,&static_cast<Scene*>(p)->vanilla_materials);}
    bool start_worker(){(void)geometry(8,this);return worker.start(active_atlas(),style,this,vanilla_assets?tile:nullptr,this,0,geometry,this,alpha,this,vanilla_assets?mc::FullVanillaMaterials::tint_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,vanilla_assets?mc::FullVanillaMaterials::uv_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,biome_bound?&biome_tints:nullptr,biome_bound?mc::FullVanillaMaterials::biome_kind_cb:nullptr,biome_bound?&vanilla_materials:nullptr);}
    // Owner-only compact resource projection, external local file, not embedded
    // art or a connection authorization. Refuse an incomplete bundle.
    bool select_vanilla_materials(const std::string& root="sdmc:/voxellink-assets"){
        if(vanilla_assets)return true;
        std::ifstream in(root+"/full-vanilla-vft4.vft",std::ios::binary);
        mc::FullVanillaMaterials candidate;if(!in||!candidate.load(in,779))return false;
        std::ifstream kinds(root+"/full-vanilla-779.vtk",std::ios::binary);if(kinds)candidate.load_biome_kinds(kinds,779);
        worker.stop();clear();if(textured)textured_cache.release(fallback_program);textured=false;vanilla_materials=std::move(candidate);vanilla_assets=true;
        if(!init_textured()){vanilla_assets=false;vanilla_materials={};vertex_path=mc::AtlasVertexPath::aligned_short_indexed;init_textured();if(textured)start_worker();return false;}
        start_worker();return true;
    }
    void select_bench_materials(){
        if(!vanilla_assets)return;
        worker.stop();clear();biome_bound=false;biome_tints={};collision_bound=false;collision_table={};emission_bound=false;emission_table={};fluid_bound=false;fluid_table={};dirty_batch.set_diagonal(false);local_visual_types={};item_icons.reset();if(textured)textured_cache.release(fallback_program);textured=false;vanilla_assets=false;vanilla_materials={};vertex_path=mc::AtlasVertexPath::aligned_short_indexed;init_textured();if(textured)start_worker();
    }
    void reset_demo(){lighting=nullptr;dimension_known=false;visual_probe=false;bench_union=false;select_bench_materials();clear();world=mc::World{24u*1024u*1024u,16384};game.reset();demo();}
    void demo(){
        visual_probe=false;bench_union=false;
        // Bounded owner-only scratch; avoid nesting a 16KiB automatic array
        // within the native main thread frame.
        static std::array<mc::BlockState,mc::SECTION_VOLUME> data{};
        for(int sx=-1;sx<=1;++sx)for(int sz=-1;sz<=1;++sz)for(int sy=0;sy<2;++sy){
            data.fill(0);
            for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){
                const int X=sx*16+x,Z=sz*16+z,Y=sy*16+y;
                const int height=3+int(1.0f+0.9f*std::sin(X*.48f)+0.8f*std::cos(Z*.39f));
                if(Y<height) data[mc::section_index(x,y,z)]=(Y==height-1)?1:(Y<2?3:2);
            }
            mc::SectionPos pos{sx,sy,sz};
            if(world.put_section(pos,data.data(),data.size())) dirty.insert(pos);
        }
        game.spawn({8,9,8},0,12);
    }
    void reset_visual_probe(){
        clear();world=mc::World{24u*1024u*1024u,16384};game.reset();bench_union=false;visual_probe=true;
        static std::array<mc::BlockState,mc::SECTION_VOLUME> data{};
        for(int x=-1;x<=1;++x)for(int z=-1;z<=2;++z)for(int y=0;y<2;++y){mc::SectionPos p{x,y,z};mc::generate_visual_probe_section(p,data);if(world.put_section(p,data.data()))dirty.insert(p);}
        const auto cam=mc::visual_probe_camera();game.spawn({cam.x,cam.y,cam.z},cam.yaw,cam.pitch);
    }
    void dirty_one(mc::SectionPos q,bool invalidate=true){if(invalidate){connectivity.invalidate(q);pvs_valid=false;}if(world.has_section(q)){pending_retirement.erase(q);worker.cancel(q);in_flight.erase(q);flight_quality.erase(q);deferred.erase(q);resolved.erase(q);dirty.insert(q);}else if(meshes.count(q)||resolved.count(q)||dirty.count(q)||deferred.count(q)||in_flight.count(q)){pending_retirement.insert(q);}}
    void mark_block(int32_t x,int32_t y,int32_t z){
        const auto p=mc::section_position(x,y,z);dirty_one(p);
        const int xx=x-p.x*16,yy=y-p.y*16,zz=z-p.z*16;
        if(fluid_bound){
            for(int dx=xx==0?-1:0;dx<=(xx==15?1:0);++dx)
            for(int dy=yy==0?-1:0;dy<=(yy==15?1:0);++dy)
            for(int dz=zz==0?-1:0;dz<=(zz==15?1:0);++dz)
                if(dx||dy||dz)dirty_one({p.x+dx,p.y+dy,p.z+dz});
            return;
        }
        if(xx==0)dirty_one({p.x-1,p.y,p.z});
        if(xx==15)dirty_one({p.x+1,p.y,p.z});
        if(yy==0)dirty_one({p.x,p.y-1,p.z});
        if(yy==15)dirty_one({p.x,p.y+1,p.z});
        if(zz==0)dirty_one({p.x,p.y,p.z-1});
        if(zz==15)dirty_one({p.x,p.y,p.z+1});
    }
    void mark_dirty(mc::SectionPos p){
        if(fluid_bound){for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=1;++dz)dirty_one({p.x+dx,p.y+dy,p.z+dz});return;}
        static constexpr int neighbors[7][3]={{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(const auto& n:neighbors){mc::SectionPos q{p.x+n[0],p.y+n[1],p.z+n[2]};dirty_one(q);}
    }
    void queue_light(mc::SectionPos p){
        static constexpr int neighbors[7][3]={{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(auto& n:neighbors){mc::SectionPos q{p.x+n[0],p.y+n[1],p.z+n[2]};if(world.has_section(q)){if(light_dirty.size()>=512){for(auto x:light_dirty)dirty_one(x,false);light_dirty.clear();}light_dirty.insert(q);}}
    }
    void flush_dirty_batch(){
        for(auto q:light_dirty)if(!dirty_batch.affected().count(q))dirty_one(q,false);
        light_dirty.clear();
        if(dirty_batch.changed().empty())return;
        for(auto q:dirty_batch.changed()){connectivity.invalidate(q);pvs_valid=false;}
        for(auto q:dirty_batch.affected())dirty_one(q,false);
        coalesced_invalidations+=dirty_batch.duplicate_invalidations();dirty_batch.clear();
    }
    void queue_section(mc::SectionPos q){if(!dirty_batch.section(q)){flush_dirty_batch();if(!dirty_batch.section(q))mark_dirty(q);}}
    void queue_block(int32_t x,int32_t y,int32_t z){if(!dirty_batch.block(x,y,z)){flush_dirty_batch();if(!dirty_batch.block(x,y,z))mark_block(x,y,z);}}
    void upload_compact(mc::SectionPos pos,const mc::CompactMesh& mesh,mc::MeshQuality quality){
        if(!mesh.stats.complete){budget_limited=true;++refusals;return;}
        if(!textured_cache.upload(pos,mesh)){
            bool uploaded=false;
            const auto c=center();const mc::MeshWorkRegion near{{c.x-4,c.y-3,c.z-4},{c.x+4,c.y+3,c.z+4}};
            if((!fixed_radius||lod_enabled)&&!bench_union&&!visual_probe&&quality==mc::MeshQuality::full){
                const auto plan=mc::plan_mesh_admission(textured_cache.section_sizes(),pos,textured_cache.mesh_storage_bytes(mesh.vertices.size()),gpu_bytes,texture_mesh_cap,linearSpaceFree(),near,camera(),false,nullptr,16);
                if(plan.state==mc::AdmissionState::retire_then_try){
                    for(auto victim:plan.victims){auto it=meshes.find(victim);if(it!=meshes.end()){retire(it);meshes.erase(it);deferred.insert(victim);++adaptive_evictions;}}
                    uploaded=textured_cache.upload(pos,mesh);
                }
            }
            if(!uploaded){budget_limited=true;++refusals;deferred.insert(pos);return;}
        }
        if(mesh.vertices.empty())meshes.erase(pos);
        else meshes[pos]={nullptr,textured_cache.mesh_storage_bytes(mesh.vertices.size()),mesh.vertices.size(),mc::compute_mesh_pass_bounds(mesh)};
        gpu_bytes=textured_cache.mesh_bytes();resolved.insert(pos);const auto old=resident_quality.find(pos);if(old!=resident_quality.end()){if(unsigned(old->second)>unsigned(quality))++lod_promotions;else if(unsigned(old->second)<unsigned(quality))++lod_demotions;}resident_quality[pos]=quality;++builds;
    }
    void rebuild_one(){
        refresh_quality();
        if(worker.core()>=0){
            mc::CompactMeshResult result;
            if(worker.poll(result)){
                auto match=in_flight.find(result.pos);
                if(match!=in_flight.end()&&match->second==result.generation){
                    in_flight.erase(match);
                    const auto tier=flight_quality.find(result.pos);
                    if(tier!=flight_quality.end()){
                        const auto quality=tier->second;flight_quality.erase(tier);
                        if(world.has_section(result.pos)){if(build_nearby(result.pos,radius)&&quality==desired_quality(result.pos)&&result.lod_merge==merge_factor(quality))upload_compact(result.pos,result.mesh,quality);else dirty.insert(result.pos);}
                    }
                }
            }
        }
        auto cam=camera();mc::SectionFrustum frustum;frustum.initialize(cam);
        if(view_cache){for(auto it=deferred.begin();it!=deferred.end();){if(build_nearby(*it,radius)&&frustum.visible(*it)){dirty.insert(*it);it=deferred.erase(it);}else ++it;}}
        if(dirty.empty())return;
        const auto center_pos=center();const int rr=int(radius);
        const mc::MeshWorkRegion region=bench_union&&fixed_radius?mc::MeshWorkRegion{{-rr-1,0,-rr-1},{rr+1,3,rr+1}}:mc::MeshWorkRegion{{center_pos.x-rr,center_pos.y-3,center_pos.z-rr},{center_pos.x+rr,center_pos.y+3,center_pos.z+rr}};
        const mc::MeshWorkRegion near=bench_union&&fixed_radius?mc::MeshWorkRegion{{-5,0,-5},{5,3,5}}:mc::MeshWorkRegion{{center_pos.x-4,center_pos.y-3,center_pos.z-4},{center_pos.x+4,center_pos.y+3,center_pos.z+4}};
        auto selected=mc::choose_mesh_work(dirty,lod_enabled?near:region,cam,{true,true,nullptr}).selected;
        if(selected==dirty.end()&&lod_enabled)selected=mc::choose_mesh_work(dirty,region,cam,{true,true,nullptr}).selected;
        if(selected==dirty.end())return;
        auto pos=*selected;dirty.erase(selected);const auto quality=desired_quality(pos);
        if(mc::definitely_empty_section_mesh(world,pos,style,this,geometry,this)){
            worker.cancel(pos);in_flight.erase(pos);flight_quality.erase(pos);auto old=meshes.find(pos);if(old!=meshes.end()){retire(old);meshes.erase(old);}resolved.insert(pos);resident_quality[pos]=mc::MeshQuality::full;++empty_skips;return;
        }
        if(textured){
            if(worker.core()>=0&&!worker.can_submit(pos)){dirty.insert(pos);return;}
            mc::FluidMaterialBridge fluids{&fluid_table,&vanilla_materials};
            auto snapshot=mc::capture_section_mesh(world,pos,lighting,fluid_bound?mc::FluidMaterialBridge::classify:nullptr,fluid_bound?&fluids:nullptr);
            if(worker.core()>=0){
                const auto gen=++generation;
                if(worker.submit(std::move(snapshot),gen,merge_factor(quality))){in_flight[pos]=gen;flight_quality[pos]=quality;}
                else dirty.insert(pos);
            }else upload_compact(pos,mc::build_compact_mesh(snapshot,active_atlas(),48000,style,this,vanilla_assets?tile:nullptr,this,0,geometry,this,alpha,this,vanilla_assets?mc::FullVanillaMaterials::tint_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,vanilla_assets?mc::FullVanillaMaterials::uv_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,merge_factor(quality),biome_bound?&biome_tints:nullptr,biome_bound?mc::FullVanillaMaterials::biome_kind_cb:nullptr,biome_bound?&vanilla_materials:nullptr),quality);
            return;
        }
        const size_t max_vertices=65532;
        auto mesh=mc::build_section_mesh(world,pos,max_vertices,style,this);
        if(!mesh.complete){budget_limited=true;++refusals;return;}
        auto bytes=mesh.vertices.size()*sizeof(mc::MeshVertex);
        auto prev=meshes.find(pos);size_t prior=prev==meshes.end()?0:prev->second.bytes;
        if(bytes>gpu_budget-(gpu_bytes-prior)||bytes+4u*1024u*1024u>linearSpaceFree()){budget_limited=true;++refusals;deferred.insert(pos);return;}
        // Finish the previous frame before retiring any buffers it can still read.
        // Queue completion established by owner loop.
        void* vbo=bytes?linearAlloc(bytes):nullptr;
        if(bytes&&!vbo){budget_limited=true;++refusals;deferred.insert(pos);return;}
        if(bytes){std::memcpy(vbo,mesh.vertices.data(),bytes);GSPGPU_FlushDataCache(vbo,bytes);}
        if(prev!=meshes.end()){
            if(prev->second.vbo)linearFree(prev->second.vbo);
            gpu_bytes-=prior;meshes.erase(prev);
        }
        if(vbo){meshes.emplace(pos,DrawMesh{vbo,bytes,mesh.vertices.size()});gpu_bytes+=bytes;}
        resolved.insert(pos);resident_quality[pos]=mc::MeshQuality::full;++builds;
    }
    void clear(){
        for(auto row:in_flight){worker.cancel(row.first);}
        in_flight.clear();flight_quality.clear();resident_quality.clear();quality_center_valid=false;
        // Owner loop established queue completion before mutation.
        if(textured)textured_cache.clear();else for(auto& m:meshes)if(m.second.vbo)linearFree(m.second.vbo);
        meshes.clear();connectivity.clear();pvs_valid=false;last_pvs=0;pvs_result={};gpu_bytes=textured?textured_cache.mesh_bytes():0;dirty.clear();deferred.clear();resolved.clear();pending_retirement.clear();dirty_batch.clear();light_dirty.clear();workload.reset();retry_deferred=false;
    }
    void draw(const C3D_Mtx& proj){
        drawn_sections=drawn_vertices=draw_calls=0;
        const auto cam=camera();mc::SectionFrustum frustum;frustum.initialize(cam);
        visible.clear();
        for(const auto& kv:meshes)if(nearby(kv.first,radius)&&(!pvs_valid||std::binary_search(pvs_result.sections.begin(),pvs_result.sections.end(),kv.first))&&(textured?(mc::mesh_pass_visible(frustum,kv.first,kv.second.bounds[0])||mc::mesh_pass_visible(frustum,kv.first,kv.second.bounds[1])):frustum.visible(kv.first)))visible.push_back(kv.first);
        mc::sort_section_positions(visible,cam,false);
        if(textured){
            const auto d=game.direction();
            C3D_Mtx view,base;
            Mtx_LookAt(&view,FVec4_New(0,0,0,1),FVec4_New(d.x,d.y,d.z,1),FVec4_New(0,1,0,0),false);
            Mtx_Multiply(&base,&proj,&view);
            for(unsigned pass=0;pass<2;++pass){
                if(!textured_cache.begin_pass(pass!=0))continue;
                if(pass)mc::sort_section_positions(visible,cam,true);
                for(auto q:visible){
                    const auto vertices=textured_cache.pass_source_vertices(q,pass!=0);if(!vertices||!mc::mesh_pass_visible(frustum,q,meshes.at(q).bounds[pass]))continue;
                    C3D_Mtx m=base;Mtx_Translate(&m,float(double(q.x)*16-cam.x),float(double(q.y)*16-cam.y),float(double(q.z)*16-cam.z),true);
                    const bool drew=textured_cache.draw_section(q,m);
                    if(drew){++draw_calls;drawn_vertices+=vertices;if(!pass||!textured_cache.pass_source_vertices(q,false))++drawn_sections;}
                }
            }
            return;
        }
        for(auto q:visible){
            auto& m=meshes.at(q);
            auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);BufInfo_Add(buf,m.vbo,sizeof(mc::MeshVertex),2,0x10);
            C3D_DrawArrays(GPU_TRIANGLES,0,m.vertices);++draw_calls;++drawn_sections;drawn_vertices+=m.vertices;
        }
    }
};
struct StatusMenu {
    mc::ClientSession session;
    mc::ModRegistry fixture_registry;
    bool fixture_probe=false,fixture_view=false,fixture_loaded=false,world_change=false;
    uint64_t observed_world_generation=0;
    void* soc_mem=nullptr;
    u64 ready_since=0;
    std::string note="No server status requested";
    StatusMenu()=default;
    ~StatusMenu(){shutdown();}
    void shutdown(){stop();if(soc_mem){socExit();free(soc_mem);soc_mem=nullptr;}}
    void stop(){session.close();fixture_probe=false;}
    void stop_to_demo(Scene& scene){stop();scene.lighting=nullptr;scene.dimension_known=false;if(fixture_view){fixture_view=false;fixture_loaded=false;scene.reset_demo();}}
    bool init(){
        if(soc_mem)return true;
        void* p=memalign(0x1000,0x100000);
        if(!p){note="Network memory allocation failed";return false;}
        if(R_FAILED(socInit(static_cast<u32*>(p),0x100000))){free(p);note="SOC unavailable";return false;}
        soc_mem=p;return true;
    }
    void request(Scene& scene,bool want_fixture){
        // APT's software keyboard screen-capture transition faulted in v7. For
        // this controlled development fixture, accept only an explicit local file
        // on user ZR input. No automatic connection or DNS names, no account flow.
        if(!want_fixture){note="Keyboard disabled pending capture-path repair";return;}
        char entered[261]={};auto* f=std::fopen("sdmc:/voxellink-fixture-endpoint.txt","rb");
        if(!f){note="Set /voxellink-fixture-endpoint.txt to private IP:port";return;}
        const size_t n=std::fread(entered,1,sizeof(entered),f);const bool complete=std::feof(f)&&!std::ferror(f);std::fclose(f);
        mc::Endpoint ep;
        if(!complete||n>260||!mc::parse_fixture_endpoint(std::string(entered,n),ep)){note="Invalid private fixture endpoint file";return;}
        request_endpoint(scene,ep,want_fixture);
    }
    void request_endpoint(Scene& scene,const mc::Endpoint& ep,bool want_fixture){
        stop_to_demo(scene);fixture_probe=want_fixture;if(!init())return;
        if(!session.begin_status(ep,3000)){note="Connect failed: "+mc::printable_preview(session.error(),56);stop();return;}
        ready_since=monotonic_ms();note=want_fixture?"Checking private synthetic fixture":"Fetching server status (no login)";
    }
    void sync_scene_metadata(Scene& scene){
        const auto generation=session.world_generation();
        if(generation!=observed_world_generation){observed_world_generation=generation;fixture_loaded=false;world_change=true;}
        scene.dimension_known=session.dimension_joined();if(scene.dimension_known){scene.dimension_min=session.min_section_y();scene.dimension_max=session.max_section_y_exclusive();}
        scene.lighting=fixture_view?&session.lighting():nullptr;
    }
    bool pump_live_cpu(Scene& scene){
        if(!fixture_view||!session.active()||session.state()!=mc::State::play)return false;
        const bool ok=session.pump();sync_scene_metadata(scene);scene.flush_dirty_batch(); // only CPU world/registry callbacks, no GPU retirement
        if(!ok||session.state()==mc::State::failed||session.state()==mc::State::closed){note="Network: "+mc::printable_preview(session.error(),74);stop();return false;}
        return session.state()==mc::State::play;
    }
    void pump(Scene& scene){
        if(!session.active())return;
        if(session.state()!=mc::State::play&&monotonic_ms()-ready_since>8000){note="Status/configuration timed out";stop();return;}
        const bool ok=session.pump();sync_scene_metadata(scene);scene.flush_dirty_batch();
        if(session.state()==mc::State::status_done){
            if(fixture_probe){
                fixture_probe=false;
                if(!session.verified_fixture()){note="Refused: not the controlled synthetic fixture";stop();return;}
                scene.clear();scene.world=mc::World{24u*1024u*1024u,16384};scene.game.reset();fixture_registry.clear();
                session.section_changed=[&scene](mc::SectionPos pos){scene.queue_section(pos);};
                session.block_changed=[&scene](int32_t x,int32_t y,int32_t z){scene.queue_block(x,y,z);};
                session.light_changed=[&scene](mc::SectionPos p){scene.queue_light(p);};
                if(!session.begin_fixture(scene.world,scene.game,fixture_registry)){note="Fixture connection failed: "+mc::printable_preview(session.error(),58);stop();scene.reset_demo();return;}
                fixture_view=true;fixture_loaded=false;world_change=true;observed_world_generation=session.world_generation();ready_since=monotonic_ms();note="Synthetic fixture login/configuration";
            }else{note="Status: "+mc::printable_preview(session.status_response(),90);stop();}
        }else if(fixture_view&&session.state()==mc::State::play){note="Synthetic fixture, not real multiplayer";}
        else if(!ok||session.state()==mc::State::failed||session.state()==mc::State::closed){
            note="Network: "+mc::printable_preview(session.error(),74);stop();
        }
    }
};

}
int main(){
    startup_stage("v20 main entered",true);
    gfxInitDefault();gfxSet3D(false);gfxSetWide(false);PrintConsole* bottom=consoleInit(GFX_BOTTOM,nullptr);startup_stage("graphics and console initialized");
    bool n3ds=false;const Result hardware_result=APT_CheckNew3DS(&n3ds);if(R_FAILED(hardware_result)){startup_error("APT hardware query failed");gfxExit();return 1;}
    if(!n3ds){startup_stage("unsupported hardware");puts("New Nintendo 3DS required. START to exit.");while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}gfxExit();return 0;}
    const u32 app_memory=osGetMemRegionSize(MEMREGION_APPLICATION);
    if(app_memory!=178u*1024u*1024u){startup_stage("insufficient application memory mode");puts("178 MiB N3DS application mode required.\nSTART to exit.");while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}gfxExit();return 0;}
    osSetSpeedupEnable(true);startup_stage("New3DS application memory admitted");
    if(auto*f=std::fopen("sdmc:/voxellink-m7-v20-memory-start.csv","a+")){std::fprintf(f,"region_bytes,heap_reserved,linear_reserved,linear_free\n%lu,%lu,%lu,%lu\n",(unsigned long)app_memory,(unsigned long)envGetHeapSize(),(unsigned long)envGetLinearHeapSize(),(unsigned long)linearSpaceFree());std::fclose(f);}
    puts("VoxelLink3DS | development 0.2\n400x240 / 178MiB target / local prototype\nNo verified online account yet.");
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){startup_error("C3D_Init failed");gfxExit();return 1;}startup_stage("C3D initialized");
    auto* target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    if(!target){startup_error("render target allocation failed");C3D_Fini();gfxExit();return 1;}
    C3D_RenderTargetSetOutput(target,GFX_TOP,GFX_LEFT,GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
    auto* dvlb=DVLB_ParseFile((u32*)vshader_shbin,vshader_shbin_size);
    if(!dvlb||dvlb->numDVLE<1){if(dvlb)DVLB_Free(dvlb);startup_error("flat shader parse failed");C3D_Fini();gfxExit();return 1;}
    shaderProgram_s program{};
    if(R_FAILED(shaderProgramInit(&program))){DVLB_Free(dvlb);startup_error("shader program init failed");C3D_Fini();gfxExit();return 1;}
    if(R_FAILED(shaderProgramSetVsh(&program,&dvlb->DVLE[0]))){shaderProgramFree(&program);DVLB_Free(dvlb);startup_error("shader binding failed");C3D_Fini();gfxExit();return 1;}
    C3D_BindProgram(&program);
    const int uniform=shaderInstanceGetUniformLocation(program.vertexShader,"projection");
    if(uniform<0){startup_error("projection uniform unavailable");C3D_Fini();shaderProgramFree(&program);DVLB_Free(dvlb);gfxExit();return 1;}startup_stage("flat shader ready");
    auto* attr=C3D_GetAttrInfo();AttrInfo_Init(attr);AttrInfo_AddLoader(attr,0,GPU_FLOAT,3);AttrInfo_AddLoader(attr,1,GPU_FLOAT,4);
    auto* env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR,GPU_PRIMARY_COLOR);C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
    C3D_CullFace(GPU_CULL_NONE);C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_ALL);
    C3D_Mtx proj;Mtx_PerspTilt(&proj,C3D_AngleFromDegrees(65),400.0f/240.0f,.1f,96.0f,false);
    // Benchmark scratch below is static owner-only storage, not main-thread stack.
    static Scene scene;scene.fallback_program=&program;startup_stage("initial physically qualified aligned16 renderer");scene.init_textured();startup_stage(scene.textured?"textured atlas ready":"flat fallback selected");if(scene.textured){scene.start_worker();startup_stage(scene.worker.core()>=0?"preferred async worker ready":"synchronous worker fallback");}scene.demo();startup_stage("demo world ready");static StatusMenu status;mc::GameplayControls controls;mc::UnavailableAuthTransport auth_unavailable;mc::AuthWorker auth_worker(auth_unavailable);auth_worker.configure({},false,false);Thread auth_thread=threadCreate(auth_worker_entry,&auth_worker,32*1024,0x32,0,false);bool auth_open=false,profiles_open=false,inspect_open=false,dead_modal=false;std::string inspect_text;mc::ServerProfiles server_profiles;size_t profile_index=0;bool profiles_redraw=true;mc::TouchKeyboard keyboard;EntityBatch entity_batch;static std::array<mc::DemoEntity,mc::demo_entity_max> demo_entities{};static std::array<mc::EntityModelInput,mc::Gameplay::max_entities> entity_inputs{};static std::array<mc::EntityPart,mc::Gameplay::max_entities> entity_parts{};mc::EntityModelStats entity_stats{};
    u64 last=monotonic_ms(),stats_start=last;unsigned frames=0;int slot=0;
    bool benchmarking=false,bench_loading=false;unsigned bench_index=0;size_t bench_pos=0;u64 bench_started=0,bench_steady=0;
    std::vector<mc::SectionPos> bench_plan;static std::array<mc::BlockState,mc::SECTION_VOLUME> bench_data{};TraceCapture trace;
    bool fixture_play_trace=false,fixture_auto=false;u64 fixture_auto_started=0;

    double frame_max=0.,frame_sum=0.,mesh_sum=0.,net_sum=0.,gpu_sum=0.,pending_adapt=-1.;
    mc::FrameMetrics telemetry;
    unsigned over33=0,frame_failures=0,diagnostic_frames=0,early_attempts=0;bool first_frame=false,exit_requested=false;mc::UiEdgeLatch ui_latch;u64 keyboard_drawn_revision=UINT64_MAX;u64 queue_busy_since=0;bool queue_busy_reported=false;unsigned queue_busy_events=0,busy_pumps=0,busy_ticks=0;
    while(aptMainLoop()){
        const u64 now=monotonic_ms();
        const double elapsed_ms=now>=last?double(now-last):0.;const double seconds=std::min(.2,elapsed_ms/1000.);last=now;
        hidScanInput();auto held=hidKeysHeld();auto down=hidKeysDown();if(down&KEY_START)exit_requested=true;
        // A release completes an already explicitly held user action, even
        // if the GPU is busy or a local UI opened before the button went up.
        if(status.fixture_view&&status.session.active()&&scene.game.item_use_pending()&&!(held&KEY_X))scene.game.release_item();
        if(!try_gpu_idle()){
            // The GX queue owns VBO resources, not the CPU world or sockets.
            // Continue only established Play work; login transitions and all
            // GPU mutation stay under the real owner fence. Discrete actions
            // are never replayed, and a modal suppresses movement.
            if(!exit_requested&&status.fixture_view&&status.session.active()&&status.session.state()==mc::State::play){
                const auto net_tick=svcGetSystemTick();const bool live=status.pump_live_cpu(scene);net_sum+=(svcGetSystemTick()-net_tick)/CPU_TICKS_PER_MSEC;++busy_pumps;
                if(live){mc::Input move{};if(!controls.inventory()&&!auth_open&&!profiles_open&&!inspect_open&&keyboard.state()!=mc::KeyboardState::editing){
                    circlePosition c{},s{};hidCircleRead(&c);hidCstickRead(&s);
                    mc::DeviceInput device{c.dx,c.dy,s.dx,s.dy,bool(held&KEY_LEFT),bool(held&KEY_RIGHT),bool(held&KEY_UP),bool(held&KEY_DOWN),bool(held&KEY_A),bool(held&KEY_B),bool(held&KEY_L)};
                    move=mc::normalize_device_input(device,mc::InputProfile{},seconds);
                    if(fixture_auto&&status.fixture_loaded){const double t=double(now>=fixture_auto_started?now-fixture_auto_started:0)/1000.;move={};move.forward=1.f;move.yaw_delta=float(seconds*8.);move.jump=std::fmod(t,2.)<.2;}
                }busy_ticks+=scene.game.update(seconds,move,scene.query());}
            }
            // Local-only chords, never delayed gameplay, network or auth actions.
            if(!status.fixture_view&&!auth_open&&!profiles_open&&!inspect_open&&keyboard.state()!=mc::KeyboardState::editing){
                u32 mask=0;if(benchmarking){if(!(held&KEY_L))mask=KEY_Y;}else{if(held&KEY_L)mask=KEY_LEFT|KEY_RIGHT|KEY_UP|KEY_DOWN|KEY_SELECT;if(held&KEY_X)mask|=KEY_Y;}
                ui_latch.capture(now,mask,{down,held,0,0,false});
            }
            if(!queue_busy_since){queue_busy_since=now;queue_busy_reported=false;if(queue_busy_events++<4&&!benchmarking&&!fixture_play_trace)startup_stage("owner queue idle refused; resources retained");}
            if(now-queue_busy_since>500&&!queue_busy_reported){queue_busy_reported=true;consoleClear();puts("GPU queue busy. No buffers freed.\nSTART requests safe exit.\nHOME if recovery is needed.");}
            svcSleepThread(10000000);continue;
        }
        if(queue_busy_since){if(queue_busy_events<=4&&!benchmarking&&!fixture_play_trace)startup_stage("owner queue idle recovered");queue_busy_since=0;}
        if(exit_requested)break;
        bool replayed_ui=false;mc::UiEdge ui_edge{};
        if(!down&&ui_latch.take(now,ui_edge)){down=ui_edge.down;held=ui_edge.held;replayed_ui=true;}
        else if(down)ui_latch.clear();
        if(pending_adapt>=0){scene.adapt(pending_adapt);pending_adapt=-1.;}
        // User may select a safe flat fallback; mixed-width GPU compact mode is
        // intentionally inaccessible until an independent physical qualification.
        if((down&KEY_LEFT)&&(held&KEY_L)&&!profiles_open&&!status.fixture_view&&!benchmarking){scene.pvs_enabled=!scene.pvs_enabled;scene.pvs_valid=false;scene.last_pvs=0;status.note=scene.pvs_enabled?"Conservative connectivity enabled":"Frustum-only full-detail mode";}
        if((down&KEY_UP)&&(held&KEY_L)&&!profiles_open&&!status.fixture_view&&!benchmarking){
            if(!scene.fixed_radius){scene.fixed_radius=4;scene.lod_enabled=false;}
            else if(scene.fixed_radius==4){scene.fixed_radius=6;scene.lod_enabled=false;}
            else if(scene.fixed_radius==6&&!scene.lod_enabled){scene.fixed_radius=8;}
            else if(scene.fixed_radius==8&&!scene.lod_enabled){scene.fixed_radius=6;scene.lod_enabled=true;}
            else if(scene.fixed_radius==6&&scene.lod_enabled){scene.fixed_radius=8;}
            else {scene.fixed_radius=0;scene.lod_enabled=true;}
            scene.quality_center_valid=false;
            if(scene.fixed_radius)scene.radius=scene.fixed_radius;
            status.note=scene.fixed_radius?"Fixed radius "+std::to_string(scene.fixed_radius)+(scene.lod_enabled?" near4 + LOD":" full detail"):"Adaptive near4 + LOD";
        }
        if((held&KEY_L)&&(down&(KEY_RIGHT|KEY_DOWN))&&!profiles_open&&!status.fixture_view&&!benchmarking&&diagnostic_frames>=4&&scene.textured){
            scene.clear();scene.worker.stop();scene.textured_cache.release(&program);scene.textured=false;
            if(down&KEY_RIGHT)scene.vertex_path=scene.vertex_path==mc::AtlasVertexPath::float32?mc::AtlasVertexPath::float_indexed:scene.vertex_path==mc::AtlasVertexPath::float_indexed?mc::AtlasVertexPath::paired_color_indexed:scene.vertex_path==mc::AtlasVertexPath::paired_color_indexed?mc::AtlasVertexPath::paired_position_indexed:scene.vertex_path==mc::AtlasVertexPath::paired_position_indexed?mc::AtlasVertexPath::aligned_short_indexed:scene.vertex_path==mc::AtlasVertexPath::aligned_short_indexed?mc::AtlasVertexPath::aligned_precise_indexed:mc::AtlasVertexPath::float32;
            if(down&KEY_DOWN){const size_t cap=scene.texture_mesh_cap==16u*1024u*1024u?24u*1024u*1024u:scene.texture_mesh_cap==24u*1024u*1024u?32u*1024u*1024u:scene.texture_mesh_cap==32u*1024u*1024u?48u*1024u*1024u:16u*1024u*1024u;if(cap+4u*1024u*1024u<=linearSpaceFree())scene.texture_mesh_cap=cap;}
            if(scene.visual_probe)scene.reset_visual_probe();else scene.reset_demo();scene.init_textured();if(scene.textured)scene.start_worker();
            status.note=scene.textured?std::string("Renderer ")+scene.path_name()+" cap "+std::to_string(scene.texture_mesh_cap/(1024*1024))+" MiB":"Renderer unavailable; flat fallback";
            diagnostic_frames=0;early_attempts=0;
        }
        if((down&KEY_X)&&(held&KEY_L)&&!profiles_open&&!status.fixture_view&&!benchmarking&&diagnostic_frames>=4){
            scene.clear();scene.worker.stop();
            if(scene.textured){scene.textured_cache.release(&program);scene.textured=false;scene.atlas_stage=0;startup_stage("user selected flat fallback");}
            else {scene.init_textured();if(scene.textured)scene.start_worker();startup_stage(scene.textured?"user selected float atlas":"float atlas unavailable");}
            diagnostic_frames=0;early_attempts=0;if(scene.visual_probe)scene.reset_visual_probe();else scene.demo();
        }
        if(!profiles_open&&(down&KEY_A)&&(held&KEY_L)&&scene.textured&&diagnostic_frames>=4){
            if(scene.worker.core()>=0){scene.worker.stop();for(auto row:scene.in_flight)scene.dirty.insert(row.first);scene.in_flight.clear();scene.flight_quality.clear();startup_stage("user selected synchronous mesh");}
            else {
            startup_stage("explicit async float upload worker requested");scene.start_worker();
            startup_stage(scene.worker.core()>=0?"explicit worker ready":"worker unavailable; synchronous remains");
            if(scene.worker.core()>=0)for(const auto& row:scene.world.sections())scene.dirty.insert(row.first);
            }
        }
        if(!profiles_open&&!inspect_open&&(down&KEY_ZL)){auth_open=!auth_open;controls.reset();if(auth_open){status.stop_to_demo(scene);if(benchmarking){trace.finish();scene.reset_demo();}benchmarking=false;}}
        if(auth_open){
            if(!(down&KEY_ZL))auth_worker.submit(mc::auth_panel_3ds_input(down),true);
            if(auth_worker.take_tls_request())status.note="TLS transport not provisioned in this build";
            auto view=auth_worker.snapshot();mc::auth_panel_3ds_draw(view.view());
            printf("\x1b[28;1H ZL return / START exit");
            gspWaitForVBlank();continue;
        }
        if((down&KEY_SELECT)&&(held&KEY_L)&&!profiles_open&&!status.fixture_view&&!benchmarking){
            const bool was=scene.visual_probe;if(was){scene.reset_demo();status.note="Returned to local demo";}
            else {scene.reset_visual_probe();status.note="Static material oracle";}
            ui_latch.clear();down&=~KEY_SELECT;
        }
        if((down&KEY_SELECT)&&(held&KEY_L)&&status.fixture_view&&!profiles_open&&keyboard.state()!=mc::KeyboardState::editing){
            if(inspect_open){inspect_open=false;inspect_text.clear();consoleClear();}
            else{
                const auto hit=scene.game.target(scene.query());
                if(hit.hit){
                    const auto& records=status.session.block_entities().records();
                    auto found=records.find({hit.block.x,hit.block.y,hit.block.z});
                    if(found!=records.end()&&found->second.tag_retained&&!found->second.tag.empty()){
                        const auto& be=found->second;const auto* type=scene.visual_type(status.fixture_registry,"minecraft:block_entity_type",be.type);
                        if(type&&(std::string_view(type)=="minecraft:sign"||std::string_view(type)=="minecraft:hanging_sign")){
                            mc::SignVisual sign;if(mc::decode_sign_visual(be.tag.data(),be.tag.size(),sign)){inspect_text=mc::sign_console_preview(sign,false)+"\nBack:\n"+mc::sign_console_preview(sign,true);inspect_open=true;}
                        }else if(type&&std::string_view(type)=="minecraft:banner"){
                            mc::BannerVisual banner;if(mc::decode_banner_visual(be.tag.data(),be.tag.size(),banner)){inspect_text="Banner patterns: "+std::to_string(banner.patterns.size());inspect_open=true;}
                        }
                    }
                }
                if(!inspect_open)status.note="No verified local sign/banner metadata";
            }
            down&=~KEY_SELECT;
            if(inspect_open){consoleClear();printf("Block metadata (read-only)\n%s\nB return\n",inspect_text.c_str());}
        }
        if(inspect_open){
            if(down&KEY_B){inspect_open=false;inspect_text.clear();consoleClear();}
            status.pump(scene);
            if(scene.game.dead()||status.world_change||!status.fixture_view){inspect_open=false;inspect_text.clear();}
            gspWaitForVBlank();continue;
        }
        if((down&KEY_SELECT)&&!profiles_open&&keyboard.state()!=mc::KeyboardState::editing){
            std::ifstream profiles("sdmc:/voxellink-servers.vlp",std::ios::binary);
            if(profiles&&server_profiles.load(profiles)&&!server_profiles.entries().empty()){profiles_open=true;profile_index=0;profiles_redraw=true;down&=~KEY_SELECT;}
            else {keyboard.open(mc::KeyboardPurpose::endpoint);keyboard_drawn_revision=UINT64_MAX;}
            ui_latch.clear();
        }
        if(profiles_open){
            const auto& entries=server_profiles.entries();
            if(down&KEY_UP){if(profile_index)--profile_index;profiles_redraw=true;}
            if(down&KEY_DOWN){if(profile_index+1<entries.size())++profile_index;profiles_redraw=true;}
            const size_t page=profile_index/10;
            if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);const unsigned row=t.py/8;if(row>=3&&row<13&&page*10+row-3<entries.size()){profile_index=page*10+row-3;profiles_redraw=true;}}
            if(down&KEY_B){profiles_open=false;profiles_redraw=true;consoleClear();continue;}
            if(down&KEY_X){profiles_open=false;keyboard.open(mc::KeyboardPurpose::endpoint);keyboard_drawn_revision=UINT64_MAX;continue;}
            if(down&KEY_A){
                const auto& selected=entries[profile_index];
                if(selected.edition==mc::ServerEdition::java){
                    scene.visual_probe=false;status.request_endpoint(scene,selected.endpoint,selected.purpose==mc::ServerPurpose::fixture);profiles_open=false;consoleClear();continue;
                }
                status.note="Bedrock transport not supported";profiles_redraw=true;
            }
            if(profiles_redraw){
                consoleClear();printf("Server profiles (local)\nUp/Down or touch, A select\nB return / X manual endpoint\n");
                for(size_t i=page*10;i<entries.size()&&i<page*10+10;++i){const auto& e=entries[i];printf("%c %s %.30s\n",i==profile_index?'>':' ',e.edition==mc::ServerEdition::java?"J":"B",e.id.c_str());}
                const auto& selected=entries[profile_index];printf("\n%s:%u\n%s\n%s\n",mc::printable_preview(selected.endpoint.host,32).c_str(),unsigned(selected.endpoint.port),selected.purpose==mc::ServerPurpose::fixture?"Controlled fixture verification":"Normal Java status only",status.note.c_str());profiles_redraw=false;
            }
            status.pump(scene);gspWaitForVBlank();continue;
        }
        if(keyboard.state()==mc::KeyboardState::editing){
            if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);keyboard.touch(t.px,t.py);}
            if(down&KEY_A){keyboard.accept();}if(down&KEY_B){keyboard.cancel();}if(down&KEY_X){keyboard.backspace();}
            if(keyboard.state()==mc::KeyboardState::editing){if(keyboard_drawn_revision!=keyboard.revision()){consoleClear();printf("%s",keyboard.console().c_str());keyboard_drawn_revision=keyboard.revision();}status.pump(scene);gspWaitForVBlank();continue;}
        }
        if(keyboard.state()==mc::KeyboardState::accepted){mc::Endpoint ep;if(mc::parse_endpoint(keyboard.text(),ep))status.request_endpoint(scene,ep,false);else status.note="Invalid endpoint";keyboard.close();gspWaitForVBlank();continue;}
        if(keyboard.state()==mc::KeyboardState::cancelled){keyboard.close();gspWaitForVBlank();continue;}
        if(down&KEY_ZR){scene.visual_probe=false;fixture_auto=bool(held&KEY_L);fixture_auto_started=0;status.request(scene,true);stats_start=now;frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;telemetry={};}
        auto start_bench=[&](unsigned index){
            status.stop_to_demo(scene);scene.clear();scene.world=mc::World{24u*1024u*1024u,16384};scene.game.reset();
            bench_index=index;scene.visual_probe=false;scene.bench_union=true;scene.fixed_radius=scene.fixed_radius?scene.fixed_radius:4;scene.radius=scene.fixed_radius;bench_plan=mc::bench_positions(scene.radius+2);bench_pos=0;bench_steady=0;bench_loading=true;benchmarking=true;
            auto kind=mc::BenchWorld(bench_index);auto cam=mc::bench_camera(kind,0);scene.game.spawn({cam.x,cam.y,cam.z},cam.yaw,cam.pitch);
            status.note=std::string("Benchmark ")+mc::bench_world_name(kind);trace.begin(scene.run_label((std::string(mc::bench_world_name(kind))+"_load").c_str()),scene.worker.core());
            bench_started=monotonic_ms();last=stats_start=bench_started;frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;telemetry={};
        };
        if((down&KEY_Y)&&(held&KEY_X)){start_bench(0);}
        else if((down&KEY_Y)&&!(held&KEY_L)){status.stop_to_demo(scene);if(benchmarking)scene.reset_demo();benchmarking=false;trace.finish();status.note="Returned to local demo";}
        if(down&(KEY_SELECT|KEY_ZR)){if(benchmarking){trace.finish();scene.bench_union=false;}benchmarking=false;}
        if(benchmarking){
            auto kind=mc::BenchWorld(bench_index);
            if(bench_loading){
                for(unsigned n=0;n<4&&bench_pos<bench_plan.size();++n){auto p=bench_plan[bench_pos++];mc::generate_bench_section(kind,p,bench_data);if(scene.world.put_section(p,bench_data.data()))scene.mark_dirty(p);}
                bool near_dirty=std::any_of(scene.dirty.begin(),scene.dirty.end(),[&](auto p){return scene.build_nearby(p,scene.radius);});
                if(bench_pos==bench_plan.size()&&((!near_dirty&&scene.in_flight.empty()&&scene.coverage(true).resolved==scene.coverage(true).expected)||now-bench_started>=45000)){
                    bench_loading=false;status.note=scene.coverage(true).resolved==scene.coverage(true).expected?"Full mesh target resolved":"Partial mesh coverage (45s limit)";trace.begin(scene.run_label((std::string(mc::bench_world_name(kind))+"_steady").c_str()),scene.worker.core());bench_steady=monotonic_ms();last=stats_start=bench_steady;frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;telemetry={};
                }
            }else{
                double seconds=(now-bench_steady)/1000.;auto cam=mc::bench_camera(kind,seconds);scene.game.spawn({cam.x,cam.y,cam.z},cam.yaw,cam.pitch);
                if(now-bench_steady>=15000){if(bench_index+1<unsigned(mc::BenchWorld::count))start_bench(bench_index+1);else{trace.finish();benchmarking=false;scene.reset_demo();status.note="Six local worlds completed";}}
            }
        }
        if(early_attempts<4){startup_stage("early frame before network");++early_attempts;}else early_attempts=5;
        auto net_tick=svcGetSystemTick();status.pump(scene);
        if(status.world_change){controls.reset();dead_modal=false;inspect_open=false;inspect_text.clear();status.world_change=false;}
        const bool active_fixture=status.fixture_view&&status.session.active()&&status.session.state()==mc::State::play;
        if(active_fixture&&!fixture_play_trace){trace.begin(scene.run_label(fixture_auto?"fixture_scripted_connected":"fixture_connected"),scene.worker.core());fixture_play_trace=true;fixture_auto_started=monotonic_ms();last=stats_start=fixture_auto_started;}
        if(!active_fixture&&fixture_play_trace){trace.finish();fixture_play_trace=false;}
        net_sum+=(svcGetSystemTick()-net_tick)/CPU_TICKS_PER_MSEC;scene.retire_missing();
        circlePosition c{},s{};hidCircleRead(&c);hidCstickRead(&s);
        mc::DeviceInput device{c.dx,c.dy,s.dx,s.dy,bool(held&KEY_LEFT),bool(held&KEY_RIGHT),bool(held&KEY_UP),bool(held&KEY_DOWN),bool(held&KEY_A),bool(held&KEY_B),bool(held&KEY_L)};
        mc::Input in=mc::normalize_device_input(device,mc::InputProfile{},seconds);
        if(scene.visual_probe||replayed_ui||(!status.fixture_view&&(held&KEY_L)&&(held&(KEY_LEFT|KEY_RIGHT|KEY_UP|KEY_DOWN))))in={};
        if(fixture_auto&&active_fixture&&status.fixture_loaded){
            // Explicit L+ZR, verified synthetic fixture only: deterministic camera
            // movement workload, never a public server or a background account.
            const double t=double(now>=fixture_auto_started?now-fixture_auto_started:0)/1000.;in={};in.forward=1.f;in.yaw_delta=float(seconds*8.);in.jump=std::fmod(t,2.)<.2;
        }
        if(!scene.game.dead())dead_modal=false;
        if(!benchmarking&&status.fixture_view&&status.session.active()){
            mc::ControlFrame control{};control.move=in;control.drop_pressed=(down&KEY_B)&&(held&KEY_L);control.drop_stack=control.drop_pressed&&(held&KEY_R);control.mine_held=(held&KEY_R)&&!control.drop_pressed;if(control.drop_pressed)control.move.sprint=false;
            control.use_pressed=(down&KEY_X)&&!(held&KEY_R);
            if(control.use_pressed&&!controls.inventory()&&!scene.game.dead()&&scene.game.ready()&&!scene.game.target(scene.query()).hit){control.use_pressed=false;control.use_item_pressed=true;}
            control.finish_pressed=(down&KEY_X)&&(held&KEY_R);
            control.inventory_toggle=(down&KEY_Y)&&(held&KEY_L)&&!controls.inventory();
            control.close_pressed=(down&KEY_Y)&&(held&KEY_L)&&controls.inventory();
            touchPosition t{};if(down&KEY_TOUCH){hidTouchRead(&t);control.touch_pressed=true;control.touch_x=t.px;control.touch_y=t.py;control.secondary_click=controls.inventory()&&bool(held&KEY_L);}
            control.respawn_pressed=dead_modal&&scene.game.dead()&&((down&KEY_A)||(control.touch_pressed&&t.py>=72&&t.py<128));
            auto result=controls.update(scene.game,scene.query(),seconds,control);
            if(result.dead&&!dead_modal){dead_modal=true;consoleClear();puts("You died.\nA or touch here to respawn.\n\n\n\n\n\n\n\n[ Respawn ]");}
            if(control.respawn_pressed&&!result.action_failed)status.note="Respawn requested; waiting for server";
            if(result.action_failed)status.note="Fixture action not supported or not ready";
        }else{controls.reset();if(!benchmarking&&!status.fixture_view&&!scene.visual_probe)scene.game.update(seconds,in,scene.query());}
        if(!status.fixture_view&&(down&KEY_TOUCH)){touchPosition t{};hidTouchRead(&t);if(t.py>=180)slot=std::min(8,int(t.px/36));}
        if(!benchmarking&&!status.fixture_view&&!scene.visual_probe&&!(held&KEY_L)&&(down&(KEY_R|KEY_X))){
            auto hit=scene.game.target(scene.query());
            if(hit.hit){
                const auto p=hit.block;
                if(down&KEY_R){if(scene.world.set_block(p.x,p.y,p.z,0))scene.mark_block(p.x,p.y,p.z);}
                else {
                    static constexpr int offset[6][3]={{0,-1,0},{0,1,0},{0,0,-1},{0,0,1},{-1,0,0},{1,0,0}};
                    const auto& d=offset[static_cast<unsigned>(hit.face)];
                    const int x=p.x+d[0],y=p.y+d[1],z=p.z+d[2];
                    if(scene.world.has_section(mc::section_position(x,y,z))&&scene.world.block(x,y,z)==0&&scene.world.set_block(x,y,z,1+slot%3))scene.mark_block(x,y,z);
                }
            }
        }
        if(early_attempts<=4)startup_stage("early frame before mesh");
        const auto mesh_tick=svcGetSystemTick();scene.refresh_pvs(now);scene.rebuild_one();if(early_attempts<=4)startup_stage("early frame mesh completed");mesh_sum+=(svcGetSystemTick()-mesh_tick)/CPU_TICKS_PER_MSEC;
        const auto& p=scene.game.player().position;const auto dir=scene.game.direction();
        if(!status.fixture_view&&!scene.visual_probe&&p.y<0)scene.game.spawn({8,9,8},0,12);
        C3D_FVec eye=FVec4_New(p.x,scene.game.eye_y(),p.z,1),look=FVec4_New(p.x+dir.x,scene.game.eye_y()+dir.y,p.z+dir.z,1),up=FVec4_New(0,1,0,0);
        Mtx_PerspTilt(&proj,C3D_AngleFromDegrees(65),400.0f/240.0f,.1f,float(scene.far_distance()),false);
        C3D_Mtx view,mvp;Mtx_LookAt(&view,eye,look,up,false);Mtx_Multiply(&mvp,&proj,&view);
        if((benchmarking&&bench_index==unsigned(mc::BenchWorld::entities))||status.fixture_view){
            entity_batch.begin();size_t model_count=0;
            if(benchmarking&&bench_index==unsigned(mc::BenchWorld::entities)){
                auto n=mc::sample_demo_entities(bench_steady&&now>=bench_steady?now-bench_steady:0,{8,10,8},demo_entities.data(),demo_entities.size());
                for(size_t i=0;i<n&&model_count<entity_inputs.size();++i){auto& e=demo_entities[i];entity_inputs[model_count++]={e.position,e.width,e.height,e.yaw,e.pose,e.color,static_cast<int32_t>(i),true,true};}
            }else for(const auto& e:scene.game.entities()){
                if(model_count==entity_inputs.size())break;
                const auto* type=scene.visual_type(status.fixture_registry,"minecraft:entity_type",e.type);
                auto proxy=mc::entity_proxy(type,e);
                if(!mc::proxy_contains_camera(proxy,{p.x,scene.game.eye_y(),p.z}))entity_inputs[model_count++]=proxy;
            }
            const auto part_count=mc::build_entity_parts(entity_inputs.data(),model_count,p,entity_parts.data(),entity_parts.size(),entity_stats,48.);
            for(size_t i=0;i<part_count;++i){const auto& e=entity_parts[i];entity_batch.box(e.position,e.width,e.height,e.color);}
            entity_batch.upload();
        }else {entity_batch.count=0;entity_stats={};}
        if(early_attempts<=4)startup_stage("early frame before nonblocking begin");
        if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK)){
            if(++frame_failures==1&&!benchmarking&&!fixture_play_trace){startup_stage("frame begin refused");}
            svcSleepThread(1000000);continue;
        }
        u32 sky=0x8bc6edff;
        if(scene.biome_bound&&scene.lighting){
            const auto env=scene.biome_tints.environment(*scene.lighting,int32_t(std::floor(p.x)),int32_t(std::floor(scene.game.eye_y())),int32_t(std::floor(p.z)));
            if(env.known_sky)sky=(u32(env.sky[0])<<24)|(u32(env.sky[1])<<16)|(u32(env.sky[2])<<8)|255u;
        }
        C3D_RenderTargetClear(target,C3D_CLEAR_ALL,sky,0);
        if(!C3D_FrameDrawOn(target)){C3D_FrameEnd(0);if(++frame_failures==1&&!benchmarking&&!fixture_play_trace)startup_stage("frame target refused");svcSleepThread(1000000);continue;}
        if(early_attempts<=4)startup_stage("early frame target ready");
        if(!scene.textured)flat_state(program,uniform,mvp);
        scene.draw(proj);if(entity_batch.count){flat_state(program,uniform,mvp);auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);if(BufInfo_Add(buf,entity_batch.vbo,sizeof(mc::MeshVertex),2,0x10)>=0)C3D_DrawArrays(GPU_TRIANGLES,0,entity_batch.count);}
        if(early_attempts<=4){startup_stage("early frame draws recorded");}C3D_FrameEnd(0);
        if(early_attempts<=4){startup_stage("early frame ended");}
        if(diagnostic_frames<4)++diagnostic_frames;
        if(!first_frame){startup_stage("first submitted frame");first_frame=true;}
        if(status.fixture_view&&!status.fixture_loaded&&status.session.active()&&scene.game.ready()&&scene.world.has_section(scene.center())&&!scene.meshes.empty())status.fixture_loaded=status.session.fixture_ready();
        if(early_attempts<=4)startup_stage("early frame before vblank");
        gspWaitForVBlank();
        if(early_attempts<=4)startup_stage("early frame vblank completed");
        ++frames;trace.submitted(svcGetSystemTick());telemetry.add(elapsed_ms);
        const auto frame_ms=elapsed_ms;frame_sum+=frame_ms;frame_max=std::max(frame_max,frame_ms);if(frame_ms>33.333)++over33;
        gpu_sum+=C3D_GetDrawingTime();
        if(now>=stats_start&&now-stats_start>=600){
            if(benchmarking||status.fixture_view||scene.visual_probe){
                const auto cov=scene.coverage(false);const auto uni=scene.coverage(scene.bench_union);const auto cp=scene.center();const auto stream=status.session.stream_coverage(cp.x,cp.z,scene.radius);
                qa_coverage.append("%llu,%s,%u,%u,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%u,%lu,%lu,%lu,%.3f,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%u,%d,%d\n",(unsigned long long)now,scene.run_label(benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):scene.visual_probe?"probe":"fixture").c_str(),unsigned(benchmarking&&bench_loading),scene.fixed_radius,scene.radius,(unsigned long)cov.expected,(unsigned long)cov.loaded,(unsigned long)cov.resolved,(unsigned long)cov.nonempty,(unsigned long)uni.expected,(unsigned long)uni.loaded,(unsigned long)uni.resolved,(unsigned long)scene.gpu_bytes,(unsigned long)scene.texture_mesh_cap,(unsigned long)stream.expected_columns,(unsigned long)stream.loaded_columns,(unsigned long)stream.missing_columns,(unsigned long)stream.outside_columns,(unsigned long)stream.columns_received,(unsigned long)stream.columns_retired,(unsigned long)stream.peak_columns,stream.advertised_radius,(unsigned long)cov.visible_expected,(unsigned long)cov.visible_loaded,(unsigned long)cov.visible_resolved,queue_busy_events,(unsigned long)envGetHeapSize(),(unsigned long)envGetLinearHeapSize(),(unsigned long)vramSpaceFree(),(unsigned long)scene.draw_calls,(unsigned long)scene.textured_cache.texture_bytes(),(unsigned long)scene.textured_cache.shared_index_bytes(),(unsigned long)scene.textured_cache.vertex_bytes(),unsigned(scene.pvs_enabled),unsigned(scene.pvs_valid),(unsigned long)scene.pvs_result.culled,(unsigned long)scene.pvs_result.unknown,(unsigned long)scene.connectivity.cached(),scene.pvs_ms,(unsigned long)entity_stats.near_count,(unsigned long)entity_stats.mid_count,(unsigned long)entity_stats.far_count,(unsigned long)scene.pvs_result.working_bytes,(unsigned long)scene.pvs_result.retained_bytes_estimate,unsigned(scene.lod_enabled),(unsigned long)cov.full,(unsigned long)cov.lod2,(unsigned long)cov.lod4,(unsigned long)cov.near_coarse,(unsigned long)scene.lod_promotions,(unsigned long)scene.lod_demotions,scene.lod_limit,(unsigned long)(scene.lighting?scene.lighting->bytes():0),(unsigned long)(scene.lighting?scene.lighting->sections():0),(unsigned long)status.session.lighting_refusals(),unsigned(scene.dimension_known),int(scene.dimension_min),int(scene.dimension_max));
            }
            const double submitted=frames*1000./double(now-stats_start);pending_adapt=submitted;
            const auto near=scene.coverage(false,4,true);scene.near_loaded=near.loaded;scene.near_resolved=near.resolved;scene.near_expected=near.expected;
            scene.lod_limit=status.fixture_view?status.session.stream_coverage(scene.center().x,scene.center().z,4).advertised_radius:8;
            scene.receive_pending=status.session.queued_receive_bytes();
            scene.observed_gpu=frames?gpu_sum/frames:0.;scene.observed_mesh=frames?mesh_sum/frames:0.;scene.observed_net=frames?net_sum/frames:0.;
            if(benchmarking||status.fixture_view||status.fixture_probe||scene.visual_probe)telemetry_row(scene.run_label(benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):scene.visual_probe?"probe":"fixture").c_str(),now,telemetry,scene.world.bytes(),scene.world.section_count(),scene.gpu_bytes,status.session.sections_received(),frame_failures,scene.radius,scene.worker.core(),scene.worker.stats(),status.session.received_bytes(),status.session.sent_bytes(),status.session.queued_receive_bytes(),status.session.queued_send_bytes(),status.session.light_updates(),frames?mesh_sum/frames:0.,frames?net_sum/frames:0.,frames?gpu_sum/frames:0.,entity_batch.count,scene.builds,scene.refusals,scene.empty_skips,scene.drawn_sections,scene.drawn_vertices,scene.deferred.size(),busy_pumps,busy_ticks,unsigned(scene.workload_reason),scene.near_expected,scene.near_loaded,scene.near_resolved,scene.adaptive_evictions,scene.coalesced_invalidations);
            telemetry={};
            if(status.fixture_view&&scene.game.dead()){
                consoleClear();printf("You died.\nA or touch to respawn.\n%s\n\n\n\n\n\n\n[ Respawn ]\n",status.note.c_str());
                frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;continue;
            }
            if(status.fixture_view&&controls.inventory()){
                consoleClear();printf("%s",mc::inventory_console(scene.game,true,controls.container_page()).c_str());
                if(scene.item_icons&&bottom)mc::draw_bottom_inventory_icons(*scene.item_icons,mc::inventory_view(scene.game,true,controls.container_page()),bottom->frameBuffer);
                frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;continue;
            }
            consoleClear();printf("VoxelLink3DS | %s\n400x240 / %.1f submitted fps\n",benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):status.fixture_view?"SYNTHETIC FIXTURE":scene.visual_probe?"STATIC ORACLE":"LOCAL DEMO",submitted);
            printf("XYZ %.1f %.1f %.1f\nWorld %lu KiB / %lu sections\nGPU %lu KiB, radius %u\nLinear free %lu KiB / region %lu MiB\n",p.x,p.y,p.z,(unsigned long)(scene.world.bytes()/1024),(unsigned long)scene.world.section_count(),(unsigned long)(scene.gpu_bytes/1024),scene.radius,(unsigned long)(linearSpaceFree()/1024),(unsigned long)(app_memory/(1024*1024)));
            printf("Frame %.1f/%.1fms >33:%u\n",frame_sum/frames,frame_max,over33);
            if(frame_failures)printf("Failed frame starts: %u\n",frame_failures);
            printf("Mesh %.2f Net %.2f GPU %.2fms\n",mesh_sum/frames,net_sum/frames,gpu_sum/frames);
            printf("%s %luMiB C%d draw %lu/%lu\n",scene.textured?scene.path_name():"flat",(unsigned long)(scene.texture_mesh_cap/(1024*1024)),scene.worker.core(),(unsigned long)scene.drawn_sections,(unsigned long)scene.drawn_vertices);
            if(benchmarking)printf("Bench %u/6 %s %lu/%lu\n",bench_index+1,bench_loading?"load":"steady",(unsigned long)bench_pos,(unsigned long)bench_plan.size());
            if(scene.visual_probe)printf("Probe mesh %lu/%lu\n",(unsigned long)scene.resolved.size(),(unsigned long)scene.world.section_count());
            else if(benchmarking||status.fixture_view){auto cov=scene.coverage(false);printf("Mesh %lu/%lu loaded %lu\n",(unsigned long)cov.resolved,(unsigned long)cov.expected,(unsigned long)cov.loaded);if(scene.lod_enabled)printf("Full%lu  LOD2:%lu  LOD4:%lu\n",(unsigned long)cov.full,(unsigned long)cov.lod2,(unsigned long)cov.lod4);}
            if(scene.budget_limited)puts("Mesh budget limited");
            if(scene.vanilla_assets){const auto m=scene.vanilla_materials.stats();printf("Assets %lu/%lu, fallback %lu\n",(unsigned long)m.bound,(unsigned long)m.states,(unsigned long)m.unknown);}
            if(status.fixture_view){
                const auto& v=status.session.gameplay_vitals();
                if(v.known)printf("HP %.1f Food %lu XP %s%lu\n",v.health,(unsigned long)v.food,v.experience_known?"":"?",(unsigned long)v.experience_level);
                if(status.session.optional_packs_declined())printf("Optional packs declined %lu\n",(unsigned long)status.session.optional_packs_declined());
                if(status.session.required_pack_unsupported())puts("Required resource pack unsupported");
            }
            printf("Busy net/tick %u/%u policy%u ev%u\n",busy_pumps,busy_ticks,unsigned(scene.workload_reason),scene.adaptive_evictions);
            printf("Worker Q%lu/R%lu empty%u\n",(unsigned long)scene.worker.stats().pending,(unsigned long)scene.worker.stats().ready,scene.empty_skips);
            puts("Circle move  C/D-pad look\nA jump B sprint L sneak\nR/X local edit; fixture R then X dig\nL+X flat/atlas / L+A async\nL+UP radius / L+DOWN cap\nL+RIGHT renderer / LEFT PVS\nSELECT servers / L+SELECT inspect\nL+Y inventory / L+B drop\nZR fixture / L+ZR scripted\nZL sign-in readiness / Y demo\nY+X six worlds / START exit\nTouch below: select block");
            printf("%s\n",status.note.c_str());
            printf("\x1b[24;1H");for(int i=0;i<9;++i)printf(i==slot?"[%d] ":" %d  ",i+1);
            frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;
        }
    }
    trace.finish();startup_stage("normal shutdown requested");status.shutdown();auth_worker.stop();if(auth_thread){threadJoin(auth_thread,UINT64_MAX);threadFree(auth_thread);}if(!try_gpu_idle()){startup_stage("shutdown queue busy; resources retained until system exit");scene.worker.stop();return 1;}scene.clear();entity_batch.release();scene.worker.stop();scene.textured_cache.release(&program);shaderProgramFree(&program);DVLB_Free(dvlb);C3D_Fini();gfxExit();return 0;
}
