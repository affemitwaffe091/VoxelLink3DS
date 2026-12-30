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
#include "world.hpp"
#include "mesh.hpp"
#include "visibility.hpp"
#include "auth.hpp"
#include "auth_panel.hpp"
#include "gameplay.hpp"
#include "client_session.hpp"
#include "app_endpoint.hpp"
#include "stream_bench.hpp"
#include "frame_metrics.hpp"
#include "frame_trace.hpp"
#include "qa_csv_buffer.hpp"
#include "bench_worlds.hpp"
#include "bench_material.hpp"
#include "mesh_empty.hpp"
#include "demo_entities.hpp"
#include "auth_worker.hpp"
#include "shared_atlas_pica.hpp"
#include "compact_worker.hpp"
#include "gameplay_controls.hpp"
#include "gameplay_ui.hpp"
#include "vshader_shbin.h"

namespace {
u64 monotonic_ms(){return static_cast<u64>(svcGetSystemTick()/CPU_TICKS_PER_MSEC);}
// 1MiB total bounded static QA memory; no SD I/O during a measured phase.
mc::QaCsvBuffer<512u*1024u> qa_telemetry,qa_coverage;
constexpr auto qa_telemetry_header="mode,system_ms,submitted,mean_ms,p50_bin_ms,p95_bin_ms,p99_bin_ms,max_ms,over33,world_bytes,sections,gpu_bytes,linear_free,app_region_bytes,received_sections,frame_failures,radius,core,mesh_pending,mesh_ready,ready_bytes,mesh_active,rx_bytes,tx_bytes,rx_queue,tx_queue,light_packets,owner_mesh_ms,owner_net_ms,citro3d_gpu_ms,entity_vertices,regular_heap_allocated,regular_heap_free_in_arena,app_region_free,app_region_query_ok,mesh_builds,mesh_refusals,empty_skips,drawn_sections,drawn_vertices,deferred_mesh\n";
constexpr auto qa_coverage_header="system_ms,mode,loading,fixed_radius,radius,expected,loaded,resolved,nonempty,union_expected,union_loaded,union_resolved,mesh_bytes,mesh_budget,columns_expected,columns_loaded,columns_missing,columns_outside,columns_received,columns_retired,columns_peak,server_radius,visible_expected,visible_loaded,visible_resolved,queue_busy_events\n";
mc::CsvFlush flush_one(mc::QaCsvBuffer<512u*1024u>& b,const char* path,const char* header,size_t cap){
    if(!b.rows()&&!b.dropped())return {};
    FILE*f=std::fopen(path,"a+");auto r=b.flush(f,header,cap);if(f&&std::fclose(f)!=0)r.ok=false;return r;
}
void flush_qa(const char* mode,u64 begin_tick,size_t trace_expected=0,size_t trace_written=0,bool trace_summary_ok=true,bool trace_raw_ok=true){
    auto t=flush_one(qa_telemetry,"sdmc:/voxellink-bench-v15.csv",qa_telemetry_header,4u*1024u*1024u);
    auto c=flush_one(qa_coverage,"sdmc:/voxellink-m4-v15-coverage.csv",qa_coverage_header,2u*1024u*1024u);
    const auto us=static_cast<unsigned long long>((svcGetSystemTick()-begin_tick)/CPU_TICKS_PER_USEC);
    if(auto*f=std::fopen("sdmc:/voxellink-m4-v15-flush.csv","a+")){
        if(std::fseek(f,0,SEEK_END)==0){long n=std::ftell(f);if(n>=0&&n<256*1024-256){
            if(!n)std::fputs("mode,flush_us,telemetry_rows,telemetry_bytes,telemetry_dropped,telemetry_ok,coverage_rows,coverage_bytes,coverage_dropped,coverage_ok,trace_expected,trace_written,trace_summary_ok,trace_raw_ok\n",f);
            std::fprintf(f,"%s,%llu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%u,%lu,%lu,%u,%u\n",mode,us,(unsigned long)t.rows,(unsigned long)t.bytes,(unsigned long)t.dropped,unsigned(t.ok),(unsigned long)c.rows,(unsigned long)c.bytes,(unsigned long)c.dropped,unsigned(c.ok),(unsigned long)trace_expected,(unsigned long)trace_written,unsigned(trace_summary_ok),unsigned(trace_raw_ok));
        }}std::fclose(f);
    }
}
struct TraceCapture{
    mc::FrameTrace trace;std::string mode;u64 started=0,last_tick=0;bool running=false;unsigned core_tag=0;
    void finish(){
        if(!running){if(qa_telemetry.rows()||qa_coverage.rows()||qa_telemetry.dropped()||qa_coverage.dropped())flush_qa("outside_trace",svcGetSystemTick());return;}running=false;const auto flush_tick=svcGetSystemTick();auto stats=trace.summary();bool summary_ok=false,raw_ok=false;size_t raw_written=0;
        if(auto*f=std::fopen("sdmc:/voxellink-m4-v15-trace-summary.csv","a+")){
            if(std::fseek(f,0,SEEK_END)==0){long n=std::ftell(f);if(n>=0&&n<256*1024-256){
                summary_ok=n!=0||std::fputs("run_ms,mode,core_tag,count,dropped,total_us,p50_us,p95_us,p99_us,max_us,worst1_low_fps,over33\n",f)>=0;
                summary_ok=summary_ok&&std::fprintf(f,"%llu,%s,%u,%lu,%lu,%llu,%lu,%lu,%lu,%lu,%.3f,%lu\n",(unsigned long long)started,mode.c_str(),core_tag,(unsigned long)stats.count,(unsigned long)stats.dropped,(unsigned long long)stats.total_us,(unsigned long)stats.p50_us,(unsigned long)stats.p95_us,(unsigned long)stats.p99_us,(unsigned long)stats.max_us,stats.worst1_low_fps,(unsigned long)stats.over33)>=0;
            }}if(std::fclose(f)!=0)summary_ok=false;
        }
        if(auto*f=std::fopen("sdmc:/voxellink-m4-v15-trace-raw.csv","a+")){
            if(std::fseek(f,0,SEEK_END)==0){long n=std::ftell(f);if(n>=0&&n<16*1024*1024-64L*long(stats.count)){
                raw_ok=n!=0||std::fputs("run_ms,mode,interval_us\n",f)>=0;
                for(auto us:trace.samples()){if(!raw_ok)break;if(std::fprintf(f,"%llu,%s,%lu\n",(unsigned long long)started,mode.c_str(),(unsigned long)us)<0)raw_ok=false;else ++raw_written;}
            }}if(std::fclose(f)!=0)raw_ok=false;
        }
        flush_qa(mode.c_str(),flush_tick,stats.count,raw_written,summary_ok,raw_ok);
    }
    void begin(const std::string& name,int core){finish();mode=name;started=monotonic_ms();core_tag=unsigned(core+1);last_tick=0;trace.reset();running=true;}
    void submitted(u64 tick){if(running&&last_tick&&tick>=last_tick)trace.add((tick-last_tick)/CPU_TICKS_PER_USEC);if(running)last_tick=tick;}
};
// App-owned QA CSV, only written for explicit local or private-fixture benchmarks.
// A bounded file with no endpoint, account or private payload contents.
void telemetry_row(const char* mode,u64 now,const mc::FrameMetrics& h,size_t world,size_t sections,size_t gpu,size_t received,unsigned fails,unsigned radius,int core,mc::CompactQueueStats queue,size_t rx,size_t tx,size_t rxq,size_t txq,size_t light,double mesh_ms,double net_ms,double gpu_ms,size_t entity_vertices,unsigned builds,unsigned refusals,unsigned empty_skips,size_t drawn_sections,size_t drawn_vertices,size_t deferred){
    auto heap=mallinfo();s64 used=0;const Result query=svcGetSystemInfo(&used,0,MEMREGION_APPLICATION);const u32 region=osGetMemRegionSize(MEMREGION_APPLICATION);const bool region_ok=R_SUCCEEDED(query)&&used>=0&&u64(used)<=region;
    qa_telemetry.append("%s,%llu,%u,%.3f,%u,%u,%u,%.3f,%u,%lu,%lu,%lu,%lu,%lu,%lu,%u,%u,%d,%lu,%lu,%lu,%u,%lu,%lu,%lu,%lu,%lu,%.3f,%.3f,%.3f,%lu,%lu,%lu,%lu,%u,%u,%u,%u,%lu,%lu,%lu\n",mode,(unsigned long long)now,static_cast<unsigned>(h.count),h.count?h.sum/h.count:0.,h.percentile(50),h.percentile(95),h.percentile(99),h.maximum,static_cast<unsigned>(h.over33),(unsigned long)world,(unsigned long)sections,(unsigned long)gpu,(unsigned long)linearSpaceFree(),(unsigned long)osGetMemRegionSize(MEMREGION_APPLICATION),(unsigned long)received,fails,radius,core,(unsigned long)queue.pending,(unsigned long)queue.ready,(unsigned long)queue.ready_bytes,unsigned(queue.active),(unsigned long)rx,(unsigned long)tx,(unsigned long)rxq,(unsigned long)txq,(unsigned long)light,mesh_ms,net_ms,gpu_ms,(unsigned long)entity_vertices,(unsigned long)heap.uordblks,(unsigned long)heap.fordblks,(unsigned long)(region_ok?region-u32(used):0),unsigned(region_ok),builds,refusals,empty_skips,(unsigned long)drawn_sections,(unsigned long)drawn_vertices,(unsigned long)deferred);
}
// A bounded, non-sensitive receipt saved only from normal execution of this app.
// A missing receipt is not by itself proof that main was never entered (FS may fail).
void startup_stage(const char* stage,bool initial=false){
    if(auto* f=std::fopen("sdmc:/voxellink-startup-v15.txt",initial?"w":"a")){
        std::fputs(stage,f);std::fputc('\n',f);std::fclose(f);
    }
}
void startup_error(const char* stage){startup_stage(stage);std::printf("Startup failed: %s\nSTART to exit.\n",stage);while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}}
constexpr size_t gpu_budget=8u*1024u*1024u;
// Unlike C3D_FrameSync (VBlank only), an accepted FrameBegin waits and clears
// the previous GX command queue. We close the empty command frame before any
// mutation; no draw/target is submitted in this gate. A busy queue retains all
// previous resources and skips mutations until a later normal iteration.
bool try_gpu_idle(){
    if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK))return false;
    C3D_FrameEnd(GX_CMDLIST_FLUSH);return true;
}
struct DrawMesh { void* vbo=nullptr; size_t bytes=0, vertices=0; };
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
    C3D_CullFace(GPU_CULL_NONE);C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_ALL);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uniform,&mvp);
}
void auth_worker_entry(void* p){auto& w=*static_cast<mc::AuthWorker*>(p);while(!w.stopped()){w.service(svcGetSystemTick()/SYSCLOCK_ARM11);svcSleepThread(50000000);}}

struct Scene {
    mc::World world{12u*1024u*1024u,8192};
    mc::Gameplay game;
    std::map<mc::SectionPos,DrawMesh> meshes;
    std::set<mc::SectionPos> dirty,deferred,resolved;
    bool retry_deferred=false;
    std::vector<mc::SectionPos> visible;
    size_t gpu_bytes=0;
    mc::TextureAtlas atlas;
    mc::SharedAtlasPica textured_cache;
    mc::CompactWorker worker;
    std::map<mc::SectionPos,uint64_t> in_flight;
    uint64_t generation=0;
    bool textured=false;unsigned atlas_stage=0;
    mc::AtlasVertexPath vertex_path=mc::AtlasVertexPath::float32;
    size_t texture_mesh_cap=gpu_budget;
    const char* path_name()const{return vertex_path==mc::AtlasVertexPath::paired_position_indexed?"pairxy":vertex_path==mc::AtlasVertexPath::paired_color_indexed?"paired":vertex_path==mc::AtlasVertexPath::float_indexed?"indexed":"float";}
    std::string run_label(const char* mode)const{return std::string(mode)+"_"+path_name()+"_r"+std::to_string(fixed_radius)+"_cap"+std::to_string(texture_mesh_cap/(1024*1024))+(view_cache?"_view":"_resident");}
    bool init_textured(){
        if(!mc::bench_atlas(atlas))return false;
        // Physically qualified float32 attribute path. Compact CPU vertices
        // remain an efficient worker result; upload expands into float VBO.
        // Never select the GPU mixed-width compact path in a normal build.
        textured=textured_cache.initialize(atlas,vertex_path,true,false,mc::AtlasSampleProbe::normal,texture_mesh_cap);
        atlas_stage=textured?(vertex_path==mc::AtlasVertexPath::paired_position_indexed?7:vertex_path==mc::AtlasVertexPath::paired_color_indexed?6:vertex_path==mc::AtlasVertexPath::float_indexed?5:4):0;gpu_bytes=textured?textured_cache.mesh_bytes():0;return textured;
    }
    void retire( std::map<mc::SectionPos,DrawMesh>::iterator it){
        retry_deferred=true;resolved.erase(it->first);
        if(textured){textured_cache.erase(it->first);gpu_bytes=textured_cache.mesh_bytes();}
        else {if(it->second.vbo)linearFree(it->second.vbo);gpu_bytes-=it->second.bytes;}
    }
    unsigned radius=4,fixed_radius=0,fast_periods=0,slow_periods=0;
    bool bench_union=false,view_cache=false,visual_probe=false;
    bool budget_limited=false;
    size_t drawn_vertices=0,drawn_sections=0;
    unsigned builds=0,refusals=0,empty_skips=0;
    void retire_missing(){
        bool sync=false;
        for(auto it=meshes.begin();it!=meshes.end();){
            if(world.has_section(it->first)){++it;continue;}
            if(!sync){sync=true;}
            retire(it);it=meshes.erase(it);
        }
        for(auto it=resolved.begin();it!=resolved.end();)if(!world.has_section(*it))it=resolved.erase(it);else ++it;
        for(auto it=dirty.begin();it!=dirty.end();)if(!world.has_section(*it))it=dirty.erase(it);else ++it;
        for(auto it=deferred.begin();it!=deferred.end();)if(!world.has_section(*it))it=deferred.erase(it);else ++it;
        for(auto it=in_flight.begin();it!=in_flight.end();)if(!world.has_section(it->first)){worker.cancel(it->first);it=in_flight.erase(it);}else ++it;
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
    struct Coverage {size_t expected=0,loaded=0,resolved=0,nonempty=0,visible_expected=0,visible_loaded=0,visible_resolved=0;};
    Coverage coverage(bool union_target=false)const{
        Coverage cov;mc::SectionFrustum frustum;frustum.initialize(camera());const auto c=center();const int rr=int(radius)+(union_target?1:0);
        const int cx=union_target?0:c.x,cz=union_target?0:c.z;
        const int min_y=bench_union?0:c.y-3,max_y=bench_union?3:c.y+3;
        for(int x=cx-rr;x<=cx+rr;++x)for(int z=cz-rr;z<=cz+rr;++z)for(int y=min_y;y<=max_y;++y){mc::SectionPos p{x,y,z};++cov.expected;const bool vis=frustum.visible(p);if(vis)++cov.visible_expected;if(!world.has_section(p))continue;++cov.loaded;if(vis)++cov.visible_loaded;if(resolved.count(p)){++cov.resolved;if(vis)++cov.visible_resolved;if(meshes.count(p))++cov.nonempty;}}
        return cov;
    }
    double far_distance()const{return std::max(96.0,16.0*(radius+1)*1.414214+16.0);}
    void adapt(double submitted_fps){
        if(fixed_radius)radius=fixed_radius;
        else if(budget_limited||submitted_fps<28){++slow_periods;fast_periods=0;if(slow_periods>=2&&radius>2){--radius;slow_periods=0;}}
        else if(submitted_fps>45&&gpu_bytes<texture_mesh_cap/2&&linearSpaceFree()>8u*1024u*1024u){++fast_periods;slow_periods=0;if(fast_periods>=4&&radius<8){++radius;fast_periods=0;}}
        else {slow_periods=0;fast_periods=0;}
        bool any=false;for(const auto& row:meshes)if(!build_nearby(row.first,radius+(bench_union?0:1),4)){any=true;break;}
        if(any){for(auto iter=meshes.begin();iter!=meshes.end();){if(!build_nearby(iter->first,radius+(bench_union?0:1),4)){dirty.insert(iter->first);retire(iter);iter=meshes.erase(iter);}else ++iter;}}
        if(retry_deferred){if(!view_cache){for(auto p:deferred)if(world.has_section(p))dirty.insert(p);deferred.clear();}retry_deferred=false;}
        budget_limited=false;
    }
    static mc::BlockCell block_query(void* p,int32_t x,int32_t y,int32_t z){
        auto& self=*static_cast<Scene*>(p);
        const auto section=mc::section_position(x,y,z);
        auto id=self.world.block(x,y,z);
        return {id,self.world.has_section(section),id!=0,id!=0};
    }
    mc::WorldQuery query(){ return {this,block_query,nullptr}; }
    static mc::BlockStyle style(mc::BlockState s,void* p){return mc::bench_style(s,p);}
    static mc::AtlasAlpha alpha(uint32_t s,void* p){return mc::bench_alpha(s,p);}
    static const std::vector<mc::AtlasGeometryElement>* geometry(uint32_t s,void* p){return mc::bench_geometry(s,p);}
    bool start_worker(){(void)geometry(8,nullptr);return worker.start(atlas,style,nullptr,nullptr,nullptr,0,geometry,nullptr,alpha,nullptr);}
    void reset_demo(){visual_probe=false;bench_union=false;clear();world=mc::World{12u*1024u*1024u,8192};game.reset();demo();}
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
        clear();world=mc::World{12u*1024u*1024u,8192};game.reset();bench_union=false;visual_probe=true;
        static std::array<mc::BlockState,mc::SECTION_VOLUME> data{};
        for(int x=-1;x<=1;++x)for(int z=-1;z<=2;++z)for(int y=0;y<2;++y){mc::SectionPos p{x,y,z};mc::generate_visual_probe_section(p,data);if(world.put_section(p,data.data()))dirty.insert(p);}
        const auto cam=mc::visual_probe_camera();game.spawn({cam.x,cam.y,cam.z},cam.yaw,cam.pitch);
    }
    void dirty_one(mc::SectionPos q){if(world.has_section(q)){worker.cancel(q);in_flight.erase(q);deferred.erase(q);resolved.erase(q);dirty.insert(q);}}
    void mark_block(int32_t x,int32_t y,int32_t z){
        const auto p=mc::section_position(x,y,z);dirty_one(p);
        const int xx=x-p.x*16,yy=y-p.y*16,zz=z-p.z*16;
        if(xx==0)dirty_one({p.x-1,p.y,p.z});
        if(xx==15)dirty_one({p.x+1,p.y,p.z});
        if(yy==0)dirty_one({p.x,p.y-1,p.z});
        if(yy==15)dirty_one({p.x,p.y+1,p.z});
        if(zz==0)dirty_one({p.x,p.y,p.z-1});
        if(zz==15)dirty_one({p.x,p.y,p.z+1});
    }
    void mark_dirty(mc::SectionPos p){
        static constexpr int neighbors[7][3]={{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for(const auto& n:neighbors){mc::SectionPos q{p.x+n[0],p.y+n[1],p.z+n[2]};dirty_one(q);}
    }
    void upload_compact(mc::SectionPos pos,const mc::CompactMesh& mesh){
        if(!mesh.stats.complete){budget_limited=true;++refusals;return;}
        if(!textured_cache.upload(pos,mesh)){
            bool uploaded=false;
            if(view_cache){
                mc::SectionFrustum fr;auto cam=camera();fr.initialize(cam);
                if(fr.visible(pos)){
                    // Release only non-visible resident geometry after owner GPU fence.
                    for(unsigned attempts=0;attempts<16&&!uploaded;++attempts){
                        auto victim=meshes.end();double far=-1.;
                        for(auto it=meshes.begin();it!=meshes.end();++it){if(!fr.visible(it->first)){auto d=mc::section_distance_squared(it->first,cam);if(d>far){far=d;victim=it;}}}
                        if(victim==meshes.end())break;
                        auto evicted=victim->first;retire(victim);meshes.erase(victim);deferred.insert(evicted);
                        uploaded=textured_cache.upload(pos,mesh);
                    }
                }
            }
            if(!uploaded){budget_limited=true;++refusals;deferred.insert(pos);return;}
        }
        if(mesh.vertices.empty())meshes.erase(pos);
        else meshes[pos]={nullptr,textured_cache.mesh_storage_bytes(mesh.vertices.size()),mesh.vertices.size()};
        gpu_bytes=textured_cache.mesh_bytes();resolved.insert(pos);++builds;
    }
    void rebuild_one(){
        if(worker.core()>=0){
            mc::CompactMeshResult result;
            if(worker.poll(result)){
                auto match=in_flight.find(result.pos);
                if(match!=in_flight.end()&&match->second==result.generation){
                    in_flight.erase(match);
                    if(world.has_section(result.pos)){if(build_nearby(result.pos,radius))upload_compact(result.pos,result.mesh);else dirty.insert(result.pos);}
                }
            }
        }
        auto cam=camera();mc::SectionFrustum frustum;frustum.initialize(cam);
        if(view_cache){for(auto it=deferred.begin();it!=deferred.end();){if(build_nearby(*it,radius)&&frustum.visible(*it)){dirty.insert(*it);it=deferred.erase(it);}else ++it;}}
        if(dirty.empty())return;
        auto selected=dirty.end();double distance=1e30;
        for(auto it=dirty.begin();it!=dirty.end();++it){if(!build_nearby(*it,radius))continue;double d=mc::section_distance_squared(*it,cam)+(view_cache&&!frustum.visible(*it)?1e12:0);if(d<distance){distance=d;selected=it;}}
        if(selected==dirty.end())return;
        auto pos=*selected;dirty.erase(selected);
        if(mc::definitely_empty_section_mesh(world,pos,style,nullptr,geometry,nullptr)){
            worker.cancel(pos);in_flight.erase(pos);auto old=meshes.find(pos);if(old!=meshes.end()){retire(old);meshes.erase(old);}resolved.insert(pos);++empty_skips;return;
        }
        if(textured){
            if(worker.core()>=0&&!worker.can_submit(pos)){dirty.insert(pos);return;}
            auto snapshot=mc::capture_section_mesh(world,pos);
            if(worker.core()>=0){
                const auto gen=++generation;
                if(worker.submit(std::move(snapshot),gen))in_flight[pos]=gen;
                else dirty.insert(pos);
            }else upload_compact(pos,mc::build_compact_mesh(snapshot,atlas,48000,style,nullptr,nullptr,nullptr,0,geometry,nullptr,alpha,nullptr));
            return;
        }
        const size_t max_vertices=65532;
        auto mesh=mc::build_section_mesh(world,pos,max_vertices,style,nullptr);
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
        resolved.insert(pos);++builds;
    }
    void clear(){
        for(auto row:in_flight){worker.cancel(row.first);}
        in_flight.clear();
        // Owner loop established queue completion before mutation.
        if(textured)textured_cache.clear();else for(auto& m:meshes)if(m.second.vbo)linearFree(m.second.vbo);
        meshes.clear();gpu_bytes=textured?textured_cache.mesh_bytes():0;dirty.clear();deferred.clear();resolved.clear();retry_deferred=false;
    }
    void draw(const C3D_Mtx& proj){
        drawn_sections=drawn_vertices=0;
        const auto cam=camera();mc::SectionFrustum frustum;frustum.initialize(cam);
        visible.clear();
        for(const auto& kv:meshes)if(nearby(kv.first,radius)&&frustum.visible(kv.first))visible.push_back(kv.first);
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
                    C3D_Mtx m=base;Mtx_Translate(&m,float(double(q.x)*16-cam.x),float(double(q.y)*16-cam.y),float(double(q.z)*16-cam.z),true);
                    const bool drew=textured_cache.draw_section(q,m);
                    if(!pass&&drew){++drawn_sections;drawn_vertices+=meshes.at(q).vertices;}
                }
            }
            return;
        }
        for(auto q:visible){
            auto& m=meshes.at(q);
            auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);BufInfo_Add(buf,m.vbo,sizeof(mc::MeshVertex),2,0x10);
            C3D_DrawArrays(GPU_TRIANGLES,0,m.vertices);++drawn_sections;drawn_vertices+=m.vertices;
        }
    }
};
struct StatusMenu {
    mc::ClientSession session;
    mc::ModRegistry fixture_registry;
    bool fixture_probe=false,fixture_view=false,fixture_loaded=false;
    void* soc_mem=nullptr;
    u64 ready_since=0;
    std::string note="No server status requested";
    StatusMenu()=default;
    ~StatusMenu(){shutdown();}
    void shutdown(){stop();if(soc_mem){socExit();free(soc_mem);soc_mem=nullptr;}}
    void stop(){session.close();fixture_probe=false;}
    void stop_to_demo(Scene& scene){stop();if(fixture_view){fixture_view=false;fixture_loaded=false;scene.reset_demo();}}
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
    void pump(Scene& scene){
        if(!session.active())return;
        if(session.state()!=mc::State::play&&monotonic_ms()-ready_since>8000){note="Status/configuration timed out";stop();return;}
        const bool ok=session.pump();
        if(session.state()==mc::State::status_done){
            if(fixture_probe){
                fixture_probe=false;
                if(!session.verified_fixture()){note="Refused: not the controlled synthetic fixture";stop();return;}
                scene.clear();scene.world=mc::World{12u*1024u*1024u,8192};scene.game.reset();fixture_registry.clear();
                session.section_changed=[&scene](mc::SectionPos pos){scene.mark_dirty(pos);};
                session.block_changed=[&scene](int32_t x,int32_t y,int32_t z){scene.mark_block(x,y,z);};
                if(!session.begin_fixture(scene.world,scene.game,fixture_registry)){note="Fixture connection failed: "+mc::printable_preview(session.error(),58);stop();scene.reset_demo();return;}
                fixture_view=true;fixture_loaded=false;ready_since=monotonic_ms();note="Synthetic fixture login/configuration";
            }else{note="Status: "+mc::printable_preview(session.status_response(),90);stop();}
        }else if(fixture_view&&session.state()==mc::State::play){note="Synthetic fixture, not real multiplayer";}
        else if(!ok||session.state()==mc::State::failed||session.state()==mc::State::closed){
            note="Network: "+mc::printable_preview(session.error(),74);stop();
        }
    }
};

}
int main(){
    startup_stage("v15 main entered",true);
    gfxInitDefault();gfxSet3D(false);gfxSetWide(false);consoleInit(GFX_BOTTOM,nullptr);startup_stage("graphics and console initialized");
    bool n3ds=false;const Result hardware_result=APT_CheckNew3DS(&n3ds);if(R_FAILED(hardware_result)){startup_error("APT hardware query failed");gfxExit();return 1;}
    if(!n3ds){startup_stage("unsupported hardware");puts("New Nintendo 3DS required. START to exit.");while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}gfxExit();return 0;}
    const u32 app_memory=osGetMemRegionSize(MEMREGION_APPLICATION);
    if(app_memory<96u*1024u*1024u){startup_stage("insufficient application memory mode");puts("124 MiB N3DS application mode required.\nSTART to exit.");while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}gfxExit();return 0;}
    osSetSpeedupEnable(true);startup_stage("New3DS application memory admitted");
    puts("VoxelLink3DS | development 0.2\n400x240 / 124MiB target / local prototype\nNo verified online account yet.");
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
    Scene scene;startup_stage("initial float textured synchronous renderer");scene.init_textured();startup_stage(scene.textured?"float atlas ready":"flat fallback selected");if(scene.textured){scene.start_worker();startup_stage(scene.worker.core()>=0?"preferred async worker ready":"synchronous worker fallback");}scene.demo();startup_stage("demo world ready");StatusMenu status;mc::GameplayControls controls;mc::UnavailableAuthTransport auth_unavailable;mc::AuthWorker auth_worker(auth_unavailable);auth_worker.configure({},false,false);Thread auth_thread=threadCreate(auth_worker_entry,&auth_worker,32*1024,0x32,0,false);bool auth_open=false;mc::TouchKeyboard keyboard;EntityBatch entity_batch;static std::array<mc::DemoEntity,mc::demo_entity_max> demo_entities{};
    u64 last=monotonic_ms(),stats_start=last;unsigned frames=0;int slot=0;
    bool benchmarking=false,bench_loading=false;unsigned bench_index=0;size_t bench_pos=0;u64 bench_started=0,bench_steady=0;
    std::vector<mc::SectionPos> bench_plan;static std::array<mc::BlockState,mc::SECTION_VOLUME> bench_data{};TraceCapture trace;
    bool fixture_play_trace=false,fixture_auto=false;u64 fixture_auto_started=0;

    double frame_max=0.,frame_sum=0.,mesh_sum=0.,net_sum=0.,gpu_sum=0.,pending_adapt=-1.;
    mc::FrameMetrics telemetry;
    unsigned over33=0,frame_failures=0,diagnostic_frames=0,early_attempts=0;bool first_frame=false,exit_requested=false;mc::UiEdgeLatch ui_latch;u64 keyboard_drawn_revision=UINT64_MAX;u64 queue_busy_since=0;bool queue_busy_reported=false;unsigned queue_busy_events=0;
    while(aptMainLoop()){
        const u64 now=monotonic_ms();
        const double elapsed_ms=now>=last?double(now-last):0.;const double seconds=std::min(.2,elapsed_ms/1000.);last=now;
        hidScanInput();auto held=hidKeysHeld();auto down=hidKeysDown();if(down&KEY_START)exit_requested=true;
        if(!try_gpu_idle()){
            // Local-only chords, never delayed gameplay, network or auth actions.
            if(!status.fixture_view&&!auth_open&&keyboard.state()!=mc::KeyboardState::editing){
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
        if((down&KEY_LEFT)&&(held&KEY_L)&&!status.fixture_view&&!benchmarking){scene.view_cache=!scene.view_cache;status.note=scene.view_cache?"Visible-first mesh cache":"Resident comparison mode";}
        if((down&KEY_UP)&&(held&KEY_L)&&!status.fixture_view&&!benchmarking){
            scene.fixed_radius=scene.fixed_radius==4?6:scene.fixed_radius==6?8:scene.fixed_radius==8?0:4;
            if(scene.fixed_radius)scene.radius=scene.fixed_radius;
            status.note=scene.fixed_radius?"Fixed radius "+std::to_string(scene.fixed_radius):"Adaptive radius selected";
        }
        if((held&KEY_L)&&(down&(KEY_RIGHT|KEY_DOWN))&&!status.fixture_view&&!benchmarking&&diagnostic_frames>=4&&scene.textured){
            scene.clear();scene.worker.stop();scene.textured_cache.release(&program);scene.textured=false;
            if(down&KEY_RIGHT)scene.vertex_path=scene.vertex_path==mc::AtlasVertexPath::float32?mc::AtlasVertexPath::float_indexed:scene.vertex_path==mc::AtlasVertexPath::float_indexed?mc::AtlasVertexPath::paired_color_indexed:scene.vertex_path==mc::AtlasVertexPath::paired_color_indexed?mc::AtlasVertexPath::paired_position_indexed:mc::AtlasVertexPath::float32;
            if(down&KEY_DOWN)scene.texture_mesh_cap=scene.texture_mesh_cap==8u*1024u*1024u?12u*1024u*1024u:scene.texture_mesh_cap==12u*1024u*1024u?16u*1024u*1024u:8u*1024u*1024u;
            if(scene.visual_probe)scene.reset_visual_probe();else scene.reset_demo();scene.init_textured();if(scene.textured)scene.start_worker();
            status.note=scene.textured?std::string("Renderer ")+scene.path_name()+" cap "+std::to_string(scene.texture_mesh_cap/(1024*1024))+" MiB":"Renderer unavailable; flat fallback";
            diagnostic_frames=0;early_attempts=0;
        }
        if((down&KEY_X)&&(held&KEY_L)&&!status.fixture_view&&!benchmarking&&diagnostic_frames>=4){
            scene.clear();scene.worker.stop();
            if(scene.textured){scene.textured_cache.release(&program);scene.textured=false;scene.atlas_stage=0;startup_stage("user selected flat fallback");}
            else {scene.init_textured();if(scene.textured)scene.start_worker();startup_stage(scene.textured?"user selected float atlas":"float atlas unavailable");}
            diagnostic_frames=0;early_attempts=0;if(scene.visual_probe)scene.reset_visual_probe();else scene.demo();
        }
        if((down&KEY_A)&&(held&KEY_L)&&scene.textured&&diagnostic_frames>=4){
            if(scene.worker.core()>=0){scene.worker.stop();for(auto row:scene.in_flight)scene.dirty.insert(row.first);scene.in_flight.clear();startup_stage("user selected synchronous mesh");}
            else {
            startup_stage("explicit async float upload worker requested");scene.start_worker();
            startup_stage(scene.worker.core()>=0?"explicit worker ready":"worker unavailable; synchronous remains");
            if(scene.worker.core()>=0)for(const auto& row:scene.world.sections())scene.dirty.insert(row.first);
            }
        }
        if(down&KEY_ZL){auth_open=!auth_open;controls.reset();if(auth_open){status.stop_to_demo(scene);if(benchmarking){trace.finish();scene.reset_demo();}benchmarking=false;}}
        if(auth_open){
            if(!(down&KEY_ZL))auth_worker.submit(mc::auth_panel_3ds_input(down),true);
            if(auth_worker.take_tls_request())status.note="TLS transport not provisioned in this build";
            auto view=auth_worker.snapshot();mc::auth_panel_3ds_draw(view.view());
            printf("\x1b[28;1H ZL return / START exit");
            gspWaitForVBlank();continue;
        }
        if((down&KEY_SELECT)&&(held&KEY_L)&&!status.fixture_view&&!benchmarking){
            const bool was=scene.visual_probe;if(was){scene.reset_demo();status.note="Returned to local demo";}
            else {scene.reset_visual_probe();status.note="Static material oracle";}
            ui_latch.clear();down&=~KEY_SELECT;
        }
        if(down&KEY_SELECT){keyboard.open(mc::KeyboardPurpose::endpoint);keyboard_drawn_revision=UINT64_MAX;ui_latch.clear();}
        if(keyboard.state()==mc::KeyboardState::editing){
            if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);keyboard.touch(t.px,t.py);}
            if(down&KEY_A){keyboard.accept();}if(down&KEY_B){keyboard.cancel();}if(down&KEY_X){keyboard.backspace();}
            if(keyboard.state()==mc::KeyboardState::editing){if(keyboard_drawn_revision!=keyboard.revision()){consoleClear();printf("%s",keyboard.console().c_str());keyboard_drawn_revision=keyboard.revision();}status.pump(scene);gspWaitForVBlank();continue;}
        }
        if(keyboard.state()==mc::KeyboardState::accepted){mc::Endpoint ep;if(mc::parse_endpoint(keyboard.text(),ep))status.request_endpoint(scene,ep,false);else status.note="Invalid endpoint";keyboard.close();gspWaitForVBlank();continue;}
        if(keyboard.state()==mc::KeyboardState::cancelled){keyboard.close();gspWaitForVBlank();continue;}
        if(down&KEY_ZR){scene.visual_probe=false;fixture_auto=bool(held&KEY_L);fixture_auto_started=0;status.request(scene,true);stats_start=now;frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;telemetry={};}
        auto start_bench=[&](unsigned index){
            status.stop_to_demo(scene);scene.clear();scene.world=mc::World{12u*1024u*1024u,8192};scene.game.reset();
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
        if(!benchmarking&&status.fixture_view&&status.session.active()){
            mc::ControlFrame control{};control.move=in;control.mine_held=held&KEY_R;
            control.use_pressed=(down&KEY_X)&&!(held&KEY_R);control.finish_pressed=(down&KEY_X)&&(held&KEY_R);
            control.inventory_toggle=(down&KEY_Y)&&(held&KEY_L)&&!controls.inventory();
            control.close_pressed=(down&KEY_Y)&&(held&KEY_L)&&controls.inventory();
            touchPosition t{};if(down&KEY_TOUCH){hidTouchRead(&t);control.touch_pressed=true;control.touch_x=t.px;control.touch_y=t.py;}
            auto result=controls.update(scene.game,scene.query(),seconds,control);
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
        const auto mesh_tick=svcGetSystemTick();scene.rebuild_one();if(early_attempts<=4)startup_stage("early frame mesh completed");mesh_sum+=(svcGetSystemTick()-mesh_tick)/CPU_TICKS_PER_MSEC;
        const auto& p=scene.game.player().position;const auto dir=scene.game.direction();
        if(!status.fixture_view&&!scene.visual_probe&&p.y<0)scene.game.spawn({8,9,8},0,12);
        C3D_FVec eye=FVec4_New(p.x,scene.game.eye_y(),p.z,1),look=FVec4_New(p.x+dir.x,scene.game.eye_y()+dir.y,p.z+dir.z,1),up=FVec4_New(0,1,0,0);
        Mtx_PerspTilt(&proj,C3D_AngleFromDegrees(65),400.0f/240.0f,.1f,float(scene.far_distance()),false);
        C3D_Mtx view,mvp;Mtx_LookAt(&view,eye,look,up,false);Mtx_Multiply(&mvp,&proj,&view);
        if((benchmarking&&bench_index==unsigned(mc::BenchWorld::entities))||status.fixture_view){
            entity_batch.begin();
            if(benchmarking&&bench_index==unsigned(mc::BenchWorld::entities)){
                auto n=mc::sample_demo_entities(bench_steady&&now>=bench_steady?now-bench_steady:0,{8,10,8},demo_entities.data(),demo_entities.size());
                for(size_t i=0;i<n;++i){auto& e=demo_entities[i];entity_batch.box(e.position,e.width,e.height,e.color);}
            }else for(const auto& e:scene.game.entities())entity_batch.box(e.visual_position,.6f,1.8f,0x44aaccff);
            entity_batch.upload();
        }else entity_batch.count=0;
        if(early_attempts<=4)startup_stage("early frame before nonblocking begin");
        if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK)){
            if(++frame_failures==1&&!benchmarking&&!fixture_play_trace){startup_stage("frame begin refused");}
            svcSleepThread(1000000);continue;
        }
        C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x8bc6edff,0);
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
                qa_coverage.append("%llu,%s,%u,%u,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%u\n",(unsigned long long)now,scene.run_label(benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):scene.visual_probe?"probe":"fixture").c_str(),unsigned(benchmarking&&bench_loading),scene.fixed_radius,scene.radius,(unsigned long)cov.expected,(unsigned long)cov.loaded,(unsigned long)cov.resolved,(unsigned long)cov.nonempty,(unsigned long)uni.expected,(unsigned long)uni.loaded,(unsigned long)uni.resolved,(unsigned long)scene.gpu_bytes,(unsigned long)scene.texture_mesh_cap,(unsigned long)stream.expected_columns,(unsigned long)stream.loaded_columns,(unsigned long)stream.missing_columns,(unsigned long)stream.outside_columns,(unsigned long)stream.columns_received,(unsigned long)stream.columns_retired,(unsigned long)stream.peak_columns,stream.advertised_radius,(unsigned long)cov.visible_expected,(unsigned long)cov.visible_loaded,(unsigned long)cov.visible_resolved,queue_busy_events);
            }
            const double submitted=frames*1000./double(now-stats_start);pending_adapt=submitted;
            if(benchmarking||status.fixture_view||status.fixture_probe||scene.visual_probe)telemetry_row(scene.run_label(benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):scene.visual_probe?"probe":"fixture").c_str(),now,telemetry,scene.world.bytes(),scene.world.section_count(),scene.gpu_bytes,status.session.sections_received(),frame_failures,scene.radius,scene.worker.core(),scene.worker.stats(),status.session.received_bytes(),status.session.sent_bytes(),status.session.queued_receive_bytes(),status.session.queued_send_bytes(),status.session.light_updates(),frames?mesh_sum/frames:0.,frames?net_sum/frames:0.,frames?gpu_sum/frames:0.,entity_batch.count,scene.builds,scene.refusals,scene.empty_skips,scene.drawn_sections,scene.drawn_vertices,scene.deferred.size());
            telemetry={};
            if(status.fixture_view&&controls.inventory()){
                consoleClear();printf("%s",mc::inventory_console(scene.game,true,controls.container_page()).c_str());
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
            else if(benchmarking||status.fixture_view){auto cov=scene.coverage(false);printf("Mesh %lu/%lu loaded %lu\n",(unsigned long)cov.resolved,(unsigned long)cov.expected,(unsigned long)cov.loaded);}
            if(scene.budget_limited)puts("Mesh budget limited");
            printf("Worker Q%lu/R%lu empty%u\n",(unsigned long)scene.worker.stats().pending,(unsigned long)scene.worker.stats().ready,scene.empty_skips);
            puts("Circle move  C/D-pad look\nA jump B sprint L sneak\nR/X local edit; fixture R then X dig\nL+X flat/atlas / L+A async\nL+UP radius / L+DOWN cap\nL+RIGHT renderer / LEFT cache\nL+SELECT static oracle\nL+Y inventory / ZR fixture\nZR fixture / L+ZR scripted\nZL sign-in readiness / Y demo\nY+X six worlds / START exit\nTouch below: select block");
            printf("%s\n",status.note.c_str());
            printf("\x1b[24;1H");for(int i=0;i<9;++i)printf(i==slot?"[%d] ":" %d  ",i+1);
            frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;
        }
    }
    trace.finish();startup_stage("normal shutdown requested");status.shutdown();auth_worker.stop();if(auth_thread){threadJoin(auth_thread,UINT64_MAX);threadFree(auth_thread);}if(!try_gpu_idle()){startup_stage("shutdown queue busy; resources retained until system exit");scene.worker.stop();return 1;}scene.clear();entity_batch.release();scene.worker.stop();scene.textured_cache.release(&program);shaderProgramFree(&program);DVLB_Free(dvlb);C3D_Fini();gfxExit();return 0;
}
