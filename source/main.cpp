#include "multiplayer_panel.hpp"
#include "modal_input.hpp"
#include "sleep_ui.hpp"
#include "held_item_shortcut.hpp"
#include "death_notice_ui.hpp"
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
#include <cerrno>
#include <fstream>
#include <sstream>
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
#include "auth_minecraft.hpp"
#include "account_save.hpp"
#include "auth_trust.hpp"
#include "auth_native_utc.hpp"
#include <curl/curl.h>
#include <ctime>
#include "online_join779.hpp"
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
#include "server_profile_editor.hpp"
#include "session_menu.hpp"
#include "pickup_gesture.hpp"
#include "inventory_touch_modes.hpp"
#include "inventory_modal_controller.hpp"
#include "flight_gesture.hpp"
#include "launcher.hpp"
#include "item_style_bridge.hpp"
#include "vanilla_registry_names.hpp"
#include "player_status_ui.hpp"
#include "recipe_preference_ui.hpp"
#include "server_links_ui.hpp"
#include "item_details_ui.hpp"
#include "ui_text.hpp"
#include "instance_registry.hpp"
#include "launcher_versions.hpp"
#include "launcher_install.hpp"
#include "launcher_catalog_view.hpp"
#include "launcher_jobs.hpp"
#include "launcher_package_update.hpp"
#include "launcher_store_job.hpp"
#include "piston_visual_source.hpp"
#include "config_visual_swap.hpp"
#include "launcher_server_pack_job.hpp"
#include "server_model_owner_session.hpp"
#include "launcher_connection_dial.hpp"
#include "launcher_join_materials.hpp"
#include "launcher_client_preferences.hpp"
#include "launcher_task_gate.hpp"
#include "launcher_storage.hpp"
#include "launcher_mod_inspection.hpp"
#include "launcher_store_transaction.hpp"
#include "launcher_updates.hpp"
#include "app_version.hpp"
#include "launcher_recovery.hpp"
#include "launcher_maintenance.hpp"
#include "native_item_projection.hpp"
#include "native_version_assets.hpp"
#include "launcher_local_pack.hpp"
#include "resource_download.hpp"
#include "official_audio.hpp"
#include "sound_effect_catalog.hpp"
#include "native_resource_pack.hpp"
#include "sandbox_save.hpp"
#include "native_script.hpp"
#include "pack_review_menu.hpp"
#include "texture_override.hpp"
#include "neutral_audio.hpp"
#include "sound_events.hpp"
#include "banner_preview.hpp"
#include "sign_glyphs.hpp"
#include "bitmap_font_catalog.hpp"
#include "gui_sprite_catalog.hpp"
#include "actor_skins.hpp"
#include "entity_visual_effects.hpp"
#include "spectator_camera.hpp"
#include "map_art_bridge.hpp"
#include "actor_metadata.hpp"
#include "actor_presentation.hpp"
#include "particle_visuals.hpp"
#include "particle_sprite_catalog.hpp"
#include "particle_debris_atlas.hpp"
#include "block_visual_overlay.hpp"
#include "crack_art.hpp"
#include "entity_nametag.hpp"
#include "text_display_visuals.hpp"
#include "world_atmosphere.hpp"
#include "world_sky_art.hpp"
#include "chest_visuals.hpp"
#include "block_texture_animations.hpp"
#include "player_skin.hpp"
#include "skin_residency.hpp"
#include "banner_world.hpp"
#include "dynamic_textured_batch.hpp"
#include "fluid_animation.hpp"
#include "vanilla_mining.hpp"
#include "furnace_rules.hpp"
#include "table_craft_rules.hpp"
#include "potion_hash_rules.hpp"
#include "smithing_rules.hpp"
#include "stack_limits.hpp"
#include "grid_craft_rules.hpp"
#include "enchant_rules.hpp"
#include "anvil_repair_rules.hpp"
#include "player_transfer_rules.hpp"
#include "recipe_catalog.hpp"
#include "item_icons.hpp"
#include "item_icon_context.hpp"
#include "block_emission.hpp"
#include "local_visual_types.hpp"
#include "block_entity_visuals.hpp"
#include "fluid_material_bridge.hpp"
#include <memory>
#include <new>
#include "vshader_shbin.h"

namespace {
// libctru's generic directions also include digital Circle Pad events.
// Only the physical D-pad can dispatch gameplay shortcuts.
constexpr u32 physical_dpad=KEY_DLEFT|KEY_DRIGHT|KEY_DUP|KEY_DDOWN;
constexpr mc::DeviceInput map_game_input(u32 held,circlePosition move,circlePosition look){
    return {move.dx,move.dy,look.dx,look.dy,bool(held&KEY_A),bool(held&KEY_B)};
}
constexpr u32 digital_pad=KEY_CPAD_LEFT|KEY_CPAD_RIGHT|KEY_CPAD_UP|KEY_CPAD_DOWN;
static_assert(!(digital_pad&(physical_dpad|KEY_L|KEY_R|KEY_ZL|KEY_ZR|KEY_A|KEY_B)));
constexpr auto pad_check=map_game_input(digital_pad|physical_dpad|KEY_L|KEY_R,{85,-100},{});
static_assert(!pad_check.a&&!pad_check.b&&!pad_check.look_x&&!pad_check.look_y&&
    pad_check.circle_x==85&&pad_check.circle_y==-100,"Movement must not aim or trigger face buttons");
mc::Input read_game_input(u32 held,const mc::InputProfile& profile,double seconds){
    circlePosition move{},look{};
    hidCircleRead(&move);
    hidCstickRead(&look);
    return mc::normalize_device_input(map_game_input(held,move,look),profile,seconds);
}

u64 monotonic_ms(){return static_cast<u64>(svcGetSystemTick()/CPU_TICKS_PER_MSEC);}
// 1MiB total bounded static QA memory; no SD I/O during a measured phase.
mc::QaCsvBuffer<512u*1024u> qa_telemetry,qa_coverage;
constexpr auto qa_telemetry_header="mode,system_ms,submitted,mean_ms,p50_bin_ms,p95_bin_ms,p99_bin_ms,max_ms,over33,world_bytes,sections,gpu_bytes,linear_free,app_region_bytes,received_sections,frame_failures,radius,core,mesh_pending,mesh_ready,ready_bytes,mesh_active,rx_bytes,tx_bytes,rx_queue,tx_queue,light_packets,owner_mesh_ms,owner_net_ms,citro3d_gpu_ms,entity_vertices,regular_heap_allocated,regular_heap_free_in_arena,app_region_free,app_region_query_ok,mesh_builds,mesh_refusals,empty_skips,drawn_sections,drawn_vertices,deferred_mesh,busy_pumps,busy_ticks,workload_reason,near_expected,near_loaded,near_resolved,adaptive_evictions,coalesced_invalidations\n";
constexpr auto qa_coverage_header="system_ms,mode,loading,fixed_radius,radius,expected,loaded,resolved,nonempty,union_expected,union_loaded,union_resolved,mesh_bytes,mesh_budget,columns_expected,columns_loaded,columns_missing,columns_outside,columns_received,columns_retired,columns_peak,server_radius,visible_expected,visible_loaded,visible_resolved,queue_busy_events,heap_reserved,linear_reserved,vram_free,draw_calls,atlas_bytes,index_bytes,vertex_bytes,pvs_enabled,pvs_valid,pvs_culled,pvs_unknown,pvs_cached,pvs_ms,entity_near,entity_mid,entity_far,pvs_work_bytes,pvs_retained_est,lod_enabled,full_resolved,lod2_resolved,lod4_resolved,near_coarse_resolved,lod_promotions,lod_demotions,server_render_limit,lighting_bytes,lighting_sections,lighting_refusals,dimension_known,min_section_y,max_section_y_exclusive\n";
void flush_qa(const char* mode,u64 begin_tick,u64 run,bool traced,std::string_view summary,const std::vector<uint32_t>& samples,size_t trace_dropped){
    const auto trows=qa_telemetry.rows(),tbytes=qa_telemetry.bytes(),tdrop=qa_telemetry.dropped();
    const auto crows=qa_coverage.rows(),cbytes=qa_coverage.bytes(),cdrop=qa_coverage.dropped();
    mc::QaBundleWrite result{};
    if(auto*f=std::fopen("sdmc:/voxellink-m8-v22-qa.bundle","ab+")){
        result=mc::append_qa_bundle(f,run,traced,summary,qa_telemetry_header,qa_telemetry.view(),trows,tdrop,qa_coverage_header,qa_coverage.view(),crows,cdrop,samples,trace_dropped,32u*1024u*1024u);
        if(std::fclose(f)!=0)result.ok=false;
    }
    qa_telemetry.clear();qa_coverage.clear();
    const auto us=static_cast<unsigned long long>((svcGetSystemTick()-begin_tick)/CPU_TICKS_PER_USEC);
    if(auto*f=std::fopen("sdmc:/voxellink-m8-v22-flush.csv","a+")){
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
    if(auto* f=std::fopen("sdmc:/voxellink-startup-v22.txt",initial?"w":"a")){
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
    void append(const std::vector<mc::MeshVertex>& data){if(!vbo||data.size()>capacity-count)return;std::copy(data.begin(),data.end(),vbo+count);count+=data.size();}
    void upload(){if(count&&R_FAILED(GSPGPU_FlushDataCache(vbo,count*sizeof(mc::MeshVertex))))count=0;}
    void release(){if(vbo)linearFree(vbo);vbo=nullptr;count=0;}
};
struct GameOverlay {
    static constexpr size_t capacity=1536;
    mc::MeshVertex* vbo=nullptr;size_t count=0;
    void begin(){count=0;if(!vbo&&linearSpaceFree()>capacity*sizeof(mc::MeshVertex)+1024u*1024u)vbo=static_cast<mc::MeshVertex*>(linearAlloc(capacity*sizeof(mc::MeshVertex)));}
    void rect(float x,float y,float w,float h,uint32_t color){
        if(!vbo||count+6>capacity||w<=0||h<=0)return;
        const float r=float((color>>16)&255)/255.f,g=float((color>>8)&255)/255.f,b=float(color&255)/255.f;
        const mc::MeshVertex a{x,y,0,r,g,b,1},c{x+w,y+h,0,r,g,b,1},d{x,y+h,0,r,g,b,1},e{x+w,y,0,r,g,b,1};
        for(auto v:{a,e,c,a,c,d})vbo[count++]=v;
    }
    void heart(float x,float y,float amount,uint32_t color){
        const int shape[6][2]={{0,7},{0,7},{0,7},{1,6},{2,5},{3,4}};
        rect(x,y,7,6,0x15191e);
        for(int row=0;row<6;++row){int lo=shape[row][0],hi=shape[row][1];
            rect(x+lo,y+row,hi-lo,1,0x4c3435);
            float filled=std::min(float(hi),7.f*std::clamp(amount,0.f,1.f));
            if(filled>lo)rect(x+lo,y+row,filled-lo,1,color);
        }
        // Two lobes.
        rect(x+3,y,1,1,0x15191e);
    }
    void pip(float x,float y,float amount,uint32_t color,bool shield){
        rect(x,y,7,6,0x15191e);
        rect(x+1,y+1,5,4,0x38414a);
        const float filled=5.f*std::clamp(amount,0.f,1.f);
        if(filled>0)rect(x+1,y+1,filled,4,color);
        if(shield)rect(x+3,y+5,1,1,amount>0?color:0x38414a);
        else rect(x,y+5,2,1,amount>0?0xdcc39a:0x38414a);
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
    mc::FullVanillaMaterials vanilla_materials;mc::BiomeTintTable biome_tints;mc::VanillaCollision collision_table;mc::BlockEmissionTable emission_table;mc::FluidStateTable fluid_table;mc::LocalVisualTypes local_visual_types;std::unique_ptr<mc::ItemIcons> item_icons;bool vanilla_assets=false,online_unknown=false,biome_bound=false,collision_bound=false,emission_bound=false,fluid_bound=false;shaderProgram_s* fallback_program=nullptr;
    mc::TextureOverridePatch local_texture_patch;bool static_local_pack=false;std::string base_vft_path,base_vft_sha256;
    mc::ItemIconOverlay local_item_overlay;mc::PackSoundOverlay local_pack_sounds;
    std::unique_ptr<mc::NativePackCatalog> native_pack_catalog;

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
        animation_last.fill(255);block_animations.reset();
        if(!vanilla_assets&&!mc::bench_atlas(atlas))return false;
        // Physically qualified float32 attribute path. Compact CPU vertices
        // remain an efficient worker result; upload expands into float VBO.
        // Never select the GPU mixed-width compact path in a normal build.
        if(vanilla_assets&&vanilla_materials.requires_precise_positions())vertex_path=mc::AtlasVertexPath::aligned_precise_indexed;
        textured=textured_cache.initialize(active_atlas(),vertex_path,true,false,mc::AtlasSampleProbe::normal,texture_mesh_cap);
        atlas_stage=textured?(vertex_path==mc::AtlasVertexPath::aligned_precise_indexed?9:vertex_path==mc::AtlasVertexPath::aligned_short_indexed?8:vertex_path==mc::AtlasVertexPath::paired_position_indexed?7:vertex_path==mc::AtlasVertexPath::paired_color_indexed?6:vertex_path==mc::AtlasVertexPath::float_indexed?5:4):0;gpu_bytes=textured?textured_cache.mesh_bytes():0;return textured;
    }
    void retire( std::map<mc::SectionPos,DrawMesh>::iterator it){
        retry_deferred=true;resolved.erase(it->first);resident_quality.erase(it->first);resident_chests.erase(it->first);piston_tracker.retire(it->first);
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
        if(spectator_camera.active())return center();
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
        worker.cancel(p);in_flight.erase(p);flight_quality.erase(p);flight_chests.erase(p);piston_tracker.cancel(p);deferred.erase(p);
        dirty.insert(p);
    }
    void refresh_quality(){
        const auto c=center(),prediction=predicted_center();
        if(quality_center_valid&&c.x==quality_center.x&&c.y==quality_center.y&&c.z==quality_center.z&&prediction.x==quality_prediction.x&&prediction.z==quality_prediction.z)return;
        quality_center=c;quality_prediction=prediction;quality_center_valid=true;
        for(const auto& row:resident_quality)
            if(meshes.count(row.first)&&build_nearby(row.first,radius)&&row.second!=desired_quality(row.first))request_quality(row.first,desired_quality(row.first));
        for(auto it=flight_quality.begin();it!=flight_quality.end();){
            if(it->second!=desired_quality(it->first)){auto p=it++->first;worker.cancel(p);in_flight.erase(p);flight_quality.erase(p);flight_chests.erase(p);piston_tracker.cancel(p);dirty.insert(p);}else ++it;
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
            auto job=in_flight.find(q);if(job!=in_flight.end()){worker.cancel(q);in_flight.erase(job);flight_quality.erase(q);flight_chests.erase(q);piston_tracker.cancel(q);}
        }
        pending_retirement.clear();
    }
    mc::CameraOffset camera_offset{};mc::SpectatorCamera spectator_camera{};float camera_fov=65.f;
    template<class Session> static auto camera_target(const Session& session,int)->decltype(session.server_camera_entity_id()){return session.server_camera_entity_id();}
    template<class Session> static int32_t camera_target(const Session&,long){return -1;}
    template<class Session> static auto crack_targets(const Session& session,int)->decltype(session.block_destruction(),std::vector<mc::ObservedCrackTarget>()){
        std::vector<mc::ObservedCrackTarget> out;out.reserve(std::min<size_t>(128,session.block_destruction().size()));
        for(const auto& row:session.block_destruction()){if(out.size()>=128)break;const auto& e=row.second;out.push_back({e.pos,e.stage,e.observed_ms});}return out;
    }
    template<class Session> static std::vector<mc::ObservedCrackTarget> crack_targets(const Session&,long){return {};}
    void update_spectator_camera(const mc::ClientSession& session){
        spectator_camera={};const auto& meta=session.world_metadata();const auto id=camera_target(session,0);
        if(id<0||!meta.game_mode_known||meta.game_mode!=3||!verified_gameplay_tables)return;
        for(const auto& entity:game.entities())if(entity.id==id){mc::Box bounds{};double eye=0;
            const bool known=session.verified_avatar_camera_bounds(entity,true,bounds,eye);
            mc::observed_spectator_camera779(true,id,entity,session.survival(id),known,eye,spectator_camera);break;}
    }
    mc::Vec3 render_direction()const{return spectator_camera.active()?spectator_camera.direction:camera_offset.facing(game.direction());}
    mc::ViewCamera camera() const {
        const auto& p=game.player();constexpr double deg=3.14159265358979323846/180.0;
        if(spectator_camera.active()){const auto q=spectator_camera.eye;return {q.x,q.y,q.z,spectator_camera.yaw*deg+3.14159265358979323846,-spectator_camera.pitch*deg,camera_fov*deg,400.0/240.0,.1,far_distance()};}
        const auto d=camera_offset.delta;
        return {p.position.x+d.x,game.eye_y()+d.y,p.position.z+d.z,
                p.yaw*deg+(camera_offset.reverse?0.:3.14159265358979323846),
                (camera_offset.reverse?p.pitch:-p.pitch)*deg,camera_fov*deg,400.0/240.0,.1,far_distance()};
    }
    mc::SectionPos center() const { const auto p=spectator_camera.active()?spectator_camera.eye:game.player().position;return mc::section_position(static_cast<int32_t>(std::floor(p.x)),static_cast<int32_t>(std::floor(p.y)),static_cast<int32_t>(std::floor(p.z))); }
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
        mc::BlockCell cell{id,loaded,!empty,!empty};
        if(self.vanilla_assets||self.online_unknown)cell.fluid_metadata_known=false;
        if(self.online_unknown)cell.selectable=false;
        return cell;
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
    mc::BannerPatternCatalog banner_patterns;mc::BannerDyeTable banner_dyes;mc::BannerTileCache banner_cache;
    mc::SignGlyphCatalog sign_glyphs;
    mc::BitmapFontCatalog bitmap_font;
    mc::GuiSpriteCatalog gui_sprites;
    mc::ActorSkinCatalog actor_skins;mc::ArmorTrimCatalog armor_trim_catalog;mc::WorldActorArt world_actor_art;mc::DynamicTexturedBatchPica actor_draw,banner_draw,particle_draw;
    mc::ParticleSpriteCatalog particle_sprites;mc::TextureAtlas particle_atlas;mc::ParticleDebrisAtlas particle_debris;uint64_t uploaded_particle_atlas=UINT64_MAX;bool particle_ready=false,particle_disabled=false;
    mc::MapArtCatalog map_art;mc::ItemStyleCatalog item_styles;
    mc::CrackArtCatalog crack_art;mc::TextureAtlas crack_atlas;mc::DynamicTexturedBatchPica crack_draw;bool crack_ready=false,crack_disabled=false;
    mc::SkyArtCatalog sky_art;mc::TextureAtlas sky_atlas;mc::DynamicTexturedBatchPica sky_art_draw;bool sky_art_ready=false,sky_art_disabled=false;
    mc::ChestVisualCatalog chest_catalog;mc::ChestTransitions chest_transitions;
    mc::DynamicTexturedBatchPica chest_draw;bool chest_ready=false,chest_disabled=false;
    std::map<mc::SectionPos,std::vector<mc::ChestVisualInstance>> flight_chests,resident_chests;
    mc::PistonVisualTracker piston_tracker;uint64_t piston_revision=UINT64_MAX,piston_world_generation=UINT64_MAX;mc::SectionPos piston_center{};bool piston_active=false;
    void update_piston_visuals(const mc::ClientSession& session,const mc::ModRegistry& registry,bool live){
        const bool available=live&&verified_gameplay_tables&&vanilla_assets&&actor_skins.models()&&!actor_disabled;
        const auto revision=session.block_entities().revision(),world_generation=session.world_generation();const auto near=center();
        if(available==piston_active&&revision==piston_revision&&world_generation==piston_world_generation&&!(near<piston_center)&&!(piston_center<near))return;
        piston_active=available;piston_revision=revision;piston_world_generation=world_generation;piston_center=near;
        std::vector<mc::PistonVisualInstance> instances;if(available)instances=mc::collect_moving_piston_visuals779(session.block_entities().records(),registry,local_visual_types,world,vanilla_materials,game.player().position);
        std::vector<mc::BlockPos> changed;if(piston_tracker.replace(instances,changed))for(auto p:changed)mark_block(p.x,p.y,p.z);
    }
    void reject_piston_visual(mc::BlockPos p){if(piston_tracker.reject(p))mark_block(p.x,p.y,p.z);}
    void refresh_chest_assets(){
        chest_draw.release(true,fallback_program);chest_ready=chest_disabled=false;
        chest_transitions.clear();flight_chests.clear();resident_chests.clear();chest_catalog={};
        if(vanilla_assets)chest_catalog.bind(vanilla_materials);
    }
    void record_chest_event(const mc::BlockEvent779& event,uint64_t now){
        if(!verified_gameplay_tables||!chest_catalog.size()||chest_disabled)return;
        const auto p=event.pos;const auto eye=game.player().position;
        const double x=p.x-eye.x,y=p.y-eye.y,z=p.z-eye.z;
        if(x*x+y*y+z*z>32.*32.)return;
        size_t published=0;for(auto& row:resident_chests)published+=row.second.size();
        if(published>=mc::ChestTransitions::capacity&&!chest_transitions.contains(event.pos))return;
        chest_transitions.event(chest_catalog,world.block(p.x,p.y,p.z),event,now);
    }
    void update_chest_events(uint64_t now){
        if(chest_transitions.pending()&&!chest_draw.usable()&&!chest_disabled)
            if(!chest_draw.initialize(chest_catalog.atlas(),4096,true))chest_disabled=true;
        for(auto sec:chest_transitions.forget_invalid(world))dirty_one(sec,false);
        for(auto sec:chest_transitions.update(now,chest_draw.usable()&&!chest_disabled))dirty_one(sec,false);
    }
    void publish_chests(mc::SectionPos sec,std::vector<mc::ChestVisualInstance> entries){
        if(entries.empty())resident_chests.erase(sec);else resident_chests[sec]=std::move(entries);
    }
    void prepare_chest_visuals(mc::Vec3 eye,uint64_t now){
        chest_ready=false;if(!chest_draw.usable())return;
        mc::TexturedMesh batch;std::vector<mc::TexturedVertex> blend;
        std::vector<mc::ChestVisualInstance> resident;
        for(const auto& section:resident_chests)for(const auto& inst:section.second){
            resident.push_back(inst);
            auto mesh=chest_catalog.build(inst,chest_transitions.openness(inst,now),eye,lighting);
            if(!mesh.stats.complete||mesh.vertices.empty())continue;
            if(batch.vertices.size()+blend.size()+mesh.vertices.size()>4096){chest_disabled=true;break;}
            auto split=mesh.vertices.begin()+mesh.stats.opaque_vertices;
            batch.vertices.insert(batch.vertices.end(),mesh.vertices.begin(),split);blend.insert(blend.end(),split,mesh.vertices.end());
            batch.stats.quads+=mesh.stats.quads;batch.stats.faces+=mesh.stats.faces;
        }
        chest_transitions.erase_retired(resident);
        if(batch.vertices.empty()&&blend.empty())return;
        batch.stats.opaque_vertices=batch.vertices.size();batch.vertices.insert(batch.vertices.end(),blend.begin(),blend.end());
        chest_ready=chest_draw.upload(batch,nullptr,true);
        if(!chest_ready){
            chest_disabled=true;for(auto sec:chest_transitions.update(now,false))dirty_one(sec,false);
            chest_draw.release(true,fallback_program);
        }
    }
    mc::FluidAnimation fluid_animation;std::array<uint8_t,4> animation_last{255,255,255,255};
    mc::BlockTextureAnimations block_animations;bool block_animations_disabled=false;
    bool actor_disabled=false,banner_disabled=false,fluid_animation_disabled=false;
    uint64_t banner_revision=UINT64_MAX,banner_world_generation=UINT64_MAX;
    mc::SectionPos banner_origin{};bool banner_ready=false;
    std::vector<int32_t> textured_actor_ids;
    std::array<std::string,mc::ActorSkinCatalog::skin_slots> player_skin_keys{};
    std::map<mc::PlayerUuid779,int> player_skin_bindings;
    mc::PlayerUuid779 local_uuid{};bool local_uuid_known=false,local_textured=false,viewmodel_ready=false;unsigned custom_textured_count=0,actor_leads=0,actor_pistons=0,actor_trim_seen=0,actor_trim_bound=0;
    mc::ActorPresentationBuilder actor_presentation;
    uint64_t uploaded_actor_atlas=UINT64_MAX;
    void release_visual_batches(){
        actor_presentation.reset();actor_draw.release(true,fallback_program);banner_draw.release(true,fallback_program);particle_draw.release(true,fallback_program);particle_ready=particle_disabled=false;particle_debris.reset();uploaded_particle_atlas=UINT64_MAX;sky_art_draw.release(true,fallback_program);sky_art_ready=sky_art_disabled=false;crack_draw.release(true,fallback_program);crack_ready=crack_disabled=false;chest_draw.release(true,fallback_program);chest_ready=chest_disabled=false;textured_actor_ids.clear();banner_ready=false;
        banner_revision=banner_world_generation=UINT64_MAX;actor_disabled=banner_disabled=false;uploaded_actor_atlas=UINT64_MAX;player_skin_keys={};player_skin_bindings.clear();local_uuid_known=false;local_textured=false;viewmodel_ready=false;actor_leads=actor_pistons=0;
    }
    std::string asset_root="sdmc:/voxellink-assets",visual_root="sdmc:/voxellink-assets";
    std::string visual_path(const char* name)const{return visual_root+"/"+name;}
    std::string asset_path(const char* name)const{return asset_root+"/"+name;}
    static mc::RuntimeAssetSelection verified_assets(){return mc::select_runtime_assets(mc::version_install_path("26.4.1"),"sdmc:/voxellink-assets");}
    static std::string verified_asset_root(){return verified_assets().root;}
    static std::string catalog_path(const std::string& root){return mc::runtime_visual_catalog(root);}
    mc::SoundCueRegistry sound_registry;bool sound_bound=false;
    mc::VanillaToolMiningRules tool_rules;mc::VanillaMiningRules bare_rules;mc::FurnaceRules furnace_rules;mc::TableCraftRules table_rules;mc::PotionHashRules potion_rules;mc::SmithingRules smith_rules;mc::EnchantRules enchant_rules;mc::AnvilRepairRules repair_rules;mc::PlayerTransferRules transfer_rules;mc::StackLimits stack_rules;mc::GridCraftRules grid_rules;mc::RecipeCatalog recipe_catalog;
    bool verified_gameplay_tables=false,tool_bound=false,bare_bound=false,furnace_bound=false,table_bound=false,potion_bound=false,smith_bound=false,enchant_bound=false,repair_bound=false,transfer_bound=false,stack_bound=false,grid_bound=false,recipe_catalog_bound=false;
    template<class T> static bool load_verified_table(const std::string& path,T& table,const char* digest){
        std::array<uint8_t,32> expected{};if(std::strlen(digest)!=64)return false;
        auto nib=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
        for(size_t i=0;i<32;++i){int hi=nib(digest[2*i]),lo=nib(digest[2*i+1]);if(hi<0||lo<0)return false;expected[i]=uint8_t(hi*16+lo);}
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;auto len=in.tellg();if(len<=0||len>2*1024*1024)return false;
        std::vector<uint8_t> data(static_cast<size_t>(len));in.seekg(0);return bool(in.read(reinterpret_cast<char*>(data.data()),data.size()))&&table.load(data.data(),data.size(),779,expected);
    }
    void bind_verified_recipe_tables(){if(!verified_gameplay_tables)return;if(furnace_bound)furnace_rules.bind(game);if(table_bound)table_rules.bind(game);if(potion_bound)potion_rules.bind(game);if(smith_bound)smith_rules.bind(game);if(enchant_bound)enchant_rules.bind(game);if(repair_bound)repair_rules.bind(game);if(transfer_bound)transfer_rules.bind(game);if(stack_bound)stack_rules.bind(game);if(grid_bound)grid_rules.bind(game);if(recipe_catalog_bound)recipe_catalog.bind(game); }

    bool load_visual_sidecars(unsigned generation,bool strict=false){
        // Managed generations admit only exact receipt filenames and sidecars
        // introduced in that generation. Never prefer an unreceipted legacy
        // alias merely because a file was placed beside the verified catalog.
        auto open_visual=[&](const char* name,unsigned introduced){std::ifstream file;if(mc::visual_sidecar_admitted(generation,introduced))file.open(visual_path(name),std::ios::binary);else file.setstate(std::ios::failbit);return file;};
        auto bp2=open_visual("m8-banner-world-779.vbp",4);
        if(!bp2||!banner_patterns.load(bp2,779)){if(generation)return false;std::ifstream bp(visual_path("owner-banner-779.vbp"),std::ios::binary);if(bp)banner_patterns.load(bp,779);}
        auto bd2=open_visual("m8-banner-world-779.vbd",4);
        if(!bd2||!banner_dyes.load(bd2,779)){if(generation)return false;std::ifstream bd(visual_path("m8-banner-779.vbd"),std::ios::binary);if(bd)banner_dyes.load(bd,779);}
        bool actors=false;
        if(!generation){std::ifstream expanded(visual_path("actor-expanded-779.vae"),std::ios::binary);actors=expanded&&actor_skins.load(expanded,779);}
        armor_trim_catalog={};auto trims=open_visual("native-armor-trims.vtr",14);if(!(trims&&armor_trim_catalog.load(trims,779))&&strict&&generation>=14)return false;
        if(!actors){auto actor=open_visual("m8-actor-skins-779.vae",2);actors=actor&&actor_skins.load(actor,779);}
        if(generation&&!actors)return false;
        world_actor_art={};auto art=open_visual("native-world-actor-art.vpa",15);
        if(!(art&&world_actor_art.load(art,779)&&actor_skins.attach_world_art(world_actor_art))){world_actor_art={};if(strict&&generation>=15)return false;}
        release_visual_batches();
        particle_sprites={};particle_atlas={};auto particle_file=open_visual("native-particle-sprites.vpt",16);
        if(particle_file&&particle_sprites.load(particle_file,779)){
            const auto& frames=particle_sprites.tiles();bool valid=!frames.empty()&&frames.size()<=512&&particle_atlas.initialize(frames.size()+mc::ParticleDebrisAtlas::capacity<=196?256:512,16);
            for(size_t i=0;valid&&i<frames.size();++i)valid=particle_atlas.insert(uint32_t(i),frames[i].data(),frames[i].size());
            if(valid)valid=particle_debris.initialize(particle_atlas,unsigned(frames.size()));
            if(!valid){particle_sprites={};particle_atlas={};particle_debris.reset();if(strict&&generation>=16)return false;}
        }else if(strict&&generation>=16)return false;
        crack_art={};crack_atlas={};auto crack_file=open_visual("native-crack-art.vcr",18);
        if(crack_file&&crack_art.load(crack_file,779)){bool valid=crack_atlas.initialize(128,16);const auto& stages=crack_art.stages();for(unsigned i=0;valid&&i<stages.size();++i)valid=crack_atlas.insert(i,stages[i].data(),stages[i].size());if(!valid){crack_art={};crack_atlas={};if(strict&&generation>=18)return false;}}else if(strict&&generation>=18)return false;
        map_art={};auto map_file=open_visual("native-map-art.vma",17);if(!(map_file&&map_art.load(map_file,779))&&strict&&generation>=17)return false;
        item_styles={};auto style_file=open_visual("native-item-styles.vit",17);if(!(style_file&&item_styles.load(style_file,779))&&strict&&generation>=17)return false;
        sky_art={};sky_atlas={};auto sky_file=open_visual("native-sky-art.vsk",17);
        if(sky_file&&sky_art.load(sky_file,779)){
            const auto& tiles=sky_art.tiles();bool valid=tiles.size()==mc::sky_art_tile_count&&sky_atlas.initialize(512,16);
            for(size_t i=0;valid&&i<tiles.size();++i)valid=sky_atlas.insert(uint32_t(i),tiles[i].data(),tiles[i].size());
            if(!valid){sky_art={};sky_atlas={};if(strict&&generation>=17)return false;}
        }else if(strict&&generation>=17)return false;
        auto sg=open_visual("m8-sign-779.vsg",4);if(!(sg&&sign_glyphs.load(sg,779))&&strict&&generation>=4)return false;
        bitmap_font={};auto glyphs=open_visual("native-bitmap-font.vgf",12);
        if(!(glyphs&&bitmap_font.load(glyphs,779))&&strict&&generation>=12)return false;
        gui_sprites={};auto sprites=open_visual("native-gui-sprites.vgu",13);
        if(!(sprites&&gui_sprites.load(sprites,779))&&strict&&generation>=13)return false;
        banner_cache.clear();return true;
    }
    bool load_local_types(const std::string& path,bool verified_local,unsigned generation){
        if(!verified_local)return false;
        std::ifstream in(path,std::ios::binary);if(!in||!local_visual_types.load(in,779,true)||!load_visual_sidecars(generation))return false;
        std::ifstream sounds(asset_path("vanilla-779.vse"),std::ios::binary);sound_bound=bool(sounds)&&sound_registry.load(sounds,779,true);
        if(!sound_bound){
            std::istringstream exact("VSE1 779\n654 minecraft:entity.item.pickup\n937 minecraft:entity.player.hurt\n1145 minecraft:ui.button.click\n1417 minecraft:block.wood.break\n1418 minecraft:block.wood.step\n1427 minecraft:block.grass.break\n1428 minecraft:block.grass.step\n1432 minecraft:block.stone.break\n1433 minecraft:block.stone.step\nEND\n");
            sound_bound=sound_registry.load(exact,779,true);
        }
        banner_cache.clear();
        verified_gameplay_tables=true;
        tool_bound=load_verified_table(asset_path("tool-mining-dynamic.vmt"),tool_rules,"5741d83d8117d28ca579f0c942b505307021c1784342d39281f20b3c1b294fef")||load_verified_table(asset_path("tool-mining-full.vmt"),tool_rules,"68ec06c838ea782d3840aeb95eacfdf00b29a636e201d315b1473e662610bb4d")||load_verified_table(asset_path("tool-mining-local.vmt"),tool_rules,"3417e3bd2cb76f97898dc1479abb3e539c083ffc00993c71858f78e2c770c36e");
        bare_bound=load_verified_table(asset_path("mining-local.vmi"),bare_rules,"261052c5bfeacf4388496f722486141cd096c2d98a49bbb357c84caa5e635f45");
        furnace_bound=load_verified_table(asset_path("brew-furnace-rules-local.vfm"),furnace_rules,"7382ed8d26887dc3c3c1ee779c51c137b01201406286262254eb4f8cc8195150")||load_verified_table(asset_path("furnace-rules-local.vfm"),furnace_rules,"fa1bbb1cd94b18684baa3461db22151975a53b4414a4979c6f74c30e1e9c34fe");
        table_bound=load_verified_table(asset_path("table-craft-remainders-local.vct"),table_rules,"80403ea644bc8988be057f79d586b025ed817bc402e3576cbc77c65e685deb1a")||load_verified_table(asset_path("table-craft-local.vct"),table_rules,"5cfa8f86f304778fd98a7447f584c2bb8fcfd0d48d97d4c291f3ff5e48271db3");
        potion_bound=load_verified_table(asset_path("potion-hashes-local.vph"),potion_rules,"90a9a334a417babe61a16b1fa4c2b2f8823a69268fcaf6969fd23119a624d737");
        smith_bound=load_verified_table(asset_path("smithing-rules-local.vsm"),smith_rules,"a1a4f488cfb745ec587d81a6e1f1131a275ca6419b5be96905bde72773ee9450");
        enchant_bound=load_verified_table(asset_path("enchant-rules-local.vet"),enchant_rules,"904f6c4bc927c460a618c499174377dcb70ce022494e7eef1451fb20ed2b7399");
        repair_bound=load_verified_table(asset_path("anvil-repair-local.vra"),repair_rules,"79edf1220ea8dcc70e097b46906e6097e0aba05362824e4acce4908cb3b00eab");
        transfer_bound=load_verified_table(asset_path("player-transfer-local.vit"),transfer_rules,"db8233524ad73cca979d9bfc7bee5c1af4f6057bd71bed1c24df26657a794d9d");
        stack_bound=load_verified_table(asset_path("stack-limits-local.vsl"),stack_rules,"e812a55954bdd4ddf0abd3dc3b9c52606e06da8eb0d109be6112923be8781fe0");
        grid_bound=load_verified_table(asset_path("grid-craft-expanded-local.vcp"),grid_rules,"2404d9818d247a670313f73ba39f5151fb5a288690e097eb5b435fcbb9264389");
        recipe_catalog_bound=load_verified_table(asset_path("recipe-catalog-local.vrc"),recipe_catalog,"349e6353a65afb53bef70a6b5f4b379d51664e97afa47778424b6cdf632043b4");
        char tables[160];
        std::snprintf(tables,sizeof tables,"Gameplay tables mining=%u tool=%u grid=%u table=%u stack=%u furnace=%u potion=%u",
            unsigned(bare_bound),unsigned(tool_bound),unsigned(grid_bound),unsigned(table_bound),unsigned(stack_bound),unsigned(furnace_bound),unsigned(potion_bound));
        startup_stage(tables);
        bind_verified_recipe_tables();return true;
    }
    bool observed_mapping_compatible(const mc::ModRegistry& registry)const{
        // Status protocol/version does not prove fixed numeric registry mapping.
        // If a server actually transmits these registries, refuse contradictions.
        for(const auto* name:{"minecraft:entity_type","minecraft:block_entity_type"})for(uint32_t id=0;id<1024;++id){
            const auto* actual=registry.find_id(name,id);if(!actual)continue;const auto* expected=local_visual_types.name(name,id);if(!expected||actual->name!=expected)return false;
        }return true;
    }
    const char* visual_type(const mc::ModRegistry& registry,std::string_view kind,uint32_t id)const{
        const auto* t=registry.find_id(kind,id);return t?t->name.c_str():local_visual_types.name(kind,id);
    }
    bool load_fluid(const std::string& path,bool verified_local){
        if(!verified_local||!vanilla_assets||!vanilla_materials.requires_precise_positions())return false;
        mc::FluidStateTable candidate;std::ifstream slabs(asset_path("m8-fluid-slabs.vfl"),std::ios::binary);
        if(!slabs||!candidate.load(slabs,779,true)){std::ifstream in(path,std::ios::binary);if(!in||!candidate.load(in,779,true))return false;}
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
    bool load_item_icons(const std::string& path,const std::array<uint8_t,32>& digest,bool verified_local,unsigned generation=0,bool strict=false){
        if(!verified_local)return false;
        std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;
        const auto n=in.tellg();if(n<=0||n>8*1024*1024+256*1024)return false;
        std::vector<uint8_t> data(static_cast<size_t>(n));in.seekg(0);
        if(!in.read(reinterpret_cast<char*>(data.data()),data.size()))return false;
        std::unique_ptr<mc::ItemIcons> candidate(new(std::nothrow) mc::ItemIcons);
        if(!candidate||!candidate->load(data.data(),data.size(),779,digest))return false;
        std::vector<uint8_t>().swap(data);
        const auto slash=path.rfind('/');
        if(slash!=std::string::npos&&mc::visual_sidecar_admitted(generation,11)){
            // Current managed/derived receipts contain this exact VIF1 table.
            // Earlier verified roots simply keep their representative icons.
            std::ifstream dynamic(path.substr(0,slash)+"/native-dynamic-item-icons.vif",std::ios::binary|std::ios::ate);
            if(dynamic){
                const auto bytes=dynamic.tellg();
                if(bytes<=0||bytes>512*1024)return false;
                data.resize(size_t(bytes));dynamic.seekg(0);
                if(!dynamic.read(reinterpret_cast<char*>(data.data()),data.size())||!candidate->load_dynamic(data.data(),data.size(),779,digest))return false;
            }else if(strict&&generation>=11)return false;
        }
        item_icons=std::move(candidate);return true;
    }
    // Local exact registry identity verified by the calling session. This
    // mutation is allowed only at the owner queue fence and with worker joined.
    bool bind_biomes(const mc::ModRegistry& registry,bool verified_local,const std::string& root={}){
        if(!verified_local||!vanilla_assets)return false;
        if(biome_bound&&biome_tints.generation()==registry.generation())return true;
        mc::BiomeTintTable candidate;std::ifstream in((root.empty()?asset_root:root)+"/vanilla-779-v2.vbt",std::ios::binary);
        if(!in||!candidate.load(in,779)||!candidate.bind(registry,true))return false;
        worker.stop();clear();biome_tints=std::move(candidate);biome_bound=true;
        for(const auto& row:world.sections())dirty.insert(row.first);
        if(textured)start_worker();
        return true;
    }
    static mc::BlockStyle style(mc::BlockState s,void* p){s=mc::strip_container_visual_marker(s);auto& self=*static_cast<Scene*>(p);if(self.online_unknown)return {1,0,1,1,s!=0,false,false,false};return self.vanilla_assets?self.vanilla_materials.style(s):mc::bench_style(s,nullptr); }
    static mc::AtlasAlpha alpha(uint32_t s,void* p){auto& self=*static_cast<Scene*>(p);return self.online_unknown?mc::AtlasAlpha::opaque:self.vanilla_assets?mc::FullVanillaMaterials::alpha_cb(s,&self.vanilla_materials):mc::bench_alpha(s,nullptr);}
    static const std::vector<mc::AtlasGeometryElement>* geometry(uint32_t s,void* p){auto& self=*static_cast<Scene*>(p);if(mc::has_container_visual_marker(s)){if(auto* base=self.chest_catalog.base(s))return base;s=mc::strip_container_visual_marker(s);}return self.online_unknown?nullptr:self.vanilla_assets?mc::FullVanillaMaterials::geometry_cb(s,&self.vanilla_materials):mc::bench_geometry(s,nullptr);}
    static uint32_t tile(uint32_t s,int axis,int dir,void* p){s=mc::strip_container_visual_marker(s);auto& self=*static_cast<Scene*>(p);return self.online_unknown?0:mc::FullVanillaMaterials::tile_cb(s,axis,dir,&self.vanilla_materials); }
    bool start_worker(){(void)geometry(8,this);return worker.start(active_atlas(),style,this,(vanilla_assets||online_unknown)?tile:nullptr,this,0,geometry,this,alpha,this,vanilla_assets?mc::FullVanillaMaterials::tint_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,vanilla_assets?mc::FullVanillaMaterials::uv_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,biome_bound?&biome_tints:nullptr,biome_bound?mc::FullVanillaMaterials::biome_kind_cb:nullptr,biome_bound?&vanilla_materials:nullptr);}
    // Owner-only compact resource projection, external local file, not embedded
    // art or a connection authorization. Refuse an incomplete bundle.
    bool select_vanilla_materials(const std::string& root,unsigned generation,const std::string& expected_vft,std::unique_ptr<mc::PreparedVisualMaterials> prepared={},bool fallback_on_failure=true){
        // A live previous visual catalog must be explicitly retired under the
        // owner fence. Never claim a different root was applied by early exit.
        if(vanilla_assets)return false;
        if(!prepared&&!mc::prepare_visual_materials(root,generation,nullptr,prepared))return false;
        if(!prepared||prepared->root!=root||prepared->generation!=generation||(generation&&(expected_vft.size()!=64||prepared->sha256!=expected_vft)))return false;
        fluid_animation=std::move(prepared->fluid);fluid_animation_disabled=false;animation_last.fill(255);
        block_animations=std::move(prepared->blocks);block_animations_disabled=false;
        worker.stop();clear();if(textured)textured_cache.release(fallback_program);
        textured=false;vanilla_materials=std::move(prepared->materials);vanilla_assets=true;refresh_chest_assets();
        if(!init_textured()){vanilla_assets=false;vanilla_materials={};vertex_path=mc::AtlasVertexPath::aligned_short_indexed;if(fallback_on_failure){init_textured();if(textured)start_worker();}return false;}
        base_vft_path=std::move(prepared->path);base_vft_sha256=std::move(prepared->sha256);native_pack_catalog=std::move(prepared->pack_catalog);
        start_worker();return true;
    }
    bool local_override_active()const{return !local_texture_patch.tiles.empty();}
    // Called only after real owner queue fence. Same metadata/UV/alpha and
    // exact current CPU tile bytes verified before mutation. Keep rollback
    // pixels not another full material catalog. No server ack.
    bool apply_local_texture_preview(const std::string& digest){
        if(!vanilla_assets||!textured||local_override_active()||base_vft_sha256.empty()||digest.empty())return false;
        std::ifstream receipt("sdmc:/voxellink-assets/local-resource-pack.vlo",std::ios::binary);
        mc::TextureOverrideManifest manifest;
        if(!receipt||!mc::read_texture_override_manifest(receipt,manifest)||manifest.pack_sha1!=digest||manifest.base_sha256!=base_vft_sha256)return false;
        std::ifstream base(base_vft_path,std::ios::binary),candidate("sdmc:/voxellink-assets/local-resource-pack.vft",std::ios::binary);
        mc::TextureOverridePatch patch;
        if(!base||!candidate||!mc::verify_texture_override(base,candidate,manifest,patch))return false;
        return apply_texture_patch(std::move(patch));
    }
    bool apply_texture_patch(mc::TextureOverridePatch patch,bool static_only=false){
        if(!vanilla_assets||!textured||local_override_active())return false;
        const bool async=worker.core()>=0;worker.stop();clear();textured_cache.release(fallback_program);textured=false;
        const bool changed=vanilla_materials.apply_texture_override(patch);
        refresh_chest_assets();
        const bool applied=changed&&init_textured();
        if(applied){local_texture_patch=std::move(patch);static_local_pack=static_only;}
        else{
            if(changed&&!vanilla_materials.apply_texture_override(patch,true))local_texture_patch=std::move(patch);
            refresh_chest_assets();init_textured();
        }
        for(const auto& row:world.sections())dirty.insert(row.first);
        if(textured&&async)start_worker();
        return applied;
    }
    bool restore_local_texture_preview(){
        if(!local_override_active()||!vanilla_assets)return false;
        const bool async=worker.core()>=0;worker.stop();clear();if(textured)textured_cache.release(fallback_program);textured=false;
        bool restored=vanilla_materials.apply_texture_override(local_texture_patch,true);
        refresh_chest_assets();
        if(restored){local_texture_patch={};static_local_pack=false;animation_last.fill(255);}
        const bool ready=init_textured();
        for(const auto& row:world.sections())dirty.insert(row.first);
        if(textured&&async)start_worker();
        return restored&&ready;
    }
    static std::array<uint8_t,32> source_digest(const char* hex){std::array<uint8_t,32> out{};auto nib=[](char c){return c>='0'&&c<='9'?c-'0':c-'a'+10;};for(size_t i=0;i<32;++i)out[i]=uint8_t(nib(hex[2*i])*16+nib(hex[2*i+1]));return out;}
    // Explicit owner verified mapping is a resource permission, not an online
    // authentication grant. Called only by normal queue-idle owner.
    std::string instance_texture_path,instance_projection_parent,instance_package_root;
    std::vector<std::string> instance_texture_paths,instance_texture_names;
    std::string texture_status;
    bool prepare_online_materials(bool owner_verified,mc::LauncherJoinMaterialPlan* plan=nullptr){
        texture_status.clear();local_pack_sounds.clear();
        if(plan&&!plan->matches(owner_verified,instance_package_root,instance_projection_parent,instance_texture_paths,instance_texture_names)){texture_status="Selected game data changed; reconnect explicitly";return false;}
        if(!owner_verified){worker.stop();clear();online_unknown=true;if(textured)start_worker();return true;}
        const auto selected=plan?plan->assets:verified_assets();
        if(selected.root.empty())return false;
        asset_root=visual_root=selected.root;
        for(const auto& name:instance_texture_names){bool enabled=false;
            if(!mc::local_package_enabled(instance_package_root,name,enabled)||!enabled){texture_status="Selected pack missing or disabled; review selection";return false;}}
        mc::NativeLayeredInstall projected;
        const bool managed=selected.managed;
        if(managed&&!instance_texture_paths.empty()){
            // Exact prior selections remain usable after an app/catalog
            // upgrade. The runtime validator independently binds the actual
            // ordered archives, prior receipt and compatible facts/coverage.
            if(plan)projected=plan->projected;
            else if(!mc::load_selected_local_projection(instance_texture_paths,mc::version_install_path("26.4.1"),instance_projection_parent,projected)){
                texture_status="Review selected resource pack again before joining";return false;
            }
            visual_root=projected.visual_root;
        }
        const unsigned visual_generation=projected.visual_root.empty()?selected.generation:projected.generation;
        const auto& expected_vft=projected.visual_root.empty()?selected.vft_sha256:projected.vft_sha256;
        if(!select_vanilla_materials(visual_root,visual_generation,expected_vft,plan?std::move(plan->visual):nullptr))return false;
        const std::string root=asset_root+"/";
        if(!(load_collision(root+"collision-full.vcs",source_digest("b9166d9aba1d327516d3a3e93c09fa50378de44e8e9d8ba93080054ffacdb5ab"),true)||
             load_collision(root+"reviewed-local.vcs",source_digest("b5f8f0b0174f278d271917f2dac3fe8fccf247d02024999d34fc0e2712f79d95"),true))||!load_local_types(root+"vanilla-779-types.vrs",true,visual_generation))return false;
        if(!projected.visual_root.empty()){
            if(!load_item_icons(visual_root+"/item-icons-native.vii",projected.item_digest,true,visual_generation))return false;
            mc::PackSoundLayerReport sounds;
            const bool local_sound_ready=mc::load_local_pack_sounds(projected.visual_root,projected.stack_digest,local_pack_sounds,sounds);
            texture_status=projected.latest&&projected.matches_selected_base?
                "Local projected pack: "+std::to_string(projected.report.materials.bound)+" states":
                "Verified older pack visuals; refresh for new art";
            if(local_sound_ready&&sounds.applied)texture_status+=" / "+std::to_string(sounds.applied)+" sounds";
            else if(!local_sound_ready)texture_status+=" / sounds not prepared";
        }else if(managed){
            if(!load_item_icons(visual_root+"/item-icons-native.vii",selected.icon_digest,true,visual_generation))return false;
            // VIF1 direct verified owner base uses identical spawn/lodestone
            // frame definitions. Full-model layers may replace either branch;
            // those deliberately retain static fallback unless proven later.
            if(item_icons&&item_icons->dynamic_count())item_icons->set_lodestone_frame_compatibility(true);
        }else if(!load_item_icons(visual_root+"/item-icons-local.vii",source_digest("541ae357ceb6ef9e719300a9eae6a5b09dd7984ebbb8211f6f405cb9cb2ce418"),true)){
            std::array<uint8_t,32> native_digest{};
            if(mc::native_item_source_digest(779,native_digest))
                load_item_icons(visual_root+"/item-icons-native.vii",native_digest,true);
        }
        load_emission(root+"official-state-emission-779.vle",true);load_fluid(root+"vanilla-779.vfl",true);
        if(!instance_texture_paths.empty()&&!managed){
            if(instance_texture_paths.size()!=1){texture_status="Native game resources required for pack stack";return false;}
            std::ifstream base(base_vft_path,std::ios::binary);
            mc::TextureOverridePatch patch;mc::NativePackReport report;mc::ItemIconOverlay icons;
            const bool projected=base&&mc::build_native_pack_patch(instance_texture_path,base,patch,report,false,&icons,nullptr,native_pack_catalog.get())&&
                (icons.empty()||item_icons);
            if(projected&&(patch.tiles.empty()||apply_texture_patch(std::move(patch),true))){
                local_item_overlay=std::move(icons);if(item_icons)item_icons->set_overlay(local_item_overlay);
                texture_status="Local pack: "+std::to_string(report.replaced)+" tiles, "+std::to_string(local_item_overlay.size())+" icons active";
            }else {texture_status="Local pack unavailable; original textures";if(!textured||local_override_active())return false;}
        }
        if(managed){
            active_visual=projected;active_visual_direct_base=projected.visual_root.empty();
            if(active_visual_direct_base){active_visual.base_asset_root=asset_root;active_visual.visual_root=visual_root;active_visual.generation=visual_generation;active_visual.vft_sha256=base_vft_sha256;active_visual.item_digest=selected.icon_digest;active_visual.latest=selected.latest;active_visual.matches_selected_base=true;}
            // Derived receipt identity is authoritative, including its original
            // base when an older verified projection remains playable. Never
            // relabel as a match to the currently selected base.
        }
        return true;
    }
    // Current immutable verified visual receipt, distinct from authoritative
    // gameplay facts and local sound selection. Owner snapshots before swap.
    mc::NativeLayeredInstall active_visual;
    bool active_visual_direct_base=false;
    // GPU queue must already be idle. Stop the CPU worker before releasing
    // its source catalog pointers, then drop every dependent visual batch.
    // World, Gameplay, collision, light, fluid state, biome and recipe facts
    // remain untouched. No new temporary benchmark atlas is allocated.
    void retire_visual_catalog(){
        worker.stop();clear();release_visual_batches();
        actor_skins={};armor_trim_catalog={};world_actor_art={};particle_sprites={};particle_atlas={};map_art={};item_styles={};crack_art={};crack_atlas={};sky_art={};sky_atlas={};fluid_animation={};fluid_animation_disabled=false;block_animations={};block_animations_disabled=false;
        chest_catalog={};banner_cache.clear();banner_patterns={};banner_dyes={};sign_glyphs={};bitmap_font={};gui_sprites={};item_icons.reset();
        local_texture_patch={};static_local_pack=false;base_vft_path.clear();base_vft_sha256.clear();local_item_overlay.clear();native_pack_catalog.reset();
        if(textured)textured_cache.release(fallback_program);
        textured=false;vanilla_assets=false;vanilla_materials={};vertex_path=mc::AtlasVertexPath::aligned_short_indexed;
        active_visual={};active_visual_direct_base=false;
    }
    enum class VisualOwnerSwap {refused,applied,restoration_required};
    // Config-only, fenced owner. Caller verifies exact ordered actual server
    // tickets and separately validates target receipt; this function never
    // acknowledges a pack or mutates gameplay/network state. A failed swap
    // must restore the exact previous verified binding or disconnect.
    VisualOwnerSwap replace_config_visuals(const mc::NativeLayeredInstall& target,bool direct_base,std::unique_ptr<mc::PreparedVisualMaterials> prepared){
        const mc::ConfigVisualOwnerFacts facts{world.sections().empty(),dimension_known,online_unknown,verified_gameplay_tables,local_override_active(),!local_item_overlay.empty()};
        const mc::ConfigVisualBindingView binding{target.visual_root,target.base_asset_root,target.vft_sha256,target.generation,target.item_digest,direct_base};
        if(!prepared||!mc::config_visual_owner_ready(facts,asset_root,binding,prepared->root,prepared->generation,prepared->sha256))return VisualOwnerSwap::refused;
        // Copy only small receipt identity: target may alias the active record.
        const auto next=target;
        retire_visual_catalog();visual_root=next.visual_root;
        if(!select_vanilla_materials(next.visual_root,next.generation,next.vft_sha256,std::move(prepared),false)||!load_visual_sidecars(next.generation,true)||!load_item_icons(next.visual_root+"/item-icons-native.vii",next.item_digest,true,next.generation,true)){
            retire_visual_catalog();return VisualOwnerSwap::restoration_required;
        }
        if(item_icons&&item_icons->dynamic_count())item_icons->set_lodestone_frame_compatibility(direct_base);
        active_visual=next;active_visual_direct_base=direct_base;return VisualOwnerSwap::applied;
    }
    void select_bench_materials(){
        if(online_unknown){worker.stop();clear();online_unknown=false;if(textured)start_worker();}
        // A failed strict visual swap can leave no active catalog, but factual
        // rule bindings still need normal teardown on disconnect/reset.
        if(!vanilla_assets&&!verified_gameplay_tables)return;
        retire_visual_catalog();local_pack_sounds.clear();biome_bound=false;biome_tints={};collision_bound=false;collision_table={};emission_bound=false;emission_table={};fluid_bound=false;fluid_table={};dirty_batch.set_diagonal(false);local_visual_types={};sound_registry={};sound_bound=false;verified_gameplay_tables=false;tool_bound=bare_bound=furnace_bound=table_bound=potion_bound=smith_bound=enchant_bound=repair_bound=transfer_bound=stack_bound=grid_bound=recipe_catalog_bound=false;stack_rules={};grid_rules={};recipe_catalog={};enchant_rules={};repair_rules={};transfer_rules={};tool_rules={};bare_rules={};furnace_rules={};table_rules={};potion_rules={};smith_rules={};init_textured();if(textured)start_worker();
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
    void dirty_one(mc::SectionPos q,bool invalidate=true){if(invalidate){connectivity.invalidate(q);pvs_valid=false;}if(world.has_section(q)){pending_retirement.erase(q);worker.cancel(q);in_flight.erase(q);flight_quality.erase(q);flight_chests.erase(q);piston_tracker.cancel(q);deferred.erase(q);resolved.erase(q);dirty.insert(q);}else if(meshes.count(q)||resolved.count(q)||dirty.count(q)||deferred.count(q)||in_flight.count(q)){pending_retirement.insert(q);}}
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
    bool upload_compact(mc::SectionPos pos,const mc::CompactMesh& mesh,mc::MeshQuality quality){
        if(!mesh.stats.complete){budget_limited=true;++refusals;return false;}
        if(!textured_cache.upload(pos,mesh)){
            gpu_bytes=textured_cache.mesh_bytes();
            bool uploaded=false;
            const auto c=center();const mc::MeshWorkRegion near{{c.x-4,c.y-3,c.z-4},{c.x+4,c.y+3,c.z+4}};
            if((!fixed_radius||lod_enabled)&&!bench_union&&!visual_probe&&quality==mc::MeshQuality::full){
                const auto plan=mc::plan_mesh_admission(textured_cache.section_sizes(),pos,textured_cache.mesh_storage_bytes(mesh.vertices.size()),gpu_bytes,texture_mesh_cap,linearSpaceFree(),near,camera(),false,nullptr,16);
                if(plan.state==mc::AdmissionState::retire_then_try){
                    for(auto victim:plan.victims){auto it=meshes.find(victim);if(it!=meshes.end()){retire(it);meshes.erase(it);deferred.insert(victim);++adaptive_evictions;}}
                    uploaded=textured_cache.upload(pos,mesh);
                }
            }
            if(!uploaded){budget_limited=true;++refusals;deferred.insert(pos);return false;}
        }
        if(mesh.vertices.empty())meshes.erase(pos);
        else meshes[pos]={nullptr,textured_cache.mesh_storage_bytes(mesh.vertices.size()),mesh.vertices.size(),mc::compute_mesh_pass_bounds(mesh)};
        gpu_bytes=textured_cache.mesh_bytes();resolved.insert(pos);const auto old=resident_quality.find(pos);if(old!=resident_quality.end()){if(unsigned(old->second)>unsigned(quality))++lod_promotions;else if(unsigned(old->second)<unsigned(quality))++lod_demotions;}resident_quality[pos]=quality;++builds;return true;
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
                        auto entry=flight_chests.find(result.pos);std::vector<mc::ChestVisualInstance> chests;
                        if(entry!=flight_chests.end()){chests=std::move(entry->second);flight_chests.erase(entry);}
                        if(world.has_section(result.pos)){
                            if(build_nearby(result.pos,radius)&&quality==desired_quality(result.pos)&&result.lod_merge==merge_factor(quality)){
                                if(upload_compact(result.pos,result.mesh,quality)){publish_chests(result.pos,std::move(chests));if(!piston_tracker.publish(result.pos,result.generation))piston_tracker.retire(result.pos);}
                                else piston_tracker.cancel(result.pos);
                            }else {piston_tracker.cancel(result.pos);dirty.insert(result.pos);}
                        }else piston_tracker.retire(result.pos);
                    }else piston_tracker.cancel(result.pos);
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
            worker.cancel(pos);in_flight.erase(pos);flight_quality.erase(pos);flight_chests.erase(pos);piston_tracker.retire(pos);auto old=meshes.find(pos);if(old!=meshes.end()){retire(old);meshes.erase(old);}resolved.insert(pos);resident_quality[pos]=mc::MeshQuality::full;++empty_skips;return;
        }
        if(textured){
            if(worker.core()>=0&&!worker.can_submit(pos)){dirty.insert(pos);return;}
            mc::FluidMaterialBridge fluids{&fluid_table,&vanilla_materials};
            auto snapshot=mc::capture_section_mesh(world,pos,lighting,fluid_bound?mc::FluidMaterialBridge::classify:nullptr,fluid_bound?&fluids:nullptr);
            // Only private full-detail mesh snapshots use stable weighted visuals.
            // Network, collision, selection, lighting and world state remain factual.
            if(vanilla_assets&&quality==mc::MeshQuality::full)vanilla_materials.apply_weighted_variants(snapshot);
            auto chest_entries=quality==mc::MeshQuality::full?chest_transitions.for_section(pos):std::vector<mc::ChestVisualInstance>{};
            if(!mc::mark_chest_snapshot(snapshot,chest_entries))chest_entries.clear();
            const auto gen=++generation;
            if(quality==mc::MeshQuality::full)piston_tracker.capture(snapshot,gen);
            if(worker.core()>=0){
                if(worker.submit(std::move(snapshot),gen,merge_factor(quality))){in_flight[pos]=gen;flight_quality[pos]=quality;
                    if(chest_entries.empty())flight_chests.erase(pos);else flight_chests[pos]=std::move(chest_entries);
                }
                else {piston_tracker.cancel(pos);dirty.insert(pos);}
            }else if(upload_compact(pos,mc::build_compact_mesh(snapshot,active_atlas(),48000,style,this,(vanilla_assets||online_unknown)?tile:nullptr,this,0,geometry,this,alpha,this,vanilla_assets?mc::FullVanillaMaterials::tint_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,vanilla_assets?mc::FullVanillaMaterials::uv_cb:nullptr,vanilla_assets?&vanilla_materials:nullptr,merge_factor(quality),biome_bound?&biome_tints:nullptr,biome_bound?mc::FullVanillaMaterials::biome_kind_cb:nullptr,biome_bound?&vanilla_materials:nullptr),quality)){publish_chests(pos,std::move(chest_entries));if(!piston_tracker.publish(pos,gen))piston_tracker.retire(pos);}else piston_tracker.cancel(pos);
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
        camera_offset={};spectator_camera={};
        for(auto row:in_flight){worker.cancel(row.first);}
        in_flight.clear();flight_quality.clear();resident_quality.clear();flight_chests.clear();resident_chests.clear();chest_transitions.clear();chest_ready=false;piston_tracker.clear();piston_active=false;piston_revision=piston_world_generation=UINT64_MAX;quality_center_valid=false;
        // Owner loop established queue completion before mutation.
        if(textured)textured_cache.clear();else for(auto& m:meshes)if(m.second.vbo)linearFree(m.second.vbo);
        meshes.clear();connectivity.clear();pvs_valid=false;last_pvs=0;pvs_result={};gpu_bytes=textured?textured_cache.mesh_bytes():0;dirty.clear();deferred.clear();resolved.clear();pending_retirement.clear();dirty_batch.clear();light_dirty.clear();workload.reset();retry_deferred=false;
    }
    void animate_fluid_tiles(uint64_t now){
        if(!textured||!vanilla_assets||!verified_gameplay_tables)return;
        const auto tick=now/50;bool failed=false;
        if(fluid_bound&&!fluid_animation_disabled&&(!local_override_active()||static_local_pack))
        for(unsigned i=0;i<4&&!failed;++i){
            mc::FluidAnimationFrame f;
            if(i<2){if(!fluid_animation.frame(i,tick,f))continue;}
            else{const auto kind=i==2?mc::FluidKind::water:mc::FluidKind::lava;f.tile=vanilla_materials.flow_tile(kind);if(!vanilla_materials.flow_frame(kind,tick,f.index,f.rgba))continue;}
            if(animation_last[i]==f.index)continue;
            const auto result=textured_cache.patch_animated_tile(active_atlas(),f.tile,f.rgba,1024,true);
            if(result==mc::TexturePatchStatus::ok)animation_last[i]=f.index;
            else if(result==mc::TexturePatchStatus::cache_failure)failed=true;
        }
        if(!failed&&!block_animations_disabled&&!local_override_active()){
            // Atlas pixels owned by worker stay immutable. Update only the
            // previously fenced texture tile and its replicated gutters; first
            // frame/alpha compatibility already validated by the catalog.
            struct Context{Scene* self;bool cache_failure=false;bool invalid=false;} ctx{this};
            block_animations.changed(tick,[](void* opaque,const mc::BlockAnimationFrame& f){
                auto& c=*static_cast<Context*>(opaque);auto& self=*c.self;
                const auto result=self.textured_cache.patch_animated_tile(self.active_atlas(),f.tile,f.rgba,1024,true);
                c.cache_failure=result==mc::TexturePatchStatus::cache_failure;c.invalid=result==mc::TexturePatchStatus::invalid;
                return result==mc::TexturePatchStatus::ok;
            },&ctx,4);
            if(ctx.invalid)block_animations_disabled=true;
            failed=ctx.cache_failure;
        }
        if(failed){
            // Texture cache coherence not established; never draw the failed
            // renderer. Rebuild immutable base atlas under the same owner fence.
            fluid_animation_disabled=true;block_animations_disabled=true;worker.stop();clear();textured_cache.release(fallback_program);textured=false;
            init_textured();if(textured)start_worker();
            for(const auto& row:world.sections())dirty.insert(row.first);
        }
    }
    void prepare_actor_visuals(const mc::ClientSession& session,const mc::ModRegistry& registry,mc::Vec3 origin,uint64_t now,
                               bool first_person,bool mining,float daylight){
        textured_actor_ids.clear();local_textured=false;viewmodel_ready=false;custom_textured_count=0;actor_leads=actor_pistons=0;actor_trim_seen=actor_trim_bound=0;
        if(!verified_gameplay_tables||!vanilla_assets||!actor_skins.models()||actor_disabled)return;
        const auto pistons=piston_tracker.drawable(world);
        auto frame=actor_presentation.build(session,registry,game,local_visual_types,item_icons.get(),actor_skins,player_skin_bindings,
                         local_uuid,local_uuid_known,origin,render_direction(),now,!spectator_camera.active()&&camera_offset.external(),first_person&&!spectator_camera.active(),mining,&armor_trim_catalog,&world_actor_art,vanilla_assets?&vanilla_materials:nullptr,
                         map_art.count()?mc::map_art_background:nullptr,map_art.count()?mc::map_art_decoration:nullptr,&map_art,&item_styles,nullptr,spectator_camera.entity,lighting,daylight,&pistons);
        textured_actor_ids=std::move(frame.ids);local_textured=frame.local;viewmodel_ready=frame.viewmodel_ready;custom_textured_count=frame.custom;actor_leads=frame.leads;actor_pistons=frame.pistons;for(auto p:frame.piston_failures)reject_piston_visual(p);actor_trim_seen=frame.trim_seen;actor_trim_bound=frame.trim_bound;
        if(textured_actor_ids.empty()&&!local_textured&&!viewmodel_ready&&!actor_leads&&!actor_pistons)return;
        auto& batch=frame.world;auto& hand=frame.hand;
        if(!actor_draw.usable()){
            if(!actor_draw.initialize(actor_skins.atlas(),4096+mc::ActorSkinCatalog::viewmodel_vertex_budget,true)){actor_disabled=true;textured_actor_ids.clear();local_textured=false;viewmodel_ready=false;actor_leads=actor_pistons=0;for(const auto& p:pistons)reject_piston_visual(p.pos);return;}
            uploaded_actor_atlas=actor_skins.revision();
        }
        if(!actor_draw.upload(batch,uploaded_actor_atlas==actor_skins.revision()?nullptr:&actor_skins.atlas(),true,viewmodel_ready?&hand.mesh:nullptr)){
            actor_draw.release(true,fallback_program);actor_disabled=true;textured_actor_ids.clear();local_textured=false;viewmodel_ready=false;actor_leads=actor_pistons=0;for(const auto& p:pistons)reject_piston_visual(p.pos);
        }else uploaded_actor_atlas=actor_skins.revision();
    }
    void prepare_banner_visuals(const mc::ClientSession& session,const mc::ModRegistry& registry,mc::Vec3 eye){
        if(!verified_gameplay_tables||!vanilla_assets||!banner_patterns.has_back()||banner_disabled){banner_ready=false;return;}
        const auto origin=mc::section_position(int32_t(std::floor(eye.x)),int32_t(std::floor(eye.y)),int32_t(std::floor(eye.z)));
        const auto revision=session.block_entities().revision(),world_generation=session.world_generation();
        if(revision==banner_revision&&world_generation==banner_world_generation&&!(origin<banner_origin)&&!(banner_origin<origin))return;
        banner_ready=false;banner_revision=revision;banner_world_generation=world_generation;banner_origin=origin;
        const double ox=double(origin.x)*16,oy=double(origin.y)*16,oz=double(origin.z)*16;
        std::array<mc::BannerVisual,16> visuals{};std::array<mc::BannerWorldInput,16> inputs{};size_t count=0;
        std::array<const mc::BlockEntity779*,16> nearest{};size_t selected=0;
        auto distance=[&](const mc::BlockEntity779& b){const double x=b.x-ox-8,y=b.y-oy-8,z=b.z-oz-8;return x*x+y*y+z*z;};
        for(const auto& row:session.block_entities().records()){
            const auto& be=row.second;const auto* type=visual_type(registry,"minecraft:block_entity_type",be.type);
            if(!type||std::string_view(type)!="minecraft:banner"||!be.tag_retained||be.tag.empty()||
                std::abs(be.x-ox)>32||std::abs(be.y-oy)>32||std::abs(be.z-oz)>32||!banner_dyes.dye(world.block(be.x,be.y,be.z)))continue;
            size_t at=0;while(at<selected&&distance(*nearest[at])<=distance(be))++at;
            if(at>=nearest.size())continue;
            if(selected<nearest.size())++selected;
            for(size_t j=selected-1;j>at;--j)nearest[j]=nearest[j-1];
            nearest[at]=&be;
        }
        for(size_t i=0;i<selected;++i){const auto& be=*nearest[i];
            const auto state=world.block(be.x,be.y,be.z);const auto* models=geometry(state,this);
            if(!models||!vanilla_materials.approximate_dynamic(state)||!mc::decode_banner_visual(be.tag.data(),be.tag.size(),visuals[count])||visuals[count].patterns.empty())continue;
            inputs[count]={state,&visuals[count],models,be.x-ox,be.y-oy,be.z-oz};++count;
        }
        if(!count)return;
        auto batch=mc::build_banner_world_batch(banner_patterns,banner_dyes,banner_cache,inputs.data(),count);
        if(!batch.rendered)return;
        if(!banner_draw.usable()&&!banner_draw.initialize(batch.atlas,192,true)){banner_disabled=true;return;}
        if(!banner_draw.upload(batch.mesh,&batch.atlas,true)){banner_draw.release(true,fallback_program);banner_disabled=true;return;}
        banner_ready=true;
    }
    void prepare_transparent_order(mc::Vec3 direction){
        if(!textured||visible.empty())return;
        // Previous frame's transparent draw sorted the visible sections far
        // to near. Repair nearest candidates first under the same queue
        // completion fence as actor/material uploads. A miss does not defer
        // geometry, and the original shared index pattern remains available.
        unsigned scanned=0,attempted=0;
        for(auto it=visible.rbegin();it!=visible.rend()&&scanned<128&&attempted<4;++it,++scanned){
            if(!nearby(*it,radius)||!textured_cache.needs_transparent_order(*it,direction))continue;
            ++attempted;textured_cache.order_transparent(*it,direction,true);
        }
        gpu_bytes=textured_cache.mesh_bytes();
    }
    template<class Overlay> void draw(const C3D_Mtx& proj,Overlay&& opaque_overlay){

        drawn_sections=drawn_vertices=draw_calls=0;
        const auto cam=camera();mc::SectionFrustum frustum;frustum.initialize(cam);
        visible.clear();
        for(const auto& kv:meshes)if(nearby(kv.first,radius)&&(!pvs_valid||std::binary_search(pvs_result.sections.begin(),pvs_result.sections.end(),kv.first))&&(textured?(mc::mesh_pass_visible(frustum,kv.first,kv.second.bounds[0])||mc::mesh_pass_visible(frustum,kv.first,kv.second.bounds[1])):frustum.visible(kv.first)))visible.push_back(kv.first);
        mc::sort_section_positions(visible,cam,false);
        if(textured){
            const auto d=render_direction();
            C3D_Mtx view,base;
            Mtx_LookAt(&view,FVec4_New(0,0,0,1),FVec4_New(d.x,d.y,d.z,1),FVec4_New(0,1,0,0),false);
            Mtx_Multiply(&base,&proj,&view);
            for(unsigned pass=0;pass<2;++pass){
                if(pass)opaque_overlay();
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
        opaque_overlay();
    }
};
struct StatusMenu {
    mc::ClientSession session;
    mc::LauncherConnectionDial dial;
    mc::LauncherJoinPreparation join_preparation;
    mc::ModRegistry live_registry;
    bool fixture_probe=false,online_probe=false,online_prepared=false,online_view=false,owner_vanilla=false,live_view=false,live_loaded=false,world_change=false;
    mc::OnlineJoin779* online_auth=nullptr;uint64_t online_epoch=0;
    uint64_t observed_world_generation=0,checked_registry_generation=UINT64_MAX;
    void* soc_mem=nullptr;
    u64 ready_since=0,pack_review_since=0;
    mc::State observed_phase=mc::State::idle;
    mc::Endpoint last_endpoint{};bool last_was_fixture=false,last_assumed_vanilla=false,has_last_endpoint=false;
    std::string note="No server status requested";
    StatusMenu()=default;
    ~StatusMenu(){shutdown();}
    void shutdown(){stop();join_preparation.shutdown();dial.shutdown();if(soc_mem){socExit();free(soc_mem);soc_mem=nullptr;}}
    void stop(){join_preparation.cancel();dial.cancel();session.close();fixture_probe=false;online_probe=false;online_epoch=0;pack_review_since=0;}
    bool active()const{return join_preparation.pending()||dial.pending()||session.active();}
    void stop_to_demo(Scene& scene){stop();scene.lighting=nullptr;scene.dimension_known=false;if(live_view||online_prepared){live_view=false;online_prepared=false;online_view=false;owner_vanilla=false;live_loaded=false;world_change=true;scene.reset_demo();}}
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
    void request_endpoint(Scene& scene,const mc::Endpoint& ep,bool want_fixture,bool assumed_vanilla=false,bool native_notices=false,const mc::ClientPreferences779& preferences={},bool fabric_preparation_only=false){
        if(fabric_preparation_only){note="Native Fabric compatibility is not qualified for this profile. Choose Vanilla or complete setup.";return;}
        stop_to_demo(scene);fixture_probe=want_fixture;
        last_endpoint=ep;last_was_fixture=want_fixture;last_assumed_vanilla=!want_fixture&&assumed_vanilla;has_last_endpoint=true;observed_phase=mc::State::idle;
        if(!init())return;
        if(!session.set_client_preferences(want_fixture?mc::ClientPreferences779{}:preferences)){note="Invalid online preferences";stop();return;}
        if(!session.set_native_server_notices(!want_fixture&&native_notices)){note="Cannot configure native notices before connection";stop();return;}
        mc::AuthProfile profile{};online_probe=!want_fixture&&online_auth&&online_auth->online_profile(profile,online_epoch);
        if(!dial.start(ep,mc::LauncherDialPhase::status)){note="Previous connection ending or dial unavailable";stop();return;}
        ready_since=monotonic_ms();note="Resolving selected server";
    }
    void reconnect(Scene& scene,bool native_notices=false,const mc::ClientPreferences779& preferences={},bool fabric_preparation_only=false){
        if(!has_last_endpoint){note="No previous server selected";return;}
        const auto endpoint=last_endpoint;const bool fixture=last_was_fixture;
        request_endpoint(scene,endpoint,fixture,last_assumed_vanilla,native_notices,preferences,fabric_preparation_only); // fresh status and verification, never reuse prior authorization
    }
    void sync_scene_metadata(Scene& scene){
        const auto phase=session.state();if(phase!=observed_phase){observed_phase=phase;ready_since=monotonic_ms();}
        const auto generation=session.world_generation();
        if(generation!=observed_world_generation){observed_world_generation=generation;live_loaded=false;world_change=true;}
        scene.dimension_known=session.dimension_joined();if(scene.dimension_known){scene.dimension_min=session.min_section_y();scene.dimension_max=session.max_section_y_exclusive();}
        scene.lighting=live_view?&session.lighting():nullptr;
        if(owner_vanilla&&live_registry.generation()!=checked_registry_generation){checked_registry_generation=live_registry.generation();if(!scene.observed_mapping_compatible(live_registry)){note="Server registry contradicts Vanilla mapping";stop();}}
    }
    bool joined_play()const{return live_view&&session.active()&&session.state()==mc::State::play&&session.dimension_joined();}
    bool established_pump()const{return live_view&&session.active()&&(session.state()==mc::State::login||session.state()==mc::State::config||session.state()==mc::State::play);}
    bool pump_live_cpu(Scene& scene){
        mc::ServerTransferOffer offered;
        if(session.pending_transfer(offered)||!established_pump())return false;
        const bool ok=session.pump();sync_scene_metadata(scene);scene.flush_dirty_batch();
        if(session.pending_transfer(offered)){note="Server transfer requires review";return false;} // only CPU world/registry callbacks, no GPU retirement
        if(!ok||session.state()==mc::State::failed||session.state()==mc::State::closed){if(note!="Server registry contradicts Vanilla mapping")note=(session.required_pack_unsupported()?"Required pack refused; ":"Network: ")+mc::ui_safe_multiline(session.error(),1024);stop();return false;}
        return joined_play();
    }
    bool prepare_online_scene(Scene& scene,mc::LauncherJoinMaterialPlan& plan){
        owner_vanilla=last_assumed_vanilla;
        scene.clear();scene.world=mc::World{24u*1024u*1024u,16384};scene.game.reset();live_registry.clear();checked_registry_generation=UINT64_MAX;
        if(!scene.prepare_online_materials(owner_vanilla,&plan)){note=scene.texture_status.empty()?"Game resources missing":scene.texture_status;scene.reset_demo();stop();owner_vanilla=false;return false;}
        online_prepared=true;scene.fixed_radius=scene.radius=4;scene.lod_enabled=false;
        session.section_changed=[&scene](mc::SectionPos pos){scene.queue_section(pos);};
        session.block_changed=[&scene](int32_t x,int32_t y,int32_t z){scene.queue_block(x,y,z);};
        session.light_changed=[&scene](mc::SectionPos p){scene.queue_light(p);};
        session.set_pack_review(true);return true;
    }
    bool finish_online_dial(Scene& scene,mc::LauncherDialResult& result){
        mc::AuthProfile profile{};uint64_t epoch=0;
        if(!online_prepared||!online_auth||!online_auth->online_profile(profile,epoch)||epoch!=online_epoch){note="Account session changed or game preparation unavailable; reconnect explicitly";stop_to_demo(scene);return false;}
        if(!session.status_protocol_matches()){note="No matching supported Java adapter";stop_to_demo(scene);return false;}
        if(!session.begin_online_preconnected(last_endpoint,*result.job,result.generation,*online_auth,scene.world,scene.game,live_registry,true)){
            note="Online login could not start: "+mc::ui_safe_multiline(session.error(),1024);stop_to_demo(scene);return false;}
        if(scene.emission_bound)session.block_emission=[&scene](mc::BlockState state,uint8_t& value){return scene.emission_bound&&scene.emission_table.emission(state,value);};
        online_prepared=false;live_view=online_view=true;live_loaded=false;world_change=true;observed_world_generation=session.world_generation();ready_since=monotonic_ms();note="Authorizing selected Java server";return true;
    }
    void pump(Scene& scene){
        dial.reap();join_preparation.reap();
        mc::ServerTransferOffer offered;
        if(session.pending_transfer(offered)){note="Server transfer requires review";return;}
        if(join_preparation.pending()){
            const auto now=monotonic_ms();
            if(now>=ready_since&&now-ready_since>180000){note="Game data preparation timed out";stop_to_demo(scene);return;}
            auto plan=join_preparation.take();if(!plan)return;
            if(!plan->ok){note=plan->error.empty()?"Game data preparation failed":plan->error;stop_to_demo(scene);return;}
            mc::AuthProfile profile{};uint64_t epoch=0;
            if(!online_auth||!online_auth->online_profile(profile,epoch)||epoch!=online_epoch||!session.status_protocol_matches()){note="Account or server status changed; reconnect explicitly";stop_to_demo(scene);return;}
            // Receipt and ordered pack validation completed on the read-only
            // worker. Only the render owner mutates the scene/GPU, and the
            // actual login socket is opened AFTER this final admission.
            if(!prepare_online_scene(scene,*plan))return;
            if(!dial.start(last_endpoint,mc::LauncherDialPhase::online)){note="Online dial unavailable";stop_to_demo(scene);return;}
            ready_since=monotonic_ms();note="Connecting to Java server";return;
        }
        if(dial.pending()){
            const auto now=monotonic_ms();
            if(now>=ready_since&&now-ready_since>8000){note="Connection dial timed out";stop_to_demo(scene);return;}
            mc::LauncherDialResult result;
            if(!dial.take(result))return;
            if(!result.job||!result.job->ready()){
                note="Connect failed: "+(result.job?mc::ui_safe_multiline(result.job->error(),1024):std::string("dial unavailable"));stop_to_demo(scene);return;
            }
            if(result.phase==mc::LauncherDialPhase::status){
                if(!session.begin_status_preconnected(last_endpoint,*result.job,result.generation,false)){
                    note="Status connection failed: "+mc::ui_safe_multiline(session.error(),1024);stop_to_demo(scene);return;
                }
                ready_since=monotonic_ms();observed_phase=session.state();note=fixture_probe?"Checking private synthetic fixture":online_probe?"Checking selected Java server":"Fetching status (ZL sign in for play)";
            }else if(result.phase==mc::LauncherDialPhase::online)finish_online_dial(scene,result);
            else {note="Unmatched connection result";stop_to_demo(scene);}
            return;
        }
        if(!session.active()){if(live_view){stop_to_demo(scene);}return;}
        if(session.state()!=observed_phase){observed_phase=session.state();ready_since=monotonic_ms();}
        const auto now=monotonic_ms();
        mc::PendingConductOffer conduct;
        const bool reviewing_conduct=session.pending_conduct(conduct);
        if(!session.pending_packs().empty()||reviewing_conduct){
            if(!pack_review_since)pack_review_since=now;
        }else if(pack_review_since){pack_review_since=0;ready_since=now;}
        if(session.pending_packs().empty()&&!reviewing_conduct&&!joined_play()&&now>=ready_since&&now-ready_since>(online_view?30000u:8000u)){note="Status/configuration timed out";stop_to_demo(scene);return;}
        const bool ok=session.pump();sync_scene_metadata(scene);scene.flush_dirty_batch();
        if(session.pending_transfer(offered)){note="Server transfer requires review";return;}
        if(session.state()==mc::State::status_done){
            if(fixture_probe){
                fixture_probe=false;
                if(!session.verified_fixture()){note="Refused: not the controlled synthetic fixture";stop();return;}
                scene.clear();scene.world=mc::World{24u*1024u*1024u,16384};scene.game.reset();live_registry.clear();
                session.section_changed=[&scene](mc::SectionPos pos){scene.queue_section(pos);};
                session.block_changed=[&scene](int32_t x,int32_t y,int32_t z){scene.queue_block(x,y,z);};
                session.light_changed=[&scene](mc::SectionPos p){scene.queue_light(p);};
                session.set_pack_review(true);
                if(!session.begin_fixture(scene.world,scene.game,live_registry)){note="Fixture connection failed: "+mc::ui_safe_multiline(session.error(),1024);stop();scene.reset_demo();return;}
                live_view=true;live_loaded=false;world_change=true;observed_world_generation=session.world_generation();ready_since=monotonic_ms();note="Synthetic fixture login/configuration";
            }else if(online_probe){
                online_probe=false;mc::AuthProfile profile{};uint64_t epoch=0;
                if(!online_auth||!online_auth->online_profile(profile,epoch)||epoch!=online_epoch){note="Account session changed; reconnect explicitly";stop();return;}
                if(!session.status_protocol_matches()){note="No matching supported Java adapter";stop();return;}
                // Prepare the native material scene before creating the
                // second TCP socket; a real server may close a connection
                // whose login handshake waits for lengthy SD verification.
                // Keep the verified status identity, then dial asynchronously.
                if(!join_preparation.start(last_assumed_vanilla,mc::version_install_path("26.4.1"),"sdmc:/voxellink-assets",
                    scene.instance_package_root,scene.instance_projection_parent,scene.instance_texture_paths,scene.instance_texture_names)){
                    note="Game data preparation worker unavailable";stop_to_demo(scene);return;
                }
                ready_since=monotonic_ms();note="Preparing verified game data";
            }else{note="Status received; ZL sign in for online play";stop();}
        }else if(joined_play()){note=online_view?(scene.texture_status.empty()?"Connected":scene.texture_status):"Synthetic fixture, not real multiplayer";}
        else if(!ok||session.state()==mc::State::failed||session.state()==mc::State::closed){
            if(note!="Server registry contradicts Vanilla mapping")
                note=(session.required_pack_unsupported()?"Required pack refused; ":"Network: ")+mc::ui_safe_multiline(session.error(),1024);
            stop_to_demo(scene);
        }
    }
};

}
int main(){
    char startup_label[48];std::snprintf(startup_label,sizeof startup_label,"v%lu launcher startup",(unsigned long)mc::application_revision);
    startup_stage(startup_label,true);
    gfxInitDefault();gfxSet3D(false);gfxSetWide(false);PrintConsole* bottom=consoleInit(GFX_BOTTOM,nullptr);startup_stage("graphics and console initialized");
    bool n3ds=false;const Result hardware_result=APT_CheckNew3DS(&n3ds);if(R_FAILED(hardware_result)){startup_error("APT hardware query failed");gfxExit();return 1;}
    if(!n3ds){startup_stage("unsupported hardware");puts("New Nintendo 3DS required. START to exit.");while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}gfxExit();return 0;}
    const u32 app_memory=osGetMemRegionSize(MEMREGION_APPLICATION);
    if(app_memory!=178u*1024u*1024u){startup_stage("insufficient application memory mode");puts("178 MiB N3DS application mode required.\nSTART to exit.");while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}gfxExit();return 0;}
    osSetSpeedupEnable(true);startup_stage("New3DS application memory admitted");
    static mc::LauncherRecovery recovery("sdmc:/voxellink-recovery");
    const auto previous_session=recovery.begin(mc::application_revision);
    constexpr const char* maintenance_path="sdmc:/voxellink-maintenance.log";
    mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::startup,mc::application_revision);
    if(previous_session==mc::PreviousSession::interrupted)
        mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::previous_interrupted);

    if(auto*f=std::fopen("sdmc:/voxellink-m9-v26-memory-start.csv","a+")){std::fprintf(f,"region_bytes,heap_reserved,linear_reserved,linear_free\n%lu,%lu,%lu,%lu\n",(unsigned long)app_memory,(unsigned long)envGetHeapSize(),(unsigned long)envGetLinearHeapSize(),(unsigned long)linearSpaceFree());std::fclose(f);}
    puts("VoxelLink3DS\nPreparing local world...");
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
    static Scene scene;scene.fallback_program=&program;startup_stage("initial physically qualified aligned16 renderer");scene.init_textured();startup_stage(scene.textured?"textured atlas ready":"flat fallback selected");if(scene.textured){scene.start_worker();startup_stage(scene.worker.core()>=0?"preferred async worker ready":"synchronous worker fallback");}scene.demo();startup_stage("demo world ready");static StatusMenu status;mc::GameplayControls controls;uint64_t last_mining_tags=UINT64_MAX;bool last_mining_survival=false,last_mining_modifiers=false,mining_policy_valid=false;std::unique_ptr<mc::MinecraftAuthTransport> auth_provider;std::unique_ptr<mc::AuthWorker> auth_worker;Thread auth_thread=nullptr;bool auth_curl=false,auth_ps=false;mc::AuthLocalClock auth_clock;mc::AuthPrivateScreen private_screen;bool auth_open=false,profiles_open=false,inspect_open=false,dead_modal=false;std::string inspect_text;static mc::DeathNoticeUi death_notice;static mc::BannerTile inspect_banner{};bool inspect_banner_ready=false;
    mc::ServerProfiles server_profiles;mc::ServerProfileEditor profile_editor;bool profiles_writable=true;uint64_t chat_connection=0,chat_world=0,rename_connection=0,rename_world=0;int32_t rename_window=-1,rename_state=-1;static mc::SessionMenu session_menu;static mc::PackReviewMenu pack_menu;static std::string pack_menu_text;mc::LocalSettings local_settings;
    constexpr const char* active_instance_path="sdmc:/voxellink-active-instance";
    constexpr const char* instance_names_path="sdmc:/voxellink-instance-names";
    unsigned active_instance=0;mc::load_active_instance(active_instance_path,active_instance);
    static mc::InstanceNames legacy_names=mc::default_instance_names();bool missing_names=false;
    const bool names_writable=mc::load_instance_names(instance_names_path,legacy_names,missing_names)||missing_names;
    static mc::InstanceRegistry instance_registry;
    const bool registry_ready=names_writable&&instance_registry.load(legacy_names,active_instance);
    if(registry_ready)active_instance=instance_registry.active();
    auto instance_settings=[&](unsigned i){return registry_ready?instance_registry.settings_path(i):mc::instance_settings_path(i);};
    auto instance_servers=[&](unsigned i){return registry_ready?instance_registry.servers_path(i):mc::instance_servers_path(i);};
    auto instance_packages=[&](unsigned i){return registry_ready?instance_registry.packages_path(i):mc::instance_package_path(i);};
    bool package_recovery_ok=mc::recover_store_transaction(instance_packages(active_instance));
    auto instance_sandbox=[&](unsigned i){return registry_ready?instance_registry.sandbox_path(i):mc::sandbox_path(i);};
    auto inspect_obsolete_catalogs=[&](){
        std::vector<std::string> parents;
        const bool known=registry_ready&&instance_registry.catalog_projection_parents(parents);
        return mc::inspect_obsolete_native_catalogs(mc::version_install_path("26.4.1"),parents,known);
    };
    std::string settings_path=instance_settings(active_instance);
    std::string server_path=instance_servers(active_instance);
    if(mc::load_local_settings(settings_path,local_settings))session_menu.set_settings(local_settings);
    auto sync_texture_selection=[&](){
        auto names=package_recovery_ok?mc::effective_resource_packs(session_menu.settings()):std::vector<std::string>{};
        scene.instance_texture_paths.clear();const auto packages=instance_packages(active_instance);scene.instance_package_root=packages;scene.instance_texture_names=names;
        for(const auto& pack:names)scene.instance_texture_paths.push_back(packages+"/"+pack);
        scene.instance_texture_path=scene.instance_texture_paths.empty()?std::string{}:scene.instance_texture_paths.back();
        scene.instance_projection_parent=packages+"/derived-visuals";
    };
    sync_texture_selection();
    mc::NativeCueAudio cue_audio;
    cue_audio.set_volume(session_menu.volume());
    startup_stage("initializing stock NDSP");
    const bool cue_ready=cue_audio.start();
    static mc::OfficialAudio official_audio;
    unsigned official_audio_count=official_audio.load("sdmc:/voxellink-downloads");
    double mod_fps=0;
    mc::NativeScript native_script;mc::ScriptView script_view;bool script_failed=false;
    auto reload_script=[&](){
        native_script.clear();script_view={};script_failed=false;
        if(!session_menu.settings().mods.has(mc::NativeMod::local_script))return true;
        std::ifstream in(instance_packages(active_instance)+"/native.lua",std::ios::binary);
        if(!in||!native_script.load(in)){script_failed=true;return false;}
        return true;
    };
    reload_script();
    startup_stage(cue_ready?"stock NDSP ready":"stock NDSP unavailable; continuing muted");
    uint64_t ui_generation=0;std::string previous_menu;
    constexpr const char* auth_ca="sdmc:/voxellink-auth-ca.pem";
    auto init_auth=[&](int64_t wall){
        if(auth_worker)return true;
        if(!status.init()){startup_stage("network initialization failed");status.note="Network unavailable";return false;}
        if(!mc::ensure_reviewed_ca_bundle(auth_ca)){startup_stage("certificate bundle installation or verification failed");status.note="Login certificate installation failed";return false;}
        startup_stage("network and login certificates ready");
        if(!auth_ps){auth_ps=R_SUCCEEDED(psInit());if(!auth_ps){status.note="Secure random service unavailable";return false;}}
        if(!auth_curl){auth_curl=curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;if(!auth_curl){status.note="TLS transport initialization failed";return false;}}
        auth_provider.reset(new(std::nothrow) mc::MinecraftAuthTransport(auth_ca,true,wall));if(!auth_provider){status.note="Account provider memory unavailable";return false;}
        auth_worker.reset(new(std::nothrow) mc::AuthWorker(*auth_provider));if(!auth_worker){auth_provider.reset();status.note="Account worker memory unavailable";return false;}
        mc::AuthConfig config{};std::memcpy(config.client_id.data(),VOXELLINK_MS_CLIENT_ID,sizeof(VOXELLINK_MS_CLIENT_ID));config.allow_refresh=true;config.goal=mc::AuthGoal::gameplay;
        auth_worker->configure(config,true,true);auth_thread=threadCreate(auth_worker_entry,auth_worker.get(),64*1024,0x32,0,false);
        if(!auth_thread){auth_worker.reset();auth_provider.reset();status.note="Account worker startup failed";return false;}
        status.online_auth=auth_worker.get();return true;
    };
    auto restore_selected_account=[&](int minutes){
        const auto mono=svcGetSystemTick()/SYSCLOCK_ARM11;
        const auto wall=mc::auth_raw_rtc_seconds();const auto ms=osGetTime();
        return auth_clock.set_offset_minutes(minutes,true)&&auth_clock.confirm(wall,ms,mono,true)&&
            mc::auth_native_utc_confirm(minutes,true)&&init_auth(auth_clock.view(wall,ms,mono).unix_seconds)&&
            auth_worker->submit(mc::AuthPanelAction::sign_in,true);
    };
    int saved_minutes=0;
    if(mc::account::probe(saved_minutes))
        startup_stage(restore_selected_account(saved_minutes)?"account renewal queued":"account renewal unavailable");
    auto refresh_session_menu=[&](){
        if(!profiles_open)return;
        auto account=auth_worker?auth_worker->snapshot():mc::AuthSnapshot{};
        session_menu.set_account_status(account.status==mc::AuthStatus::ready?mc::MenuAccountStatus::ready:account.busy?mc::MenuAccountStatus::authorizing:mc::MenuAccountStatus::not_signed_in);
        if(!status.active()){
            if(ui_generation&&session_menu.phase()!=mc::MenuSessionPhase::idle&&session_menu.phase()!=mc::MenuSessionPhase::error)
                session_menu.update(ui_generation,mc::MenuSessionPhase::idle,status.note);
            return;
        }
        if(session_menu.phase()==mc::MenuSessionPhase::idle||session_menu.phase()==mc::MenuSessionPhase::error)
            session_menu.begin(++ui_generation);
        auto phase=mc::MenuSessionPhase::status;size_t columns=0,expected=0;
        if(status.live_view){
            phase=mc::MenuSessionPhase::loading;
            if(status.joined_play()&&scene.game.ready()&&status.live_loaded)
                phase=scene.game.dead()?mc::MenuSessionPhase::death:mc::MenuSessionPhase::play;
            if(status.session.dimension_joined()){
                const auto center=scene.center();const auto coverage=status.session.stream_coverage(center.x,center.z,4);
                columns=coverage.loaded_columns;expected=coverage.expected_columns;
            }
        }
        session_menu.update(ui_generation,phase,status.note,columns,expected);
    };

    unsigned received_sounds=0,played_sounds=0,local_cues=0,peak_sound_voices=0;
    static mc::SoundOwnerGate sound_gate;
    mc::TouchKeyboard keyboard;
    auto sync_sound=[&](){
        const bool live=status.live_view&&status.session.active()&&status.session.state()==mc::State::play&&scene.game.ready()&&!status.world_change;
        const bool paused=!cue_ready||!session_menu.volume()||auth_open||profiles_open||inspect_open||dead_modal||scene.game.dead()||keyboard.state()==mc::KeyboardState::editing;
        cue_audio.silence_voices(sound_gate.sync(status.session.world_generation(),live,paused));
    };
    auto play_local=[&](mc::AudioCue cue){
        float gain=1.f,pitch=1.f;
        const auto* effect=cue==mc::AudioCue::select?(session_menu.settings().mods.official_audio()?official_audio.find_weighted("minecraft:ui.button.click",monotonic_ms(),gain,pitch):official_audio.find_override("minecraft:ui.button.click")):nullptr;
        if(cue_ready&&(effect?cue_audio.play_effect(*effect,std::clamp(gain,0.f,1.f),0,0.f,std::clamp(pitch,.5f,2.f)):cue_audio.play(cue))){++local_cues;return true;}return false;};
    struct SoundPositionContext { Scene* scene;StatusMenu* status; } sound_positions{&scene,&status};
    auto entity_position=[](uint32_t id,std::array<double,3>& xyz,void* context){auto& c=*static_cast<SoundPositionContext*>(context);const auto& m=c.status->session.world_metadata();
        if(m.local_entity_known&&id==uint32_t(m.local_entity_id)){const auto& p=c.scene->game.player().position;xyz={p.x,p.y,p.z};return true;}
        for(const auto& e:c.scene->game.entities())if(e.id>=0&&uint32_t(e.id)==id){xyz={e.position.x,e.position.y,e.position.z};return true;}
        return false;};
    status.session.sound_event=[&](const mc::SoundEvent779& e){++received_sounds;sync_sound();if(!sound_gate.allows_server()||(!e.inline_name&&!scene.sound_bound))return;const auto& player=scene.game.player();const auto& p=player.position;mc::RoutedCue routed;
        if(scene.sound_registry.route(e,{p.x,p.y,p.z},entity_position,&sound_positions,routed,player.yaw)){
            float sample_gain=1.f,sample_pitch=1.f;
            const auto* effect=session_menu.settings().mods.official_audio()?official_audio.find_weighted(routed.name,uint64_t(e.seed),sample_gain,sample_pitch):official_audio.find_override(routed.name);
            routed.gain=std::clamp(routed.gain*sample_gain,0.f,1.f);routed.pitch=std::clamp(routed.pitch*sample_pitch,.5f,2.f);
            if(!effect&&!routed.neutral_available)return;
            const int voice=cue_audio.free_server_voice();
            if(voice>=1&&(effect?cue_audio.play_effect(*effect,routed.gain,unsigned(voice),routed.pan,routed.pitch):cue_audio.play(routed.cue,routed.gain,unsigned(voice),routed.pan,routed.pitch))){
                ++played_sounds;peak_sound_voices=std::max(peak_sound_voices,cue_audio.active_server_voices());sound_gate.server_played(std::move(routed),unsigned(voice));
            }
        }};
    status.session.stop_sound=[&](const mc::StopSound779& e){sync_sound();cue_audio.silence_voices(sound_gate.stop(e));};
    status.session.block_event=[](const mc::BlockEvent779& e){scene.record_chest_event(e,monotonic_ms());};
    static mc::ParticleVisuals particles;
    mc::ParticleVisuals::SpriteLookup particle_sprite=[](uint32_t type,double age,uint16_t& tile,const void* context){return static_cast<const Scene*>(context)->particle_sprites.frame(type,age,tile);};
    status.session.particle_event=[&](const mc::ParticleEvent779& event){
        if(!status.live_view||!scene.verified_gameplay_tables)return;
        mc::ModTexturePixels debris_pixels{};bool known=false;const auto& o=event.options;
        if(o.block_state_known&&scene.vanilla_assets&&scene.vanilla_materials.has_asset(o.block_state)&&!scene.vanilla_materials.invisible_model(o.block_state)){
            auto& materials=scene.vanilla_materials;const auto& atlas=materials.atlas();auto tile=mc::FullVanillaMaterials::tile_cb(o.block_state,1,1,&materials);
            if(!tile)if(const auto* model=mc::FullVanillaMaterials::geometry_cb(o.block_state,&materials))for(const auto& part:*model){for(unsigned face:{3u,1u,5u,0u,2u,4u})if(part.faces[face].tile){tile=part.faces[face].tile;break;}if(tile)break;}
            // VFT holds actual visible face tiles, not a model's separate
            // particle texture property. Use a known face as representative
            // textured debris, never the diagnostic unknown material.
            mc::AtlasRect rect{};if(tile&&atlas.find(tile,rect)&&rect.size==16){for(unsigned y=0;y<16;++y)std::copy_n(atlas.pixels().data()+((rect.y+y)*atlas.side()+rect.x)*4,64,debris_pixels.data()+y*64);known=true;}
        }else if(o.item_known&&scene.item_icons){mc::ItemIconKind kind{};known=mc::lookup_observed_item_style779(scene.item_styles,status.live_registry,*scene.item_icons,o.item,debris_pixels,kind)||scene.item_icons->lookup_static(o.item.item,debris_pixels,kind);}
        uint32_t color=0;uint64_t r=0,g=0,b=0,a=0;
        if(known)for(unsigned i=0;i<debris_pixels.size();i+=4){r+=uint64_t(debris_pixels[i])*debris_pixels[i+3];g+=uint64_t(debris_pixels[i+1])*debris_pixels[i+3];b+=uint64_t(debris_pixels[i+2])*debris_pixels[i+3];a+=debris_pixels[i+3];}
        if(a)color=(uint32_t(r/a)<<24)|(uint32_t(g/a)<<16)|(uint32_t(b/a)<<8)|255;
        auto sample=[](const mc::ParticleOptions779&,uint32_t& out,void* context){out=*static_cast<uint32_t*>(context);return out!=0;};
        const auto now=monotonic_ms();uint16_t tile=UINT16_MAX;
        if(a&&!scene.particle_disabled)scene.particle_debris.bind(scene.particle_atlas,debris_pixels,now,tile);
        particles.add(event,scene.game.player().position,now,sample,&color,particle_sprite,&scene,tile,scene.particle_debris.generation());
    };
    EntityBatch entity_batch,sign_batch,sky_batch,weather_batch,text_display_batch;GameOverlay game_overlay;
    mc::AtmosphereClock atmosphere_clock;
    static mc::NameGlyphs name_font{};const auto* console_font=consoleGetDefault();
    const bool names_ready=console_font&&mc::name_glyphs_from_bitmap(console_font->font.gfx,console_font->font.numChars,
                                                                  console_font->font.asciiOffset,name_font);
    mc::ControlResult last_control;u64 last_mining_report=0,damage_until=0;float last_health=-1;
    unsigned last_blocker=UINT32_MAX;bool prior_mining=false;static std::array<mc::DemoEntity,mc::demo_entity_max> demo_entities{};static std::array<mc::EntityModelInput,mc::Gameplay::max_entities> entity_inputs{};static std::array<mc::EntityPart,mc::Gameplay::max_entities> entity_parts{};mc::EntityModelStats entity_stats{};
    u64 last=monotonic_ms(),stats_start=last;unsigned frames=0;int slot=0;
    static mc::Launcher launcher;
    auto refresh_instances=[&](){mc::sync_launcher_instances(launcher,registry_ready?&instance_registry:nullptr,active_instance,legacy_names);};
    refresh_instances();
    auto refresh_storage=[&](){mc::sync_launcher_storage(launcher,"sdmc:/");};
    refresh_storage();
    if(!package_recovery_ok)launcher.notice="Interrupted package recovery unavailable; packs paused";
    launcher.active_account=mc::account::selected_slot();
    launcher.account_selected=launcher.active_account;
    launcher.account_present=mc::account::list_slots();launcher.account_labels=mc::account::slot_labels();
    constexpr const char* version_catalog_path="sdmc:/voxellink-version-manifest.json";
    mc::load_version_catalog(version_catalog_path,launcher.versions);
    if(launcher.versions.empty()){
        launcher.versions.push_back({"26.4.1",mc::official_resources[0].url,mc::official_resources[0].sha1,"",mc::VersionKind::release,779});
        launcher.versions.push_back({"26.4","https://piston-meta.mojang.com/v1/packages/f0190f5f04fb8e549dbb7daff8a58763d07aba77/26.4.json","f0190f5f04fb8e549dbb7daff8a58763d07aba77","2026-12-08T09:55:40+00:00",mc::VersionKind::release,778});
    }
    mc::RuntimeAssetSelection displayed_assets;
    auto display_runtime_assets=[&](){mc::sync_launcher_runtime_view(launcher,displayed_assets);};
    display_runtime_assets();
    auto refresh_installed_versions=[&](){mc::refresh_launcher_installed_versions(launcher);};
    refresh_installed_versions();
    launcher.source_cache_bytes=mc::native_source_cache_bytes("sdmc:/voxellink-downloads");
    launcher.obsolete_catalogs=inspect_obsolete_catalogs();
    launcher.interrupted_previous_session=previous_session==mc::PreviousSession::interrupted;
    if(mc::account::selection_needs_confirmation())launcher.notice="Choose a saved account to recover selection";
    launcher.controls=session_menu.settings();launcher.pack_stack=mc::effective_resource_packs(session_menu.settings());
    launcher.selected_texture=session_menu.settings().resource_pack;
    bool missing_servers=false;
    bool launcher_writable=launcher.servers.load_local(server_path,missing_servers)||missing_servers;
    if(!launcher_writable)launcher.notice="Cannot read server list - SD saves disabled";
    else if(previous_session==mc::PreviousSession::interrupted&&launcher.notice.empty())
        launcher.notice="Previous session interrupted; verify or repair resources if needed";
    bool launcher_open=true,paint_landscape=true,launcher_dirty=true;
    static mc::NativeCatalogProbe catalog_probe;
    catalog_probe.done=false;launcher.catalog_checking=true;
    Thread catalog_thread=threadCreate([](void* context){static_cast<mc::NativeCatalogProbe*>(context)->run("sdmc:/voxellink-versions/26.4.1","sdmc:/voxellink-assets");},&catalog_probe,128*1024,0x33,0,false);
    if(!catalog_thread){
        // Rare worker allocation failure: do not advertise a false absence
        // or silently bypass verification. Retain the proven synchronous path.
        displayed_assets=Scene::verified_assets();display_runtime_assets();refresh_installed_versions();launcher.catalog_checking=false;catalog_probe.done=true;
    }
    static mc::NativeInstallJob install_job;
    auto& resource_progress=install_job.progress;
    Thread resource_thread=nullptr;
    static mc::LauncherSoundLibraryJob sound_job;Thread sound_thread=nullptr;u64 last_sound_preload=0;
    static mc::LauncherVersionJob version_job;Thread version_thread=nullptr;
    static mc::LauncherFabricAuditJob fabric_audit_job;Thread fabric_audit_thread=nullptr;
    auto active_instance_generation=[&](){return registry_ready?instance_registry.entries()[active_instance].generation:uint64_t(0);};
    static mc::LauncherUpdateJob update_job;Thread update_thread=nullptr;
    static mc::LauncherMaintenanceJob instance_job;Thread instance_thread=nullptr;
    bool resume_after_certificate_repair=false;int repair_clock_offset=0;
    static mc::LauncherLocalPackJob projection_job;Thread projection_thread=nullptr;

    static mc::LauncherBrowserProbeJob browser_job;Thread browser_thread=nullptr;
    struct SkinJob {mc::PlayerSkinRequest request;mc::PlayerSkinPixels pixels;std::string key;
        uint64_t generation=0,world=0;unsigned slot=0;mc::SkinFetch result=mc::SkinFetch::failed;
        std::atomic<bool> cancel{false},done{false};};
    static SkinJob skin_job;Thread skin_thread=nullptr;
    std::set<std::string> failed_skins;uint64_t skin_generation=UINT64_MAX,skin_check_at=0;
    static mc::LauncherServerPackJob server_pack_job;
    Thread server_pack_thread=nullptr;
    std::vector<mc::ServerPackLayer> server_pack_layers;
    static mc::LauncherServerModelJob server_model_job;
    static mc::ServerModelOwnerSession server_model_owner;
    static mc::ServerModelOfflineReview server_model_review;
    static mc::LauncherServerModelJob offline_model_job;
    Thread server_model_thread=nullptr,offline_model_thread=nullptr;
    static mc::PackTicket server_model_pending{};
    // Only the already owner-approved/cache-verified archive identity enters
    // this worker. Config-only, no full projection during a live join.
    auto start_server_model=[&](const mc::PackTicket& ticket,const std::string& sha256){
        if(server_model_thread||!server_pack_layers.empty()||!status.live_view||!status.session.active()||
           status.session.state()!=mc::State::config||scene.dimension_known||!scene.world.sections().empty()||
           !scene.active_visual.generation||scene.active_visual.base_asset_root!=scene.asset_root||
           scene.local_override_active()||!scene.local_item_overlay.empty())return false;
        const auto names=mc::effective_resource_packs(session_menu.settings());
        const auto generation=status.session.connection_generation();
        if(!server_model_owner.initialized()&&!server_model_owner.begin(generation,scene.active_visual,scene.active_visual_direct_base,names,true,true,true))return false;
        const auto& states=status.session.pack_states();
        auto it=std::find_if(states.begin(),states.end(),[&](const auto& state){return mc::same_server_model_ticket(ticket,state.ticket);});
        if(it==states.end()||!server_model_owner.current(states,generation)||names!=server_model_owner.local_names||
           !server_model_owner.propose(*it,sha256,states,server_model_job.server)){if(server_model_owner.active.empty())server_model_owner.clear();return false;}
        auto& job=server_model_job;job.instance=active_instance;job.session_generation=generation;job.package_root=instance_packages(active_instance);
        job.version_root=mc::version_install_path("26.4.1");job.projection_parent=job.package_root+"/derived-visuals";
        job.server_cache_root="sdmc:/voxellink-server-packs";job.jar="sdmc:/voxellink-downloads/client-26.4.1.jar";
        job.local_names=names;job.expected_local_stack=server_model_owner.local_digest();job.policy={true,true,false,false,0};
        job.progress.cancel=false;job.progress.bytes=0;job.progress.total=0;job.progress.error=mc::ResourceError::none;job.progress.state=mc::ResourceState::working;job.done=false;
        if(!job.capture_valid()){job.done=true;if(server_model_owner.active.empty())server_model_owner.clear();return false;}
        server_model_pending=ticket;server_model_thread=threadCreate([](void* context){static_cast<mc::LauncherServerModelJob*>(context)->run();},&job,128*1024,0x33,0,false);
        if(!server_model_thread){job.done=true;if(server_model_owner.active.empty())server_model_owner.clear();return false;}
        return true;
    };

    mc::TextureOverridePatch server_pack_base;
    uint64_t server_pack_epoch=0,server_catalog_generation=0,pack_audio_epoch=0;
    auto same_pack=[](const mc::PackTicket& a,const mc::PackTicket& b){
        return a.id==b.id&&a.session_generation==b.session_generation&&a.revision==b.revision;
    };
    auto server_pack_key=[&](){return status.last_endpoint.host+":"+std::to_string(status.last_endpoint.port);};
    auto pack_policy=[&](bool save){
        const std::string path="sdmc:/voxellink-pack-policy.txt",key=server_pack_key();
        std::vector<std::string> rows;std::ifstream in(path);
        std::string line;while(std::getline(in,line)&&rows.size()<64){if(line.size()<=261)rows.push_back(line);}
        if(std::find(rows.begin(),rows.end(),key)!=rows.end())return true;
        if(!save||rows.size()>=64||key.empty()||key.find_first_of("\r\n")!=std::string::npos)return false;
        rows.push_back(key);const auto tmp=path+".tmp";
        std::ofstream out(tmp,std::ios::trunc);for(const auto& row:rows)out<<row<<'\n';out.close();
        return bool(out)&&std::rename(tmp.c_str(),path.c_str())==0;
    };
    auto rebuild_server_packs=[&](){
        mc::ServerPackMerge merged;
        if(!mc::combine_server_pack_layers(server_pack_base,scene.local_item_overlay,scene.local_pack_sounds,server_pack_layers,merged))return false;
        if(!merged.icons.empty()&&!scene.item_icons)return false;
        if(merged.server_sound&&!cue_ready)return false;
        auto previous=scene.local_texture_patch;
        if(scene.local_override_active()&&!scene.restore_local_texture_preview())return false;
        if((merged.patch.tiles.empty()&&scene.textured&&scene.vanilla_assets)||(!merged.patch.tiles.empty()&&scene.apply_texture_patch(std::move(merged.patch),true))){
            if(scene.item_icons)scene.item_icons->set_overlay(std::move(merged.icons));
            cue_audio.silence_active();official_audio.set_overlay(std::move(merged.sounds));
            return true;
        }
        if(!previous.tiles.empty()&&!scene.local_override_active())scene.apply_texture_patch(std::move(previous),true);
        return false;
    };
    static mc::LauncherStoreJob store_job;
    Thread store_thread=nullptr;
    static mc::LauncherModInspectionJob inspect_job;
    Thread inspect_thread=nullptr;
    u64 last_launch_draw=0;
    bool demo_diagnostics=false;
    static mc::TouchHud hud;
    static mc::ActionToggle physical_toggle;
    static mc::ExtensionKeyboard extension_keyboard;
    static mc::InventoryModalController inventory_modal;static mc::ItemDetailsUi item_details;static mc::RecipePreferenceUi recipe_preference;static mc::FlightGesture flight_gesture;static mc::TransferPromptUi transfer_prompt;static mc::ConductReviewUi conduct_review;static mc::SignEditorUi sign_editor;static mc::HandBookReaderUi hand_book_reader;static mc::MapPreviewUi map_preview;static mc::BookEditorUi book_editor;static bool sleep_screen_open=false;static mc::ServerNoticeDialogUi server_notice_dialog;static mc::ServerDialog779 server_notice_offer;
    static mc::ChatActionUi chat_actions_ui;
    static std::array<uint16_t,320*240> hud_pixels{};
    u64 feedback_until=0,step_at=0,report_at=0;
    std::string feedback;
    mc::Vec3 last_step{};
    u32 pending_press=0;u64 press_until=0,press_world=0;
    mc::set_ui_bitmap_font(&scene.bitmap_font);
    mc::set_ui_gui_sprites(&scene.gui_sprites);
    mc::set_ui_map_art(&scene.map_art);
    struct UiIconContext {Scene* scene;const mc::ModRegistry* registry;};
    UiIconContext ui_icons{&scene,&status.live_registry};
    auto ui_stack_icon=+[](void* context,const mc::ItemStack& item,int x,int y,uint16_t* pixels)->bool{
        const auto* ui=static_cast<const UiIconContext*>(context);auto* icons=ui?ui->scene->item_icons.get():nullptr;
        if(!icons)return false;
        mc::ModTexturePixels image{};mc::ItemIconKind kind{};
        // Known observed stacks can retain actual equipment/potion visual
        // components; whole-icon resource pack overlays remain first priority.
        const bool styled=mc::lookup_observed_item_style779(ui->scene->item_styles,*ui->registry,*icons,item,image,kind,mc::canonical_potion_color_779);
        return (styled||icons->lookup_stack(item,image,kind))&&mc::composite_console_icon(image,{x,y,16},pixels,320*240);
    };
    auto ui_icon=+[](void* context,uint32_t item,int x,int y,uint16_t* pixels)->bool{
        const auto* ui=static_cast<const UiIconContext*>(context);auto* icons=ui?ui->scene->item_icons.get():nullptr;
        mc::ModTexturePixels image{};mc::ItemIconKind kind{};
        return icons&&icons->lookup(item,image,kind)&&mc::composite_console_icon(image,{x,y,16},pixels,320*240);
    };
    uint64_t last_notice_key=UINT64_MAX,last_multiplayer_info=UINT64_MAX;uint64_t next_dynamic_ui=0;
    std::string last_native_notice;
    auto visible_native_notice=[&](){return status.online_view&&session_menu.mods().has(mc::NativeMod::server_notices)?status.session.native_server_notice():std::string{};};
    // Console initialization makes the lower screen single-buffered. An
    // early modal iteration does not reach C3D_FrameEnd, so flushing CPU
    // pixels alone may leave the emulator displaying the last play frame.
    // Publish only the lower screen, once per HID iteration. Never swap the
    // Citro3D-owned upper framebuffer from this software UI path.
    bool lower_published=false;
    auto publish_lower=[&](){
        if(!lower_published){gfxScreenSwapBuffers(GFX_BOTTOM,false);lower_published=true;}
    };
    auto draw_play_hud=[&](){
        if(bottom&&bottom->frameBuffer&&gfxGetScreenFormat(GFX_BOTTOM)==GSP_RGB565_OES){
            std::string stats;
            if(status.live_view){
                const auto& v=status.session.gameplay_vitals();
                if(v.known){
                    char text[64]{};
                    std::snprintf(text,sizeof text,"HP %.1f   Food %lu",double(v.health),(unsigned long)v.food);
                    stats=text;
                    if(v.experience_known)stats+="   Level "+std::to_string(v.experience_level);
                }else stats="Hotbar";
                const auto protocol=status.session.negotiated_protocol();const auto adapter=mc::version_capability(protocol);
                if(status.online_view&&status.joined_play()&&protocol&&adapter.playable())stats+=" / "+std::string(adapter.display_name);
            }
            std::string mod_stats;
            const auto& mods=session_menu.mods();
            if(mods.has(mc::NativeMod::coordinates)){
                const auto p=scene.game.player().position;
                char b[64];std::snprintf(b,sizeof b,"XYZ %.0f %.0f %.0f",double(p.x),double(p.y),double(p.z));mod_stats=b;
            }
            if(mods.has(mc::NativeMod::framerate)){
                char b[32];std::snprintf(b,sizeof b,"FPS %.1f",mod_fps);
                if(!mod_stats.empty())mod_stats+=" / ";
                mod_stats+=b;
            }
            if(mods.has(mc::NativeMod::local_script)){
                if(script_failed)mod_stats="Native script stopped / check Mods";
                else if(!script_view.hud.empty())mod_stats=script_view.hud;
            }
            last_native_notice=visible_native_notice();
            // The optional extension's sanitized text is deliberately
            // displayed as server-originated information, never a command.
            if(!last_native_notice.empty())mod_stats="Server: "+last_native_notice;
            hud.visible=true;
            const auto notice_now=mc::notice_clock_ms();
            last_notice_key=status.live_view?status.session.notices().presentation_key(notice_now):UINT64_MAX;
            auto notices=status.live_view?status.session.notices().view(notice_now):mc::NoticeView{};
            const auto& info=status.session.multiplayer_info();last_multiplayer_info=info.revision;
            if(status.live_view&&!info.bosses.empty()){const auto& boss=info.bosses.begin()->second;notices.boss=boss.title;notices.boss_progress=boss.progress;notices.boss_color=boss.color;}
            if(extension_keyboard.visible)mc::draw_extension_keyboard(hud_pixels.data(),extension_keyboard,hud.layout);
            else mc::launcher_hud(hud_pixels.data(),status.live_view?scene.game.selected_slot():slot,
                scene.textured,scene.game.book_edit_pending()?"Waiting for actual book update":scene.game.book_edit_timed_out()?"No book update; wait or reconnect":monotonic_ms()<feedback_until?feedback:status.note,hud,status.live_view?&scene.game:nullptr,stats,mod_stats,ui_icon,&ui_icons,notices,native_script.active(),ui_stack_icon);
            // Compose offscreen so the single-buffered LCD never sees a blank repaint.
            if(std::memcmp(bottom->frameBuffer,hud_pixels.data(),sizeof hud_pixels)!=0){
                std::memcpy(bottom->frameBuffer,hud_pixels.data(),sizeof hud_pixels);
                GSPGPU_FlushDataCache(bottom->frameBuffer,sizeof hud_pixels);
                publish_lower();
            }
        }
    };
    auto present_modal=[&](auto drawer){
        if(!bottom||!bottom->frameBuffer||gfxGetScreenFormat(GFX_BOTTOM)!=GSP_RGB565_OES)return;
        drawer(hud_pixels.data());
        if(std::memcmp(bottom->frameBuffer,hud_pixels.data(),sizeof hud_pixels)!=0){
            std::memcpy(bottom->frameBuffer,hud_pixels.data(),sizeof hud_pixels);
            GSPGPU_FlushDataCache(bottom->frameBuffer,sizeof hud_pixels);
            publish_lower();
        }
    };
    static mc::InventoryFocus focus;
    static mc::InventoryTouchModes inventory_modes;static mc::PickupGesture pickup_gesture;
    // Distinct draw/input scratch so a redraw cannot invalidate an input
    // cell reference. Both are bounded to 90 heap-backed cells.
    static mc::InventoryView input_inventory_view;
    auto draw_inventory=[&](){
        const auto page=controls.container_page();
        if(!bottom||!bottom->frameBuffer||gfxGetScreenFormat(GFX_BOTTOM)!=GSP_RGB565_OES)return;
        static mc::InventoryView view;mc::inventory_view_into(scene.game,true,page,view);
        for(size_t i=0;i<view.count;++i){
            auto& cell=view.cells[i];
            if(view.server_directed_pending||view.server_directed_timeout)cell.actionable=false;
            else if(inventory_modes.quick()&&cell.known&&cell.item.count)
                cell.actionable|=scene.game.server_directed_actionable(cell.slot,inventory_modes.button(cell.kind==mc::UiCellKind::craft_output),1);
        }
        focus.index=mc::inventory_focus_move(view,focus.index,0,0);
        std::string title=session_menu.input().layout.tr("Inventory","Inventar"),detail="Double tap: collect / ZL+B drop";
        if(view.remote_menu){
            title=mc::ui_safe_line(status.session.container_title(),40);
            if(title.empty())title=view.station==mc::Workstation::mount?(view.mount_kind==2?session_menu.input().layout.tr("Nautilus","Nautilus"):session_menu.input().layout.tr("Mount inventory","Reittier-Inventar")):"Container";
            if(view.station==mc::Workstation::mount)detail=session_menu.input().layout.tr("Gear: inspect only / storage allowed","Ausrüstung: nur ansehen / Lager nutzbar");
            if(scene.game.anvil_container())detail="SELECT: Rename item";
            else if(scene.game.stonecutter_container())detail="SELECT: Choose recipe";
        }
        mc::draw_inventory_screen(hud_pixels.data(),view,size_t(focus.index),title,detail,ui_icon,&ui_icons,inventory_modes.split(),inventory_modes.quick(),inventory_modes.spread(),ui_stack_icon,session_menu.input().layout);
        if(std::memcmp(bottom->frameBuffer,hud_pixels.data(),sizeof hud_pixels)!=0){
            std::memcpy(bottom->frameBuffer,hud_pixels.data(),sizeof hud_pixels);
            GSPGPU_FlushDataCache(bottom->frameBuffer,sizeof hud_pixels);
        }
    };
    unsigned action_logs=0;
    status.session.action_sent=[&](mc::EventKind kind,uint32_t id,bool ok){
        if(action_logs++>=100)return;
        char line[80];std::snprintf(line,sizeof line,"Action kind=%u packet=%lu queued=%u",unsigned(kind),(unsigned long)id,unsigned(ok));
        startup_stage(line);
    };
    unsigned inventory_refusals_logged=0;
    status.session.inventory_refusal=[&](uint32_t packet,uint32_t component,size_t bytes){
        if(inventory_refusals_logged++>=24)return;
        char line[96];std::snprintf(line,sizeof line,"Inventory unsupported packet=%lu component=%lu bytes=%lu",
            (unsigned long)packet,(unsigned long)component,(unsigned long)bytes);
        startup_stage(line);
    };
    bool slot_dirty=false,block_trigger=false;
    u32 inventory_modifier=0;
    auto bump=[&](u32 pressed){
        const int current=status.live_view?scene.game.selected_slot():slot;
        const int next=mc::cycle_slot(current,pressed&KEY_L,pressed&KEY_R);
        if(next==current)return;
        if(!status.live_view)slot=next;
        else if(!scene.game.select_slot(next))return;
        slot_dirty=true;play_local(mc::AudioCue::select);
    };
    bool benchmarking=false,bench_loading=false;unsigned bench_index=0;size_t bench_pos=0;u64 bench_started=0,bench_steady=0;
    std::vector<mc::SectionPos> bench_plan;static std::array<mc::BlockState,mc::SECTION_VOLUME> bench_data{};TraceCapture trace;
    bool fixture_play_trace=false,fixture_auto=false;u64 fixture_auto_started=0;
    bool sandbox_active=false;u64 sandbox_saved_at=0;
    auto save_sandbox_now=[&](){
        if(!sandbox_active)return true;
        if(status.live_view||status.active()||benchmarking||scene.visual_probe||scene.bench_union)return false;
        const auto& p=scene.game.player();
        const bool ok=mc::save_sandbox(instance_sandbox(active_instance),scene.world,{p.position,p.yaw,p.pitch,unsigned(slot)});
        sandbox_saved_at=monotonic_ms();
        return ok;
    };
    auto open_sandbox=[&](){
        mc::World candidate;mc::SandboxPose pose;
        const auto state=mc::load_sandbox(instance_sandbox(active_instance),candidate,pose);
        if(state==mc::SandboxLoad::invalid){launcher.notice="Sandbox save unreadable; files retained";return false;}
        scene.reset_demo();slot=0;
        if(state==mc::SandboxLoad::valid){
            scene.clear();scene.world=std::move(candidate);scene.game.reset();
            scene.game.spawn(pose.pos,pose.yaw,pose.pitch);slot=int(pose.slot);
            for(const auto& row:scene.world.sections())scene.dirty.insert(row.first);
        }
        sandbox_active=true;
        if(!save_sandbox_now()){sandbox_active=false;launcher.notice="Sandbox save unavailable; no overwrite";return false;}
        return true;
    };

    double frame_max=0.,frame_sum=0.,mesh_sum=0.,net_sum=0.,gpu_sum=0.,pending_adapt=-1.;
    static mc::FrameMetrics telemetry;
    unsigned over33=0,frame_failures=0,diagnostic_frames=0,early_attempts=0;bool first_frame=false,exit_requested=false;mc::UiEdgeLatch ui_latch;u64 keyboard_drawn_revision=UINT64_MAX;bool chat_actions_button_drawn=false;bool chat_history_open=false,chat_suggestions_open=false,server_info_open=false;unsigned server_info_tab=0;size_t server_info_offset=0;std::string server_info_text;static mc::ServerLinksUi links_ui;size_t chat_history_offset=0,suggestion_selection=0;uint64_t suggestion_started=0;std::string chat_modal_text;u64 queue_busy_since=0;bool queue_busy_reported=false;unsigned queue_busy_events=0,busy_pumps=0,busy_ticks=0;
    while(aptMainLoop()){
        lower_published=false;
        const u64 now=monotonic_ms();
        const double elapsed_ms=now>=last?double(now-last):0.;const double seconds=std::min(.2,elapsed_ms/1000.);last=now;
        hidScanInput();auto held=hidKeysHeld();auto down=hidKeysDown();
        auto capture_modal_edges=[&](){
            mc::ModalInput input;using M=mc::ModalInput;
            if(down&(KEY_B|KEY_START))input.pressed|=M::cancel;
            if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);input.pressed|=M::touch;input.tx=t.px;input.ty=t.py;}
            if(down&KEY_UP)input.pressed|=M::up;
            if(down&KEY_DOWN)input.pressed|=M::down;
            if(down&KEY_LEFT)input.pressed|=M::left;
            if(down&KEY_RIGHT)input.pressed|=M::right;
            if(down&KEY_A)input.pressed|=M::a;
            if(down&KEY_X)input.pressed|=M::x;
            if(down&KEY_Y)input.pressed|=M::y;
            if(down&KEY_L)input.pressed|=M::l;
            if(down&KEY_R)input.pressed|=M::r;
            return input;
        };
        mc::PendingConductOffer conduct_offer;
        if(status.session.pending_conduct(conduct_offer)){
            const bool fresh=conduct_review.sync(conduct_offer.revision,conduct_offer.connection_generation,conduct_offer.text,mc::ui_can_render_scalar);
            // Never forward the loading button that happened to be pressed
            // when rules arrived. The user must review and explicitly decide.
            hud.hide();inventory_modal.close();inventory_modes.clear();pickup_gesture.clear();pending_press=0;ui_latch.clear();
            keyboard.close();chat_actions_ui={};chat_history_open=chat_suggestions_open=server_info_open=false;
            const auto input=capture_modal_edges();conduct_review.input(input.conduct(fresh),input.tx,input.ty);
            if(conduct_review.choice!=mc::ConductChoice::none){
                const bool accept=conduct_review.choice==mc::ConductChoice::accept;
                if(status.session.respond_conduct(conduct_review.revision,conduct_review.generation,accept,accept)){
                    conduct_review.close();status.ready_since=now;status.note=accept?"Server rules accepted; configuring":"Server rules declined";
                    down=0;gspWaitForVBlank();continue;
                }
                conduct_review.choice=mc::ConductChoice::none;conduct_review.confirm=false;conduct_review.note="Server rules response refused or expired";
            }
            present_modal([&](uint16_t* fb){mc::draw_conduct_review(fb,conduct_review,session_menu.input().layout);});
            status.pump_live_cpu(scene);sync_sound();gspWaitForVBlank();continue;
        }
        conduct_review.close();
        mc::ServerTransferOffer transfer_offer;
        const bool transfer_pending=status.session.pending_transfer(transfer_offer);
        const bool transfer_fresh= !transfer_prompt.visible||transfer_prompt.generation!=transfer_offer.connection_generation||transfer_prompt.destination.host!=transfer_offer.destination.host||transfer_prompt.destination.port!=transfer_offer.destination.port;
        if(transfer_pending&&transfer_prompt.sync(transfer_offer.destination,transfer_offer.connection_generation)){
            if(!status.online_view){status.session.cancel_transfer(transfer_offer.connection_generation);transfer_prompt.close();continue;}
            // The transfer takes exclusive input ownership. No gameplay,
            // queued clicks, chat, opaque cookies, or saved profile writes.
            hud.hide();inventory_modal.close();inventory_modes.clear();pickup_gesture.clear();flight_gesture.reset();
            pending_press=0;inventory_modifier=0;ui_latch.clear();keyboard.close();chat_actions_ui={};chat_history_open=chat_suggestions_open=server_info_open=false;
            const auto input=capture_modal_edges();transfer_prompt.input(input.transfer(transfer_fresh),input.tx,input.ty);
            if(transfer_prompt.choice==mc::TransferPromptChoice::decline){
                status.session.cancel_transfer(transfer_prompt.generation);transfer_prompt.close();status.note="Server transfer declined";down=0;continue;
            }
            if(transfer_prompt.choice==mc::TransferPromptChoice::approve){
                if(session_menu.fabric().enabled){status.session.cancel_transfer(transfer_prompt.generation);transfer_prompt.close();status.note="Native Fabric profile not qualified; transfer refused";continue;}
                if(server_pack_thread)server_pack_job.progress.cancel.store(true);
                if(server_model_thread)server_model_job.progress.cancel=true;
                if((!server_pack_thread||server_pack_job.done.load())&&(!server_model_thread||server_model_job.done.load())&&try_gpu_idle()){
                    if(server_pack_thread){threadJoin(server_pack_thread,UINT64_MAX);threadFree(server_pack_thread);server_pack_thread=nullptr;server_pack_job.archive.clear();server_pack_job.patch={};server_pack_job.icons.clear();server_pack_job.sounds.clear();}
                    if(server_model_thread){threadJoin(server_model_thread,UINT64_MAX);threadFree(server_model_thread);server_model_thread=nullptr;server_model_job.prepared.reset();server_model_job.candidate={};server_model_owner.clear();}
                    mc::Endpoint destination;const auto expected=transfer_prompt.destination;const bool standard=transfer_prompt.standard_world;
                    const bool approved=status.session.consume_transfer(transfer_prompt.generation,true,destination);
                    transfer_prompt.close();pack_menu.clear();pack_menu_text.clear();browser_job.cancel.store(true);controls.reset();
                    if(approved&&destination.host==expected.host&&destination.port==expected.port&&destination.explicit_port){
                        fixture_auto=false;fixture_auto_started=0;status.request_endpoint(scene,destination,false,standard,session_menu.mods().has(mc::NativeMod::server_notices),mc::launcher_client_preferences(session_menu.settings()),session_menu.fabric().enabled);
                        launcher.page=mc::LaunchPage::connecting;launcher_open=launcher_dirty=paint_landscape=true;
                    }else{status.note="Transfer offer expired";status.stop_to_demo(scene);}
                    sync_sound();gspWaitForVBlank();continue;
                }
            }
            present_modal([&](uint16_t* fb){mc::draw_transfer_prompt(fb,transfer_prompt,session_menu.input().layout);});
            sync_sound();gspWaitForVBlank();continue;
        }
        transfer_prompt.close();
        if(status.session.pending_server_dialog(server_notice_offer)){
            const bool fresh=server_notice_dialog.sync(server_notice_offer.revision,server_notice_offer.connection_generation,
                server_notice_offer.supported,server_notice_offer.close_button_allowed,server_notice_offer.escape_allowed,
                server_notice_offer.title,server_notice_offer.body,server_notice_offer.close_label,server_notice_offer.limitation,mc::ui_can_render_scalar);
            hud.hide();inventory_modal.close();item_details.close();inventory_modes.clear();pickup_gesture.clear();pending_press=0;inventory_modifier=0;ui_latch.clear();flight_gesture.reset();
            keyboard.close();chat_actions_ui={};chat_history_open=chat_suggestions_open=server_info_open=false;
            const auto input=capture_modal_edges();input.notice(server_notice_dialog,fresh);
            using NoticeChoice=mc::ServerNoticeDialogAction;
            const auto choice=server_notice_dialog.choice;
            if(choice==NoticeChoice::disconnect){
                // A server notice cannot itself disconnect or send an action.
                // This path is reachable only from the user's labelled button.
                if(server_pack_thread)server_pack_job.progress.cancel.store(true);
                if(server_model_thread)server_model_job.progress.cancel=true;
                if((!server_pack_thread||server_pack_job.done.load())&&(!server_model_thread||server_model_job.done.load())&&try_gpu_idle()){
                    if(server_pack_thread){threadJoin(server_pack_thread,UINT64_MAX);threadFree(server_pack_thread);server_pack_thread=nullptr;server_pack_job.archive.clear();server_pack_job.patch={};server_pack_job.icons.clear();server_pack_job.sounds.clear();}
                    if(server_model_thread){threadJoin(server_model_thread,UINT64_MAX);threadFree(server_model_thread);server_model_thread=nullptr;server_model_job.prepared.reset();server_model_job.candidate={};server_model_owner.clear();}
                    server_notice_dialog.close();pack_menu.clear();pack_menu_text.clear();controls.reset();status.stop_to_demo(scene);status.note="Disconnected from server notice";
                    launcher.page=mc::LaunchPage::servers;launcher_open=launcher_dirty=paint_landscape=true;down=0;sync_sound();gspWaitForVBlank();continue;
                }
            }else if(choice==NoticeChoice::close||choice==NoticeChoice::escape){
                const bool dismissed=status.session.dismiss_server_dialog(server_notice_dialog.revision,server_notice_dialog.connection,choice==NoticeChoice::close);
                server_notice_dialog.close();status.note=dismissed?"Server notice closed locally":"Server notice expired";down=0;
                if(status.joined_play()&&!status.world_change){if(controls.inventory())draw_inventory();else draw_play_hud();}else launcher_dirty=true;
                gspWaitForVBlank();continue;
            }
            present_modal([&](uint16_t* fb){mc::draw_server_notice_dialog(fb,server_notice_dialog,session_menu.input().layout);});
            if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
            }
            sync_sound();gspWaitForVBlank();continue;
        }
        if(server_notice_dialog.visible){server_notice_dialog.close();down=0;if(status.joined_play()&&!status.world_change){if(controls.inventory())draw_inventory();else draw_play_hud();}else launcher_dirty=true;}
        server_notice_offer={};
        mc::PendingSignEdit779 sign_offer;
        if(status.session.pending_sign_editor(sign_offer)){
            const auto& target=sign_offer.target;
            const bool fresh=sign_editor.sync(sign_offer.revision,sign_offer.connection_generation,sign_offer.world_generation,
                target.pos.x,target.pos.y,target.pos.z,target.front,sign_offer.editable,sign_offer.lines);
            hud.hide();inventory_modal.close();inventory_modes.clear();pickup_gesture.clear();pending_press=0;ui_latch.clear();
            keyboard.close();chat_actions_ui={};chat_history_open=chat_suggestions_open=server_info_open=false;
            const auto input=capture_modal_edges();sign_editor.input(input.sign(fresh),input.tx,input.ty);
            if(sign_editor.choice!=mc::SignEditorChoice::none){
                const bool submit=sign_editor.choice==mc::SignEditorChoice::submit;
                const bool sent=status.session.respond_sign_editor(sign_editor.revision,sign_editor.connection,sign_editor.world,
                    submit,submit,sign_editor.draft);
                status.note=sent?(submit?"Sign update requested; waiting for server":"Sign edit cancelled"):"Sign edit expired or refused";
                sign_editor.close();down=0;gspWaitForVBlank();continue;
            }
            present_modal([&](uint16_t* fb){mc::draw_sign_editor(fb,sign_editor,session_menu.input().layout);});
            if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));
                controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
            }
            sync_sound();gspWaitForVBlank();continue;
        }
        if(sign_editor.visible){sign_editor.close();status.note="Sign editor closed or expired";if(status.joined_play()&&!status.world_change)draw_play_hud();down=0;}
        mc::PendingBookRead779 book_offer;
        if(status.session.pending_book_reader(book_offer)){
            const bool fresh=hand_book_reader.sync(book_offer.revision,book_offer.connection_generation,book_offer.world_generation,book_offer.hand,book_offer.book);
            hud.hide();inventory_modal.close();inventory_modes.clear();pickup_gesture.clear();pending_press=0;ui_latch.clear();
            keyboard.close();chat_actions_ui={};chat_history_open=chat_suggestions_open=server_info_open=false;
            const auto input=capture_modal_edges();hand_book_reader.input(input.reader(fresh),input.tx,input.ty);
            if(hand_book_reader.close_requested){
                status.session.close_book_reader(hand_book_reader.revision,hand_book_reader.connection,hand_book_reader.world);
                hand_book_reader.close();down=0;gspWaitForVBlank();continue;
            }
            present_modal([&](uint16_t* fb){mc::draw_hand_book_reader(fb,hand_book_reader,session_menu.input().layout);});
            if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));
                controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
            }
            sync_sound();gspWaitForVBlank();continue;
        }
        if(hand_book_reader.visible){hand_book_reader.close();if(status.joined_play()&&!status.world_change)draw_play_hud();down=0;}
        if(book_editor.visible){
            if(!status.joined_play()||!book_editor.valid(scene.game,status.session.connection_generation(),status.session.world_generation())){
                book_editor.close();status.note="Writable book changed or unavailable";if(status.joined_play()&&!status.world_change)draw_play_hud();down=0;
            }else{
                const auto input=capture_modal_edges();book_editor.input(input.book(book_editor.keyboard.state()==mc::KeyboardState::editing),input.tx,input.ty);
                if(book_editor.choice==mc::BookEditorChoice::cancel){book_editor.close();draw_play_hud();}
                else if(book_editor.choice==mc::BookEditorChoice::save||book_editor.choice==mc::BookEditorChoice::sign){
                    const bool sign=book_editor.choice==mc::BookEditorChoice::sign;
                    const bool sent=scene.game.request_edit_book(book_editor.slot,book_editor.pages,sign?book_editor.title:std::string{},book_editor.expected_hash);
                    if(sent){book_editor.close();status.note="Book update requested; waiting for server";draw_play_hud();}
                    else{book_editor.choice=mc::BookEditorChoice::none;book_editor.confirm=false;book_editor.note="Book request refused or expired";}
                }
                if(book_editor.visible&&down)present_modal([&](uint16_t* fb){mc::draw_book_editor(fb,book_editor,session_menu.input().layout);});
                if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                    scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));
                    controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
                }
                sync_sound();gspWaitForVBlank();continue;
            }
        }
        if(map_preview.visible){
            if(!map_preview.valid(status.session.connection_generation(),status.session.world_generation(),controls.inventory(),scene.game.container_id())||!status.joined_play()){
                const bool inventory=map_preview.inventory;map_preview.close();if(status.joined_play()&&!status.world_change){if(inventory&&controls.inventory())draw_inventory();else draw_play_hud();}down=0;
            }else{
                const auto* map=status.session.maps().find(map_preview.id);bool changed=map_preview.refresh(map);
                touchPosition t{};if(down&KEY_TOUCH)hidTouchRead(&t);
                if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&t.py>=196&&t.px>=192)){
                    const bool inventory=map_preview.inventory;map_preview.close();if(inventory)draw_inventory();else draw_play_hud();
                }else{
                    if((down&KEY_LEFT)||((down&KEY_TOUCH)&&t.py>=196&&t.px<94)){map_preview.move_marker(map,-1);changed=true;}
                    if((down&KEY_RIGHT)||((down&KEY_TOUCH)&&t.py>=196&&t.px>=96&&t.px<190)){map_preview.move_marker(map,1);changed=true;}
                    if(changed)present_modal([&](uint16_t* fb){mc::draw_map_preview(fb,map_preview,map,session_menu.input().layout);});
                }
                if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                    scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));
                    controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
                }
                sync_sound();gspWaitForVBlank();continue;
            }
        }
        // A server-confirmed sleeping pose is a modal game state, not a local
        // animation. Keep the network/tick path live; explicitly leave bed or
        // open existing ordinary chat, and suppress all movement/item input.
        const bool observed_sleep=status.joined_play()&&!status.world_change&&!scene.game.dead()&&scene.game.sleeping();
        if(observed_sleep){
            const bool fresh=!sleep_screen_open;
            if(fresh){
                sleep_screen_open=true;hud.hide();inventory_modal.close();item_details.close();map_preview.close();book_editor.close();
                inventory_modes.clear();pickup_gesture.clear();pending_press=0;inventory_modifier=0;ui_latch.clear();flight_gesture.reset();
                chat_actions_ui={};chat_history_open=chat_suggestions_open=server_info_open=false;
                if(keyboard.purpose()!=mc::KeyboardPurpose::chat)keyboard.close();
                down=0;
            }
            if(keyboard.state()==mc::KeyboardState::closed&&!chat_history_open&&!chat_suggestions_open){
                const auto input=capture_modal_edges();
                const auto action=mc::SleepUi::choose(true,scene.game.wake_pending(),input.hit(mc::ModalInput::a),input.hit(mc::ModalInput::x),input.tx,input.ty);
                if(action==mc::SleepUiAction::wake){
                    const bool sent=scene.game.request_wake();feedback=sent?"Wake requested; waiting for server":"Wake request unavailable";feedback_until=now+2000;
                }else if(action==mc::SleepUiAction::chat){
                    chat_connection=status.session.connection_generation();chat_world=status.session.world_generation();
                    keyboard.open(mc::KeyboardPurpose::chat,status.online_view&&!status.session.signed_chat_ready()?"/":"");keyboard_drawn_revision=UINT64_MAX;
                    down=0;gspWaitForVBlank();continue;
                }
                const std::string_view sleep_note=monotonic_ms()<feedback_until?std::string_view(feedback):std::string_view{};
                present_modal([&](uint16_t* fb){mc::draw_sleep_screen(fb,scene.game.wake_pending(),sleep_note,session_menu.input().layout);});
                if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                    scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
                }
                sync_sound();gspWaitForVBlank();continue;
            }
            // Chat's existing modal owns its input, but no normal movement or
            // use keys are allowed while the observed bed pose remains active.
            hud.hide();
        }else if(sleep_screen_open){
            sleep_screen_open=false;down=0;if(status.joined_play()&&!status.world_change&&!scene.game.dead())draw_play_hud();
        }
        const bool inventory_modal_allowed=controls.inventory()&&status.joined_play()&&!status.world_change&&
            status.session.pending_packs().empty()&&!launcher_open&&!auth_open&&!profiles_open&&!inspect_open&&
            !pack_menu.open()&&keyboard.state()==mc::KeyboardState::closed;
        mc::InventoryModalInput modal_input{};
        if(inventory_modal_allowed&&(inventory_modal.visible()||(down&(KEY_SELECT|KEY_TOUCH)))){
            using M=mc::InventoryModalKey;
            if(down&(KEY_B|KEY_START))modal_input.key=M::cancel;
            else if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);modal_input={M::touch,t.px,t.py};}
            else if(down&KEY_A)modal_input.key=M::accept;
            else if(down&KEY_DUP)modal_input.key=M::up;
            else if(down&KEY_DDOWN)modal_input.key=M::down;
            else if(down&KEY_DLEFT)modal_input.key=M::left;
            else if(down&KEY_DRIGHT)modal_input.key=M::right;
            else if(down&KEY_X)modal_input.key=M::alternate;
            else if(down&KEY_Y)modal_input.key=M::search;
            else if(down&KEY_L)modal_input.key=M::left_shoulder;
            else if(down&KEY_R)modal_input.key=M::right_shoulder;
            else if(down&KEY_SELECT)modal_input.key=M::select;
        }
        const auto modal_conn=status.session.connection_generation(),modal_world=status.session.world_generation();
        if(!inventory_modal.visible())recipe_preference.clear();
        auto send_recipe_preference=[&](const std::optional<mc::RecipePreferenceIntent>& intent){
            if(intent)status.session.send_recipe_book_settings(intent->type,intent->open,intent->filtering,intent->connection);
        };
        if(item_details.visible){
            if(!inventory_modal_allowed||!item_details.valid(modal_conn,modal_world,controls.inventory(),scene.game.container_id())){item_details.close();down=0;}
            else{
                touchPosition t{};if(down&KEY_TOUCH)hidTouchRead(&t);
                if((down&(KEY_B|KEY_START))||((down&KEY_TOUCH)&&t.py>=207&&t.px>=200)){item_details.close();draw_inventory();}
                else{
                    if((down&KEY_UP)||((down&KEY_TOUCH)&&t.py>=207&&t.px<96))item_details.move(-int(mc::ItemDetailsUi::page));
                    if((down&KEY_DOWN)||((down&KEY_TOUCH)&&t.py>=207&&t.px>=100&&t.px<196))item_details.move(int(mc::ItemDetailsUi::page));
                    if(down)present_modal([&](uint16_t* fb){mc::draw_item_details(fb,item_details,session_menu.input().layout,ui_icon,&ui_icons,ui_stack_icon);});
                }
                if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                    scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
                }
                sync_sound();gspWaitForVBlank();continue;
            }
        }
        if(inventory_modal.visible()){
            flight_gesture.reset();pickup_gesture.clear();inventory_modes.clear();
            if(!inventory_modal_allowed||!inventory_modal.valid(scene.game,modal_conn,modal_world)){inventory_modal.close();recipe_preference.clear();down=0;}
            else{
                const auto prior_inventory_kind=inventory_modal.kind();
                inventory_modal.step(scene.game,modal_input,modal_conn,modal_world,mc::creative_catalog_count(),mc::recipe_guide_name);
                const auto viewed=inventory_modal.take_viewed_recipe();
                if(viewed!=UINT32_MAX&&(status.session.recipe_viewed_locally(viewed)||status.session.mark_recipe_viewed(viewed,modal_conn)))inventory_modal.recipe_viewed(viewed);
                if(prior_inventory_kind!=mc::InventoryModalKind::server_recipes&&inventory_modal.kind()==mc::InventoryModalKind::server_recipes){
                    for(auto id:inventory_modal.server_recipe_rows())if(status.session.recipe_viewed_locally(id))inventory_modal.recipe_viewed(id);
                    send_recipe_preference(recipe_preference.begin(scene.game.recipe_book_type(),status.session.recipe_book_settings(),modal_conn,modal_world,modal_input.key!=mc::InventoryModalKey::none));
                }else if(prior_inventory_kind==mc::InventoryModalKind::server_recipes&&inventory_modal.kind()!=mc::InventoryModalKind::server_recipes)
                    send_recipe_preference(recipe_preference.finish(scene.game.recipe_book_type(),status.session.recipe_book_settings(),modal_conn,modal_world,modal_input.key!=mc::InventoryModalKey::none));
                if(inventory_modal.visible()){
                    if(down||inventory_modal.kind()!=mc::InventoryModalKind::creative)present_modal([&](uint16_t* fb){inventory_modal.draw(fb,scene.game,session_menu.input().layout,ui_icon,&ui_icons);});
                 }else{
                    if(inventory_modal.close_requested()){
                        if(controls.close_inventory(scene.game)){hud.hide();draw_play_hud();}
                        else{status.note="Container close refused";draw_inventory();}
                    }else{if(inventory_modal.submitted())status.note="Request sent to server";draw_inventory();}
                }
                if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                    scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));
                    controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
                }
                sync_sound();gspWaitForVBlank();continue;
            }
        }
        if(inventory_modal_allowed&&((modal_input.key==mc::InventoryModalKey::touch)||(modal_input.key==mc::InventoryModalKey::select&&(held&KEY_L)))){
            mc::inventory_view_into(scene.game,true,controls.container_page(),input_inventory_view);auto& view=input_inventory_view;
            const bool request=modal_input.key==mc::InventoryModalKey::select||mc::inventory_detail_button(view).contains(modal_input.x,modal_input.y);
            if(request&&!view.server_directed_pending&&!view.server_directed_timeout&&item_details.open(view,size_t(std::max(0,focus.index)),modal_conn,modal_world,scene.game.container_id(),session_menu.input().layout,mc::recipe_guide_name,
                +[](void* context,const char* category,uint32_t id,std::string& name){const auto* row=static_cast<const mc::ModRegistry*>(context)->find_id(category,id);if(!row)return false;name=row->name;return true;},&status.live_registry)){
                pickup_gesture.clear();inventory_modes.clear();present_modal([&](uint16_t* fb){mc::draw_item_details(fb,item_details,session_menu.input().layout,ui_icon,&ui_icons,ui_stack_icon);});
                status.pump_live_cpu(scene);sync_sound();gspWaitForVBlank();continue;
            }
            if(request&&modal_input.key==mc::InventoryModalKey::select){status.note="Select an observed item for details";draw_inventory();down=0;gspWaitForVBlank();continue;}
        }
        if(inventory_modal_allowed&&modal_input.key==mc::InventoryModalKey::touch&&modal_input.x>=124&&modal_input.x<190&&modal_input.y>=216&&modal_input.y<236&&
            !inventory_modes.quick()&&!inventory_modes.split()&&!inventory_modes.spread()){
            uint32_t id=0;mc::inventory_view_into(scene.game,true,controls.container_page(),input_inventory_view);auto& view=input_inventory_view;
            if(mc::inventory_map_id(view,size_t(std::max(0,focus.index)),id)&&map_preview.open(id,modal_conn,modal_world,true,scene.game.container_id())){
                pickup_gesture.clear();inventory_modes.clear();const auto* map=status.session.maps().find(id);map_preview.refresh(map);
                present_modal([&](uint16_t* fb){mc::draw_map_preview(fb,map_preview,map,session_menu.input().layout);});
                status.pump_live_cpu(scene);sync_sound();gspWaitForVBlank();continue;
            }
        }
        if(inventory_modal_allowed&&scene.game.anvil_container()&&
            ((modal_input.key==mc::InventoryModalKey::select&&!(held&KEY_L))||
            (modal_input.key==mc::InventoryModalKey::touch&&modal_input.x>=10&&modal_input.x<150&&modal_input.y>=22&&modal_input.y<37))){
            pickup_gesture.clear();inventory_modes.clear();
            rename_connection=modal_conn;rename_world=modal_world;rename_window=scene.game.container_id();rename_state=scene.game.container_state();
            std::string initial;const auto& item=scene.game.slots()[0];if(item.custom_name_length&&item.custom_name_length<=item.custom_name.size())initial.assign(item.custom_name.data(),item.custom_name_length);
            if(!keyboard.open(mc::KeyboardPurpose::rename,initial))status.note="Existing item name cannot be safely edited";
            keyboard_drawn_revision=UINT64_MAX;down=0;held&=~KEY_TOUCH;
        }
        if(inventory_modal_allowed&&inventory_modal.open_if_requested(scene.game,modal_input,modal_conn,modal_world,mc::creative_catalog_count(),mc::recipe_guide_name)){
            if(inventory_modal.kind()==mc::InventoryModalKind::server_recipes){
                for(auto id:inventory_modal.server_recipe_rows())if(status.session.recipe_viewed_locally(id))inventory_modal.recipe_viewed(id);
                send_recipe_preference(recipe_preference.begin(scene.game.recipe_book_type(),status.session.recipe_book_settings(),modal_conn,modal_world,modal_input.key!=mc::InventoryModalKey::none));
            }
            flight_gesture.reset();pickup_gesture.clear();inventory_modes.clear();
            present_modal([&](uint16_t* fb){inventory_modal.draw(fb,scene.game,session_menu.input().layout,ui_icon,&ui_icons);});
            if(status.pump_live_cpu(scene)&&!status.world_change&&!scene.game.dead()){
                    scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));
                    controls.update(scene.game,scene.query(),seconds,mc::ControlFrame{});
                }
                sync_sound();gspWaitForVBlank();continue;
        }
        const auto& input_profile=session_menu.input();
        hud.layout=input_profile.layout;
        const bool map_play=hud.visible&&!launcher_open&&!auth_open&&!profiles_open&&!inspect_open&&!server_info_open&&
            !pack_menu.open()&&keyboard.state()==mc::KeyboardState::closed&&!controls.inventory()&&scene.game.container_id()<=0&&
            !scene.game.dead()&&status.session.pending_packs().empty()&&!status.world_change&&!benchmarking&&!demo_diagnostics;
        if(map_play){
            held=input_profile.layout.remap(held);down=input_profile.layout.remap(down);
            const auto sneak_key=input_profile.swap_jump_sneak?KEY_B:KEY_A;
            physical_toggle.update(bool(down&KEY_DLEFT),bool(held&KEY_DLEFT),bool(down&sneak_key),bool(held&sneak_key),input_profile.layout);
        }else{physical_toggle.reset();flight_gesture.reset();}
        auto apply_physical_toggle=[&](mc::Input& move){
            if(map_play){move.sneak=physical_toggle.sneak;move.sprint=physical_toggle.sprint&&move.forward>0;}
        };
        auto dispatch_extension_key=[&](mc::ExtensionKeyboardEvent e){
            if(!e.valid()||!native_script.active())return;
            if(native_script.set_key_event(e.usage,e.down,e.modifiers)){
                const auto p=scene.game.player().position;const auto& v=status.session.gameplay_vitals();
                if(!native_script.frame(p.x,p.y,p.z,mod_fps,v.known?v.health:-1,script_view)){
                    script_view={};script_failed=true;
                }
            }
        };
        if(!map_play||!native_script.active()){
            if(extension_keyboard.visible||extension_keyboard.captured){
                dispatch_extension_key(extension_keyboard.close());
                native_script.clear_keys();
            }
        }else if(extension_keyboard.visible){
            touchPosition t{};if(held&KEY_TOUCH)hidTouchRead(&t);
            auto event=extension_keyboard.touch(held&KEY_TOUCH,down&KEY_TOUCH,t.px,t.py,input_profile.layout);
            dispatch_extension_key(event);
            if((down&KEY_TOUCH)||event.valid())draw_play_hud();
            down&=~KEY_TOUCH;held&=~KEY_TOUCH;
        }else if(!hud.touch_controls&&(down&KEY_TOUCH)){
            touchPosition t{};hidTouchRead(&t);
            if(mc::TouchHud::mod_keyboard_toggle.contains(t.px,t.py)){
                extension_keyboard.visible=true;native_script.clear_keys();
                down&=~KEY_TOUCH;held&=~KEY_TOUCH;draw_play_hud();
            }
        }
        mc::TouchMotion touch_motion;
        if(hud.visible&&!launcher_open&&!auth_open&&!profiles_open&&!inspect_open&&!server_info_open&&
           !pack_menu.open()&&keyboard.state()==mc::KeyboardState::closed&&!controls.inventory()&&scene.game.container_id()<=0&&
           !scene.game.dead()&&status.session.pending_packs().empty()&&!status.world_change){
            touchPosition t{};if(held&KEY_TOUCH)hidTouchRead(&t);
            touch_motion=hud.touch_input(held&KEY_TOUCH,down&KEY_TOUCH,t.px,t.py,seconds);
            if(touch_motion.consumed){
                down&=~KEY_TOUCH;
                const u32 button=touch_motion.action==mc::TouchControl::use?u32(KEY_ZL):touch_motion.action==mc::TouchControl::attack?u32(KEY_ZR):0u;
                held|=button;if(touch_motion.pressed)down|=button;
            }
        }else hud.captured=mc::TouchControl::none;
        // An inventory shortcut acts on release only if it was not used
        // as a touch modifier. Ignore buttons held over from opening it.
        const u32 released=hidKeysUp();
        const u32 inventory_action=inventory_modifier&released;
        inventory_modifier&=held;
        if(!controls.inventory()||profiles_open||inspect_open||pack_menu.open()||
           keyboard.state()!=mc::KeyboardState::closed||(held&KEY_TOUCH))inventory_modifier=0;
        else if(down&(KEY_X|KEY_Y))inventory_modifier=(down&KEY_Y)?KEY_Y:KEY_X;
        else if(down)inventory_modifier=0;
        if(!(held&KEY_ZR))block_trigger=false;
        if(down&KEY_START){
            if(queue_busy_reported||auth_open||benchmarking||
               (launcher_open&&launcher.page==mc::LaunchPage::home&&(!launcher.resumed||(held&KEY_L))))exit_requested=true;
            else if(pack_menu.open()||!status.session.pending_packs().empty())down=0;
            else if(launcher_open||profiles_open||inspect_open||server_info_open||profile_editor.editing()||
                    keyboard.state()==mc::KeyboardState::editing)down=KEY_B;
            else if(controls.inventory())down=KEY_A;
            else{down=KEY_SELECT;held&=~(KEY_L|KEY_R|KEY_X);}
        }
        // A modal has exclusive touch ownership. Never replay a hidden key.
        if(launcher_open||auth_open||profiles_open||inspect_open||pack_menu.open()||
           profile_editor.editing()||keyboard.state()!=mc::KeyboardState::closed||
           controls.inventory()||scene.game.container_id()>0||scene.game.dead()){hud.hide();block_trigger=false;}
        if(server_info_open&&!status.session.pending_packs().empty()){server_info_open=false;consoleClear();down=0;}
        if(!server_info_open&&links_ui.connection){links_ui.clear();server_info_text.clear();}
        if(server_info_open){
            hud.hide();touchPosition t{};if(down&KEY_TOUCH)hidTouchRead(&t);
            if(!status.session.active()||!status.joined_play()||(down&KEY_B)||((down&KEY_TOUCH)&&t.py>=200&&t.px>=216)){
                server_info_open=false;consoleClear();down=0;continue;
            }
            if((down&KEY_TOUCH)&&t.py>=8&&t.py<24){server_info_tab=std::min<unsigned>(4,t.px/64);server_info_offset=0;}
            const size_t page_step=server_info_tab<3?mc::MultiplayerPanelView::page_size(server_info_tab):server_info_tab==3?mc::PlayerStatusUi::effects_per_page:18;
            if((down&KEY_UP)||((down&KEY_TOUCH)&&t.py>=200&&t.px<108))server_info_offset=server_info_offset>page_step?server_info_offset-page_step:0;
            if((down&KEY_DOWN)||((down&KEY_TOUCH)&&t.py>=200&&t.px>=108&&t.px<216))server_info_offset+=page_step;
            if(down&KEY_LEFT){server_info_tab=(server_info_tab+4)%5;server_info_offset=0;}
            if(down&KEY_RIGHT){server_info_tab=(server_info_tab+1)%5;server_info_offset=0;}
            if(server_info_tab==4){
                links_ui.sync(status.session.server_links(),status.session.connection_generation(),session_menu.input().layout.german);
                auto view=links_ui.console(server_info_offset);
                if(view!=server_info_text){present_modal([&](uint16_t* fb){mc::draw_text_modal(fb,view,mc::TextModal::server_info,session_menu.input().layout,server_info_tab);});server_info_text=std::move(view);}
            }else if(server_info_tab!=3){
                const auto& info=status.session.multiplayer_info();auto view=mc::multiplayer_panel(info,server_info_tab,server_info_offset,launcher.player_name.empty()?info.displays[1]:info.sidebar_for(launcher.player_name),[&](const std::string& member){return info.decorate_name(member);});
                auto key=view.key();if(key!=server_info_text){present_modal([&](uint16_t* fb){mc::draw_multiplayer_panel(fb,view,session_menu.input().layout);});server_info_text=std::move(key);}
            }else{
                static mc::PlayerStatusUi view;view={};
                const auto protocol=status.session.negotiated_protocol();const auto adapter=mc::version_capability(protocol);
                if(status.online_view&&status.joined_play()&&protocol&&adapter.playable()){view.protocol=protocol;view.version=adapter.display_name;}
                const auto* meta=status.session.local_survival();view.observed(status.session.gameplay_vitals(),meta,status.session.abilities());
                if(meta)for(const auto& [id,e]:meta->effects){
                    const auto* entry=status.live_registry.find_id("minecraft:mob_effect",id);
                    view.effects.push_back({entry?mc::ui_safe_line(entry->name,42):"Unknown effect #"+std::to_string(id),e.amplifier,e.duration,e.flags});
                }
                view.scroll=server_info_offset;view.clamp_scroll();server_info_offset=view.scroll;auto key=view.key();
                if(key!=server_info_text){present_modal([&](uint16_t* fb){mc::draw_player_status_modal(fb,view,session_menu.input().layout);});server_info_text=std::move(key);}
            }
            status.pump(scene);sync_sound();gspWaitForVBlank();continue;
        }
        // Account panel owns only the bottom framebuffer. Process releases,
        // expiry and explicit cancel before any GPU fence or world update.
        if(auth_open){
            const auto mono=svcGetSystemTick()/SYSCLOCK_ARM11;const int64_t wall=mc::auth_raw_rtc_seconds();const auto device_ms=osGetTime();
            auto snapshot=auth_worker?auth_worker->snapshot():mc::AuthSnapshot{};
            if(private_screen.needs_clear(snapshot.view(),mono,true,!exit_requested)){mc::auth_panel_3ds_clear();private_screen.cleared();}
            const auto panel_input=mc::auth_panel_3ds_input(down);
            if(exit_requested){mc::auth_panel_3ds_clear();private_screen.cleared();auth_open=false;mc::auth_native_utc_clear();if(auth_worker)auth_worker->submit(mc::AuthPanelAction::cancel,true);}
            else if(((down&KEY_ZL)||panel_input==mc::AuthPanelAction::cancel)&&mc::auth_panel_may_close(snapshot.view())){mc::auth_panel_3ds_clear();private_screen.cleared();auth_open=false;down=0;}
            else{
                auto clock=auth_clock.view(wall,device_ms,mono);
                if(!snapshot.view().cancel_enabled&&snapshot.status!=mc::AuthStatus::ready){
                    int change=(down&KEY_UP)?60:(down&KEY_DOWN)?-60:(down&KEY_RIGHT)?15:(down&KEY_LEFT)?-15:0;
                    if(!change&&(down&KEY_TOUCH)){touchPosition pos{};hidTouchRead(&pos);change=mc::auth_panel_clock_touch(snapshot.view(),clock,pos.px,pos.py);}
                    if(change&&auth_clock.set_offset_minutes(auth_clock.offset_minutes()+change,true)){mc::auth_native_utc_clear();clock=auth_clock.view(wall,device_ms,mono);}
                }
                const auto action=panel_input;
                if(action==mc::AuthPanelAction::tls_probe&&!snapshot.view().cancel_enabled&&snapshot.status!=mc::AuthStatus::ready){if(auth_clock.confirm(wall,device_ms,mono,true)&&mc::auth_native_utc_confirm(auth_clock.offset_minutes(),true))init_auth(auth_clock.view(wall,device_ms,mono).unix_seconds);}
                else if(action==mc::AuthPanelAction::sign_out&&!snapshot.view().cancel_enabled&&
                        (snapshot.view().sign_out_enabled||mc::account::saved())){
                    mc::auth_panel_3ds_clear();private_screen.cleared();
                    if(auth_worker){if(!auth_worker->submit(action,true))continue;}else mc::account::forget();
                    auth_clock.clear();mc::auth_native_utc_clear();
                }
                else if(auth_worker){
                    if(action==mc::AuthPanelAction::sign_in){if(clock.confirmed&&mc::auth_native_utc_valid(clock.unix_seconds)&&snapshot.sign_in){mc::account::set_offset(auth_clock.offset_minutes());auth_worker->submit(action,true);}}
                    else if(action==mc::AuthPanelAction::cancel&&snapshot.view().cancel_enabled){mc::auth_panel_3ds_clear();private_screen.cleared();auth_worker->submit(action,true);}
                }
                snapshot=auth_worker?auth_worker->snapshot():mc::AuthSnapshot{};clock=auth_clock.view(wall,device_ms,mono);
                mc::auth_panel_3ds_draw(snapshot,mono,true,clock,bool(auth_worker),status.note.c_str());private_screen.recorded(mc::auth_private_visual(snapshot.view(),mono,true));
                gspWaitForVBlank();continue;
            }
        }

        // Audio is opt-in: never initialize the optional DSP in a network or GPU-pump path.
        sync_sound();
        // A release completes an already explicitly held user action, even
        // if the GPU is busy or a local UI opened before the button went up.
        if(status.live_view&&status.session.active()&&scene.game.item_use_pending()&&!(held&KEY_ZL))scene.game.release_item();
        // HID edges last one scan. Handle local toggles immediately, even while
        // the graphics queue owns geometry. Capture other presses for one frame.
        const bool play_input=hud.visible&&!observed_sleep&&!exit_requested&&!demo_diagnostics&&!benchmarking&&
            !scene.visual_probe&&!status.world_change&&!scene.game.dead()&&scene.game.container_id()<=0&&
            status.session.pending_packs().empty()&&(!status.live_view?!status.active():(status.joined_play()&&status.live_loaded))&&
            !(down&(KEY_START|KEY_SELECT|KEY_DRIGHT));
        const bool jump_edge=(down&(input_profile.swap_jump_sneak?KEY_A:KEY_B))||
            (touch_motion.pressed&&touch_motion.action==mc::TouchControl::jump);
        if(flight_gesture.observe(play_input&&map_play&&status.joined_play()&&!extension_keyboard.visible&&
            !(down&(KEY_X|KEY_Y|KEY_START|KEY_SELECT))&&scene.game.can_toggle_flight(),jump_edge,
            status.session.connection_generation(),status.session.world_generation(),now)){
            const bool ok=scene.game.request_flight(!scene.game.movement_tuning().flying);
            feedback=ok?"Flight mode request sent":"Flight mode unavailable";feedback_until=now+1200;draw_play_hud();
        }
        if(!play_input||now>press_until||press_world!=status.session.world_generation())pending_press=0;
        if(play_input&&(down&KEY_TOUCH)){
            touchPosition touch{};hidTouchRead(&touch);
            if(status.joined_play()&&!hud.touch_controls&&mc::TouchHud::map_preview.contains(touch.px,touch.py)){
                const auto shortcut=mc::held_item_shortcut(scene.game);
                bool opened=false;
                if(shortcut.kind==mc::HeldItemShortcutKind::map&&map_preview.open(shortcut.map_id,status.session.connection_generation(),status.session.world_generation(),false,scene.game.container_id())){
                    hud.hide();const auto* map=status.session.maps().find(shortcut.map_id);map_preview.refresh(map);
                    present_modal([&](uint16_t* fb){mc::draw_map_preview(fb,map_preview,map,session_menu.input().layout);});opened=true;
                }else if(shortcut.kind==mc::HeldItemShortcutKind::writable_book&&book_editor.open(shortcut.book_slot,shortcut.book,status.session.connection_generation(),status.session.world_generation())){
                    hud.hide();present_modal([&](uint16_t* fb){mc::draw_book_editor(fb,book_editor,session_menu.input().layout);});opened=true;
                }
                if(opened){status.pump_live_cpu(scene);sync_sound();gspWaitForVBlank();continue;}
                if(shortcut.kind!=mc::HeldItemShortcutKind::none){feedback="Held item unavailable; wait for server";feedback_until=now+2000;draw_play_hud();}
                down&=~KEY_TOUCH;
            }else if(hud.tap(touch.px,touch.py)){
                play_local(mc::AudioCue::select);draw_play_hud();down&=~KEY_TOUCH;
            }else if(status.live_view&&mc::TouchHud::server.contains(touch.px,touch.py)){
                server_info_open=true;server_info_tab=0;server_info_offset=0;server_info_text.clear();hud.hide();down=0;continue;
            }else if(status.live_view&&mc::TouchHud::chat.contains(touch.px,touch.py)){
                chat_connection=status.session.connection_generation();chat_world=status.session.world_generation();
                keyboard.open(mc::KeyboardPurpose::chat,status.online_view&&!status.session.signed_chat_ready()?"/":"");keyboard_drawn_revision=UINT64_MAX;hud.hide();down=0;
            }else if(mc::TouchHud::menu.contains(touch.px,touch.py)){
                down=(down&~KEY_TOUCH)|KEY_SELECT;held&=~(KEY_L|KEY_R|KEY_X|KEY_TOUCH);
            }else if(status.live_view&&(mc::TouchHud::inventory.contains(touch.px,touch.py)||mc::TouchHud::craft.contains(touch.px,touch.py))){
                down=(down&~KEY_TOUCH)|(mc::TouchHud::inventory.contains(touch.px,touch.py)?KEY_X:KEY_Y);
                held&=~KEY_TOUCH;
            }
        }
        // Select/use is CPU game logic, not GPU-owned geometry. Consume the
        // physical edge exactly once, including when a frame is still busy.
        if(play_input&&status.live_view&&status.joined_play()){
            if(down&KEY_TOUCH){
                touchPosition t{};hidTouchRead(&t);
                if(t.py>=180){
                    const int desired=std::min(8,int(t.px/36));
                    if(desired==scene.game.selected_slot()||scene.game.select_slot(desired)){
                        play_local(mc::AudioCue::select);draw_play_hud();
                    }
                    down&=~KEY_TOUCH;
                }
            }
            if((down&KEY_ZL)&&!(held&KEY_ZR)&&!(down&KEY_DDOWN)){
                mc::ItemStack item;bool predicted=false;
                // Up+Use is the explicit off-hand chord. Up alone still changes
                // perspective; suppress that edge only for the combined action.
                const int32_t hand=((held|down)&KEY_DUP)?1:0;
                if(hand)down&=~KEY_DUP;
                const bool known=hand?scene.game.action_offhand_item(item):scene.game.hotbar_item(size_t(scene.game.selected_slot()),item,predicted);
                const auto result=mc::use_selected(scene.game,scene.query(),hud.sneak,true,hand);
                const bool ok=result.accepted;
                const char* route=result.route==mc::UseRoute::entity?"entity":result.route==mc::UseRoute::block?"block":"item";
                char line[112];std::snprintf(line,sizeof line,"Use route=%s slot=%ld item=%lu known=%u accepted=%u",
                    route,(long)scene.game.selected_slot(),(unsigned long)item.item,unsigned(known),unsigned(ok));
                startup_stage(line);
                if(!ok){feedback="Cannot use item";feedback_until=now+1400;}
                else play_local(mc::AudioCue::select);
                draw_play_hud();down&=~KEY_ZL;pending_press&=~KEY_ZL;
            }
        }
        // Local inventory dismissal must not depend on a free GPU frame.
        // This consumes the explicit close edge before the GX fence.
        bool inventory_close_touch=false;
        if(controls.inventory()&&(down&KEY_TOUCH)){
            touchPosition t{};hidTouchRead(&t);inventory_close_touch=t.px>=228&&t.px<310&&t.py>=216&&t.py<232;
        }
        if(controls.inventory()&&((down&KEY_A)||inventory_close_touch)&&!launcher_open&&!auth_open&&!profiles_open&&
            !inspect_open&&!pack_menu.open()&&keyboard.state()==mc::KeyboardState::closed&&
            status.joined_play()&&status.session.pending_packs().empty()){
            if(controls.close_inventory(scene.game)){hud.hide();draw_play_hud();}
            else status.note="Server menu close unavailable";
            down&=~(KEY_A|KEY_TOUCH);held&=~KEY_A;inventory_modifier=0;ui_latch.clear();
        }
        const bool inventory_mode_allowed=controls.inventory()&&!launcher_open&&!auth_open&&!profiles_open&&!inspect_open&&
            !pack_menu.open()&&keyboard.state()==mc::KeyboardState::closed&&!status.world_change&&status.joined_play();
        inventory_modes.sync(inventory_mode_allowed,status.session.connection_generation(),status.session.world_generation(),scene.game.container_id());
        if(!inventory_mode_allowed)pickup_gesture.clear();
        if(controls.inventory()&&(down&KEY_TOUCH)&&!(held&(KEY_L|KEY_R|KEY_X|KEY_Y))&&
           !launcher_open&&!auth_open&&!profiles_open&&!inspect_open&&!pack_menu.open()&&
           keyboard.state()==mc::KeyboardState::closed&&status.joined_play()&&status.session.pending_packs().empty()&&
           !scene.game.merchant_container()&&!scene.game.enchanting_container()){
            touchPosition t{};hidTouchRead(&t);
            if(t.py>=5&&t.py<22&&t.px>=176&&t.px<248){
                inventory_modes.toggle_quick();pickup_gesture.clear();draw_inventory();down&=~KEY_TOUCH;
            }else if(t.px>=252&&t.px<309&&t.py>=5&&t.py<22){
                inventory_modes.cycle_one_spread(scene.game.container_known()&&scene.game.cursor().count>0&&!scene.game.cursor_predicted());
                pickup_gesture.clear();draw_inventory();down&=~KEY_TOUCH;
            }
        }
        if(controls.inventory()&&!inventory_modes.spread()&&(down&KEY_TOUCH)&&!(held&(KEY_L|KEY_R|KEY_X|KEY_Y))&&
            !launcher_open&&!auth_open&&!profiles_open&&!inspect_open&&
            !pack_menu.open()&&keyboard.state()==mc::KeyboardState::closed&&status.joined_play()&&
            status.session.pending_packs().empty()){
            touchPosition t{};hidTouchRead(&t);
            if(t.py<28&&(scene.game.enchanting_container()||scene.game.merchant_container())){
                if(scene.game.enchanting_container())scene.game.request_enchant_option(std::min<size_t>(2,t.px/107));
                else if(t.px<80)scene.game.browse_trade(-1);
                else if(t.px>=240)scene.game.browse_trade(1);
                else scene.game.request_trade_offer(scene.game.trade_browse_index());
                draw_inventory();down&=~KEY_TOUCH;
            }
            mc::inventory_view_into(scene.game,true,controls.container_page(),input_inventory_view);auto& view=input_inventory_view;
            for(size_t i=0;(down&KEY_TOUCH)&&i<view.count;++i){
                const auto& cell=view.cells[i];
                if(t.px<cell.x||t.px>=cell.x+cell.w||t.py<cell.y||t.py>=cell.y+cell.h)continue;
                focus.index=int(i);
                const int button=inventory_modes.button(cell.kind==mc::UiCellKind::craft_output),mode=inventory_modes.click_mode();
                const bool direct_quick=mode==1&&cell.known&&cell.item.count&&scene.game.server_directed_actionable(cell.slot,button,mode);
                const bool direct_ordinary=mode==0&&cell.known&&scene.game.server_directed_actionable(cell.slot,button,0);
                if(!view.server_directed_pending&&!view.server_directed_timeout&&(cell.actionable||direct_quick||direct_ordinary)){
                    const auto conn=status.session.connection_generation(),world=status.session.world_generation();
                    const auto window=scene.game.container_id();
                    const bool gather=pickup_gesture.take(view,cell,window,conn,world,now,!inventory_modes.allow_pickup_all());
                    const bool ok=scene.game.request_click(cell.slot,button,gather?6:mode,!gather&&(mode==1||direct_ordinary));
                    if(scene.game.server_directed_pending())pickup_gesture.clear();
                    else if(!gather)pickup_gesture.arm(view,cell,window,conn,world,now,ok,!inventory_modes.allow_pickup_all());
                    char line[96];std::snprintf(line,sizeof line,"Inventory click window=%ld slot=%d accepted=%u",
                        (long)scene.game.container_id(),cell.slot,unsigned(ok));startup_stage(line);
                }
                draw_inventory();down&=~KEY_TOUCH;break;
            }
        }
        if(controls.inventory()&&(down&(KEY_L|KEY_R|KEY_X|KEY_Y|KEY_B|KEY_DUP|KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT)))pickup_gesture.clear();
        if(controls.inventory()&&(down&KEY_B)&&(held&KEY_ZL)&&!launcher_open&&!auth_open&&!profiles_open&&
           !inspect_open&&!pack_menu.open()&&keyboard.state()==mc::KeyboardState::closed&&status.joined_play()){
            mc::inventory_view_into(scene.game,true,controls.container_page(),input_inventory_view);auto& view=input_inventory_view;
            const int one_or_stack=bool(held&KEY_R)?1:0;
            if(view.cursor_known&&view.cursor.count){
                // Explicit chord throws held cursor; normal taps never drop outside.
                scene.game.request_click(-999,one_or_stack?0:1,0);
            }else if(view.count&&focus.index>=0&&size_t(focus.index)<view.count){
                const auto& cell=view.cells[size_t(focus.index)];
                if(cell.known&&cell.item.count&&(cell.actionable||scene.game.server_directed_actionable(cell.slot,one_or_stack,4)))scene.game.request_click(cell.slot,one_or_stack,4,true);
            }
            draw_inventory();down&=~KEY_B;inventory_modifier=0;
        }
        if(controls.inventory()&&(down&KEY_X)&&(held&KEY_ZL)&&scene.game.container_id()==0&&
           !launcher_open&&!auth_open&&!profiles_open&&!inspect_open&&!pack_menu.open()&&
           keyboard.state()==mc::KeyboardState::closed&&status.joined_play()){
            mc::inventory_view_into(scene.game,true,controls.container_page(),input_inventory_view);auto& view=input_inventory_view;
            if(view.count&&focus.index>=0&&size_t(focus.index)<view.count){
                const auto& cell=view.cells[size_t(focus.index)];
                if(cell.known&&(cell.actionable||scene.game.server_directed_actionable(cell.slot,40,2)))scene.game.request_click(cell.slot,40,2,true);
            }
            down&=~KEY_X;inventory_modifier=0;draw_inventory();
        }
        if(!try_gpu_idle()){
            if(play_input&&!(down&KEY_TOUCH)){
                const u32 edge=down&(KEY_ZL|KEY_ZR|KEY_X|KEY_Y|KEY_DUP);
                if(edge){pending_press=edge;press_until=now+120;press_world=status.session.world_generation();}
            }
            // The GX queue owns VBO resources, not the CPU world or sockets.
            // Continue only established Play work; login transitions and all
            // GPU mutation stay under the real owner fence. Modals suppress movement.
            if(!exit_requested&&status.established_pump()){
                const auto net_tick=svcGetSystemTick();const bool live=status.pump_live_cpu(scene);sync_sound();net_sum+=(svcGetSystemTick()-net_tick)/CPU_TICKS_PER_MSEC;++busy_pumps;
                if(live){scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));mc::Input move{};if(status.session.pending_packs().empty()&&!controls.inventory()&&!auth_open&&!profiles_open&&!inspect_open&&keyboard.state()!=mc::KeyboardState::editing){
                    if(!status.world_change&&!scene.game.dead()&&scene.game.container_id()<=0&&
                       hud.visible&&status.live_loaded&&!launcher_open&&!pack_menu.open()&&!profile_editor.editing()&&
                       !(down&(KEY_START|KEY_SELECT|KEY_X|KEY_Y|KEY_DRIGHT))){
                        move=read_game_input(held,session_menu.input(),seconds);apply_physical_toggle(move);
                        hud.merge_motion(move,touch_motion);
                        hud.movement(move,now);
                        if(!fixture_auto&&!(down&KEY_TOUCH)){bump(down);if(slot_dirty){draw_play_hud();slot_dirty=false;}}
                    }
                    if(fixture_auto&&!status.online_view&&status.live_loaded){const double t=double(now>=fixture_auto_started?now-fixture_auto_started:0)/1000.;move={};move.forward=1.f;move.yaw_delta=float(seconds*8.);move.jump=std::fmod(t,2.)<.2;}
                }busy_ticks+=scene.game.update(seconds,move,scene.query());}
            }
            if(!status.live_view&&hud.visible&&!launcher_open&&!status.active()&&!benchmarking&&
               !scene.visual_probe&&!demo_diagnostics&&!(down&(KEY_TOUCH|KEY_SELECT)))bump(down);
            // Local-only menu opening/chords, never delayed gameplay, network
            // or auth actions. A plain SELECT may open the local menu after the
            // same bounded idle fence even during live Play; L+SELECT inspection
            // remains immediate-only for live worlds.
            if(!auth_open&&!profiles_open&&!inspect_open&&keyboard.state()!=mc::KeyboardState::editing){
                u32 mask=0;
                if(!benchmarking&&!(held&(KEY_L|KEY_X)))mask|=KEY_SELECT;
                if(demo_diagnostics&&!status.live_view){
                    if(benchmarking){if(!(held&KEY_L))mask|=KEY_Y;}
                    else{if(held&KEY_L)mask|=physical_dpad|KEY_SELECT;if(held&KEY_X)mask|=KEY_Y;}
                }
                ui_latch.capture(now,mask,{down,held,0,0,false});
            }
            if(!queue_busy_since){queue_busy_since=now;queue_busy_reported=false;if(queue_busy_events++<4&&!benchmarking&&!fixture_play_trace)startup_stage("owner queue idle refused; resources retained");}
            if(now-queue_busy_since>500&&!queue_busy_reported){queue_busy_reported=true;consoleClear();puts("GPU queue busy. No buffers freed.\nSTART requests safe exit.\nHOME if recovery is needed.");}
            svcSleepThread(10000000);continue;
        }
        if(queue_busy_since){if(queue_busy_events<=4&&!benchmarking&&!fixture_play_trace)startup_stage("owner queue idle recovered");queue_busy_since=0;}
        if(exit_requested)break;
        if(play_input&&pending_press&&!down)down=pending_press;
        pending_press=0;
        // A skin result is applied only on the rendering owner after the
        // actual GPU idle fence, and only to its originating live session.
        const auto skin_epoch=status.session.connection_generation();
        if(skin_generation!=skin_epoch){skin_generation=skin_epoch;failed_skins.clear();skin_check_at=0;}
        if(skin_thread){
            if(!status.live_view||!status.session.active()||skin_job.generation!=skin_epoch||skin_job.world!=status.session.world_generation())skin_job.cancel.store(true);
            if(skin_job.done.load()){
                threadJoin(skin_thread,UINT64_MAX);threadFree(skin_thread);skin_thread=nullptr;
                if(!skin_job.cancel.load()&&status.live_view&&status.session.active()&&skin_job.generation==skin_epoch&&skin_job.world==status.session.world_generation()){
                    if(skin_job.result!=mc::SkinFetch::failed&&scene.actor_skins.install_skin(skin_job.slot,skin_job.pixels,skin_job.request.slim)){
                        scene.player_skin_keys[skin_job.slot]=skin_job.key;
                        startup_stage(skin_job.result==mc::SkinFetch::cached?"Player skin cache verified and atlas activated":"Player skin HTTPS verified and atlas activated");
                    }else{if(failed_skins.size()<128)failed_skins.insert(skin_job.key);startup_stage("Player skin unavailable; default model retained");}
                }
                skin_check_at=0;
            }
        }
        const bool pack_was_open=pack_menu.open()||server_pack_thread||server_model_thread;
        // A server removal/replacement is authoritative. Rebuild at the GPU
        // idle owner boundary, never leave an old server overlay active.
        const auto& pack_states=status.session.pack_states();
        auto is_current=[&](const mc::PackTicket& t){
            return std::any_of(pack_states.begin(),pack_states.end(),[&](const auto& p){return same_pack(t,p.ticket);});
        };
        if(status.live_view&&status.session.active()&&pack_audio_epoch!=status.session.connection_generation()){
            pack_audio_epoch=status.session.connection_generation();cue_audio.silence_active();official_audio.set_overlay(scene.local_pack_sounds);
        }
        if(!status.live_view||!status.session.active()){
            if(server_pack_epoch||pack_audio_epoch){cue_audio.silence_active();official_audio.set_overlay({});pack_audio_epoch=0;}
            server_pack_layers.clear();server_pack_base={};server_pack_epoch=0;
            if(server_pack_thread)server_pack_job.progress.cancel.store(true);
            if(server_model_thread)server_model_job.progress.cancel=true;
            server_model_owner.clear();
        }else if(server_model_owner.initialized()&&!server_model_owner.current(pack_states,status.session.connection_generation())){
            if(server_model_thread)server_model_job.progress.cancel=true;
            status.note="Server model stack changed; reconnect to restore verified visuals";status.stop_to_demo(scene);server_model_owner.clear();
        }else if(server_pack_epoch){
            auto end=std::remove_if(server_pack_layers.begin(),server_pack_layers.end(),[&](const auto& l){return !is_current(l.ticket);});
            if(end!=server_pack_layers.end()){
                server_pack_layers.erase(end,server_pack_layers.end());
                if(!rebuild_server_packs()){status.note="Server resource rollback failed";status.stop_to_demo(scene);}
                else{
                    scene.texture_status=server_pack_layers.empty()?(server_pack_base.tiles.empty()?"":"Local pack restored"):"Server resources active";
                    startup_stage("Server resource pack removal applied");
                }
            }
        }
        if(server_model_thread){
            hud.hide();auto& job=server_model_job;
            const bool current=status.session.active()&&status.session.state()==mc::State::config&&!scene.dimension_known&&scene.world.sections().empty()&&
                is_current(server_model_pending)&&server_model_owner.initialized();
            touchPosition t{};if(down&KEY_TOUCH)hidTouchRead(&t);
            if(!current||(down&KEY_B)||((down&KEY_TOUCH)&&t.py>=184))job.progress.cancel=true;
            if(job.done.load(std::memory_order_acquire)&&(!current||job.progress.cancel.load()||job.result!=mc::NativeServerModelStatus::ready_for_owner||try_gpu_idle())){
                threadJoin(server_model_thread,UINT64_MAX);threadFree(server_model_thread);server_model_thread=nullptr;
                bool applied=false,destructive_failure=false;
                const auto names=mc::effective_resource_packs(session_menu.settings());
                if(current&&job.matches_selection(active_instance,status.session.connection_generation(),instance_packages(active_instance),names,server_model_owner.local_digest(),true,true)&&
                   server_model_owner.candidate_current(job.candidate,job.server,status.session.pack_states(),status.session.connection_generation(),names,true,true)){
                    const auto result=scene.replace_config_visuals(job.candidate.visuals,job.candidate.direct_base,std::move(job.prepared));
                    if(result==Scene::VisualOwnerSwap::applied){
                        // Exactly one new ticket: both native GPU owner and
                        // actual resource stack must agree before loaded ACK.
                        applied=status.session.applied_pack(server_model_pending,job.server.back().state.offer.sha1,++server_catalog_generation)&&
                            server_model_owner.commit_after_ack(job.server,status.session.pack_states());
                        destructive_failure=!applied;
                        if(applied){scene.texture_status="Server full-model resources active";startup_stage("Verified cached server model stack activated");}
                    }else destructive_failure=result==Scene::VisualOwnerSwap::restoration_required;
                }
                if(!applied){
                    if(current&&job.result==mc::NativeServerModelStatus::cache_miss&&status.has_last_endpoint&&
                       server_model_review.capture(job,active_instance_generation(),mc::endpoint_text(status.last_endpoint))){
                        launcher.server_model_review_available=true;launcher.server_model_review_endpoint=server_model_review.endpoint;
                        launcher.server_model_review_layers=unsigned(server_model_review.layers.size());
                    }
                    if(current)status.session.failed_pack(server_model_pending,job.progress.cancel.load()?mc::PackResponse779::discarded:mc::PackResponse779::failed_reload);
                    if(destructive_failure){status.note="Server model owner swap failed; reconnect to restore local resources";status.stop_to_demo(scene);server_model_owner.clear();}
                    else if(server_model_owner.active.empty())server_model_owner.clear();
                    startup_stage(job.result==mc::NativeServerModelStatus::cache_miss?"Server model cache missing; offline projection required":"Server model activation refused");
                }
                job.candidate={};job.prepared.reset();job.server.clear();pack_menu.clear();pack_menu_text.clear();consoleClear();
                status.pump(scene);gspWaitForVBlank();continue;
            }
            const auto text=std::string("Server full-model resources\nChecking verified prepared cache\n\nNo new model generation during join\n\n[B Cancel / tap bottom]\n");
            if(text!=pack_menu_text){consoleClear();printf("%s",text.c_str());pack_menu_text=text;}
            status.pump(scene);gspWaitForVBlank();continue;
        }
        if(server_pack_thread){
            hud.hide();
            auto& j=server_pack_job;
            bool current=is_current(j.request.ticket)&&status.session.active();
            touchPosition t{};if(down&KEY_TOUCH)hidTouchRead(&t);
            if(!current||(down&KEY_B)||((down&KEY_TOUCH)&&t.py>=184))j.progress.cancel.store(true);
            if(j.done.load()){
                threadJoin(server_pack_thread,UINT64_MAX);threadFree(server_pack_thread);server_pack_thread=nullptr;
                if(current){
                    const auto state=j.progress.state.load();
                    bool ok=false;
                    if(state==mc::ResourceState::complete&&!j.progress.cancel.load()){
                        if(status.session.downloaded_pack(j.request.ticket,j.archive)){
                            if(!server_model_owner.initialized()&&j.projected&&j.report.other==0&&j.report.unsupported==0&&scene.vanilla_assets){
                                server_pack_layers.push_back({j.request.ticket,std::move(j.patch),std::move(j.icons),std::move(j.sounds)});
                                if(rebuild_server_packs()){
                                    ok=status.session.applied_pack(j.request.ticket,j.archive.verified_sha1(),++server_catalog_generation);
                                    if(ok){scene.texture_status="Server resources active";startup_stage("Server resource pack activated");}
                                }
                                if(!ok){
                                    server_pack_layers.pop_back();
                                    if(!rebuild_server_packs()){status.note="Resource rollback failed";status.stop_to_demo(scene);}
                                }
                            }
                            if(!ok&&start_server_model(j.request.ticket,j.archive.verified_sha256()))ok=true; // pending model worker, no loaded ACK
                            if(!ok){status.session.failed_pack(j.request.ticket,mc::PackResponse779::failed_reload);startup_stage("Server resource pack failed reload (unsupported assets or activation failure)");}
                        }
                    }else{
                        status.session.failed_pack(j.request.ticket,j.progress.cancel.load()?mc::PackResponse779::discarded:mc::PackResponse779::failed_download);
                        startup_stage("Server resource pack download failed or cancelled");
                    }
                }
                j.archive.clear();j.patch={};j.icons.clear();j.sounds.clear();j.path.clear();j.base.clear();pack_menu.clear();pack_menu_text.clear();consoleClear();
                status.pump(scene);gspWaitForVBlank();continue;
            }
            const auto total=j.progress.total.load();
            const auto text=std::string("Server resource pack\nDownloading / validating\n\nReceived ")+std::to_string(j.progress.bytes.load())+(total?" / "+std::to_string(total):"")+" bytes\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n[B Cancel / tap bottom]\n";
            if(text!=pack_menu_text){consoleClear();printf("%s",text.c_str());pack_menu_text=text;}
            status.pump(scene);gspWaitForVBlank();continue;
        }
        if(pack_menu.sync(status.session.pending_packs())){
            hud.hide();
            if(!pack_was_open){controls.reset();ui_latch.clear();pack_menu_text.clear();consoleClear();}
            const auto ticket=*pack_menu.ticket();
            touchPosition t{};if(down&KEY_TOUCH)hidTouchRead(&t);
            // Console rows are 8 pixels high; separate touch actions.
            if(down&KEY_TOUCH){if(t.py>=88&&t.py<112)down=KEY_A;else if(t.py>=112&&t.py<136)down=KEY_Y;else if(t.py>=136&&t.py<160)down=KEY_B;}
            if((down&KEY_B)){
                status.session.decline_pack(ticket);pack_menu.clear();pack_menu_text.clear();consoleClear();
            }else if((down&(KEY_A|KEY_Y))||pack_policy(false)){
                if(down&KEY_Y)pack_policy(true);
                auto it=std::find_if(pack_states.begin(),pack_states.end(),[&](const auto& p){return same_pack(p.ticket,ticket);});
                if(it!=pack_states.end()){
                    auto offer=*it;
                    if(status.session.accept_pack(ticket)){
                        if(server_pack_epoch!=ticket.session_generation){
                            server_pack_layers.clear();server_pack_base=scene.local_texture_patch;server_pack_epoch=ticket.session_generation;
                        }
                        auto& j=server_pack_job;j.request=std::move(offer);j.base=scene.base_vft_path;
                        j.generated=bool(scene.native_pack_catalog);j.generated_catalog=j.generated?*scene.native_pack_catalog:mc::NativePackCatalog{};
                        j.archive.clear();j.patch={};j.icons.clear();j.sounds.clear();j.report={};j.path.clear();j.projected=false;
                        j.progress.cancel.store(false);j.progress.bytes.store(0);j.progress.error.store(mc::ResourceError::none);j.progress.state.store(mc::ResourceState::working);j.done.store(false);
                        server_pack_thread=threadCreate([](void* arg){static_cast<mc::LauncherServerPackJob*>(arg)->run();},&j,96*1024,0x33,0,false);
                        if(!server_pack_thread){status.session.failed_pack(ticket,mc::PackResponse779::failed_download);startup_stage("Resource pack worker unavailable");}
                        pack_menu.clear();pack_menu_text.clear();consoleClear();
                    }else {
                        if(!status.session.failed_pack(ticket,mc::PackResponse779::invalid_url))status.session.decline_pack(ticket);
                        pack_menu.clear();pack_menu_text.clear();
                    }
                }
            }
            if(pack_menu.open()){auto text=pack_menu.console();if(text!=pack_menu_text){consoleClear();printf("%s",text.c_str());pack_menu_text=std::move(text);}}
            status.pump(scene);sync_sound();gspWaitForVBlank();continue;
        }
        if(pack_was_open){pack_menu_text.clear();consoleClear();}
        bool replayed_ui=false;mc::UiEdge ui_edge{};
        if(!down&&ui_latch.take(now,ui_edge)){down=ui_edge.down;held=ui_edge.held;replayed_ui=true;}
        else if(down)ui_latch.clear();
        if(pending_adapt>=0){scene.adapt(pending_adapt);pending_adapt=-1.;}
        if(!launcher_open&&launcher.page==mc::LaunchPage::connecting&&!status.live_view&&!status.active()){
            launcher_open=launcher_dirty=paint_landscape=true;
            launcher.connection_error(status.note,status.has_last_endpoint?mc::endpoint_text(status.last_endpoint):"",status.has_last_endpoint);
            controls.reset();ui_latch.clear();down=0;
        }
        // Only a local idle demo can enter the launcher. Established sessions
        // retain their own pause, resource review, chat and inventory routing.
        if(!launcher_open && (down&KEY_SELECT) && !(held&KEY_L) && !benchmarking &&
           !profiles_open && !status.live_view && !status.active() && !inspect_open &&
           !scene.visual_probe && !profile_editor.editing() && keyboard.state()==mc::KeyboardState::closed){
            if(save_sandbox_now()){
                sandbox_active=false;launcher_open=true;demo_diagnostics=false;paint_landscape=true;launcher_dirty=true;
                launcher.page=mc::LaunchPage::home;launcher.focus=0;launcher.resumed=true;
                launcher.notice.clear();controls.reset();ui_latch.clear();down=0;
            }else{status.note="Sandbox save failed; world retained";down=0;draw_play_hud();}
        }
        if(launcher_open){
            using Action=mc::LaunchAction;
            using Page=mc::LaunchPage;
            if(catalog_thread&&catalog_probe.done.load(std::memory_order_acquire)){
                threadJoin(catalog_thread,UINT64_MAX);threadFree(catalog_thread);catalog_thread=nullptr;launcher.catalog_checking=false;
                displayed_assets=std::move(catalog_probe.runtime);display_runtime_assets();refresh_installed_versions();
                mc::append_maintenance_event(maintenance_path,displayed_assets.managed?mc::MaintenanceEvent::catalog_verified:launcher.catalog_present?mc::MaintenanceEvent::catalog_legacy_candidate:mc::MaintenanceEvent::catalog_unavailable,displayed_assets.managed?displayed_assets.bound_states:0);
                if(launcher.notice=="Checking saved game resources")launcher.notice=launcher.catalog_present?"Verified game data ready":"Install game resources before playing";
                launcher_dirty=true;
            }
            const auto info=auth_worker?auth_worker->snapshot():mc::AuthSnapshot{};
            const auto account=info.status;
            const bool restoring=info.cancel&&mc::account::saved();
            launcher_dirty|=launcher.restoring!=restoring;
            launcher.restoring=restoring;
            launcher.player_name=info.has_profile&&account==mc::AuthStatus::ready?info.profile.name.data():"";
            launcher_dirty|=launcher.signed_in!=(account==mc::AuthStatus::ready)||
                           launcher.failed!=(account==mc::AuthStatus::failed);
            launcher.signed_in=account==mc::AuthStatus::ready;
            launcher.failed=account==mc::AuthStatus::failed;
            launcher.account_present[launcher.active_account]=mc::account::saved();
            if(launcher.signed_in&&launcher.account_labels[launcher.active_account]!=launcher.player_name){launcher.account_labels=mc::account::slot_labels();launcher_dirty=true;}
            if(projection_thread&&projection_job.done.load()){
                threadJoin(projection_thread,UINT64_MAX);threadFree(projection_thread);projection_thread=nullptr;
                launcher.texture_projection_busy=false;
                mc::append_maintenance_event(maintenance_path,projection_job.ok&&projection_job.instance==active_instance?mc::MaintenanceEvent::pack_projection_ready:mc::MaintenanceEvent::pack_projection_failed);
                if(projection_job.ok&&projection_job.instance==active_instance){
                    const auto& report=projection_job.install.report;
                    launcher.texture_full_model=true;launcher.texture_candidate=projection_job.filenames.back();
                    if(launcher.pack_stack_review){launcher.pack_stack_candidate=projection_job.filenames;launcher.pack_stack_review_ready=true;}
                    launcher.texture_changed=report.candidate_textures;launcher.texture_models=report.candidate_models+report.candidate_blockstates+report.candidate_items;
                    launcher.texture_skipped=report.nonvisual_entries+report.unknown_entries;
                    launcher.texture_audio_status=projection_job.sounds_ready?std::to_string(projection_job.sounds.applied)+" effects; "+std::to_string(projection_job.sounds.unsupported)+" unsupported": "Optional pack sound preparation unavailable";
                    launcher.notice="Verified projection; review before selecting";
                }else{launcher.page=launcher.pack_stack_review?Page::local_pack_stack:Page::packages;launcher.texture_candidate.clear();launcher.pack_stack_review_ready=false;
                    launcher.notice=projection_job.progress.cancel.load()?"Projection cancelled":
                        "Projection refused; repair game resources or pack";}
                launcher_dirty=true;
            }
            if(instance_thread&&instance_job.done.load()){
                threadJoin(instance_thread,UINT64_MAX);threadFree(instance_thread);instance_thread=nullptr;
                using Op=mc::MaintenanceOperation;
                const auto op=instance_job.operation;
                if(op!=Op::repair_certificates&&op!=Op::clear_source_cache&&op!=Op::obsolete_cleanup&&op!=Op::update_history)refresh_instances();
                if(op==Op::list_exports||op==Op::export_instance||op==Op::import_instance){
                    if(instance_job.ok){launcher.instance_exports=std::move(instance_job.exports);launcher.export_selected=launcher.instance_exports.empty()?0:std::min(launcher.export_selected,launcher.instance_exports.size()-1);}
                }
                refresh_storage();launcher.source_cache_bytes=mc::native_source_cache_bytes("sdmc:/voxellink-downloads");
                launcher.obsolete_catalogs=inspect_obsolete_catalogs();
                if(op==Op::update_history&&instance_job.ok){launcher.update_history=std::move(instance_job.updates);launcher.update_history_selected=0;}
                mc::append_maintenance_event(maintenance_path,!instance_job.ok?mc::MaintenanceEvent::instance_failed:
                    op==Op::repair_certificates?mc::MaintenanceEvent::certificates_repaired:
                    op==Op::clear_source_cache?mc::MaintenanceEvent::source_cache_cleared:
                    op==Op::obsolete_cleanup?mc::MaintenanceEvent::obsolete_catalogs_cleared:
                    op==Op::update_history?mc::MaintenanceEvent::update_history_checked:mc::MaintenanceEvent::instance_changed);
                launcher.notice=instance_job.ok?instance_job.success_text():instance_job.failure_text();
                if(op==Op::obsolete_cleanup&&instance_job.ok)launcher.notice=std::to_string(instance_job.removed.count)+" removed; "+std::to_string(instance_job.removed.protected_count)+" pack bases retained";
                if(op==Op::repair_certificates&&resume_after_certificate_repair){
                    if(instance_job.ok)restore_selected_account(repair_clock_offset);
                    resume_after_certificate_repair=false;
                }
                launcher_dirty=true;
            }
            if(update_thread&&update_job.progress.state.load()!=mc::ResourceState::working){
                threadJoin(update_thread,UINT64_MAX);threadFree(update_thread);update_thread=nullptr;
                launcher.update_busy=false;launcher.update_bytes=update_job.progress.bytes.load();
                mc::append_maintenance_event(maintenance_path,update_job.progress.state.load()!=mc::ResourceState::complete?mc::MaintenanceEvent::update_failed:
                    update_job.staging?mc::MaintenanceEvent::update_staged:mc::MaintenanceEvent::update_checked);
                if(update_job.staging){
                    launcher.update_staged=update_job.progress.state.load()==mc::ResourceState::complete&&!update_job.staged.empty();
                    launcher.notice=launcher.update_staged?"Verified CIA saved to voxellink-updates; exit and use your CIA manager":
                        update_job.progress.state.load()==mc::ResourceState::cancelled?"Update cancelled":mc::resource_error_text(update_job.progress.error.load());
                }else{
                    launcher.update_available=update_job.result==mc::AppUpdateCheck::available;
                    launcher.update_tag=update_job.release.tag;
                    launcher.update_total=update_job.release.size;
                    launcher.notice=update_job.result==mc::AppUpdateCheck::available?"New stable release available":
                        update_job.result==mc::AppUpdateCheck::current?"This build is current or newer":
                        update_job.result==mc::AppUpdateCheck::no_release?"No published stable release":
                        update_job.result==mc::AppUpdateCheck::cancelled?"Update check cancelled":
                        "No verified update: "+std::string(mc::resource_error_text(update_job.progress.error.load()));
                }
                launcher_dirty=true;
            }
            if(update_thread){launcher.update_bytes=update_job.progress.bytes.load();launcher.update_total=update_job.progress.total.load();}
            if(offline_model_thread&&offline_model_job.done.load(std::memory_order_acquire)){
                threadJoin(offline_model_thread,UINT64_MAX);threadFree(offline_model_thread);offline_model_thread=nullptr;
                launcher.server_model_review_busy=false;
                const bool current=server_model_review.matches(active_instance,active_instance_generation(),instance_packages(active_instance),mc::effective_resource_packs(session_menu.settings()));
                if(current&&offline_model_job.result==mc::NativeServerModelStatus::prepared_offline&&!offline_model_job.progress.cancel.load()){
                    launcher.notice="Model cache prepared; reconnect explicitly";launcher.server_model_review_available=false;server_model_review.clear();
                    startup_stage("Explicit disconnected server model cache prepared and verified");
                }else launcher.notice=!current?"Old cache review expired":offline_model_job.progress.cancel.load()?"Offline preparation cancelled":"Model cache preparation refused; existing files retained";
                offline_model_job.candidate={};offline_model_job.prepared.reset();offline_model_job.server.clear();launcher_dirty=true;
            }
            if(offline_model_thread){launcher.server_model_review_step=offline_model_job.progress.bytes.load();launcher.server_model_review_total=offline_model_job.progress.total.load();}
            if(version_thread&&version_job.done.load(std::memory_order_acquire)){
                threadJoin(version_thread,UINT64_MAX);threadFree(version_thread);version_thread=nullptr;
                const auto state=version_job.progress.state.load();
                if(!version_job.fabric_game.empty()){
                    launcher.fabric_loader_busy=launcher.fabric_api_busy=false;
                    const bool current=version_job.instance==active_instance&&version_job.generation==active_instance_generation()&&launcher.fabric_editor.active&&launcher.fabric_editor.draft.target_game==version_job.fabric_game;
                    if(current&&(state==mc::ResourceState::complete||version_job.used_cache)){
                        if(version_job.fabric_api_catalog){launcher.fabric_apis=std::move(version_job.fabric_apis);launcher.fabric_api_target=version_job.fabric_game;}
                        else{launcher.fabric_loaders=std::move(version_job.fabric_loaders);launcher.fabric_loader_target=version_job.fabric_game;}
                        launcher.fabric_selected=0;
                        launcher.notice=version_job.used_cache?"Offline cached loader list; not refreshed":version_job.fabric_api_catalog?"Fabric API metadata verified":"Official Fabric loader list updated";
                    }else launcher.notice=!current?"Old target result discarded":state==mc::ResourceState::cancelled?"Metadata request cancelled":mc::resource_error_text(version_job.progress.error.load());
                }else{
                    launcher.version_busy=false;launcher.version_bytes=version_job.progress.bytes.load();
                    mc::append_maintenance_event(maintenance_path,state==mc::ResourceState::complete?mc::MaintenanceEvent::version_refresh:mc::MaintenanceEvent::version_failed);
                    if(state==mc::ResourceState::complete){
                        launcher.versions=std::move(version_job.versions);refresh_installed_versions();launcher.version_selected=0;launcher.notice="Official version catalog updated";
                    }else launcher.notice=state==mc::ResourceState::cancelled?"Version refresh cancelled":mc::resource_error_text(version_job.progress.error.load());
                }
                launcher_dirty=true;
            }
            if(version_thread)launcher.version_bytes=version_job.progress.bytes.load();
            if(fabric_audit_thread&&fabric_audit_job.progress.state.load()!=mc::ResourceState::working){
                threadJoin(fabric_audit_thread,UINT64_MAX);threadFree(fabric_audit_thread);fabric_audit_thread=nullptr;
                launcher.fabric_audit_busy=false;
                const auto state=fabric_audit_job.progress.state.load();
                if(state==mc::ResourceState::complete&&fabric_audit_job.instance==active_instance&&fabric_audit_job.generation==active_instance_generation()&&fabric_audit_job.profile==session_menu.fabric()){
                    launcher.fabric_audit=std::move(fabric_audit_job.report);launcher.fabric_audit_ready=true;launcher.fabric_audit_offset=0;
                    launcher.fabric_readiness=launcher.fabric_audit.identity_complete?"Exact archive identity captured; native gameplay not qualified":"Missing or invalid active archive identity";
                    launcher.notice="Inert compatibility audit complete";
                }else{launcher.fabric_audit_ready=false;launcher.notice=state==mc::ResourceState::cancelled?"Audit cancelled":"Fabric audit unavailable or stale";}
                launcher_dirty=true;
            }
            if(fabric_audit_thread){launcher.fabric_audit_step=fabric_audit_job.progress.bytes.load();launcher.fabric_audit_total=fabric_audit_job.progress.total.load();}
            if(sound_thread&&sound_job.done.load()){
                threadJoin(sound_thread,UINT64_MAX);threadFree(sound_thread);sound_thread=nullptr;
                launcher.sound_library_busy=false;launcher.sound_library_bytes=sound_job.progress.bytes.load();launcher.sound_library_total=sound_job.progress.total.load();
                mc::append_maintenance_event(maintenance_path,sound_job.progress.state==mc::ResourceState::complete?mc::MaintenanceEvent::sound_library_ready:mc::MaintenanceEvent::sound_library_failed,sound_job.progress.state==mc::ResourceState::complete?sound_job.report.installed_files:0);
                if(sound_job.progress.state.load()==mc::ResourceState::complete){
                    launcher.sound_library_available=sound_job.report.installed_files;
                    official_audio_count=official_audio.load("sdmc:/voxellink-downloads");
                    launcher.notice="Verified "+std::to_string(sound_job.report.installed_files)+" nonmusical effect files";
                }else launcher.notice=sound_job.progress.state.load()==mc::ResourceState::cancelled?"Sound install cancelled; verified files retained":mc::resource_error_text(sound_job.progress.error.load());
                launcher_dirty=true;
            }
            if(sound_thread){launcher.sound_library_bytes=sound_job.progress.bytes.load();launcher.sound_library_total=sound_job.progress.total.load();}
            if(now-last_sound_preload>=1000){last_sound_preload=now;if(!sound_thread&&!resource_thread)official_audio.preload_extended();}
            launcher.sound_library_cached=official_audio.extended_cached();
            if(resource_thread&&install_job.done.load()){
                threadJoin(resource_thread,UINT64_MAX);threadFree(resource_thread);resource_thread=nullptr;
                official_audio_count=official_audio.load("sdmc:/voxellink-downloads");
                launcher.resource_state=resource_progress.state.load();
                if(install_job.runtime_checked)displayed_assets=std::move(install_job.runtime);
                display_runtime_assets();refresh_installed_versions();
                refresh_storage();launcher.source_cache_bytes=mc::native_source_cache_bytes("sdmc:/voxellink-downloads");
                launcher.obsolete_catalogs=inspect_obsolete_catalogs();
                mc::append_maintenance_event(maintenance_path,install_job.native_ready?mc::MaintenanceEvent::install_ready:mc::MaintenanceEvent::install_failed,
                    install_job.native_ready?install_job.bound_states:unsigned(resource_progress.error.load()));
                launcher.notice=install_job.native_ready?(!install_job.version_metadata_ready?"Native resources ready; version metadata incomplete":install_job.optional_audio_ready?"Native resources ready; "+std::to_string(install_job.bound_states)+" block states":"Native game data ready; optional sounds incomplete"):
                    launcher.resource_state==mc::ResourceState::cancelled?"Installation cancelled":mc::resource_error_text(resource_progress.error.load());
                launcher_dirty=true;
            }
            if(inspect_thread&&inspect_job.done.load(std::memory_order_acquire)){
                threadJoin(inspect_thread,UINT64_MAX);threadFree(inspect_thread);inspect_thread=nullptr;
                launcher.native_mod_inspect_busy=false;
                launcher.native_mod_inspect_ready=inspect_job.instance==active_instance&&inspect_job.progress.state==mc::ResourceState::complete;
                launcher.native_mod_inspect_report=launcher.native_mod_inspect_ready?inspect_job.report:mc::NativeModAssetReport{};
                launcher.notice=launcher.native_mod_inspect_ready?"Static data inspection complete; Java not executed":
                    inspect_job.progress.state==mc::ResourceState::cancelled?"Inspection cancelled":"Archive data unsupported or invalid";
                launcher_dirty=true;
            }
            if(inspect_thread){launcher.native_mod_inspect_step=inspect_job.progress.bytes.load();launcher.native_mod_inspect_total=inspect_job.progress.total.load();}
            if(store_thread&&store_job.done.load(std::memory_order_acquire)){
                threadJoin(store_thread,UINT64_MAX);threadFree(store_thread);store_thread=nullptr;
                launcher.store_busy=false;
                const auto state=store_job.progress.state.load();
                if(store_job.operation==3||store_job.operation==4)mc::append_maintenance_event(maintenance_path,state==mc::ResourceState::complete?mc::MaintenanceEvent::package_archives_verified:mc::MaintenanceEvent::package_archives_failed);
                if(store_job.instance!=active_instance)launcher.notice="Package task ended in another profile";
                else if(state==mc::ResourceState::complete){
                    if(store_job.operation==1){
                        launcher.store_projects=std::move(store_job.projects);launcher.store_selected=0;
                        launcher.notice="Select a project to view a file";
                    }else if(store_job.operation==2||store_job.operation==5){
                        if(store_job.update_current){
                            launcher.page=Page::package_actions;launcher.notice="This package version is current";
                        }else{
                            launcher.store_kind=store_job.kind;launcher.store_file=std::move(store_job.file);
                            launcher.store_install_plan=std::move(store_job.install_plan);
                            launcher.store_dependency_checked=store_job.dependency_checked;
                            launcher.store_dependency_note=std::move(store_job.dependency_note);
                            launcher.store_update_mode=store_job.update_mode;
                            launcher.page=Page::store_confirm;launcher.store_bytes=0;
                            launcher.notice=launcher.store_kind==mc::StoreKind::mod&&!launcher.store_dependency_checked?
                                "Required dependency plan not resolved":store_job.update_mode?"Review and download updated archive":"Review and download archive";
                        }
                    }else if(store_job.operation==4){
                        launcher.store_bytes=store_job.progress.bytes.load();
                        launcher.notice="Files and inert overrides verified; no Java runtime";
                    }else{
                        launcher.store_bytes=store_job.progress.bytes.load();
                        launcher.notice=store_job.kind==mc::StoreKind::mod?"Dependency archives verified; not executable":"Archive verified; not activated";
                        std::vector<std::string> review_stack;bool stack_review_needed=false;
                        if(store_job.update_mode){
                            // The worker returned exact SHA-verified identities.
                            // The main thread writes only bounded enablement
                            // markers, never rehashes archives or executes Java.
                            std::string root=instance_packages(active_instance);
                            const auto source=std::find_if(store_job.packages_before.begin(),store_job.packages_before.end(),[&](const auto& pkg){
                                return pkg.filename==store_job.update_filename&&pkg.store_identity_verified&&
                                    pkg.store_project==store_job.update_identity.project&&pkg.store_version==store_job.update_identity.version;
                            });
                            const bool source_ok=source!=store_job.packages_before.end();
                            const bool activate=source_ok&&source->enabled;
                            auto marker_plan=mc::plan_store_activation(store_job.file,store_job.kind,store_job.install_plan,
                                store_job.packages_before,store_job.packages_after,true,activate);
                            if(!source_ok)marker_plan.error=mc::StoreActivationError::missing_receipt;
                            const auto prior_settings=session_menu.settings();
                            const auto old_stack=mc::effective_resource_packs(prior_settings);
                            const bool stack_affected=std::any_of(old_stack.begin(),old_stack.end(),[&](const auto& name){
                                return std::any_of(marker_plan.superseded.begin(),marker_plan.superseded.end(),[&](const auto& obsolete){return mc::same_pack_name(name,obsolete);});
                            });
                            bool suspended=false;
                            if(marker_plan.error==mc::StoreActivationError::none&&stack_affected){
                                auto next=prior_settings;
                                const bool safe_preview=!scene.local_override_active()||
                                    (server_pack_layers.empty()&&scene.restore_local_texture_preview());
                                suspended=safe_preview&&mc::set_resource_packs(next,{})&&mc::save_local_settings(settings_path,next)&&session_menu.set_settings(next);
                                if(suspended){local_settings=next;sync_texture_selection();launcher.pack_stack.clear();launcher.selected_texture.clear();}
                                else marker_plan.error=mc::StoreActivationError::invalid;
                            }
                            auto marker_write=+[](void* context,const std::string& filename,bool enabled){
                                return mc::set_package_enabled(*static_cast<std::string*>(context),filename,enabled);
                            };
                            auto outcome=mc::apply_store_activation(marker_plan,marker_write,&root);
                            if(outcome.applied){
                                if(!mc::finish_store_transaction(root)){outcome.applied=false;outcome.rollback_ok=mc::recover_store_transaction(root);}
                            }else outcome.rollback_ok=mc::recover_store_transaction(root);
                            package_recovery_ok=outcome.applied||outcome.rollback_ok;
                            mc::append_maintenance_event(maintenance_path,outcome.applied?mc::MaintenanceEvent::package_update_applied:mc::MaintenanceEvent::package_update_not_applied);
                            if(!package_recovery_ok)sync_texture_selection();
                            if(outcome.applied){
                                launcher.notice=activate?"Verified archive update; older versions disabled":"Updated archive stored disabled; active set unchanged";
                                if(suspended){
                                    const auto replacement=mc::store_destination_name(store_job.file,store_job.kind);
                                    for(const auto& name:old_stack){
                                        const bool replaced=std::any_of(marker_plan.superseded.begin(),marker_plan.superseded.end(),[&](const auto& old){return mc::same_pack_name(name,old);});
                                        const auto candidate=replaced&&store_job.kind==mc::StoreKind::resourcepack?replacement:replaced?std::string{}:name;
                                        if(!candidate.empty()&&std::none_of(review_stack.begin(),review_stack.end(),[&](const auto& existing){return mc::same_pack_name(candidate,existing);}))review_stack.push_back(candidate);
                                    }
                                    stack_review_needed=true;launcher.notice="Updated archive verified; review local pack order";
                                }
                            }else{
                                launcher.notice=outcome.rollback_ok?"Update not applied; new archives retained disabled":"Update incomplete; inspect package enablement";
                                if(suspended){
                                    if(outcome.rollback_ok&&mc::save_local_settings(settings_path,prior_settings)&&session_menu.set_settings(prior_settings)){
                                        local_settings=prior_settings;sync_texture_selection();launcher.pack_stack=old_stack;
                                        launcher.selected_texture=old_stack.empty()?std::string{}:old_stack.back();
                                    }else{
                                        review_stack=old_stack;stack_review_needed=true;launcher.notice="Stack paused; review archives before activation";
                                    }
                                }
                            }
                        }
                        mc::scan_packages(instance_packages(active_instance),launcher.packages,false);
                        if(stack_review_needed){
                            const auto message=launcher.notice;launcher.open_pack_stack();launcher.pack_stack_candidate=std::move(review_stack);launcher.notice=message;
                        }
                        launcher.retired_packages.clear();launcher.retired_package_selected=0;launcher.retired_package_instance=active_instance;
                        mc::list_retired_packages(instance_packages(active_instance),launcher.retired_packages);
                    }
                }else if(state==mc::ResourceState::cancelled)launcher.notice="Cancelled";
                else {
                    auto err=store_job.progress.error.load();
                    launcher.notice=!store_job.dependency_note.empty()?store_job.dependency_note:err==mc::ResourceError::none?"No matching compatible file or invalid metadata":mc::resource_error_text(err);
                }
                if(store_job.instance==active_instance&&store_job.operation==3){
                    package_recovery_ok=mc::recover_store_transaction(instance_packages(active_instance));
                    if(!package_recovery_ok){sync_texture_selection();launcher.notice="Package recovery pending; local packs paused";}
                }
                refresh_storage();launcher_dirty=true;
            }
            if(store_thread)launcher.store_bytes=store_job.progress.bytes.load();
            launcher.resource_state=resource_thread?mc::ResourceState::working:resource_progress.state.load();
            launcher.resource_generating=bool(resource_thread)&&install_job.phase.load()==mc::InstallPhase::project_assets;
            launcher.resource_bytes=resource_progress.bytes.load();
            launcher.resource_total=resource_progress.total.load()?resource_progress.total.load():mc::resource_total_bytes;
            if(launcher.resource_generating&&launcher.page==Page::resources)launcher.notice="Generating native models and gameplay tables";
            if(resource_thread&&install_job.phase.load()==mc::InstallPhase::version_metadata&&launcher.page==Page::resources)launcher.notice="Verifying selected version metadata";
            if(resource_thread&&install_job.phase.load()==mc::InstallPhase::optional_audio&&launcher.page==Page::resources)launcher.notice="Installing optional sound effects";
            launcher.official_audio_count=official_audio_count;
            if(browser_thread&&browser_job.done.load(std::memory_order_acquire)){
                threadJoin(browser_thread,UINT64_MAX);threadFree(browser_thread);browser_thread=nullptr;
                launcher.server_probe_busy=false;launcher.server_probe_id.clear();
                if(!browser_job.cancel.load()&&browser_job.instance==active_instance){
                    auto result=browser_job.result;
                    launcher.notice=result.ok?mc::ui_safe_line(result.status.version_name,28)+(result.latency>=0?" / "+std::to_string(result.latency)+" ms":" / no ping"):"Server status unavailable";
                    launcher.server_check(browser_job.id,std::move(result));
                }
                launcher_dirty=true;
            }
            const auto before=launcher.page;
            const auto action=launcher.scan(down);
            using Task=mc::LauncherTask;
            if(catalog_thread&&(action==Action::connect||action==Action::retry_connection||action==Action::download_resources||
               action==Action::review_texture||action==Action::review_pack_stack||action==Action::clear_source_cache||action==Action::clear_obsolete_catalogs||
               action==Action::download_sound_starter||action==Action::download_sound_full)){
                launcher.page=before;launcher.notice="Checking saved game resources";launcher_dirty=true;continue;
            }
            const auto running=resource_thread?Task::resource:store_thread?Task::store:projection_thread?Task::projection:
                version_thread?(version_job.fabric_game.empty()?Task::version:version_job.fabric_api_catalog?Task::fabric_apis:Task::fabric_loaders):fabric_audit_thread?Task::fabric_audit:offline_model_thread?Task::server_model_prepare:update_thread?Task::update:sound_thread?Task::sound:instance_thread?Task::instance:inspect_thread?Task::inspection:Task::idle;
            if(!mc::allow_launcher_task_action(running,action)){
                launcher.page=before;launcher.notice="Finish or cancel the current operation first";launcher_dirty=true;
                continue;
            }
            if(running==Task::projection&&action==Action::cancel_store){
                projection_job.progress.cancel=true;launcher.notice="Cancelling pack preparation";launcher_dirty=true;continue;
            }
            if(!package_recovery_ok&&(action==Action::review_texture||action==Action::review_pack_stack||action==Action::save_texture||action==Action::save_pack_stack||
               action==Action::toggle_package||action==Action::retire_package||action==Action::restore_package||action==Action::purge_package||action==Action::download_store||
               action==Action::download_pack||action==Action::check_package_update||action==Action::inspect_native_mod_assets||action==Action::audit_fabric_profile||action==Action::resolve_fabric_api||action==Action::prepare_server_model_offline)){
                launcher.page=before;launcher.notice="Package recovery pending; refresh library first";launcher_dirty=true;continue;
            }
            if(action==Action::scan_packages||action==Action::toggle_package||action==Action::retire_package||action==Action::restore_package||
               action==Action::purge_package||action==Action::download_store||action==Action::download_pack||action==Action::switch_instance){
                launcher.fabric_audit_ready=false;launcher.fabric_audit={};launcher.fabric_readiness.clear();
            }
            if(action==Action::switch_instance||action==Action::save_texture||action==Action::save_pack_stack||action==Action::toggle_package||action==Action::retire_package||
               action==Action::restore_package||action==Action::purge_package||action==Action::scan_packages){
                server_model_review.clear();launcher.server_model_review_available=false;
            }
            if(before!=launcher.page&&launcher.page==Page::resource_storage)refresh_storage();
            if(before!=Page::mods&&launcher.page==Page::mods)launcher.mods=session_menu.settings().mods;
            if(launcher.page==Page::packages){launcher.selected_texture=session_menu.settings().resource_pack;launcher.pack_stack=mc::effective_resource_packs(session_menu.settings());}
            if(before!=Page::resources&&launcher.page==Page::resources){
                launcher.obsolete_catalogs=inspect_obsolete_catalogs();
                refresh_storage();launcher.source_cache_bytes=mc::native_source_cache_bytes("sdmc:/voxellink-downloads");
                // The startup/last completed install already validated the
                // catalog. Use that display snapshot instead of synchronously
                // hashing 12+ MiB twice on every menu navigation. Actual Join
                // still independently verifies the selected root.
                display_runtime_assets();refresh_installed_versions();
                if(displayed_assets.managed&&!displayed_assets.latest)launcher.notice="Previous verified resources usable; update available";
            }
            if(before==Page::home&&(launcher.page==Page::settings||launcher.page==Page::help))
                launcher.controls=session_menu.settings();
            if(action==Action::probe_server){
                const auto* chosen=launcher.current();
                if(!browser_thread&&chosen&&chosen->edition==mc::ServerEdition::java&&chosen->purpose==mc::ServerPurpose::normal&&status.init()){
                    browser_job.endpoint=chosen->endpoint;browser_job.id=chosen->id;browser_job.instance=active_instance;
                    browser_job.result={};browser_job.result.endpoint=mc::endpoint_text(chosen->endpoint);
                    browser_job.cancel.store(false);browser_job.done.store(false);
                    browser_thread=threadCreate([](void* arg){static_cast<mc::LauncherBrowserProbeJob*>(arg)->run();},&browser_job,64*1024,0x33,0,false);
                    if(browser_thread){launcher.server_probe_busy=true;launcher.server_probe_id=chosen->id;launcher.notice="Checking selected server";}
                    else launcher.notice="Could not start status check";
                }
            }else if(action==Action::cancel_server_probe){
                browser_job.cancel.store(true);launcher.notice="Cancelling status check";
            }else if(action==Action::account){
                if(mc::account::selection_needs_confirmation()){
                    if(status.active()||status.live_view||(auth_worker&&auth_worker->snapshot().busy)){launcher.notice="Finish current account operation first";launcher_dirty=true;continue;}
                    status.online_auth=nullptr;if(auth_worker)auth_worker->stop();
                    if(auth_thread){threadJoin(auth_thread,UINT64_MAX);threadFree(auth_thread);auth_thread=nullptr;}
                    auth_worker.reset();auth_provider.reset();auth_clock.clear();mc::auth_native_utc_clear();
                    int minutes=0;bool saved=false;
                    if(!mc::account::select_slot(launcher.active_account,true,minutes,saved)){
                        launcher.notice="Private account selector could not be repaired";launcher_dirty=true;continue;
                    }
                    launcher.account_present=mc::account::list_slots();launcher.account_labels=mc::account::slot_labels();
                    if(saved)restore_selected_account(minutes);
                }
                auth_open=true;launcher_dirty=true;consoleClear();gspWaitForVBlank();continue;
            }
            if(action==Action::exit_app){exit_requested=true;continue;}
            if(action==Action::demo){
                if(open_sandbox()){launcher_open=false;status.note="Local sandbox / autosave";play_local(mc::AudioCue::confirm);}
                else launcher_dirty=true;
            }else if(action==Action::review_texture||action==Action::review_pack_stack){
                const bool stack=action==Action::review_pack_stack;
                launcher.pack_stack_review=stack;launcher.pack_stack_review_ready=false;
                launcher.texture_full_model=false;launcher.texture_models=0;launcher.texture_audio_status.clear();
                std::vector<std::string> names;
                if(stack)names=launcher.pack_stack_candidate;
                else if(launcher.package_selected<launcher.packages.size()&&launcher.packages[launcher.package_selected].enabled)
                    names.push_back(launcher.packages[launcher.package_selected].filename);
                auto enabled=[&](const std::string& file){return std::any_of(launcher.packages.begin(),launcher.packages.end(),[&](const auto& pack){return pack.enabled&&pack.valid&&pack.kind==mc::PackageKind::resource&&pack.filename==file;});};
                if(!mc::valid_resource_stack(names)||std::any_of(names.begin(),names.end(),[&](const auto& file){return !enabled(file);})||(!stack&&names.empty()))
                    launcher.notice="Selected resource archive missing or disabled";
                else if(stack&&names.empty()){
                    launcher.texture_candidate.clear();launcher.pack_stack_review_ready=true;
                    launcher.notice="Restore base resources at next join";launcher.page=Page::texture_confirm;
                }else if(resource_thread||store_thread||version_thread||update_thread)launcher.notice="Wait for current task";
                else{
                    const auto selected_assets=Scene::verified_assets();const auto& asset=selected_assets.root;
                    if(selected_assets.managed){
                        if(!selected_assets.latest){launcher.notice="Update native resources before projecting a pack";launcher_dirty=true;continue;}
                        projection_job.archives.clear();for(const auto& file:names)projection_job.archives.push_back(instance_packages(active_instance)+"/"+file);
                        projection_job.parent=instance_packages(active_instance)+"/derived-visuals";
                        projection_job.filenames=names;projection_job.instance=active_instance;
                        projection_job.progress.cancel=false;projection_job.done=false;projection_job.ok=false;projection_job.sounds_ready=false;
                        launcher.texture_candidate=names.back();launcher.texture_projection_busy=true;
                        launcher.page=Page::texture_confirm;launcher.notice="Preparing ordered models and textures";
                        projection_thread=threadCreate([](void* context){static_cast<mc::LauncherLocalPackJob*>(context)->run();},&projection_job,128*1024,0x33,0,false);
                        if(!projection_thread){launcher.texture_projection_busy=false;launcher.page=stack?Page::local_pack_stack:Page::packages;launcher.notice="Projection worker unavailable";}
                        launcher_dirty=true;continue;
                    }
                    if(names.size()!=1){launcher.notice="Install native game resources for multiple packs";launcher_dirty=true;continue;}
                    const auto catalog=Scene::catalog_path(asset);std::ifstream base(catalog,std::ios::binary);
                    mc::TextureOverridePatch patch;mc::NativePackReport report;mc::ItemIconOverlay icons;
                    if(base&&mc::build_native_pack_patch(instance_packages(active_instance)+"/"+names[0],base,patch,report,false,&icons,nullptr,nullptr)){
                        launcher.texture_candidate=names[0];launcher.texture_changed=report.replaced+unsigned(icons.size());
                        launcher.texture_skipped=report.unsupported+report.other;
                        launcher.pack_stack_review_ready=stack;
                        launcher.notice="Review partial texture compatibility";launcher.page=Page::texture_confirm;
                    }else launcher.notice="No compatible tiles or matching base";
                }
            }else if(action==Action::save_texture||action==Action::save_pack_stack){
                auto next=session_menu.settings();const bool stack=action==Action::save_pack_stack;
                const auto names=stack?launcher.pack_stack_candidate:launcher.texture_candidate.empty()?std::vector<std::string>{}:std::vector<std::string>{launcher.texture_candidate};
                if((!stack||launcher.pack_stack_review_ready)&&mc::set_resource_packs(next,names)&&mc::save_local_settings(settings_path,next)&&session_menu.set_settings(next)){
                    local_settings=next;sync_texture_selection();launcher.selected_texture=next.resource_pack;launcher.pack_stack=names;
                    launcher.pack_stack_review=launcher.pack_stack_review_ready=false;
                    launcher.notice="Selection saved for next server join";launcher.page=Page::packages;
                }else launcher.notice="Could not save pack selection";
            }else if(action==Action::plan_pack){
                if(launcher.package_selected<launcher.packages.size()){
                    const auto& file=launcher.packages[launcher.package_selected].filename;
                    mc::PackPlan plan;
                    const auto& fabric=session_menu.fabric();
                    if(mc::read_pack_plan(instance_packages(active_instance)+"/"+file,plan,fabric.enabled?fabric.target_game:launcher.version_name,launcher.pack_include_optional)&&
                       (!fabric.enabled||(plan.loader=="fabric"&&(fabric.loader_version.empty()||plan.loader_version==fabric.loader_version)))){
                        launcher.pack_plan=std::move(plan);launcher.pack_filename=file;
                        launcher.store_bytes=0;launcher.page=Page::pack_confirm;launcher.notice="Review required files before downloading";
                    }else launcher.notice="Invalid or incompatible modpack manifest";
                }
            }else if(action==Action::toggle_package||action==Action::retire_package){
                if(!store_thread&&!resource_thread&&launcher.package_selected<launcher.packages.size()){
                    const auto package=launcher.packages[launcher.package_selected];
                    const auto root=instance_packages(active_instance);
                    const auto old_stack=mc::effective_resource_packs(session_menu.settings());
                    auto remaining=old_stack;
                    remaining.erase(std::remove_if(remaining.begin(),remaining.end(),[&](const auto& p){return mc::same_pack_name(p,package.filename);}),remaining.end());
                    const bool deactivate=(action==Action::retire_package||!launcher.package_enable_target)&&remaining.size()!=old_stack.size();
                    bool allowed=true;
                    if(deactivate){
                        if(scene.local_override_active()&&server_pack_layers.empty()&&!scene.restore_local_texture_preview())allowed=false;
                        if(allowed){
                            auto next=session_menu.settings();
                            allowed=mc::set_resource_packs(next,{})&&mc::save_local_settings(settings_path,next)&&session_menu.set_settings(next);
                            if(allowed){local_settings=next;sync_texture_selection();launcher.selected_texture.clear();launcher.pack_stack.clear();}
                        }
                    }
                    if(!allowed)launcher.notice="Deactivate selected resource pack first; package unchanged";
                    else{
                        bool ok=false;
                        if(action==Action::toggle_package)ok=mc::set_package_enabled(root,package.filename,launcher.package_enable_target);
                        else{
                            std::string retired;
                            ok=mc::retire_package(root,package.filename,retired);
                            if(ok){launcher.retired_packages.clear();launcher.retired_package_selected=0;launcher.retired_package_instance=active_instance;
                                mc::list_retired_packages(root,launcher.retired_packages);}
                        }
                        if(ok){
                            mc::scan_packages(root,launcher.packages,false);
                            launcher.package_selected=launcher.packages.empty()?0:std::min(launcher.package_selected,launcher.packages.size()-1);
                            launcher.notice=action==Action::retire_package?"Archive retired; recovery available":launcher.package_enable_target?"Library enabled; no Java execution":"Library disabled";
                            if(action==Action::retire_package)launcher.page=Page::packages;
                            if(deactivate&&!remaining.empty()){
                                launcher.open_pack_stack();launcher.pack_stack_candidate=std::move(remaining);
                                launcher.notice="Stack paused; review remaining packs before activation";
                            }
                        }else{
                            launcher.notice="Package operation failed; archive not removed";
                            if(deactivate){launcher.open_pack_stack();launcher.pack_stack_candidate=old_stack;launcher.notice="Stack paused; review unchanged archives";}
                        }
                    }
                }
            }else if(action==Action::restore_package||action==Action::purge_package){
                if(!store_thread&&!resource_thread&&launcher.package_recovery_available()){
                    const auto root=instance_packages(active_instance);
                    const auto chosen=*launcher.retired_package();
                    const bool ok=action==Action::restore_package?
                        mc::restore_retired_package(root,chosen.retired_name,chosen.original_name):
                        mc::purge_retired_package(root,chosen.retired_name);
                    if(ok){
                        launcher.retired_packages.clear();launcher.retired_package_selected=0;mc::list_retired_packages(root,launcher.retired_packages);
                        mc::scan_packages(root,launcher.packages,false);launcher.package_selected=0;
                        launcher.page=Page::packages;
                        launcher.notice=action==Action::restore_package?"Archive restored; review before activation":"Retired archive deleted; dependencies retained";
                    }else launcher.notice="Recovery operation refused; existing files retained";
                }
            }else if(action==Action::browse_store||action==Action::resolve_store||action==Action::download_store||action==Action::download_pack||action==Action::check_package_update||action==Action::resolve_fabric_api){
                if(!mc::auth_native_utc_valid(static_cast<int64_t>(std::time(nullptr)))||!auth_curl||!status.init()){
                    launcher.notice="Confirm account clock and secure connection first";
                }else if(!store_thread&&!resource_thread&&!version_thread&&!update_thread){
                    store_job.operation=action==Action::browse_store?1:(action==Action::resolve_store||action==Action::resolve_fabric_api)?2:action==Action::download_store?3:action==Action::download_pack?4:5;
                    store_job.instance=active_instance;store_job.kind=launcher.store_kind;store_job.pinned_fabric_api=false;
                    store_job.query=launcher.store_query;store_job.offset=launcher.store_offset;store_job.projects.clear();
                    store_job.project=launcher.store_selected<launcher.store_projects.size()?launcher.store_projects[launcher.store_selected]:mc::StoreProject{};
                    store_job.file=launcher.store_file;store_job.filter=launcher.store_filter;store_job.filter.game=launcher.version_name;
                    if(store_job.kind==mc::StoreKind::resourcepack)store_job.filter.loader.clear();
                    else if(session_menu.fabric().enabled){store_job.filter.game=session_menu.fabric().target_game;store_job.filter.loader="fabric";}
                    store_job.install_plan=launcher.store_install_plan;store_job.update_mode=launcher.store_update_mode;
                    store_job.update_current=false;store_job.dependency_checked=launcher.store_dependency_checked;store_job.dependency_note.clear();
                    store_job.root=instance_packages(active_instance);
                    store_job.installed=mc::active_store_identities(launcher.packages);
                    if(store_job.operation==4){
                        const auto& fabric=session_menu.fabric();
                        if(fabric.enabled&&(launcher.pack_plan.game!=fabric.target_game||launcher.pack_plan.loader!="fabric"||
                           (!fabric.loader_version.empty()&&launcher.pack_plan.loader_version!=fabric.loader_version))){launcher.notice="Modpack target or loader changed; review again";continue;}
                        store_job.root+="/"+launcher.pack_filename+".files";store_job.pack_plan=launcher.pack_plan;
                    }
                    if(store_job.operation==2){store_job.install_plan={};store_job.update_mode=false;store_job.dependency_checked=false;}
                    if(action==Action::resolve_fabric_api){
                        const auto& profile=session_menu.fabric();
                        if(!launcher.fabric_api_installable()||!(launcher.controls.fabric==profile)||launcher.fabric_api_target!=profile.target_game){launcher.notice="Save exact Fabric API selection first";continue;}
                        const auto selected=std::find_if(launcher.fabric_apis.begin(),launcher.fabric_apis.end(),[&](const auto& api){return api.file.title==profile.api_version;});
                        if(selected==launcher.fabric_apis.end()){launcher.notice="Refresh exact Fabric API metadata";continue;}
                        store_job.kind=mc::StoreKind::mod;store_job.pinned_fabric_api=true;store_job.file=selected->file;
                        store_job.project={mc::fabric_api_project,"Fabric API","","","fabric-api"};
                        store_job.filter={profile.target_game,"fabric"};
                    }
                    if(store_job.operation==5){
                        if(launcher.package_selected>=launcher.packages.size()){launcher.notice="Select a package first";continue;}
                        const auto& package=launcher.packages[launcher.package_selected];
                        if(package.store_project.empty()||package.store_version.empty()||!package.store_receipt_present){launcher.notice="No verified package receipt; reacquire archive";continue;}
                        store_job.project={package.store_project,package.name,"","",""};
                        store_job.update_identity={package.store_project,package.store_version};store_job.update_filename=package.filename;
                        store_job.kind=package.kind==mc::PackageKind::resource?mc::StoreKind::resourcepack:package.kind==mc::PackageKind::modrinth?mc::StoreKind::modpack:mc::StoreKind::mod;
                        store_job.filter.loader=store_job.kind==mc::StoreKind::resourcepack?"":package.loader;
                        if(session_menu.fabric().enabled&&store_job.kind!=mc::StoreKind::resourcepack){
                            if(package.loader!="fabric"){launcher.notice="Active Fabric target cannot update another loader";continue;}
                            store_job.filter.game=session_menu.fabric().target_game;store_job.filter.loader="fabric";
                        }
                        if(!mc::valid_store_filter(store_job.filter))store_job.filter.loader.clear();
                        store_job.update_mode=true;store_job.install_plan={};store_job.dependency_checked=false;
                    }
                    if(store_job.operation==3&&store_job.kind==mc::StoreKind::mod){
                        const auto contains_root=std::any_of(store_job.install_plan.required.begin(),store_job.install_plan.required.end(),[&](const auto& f){return f.project==store_job.file.project&&f.version==store_job.file.version;});
                        if(!store_job.dependency_checked||!contains_root){
                            launcher.notice="Required dependency plan changed or conflicts";continue;
                        }
                    }
                    store_job.done.store(false);store_job.progress.cancel.store(false);store_job.progress.bytes.store(0);store_job.progress.total.store(0);store_job.progress.error.store(mc::ResourceError::none);
                    store_job.progress.state.store(mc::ResourceState::working);
                    launcher.store_busy=true;launcher.store_bytes=0;launcher.notice="Requesting Modrinth";
                    store_thread=threadCreate([](void* arg){static_cast<mc::LauncherStoreJob*>(arg)->run();},&store_job,128*1024,0x33,0,false);
                    if(!store_thread){launcher.store_busy=false;store_job.progress.state.store(mc::ResourceState::failed);launcher.notice="Modrinth worker unavailable";}
                }
            }else if(action==Action::cancel_store){
                store_job.progress.cancel.store(true);launcher.notice="Cancelling";
            }else if(action==Action::inspect_native_mod_assets){
                inspect_job.root=instance_packages(active_instance);inspect_job.filename=launcher.native_mod_inspect_filename;inspect_job.instance=active_instance;
                inspect_job.progress.cancel=false;inspect_job.progress.bytes=0;inspect_job.progress.total=0;inspect_job.done=false;
                launcher.native_mod_inspect_busy=true;launcher.native_mod_inspect_ready=false;launcher.native_mod_inspect_step=launcher.native_mod_inspect_total=0;
                launcher.notice="Inspecting local static model data";
                inspect_thread=threadCreate([](void* context){static_cast<mc::LauncherModInspectionJob*>(context)->run();},&inspect_job,128*1024,0x33,0,false);
                if(!inspect_thread){inspect_job.done=true;launcher.native_mod_inspect_busy=false;launcher.notice="Inspection worker unavailable";}
            }else if(action==Action::cancel_native_mod_inspect){
                inspect_job.progress.cancel=true;launcher.notice="Cancelling inspection";
            }else if(action==Action::scan_packages){
                package_recovery_ok=mc::recover_store_transaction(instance_packages(active_instance));sync_texture_selection();
                launcher.retired_packages.clear();launcher.retired_package_selected=0;launcher.retired_package_instance=active_instance;
                mc::list_retired_packages(instance_packages(active_instance),launcher.retired_packages);
                launcher.notice=!package_recovery_ok?"Package recovery pending; archives preserved":mc::scan_packages(instance_packages(active_instance),launcher.packages,true)?"Local package library refreshed":"Package folder unavailable or over budget";
                if(!package_recovery_ok)launcher.packages.clear();
                if(launcher.packages.empty())launcher.package_selected=0;
                else launcher.package_selected=std::min(launcher.package_selected,launcher.packages.size()-1);
            }else if(action==Action::save_mods){
                auto next=session_menu.settings();next.mods=launcher.mods;
                if(mc::save_local_settings(settings_path,next)&&session_menu.set_settings(next)){
                    local_settings=next;launcher.notice=reload_script()?"Native mods saved":"Mods saved; native.lua missing or invalid";
                }else launcher.notice="Mods not saved - previous selection retained";
            }else if(action==Action::save_controls){
                bool valid=session_menu.set_settings(launcher.controls);
                bool saved=valid&&mc::save_local_settings(settings_path,launcher.controls);
                if(saved)local_settings=launcher.controls;
                if(valid)cue_audio.set_volume(session_menu.volume());
                launcher.notice=saved?"Settings saved":valid?"Applied for this session - SD save failed":"Invalid settings";
                launcher.page=Page::home;launcher.focus=2;
            }else if(action==Action::save_profile){
                const auto id=launcher.editor.draft().id;
                bool saved=launcher_writable&&launcher.editor.save(launcher.servers,server_path,true);
                if(saved||launcher.editor.commit(launcher.servers,true))launcher.saved_profile(saved,id);
                else launcher.notice="Could not save this address";
            }else if(action==Action::prepare_server_model_offline){
                if(status.active()||status.live_view||server_model_thread||
                   !server_model_review.matches(active_instance,active_instance_generation(),instance_packages(active_instance),mc::effective_resource_packs(session_menu.settings()))||
                   !server_model_review.prepare_job(offline_model_job)){launcher.notice="Exact reviewed model cache no longer available";continue;}
                auto& job=offline_model_job;job.done=false;job.progress.cancel=false;job.progress.bytes=0;job.progress.total=0;job.progress.error=mc::ResourceError::none;job.progress.state=mc::ResourceState::working;
                launcher.server_model_review_busy=true;launcher.server_model_review_step=launcher.server_model_review_total=0;launcher.notice="Preparing exact reviewed cached archives";
                offline_model_thread=threadCreate([](void* context){static_cast<mc::LauncherServerModelJob*>(context)->run();},&job,128*1024,0x33,0,false);
                if(!offline_model_thread){job.done=true;launcher.server_model_review_busy=false;launcher.notice="Model preparation worker unavailable";}
            }else if(action==Action::cancel_server_model_offline){
                if(offline_model_thread){offline_model_job.progress.cancel=true;launcher.notice="Cancelling offline model preparation";}
            }else if(action==Action::save_native_ui_bindings){
                auto next=session_menu.settings();
                if(status.active()||status.live_view||!launcher.native_binding_changed()||
                   !mc::validate_native_ui_binding_changes(next.native_ui_bindings,launcher.native_binding_draft.draft,launcher.native_ui_modules)){
                    launcher.notice="Native keybinding change refused";continue;
                }
                next.native_ui_bindings=launcher.native_binding_draft.draft;
                if(mc::save_local_settings(settings_path,next)&&session_menu.set_settings(next)){
                    local_settings=next;launcher.controls.native_ui_bindings=next.native_ui_bindings;launcher.native_binding_draft.draft=next.native_ui_bindings;
                    launcher.notice="Native module keybindings saved";
                }else launcher.notice="Keybindings not saved; previous retained";
            }else if(action==Action::save_fabric_profile){
                auto next=session_menu.settings();
                if(!launcher.fabric_editor.can_save()||status.active()||status.live_view){launcher.notice="Fabric preference not saved";continue;}
                next.fabric=launcher.fabric_editor.draft;
                if(mc::save_local_settings(settings_path,next)&&session_menu.set_settings(next)){
                    local_settings=next;launcher.controls.fabric=next.fabric;launcher.fabric_editor.open(next.fabric);
                    launcher.fabric_playable=false;launcher.fabric_audit_ready=false;launcher.fabric_audit={};launcher.fabric_readiness.clear();launcher.native_ui_modules.clear();
                    launcher.store_projects.clear();launcher.store_file={};launcher.store_install_plan={};launcher.store_dependency_checked=false;launcher.apply_profile_store_filter();
                    launcher.notice=next.fabric.enabled?"Fabric preparation saved; not playable yet":"Vanilla profile saved";
                }else launcher.notice="Fabric preference not saved; previous retained";
            }else if(action==Action::audit_fabric_profile){
                const auto& profile=session_menu.fabric();
                // Exact preparation target only; the 767 protocol is factual,
                // not an admission claim while native adapter remains partial.
                const uint32_t protocol=profile.target_game=="1.21.1"?767:mc::version_capability_for_id(profile.target_game).protocol;
                if(!protocol||!profile.complete_selection()||!(profile==launcher.controls.fabric)||launcher.fabric_editor.changed()||status.active()||status.live_view){launcher.notice="Save a known exact Fabric target first";continue;}
                fabric_audit_job.packages=instance_packages(active_instance);fabric_audit_job.profile=profile;fabric_audit_job.protocol=protocol;
                fabric_audit_job.instance=active_instance;fabric_audit_job.generation=active_instance_generation();fabric_audit_job.report={};
                fabric_audit_job.progress.cancel=false;fabric_audit_job.progress.error=mc::ResourceError::none;fabric_audit_job.progress.state=mc::ResourceState::working;fabric_audit_job.progress.bytes=0;fabric_audit_job.progress.total=0;
                launcher.fabric_audit_busy=true;launcher.fabric_audit_ready=false;launcher.fabric_audit={};launcher.fabric_audit_step=launcher.fabric_audit_total=0;
                launcher.notice="Reading exact enabled archive identities";
                fabric_audit_thread=threadCreate([](void* context){static_cast<mc::LauncherFabricAuditJob*>(context)->run();},&fabric_audit_job,128*1024,0x33,0,false);
                if(!fabric_audit_thread){launcher.fabric_audit_busy=false;fabric_audit_job.progress.state=mc::ResourceState::failed;launcher.notice="Audit worker unavailable";}
            }else if(action==Action::cancel_fabric_audit){
                if(fabric_audit_thread){fabric_audit_job.progress.cancel=true;launcher.notice="Cancelling archive audit";}
            }else if(action==Action::refresh_versions||action==Action::refresh_fabric_loaders||action==Action::refresh_fabric_apis){
                const bool fabric=action!=Action::refresh_versions;
                const auto game=fabric?launcher.fabric_editor.draft.target_game:std::string{};
                if(fabric&&(!launcher.fabric_editor.active||!mc::native_fabric_version_token(game,64))){launcher.notice="Select exact game target first";continue;}
                if(version_thread||resource_thread||store_thread||update_thread)launcher.notice="Wait for the current download";
                else if(!mc::auth_native_utc_valid(static_cast<int64_t>(std::time(nullptr)))||!mc::ensure_reviewed_ca_bundle(auth_ca)||!status.init())
                    launcher.notice="Confirm console clock on account screen first";
                else{
                    if(!auth_curl)auth_curl=curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
                    if(!auth_curl)launcher.notice="HTTPS unavailable";
                    else{
                        version_job.done=false;version_job.fabric_game=game;version_job.fabric_api_catalog=action==Action::refresh_fabric_apis;
                        version_job.instance=active_instance;version_job.generation=active_instance_generation();
                        version_job.progress.cancel=false;version_job.progress.error=mc::ResourceError::none;version_job.progress.state=mc::ResourceState::working;
                        version_job.progress.bytes=0;version_job.progress.total=0;version_job.versions.clear();version_job.fabric_loaders.clear();version_job.fabric_apis.clear();
                        launcher.version_busy=!fabric;launcher.fabric_loader_busy=fabric&&!version_job.fabric_api_catalog;launcher.fabric_api_busy=fabric&&version_job.fabric_api_catalog;
                        launcher.version_bytes=0;launcher.notice=fabric?"Retrieving official compatibility metadata":"Retrieving official version list";
                        version_thread=threadCreate([](void* context){static_cast<mc::LauncherVersionJob*>(context)->run();},&version_job,64*1024,0x33,0,false);
                        if(!version_thread){version_job.done=true;version_job.progress.state=mc::ResourceState::failed;launcher.version_busy=launcher.fabric_loader_busy=launcher.fabric_api_busy=false;launcher.notice="Version worker unavailable";}
                    }
                }
            }else if(action==Action::cancel_versions||action==Action::cancel_fabric_loaders||action==Action::cancel_fabric_apis){
                if(version_thread){version_job.progress.cancel=true;launcher.notice="Cancelling metadata request";}
            }else if(action==Action::select_version){
                const auto index=launcher.version_selected;
                if(index>=launcher.versions.size()||!launcher.versions[index].playable())launcher.notice="No native adapter for this version";
                else if(!registry_ready||instance_thread||!instance_registry.set_version(active_instance,launcher.versions[index].id))launcher.notice="Instance version not saved";
                else{refresh_instances();paint_landscape=true;launcher.notice="Version selected; use Resources to install or repair";}
            }else if(action==Action::remove_version){
                const auto* version=mc::find_catalog_version(launcher.versions,launcher.version_remove_id);
                bool used=!registry_ready;
                if(registry_ready)for(const auto& entry:instance_registry.entries())if(entry.present&&entry.version==launcher.version_remove_id)used=true;
                if(used||!version||!launcher.installed_versions.count(version->id)||resource_thread||store_thread||projection_thread||version_thread||update_thread||instance_thread)
                    launcher.notice="Version metadata in use or unavailable";
                else if(mc::remove_version_installation(mc::version_install_path(version->id),*version,true)){
                    refresh_installed_versions();launcher.notice="Version metadata removed; shared game data kept";
                }else launcher.notice="Metadata removal failed; other resources retained";
                launcher.version_remove_id.clear();
            }else if(action==Action::check_app_update||action==Action::stage_app_update){
                const bool stage=action==Action::stage_app_update;
                if(update_thread||resource_thread||version_thread||store_thread)launcher.notice="Wait for the current download";
                else if(stage&&(!launcher.update_available||!update_job.release.newer(mc::application_revision)))launcher.notice="Check for a newer verified release first";
                else if(!mc::auth_native_utc_valid(static_cast<int64_t>(std::time(nullptr)))||!mc::ensure_reviewed_ca_bundle(auth_ca)||!status.init())
                    launcher.notice="Confirm console clock on account screen first";
                else{
                    if(!auth_curl)auth_curl=curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
                    if(!auth_curl)launcher.notice="HTTPS unavailable";
                    else{
                        update_job.staging=stage;update_job.progress.cancel=false;update_job.progress.state=mc::ResourceState::working;
                        update_job.progress.bytes=0;update_job.progress.total=stage?update_job.release.size:0;update_job.staged.clear();
                        if(!stage){launcher.update_available=false;launcher.update_staged=false;update_job.release={};}
                        launcher.update_busy=true;launcher.update_bytes=0;launcher.notice=stage?"Downloading verified update":"Checking official project release";
                        update_thread=threadCreate([](void* context){static_cast<mc::LauncherUpdateJob*>(context)->run();},&update_job,64*1024,0x33,0,false);
                        if(!update_thread){update_job.progress.state=mc::ResourceState::failed;launcher.update_busy=false;launcher.notice="Update worker unavailable";}
                    }
                }
            }else if(action==Action::cancel_app_update){
                update_job.progress.cancel=true;launcher.notice="Cancelling update";
            }else if(action==Action::switch_account){
                const unsigned next=launcher.account_selected;
                if(next>=mc::account::slot_count||(next==mc::account::selected_slot()&&!mc::account::selection_needs_confirmation()))launcher.notice="Account already selected";
                else if(status.active()||status.live_view||resource_thread||store_thread||version_thread||update_thread||instance_thread||(auth_worker&&auth_worker->snapshot().busy))
                    launcher.notice="Disconnect and finish current operations first";
                else{
                    // Retire provider/session without deleting its protected
                    // refresh record. No account credentials cross the UI.
                    status.online_auth=nullptr;
                    if(auth_worker)auth_worker->stop();
                    if(auth_thread){threadJoin(auth_thread,UINT64_MAX);threadFree(auth_thread);auth_thread=nullptr;}
                    auth_worker.reset();auth_provider.reset();auth_clock.clear();mc::auth_native_utc_clear();
                    int minutes=0;bool saved=false;
                    if(!mc::account::select_slot(next,true,minutes,saved))launcher.notice="Account selection unavailable - private save required";
                    else{
                        launcher.active_account=next;launcher.account_present=mc::account::list_slots();launcher.account_labels=mc::account::slot_labels();
                        mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::account_selected);
                        if(saved){
                            if(restore_selected_account(minutes))launcher.notice="Restoring selected account";
                            else launcher.notice="Open selected account to renew";
                        }else launcher.notice="Sign in to add this account";
                        if(!saved){auth_open=true;consoleClear();gspWaitForVBlank();continue;}
                    }
                }
            }else if(action==Action::remove_account){
                const unsigned target=launcher.account_selected;
                if(target==mc::account::selected_slot()&&auth_worker){
                    if(!status.active()&&!status.live_view&&auth_worker->submit(mc::AuthPanelAction::sign_out,true))launcher.notice="Account removed";
                    else launcher.notice="Account removal unavailable while busy";
                }else launcher.notice=mc::account::remove_slot(target,true)?"Account removed":"Account removal failed";
                launcher.account_present=mc::account::list_slots();launcher.account_labels=mc::account::slot_labels();
            }else if(action==Action::view_maintenance_log){
                launcher.maintenance_lines=mc::maintenance_log(maintenance_path);launcher.maintenance_offset=0;
                launcher.notice="Local maintenance history";
            }else if(action==Action::create_instance||action==Action::duplicate_instance||action==Action::delete_instance||action==Action::cleanup_retired_instances||
                     action==Action::refresh_instance_exports||action==Action::export_instance||action==Action::import_instance||action==Action::clear_source_cache||action==Action::repair_certificates||action==Action::clear_obsolete_catalogs||action==Action::refresh_update_history){
                using Op=mc::MaintenanceOperation;
                const unsigned target=unsigned(launcher.focus);
                const bool storage_global=action==Action::clear_source_cache||action==Action::repair_certificates||action==Action::clear_obsolete_catalogs||action==Action::refresh_update_history;
                if((!registry_ready&&!storage_global)||instance_thread||resource_thread||store_thread||projection_thread||version_thread||update_thread||status.active()||status.live_view)
                    launcher.notice="Storage operation unavailable";
                else if(action==Action::create_instance||action==Action::delete_instance){
                    const bool ok=action==Action::create_instance?instance_registry.create(target,launcher.instance_name_draft):instance_registry.retire(target,true);
                    refresh_instances();launcher.notice=ok?(action==Action::delete_instance?"Instance retired; rollback data retained":"Instance created"):"Instance operation failed; existing data retained";
                    launcher.instance_name_draft.clear();
                }else if(action==Action::repair_certificates&&auth_worker&&auth_worker->snapshot().busy){
                    launcher.notice="Wait for the current account operation";
                }else if(action==Action::import_instance&&launcher.export_selected>=launcher.instance_exports.size()){
                    launcher.notice="Select an existing portable export";
                }else{
                    instance_job.registry=&instance_registry;instance_job.source=active_instance;instance_job.dest=target;
                    instance_job.name=launcher.instance_name_draft;instance_job.key.clear();
                    if(action==Action::duplicate_instance)instance_job.operation=Op::duplicate;
                    else if(action==Action::cleanup_retired_instances)instance_job.operation=Op::retired_cleanup;
                    else if(action==Action::refresh_instance_exports)instance_job.operation=Op::list_exports;
                    else if(action==Action::export_instance){instance_job.operation=Op::export_instance;instance_job.source=target;}
                    else if(action==Action::import_instance){instance_job.operation=Op::import_instance;instance_job.key=launcher.instance_exports[launcher.export_selected].key;
                        if(instance_job.name.empty())instance_job.name=launcher.instance_exports[launcher.export_selected].name;}
                    else if(action==Action::clear_source_cache)instance_job.operation=Op::clear_source_cache;
                    else if(action==Action::clear_obsolete_catalogs)instance_job.operation=Op::obsolete_cleanup;
                    else if(action==Action::refresh_update_history)instance_job.operation=Op::update_history;
                    else{
                        instance_job.operation=Op::repair_certificates;
                        resume_after_certificate_repair=auth_worker&&mc::account::saved();repair_clock_offset=auth_clock.offset_minutes();
                        status.online_auth=nullptr;if(auth_worker)auth_worker->stop();
                        if(auth_thread){threadJoin(auth_thread,UINT64_MAX);threadFree(auth_thread);auth_thread=nullptr;}
                        auth_worker.reset();auth_provider.reset();
                    }
                    instance_job.done=false;instance_job.ok=false;launcher.notice="Working on storage operation";
                    instance_thread=threadCreate([](void* context){static_cast<mc::LauncherMaintenanceJob*>(context)->run();},&instance_job,96*1024,0x33,0,false);
                    if(!instance_thread){instance_job.done=true;launcher.notice="Storage worker unavailable";resume_after_certificate_repair=false;}
                    launcher.instance_name_draft.clear();
                }
            }else if(action==Action::download_sound_starter||action==Action::download_sound_full){
                if(!launcher.signed_in)launcher.notice="Sign in before acquiring game resources";
                else if(sound_thread||resource_thread||store_thread||projection_thread||version_thread||update_thread||instance_thread||status.active()||status.live_view)
                    launcher.notice="Finish current operation first";
                else if(!mc::auth_native_utc_valid(static_cast<int64_t>(std::time(nullptr)))||!auth_curl||!status.init())launcher.notice="Confirm account clock and secure connection first";
                else{
                    sound_job.report={};sound_job.full=action==Action::download_sound_full;sound_job.done=false;
                    sound_job.progress.cancel=false;sound_job.progress.repair_invalid=true;sound_job.progress.bytes=0;sound_job.progress.total=0;sound_job.progress.error=mc::ResourceError::none;sound_job.progress.state=mc::ResourceState::working;
                    launcher.sound_library_busy=true;launcher.sound_library_bytes=launcher.sound_library_total=0;launcher.notice="Preparing nonmusical effect library";
                    sound_thread=threadCreate([](void* context){static_cast<mc::LauncherSoundLibraryJob*>(context)->run();},&sound_job,128*1024,0x33,0,false);
                    if(!sound_thread){sound_job.done=true;launcher.sound_library_busy=false;launcher.notice="Sound worker unavailable";}
                }
            }else if(action==Action::cancel_sound_library){
                sound_job.progress.cancel=true;launcher.notice="Cancelling sound library installation";
            }else if(action==Action::download_resources){
                if(mc::version_capability_for_id(launcher.version_name).wire_abi!=779)launcher.notice="No matching native resource installer";
                else if(!launcher.signed_in){launcher.notice="Sign in before acquiring game resources";}
                else if(resource_thread||version_thread||store_thread||update_thread){launcher.notice="Download already running";}
                else if(!mc::auth_native_utc_valid(static_cast<int64_t>(std::time(nullptr)))||!auth_curl||!status.init()){
                    launcher.notice="Confirm account clock and TLS first";
                }else{
                    resource_progress.cancel.store(false);resource_progress.bytes.store(0);resource_progress.error.store(mc::ResourceError::none);resource_progress.repair_invalid=true;
                    resource_progress.state.store(mc::ResourceState::working);install_job.done=false;install_job.phase=mc::InstallPhase::download;
                    if(const auto* chosen=mc::find_catalog_version(launcher.versions,launcher.version_name))install_job.requested=*chosen;
                    else install_job.requested={};
                    launcher.resource_state=mc::ResourceState::working;launcher.notice="Installing verified game resources";
                    mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::install_begin);
                    resource_thread=threadCreate([](void* arg){mc::install_native_779(*static_cast<mc::NativeInstallJob*>(arg),"sdmc:/voxellink-auth-ca.pem","sdmc:/voxellink-downloads","sdmc:/voxellink-versions/26.4.1");},&install_job,128*1024,0x33,0,false);
                    if(!resource_thread){install_job.done=true;resource_progress.state.store(mc::ResourceState::failed);launcher.resource_state=mc::ResourceState::failed;launcher.notice="Installation worker unavailable";}
                }
            }else if(action==Action::cancel_resources){
                resource_progress.cancel.store(true);launcher.notice="Cancelling download";
            }else if(action==Action::rename_instance){
                const unsigned i=unsigned(launcher.focus);
                auto next=launcher.instance_names;
                if(!instance_thread&&i<mc::instance_count&&names_writable&&mc::valid_instance_name(launcher.instance_name_draft)){
                    next[i]=launcher.instance_name_draft;
                    if(registry_ready?instance_registry.rename(i,next[i]):mc::save_instance_names(instance_names_path,next)){
                        if(registry_ready)refresh_instances();else launcher.instance_names=std::move(next);
                        launcher.notice="Instance renamed";
                    }else launcher.notice="Name not saved - previous name retained";
                }else launcher.notice="Cannot save instance name";
                launcher.instance_name_draft.clear();
            }else if(action==Action::switch_instance){
                const unsigned next=unsigned(launcher.focus);
                if(next>=mc::instance_count||status.active()||status.live_view||resource_thread||store_thread||version_thread||update_thread||instance_thread||(registry_ready&&!instance_registry.entries()[next].present)){
                    launcher.notice="Instance switch unavailable";
                }else if(next==active_instance){
                    launcher.notice="Instance already active";
                }else{
                    const auto next_settings_path=instance_settings(next);
                    const auto next_server_path=instance_servers(next);
                    mc::ServerProfiles next_servers;mc::LocalSettings next_settings;
                    bool missing=false;
                    if(!(next_servers.load_local(next_server_path,missing)||missing)){
                        launcher.notice="Instance server list unreadable";
                    }else if(!(registry_ready?instance_registry.select(next):mc::save_active_instance(active_instance_path,next))){
                        launcher.notice="Instance selection not saved";
                    }else{
                        mc::load_local_settings(next_settings_path,next_settings);
                        // Launcher runs only after the existing GPU owner fence.
                        status.has_last_endpoint=false;status.last_endpoint={};status.note.clear();
                        scene.reset_demo();launcher.resumed=false;
                        active_instance=launcher.active_instance=next;
                        package_recovery_ok=mc::recover_store_transaction(instance_packages(active_instance));
                        refresh_instances();paint_landscape=true;
                        settings_path=next_settings_path;server_path=next_server_path;
                        launcher.servers=std::move(next_servers);launcher.server_checks.clear();browser_job.cancel.store(true);launcher.selected=0;launcher_writable=true;
                        server_profiles=launcher.servers;session_menu.set_profiles(server_profiles);
                        local_settings=next_settings;session_menu.set_settings(local_settings);
                        launcher.controls=local_settings;launcher.fabric_editor.close();launcher.fabric_loaders.clear();launcher.fabric_apis.clear();launcher.fabric_loader_target.clear();launcher.fabric_api_target.clear();launcher.fabric_playable=false;launcher.native_ui_modules.clear();launcher.native_binding_draft.draft.clear();cue_audio.set_volume(session_menu.volume());reload_script();sync_texture_selection();launcher.pack_stack=mc::effective_resource_packs(local_settings);launcher.selected_texture=local_settings.resource_pack;launcher.pack_stack_candidate.clear();
                        launcher.notice=package_recovery_ok?launcher.instance_names[next]+" selected":"Interrupted package recovery unavailable; packs paused";
                    }
                }
                launcher.page=Page::home;launcher.focus=4;
            }else if(action==Action::remove_profile){
                auto next=launcher.servers;
                if(launcher_writable&&next.erase(launcher.editor.draft().id)&&next.save_local(server_path)){
                    launcher.servers=std::move(next);launcher.server_checks.erase(launcher.editor.draft().id);launcher.editor.cancel();
                    launcher.selected=launcher.servers.entries().empty()?0:std::min(launcher.selected,launcher.servers.entries().size()-1);
                    launcher.notice="Server removed";
                }else{launcher.editor.cancel();launcher.notice="Remove failed - server list unchanged";}
                launcher.page=Page::servers;
            }else if(action==Action::connect){
                if(session_menu.fabric().enabled){launcher.notice="Native Fabric profile not qualified; choose Vanilla";launcher_dirty=true;continue;}
                browser_job.cancel.store(true);
                if(const auto* chosen=launcher.current()){
                    fixture_auto=false;fixture_auto_started=0;
                    status.request_endpoint(scene,chosen->endpoint,chosen->purpose==mc::ServerPurpose::fixture,chosen->assume_vanilla_779,session_menu.mods().has(mc::NativeMod::server_notices),mc::launcher_client_preferences(session_menu.settings()),session_menu.fabric().enabled);
                    launcher.page=Page::connecting;
                }
            }else if(action==Action::retry_connection){
                if(session_menu.fabric().enabled){launcher.notice="Native Fabric profile not qualified; choose Vanilla";launcher_dirty=true;continue;}
                if(!status.has_last_endpoint)launcher.notice="No previous connection";
                else{
                    browser_job.cancel.store(true);fixture_auto=false;fixture_auto_started=0;
                    status.reconnect(scene,session_menu.mods().has(mc::NativeMod::server_notices),mc::launcher_client_preferences(session_menu.settings()),session_menu.fabric().enabled);launcher.page=Page::connecting;
                }
            }else if(action==Action::cancel_probe){
                status.stop_to_demo(scene);launcher.page=Page::servers;launcher.notice="Cancelled";
                mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::connection_cancelled);
            }
            if(launcher.page==Page::connecting){
                status.pump(scene);launcher.notice=mc::ui_safe_line(status.note,50);
                if(status.joined_play()){
                    launcher_open=false;const auto protocol=status.session.negotiated_protocol();
                    if(protocol)mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::online_admitted,protocol);
                }else if(!status.active()){
                    if(status.note=="Status received; ZL sign in for online play"){launcher.page=Page::servers;launcher.notice=mc::ui_safe_line(status.note,50);}
                    else{mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::connection_failed);launcher.connection_error(status.note,status.has_last_endpoint?mc::endpoint_text(status.last_endpoint):"",status.has_last_endpoint);}
                    launcher_dirty=true;
                }
            }
            if(launcher_open){
                if(launcher_dirty||down||launcher.touch_drag||paint_landscape||now-last_launch_draw>=1000){
                    launcher.present(paint_landscape);
                    paint_landscape=launcher_dirty=false;last_launch_draw=now;
                }
                gspWaitForVBlank();continue;
            }
            // Consume activation. Do not forward the touch or A to the world.
            frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;
            last=stats_start=now;pending_adapt=-1.;ui_latch.clear();controls.reset();consoleClear();
            if(!status.live_view&&!demo_diagnostics)draw_play_hud();
            gspWaitForVBlank();continue;
        }
        if((held&(KEY_L|KEY_R))==(KEY_L|KEY_R)&&(down&KEY_SELECT)&&!profiles_open&&
           !status.live_view&&!status.active()&&!benchmarking&&!scene.visual_probe&&
           !profile_editor.editing()&&keyboard.state()==mc::KeyboardState::closed){
            if(sandbox_active){
                if(!save_sandbox_now()){status.note="Sandbox save failed; diagnostics refused";draw_play_hud();continue;}
                sandbox_active=false;
            }
            demo_diagnostics=!demo_diagnostics;
            if(!demo_diagnostics)draw_play_hud();else{hud.hide();consoleClear();}
            ui_latch.clear();continue;
        }
        if(demo_diagnostics&&!status.live_view){
        // User may select a safe flat fallback; mixed-width GPU compact mode is
        // intentionally inaccessible until an independent physical qualification.
        if((down&KEY_DLEFT)&&(held&KEY_L)&&!profiles_open&&!status.live_view&&!benchmarking){scene.pvs_enabled=!scene.pvs_enabled;scene.pvs_valid=false;scene.last_pvs=0;status.note=scene.pvs_enabled?"Conservative connectivity enabled":"Frustum-only full-detail mode";}
        if((down&KEY_DUP)&&(held&KEY_L)&&!profiles_open&&!status.live_view&&!benchmarking){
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
        if((held&KEY_L)&&(down&(KEY_DRIGHT|KEY_DDOWN))&&!profiles_open&&!status.live_view&&!benchmarking&&diagnostic_frames>=4&&scene.textured){
            scene.clear();scene.worker.stop();scene.textured_cache.release(&program);scene.textured=false;
            if(down&KEY_DRIGHT)scene.vertex_path=scene.vertex_path==mc::AtlasVertexPath::float32?mc::AtlasVertexPath::float_indexed:scene.vertex_path==mc::AtlasVertexPath::float_indexed?mc::AtlasVertexPath::paired_color_indexed:scene.vertex_path==mc::AtlasVertexPath::paired_color_indexed?mc::AtlasVertexPath::paired_position_indexed:scene.vertex_path==mc::AtlasVertexPath::paired_position_indexed?mc::AtlasVertexPath::aligned_short_indexed:scene.vertex_path==mc::AtlasVertexPath::aligned_short_indexed?mc::AtlasVertexPath::aligned_precise_indexed:mc::AtlasVertexPath::float32;
            if(down&KEY_DDOWN){const size_t cap=scene.texture_mesh_cap==16u*1024u*1024u?24u*1024u*1024u:scene.texture_mesh_cap==24u*1024u*1024u?32u*1024u*1024u:scene.texture_mesh_cap==32u*1024u*1024u?48u*1024u*1024u:16u*1024u*1024u;if(cap+4u*1024u*1024u<=linearSpaceFree())scene.texture_mesh_cap=cap;}
            if(scene.visual_probe)scene.reset_visual_probe();else scene.reset_demo();scene.init_textured();if(scene.textured)scene.start_worker();
            status.note=scene.textured?std::string("Renderer ")+scene.path_name()+" cap "+std::to_string(scene.texture_mesh_cap/(1024*1024))+" MiB":"Renderer unavailable; flat fallback";
            diagnostic_frames=0;early_attempts=0;
        }
        if((down&KEY_X)&&(held&KEY_L)&&!profiles_open&&!status.live_view&&!benchmarking&&diagnostic_frames>=4){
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
        if((down&KEY_SELECT)&&(held&KEY_L)&&!profiles_open&&!status.live_view&&!benchmarking){
            const bool was=scene.visual_probe;if(was){scene.reset_demo();status.note="Returned to local demo";}
            else {scene.reset_visual_probe();status.note="Static material oracle";}
            ui_latch.clear();down&=~KEY_SELECT;
        }
        }
        if((down&KEY_SELECT)&&(held&KEY_L)&&status.live_view&&!profiles_open&&keyboard.state()!=mc::KeyboardState::editing){
            if(inspect_open){inspect_open=false;inspect_text.clear();consoleClear();}
            else{
                inspect_banner_ready=false;
                const auto hit=scene.game.target(scene.query());
                if(hit.hit){
                    const auto& records=status.session.block_entities().records();
                    auto found=records.find({hit.block.x,hit.block.y,hit.block.z});
                    if(found!=records.end()&&found->second.tag_retained&&!found->second.tag.empty()){
                        const auto& be=found->second;const auto* type=scene.visual_type(status.live_registry,"minecraft:block_entity_type",be.type);
                        if(type&&(std::string_view(type)=="minecraft:sign"||std::string_view(type)=="minecraft:hanging_sign")){
                            mc::SignVisual sign;if(mc::decode_sign_visual(be.tag.data(),be.tag.size(),sign)){inspect_text=mc::sign_console_preview(sign,false)+"\nBack:\n"+mc::sign_console_preview(sign,true);inspect_open=true;}
                        }else if(type&&std::string_view(type)=="minecraft:banner"){
                            mc::BannerVisual banner;if(mc::decode_banner_visual(be.tag.data(),be.tag.size(),banner)){inspect_text="Banner patterns: "+std::to_string(banner.patterns.size());inspect_open=true;
                                const auto* dye=scene.banner_dyes.dye(scene.world.block(hit.block.x,hit.block.y,hit.block.z));
                                inspect_banner_ready=dye&&scene.banner_cache.resolve(scene.banner_patterns,dye,banner,inspect_banner)==mc::BannerComposeStatus::ok;
                            }
                        }
                    }
                }
                if(!inspect_open)status.note="No verified local sign/banner metadata";
            }
            down&=~KEY_SELECT;
            if(inspect_open){consoleClear();printf("Block metadata (read-only)\n%s\nB return\n",inspect_text.c_str());if(inspect_banner_ready&&bottom)mc::draw_bottom_banner_preview(inspect_banner,24,64,bottom->frameBuffer);}
        }
        if(inspect_open){
            if(down&KEY_B){inspect_open=false;inspect_text.clear();consoleClear();}
            status.pump(scene);sync_sound();
            if(scene.game.dead()||status.world_change||!status.live_view){inspect_open=false;inspect_text.clear();}
            gspWaitForVBlank();continue;
        }
        if((down&KEY_SELECT)&&!profiles_open&&keyboard.state()!=mc::KeyboardState::editing){
            // Menu opening is local-only; profile selection never authorizes gameplay.
            if(ui_generation)session_menu.update(ui_generation,mc::MenuSessionPhase::idle);
            bool missing=false;server_profiles={};profiles_writable=server_profiles.load_local(server_path,missing)||missing;if(!profiles_writable)status.note="Invalid profile file; not overwritten";session_menu.set_profiles(server_profiles);
            profiles_open=true;previous_menu.clear();down&=~KEY_SELECT;ui_latch.clear();
            refresh_session_menu();
        }
        if(profile_editor.editing()&&keyboard.state()!=mc::KeyboardState::editing&&keyboard.state()!=mc::KeyboardState::accepted&&keyboard.state()!=mc::KeyboardState::cancelled){
            mc::ServerEditorAction editor_action=mc::ServerEditorAction::none;
            if(down&KEY_A)editor_action=mc::ServerEditorAction::edit_endpoint;
            if(down&KEY_X)editor_action=mc::ServerEditorAction::toggle_mapping;
            if(down&KEY_Y)editor_action=mc::ServerEditorAction::save;
            if(down&KEY_B)editor_action=mc::ServerEditorAction::cancel;
            if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);editor_action=profile_editor.touch(t.px,t.py);}
            if(editor_action==mc::ServerEditorAction::edit_endpoint){profile_editor.begin_endpoint(keyboard);keyboard_drawn_revision=UINT64_MAX;}
            else if(editor_action==mc::ServerEditorAction::toggle_mapping)profile_editor.set_mapping_assumption(true);
            else if(editor_action==mc::ServerEditorAction::cancel){profile_editor.cancel();profiles_open=true;previous_menu.clear();}
            else if(editor_action==mc::ServerEditorAction::save){
                bool saved=profiles_writable&&profile_editor.save(server_profiles,server_path,true);
                if(saved||profile_editor.commit(server_profiles,true)){session_menu.set_profiles(server_profiles);profiles_open=true;previous_menu.clear();status.note=saved?"Saved local server profile":"Temporary profile (SD save unavailable)";}
                else status.note="Enter a valid server address first";
            }
            if(profile_editor.editing()&&keyboard.state()!=mc::KeyboardState::editing){consoleClear();std::printf("%s",profile_editor.console().c_str());}
            status.pump(scene);gspWaitForVBlank();continue;
        }
        if(profiles_open){
            refresh_session_menu();
            const bool was_settings=session_menu.settings_open();
            mc::SessionMenuRequest action;
            if(down&KEY_UP)session_menu.navigate(-1);
            if(down&KEY_DOWN)session_menu.navigate(1);
            if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);
                if(!was_settings&&session_menu.phase()==mc::MenuSessionPhase::play&&t.py>=82&&t.py<112)down=(down&~KEY_TOUCH)|KEY_X;
                else if(!was_settings&&session_menu.phase()==mc::MenuSessionPhase::play&&t.py>=116&&t.py<146)down=(down&~KEY_TOUCH)|KEY_Y;
                else action=session_menu.touch(t.px,t.py);
            }
            if(down&KEY_A)action=session_menu.activate();
            if(down&KEY_B){action=session_menu.back();if(!was_settings&&action.action==mc::SessionMenuAction::none){profiles_open=false;consoleClear();continue;}}
            if(was_settings&&!session_menu.settings_open()){
                const auto selected_settings=session_menu.settings();
                if(mc::serialize_local_settings(selected_settings)!=mc::serialize_local_settings(local_settings)){
                    if(mc::save_local_settings(settings_path,selected_settings)){local_settings=selected_settings;status.note="Settings saved";}
                    else status.note="Settings not saved; previous file retained";
                }
            }
            if(was_settings&&(down&KEY_R)){
                if(cue_ready)play_local(mc::AudioCue::confirm);
                else status.note="NDSP unavailable";
            }
            if(was_settings&&(down&KEY_Y)&&scene.local_override_active()&&server_pack_layers.empty())status.note=scene.restore_local_texture_preview()?"Original local textures restored":"Local texture restore failed or flat fallback";
            sync_sound();
            cue_audio.set_volume(session_menu.volume());
            if((down&(KEY_UP|KEY_DOWN|KEY_TOUCH))&&action.action==mc::SessionMenuAction::none)play_local(mc::AudioCue::select);
            if(!was_settings&&(down&KEY_R)&&!status.live_view){
                const auto* selected=session_menu.selected_profile();if(selected&&profile_editor.open_existing(*selected)){profiles_open=false;consoleClear();continue;}status.note="Select a Java profile to edit";
            }
            if(!was_settings&&(down&KEY_X)){
                profiles_open=false;const bool chat=status.live_view&&status.session.active()&&status.session.state()==mc::State::play;
                if(!chat){if(profile_editor.open_new(server_profiles)){profile_editor.begin_endpoint(keyboard);keyboard_drawn_revision=UINT64_MAX;}else status.note="Profile limit reached";continue;}
                if(chat){chat_connection=status.session.connection_generation();chat_world=status.session.world_generation();}
                keyboard.open(chat?mc::KeyboardPurpose::chat:mc::KeyboardPurpose::endpoint,chat&&status.online_view&&!status.session.signed_chat_ready()?"/":"");keyboard_drawn_revision=UINT64_MAX;continue;
            }
            if(!was_settings&&(down&KEY_Y)){
                if(session_menu.fabric().enabled){status.note="Native Fabric profile not qualified; choose Vanilla";continue;}
                if(save_sandbox_now()){sandbox_active=false;status.reconnect(scene,session_menu.mods().has(mc::NativeMod::server_notices),mc::launcher_client_preferences(session_menu.settings()),session_menu.fabric().enabled);profiles_open=false;launcher_open=launcher_dirty=paint_landscape=true;launcher.page=mc::LaunchPage::connecting;controls.reset();ui_latch.clear();consoleClear();}
                else status.note="Sandbox save failed; reconnect refused";
                continue;
            }
            if(action.action==mc::SessionMenuAction::connect){
                if(session_menu.fabric().enabled){status.note="Native Fabric profile not qualified; choose Vanilla";continue;}
                const auto& selected=action.profile;
                if(selected.edition==mc::ServerEdition::java){
                    if(!save_sandbox_now()){status.note="Sandbox save failed; connect refused";continue;}
                    sandbox_active=false;play_local(mc::AudioCue::confirm);scene.visual_probe=false;status.request_endpoint(scene,selected.endpoint,selected.purpose==mc::ServerPurpose::fixture,selected.assume_vanilla_779,session_menu.mods().has(mc::NativeMod::server_notices),mc::launcher_client_preferences(session_menu.settings()),session_menu.fabric().enabled);sync_sound();profiles_open=false;launcher_open=launcher_dirty=paint_landscape=true;launcher.page=mc::LaunchPage::connecting;controls.reset();ui_latch.clear();consoleClear();continue;
                }
                status.note="Bedrock transport not supported";play_local(mc::AudioCue::deny);
            }else if(action.action==mc::SessionMenuAction::cancel||action.action==mc::SessionMenuAction::disconnect){
                if(status.joined_play()&&status.session.negotiated_protocol())mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::online_disconnected);
                status.stop_to_demo(scene);sync_sound();profiles_open=false;consoleClear();
                launcher_open=launcher_dirty=paint_landscape=true;launcher.page=mc::LaunchPage::servers;
                launcher.notice="Disconnected";controls.reset();ui_latch.clear();hud.hide();continue;
            }else if(action.action==mc::SessionMenuAction::resume){profiles_open=false;consoleClear();draw_play_hud();continue;}
            else if(action.action==mc::SessionMenuAction::respawn&&scene.game.dead()){scene.game.request_respawn();profiles_open=false;consoleClear();continue;}
            auto text=session_menu.console();
            if(!session_menu.settings_open()){
                text+=(status.online_view?"X command / Y retry / B back\n":status.live_view&&status.session.active()?"X chat / Y retry / B back\n":"X add / R edit / Y retry / B back\n");

                text+=mc::ui_safe_line(status.note,39)+"\n";
            }else text+=scene.local_override_active()?"Y restore original textures\n":cue_ready?"R test audio\n":"NDSP unavailable\n";
            if(text!=previous_menu){present_modal([&](uint16_t* fb){mc::draw_session_menu(fb,session_menu);});previous_menu=std::move(text);}
            status.pump(scene);sync_sound();gspWaitForVBlank();continue;
        }
        if((down&KEY_DRIGHT)&&!replayed_ui&&hud.visible&&status.joined_play()&&status.live_loaded&&
           !status.world_change&&!controls.inventory()&&scene.game.container_id()<=0&&!scene.game.dead()&&
           keyboard.state()==mc::KeyboardState::closed){
            chat_connection=status.session.connection_generation();chat_world=status.session.world_generation();
            keyboard.open(mc::KeyboardPurpose::chat,status.online_view&&!status.session.signed_chat_ready()?"/":"");keyboard_drawn_revision=UINT64_MAX;hud.hide();down=0;
        }
        auto rename_valid=[&](){return status.session.active()&&scene.game.anvil_container()&&scene.game.container_known()&&rename_connection==status.session.connection_generation()&&rename_world==status.session.world_generation()&&rename_window==scene.game.container_id()&&rename_state==scene.game.container_state();};
        if(keyboard.state()==mc::KeyboardState::editing){
            if(keyboard.purpose()==mc::KeyboardPurpose::rename&&!rename_valid())keyboard.cancel();
            if(keyboard.purpose()==mc::KeyboardPurpose::chat){
                touchPosition t{};if(down&KEY_TOUCH)hidTouchRead(&t);
                if(!status.session.active()||status.session.connection_generation()!=chat_connection||status.session.world_generation()!=chat_world){
                    chat_history_open=chat_suggestions_open=false;chat_actions_ui={};keyboard.cancel();
                }else if(chat_actions_ui.visible){
                    const auto& records=status.session.chat_actions();
                    if(!chat_actions_ui.sync(records,chat_connection)){keyboard_drawn_revision=UINT64_MAX;}
                    else{
                        mc::ChatActionDecision decision=mc::ChatActionDecision::none;
                        if(down&KEY_B)chat_actions_ui.back();
                        else if(down&KEY_UP)chat_actions_ui.move(records,-1);
                        else if(down&KEY_DOWN)chat_actions_ui.move(records,1);
                        else if(down&KEY_LEFT)chat_actions_ui.move(records,-int(mc::ChatActionUi::page_size));
                        else if(down&KEY_RIGHT)chat_actions_ui.move(records,int(mc::ChatActionUi::page_size));
                        else if(down&KEY_TOUCH)decision=chat_actions_ui.touch(records,t.px,t.py);
                        else if(down&KEY_A)decision=chat_actions_ui.activate(records);
                        if(decision==mc::ChatActionDecision::suggest){
                            if(const auto* chosen=chat_actions_ui.action(records))keyboard.replace_text(chosen->value);
                            chat_actions_ui.visible=false;
                        }else if(decision==mc::ChatActionDecision::run){
                            const auto ok=status.session.execute_chat_action(chat_actions_ui.revision,chat_actions_ui.action_index,true,chat_connection);
                            status.note=ok?"Command request sent":"Command action refused or expired";
                            chat_actions_ui.visible=false;
                        }
                        if(chat_actions_ui.visible)present_modal([&](uint16_t* fb){mc::draw_chat_actions(fb,chat_actions_ui,records,session_menu.input().layout);});
                        else keyboard_drawn_revision=UINT64_MAX;
                    }
                    status.pump(scene);sync_sound();gspWaitForVBlank();continue;
                }else if(!chat_history_open&&!chat_suggestions_open&&(down&KEY_TOUCH)&&t.px>=218&&t.py>=65&&t.py<79&&!status.session.chat_actions().empty()){
                    if(chat_actions_ui.open(status.session.chat_actions(),chat_connection))
                        present_modal([&](uint16_t* fb){mc::draw_chat_actions(fb,chat_actions_ui,status.session.chat_actions(),session_menu.input().layout);});
                    down=0;status.pump(scene);gspWaitForVBlank();continue;
                }else if(chat_history_open){
                    if((down&KEY_B)||((down&KEY_TOUCH)&&t.py>=200&&t.px>=216)){chat_history_open=false;keyboard_drawn_revision=UINT64_MAX;consoleClear();}
                    else{
                        if((down&KEY_UP)||((down&KEY_TOUCH)&&t.py>=200&&t.px<108))chat_history_offset+=18;
                        if((down&KEY_DOWN)||((down&KEY_TOUCH)&&t.py>=200&&t.px>=108&&t.px<216))chat_history_offset=chat_history_offset>18?chat_history_offset-18:0;
                        auto view=mc::chat_history_console(scene.game.chat_history(),chat_history_offset);
                        if(view!=chat_modal_text){present_modal([&](uint16_t* fb){mc::draw_text_modal(fb,view,chat_history_open?mc::TextModal::chat_history:mc::TextModal::suggestions,session_menu.input().layout);});chat_modal_text=std::move(view);}
                    }
                    status.pump(scene);sync_sound();gspWaitForVBlank();continue;
                }else if(chat_suggestions_open){
                    const auto& choices=status.session.suggestions().choices;
                    const bool ready=status.session.suggestion_ready();
                    if((down&KEY_B)||((down&KEY_TOUCH)&&t.py>=208)){chat_suggestions_open=false;keyboard_drawn_revision=UINT64_MAX;consoleClear();}
                    else if(ready&&!choices.empty()){
                        if((down&KEY_UP)&&suggestion_selection)suggestion_selection--;
                        if((down&KEY_DOWN)&&suggestion_selection+1<choices.size())suggestion_selection++;
                        const size_t page=suggestion_selection/20*20;
                        bool choose=down&KEY_A;
                        if((down&KEY_TOUCH)&&t.py>=24&&t.py<184){
                            const size_t n=page+(t.py-24)/8;
                            if(n<choices.size()){suggestion_selection=n;choose=true;}
                        }
                        if(choose){
                            std::string completed;
                            if(status.session.complete_suggestion(keyboard.text(),suggestion_selection,completed))keyboard.replace_text(completed);
                            chat_suggestions_open=false;keyboard_drawn_revision=UINT64_MAX;consoleClear();
                        }
                    }
                    if(chat_suggestions_open){
                        std::string view="SERVER COMMAND SUGGESTIONS\n";
                        view+=ready?std::to_string(choices.size())+" choices\n\n":monotonic_ms()-suggestion_started>10000?"No response; B back\n\n":"Waiting for server...\n\n";
                        if(ready){size_t page=suggestion_selection/20*20;for(size_t i=page;i<page+20&&i<choices.size();++i)view+=(i==suggestion_selection?"> ":"  ")+mc::ui_safe_line(choices[i],37)+"\n";}
                        view+="\nA/tap complete / UP DOWN / B back";
                        if(view!=chat_modal_text){present_modal([&](uint16_t* fb){mc::draw_text_modal(fb,view,chat_history_open?mc::TextModal::chat_history:mc::TextModal::suggestions,session_menu.input().layout);});chat_modal_text=std::move(view);}
                    }
                    status.pump(scene);sync_sound();gspWaitForVBlank();continue;
                }else if((down&KEY_Y)||((down&KEY_TOUCH)&&t.py>=16&&t.py<24&&t.px<160)){
                    chat_history_open=true;chat_history_offset=0;chat_modal_text.clear();down=0;continue;
                }else if((down&KEY_R)||((down&KEY_TOUCH)&&t.py>=16&&t.py<24&&t.px>=160)){
                    if(status.session.request_suggestions(keyboard.text(),chat_connection)){
                        chat_suggestions_open=true;suggestion_selection=0;suggestion_started=monotonic_ms();chat_modal_text.clear();down=0;continue;
                    }
                    down=0;
                }
            }
            if(down&KEY_TOUCH){touchPosition t{};hidTouchRead(&t);keyboard.touch(t.px,t.py);}
            if(down&KEY_A){keyboard.accept();}if(down&KEY_B){keyboard.cancel();}if(down&KEY_X){keyboard.backspace();}
            if(down&KEY_LEFT)keyboard.move_caret(-1);
            if(down&KEY_RIGHT)keyboard.move_caret(1);
            if(keyboard.state()==mc::KeyboardState::editing){const bool actions_available=keyboard.purpose()==mc::KeyboardPurpose::chat&&!status.session.chat_actions().empty();if(keyboard_drawn_revision!=keyboard.revision()||chat_actions_button_drawn!=actions_available){present_modal([&](uint16_t* fb){mc::draw_touch_keyboard(fb,keyboard,session_menu.input().layout,actions_available);});keyboard_drawn_revision=keyboard.revision();chat_actions_button_drawn=actions_available;}status.pump(scene);sync_sound();gspWaitForVBlank();continue;}
        }
        {auto chat_status=status.session.take_chat_status();if(!chat_status.empty())status.note=std::move(chat_status);}
        if(keyboard.state()==mc::KeyboardState::accepted){
            if(keyboard.purpose()==mc::KeyboardPurpose::rename){if(!rename_valid()||!controls.submit_anvil_rename(scene.game,keyboard.text()))status.note="Anvil rename refused or expired";}
            else if(keyboard.purpose()==mc::KeyboardPurpose::chat){
                const auto now=osGetTime();constexpr uint64_t epoch_delta=2208988800000ULL;
                if(status.session.world_generation()!=chat_world)status.note="Chat session changed";
                else if(!keyboard.text().empty()&&keyboard.text()[0]=='/'){
                    status.note=status.session.send_chat_command(keyboard.text(),chat_connection)?"Command sent; awaiting server":"Command not sent";
                }else if(status.online_view)status.note=now>epoch_delta&&status.session.send_signed_chat(keyboard.text(),now-epoch_delta,chat_connection)?"Signing message":"Signed chat not sent";
                else if(now<=epoch_delta||!status.session.send_controlled_chat(keyboard.text(),now-epoch_delta,svcGetSystemTick(),chat_connection))status.note="Controlled local chat refused";
                else status.note="Chat sent to controlled fixture";
            }
            else if(profile_editor.editing()){if(!profile_editor.accept_endpoint(keyboard))status.note="Invalid server address";}
            else {status.note="Use server profile editor to connect";}
            keyboard.close();gspWaitForVBlank();continue;}
        if(keyboard.state()==mc::KeyboardState::cancelled){chat_history_open=chat_suggestions_open=false;keyboard.close();gspWaitForVBlank();continue;}
        if(demo_diagnostics&&!status.live_view&&(down&KEY_ZR)){scene.visual_probe=false;demo_diagnostics=false;fixture_auto=bool(held&KEY_L);fixture_auto_started=0;status.request(scene,true);stats_start=now;frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;telemetry.reset();}
        auto start_bench=[&](unsigned index){
            status.stop_to_demo(scene);scene.clear();scene.world=mc::World{24u*1024u*1024u,16384};scene.game.reset();
            bench_index=index;scene.visual_probe=false;scene.bench_union=true;scene.fixed_radius=scene.fixed_radius?scene.fixed_radius:4;scene.radius=scene.fixed_radius;bench_plan=mc::bench_positions(scene.radius+2);bench_pos=0;bench_steady=0;bench_loading=true;benchmarking=true;
            auto kind=mc::BenchWorld(bench_index);auto cam=mc::bench_camera(kind,0);scene.game.spawn({cam.x,cam.y,cam.z},cam.yaw,cam.pitch);
            status.note=std::string("Benchmark ")+mc::bench_world_name(kind);trace.begin(scene.run_label((std::string(mc::bench_world_name(kind))+"_load").c_str()),scene.worker.core());
            bench_started=monotonic_ms();last=stats_start=bench_started;frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;telemetry.reset();
        };
        if(demo_diagnostics&&!status.live_view&&(down&KEY_Y)&&(held&KEY_X)){start_bench(0);}
        else if((benchmarking||demo_diagnostics)&&!status.live_view&&(down&KEY_Y)&&!(held&KEY_L)){status.stop_to_demo(scene);if(benchmarking)scene.reset_demo();benchmarking=false;trace.finish();status.note="Returned to local demo";}
        if(benchmarking&&(down&(KEY_SELECT|KEY_ZR))){trace.finish();scene.bench_union=false;benchmarking=false;}
        if(benchmarking){
            auto kind=mc::BenchWorld(bench_index);
            if(bench_loading){
                for(unsigned n=0;n<4&&bench_pos<bench_plan.size();++n){auto p=bench_plan[bench_pos++];mc::generate_bench_section(kind,p,bench_data);if(scene.world.put_section(p,bench_data.data()))scene.mark_dirty(p);}
                bool near_dirty=std::any_of(scene.dirty.begin(),scene.dirty.end(),[&](auto p){return scene.build_nearby(p,scene.radius);});
                if(bench_pos==bench_plan.size()&&((!near_dirty&&scene.in_flight.empty()&&scene.coverage(true).resolved==scene.coverage(true).expected)||now-bench_started>=45000)){
                    bench_loading=false;status.note=scene.coverage(true).resolved==scene.coverage(true).expected?"Full mesh target resolved":"Partial mesh coverage (45s limit)";trace.begin(scene.run_label((std::string(mc::bench_world_name(kind))+"_steady").c_str()),scene.worker.core());bench_steady=monotonic_ms();last=stats_start=bench_steady;frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;telemetry.reset();
                }
            }else{
                double seconds=(now-bench_steady)/1000.;auto cam=mc::bench_camera(kind,seconds);scene.game.spawn({cam.x,cam.y,cam.z},cam.yaw,cam.pitch);
                if(now-bench_steady>=15000){if(bench_index+1<unsigned(mc::BenchWorld::count))start_bench(bench_index+1);else{trace.finish();benchmarking=false;scene.reset_demo();status.note="Six local worlds completed";}}
            }
        }
        if(early_attempts<4){startup_stage("early frame before network");++early_attempts;}else early_attempts=5;
        auto net_tick=svcGetSystemTick();status.pump(scene);sync_sound();
        if(status.joined_play()&&status.owner_vanilla&&scene.vanilla_assets)scene.bind_biomes(status.live_registry,true);
        if(status.world_change){particles.clear();atmosphere_clock.reset();last_control={};last_health=-1;damage_until=0;prior_mining=false;last_blocker=UINT32_MAX;down=0;pending_press=0;feedback_until=0;demo_diagnostics=false;hud={};scene.camera_offset={};scene.spectator_camera={};controls.reset();mining_policy_valid=false;dead_modal=false;inspect_open=false;inspect_text.clear();sync_sound();status.world_change=false;}
        // Audio is opt-in: never initialize the optional DSP in a network or GPU-pump path.
        sync_sound();
        const bool active_fixture=status.joined_play();
        if(active_fixture&&!fixture_play_trace){trace.begin(scene.run_label(status.online_view?"java_online":fixture_auto?"fixture_scripted_connected":"fixture_connected"),scene.worker.core());fixture_play_trace=true;fixture_auto_started=monotonic_ms();last=stats_start=fixture_auto_started;}
        if(!active_fixture&&fixture_play_trace){trace.finish();fixture_play_trace=false;}
        net_sum+=(svcGetSystemTick()-net_tick)/CPU_TICKS_PER_MSEC;scene.retire_missing();

        const bool gameplay_screen=!benchmarking&&!scene.visual_probe&&scene.game.ready()&&
            !scene.game.dead()&&status.session.pending_packs().empty()&&
            (status.live_view?(status.joined_play()&&status.live_loaded):!demo_diagnostics&&!status.active());
        const bool inventory_before=controls.inventory();
        const bool play=gameplay_screen&&!inventory_before&&scene.game.container_id()<=0&&
            !replayed_ui&&!(status.live_view&&fixture_auto&&!status.online_view);
        const bool opening=play&&status.live_view&&(down&(KEY_X|KEY_Y));
        const bool closing=inventory_before&&(down&KEY_A);
        const bool switching_inventory=opening||closing;
        const bool active=play&&!opening;
        if(opening)focus.open(down&KEY_Y,scene.game.selected_slot());
        if(!inventory_before&&scene.game.container_id()>0)focus.index=0;
        if(active&&!(down&KEY_TOUCH))bump(down);
        bool hud_changed=slot_dirty;slot_dirty=false;
        if(active&&(down&KEY_DUP)&&hud.visible&&!(down&KEY_TOUCH)){
            hud.cycle_view();hud_changed=true;
        }
        if(!gameplay_screen||inventory_before||scene.game.container_id()>0||switching_inventory){
            if(hud.visible)consoleClear();
            hud.hide();
            // The same tap must never activate an inventory slot on opening,
            // or activate a gameplay key on closing.
            if(switching_inventory||(scene.game.container_id()>0&&!inventory_before))down&=~KEY_TOUCH;
        }else if(hud.visible&&(down&KEY_TOUCH)){
            touchPosition t{};hidTouchRead(&t);
            if(hud.tap(t.px,t.py)){down&=~KEY_TOUCH;hud_changed=true;}
        }
        mc::Input in=read_game_input(held,session_menu.input(),seconds);
        if(active){apply_physical_toggle(in);hud.merge_motion(in,touch_motion);hud.movement(in,now);}
        else if(!demo_diagnostics||scene.visual_probe||replayed_ui||(held&KEY_L))in={};
        if(fixture_auto&&!status.online_view&&active_fixture&&status.live_loaded){
            // Explicit L+ZR, verified synthetic fixture only: deterministic camera
            // movement workload, never a public server or a background account.
            const double t=double(now>=fixture_auto_started?now-fixture_auto_started:0)/1000.;in={};in.forward=1.f;in.yaw_delta=float(seconds*8.);in.jump=std::fmod(t,2.)<.2;
        }
        if(!scene.game.dead()){dead_modal=false;death_notice.clear();}
        if(!benchmarking&&status.joined_play()){
            scene.game.set_movement_tuning(status.session.observed_movement(scene.verified_gameplay_tables));
            if(scene.verified_gameplay_tables){
                // Only verified owner session may bind local facts. Current server metadata and tags still govern eligibility.
                scene.bind_verified_recipe_tables();scene.game.set_recipe_tag_query([](void* context,const std::string& tag,uint32_t item){const auto& tags=static_cast<mc::ClientSession*>(context)->registry_tags();auto registry=tags.find("minecraft:item");if(registry==tags.end())return -1;auto row=registry->second.find(tag);if(row==registry->second.end())return -1;return std::find(row->second.begin(),row->second.end(),item)!=row->second.end()?1:0;},&status.session);
                scene.game.set_enchantment_name_query([](void* context,uint32_t id,std::string& name){const auto* row=static_cast<mc::ModRegistry*>(context)->find_id("minecraft:enchantment",id);if(!row)return false;name=row->name;return true;},&status.live_registry);
                scene.game.set_entity_bounds([](void* context,const mc::EntityState& e,mc::Box& box){return static_cast<mc::ClientSession*>(context)->verified_entity_bounds(e,true,box);},&status.session);
                const auto& meta=status.session.world_metadata();const bool survival=meta.game_mode_known&&meta.game_mode==0;const bool modifiers=status.session.default_mining_modifiers_known(true);const uint64_t revision=status.session.tags_revision();
                if(!mining_policy_valid||survival!=last_mining_survival||modifiers!=last_mining_modifiers||revision!=last_mining_tags){
                    if(scene.bare_bound)scene.bare_rules.bind(controls,survival,modifiers);
                    if(scene.tool_bound){auto tags=status.session.registry_tags().find("minecraft:block");if(tags!=status.session.registry_tags().end())scene.tool_rules.bind(controls,survival,modifiers,tags->second);else controls.set_tool_mining(nullptr,nullptr,false,false);}
                    last_mining_survival=survival;last_mining_modifiers=modifiers;last_mining_tags=revision;mining_policy_valid=true;
                }
            }
            mc::ControlFrame control{};control.move=in;
            control.server_decides_use=status.online_view;
            control.inventory_toggle=opening;
            control.close_pressed=closing;
            control.drop_pressed=active&&(down&KEY_DDOWN);
            if(!active||control.drop_pressed)block_trigger=false;
            else if(down&KEY_ZR)block_trigger=true;
            control.mine_held=block_trigger&&bool((held|down)&KEY_ZR);
            const bool attack=control.mine_held&&(down&KEY_ZR);
            const bool use=active&&(down&KEY_ZL)&&!control.drop_pressed;
            control.finish_pressed=use&&control.mine_held&&!attack;
            if(attack||(use&&!control.mine_held)){
                if(scene.game.crosshair_entity(scene.query(),control.attack_entity_id,control.interact_offset)){
                    control.attack_pressed=attack;control.interact_pressed=!attack;
                    control.interact_secondary=in.sneak;
                    control.mine_held=block_trigger=false;
                }else if(attack){
                    if(!scene.game.target(scene.query()).hit){control.punch_pressed=true;control.mine_held=block_trigger=false;}
                }else if(in.sneak||!scene.game.target(scene.query()).hit)control.use_item_pressed=true;
                else control.use_pressed=true;
            }
            touchPosition t{};if(held&KEY_TOUCH){hidTouchRead(&t);control.touch_x=t.px;control.touch_y=t.py;}
            control.touch_pressed=(active||(inventory_before&&!closing)||scene.game.dead())&&bool(down&KEY_TOUCH);control.secondary_click=controls.inventory()&&bool(held&KEY_L);
            if(inventory_before&&!closing){
                if(control.touch_pressed){
                    touchPosition p{};hidTouchRead(&p);
                    mc::inventory_view_into(scene.game,true,controls.container_page(),input_inventory_view);const auto& v=input_inventory_view;
                    for(size_t i=0;i<v.count;++i){const auto& cell=v.cells[i];if(p.px>=cell.x&&p.px<cell.x+cell.w&&p.py>=cell.y&&p.py<cell.y+cell.h){focus.index=int(i);break;}}
                }
                control.drag_pressed=bool((down&KEY_TOUCH)&&((held&KEY_R)||inventory_modes.spread()));control.drag_one=control.drag_pressed&&bool(held&KEY_L);
                control.drag_held=scene.game.drag_active()&&bool(held&KEY_TOUCH);
                control.drag_released=scene.game.drag_active()&&!(held&KEY_TOUCH);
                control.shift_click=control.touch_pressed&&bool(held&KEY_Y)&&!(held&(KEY_L|KEY_R));
                if(control.touch_pressed&&(held&KEY_X)&&!(held&(KEY_L|KEY_R|KEY_Y)))control.hotbar_swap_index=scene.game.selected_slot();
            }
            bool redraw_inventory=false;
            const u32 nav=down?(down&~(KEY_X|KEY_Y)):inventory_action;
            if(inventory_before&&!closing&&!scene.game.drag_active()&&!(held&KEY_TOUCH)&&
               (nav&(physical_dpad|KEY_B|KEY_ZL|KEY_ZR|KEY_X|KEY_Y))){
                mc::inventory_view_into(scene.game,true,controls.container_page(),input_inventory_view);auto& view=input_inventory_view;
                const int dx=int(bool(down&KEY_DRIGHT))-int(bool(down&KEY_DLEFT));
                const int dy=int(bool(down&KEY_DDOWN))-int(bool(down&KEY_DUP));
                focus.index=mc::inventory_focus_move(view,focus.index,dx,dy);
                if(view.remote_menu&&view.pages>1&&(down&(KEY_ZL|KEY_ZR))&&!(down&(KEY_B|KEY_X|KEY_Y))){
                    control.touch_pressed=true;control.touch_x=(down&KEY_ZL)?35:280;control.touch_y=200;
                    focus.index=0;
                }else if(view.count&&(nav&(KEY_B|KEY_Y|KEY_X))){
                    const auto& cell=view.cells[focus.index];
                    if(cell.actionable){
                        control.touch_pressed=true;
                        control.touch_x=cell.x+cell.w/2;control.touch_y=cell.y+cell.h/2;
                        control.shift_click=nav&KEY_Y;
                        if(nav&KEY_X)control.hotbar_swap_index=scene.game.selected_slot();
                    }
                }
                redraw_inventory=true;
            }
            control.respawn_pressed=dead_modal&&scene.game.dead()&&((down&KEY_A)||(control.touch_pressed&&t.py>=72&&t.py<128));
            auto result=controls.update(scene.game,scene.query(),seconds,control);
            last_control=result;
            const auto blocker=unsigned(result.mining_timing.blocker);
            if((control.mine_held||attack||prior_mining)&&(attack||result.mining!=prior_mining||blocker!=last_blocker||now-last_mining_report>=1000)){
                const auto& player=scene.game.player();char line[256];
                std::snprintf(line,sizeof line,"Mining held=%u edge=%u active=%u hit=%u state=%lu blocker=%u ticks=%lu progress=%.2f ground=%u dryknown=%u mods=%u table=%u tool=%u item=%lu",
                    unsigned(control.mine_held),unsigned(attack),unsigned(result.mining),unsigned(result.aim.hit),(unsigned long)result.aim.state,blocker,(unsigned long)result.mining_timing.ticks,result.mining_progress,
                    unsigned(player.on_ground),unsigned(player.fluid_contact_known),unsigned(last_mining_modifiers),unsigned(scene.bare_bound),unsigned(scene.tool_bound),(unsigned long)result.mining_timing.item);
                startup_stage(line);
                if(attack){
                    if(auto* meta=status.session.local_survival()){
                        for(auto key:{7u,24u}){auto it=meta->attributes.find(key);if(it!=meta->attributes.end()){
                            std::snprintf(line,sizeof line,"Mining attribute %u base=%.3f modifiers=%u effects=%u",key,it->second.base,unsigned(it->second.modifiers.size()),unsigned(meta->effects.size()));startup_stage(line);}
                        }
                    }
                }
                last_mining_report=now;last_blocker=blocker;
            }
            prior_mining=result.mining;
            if(result.inventory&&inventory_before&&(redraw_inventory||control.touch_pressed||control.drag_released))draw_inventory();
            if(result.dead){
                bool redraw=death_notice.sync(status.session.death_message());
                if(down&KEY_UP)redraw=death_notice.move(-int(mc::DeathNoticeUi::visible_lines))||redraw;
                else if(down&KEY_DOWN)redraw=death_notice.move(int(mc::DeathNoticeUi::visible_lines))||redraw;
                else if(control.touch_pressed&&t.py>=203)redraw=death_notice.move(t.px<160?-int(mc::DeathNoticeUi::visible_lines):int(mc::DeathNoticeUi::visible_lines))||redraw;
                if(redraw||!dead_modal){dead_modal=true;present_modal([&](uint16_t* fb){mc::draw_death_screen(fb,status.note,session_menu.input().layout,&death_notice);});}
            }
            if(control.respawn_pressed&&!result.action_failed)status.note="Respawn requested; waiting for server";
            if(result.action_failed){
                feedback="Cannot interact with this item";
                feedback_until=now+1400;hud_changed=true;
                if(down&(KEY_ZL|KEY_ZR|KEY_DDOWN))play_local(mc::AudioCue::deny);
            }else if(active&&(use||attack))play_local(mc::AudioCue::select);
            const auto& walker=scene.game.player();
            const auto dx=walker.position.x-last_step.x,dz=walker.position.z-last_step.z;
            if(!active||!walker.on_ground||walker.crouching||walker.in_water||
               (!in.forward&&!in.strafe)||dx*dx+dz*dz>16){
                last_step=walker.position;
            }else if(dx*dx+dz*dz>=1.8&&now>=step_at){
                play_local(mc::AudioCue::step);step_at=now+180;last_step=walker.position;
            }
        }else{scene.game.set_movement_tuning({});controls.reset();mining_policy_valid=false;if(!benchmarking&&!status.live_view&&!scene.visual_probe)scene.game.update(seconds,in,scene.query());}
        if(active&&!status.live_view&&(down&KEY_TOUCH)){touchPosition t{};hidTouchRead(&t);if(t.py>=180){slot=std::min(8,int(t.px/36));hud_changed=true;}}
        if(active&&!status.live_view&&(down&(KEY_ZR|KEY_ZL))){
            auto hit=scene.game.target(scene.query());
            if(hit.hit){
                const auto p=hit.block;
                if(down&KEY_ZR){if(scene.world.set_block(p.x,p.y,p.z,0))scene.mark_block(p.x,p.y,p.z);}
                else {
                    static constexpr int offset[6][3]={{0,-1,0},{0,1,0},{0,0,-1},{0,0,1},{-1,0,0},{1,0,0}};
                    const auto& d=offset[static_cast<unsigned>(hit.face)];
                    const int x=p.x+d[0],y=p.y+d[1],z=p.z+d[2];
                    if(scene.world.has_section(mc::section_position(x,y,z))&&scene.world.block(x,y,z)==0&&scene.world.set_block(x,y,z,1+slot%3))scene.mark_block(x,y,z);
                }
            }
        }
        if(sandbox_active&&now>=sandbox_saved_at&&now-sandbox_saved_at>=20000){
            if(!save_sandbox_now())status.note="Sandbox autosave failed; world retained";
        }
        if(controls.inventory()){
            hud.hide();
            if(!inventory_before)draw_inventory();
        }else if(gameplay_screen&&!scene.game.dead()&&scene.game.container_id()<=0&&
                 (!hud.visible||hud_changed||(down&KEY_TOUCH)||
                  (status.live_view&&(last_notice_key!=status.session.notices().presentation_key(mc::notice_clock_ms())||last_multiplayer_info!=status.session.multiplayer_info().revision||last_native_notice!=visible_native_notice()))))draw_play_hud();

        // Offset only the rendering camera, leaving aim and simulation at the player's eyes.
        if(!status.live_view&&!scene.visual_probe&&scene.game.player().position.y<0)scene.game.spawn({8,9,8},0,12);
        const auto& player_pos=scene.game.player().position;
        if(benchmarking||scene.visual_probe||scene.game.dead())hud={};
        scene.camera_offset=mc::follow_camera(hud.view,{player_pos.x,scene.game.eye_y(),player_pos.z},
                                              scene.game.direction(),scene.query(),scene.game.player_scale());
        if(status.live_view&&status.live_loaded&&!benchmarking)scene.update_spectator_camera(status.session);else scene.spectator_camera={};
        scene.camera_fov=benchmarking||scene.visual_probe?65.f:
            script_view.fov>0&&native_script.active()?script_view.fov:session_menu.settings().mods.fov();
        if(early_attempts<=4)startup_stage("early frame before mesh");
        const auto mesh_tick=svcGetSystemTick();scene.update_chest_events(now);scene.update_piston_visuals(status.session,status.live_registry,status.live_view&&status.live_loaded);scene.refresh_pvs(now);scene.rebuild_one();if(early_attempts<=4)startup_stage("early frame mesh completed");mesh_sum+=(svcGetSystemTick()-mesh_tick)/CPU_TICKS_PER_MSEC;
        const auto& p=scene.game.player().position;
        const auto dir=scene.render_direction();
        const auto cam=scene.camera();
        const mc::Vec3 render_eye{cam.x,cam.y,cam.z};
        C3D_FVec eye=FVec4_New(cam.x,cam.y,cam.z,1),look=FVec4_New(cam.x+dir.x,cam.y+dir.y,cam.z+dir.z,1),up=FVec4_New(0,1,0,0);
        Mtx_PerspTilt(&proj,C3D_AngleFromDegrees(scene.camera_fov),400.0f/240.0f,.1f,float(scene.far_distance()),false);
        C3D_Mtx view,mvp;Mtx_LookAt(&view,eye,look,up,false);Mtx_Multiply(&mvp,&proj,&view);
        // World presentation uses observed registry/clock/weather, never the
        // synthetic scenario clock. Existing immutable terrain lighting stays
        // authoritative; this pass does not force chunk remeshing.
        mc::BiomeEnvironment environment{};
        if(scene.biome_bound&&scene.lighting)
            environment=scene.biome_tints.environment(*scene.lighting,int32_t(std::floor(render_eye.x)),int32_t(std::floor(render_eye.y)),int32_t(std::floor(render_eye.z)));
        mc::AtmosphereFrame atmosphere;
        if(status.live_view&&status.live_loaded&&!benchmarking)
            atmosphere=atmosphere_clock.sample(status.session.world_metadata(),status.live_registry,status.session.dimension_name(),environment,now);
        if(scene.item_icons)scene.item_icons->set_dynamic_context(mc::observed_item_icon_context(status.session.world_metadata(),atmosphere,status.session.dimension_name(),scene.game.player(),status.live_view&&status.live_loaded&&!benchmarking&&scene.game.ready()));
        // A known dynamic clock/compass may change even if the hotbar slot
        // does not. Refresh the lower UI at a bounded 5 Hz only when such
        // an actual item is visible; normal static inventory has no redraw.
        if(status.live_view&&status.live_loaded&&gameplay_screen&&scene.item_icons&&now>=next_dynamic_ui&&!extension_keyboard.visible){
            next_dynamic_ui=now+200;
            bool dynamic=false;
            const auto has_dynamic=[&](const mc::ItemStack& item){return item.count>0&&scene.item_icons->dynamic_item(item.item);};
            if(controls.inventory()){
                if(scene.game.container_known()){
                    for(size_t i=0;i<scene.game.slot_count()&&!dynamic;++i)
                        if(!scene.game.slot_predicted(i)&&has_dynamic(scene.game.slots()[i]))dynamic=true;
                    if(!scene.game.cursor_predicted()&&has_dynamic(scene.game.cursor()))dynamic=true;
                }else for(size_t i=0;i<scene.game.player_inventory().size()&&!dynamic;++i)
                    if(scene.game.player_inventory_slot_known(i)&&has_dynamic(scene.game.player_inventory()[i]))dynamic=true;
                if(dynamic)draw_inventory();
            }else if(hud.visible){
                for(size_t i=0;i<9&&!dynamic;++i){mc::ItemStack item;bool predicted=false;
                    if(scene.game.hotbar_item(i,item,predicted)&&!predicted&&has_dynamic(item))dynamic=true;}
                if(dynamic)draw_play_hud();
            }
        }

        if(status.live_view&&status.live_loaded&&!benchmarking)scene.prepare_transparent_order(dir);
        scene.prepare_chest_visuals(render_eye,now);
        scene.textured_actor_ids.clear();scene.local_textured=false;scene.viewmodel_ready=false;scene.actor_leads=scene.actor_pistons=0;scene.actor_trim_seen=scene.actor_trim_bound=0;
        if(status.live_view&&scene.verified_gameplay_tables&&scene.game.ready()&&!benchmarking){
            if(status.online_view&&status.live_loaded&&auth_curl&&now>=skin_check_at&&scene.actor_skins.models()){
                skin_check_at=now+500;
                mc::AuthProfile profile{};uint64_t epoch=0;
                scene.local_uuid_known=status.online_auth&&status.online_auth->online_profile(profile,epoch)&&epoch==status.online_epoch;
                if(scene.local_uuid_known){
                    auto nib=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
                    for(unsigned i=0;i<16;++i){int hi=nib(profile.uuid[i*2]),lo=nib(profile.uuid[i*2+1]);if(hi<0||lo<0){scene.local_uuid_known=false;break;}scene.local_uuid[i]=uint8_t(hi*16+lo);}
                }
                std::vector<std::pair<double,mc::PlayerUuid779>> candidates;
                if(scene.local_uuid_known)candidates.emplace_back(-1,scene.local_uuid);
                for(const auto& actor:scene.game.entities()){
                    auto* name=scene.visual_type(status.live_registry,"minecraft:entity_type",actor.type);
                    if(!name||std::strcmp(name,"minecraft:player")||(scene.local_uuid_known&&actor.uuid==scene.local_uuid))continue;
                    const auto d=actor.visual_position;double dx=d.x-render_eye.x,dy=d.y-render_eye.y,dz=d.z-render_eye.z;
                    double dist=dx*dx+dy*dy+dz*dz;if(dist<=32.*32.)candidates.emplace_back(dist,actor.uuid);
                }
                std::sort(candidates.begin(),candidates.end());
                std::vector<mc::RankedSkinRequest> parsed;parsed.reserve(std::min<size_t>(128,candidates.size()));
                const auto& roster=status.session.multiplayer_info().appearances;
                for(const auto& candidate:candidates){
                    if(parsed.size()>=128)break;
                    auto it=roster.find(candidate.second);mc::PlayerSkinRequest req;
                    if(it==roster.end()||!mc::parse_player_skin_property(it->second.texture_value,req))continue;
                    parsed.push_back({candidate.first,candidate.second,std::move(req)});
                }
                auto plan=mc::plan_skin_residency(std::move(parsed),mc::ActorSkinCatalog::skin_slots);
                const auto& desired=plan.desired;const auto& wanted=plan.wanted;
                scene.player_skin_bindings.clear();
                for(const auto& item:desired){
                    const auto key=mc::skin_identity(item.second);
                    auto it=std::find(scene.player_skin_keys.begin(),scene.player_skin_keys.end(),key);
                    if(it!=scene.player_skin_keys.end()){
                        const unsigned slot=unsigned(it-scene.player_skin_keys.begin());
                        if(scene.actor_skins.skin_available(slot))scene.player_skin_bindings[item.first]=int(slot);
                    }else if(!skin_thread&&!server_pack_thread&&!server_model_thread&&failed_skins.size()<128&&!failed_skins.count(key)){
                        for(unsigned slot=0;slot<scene.player_skin_keys.size();++slot){
                            if(wanted.count(scene.player_skin_keys[slot]))continue;
                            skin_job.request=item.second;skin_job.key=key;skin_job.slot=slot;
                            skin_job.generation=skin_epoch;skin_job.world=status.session.world_generation();
                            skin_job.cancel.store(false);skin_job.done.store(false);
                            skin_thread=threadCreate([](void* arg){auto& j=*static_cast<SkinJob*>(arg);
                                j.result=mc::fetch_player_skin(j.request,"sdmc:/voxellink-auth-ca.pem","sdmc:/voxellink-player-skins",j.cancel,j.pixels);j.done.store(true);
                            },&skin_job,64*1024,0x33,0,false);
                            break;
                        }
                    }
                }
            }
            scene.animate_fluid_tiles(now);
            scene.prepare_actor_visuals(status.session,status.live_registry,render_eye,now,
                                        gameplay_screen&&status.live_loaded&&hud.view==mc::Perspective::first&&!controls.inventory(),
                                        last_control.mining,atmosphere.overworld&&atmosphere.clock_known?atmosphere.daylight:1.f);
            scene.prepare_banner_visuals(status.session,status.live_registry,render_eye);
        }else scene.banner_ready=false;
        if((benchmarking&&bench_index==unsigned(mc::BenchWorld::entities))||status.live_view||scene.camera_offset.external()){
            entity_batch.begin();size_t model_count=0;
            if(benchmarking&&bench_index==unsigned(mc::BenchWorld::entities)){
                auto n=mc::sample_demo_entities(bench_steady&&now>=bench_steady?now-bench_steady:0,{8,10,8},demo_entities.data(),demo_entities.size());
                for(size_t i=0;i<n&&model_count<entity_inputs.size();++i){auto& e=demo_entities[i];entity_inputs[model_count++]={e.position,e.width,e.height,e.yaw,e.pose,e.color,static_cast<int32_t>(i),true,true};}
            }else if(status.live_view)for(const auto& e:scene.game.entities()){
                if(model_count==entity_inputs.size())break;
                if(e.id==scene.spectator_camera.entity)continue;
                if(std::find(scene.textured_actor_ids.begin(),scene.textured_actor_ids.end(),e.id)!=scene.textured_actor_ids.end())continue;
                const auto* type=scene.visual_type(status.live_registry,"minecraft:entity_type",e.type);
                if(type&&mc::no_entity_proxy779(type))continue; // known invisible or dedicated effect entity
                const auto* actor_meta=status.session.survival(e.id);
                if(actor_meta&&actor_meta->visual.flags_known&&(actor_meta->visual.flags&0x20))continue;
                auto proxy=mc::entity_proxy(type,e);proxy.phase=std::sin(float((now+uint64_t(uint32_t(e.id))*79)%1200)*.01047f);
                if(!mc::proxy_contains_camera(proxy,render_eye))entity_inputs[model_count++]=proxy;
            }
            if(!scene.spectator_camera.active()&&scene.camera_offset.external()&&!scene.local_textured){
                const auto& player=scene.game.player();
                const bool moving=std::abs(player.velocity.x)+std::abs(player.velocity.z)>.004;
                // Local-only neutral avatar. Reserve an entry even in a crowded scene.
                if(model_count==entity_inputs.size())--model_count;
                entity_inputs[model_count++]={p,.68f,player.crouching?1.5f:1.8f,player.yaw,
                    std::sin(float(now%560)*.01122f),0x38b691ff,-1,true,moving};
            }
            const auto part_count=mc::build_entity_parts(entity_inputs.data(),model_count,render_eye,entity_parts.data(),entity_parts.size(),entity_stats,48.);
            for(size_t i=0;i<part_count;++i){const auto& e=entity_parts[i];entity_batch.box(e.position,e.width,e.height,e.color);}
            entity_batch.upload();
            if(status.online_view&&status.live_loaded&&now>=report_at){
                report_at=now+10000;
                unsigned players=0,nearby=0,known=0;
                for(const auto& actor:scene.game.entities()){
                    auto* name=scene.visual_type(status.live_registry,"minecraft:entity_type",actor.type);
                    if(!name||std::strcmp(name,"minecraft:player"))continue;
                    ++players;
                    auto d=actor.visual_position;
                    const double x=d.x-render_eye.x,y=d.y-render_eye.y,z=d.z-render_eye.z;
                    if(x*x+y*y+z*z<=48.*48.)++nearby;
                }
                for(unsigned i=0;i<9;++i){mc::ItemStack item;bool predicted=false;known+=scene.game.hotbar_item(i,item,predicted);}
                char msg[256];
                std::snprintf(msg,sizeof msg,"Play actors=%u players=%u within48=%u skins=%u custom=%u bound=%u appearances=%u trim=%u/%u parts=%u verts=%u hotbar=%u sounds=%u routed=%u local=%u volume=%u peakvoices=%u",
                    unsigned(scene.game.entities().size()),players,nearby,unsigned(scene.textured_actor_ids.size()),scene.custom_textured_count,unsigned(scene.player_skin_bindings.size()),unsigned(status.session.multiplayer_info().appearances.size()),scene.actor_trim_bound,scene.actor_trim_seen,
                    unsigned(part_count),unsigned(entity_batch.count),known,received_sounds,played_sounds,local_cues,unsigned(session_menu.volume()),peak_sound_voices);
                startup_stage(msg);
            }
        }else {entity_batch.count=0;entity_stats={};}
        sign_batch.count=0;C3D_Mtx sign_mvp{};
        if(status.live_view&&scene.sign_glyphs.ready()&&scene.vanilla_assets){
            std::vector<std::pair<double,const mc::BlockEntity779*>> signs;
            for(const auto& row:status.session.block_entities().records()){
                const auto& be=row.second;if(!be.tag_retained)continue;
                const double dx=be.x+.5-cam.x,dy=be.y+.5-cam.y,dz=be.z+.5-cam.z;
                const double d=dx*dx+dy*dy+dz*dz;
                if(d>144.||dx*dir.x+dy*dir.y+dz*dir.z<-1.5)continue;
                const auto* name=scene.visual_type(status.live_registry,"minecraft:block_entity_type",be.type);
                if(name&&(std::string_view(name)=="minecraft:sign"||std::string_view(name)=="minecraft:hanging_sign"))
                    signs.emplace_back(d,&be);
            }
            std::sort(signs.begin(),signs.end(),[](auto& a,auto& b){return a.first<b.first;});
            unsigned count=0;size_t vertices=0;
            for(auto& row:signs){
                if(count>=8||vertices>=4800)break;
                const auto& be=*row.second;mc::SignVisual sign;
                const auto state=scene.world.block(be.x,be.y,be.z);const auto* models=scene.geometry(state,&scene);
                if(!models||!mc::decode_sign_visual(be.tag.data(),be.tag.size(),sign))continue;
                for(bool back:{false,true}){
                    auto glyphs=mc::build_sign_glyph_mesh(scene.sign_glyphs,state,sign,back,*models,
                                  be.x-cam.x,be.y-cam.y,be.z-cam.z,4800-vertices,mc::bitmap_visual_glyph,&scene.bitmap_font);
                    if(!glyphs.supported||glyphs.vertices.empty())continue;
                    if(!sign_batch.count)sign_batch.begin();
                    sign_batch.append(glyphs.vertices);vertices+=glyphs.vertices.size();
                }
                ++count;
            }
            if(sign_batch.count){
                sign_batch.upload();C3D_Mtx local_view;Mtx_LookAt(&local_view,FVec4_New(0,0,0,1),FVec4_New(dir.x,dir.y,dir.z,1),up,false);
                Mtx_Multiply(&sign_mvp,&proj,&local_view);
            }
        }
        scene.crack_ready=false;mc::BlockHit crack_hit{};bool same_crack=false,local_crack=false;
        const bool selection_visible=gameplay_screen&&status.live_view&&status.live_loaded&&!controls.inventory()&&!benchmarking&&!scene.spectator_camera.active();
        if(selection_visible){
            crack_hit=scene.game.target(scene.query());same_crack=last_control.mining&&last_control.aim.hit&&last_control.aim.state==crack_hit.state&&
                last_control.aim.block.x==crack_hit.block.x&&last_control.aim.block.y==crack_hit.block.y&&last_control.aim.block.z==crack_hit.block.z;
        }
        if(status.live_view&&status.live_loaded&&!benchmarking&&scene.crack_atlas.side()&&!scene.crack_disabled){
            mc::TexturedMesh crack;
            if(same_crack&&last_control.mining_progress>0){const unsigned stage=unsigned(std::clamp(last_control.mining_progress*10.,0.,9.));crack=mc::build_crack_overlay(scene.query(),crack_hit,stage,scene.crack_atlas,render_eye);local_crack=!crack.vertices.empty();}
            mc::append_remote_crack_overlays(scene.query(),Scene::crack_targets(status.session,0),scene.crack_atlas,render_eye,now,local_crack?&crack_hit.block:nullptr,crack);
            if(!crack.vertices.empty()){
                if(!scene.crack_draw.usable()&&!scene.crack_draw.initialize(scene.crack_atlas,2048,true))scene.crack_disabled=true;
                if(!scene.crack_disabled){scene.crack_ready=scene.crack_draw.upload(crack,nullptr,true);if(!scene.crack_ready){scene.crack_draw.release(true,scene.fallback_program);scene.crack_disabled=true;}}
            }
        }
        if(selection_visible){
            auto selection=mc::build_block_visual_overlay(scene.query(),crack_hit,{cam.x,cam.y,cam.z},same_crack&&!(local_crack&&scene.crack_ready)?last_control.mining_progress:0.);
            if(!selection.empty()){
                if(!sign_batch.count)sign_batch.begin();
                sign_batch.append(selection);sign_batch.upload();
                C3D_Mtx local_view;Mtx_LookAt(&local_view,FVec4_New(0,0,0,1),FVec4_New(dir.x,dir.y,dir.z,1),up,false);
                Mtx_Multiply(&sign_mvp,&proj,&local_view);
            }
        }
        if(gameplay_screen&&status.live_view&&status.live_loaded&&(names_ready||scene.bitmap_font.size())&&!controls.inventory()&&!benchmarking){
            std::vector<std::pair<double,const mc::EntityState*>> labels;
            for(const auto& e:scene.game.entities()){
                if(e.id==scene.spectator_camera.entity)continue;
                const auto p=e.visual_position;const double dx=p.x-cam.x,dy=p.y-cam.y,dz=p.z-cam.z,d=dx*dx+dy*dy+dz*dz;
                if(d>144.||d<.25)continue;
                const auto* meta=status.session.survival(e.id);
                if(meta&&meta->visual.flags_known&&(meta->visual.flags&0x20))continue;
                labels.emplace_back(d,&e);
            }
            std::sort(labels.begin(),labels.end(),[](auto& a,auto& b){return a.first==b.first?a.second->id<b.second->id:a.first<b.first;});
            unsigned names=0;size_t name_vertices=0;
            const auto& roster=status.session.multiplayer_info();std::string viewer;
            if(scene.local_uuid_known){auto local=roster.players.find(scene.local_uuid);if(local!=roster.players.end())viewer=local->second.name;}
            for(const auto& entry:labels){
                if(names>=6||name_vertices>=3600)break;
                const auto& e=*entry.second;std::string name;
                const auto* meta=status.session.survival(e.id);
                const auto* type=scene.visual_type(status.live_registry,"minecraft:entity_type",e.type);
                const bool player=type&&std::string_view(type)=="minecraft:player";
                if(player){
                    const auto it=roster.players.find(e.uuid);
                    if(it!=roster.players.end()){
                        const auto& member=it->second.name;
                        const auto* team=roster.team_for(member);
                        // Exact server team policy. An unresolved local viewer
                        // cannot prove either same-team or opposing-team status.
                        if((team&&viewer.empty()&&team->name_tag_visibility!=0)||!roster.name_tag_visible(member,viewer))continue;
                        name=roster.decorate_name(member);
                    }
                }else if(meta&&meta->custom_name_known&&meta->custom_name_visible_known&&meta->custom_name_visible)
                    name=meta->custom_name;
                if(name.empty())continue;
                auto p=e.visual_position;const auto model=mc::entity_proxy(type,e);float scale=1.f;
                if(type){mc::ActorSkinInput appearance;appearance.exact_name=type;
                    if(mc::apply_actor_metadata(appearance,meta,status.live_registry))
                        scale=appearance.scale_multiplier*((appearance.baby_known&&appearance.baby)||(appearance.armor_stand_flags_known&&(appearance.armor_stand_flags&1))?.5f:1.f);
                }
                p.y+=model.height*scale+.30;
                auto mesh=mc::build_entity_nametag(name_font,name,p,{cam.x,cam.y,cam.z},
                                                  std::min<size_t>(1800,3600-name_vertices),mc::bitmap_visual_glyph,&scene.bitmap_font);
                if(mesh.empty())continue;
                if(!sign_batch.count)sign_batch.begin();
                sign_batch.append(mesh);++names;name_vertices+=mesh.size();
            }
            if(names){
                sign_batch.upload();C3D_Mtx local_view;Mtx_LookAt(&local_view,FVec4_New(0,0,0,1),FVec4_New(dir.x,dir.y,dir.z,1),up,false);
                Mtx_Multiply(&sign_mvp,&proj,&local_view);
            }
        }
        text_display_batch.count=0;size_t depth_text_vertices=0;C3D_Mtx text_display_mvp{};
        if(status.live_view&&status.live_loaded&&!benchmarking&&(names_ready||scene.bitmap_font.size())){
            std::vector<std::pair<double,const mc::EntityState*>> text_entities;
            for(const auto& e:scene.game.entities()){
                const auto* type=scene.visual_type(status.live_registry,"minecraft:entity_type",e.type);
                if(!type||std::string_view(type)!="minecraft:text_display")continue;
                const auto p=e.visual_position;const double dx=p.x-cam.x,dy=p.y-cam.y,dz=p.z-cam.z,d=dx*dx+dy*dy+dz*dz;
                mc::TextDisplayVisual data;
                if(d<=32.*32.&&mc::observed_text_display779(status.session.survival(e.id),e,render_eye,data)&&!data.text.empty())text_entities.emplace_back(d,&e);
            }
            std::sort(text_entities.begin(),text_entities.end(),[](auto& a,auto& b){return a.first==b.first?a.second->id<b.second->id:a.first<b.first;});
            if(text_entities.size()>8)text_entities.resize(8);
            std::reverse(text_entities.begin(),text_entities.end()); // after nearest admission, alpha far-to-near
            // Fixed bounded world text batch, actual opacity/background. Normal
            // depth-tested labels and explicitly server-see-through labels
            // are separate contiguous draws, no accidental wall visibility.
            unsigned accepted=0;
            for(unsigned through=0;through<2;++through){
                for(const auto& row:text_entities){if(accepted>=8||text_display_batch.count>=3600)break;
                    const auto& e=*row.second;mc::TextDisplayVisual data;
                    if(!mc::observed_text_display779(status.session.survival(e.id),e,render_eye,data)||data.text.empty()||unsigned(bool(data.style&2))!=through)continue;
                    auto visual=mc::build_text_display(data,name_font,render_eye,mc::bitmap_visual_glyph,&scene.bitmap_font,std::min<size_t>(1800,3600-text_display_batch.count));
                    if(!visual.supported||visual.vertices.empty())continue;
                    if(!text_display_batch.count)text_display_batch.begin();
                    text_display_batch.append(visual.vertices);++accepted;
                }
                if(!through)depth_text_vertices=text_display_batch.count;
            }
            if(text_display_batch.count){text_display_batch.upload();C3D_Mtx local_view;Mtx_LookAt(&local_view,FVec4_New(0,0,0,1),FVec4_New(dir.x,dir.y,dir.z,1),up,false);Mtx_Multiply(&text_display_mvp,&proj,&local_view);}
        }
        game_overlay.begin();C3D_Mtx overlay_mvp{};
        if(gameplay_screen&&!controls.inventory()&&scene.game.container_id()<=0&&!benchmarking){
            Mtx_OrthoTilt(&overlay_mvp,0.f,400.f,240.f,0.f,-1.f,1.f,false);
            if(hud.view==mc::Perspective::first&&!scene.spectator_camera.active()){
                const auto hit=scene.game.target(scene.query());int32_t id=-1;mc::Vec3 offset{};
                const bool actor=scene.game.crosshair_entity(scene.query(),id,offset);
                const uint32_t color=actor?0xffbe55:hit.hit?0xffffff:0xb9c4cf;
                game_overlay.rect(193,118,14,4,0x14191c);game_overlay.rect(198,113,4,14,0x14191c);
                game_overlay.rect(194,119,12,2,color);game_overlay.rect(199,114,2,12,color);
                if(last_control.mining){
                    game_overlay.rect(174,130,52,5,0x15191e);game_overlay.rect(175,131,50,3,0x48413c);
                    game_overlay.rect(175,131,50.f*float(std::clamp(last_control.mining_progress,0.,1.)),3,0xecc069);
                }else if(const double charge=scene.game.attack_charge();charge>=0&&charge<1){
                    game_overlay.rect(181,131,38,3,0x25313b);
                    game_overlay.rect(182,132,36.f*float(charge),1,0xe8ebef);
                }
            }
            if(status.live_view){
                const auto& v=status.session.gameplay_vitals();const auto* meta=status.session.local_survival();
                auto attr=[&](uint32_t key,double fallback){
                    if(!meta)return fallback;
                    const auto it=meta->attributes.find(key);if(it==meta->attributes.end())return fallback;
                    double a=it->second.base;for(auto& m:it->second.modifiers)if(m.operation==0)a+=m.amount;
                    double b=a;for(auto& m:it->second.modifiers)if(m.operation==1)b+=a*m.amount;
                    for(auto& m:it->second.modifiers)if(m.operation==2)b*=1+m.amount;
                    return std::isfinite(b)?b:fallback;
                };
                if(v.known){
                    if(last_health>=0&&v.health<last_health)damage_until=now+350;
                    last_health=v.health;
                    const float maxhp=float(std::clamp(attr(23,20.),1.,1024.));
                    const float hp=20.f*std::clamp(v.health/maxhp,0.f,1.f);
                    const double armor=attr(1,-1.);
                    for(int i=0;i<10;++i){
                        game_overlay.heart(112+i*9,219,std::clamp((hp-2*i)/2.f,0.f,1.f),0xeb5155);
                        game_overlay.pip(203+i*9,219,std::clamp((float(v.food)-2*i)/2.f,0.f,1.f),0xf0af52,false);
                        if(armor>=0)game_overlay.pip(112+i*9,210,float(std::clamp((armor-2*i)/2.,0.,1.)),0xc5d5e5,true);
                    }
                    if(v.experience_known){
                        game_overlay.rect(112,229,180,4,0x1b2520);
                        game_overlay.rect(113,230,178.f*std::clamp(v.experience_progress,0.f,1.f),2,0x86d151);
                    }
                }
                if(scene.game.player().in_water){
                    game_overlay.rect(0,0,400,2,0x397dba);game_overlay.rect(0,238,400,2,0x397dba);
                    if(meta&&meta->visual.air_known){
                        game_overlay.rect(203,210,89,5,0x1a303e);
                        game_overlay.rect(204,211,87.f*std::clamp(float(meta->visual.air)/300.f,0.f,1.f),3,0x72d7fb);
                    }
                }
                if(now<damage_until){
                    game_overlay.rect(0,0,400,3,0xc63838);game_overlay.rect(0,237,400,3,0xc63838);
                    game_overlay.rect(0,0,3,240,0xc63838);game_overlay.rect(397,0,3,240,0xc63838);
                }
            }
            game_overlay.upload();
        }
        mc::DistanceFog distance_fog;
        mc::FluidKind submerged=mc::FluidKind::unknown;
        sky_batch.count=weather_batch.count=0;scene.particle_ready=scene.sky_art_ready=false;
        if(status.live_view&&status.live_loaded&&!benchmarking){
            if(scene.fluid_bound&&scene.vanilla_assets){
                auto fluid_at=[](int x,int y,int z,void* context){
                    auto& sc=*static_cast<Scene*>(context);if(!sc.world.has_section(mc::section_position(x,y,z)))return mc::FluidCell{};
                    mc::FluidMaterialBridge bridge{&sc.fluid_table,&sc.vanilla_materials};
                    return mc::FluidMaterialBridge::classify(sc.world.block(x,y,z),&bridge);
                };
                submerged=mc::immersion_at_camera(fluid_at,&scene,render_eye.x,render_eye.y,render_eye.z);
            }
            distance_fog=mc::world_distance_fog(atmosphere,environment,status.session.dimension_name(),
                         float(scene.far_distance()*.76),submerged);
            // Actual isolated native PICA oracle confirmed near RGB and
            // alpha unchanged, far target RGB and blended alpha preserved.
            const bool fog_submerged=distance_fog.enabled&&(submerged==mc::FluidKind::water||submerged==mc::FluidKind::lava);
            if(fog_submerged)atmosphere.clear=distance_fog.color;
            const bool wants_sky_art=!fog_submerged&&(atmosphere.overworld||status.session.dimension_name()=="minecraft:the_end")&&scene.sky_atlas.side()&&!scene.sky_art_disabled;
            if(wants_sky_art&&!scene.sky_art_draw.usable())if(!scene.sky_art_draw.initialize(scene.sky_atlas,2400+486,true))scene.sky_art_disabled=true;
            if(wants_sky_art&&!scene.sky_art_disabled){
                auto background=mc::build_sky_art(atmosphere,status.session.dimension_name(),scene.sky_atlas);mc::TexturedMesh weather;
                if(scene.lighting&&scene.verified_gameplay_tables&&atmosphere.rain>.01f)
                    weather=mc::build_weather_art(atmosphere,mc::sample_precipitation(atmosphere,status.live_registry,*scene.lighting,scene.query(),render_eye,now),scene.sky_atlas,now);
                scene.sky_art_ready=scene.sky_art_draw.upload(weather,nullptr,true,&background);
                if(!scene.sky_art_ready){scene.sky_art_draw.release(true,scene.fallback_program);scene.sky_art_disabled=true;}
            }
            auto visuals=fog_submerged?std::vector<mc::MeshVertex>{}:mc::build_sky_visuals(atmosphere,render_eye,now,1800,scene.sky_art_ready,scene.sky_art_ready);
            if(scene.sky_art_ready){auto clouds=mc::build_cloud_mask(atmosphere,scene.sky_art,render_eye,now);visuals.insert(visuals.end(),clouds.begin(),clouds.end());}
            if(!visuals.empty()){sky_batch.begin();sky_batch.append(visuals);sky_batch.upload();}
            if(!scene.sky_art_ready&&!fog_submerged&&scene.lighting&&scene.verified_gameplay_tables){
                auto drops=mc::build_precipitation(atmosphere,status.live_registry,*scene.lighting,scene.query(),render_eye,now);
                if(!drops.empty()){weather_batch.begin();weather_batch.append(drops);}
            }
            if(particles.size()&&scene.particle_atlas.side()&&!scene.particle_disabled&&!scene.particle_draw.usable()){
                if(!scene.particle_draw.initialize(scene.particle_atlas,mc::ParticleVisuals::capacity*6,true))scene.particle_disabled=true;else scene.uploaded_particle_atlas=scene.particle_debris.revision();
            }
            const bool sprite_ready=scene.particle_draw.usable()&&!scene.particle_disabled;
            auto event_visuals=particles.build_frame(render_eye,dir,now,sprite_ready?particle_sprite:mc::ParticleVisuals::SpriteLookup(nullptr),&scene,sprite_ready?&scene.particle_atlas:nullptr,scene.particle_debris.generation());
            if(!event_visuals.sprites.vertices.empty()){
                scene.particle_ready=scene.particle_draw.upload(event_visuals.sprites,scene.uploaded_particle_atlas==scene.particle_debris.revision()?nullptr:&scene.particle_atlas,true);
                if(scene.particle_ready)scene.uploaded_particle_atlas=scene.particle_debris.revision();
                if(!scene.particle_ready){scene.particle_draw.release(true,scene.fallback_program);scene.particle_disabled=true;event_visuals.fallback=particles.build(render_eye,dir,now);}
            }
            if(!event_visuals.fallback.empty()){if(!weather_batch.count)weather_batch.begin();weather_batch.append(event_visuals.fallback);}
            unsigned lightning=0;for(const auto& entity:scene.game.entities()){
                if(lightning>=4)break;
                const auto* type=scene.visual_type(status.live_registry,"minecraft:entity_type",entity.type);
                if(!type||std::string_view(type)!="minecraft:lightning_bolt")continue;
                auto bolt=mc::build_lightning_visual779(entity,render_eye,now);if(bolt.empty())continue;
                if(!weather_batch.count)weather_batch.begin();
                weather_batch.append(bolt);++lightning;
            }
            weather_batch.upload();
        }else if(environment.known_sky)atmosphere.clear=(u32(environment.sky[0])<<24)|(u32(environment.sky[1])<<16)|(u32(environment.sky[2])<<8)|255u;
        if(early_attempts<=4)startup_stage("early frame before nonblocking begin");
        if(!C3D_FrameBegin(C3D_FRAME_NONBLOCK)){
            if(++frame_failures==1&&!benchmarking&&!fixture_play_trace){startup_stage("frame begin refused");}
            svcSleepThread(1000000);continue;
        }
        C3D_RenderTargetClear(target,C3D_CLEAR_ALL,atmosphere.clear,0);
        if(!C3D_FrameDrawOn(target)){C3D_FrameEnd(0);if(++frame_failures==1&&!benchmarking&&!fixture_play_trace)startup_stage("frame target refused");svcSleepThread(1000000);continue;}
        if(early_attempts<=4)startup_stage("early frame target ready");
        C3D_Mtx weather_mvp{};
        if(sky_batch.count||weather_batch.count||scene.particle_ready||scene.sky_art_ready||scene.crack_ready){
            C3D_Mtx local;Mtx_LookAt(&local,FVec4_New(0,0,0,1),FVec4_New(dir.x,dir.y,dir.z,1),up,false);
            Mtx_Multiply(&weather_mvp,&proj,&local);
        }
        auto draw_atmosphere=[&](EntityBatch& b,bool depth){
            if(!b.count)return;
            flat_state(program,uniform,weather_mvp);C3D_DepthTest(depth,depth?GPU_GREATER:GPU_ALWAYS,GPU_WRITE_COLOR);
            C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
            auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);
            if(BufInfo_Add(buf,b.vbo,sizeof(mc::MeshVertex),2,0x10)>=0)C3D_DrawArrays(GPU_TRIANGLES,0,b.count);
        };
        if(scene.sky_art_ready){
            if(atmosphere.overworld)scene.sky_art_draw.draw_viewmodel_additive(weather_mvp);
            else scene.sky_art_draw.draw_viewmodel(weather_mvp,true); // End sky remains normal color texture
        }
        draw_atmosphere(sky_batch,false);
        if(!scene.textured)flat_state(program,uniform,mvp);
        C3D_Mtx actor_mvp{},banner_mvp{};
        if(!scene.textured_actor_ids.empty()||scene.local_textured||scene.actor_leads||scene.actor_pistons||scene.chest_ready){C3D_Mtx local;Mtx_LookAt(&local,FVec4_New(0,0,0,1),FVec4_New(dir.x,dir.y,dir.z,1),up,false);Mtx_Multiply(&actor_mvp,&proj,&local);}
        if(scene.banner_ready){const auto o=scene.banner_origin;const double x=cam.x-double(o.x)*16,y=cam.y-double(o.y)*16,z=cam.z-double(o.z)*16;C3D_Mtx local;Mtx_LookAt(&local,FVec4_New(x,y,z,1),FVec4_New(x+dir.x,y+dir.y,z+dir.z,1),up,false);Mtx_Multiply(&banner_mvp,&proj,&local);}
        // Qualified precise shader changes only the observed sky contribution.
        // Unknown clock/sky and non-Overworld dimensions keep prior daylight.
        scene.textured_cache.sky_daylight(status.live_view&&atmosphere.overworld&&atmosphere.clock_known?atmosphere.daylight:1.f);
        scene.textured_cache.distance_fog(distance_fog.enabled,distance_fog.start,distance_fog.end,distance_fog.color);
        scene.draw(proj,[&](){
            if(!scene.textured_actor_ids.empty()||scene.local_textured||scene.actor_leads||scene.actor_pistons)scene.actor_draw.draw(actor_mvp,false);
            if(scene.banner_ready)scene.banner_draw.draw(banner_mvp,false);
            if(scene.chest_ready)scene.chest_draw.draw(actor_mvp,false);
            if(entity_batch.count){flat_state(program,uniform,mvp);auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);if(BufInfo_Add(buf,entity_batch.vbo,sizeof(mc::MeshVertex),2,0x10)>=0)C3D_DrawArrays(GPU_TRIANGLES,0,entity_batch.count);}
            if(sign_batch.count){flat_state(program,uniform,sign_mvp);auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);if(BufInfo_Add(buf,sign_batch.vbo,sizeof(mc::MeshVertex),2,0x10)>=0)C3D_DrawArrays(GPU_TRIANGLES,0,sign_batch.count);}
        });
        if(!scene.textured_actor_ids.empty()||scene.local_textured||scene.actor_leads||scene.actor_pistons)scene.actor_draw.draw(actor_mvp,true);
        if(scene.chest_ready)scene.chest_draw.draw(actor_mvp,true);
        if(scene.crack_ready)scene.crack_draw.draw(weather_mvp,true);
        if(scene.sky_art_ready)scene.sky_art_draw.draw(weather_mvp,true);
        draw_atmosphere(weather_batch,true);
        if(scene.particle_ready)scene.particle_draw.draw(weather_mvp,true);
        if(text_display_batch.count){
            flat_state(program,uniform,text_display_mvp);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
            auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);
            if(BufInfo_Add(buf,text_display_batch.vbo,sizeof(mc::MeshVertex),2,0x10)>=0){
                if(depth_text_vertices){C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_COLOR);C3D_DrawArrays(GPU_TRIANGLES,0,depth_text_vertices);}
                if(text_display_batch.count>depth_text_vertices){C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_DrawArrays(GPU_TRIANGLES,depth_text_vertices,text_display_batch.count-depth_text_vertices);}
            }
        }
        if(scene.viewmodel_ready){
            C3D_Mtx hand_view,hand_mvp;
            Mtx_LookAt(&hand_view,FVec4_New(0,0,0,1),FVec4_New(0,0,1,1),up,false);
            Mtx_Multiply(&hand_mvp,&proj,&hand_view);
            scene.actor_draw.draw_viewmodel(hand_mvp,false);
            scene.actor_draw.draw_viewmodel(hand_mvp,true);
        }
        if(game_overlay.count){
            flat_state(program,uniform,overlay_mvp);C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
            auto* buf=C3D_GetBufInfo();BufInfo_Init(buf);
            if(BufInfo_Add(buf,game_overlay.vbo,sizeof(mc::MeshVertex),2,0x10)>=0)C3D_DrawArrays(GPU_TRIANGLES,0,game_overlay.count);
        }
        if(early_attempts<=4){startup_stage("early frame draws recorded");}C3D_FrameEnd(0);
        if(early_attempts<=4){startup_stage("early frame ended");}
        if(diagnostic_frames<4)++diagnostic_frames;
        if(!first_frame){startup_stage("first submitted frame");first_frame=true;}
        if(status.live_view&&!status.live_loaded&&status.session.active()&&scene.game.ready()&&scene.world.has_section(scene.center())&&!scene.meshes.empty())status.live_loaded=status.session.play_ready();
        if(early_attempts<=4)startup_stage("early frame before vblank");
        gspWaitForVBlank();
        if(early_attempts<=4)startup_stage("early frame vblank completed");
        ++frames;trace.submitted(svcGetSystemTick());telemetry.add(elapsed_ms);
        const auto frame_ms=elapsed_ms;frame_sum+=frame_ms;frame_max=std::max(frame_max,frame_ms);if(frame_ms>33.333)++over33;
        gpu_sum+=C3D_GetDrawingTime();
        if(now>=stats_start&&now-stats_start>=600){
            if(benchmarking||status.live_view||scene.visual_probe){
                const auto cov=scene.coverage(false);const auto uni=scene.coverage(scene.bench_union);const auto cp=scene.center();const auto stream=status.session.stream_coverage(cp.x,cp.z,scene.radius);
                qa_coverage.append("%llu,%s,%u,%u,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%u,%lu,%lu,%lu,%.3f,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%lu,%u,%d,%d\n",(unsigned long long)now,scene.run_label(benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):scene.visual_probe?"probe":"fixture").c_str(),unsigned(benchmarking&&bench_loading),scene.fixed_radius,scene.radius,(unsigned long)cov.expected,(unsigned long)cov.loaded,(unsigned long)cov.resolved,(unsigned long)cov.nonempty,(unsigned long)uni.expected,(unsigned long)uni.loaded,(unsigned long)uni.resolved,(unsigned long)scene.gpu_bytes,(unsigned long)scene.texture_mesh_cap,(unsigned long)stream.expected_columns,(unsigned long)stream.loaded_columns,(unsigned long)stream.missing_columns,(unsigned long)stream.outside_columns,(unsigned long)stream.columns_received,(unsigned long)stream.columns_retired,(unsigned long)stream.peak_columns,stream.advertised_radius,(unsigned long)cov.visible_expected,(unsigned long)cov.visible_loaded,(unsigned long)cov.visible_resolved,queue_busy_events,(unsigned long)envGetHeapSize(),(unsigned long)envGetLinearHeapSize(),(unsigned long)vramSpaceFree(),(unsigned long)scene.draw_calls,(unsigned long)scene.textured_cache.texture_bytes(),(unsigned long)scene.textured_cache.shared_index_bytes(),(unsigned long)scene.textured_cache.vertex_bytes(),unsigned(scene.pvs_enabled),unsigned(scene.pvs_valid),(unsigned long)scene.pvs_result.culled,(unsigned long)scene.pvs_result.unknown,(unsigned long)scene.connectivity.cached(),scene.pvs_ms,(unsigned long)entity_stats.near_count,(unsigned long)entity_stats.mid_count,(unsigned long)entity_stats.far_count,(unsigned long)scene.pvs_result.working_bytes,(unsigned long)scene.pvs_result.retained_bytes_estimate,unsigned(scene.lod_enabled),(unsigned long)cov.full,(unsigned long)cov.lod2,(unsigned long)cov.lod4,(unsigned long)cov.near_coarse,(unsigned long)scene.lod_promotions,(unsigned long)scene.lod_demotions,scene.lod_limit,(unsigned long)(scene.lighting?scene.lighting->bytes():0),(unsigned long)(scene.lighting?scene.lighting->sections():0),(unsigned long)status.session.lighting_refusals(),unsigned(scene.dimension_known),int(scene.dimension_min),int(scene.dimension_max));
            }
            const double submitted=frames*1000./double(now-stats_start);pending_adapt=submitted;mod_fps=submitted;
            if(native_script.active()&&!benchmarking&&!scene.visual_probe){
                const auto p=scene.game.player().position;
                const auto& v=status.session.gameplay_vitals();
                if(!native_script.frame(p.x,p.y,p.z,mod_fps,v.known?v.health:-1,script_view)){
                    script_view={};script_failed=true;
                }
            }
            const auto near=scene.coverage(false,4,true);scene.near_loaded=near.loaded;scene.near_resolved=near.resolved;scene.near_expected=near.expected;
            scene.lod_limit=status.live_view?status.session.stream_coverage(scene.center().x,scene.center().z,4).advertised_radius:8;
            scene.receive_pending=status.session.queued_receive_bytes();
            scene.observed_gpu=frames?gpu_sum/frames:0.;scene.observed_mesh=frames?mesh_sum/frames:0.;scene.observed_net=frames?net_sum/frames:0.;
            if(benchmarking||status.live_view||status.fixture_probe||scene.visual_probe)telemetry_row(scene.run_label(benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):scene.visual_probe?"probe":"fixture").c_str(),now,telemetry,scene.world.bytes(),scene.world.section_count(),scene.gpu_bytes,status.session.sections_received(),frame_failures,scene.radius,scene.worker.core(),scene.worker.stats(),status.session.received_bytes(),status.session.sent_bytes(),status.session.queued_receive_bytes(),status.session.queued_send_bytes(),status.session.light_updates(),frames?mesh_sum/frames:0.,frames?net_sum/frames:0.,frames?gpu_sum/frames:0.,entity_batch.count,scene.builds,scene.refusals,scene.empty_skips,scene.drawn_sections,scene.drawn_vertices,scene.deferred.size(),busy_pumps,busy_ticks,unsigned(scene.workload_reason),scene.near_expected,scene.near_loaded,scene.near_resolved,scene.adaptive_evictions,scene.coalesced_invalidations);
            telemetry.reset();
            if(status.live_view&&scene.game.dead()){
                present_modal([&](uint16_t* fb){mc::draw_death_screen(fb,status.note,session_menu.input().layout,&death_notice);});
                frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;continue;
            }
            if(status.live_view&&controls.inventory()){
                draw_inventory();
                frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;continue;
            }
            if(status.live_view&&!status.live_loaded&&!benchmarking&&!scene.visual_probe){
                const auto center=scene.center();const auto coverage=status.session.stream_coverage(center.x,center.z,4);
                present_modal([&](uint16_t* fb){mc::draw_loading_screen(fb,coverage.loaded_columns,coverage.expected_columns,status.note,session_menu.input().layout);});
                frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;continue;
            }
            if(gameplay_screen&&scene.game.container_id()<=0){
                draw_play_hud();
                frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;continue;
            }
            consoleClear();printf("VoxelLink3DS | %s\n400x240 / %.1f submitted fps\n",benchmarking?mc::bench_world_name(mc::BenchWorld(bench_index)):status.online_view?"JAVA ONLINE":status.live_view?"SYNTHETIC FIXTURE":scene.visual_probe?"STATIC ORACLE":"LOCAL DEMO",submitted);
            printf("XYZ %.1f %.1f %.1f\nWorld %lu KiB / %lu sections\nGPU %lu KiB, radius %u\nLinear free %lu KiB / region %lu MiB\n",p.x,p.y,p.z,(unsigned long)(scene.world.bytes()/1024),(unsigned long)scene.world.section_count(),(unsigned long)(scene.gpu_bytes/1024),scene.radius,(unsigned long)(linearSpaceFree()/1024),(unsigned long)(app_memory/(1024*1024)));
            printf("Frame %.1f/%.1fms >33:%u\n",frame_sum/frames,frame_max,over33);
            if(frame_failures)printf("Failed frame starts: %u\n",frame_failures);
            printf("Mesh %.2f Net %.2f GPU %.2fms\n",mesh_sum/frames,net_sum/frames,gpu_sum/frames);
            printf("%s %luMiB C%d draw %lu/%lu\n",scene.textured?scene.path_name():"flat",(unsigned long)(scene.texture_mesh_cap/(1024*1024)),scene.worker.core(),(unsigned long)scene.drawn_sections,(unsigned long)scene.drawn_vertices);
            if(benchmarking)printf("Bench %u/6 %s %lu/%lu\n",bench_index+1,bench_loading?"load":"steady",(unsigned long)bench_pos,(unsigned long)bench_plan.size());
            if(scene.visual_probe)printf("Probe mesh %lu/%lu\n",(unsigned long)scene.resolved.size(),(unsigned long)scene.world.section_count());
            else if(benchmarking||status.live_view){auto cov=scene.coverage(false);printf("Mesh %lu/%lu loaded %lu\n",(unsigned long)cov.resolved,(unsigned long)cov.expected,(unsigned long)cov.loaded);if(scene.lod_enabled)printf("Full%lu  LOD2:%lu  LOD4:%lu\n",(unsigned long)cov.full,(unsigned long)cov.lod2,(unsigned long)cov.lod4);}
            if(scene.budget_limited)puts("Mesh budget limited");
            if(scene.vanilla_assets){const auto m=scene.vanilla_materials.stats();printf("Assets %lu/%lu, fallback %lu\n",(unsigned long)m.bound,(unsigned long)m.states,(unsigned long)m.unknown);}
            if(status.live_view){
                const auto& m=status.session.world_metadata();const auto& a=status.session.abilities();
                if(m.game_mode_known)printf("Mode %s%s\n",m.game_mode==0?"Survival":m.game_mode==1?"Creative":m.game_mode==2?"Adventure":"Spectator",a.known&&a.flying?" (flying)":"");
                const auto& v=status.session.gameplay_vitals();
                if(v.known)printf("HP %.1f Food %lu XP %s%lu\n",v.health,(unsigned long)v.food,v.experience_known?"":"?",(unsigned long)v.experience_level);
                if(status.session.optional_packs_declined())printf("Optional packs declined %lu\n",(unsigned long)status.session.optional_packs_declined());
                if(status.session.required_pack_unsupported())puts("Required resource pack unsupported");
            }
            printf("Busy net/tick %u/%u policy%u ev%u\n",busy_pumps,busy_ticks,unsigned(scene.workload_reason),scene.adaptive_evictions);
            printf("Worker Q%lu/R%lu empty%u\n",(unsigned long)scene.worker.stats().pending,(unsigned long)scene.worker.stats().ready,scene.empty_skips);
            puts("Circle move / C Stick look\nL R hotbar / ZL use / ZR attack\nX items / Y craft / Down drop\nSTART menu / Up view / Right chat\nDemo diagnostics: L+R+SELECT\nL+X flat/atlas / L+A async\nL+UP radius / L+DOWN cap\nL+RIGHT renderer / LEFT PVS\nL+SELECT inspect / ZR fixture\nL+ZR scripted / Y+X six worlds");
            printf("%s\n",status.note.c_str());
            printf("\x1b[24;1H");for(int i=0;i<9;++i)printf(i==slot?"[%d] ":" %d  ",i+1);
            frames=over33=0;frame_sum=frame_max=mesh_sum=net_sum=gpu_sum=0.;stats_start=now;
        }
    }
    if(sandbox_active&&!save_sandbox_now())startup_stage("sandbox final save failed");
    trace.finish();startup_stage("normal shutdown requested");offline_model_job.progress.cancel=true;if(offline_model_thread){threadJoin(offline_model_thread,UINT64_MAX);threadFree(offline_model_thread);}server_model_job.progress.cancel=true;if(server_model_thread){threadJoin(server_model_thread,UINT64_MAX);threadFree(server_model_thread);}fabric_audit_job.progress.cancel=true;if(fabric_audit_thread){threadJoin(fabric_audit_thread,UINT64_MAX);threadFree(fabric_audit_thread);}catalog_probe.cancel=true;if(catalog_thread){threadJoin(catalog_thread,UINT64_MAX);threadFree(catalog_thread);}inspect_job.progress.cancel=true;if(inspect_thread){threadJoin(inspect_thread,UINT64_MAX);threadFree(inspect_thread);}sound_job.progress.cancel=true;if(sound_thread){threadJoin(sound_thread,UINT64_MAX);threadFree(sound_thread);}official_audio.stop_extended();browser_job.cancel.store(true);if(browser_thread){threadJoin(browser_thread,UINT64_MAX);threadFree(browser_thread);}skin_job.cancel.store(true);if(skin_thread){threadJoin(skin_thread,UINT64_MAX);threadFree(skin_thread);}server_pack_job.progress.cancel.store(true);if(server_pack_thread){threadJoin(server_pack_thread,UINT64_MAX);threadFree(server_pack_thread);}projection_job.progress.cancel.store(true);if(projection_thread){threadJoin(projection_thread,UINT64_MAX);threadFree(projection_thread);}resource_progress.cancel.store(true);store_job.progress.cancel.store(true);version_job.progress.cancel.store(true);update_job.progress.cancel.store(true);
    if(instance_thread){threadJoin(instance_thread,UINT64_MAX);threadFree(instance_thread);}
    if(update_thread){threadJoin(update_thread,UINT64_MAX);threadFree(update_thread);}
    if(version_thread){threadJoin(version_thread,UINT64_MAX);threadFree(version_thread);}if(resource_thread){threadJoin(resource_thread,UINT64_MAX);threadFree(resource_thread);}if(store_thread){threadJoin(store_thread,UINT64_MAX);threadFree(store_thread);}cue_audio.stop();status.stop();if(auth_worker)auth_worker->stop();if(auth_thread){threadJoin(auth_thread,UINT64_MAX);threadFree(auth_thread);}status.online_auth=nullptr;auth_worker.reset();auth_provider.reset();if(auth_curl)curl_global_cleanup();if(auth_ps)psExit();status.shutdown();if(!try_gpu_idle()){startup_stage("shutdown queue busy; resources retained until system exit");scene.worker.stop();return 1;}scene.clear();entity_batch.release();sign_batch.release();sky_batch.release();weather_batch.release();text_display_batch.release();game_overlay.release();scene.worker.stop();scene.release_visual_batches();scene.textured_cache.release(&program);shaderProgramFree(&program);DVLB_Free(dvlb);C3D_Fini();gfxExit();recovery.finish();
    mc::append_maintenance_event(maintenance_path,mc::MaintenanceEvent::normal_exit);return 0;
}
