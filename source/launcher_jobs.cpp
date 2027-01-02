#include "launcher_jobs.hpp"
#include "app_version.hpp"
#include "native_fabric_profile.hpp"
#ifdef __3DS__
#include <3ds.h>
namespace mc {
namespace {constexpr const char* ca="sdmc:/voxellink-auth-ca.pem";uint64_t clock_ms(){return svcGetSystemTick()/CPU_TICKS_PER_MSEC;}}
void LauncherVersionJob::run(){
    struct Finish {std::atomic<bool>& done;~Finish(){done.store(true,std::memory_order_release);}} finish{done};
    used_cache=false;
    if(fabric_game.empty()){refresh_version_catalog(progress,ca,"sdmc:/voxellink-version-manifest.json",versions);return;}
    if(!native_fabric_version_token(fabric_game,64)){progress.error=ResourceError::integrity;progress.state=ResourceState::failed;return;}
    // Per-target metadata cache. Worker never executes/downloads the Java libraries
    // listed in launcherMeta, and never shares the account or gameplay session.
    if(fabric_api_catalog){
        const bool ok=refresh_fabric_api_catalog(progress,ca,fabric_game,fabric_apis);
        progress.state=progress.cancel.load()?ResourceState::cancelled:ok?ResourceState::complete:ResourceState::failed;
        return;
    }
    const auto path="sdmc:/voxellink-fabric-loaders-"+fabric_game+".json";
    refresh_fabric_loader_catalog(progress,ca,path,fabric_game,fabric_loaders);
    // Fallback is advisory cached metadata, not a successful fresh refresh.
    if(progress.state==ResourceState::failed&&!progress.cancel.load())used_cache=load_fabric_loader_catalog(path,fabric_game,fabric_loaders);
}
void LauncherFabricAuditJob::run(){
    const bool ok=audit_native_fabric_profile(packages,profile,protocol,progress,report);
    progress.error=ok?ResourceError::none:ResourceError::integrity;
    progress.state=progress.cancel.load()?ResourceState::cancelled:ok?ResourceState::complete:ResourceState::failed;
}
void LauncherUpdateJob::run(){
    if(staging)stage_app_update(progress,ca,"sdmc:/voxellink-updates",release,staged);
    else result=check_app_update(progress,ca,application_revision,release);
}
void LauncherSoundLibraryJob::run(){
    download_official_sound_library(progress,ca,"sdmc:/voxellink-downloads",full?8192:256,full?96u*1024u*1024u:8u*1024u*1024u,report);
    done.store(true,std::memory_order_release);
}
void LauncherBrowserProbeJob::run(){
    if(connection.begin_status(endpoint,3000,true)){
        const auto deadline=clock_ms()+6000;
        while(!cancel.load()&&clock_ms()<deadline&&connection.active()){
            if(!connection.pump())break;
            if(connection.state()==State::status_done){
                result.ok=connection.server_status(result.status);
                result.latency=connection.status_latency_ms();
                if(result.ok&&!result.status.favicon_png.empty()){
                    auto& png=result.status.favicon_png;
                    result.icon_known=decode_pack_png16(png.data(),png.size(),result.icon);
                    // Retain only the 1 KiB native icon, not raw status PNG.
                    png.clear();
                }
                break;
            }
            svcSleepThread(5000000);
        }
    }
    connection.close();done.store(true,std::memory_order_release);
}
}
#endif
