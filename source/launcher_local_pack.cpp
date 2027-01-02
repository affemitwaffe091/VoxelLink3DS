#include "launcher_local_pack.hpp"
#include "launcher_storage.hpp"
#include <fstream>
#include <set>
#include <sys/stat.h>
#include <cerrno>
namespace mc {
namespace {
bool directory(const std::string& p){struct stat s{};return stat(p.c_str(),&s)==0&&S_ISDIR(s.st_mode);}
bool read_archives(const std::vector<std::string>& paths,std::vector<LocalResourcePack>& packs,std::vector<const LocalResourcePack*>& layers,const std::atomic<bool>* cancel){
    if(paths.empty()||paths.size()>launcher_local_pack_limit||(cancel&&cancel->load()))return false;
    uint64_t total=0;std::set<std::string> seen;
    for(const auto& path:paths){if(cancel&&cancel->load())return false;struct stat s{};
#ifdef __3DS__
        if(stat(path.c_str(),&s)!=0)return false;
#else
        if(lstat(path.c_str(),&s)!=0)return false;
#endif
        if(!seen.insert(path).second||!S_ISREG(s.st_mode)||s.st_size<=0||uint64_t(s.st_size)>LocalResourcePack::archive_cap||uint64_t(s.st_size)>launcher_local_pack_byte_limit-total)return false;
        total+=uint64_t(s.st_size);
    }
    packs.resize(paths.size());layers.reserve(paths.size());
    for(size_t n=0;n<paths.size();++n){
        if(cancel&&cancel->load())return false;
        std::ifstream in(paths[n],std::ios::binary);
        if(!in||!packs[n].load(in,"",true,cancel))return false;
        layers.push_back(&packs[n]);
    }
    return !cancel||!cancel->load();
}
}
bool load_selected_local_projection(const std::vector<std::string>& archives,const std::string& version_root,const std::string& parent,NativeLayeredInstall& output,const std::atomic<bool>* cancel){
    std::vector<LocalResourcePack> packs;std::vector<const LocalResourcePack*> layers;
    return read_archives(archives,packs,layers,cancel)&&validate_native_layered_runtime_pack(version_root,parent,779,layers,output,cancel);
}
void LauncherLocalPackJob::run(){
    std::vector<LocalResourcePack> packs;std::vector<const LocalResourcePack*> layers;install={};sounds={};ok=sounds_ready=false;
    progress.state=ResourceState::working;progress.error=ResourceError::none;
    if(!progress.cancel.load()&&(directory(parent)||mkdir(parent.c_str(),0700)==0)&&read_archives(archives,packs,layers,&progress.cancel)){
        std::string digest;
        const char* version_root="sdmc:/voxellink-versions/26.4.1";
        if(native_layer_stack_id(779,layers,digest)&&validate_native_layered_pack(version_root,parent,779,digest,install,&progress.cancel)){
            ok=true;progress.state=ResourceState::complete;
        }else if(progress.cancel.load()){progress.error=ResourceError::none;progress.state=ResourceState::cancelled;}else if(!storage_allows(launcher_storage(parent),native_catalog_storage_reserve)){
            progress.error=ResourceError::storage;progress.state=ResourceState::failed;
        }else ok=generate_native_layered_pack("sdmc:/voxellink-downloads/client-26.4.1.jar",version_root,parent,779,layers,progress,install,true);
#ifdef __3DS__
        if(ok&&!progress.cancel.load())sounds_ready=prepare_local_pack_sounds(layers,install.stack_digest,install.visual_root,progress,sounds,true);
#endif
        if(progress.cancel.load()){ok=false;progress.error=ResourceError::none;progress.state=ResourceState::cancelled;}
    }else{progress.error=progress.cancel.load()?ResourceError::none:ResourceError::filesystem;progress.state=progress.cancel.load()?ResourceState::cancelled:ResourceState::failed;}
    done=true;
}
}
