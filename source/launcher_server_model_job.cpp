#include "launcher_server_model_job.hpp"
#include "mod_library.hpp"
#include <fstream>
#include <chrono>
#include <sys/stat.h>
namespace mc {
void LauncherServerModelJob::run(){
    candidate={};prepared.reset();result=NativeServerModelStatus::invalid_stack;
    auto finish=[&](NativeServerModelStatus r){
        if(progress.cancel.load())r=NativeServerModelStatus::cancelled;
        result=r;const bool ok=r==NativeServerModelStatus::ready_for_owner||r==NativeServerModelStatus::prepared_offline;
        if(!ok){candidate={};prepared.reset();}progress.error=ok||r==NativeServerModelStatus::cancelled?ResourceError::none:ResourceError::integrity;
        progress.state=ok?ResourceState::complete:r==NativeServerModelStatus::cancelled?ResourceState::cancelled:ResourceState::failed;
        done.store(true,std::memory_order_release);
    };
    const auto started=std::chrono::steady_clock::now();
    auto elapsed=[&](){return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-started).count());};
    auto expired=[&](){return !policy.explicit_offline_prepare&&policy.remaining_ms&&elapsed()>=policy.remaining_ms;};
    progress.state=ResourceState::working;progress.error=ResourceError::none;
    if(progress.cancel.load()||!capture_valid()){finish(NativeServerModelStatus::invalid_stack);return;}
    std::vector<LocalResourcePack> archives(local_names.size()+server.size());
    std::vector<const LocalResourcePack*> local;std::vector<NativeServerModelLayer> layers;
    uint64_t total=0;
    auto load=[&](LocalResourcePack& out,const std::string& path,const std::string& sha1){
        if(progress.cancel.load())return false;
        struct stat st{};
#ifdef __3DS__
        if(stat(path.c_str(),&st)!=0)return false;
#else
        if(lstat(path.c_str(),&st)!=0)return false;
#endif
        constexpr uint64_t cap=32u*1024u*1024u;
        if(!S_ISREG(st.st_mode)||st.st_size<=0||uint64_t(st.st_size)>LocalResourcePack::archive_cap||uint64_t(st.st_size)>cap-total)return false;
        total+=uint64_t(st.st_size);std::ifstream in(path,std::ios::binary);
        return in&&out.load(in,sha1,true,&progress.cancel);
    };
    for(size_t n=0;n<local_names.size();++n){
        bool enabled=false;
        if(!local_package_enabled(package_root,local_names[n],enabled)||!enabled||!load(archives[n],package_root+"/"+local_names[n],"")){finish(NativeServerModelStatus::invalid_stack);return;}
        local.push_back(&archives[n]);
    }
    if(!local.empty()){
        std::string actual;
        if(!native_layer_stack_id(779,local,actual)||actual!=expected_local_stack){finish(NativeServerModelStatus::invalid_stack);return;}
    }
    for(size_t n=0;n<server.size();++n){
        const auto& input=server[n];auto& archive=archives[local_names.size()+n];
        if(!load(archive,server_cache_root+"/"+input.state.offer.sha1+".zip",input.state.offer.sha1)||archive.verified_sha256()!=input.verified_sha256){finish(NativeServerModelStatus::invalid_stack);return;}
        layers.push_back({input.state,&archive});
    }
    if(expired()){finish(NativeServerModelStatus::deadline);return;}
    auto remaining_policy=policy;
    if(!policy.explicit_offline_prepare&&policy.remaining_ms){const auto spent=elapsed();if(spent>=policy.remaining_ms){finish(NativeServerModelStatus::deadline);return;}remaining_policy.remaining_ms-=spent;}
    NativeServerModelCandidate next;
    const auto status=prepare_native_server_model(jar,version_root,projection_parent,779,local,layers,session_generation,remaining_policy,progress,next);
    if(status!=NativeServerModelStatus::ready_for_owner&&status!=NativeServerModelStatus::prepared_offline){finish(status);return;}
    if(status==NativeServerModelStatus::ready_for_owner){
        if(!native_server_model_candidate_current(next,local,layers,session_generation)){finish(NativeServerModelStatus::invalid_stack);return;}
        // Drop all raw archive bytes before preparing the owner CPU catalog.
        local.clear();layers.clear();std::vector<LocalResourcePack>().swap(archives);
        progress.state=ResourceState::working;
        if(!prepare_visual_materials(next.visuals.visual_root,next.visuals.generation,&progress.cancel,prepared)||!hex(next.visuals.vft_sha256,64)||prepared->sha256!=next.visuals.vft_sha256){finish(NativeServerModelStatus::projection_failed);return;}
    }
    if(expired()){finish(NativeServerModelStatus::deadline);return;}
    candidate=std::move(next);finish(status);
}
}
