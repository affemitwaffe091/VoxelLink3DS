#include "launcher_install.hpp"
#include "launcher_storage.hpp"
#include "native_version_assets.hpp"
#include "native_item_projection.hpp"
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <vector>
namespace mc {
namespace {
bool regular(const std::string& path,struct stat& s){
#ifdef __3DS__
    return stat(path.c_str(),&s)==0&&S_ISREG(s.st_mode);
#else
    return lstat(path.c_str(),&s)==0&&S_ISREG(s.st_mode);
#endif
}
#ifdef __3DS__
bool mkdir_owned(const std::string& path){
    if(mkdir(path.c_str(),0700)!=0&&errno!=EEXIST)return false;
    struct stat s{};return stat(path.c_str(),&s)==0&&S_ISDIR(s.st_mode);
}
#endif
}
std::string runtime_visual_catalog(const std::string& root){
    if(root.empty())return {};
    for(const auto* name:{"full-vanilla-m8.vft","full-vanilla-vft4.vft","full-vanilla-native.vft"}){
        struct stat st{};auto path=root+"/"+name;
        if(regular(path,st)&&st.st_size>0&&uint64_t(st.st_size)<=16u*1024u*1024u)return path;
    }
    return {};
}
RuntimeAssetSelection select_runtime_assets(const std::string& version_root,const std::string& legacy_root,const std::atomic<bool>* cancel){
    NativeVersionReport report;RuntimeAssetSelection selected;
    if(cancel&&cancel->load())return {};
    if(validate_native_runtime_version(version_root,779,report,selected.icon_digest,selected.latest,cancel)){
        selected.root=report.asset_root;selected.vft_sha256=report.vft_sha256;selected.managed=true;selected.generation=report.generation;
        selected.bound_states=report.materials.bound;selected.unknown_states=report.materials.unsupported;
        selected.icon_count=report.icons.flat+report.icons.swatch;selected.fact_tables=report.fact_tables;return selected;
    }
    if(cancel&&cancel->load())return {};
    if(!legacy_root.empty()){
        struct stat collision{},types{};
        if(regular(legacy_root+"/reviewed-local.vcs",collision)&&collision.st_size>0&&uint64_t(collision.st_size)<=2u*1024u*1024u&&
           regular(legacy_root+"/vanilla-779-types.vrs",types)&&types.st_size>0&&uint64_t(types.st_size)<=2u*1024u*1024u&&
           !runtime_visual_catalog(legacy_root).empty())selected.root=legacy_root;
    }
    return selected;
}
uint64_t native_source_cache_bytes(const std::string& cache){
    uint64_t bytes=0;
    for(const auto& a:official_resources){
        struct stat s{};auto path=cache+"/"+a.name;
        if(regular(path,s)&&s.st_size>0&&uint64_t(s.st_size)<=a.size)bytes+=uint64_t(s.st_size);
        if(regular(path+".part",s)&&s.st_size>0&&uint64_t(s.st_size)<=a.size)bytes+=uint64_t(s.st_size);
    }
    return bytes;
}
void NativeCatalogProbe::run(const std::string& version_root,const std::string& legacy_root){
    if(!cancel.load()){auto checked=select_runtime_assets(version_root,legacy_root,&cancel);if(!cancel.load())runtime=std::move(checked); }
    done.store(true,std::memory_order_release);
}
bool cleanup_native_source_cache(const std::string& cache,const std::string& version_root,bool confirmed){
    if(!confirmed)return false;
    NativeVersionReport report;
    // Do not remove reacquirable sources while no independently verified
    // generated catalog exists. Never touch effects, packs or other files.
    if(!validate_native_version(version_root,779,report))return false;
    std::vector<std::string> admitted;
    for(const auto& a:official_resources){
        const auto path=cache+"/"+a.name;
        for(const auto& file:{path,path+".part"}){
            struct stat s{};
            if(!regular(file,s)){
                if(stat(file.c_str(),&s)==0||errno!=ENOENT)return false;
                continue;
            }
            if(s.st_size<0||uint64_t(s.st_size)>a.size)return false;
            admitted.push_back(file);
        }
    }
    for(const auto& file:admitted)if(unlink(file.c_str())!=0)return false;
    return true;
}
#ifdef __3DS__
void install_native_779(NativeInstallJob& job,const char* ca,const char* cache,const char* version_root){
    auto& p=job.progress;job.done=false;job.icon_count=job.bound_states=job.unknown_states=job.fact_tables=0;
    job.native_ready=job.optional_audio_ready=job.version_metadata_ready=false;job.runtime={};job.runtime_checked=false;job.phase=InstallPhase::download;
    NativeVersionReport report;
    auto current_runtime=[&](){
        // generate_native_version and validate_native_version already verified
        // the complete current receipt and production readers. Reuse that
        // exact receipt rather than hashing all files a second time.
        job.runtime.root=report.asset_root;job.runtime.vft_sha256=report.vft_sha256;job.runtime.managed=job.runtime.latest=true;job.runtime.generation=report.generation;
        native_item_source_digest(779,job.runtime.icon_digest);
        job.runtime.bound_states=report.materials.bound;job.runtime.unknown_states=report.materials.unsupported;
        job.runtime.icon_count=report.icons.flat+report.icons.swatch;job.runtime.fact_tables=report.fact_tables;job.runtime_checked=true;
    };
    auto finish=[&](ResourceError error){
        // A cancellation before publication must not wait on another full
        // hash pass. Retain the previously verified UI snapshot; actual
        // gameplay admission still independently checks the selected root.
        if(!job.runtime_checked&&!p.cancel.load()){
            job.runtime=select_runtime_assets(version_root,"sdmc:/voxellink-assets");job.runtime_checked=true;
        }
        p.error=error;
        p.state=p.cancel.load()?ResourceState::cancelled:error==ResourceError::none?ResourceState::complete:ResourceState::failed;
        job.phase=error==ResourceError::none&&!p.cancel.load()?InstallPhase::complete:InstallPhase::failed;
        job.done=true;
    };
    if(!mkdir_owned("sdmc:/voxellink-versions")||!mkdir_owned(version_root)){finish(ResourceError::filesystem);return;}
    // Only explicit Install/Repair may reacquire a cleaned source cache.
    // Already validated runtime resources stay usable even if that download
    // fails; an ordinary launch never downloads or repairs source files.
    const bool ready=validate_native_version(version_root,779,report);
    if(ready){job.native_ready=true;job.bound_states=report.materials.bound;job.unknown_states=report.materials.unsupported;job.icon_count=report.icons.flat+report.icons.swatch;job.fact_tables=report.fact_tables;current_runtime();}
    if(!ready||p.repair_invalid){
        const auto storage=launcher_storage(version_root);
        // Only hash/cache-estimate in this worker, never in the render loop.
        const uint64_t pessimistic=(ready?512u*1024u:native_catalog_storage_reserve)+
            uint64_t(official_resources[0].size)+official_resources[1].size+official_resources[2].size;
        // Plenty of capacity? Avoid a redundant 42-MiB hash: the ordinary
        // acquisition verifies all inputs anyway. Low-space installs use the
        // precise worker-side estimate to admit verified/resumable cache.
        if(storage.known&&storage.bytes<pessimistic&&!storage_allows(storage,native_install_required_bytes(cache,official_resources,3,!ready))){finish(ResourceError::storage);return;}
        if(p.cancel.load()){finish(ResourceError::none);return;}
        if(!download_verified_artifacts_stage(p,ca,cache,official_resources,3,false)){finish(p.error.load());return;}
    }
    if(!ready){
        if(!storage_allows(launcher_storage(version_root),native_catalog_storage_reserve)){finish(ResourceError::storage);return;}
        job.phase=InstallPhase::project_assets;
        if(!generate_native_version(std::string(cache)+"/client-26.4.1.jar",779,p,version_root,report,p.repair_invalid)){
            finish(p.error.load()==ResourceError::none?ResourceError::integrity:p.error.load());return;
        }
    }
    job.icon_count=report.icons.flat+report.icons.swatch;job.bound_states=report.materials.bound;
    job.unknown_states=report.materials.unsupported;job.fact_tables=report.fact_tables;job.native_ready=true;current_runtime();
    if(p.cancel.load()){finish(ResourceError::none);return;}
    job.phase=InstallPhase::version_metadata;p.state=ResourceState::working;
    CatalogVersion requested=job.requested;
    if(!requested.playable()){
        requested={"26.4.1",official_resources[0].url,official_resources[0].sha1,"",VersionKind::release,779};
    }
    const auto selected_root=version_install_path(requested.id);
    VersionInstallation installed;
    ResourceError metadata_error=ResourceError::none;
    if(selected_root.empty()||!mkdir_owned(selected_root))metadata_error=ResourceError::filesystem;
    else if(load_version_installation(selected_root,requested,installed)||
            (requested.protocol==779&&install_cached_version_metadata(std::string(cache)+"/"+official_resources[0].name,selected_root,requested,"26.4.1",installed))){
        job.version_metadata_ready=true;
    }else{
        acquire_version_metadata(p,ca,selected_root,requested,"26.4.1",installed);
        job.version_metadata_ready=p.state.load()==ResourceState::complete&&!p.cancel.load();
        if(!job.version_metadata_ready)metadata_error=p.error.load();
    }
    if(p.cancel.load()){finish(metadata_error);return;}
    // Non-musical sound effects are optional: failure never invalidates
    // successfully generated and admitted native game data.
    job.phase=InstallPhase::optional_audio;p.state=ResourceState::working;
    download_verified_artifacts(p,ca,cache,official_effects,official_effect_count);
    job.optional_audio_ready=p.state.load()==ResourceState::complete&&!p.cancel.load();
    finish(metadata_error!=ResourceError::none?metadata_error:p.error.load());
}
#endif
}
