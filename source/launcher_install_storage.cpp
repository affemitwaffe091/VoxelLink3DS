#include "launcher_install.hpp"
#include "launcher_storage.hpp"
#include <sys/stat.h>
namespace mc { namespace {
bool regular(const std::string& path,struct stat& s){
#ifdef __3DS__
    return stat(path.c_str(),&s)==0&&S_ISREG(s.st_mode);
#else
    return lstat(path.c_str(),&s)==0&&S_ISREG(s.st_mode);
#endif
}
}
uint64_t native_install_required_bytes(const std::string& cache,const ResourceArtifact* artifacts,size_t count,bool generate){
    uint64_t required=generate?native_catalog_storage_reserve:512u*1024u;
    if(!artifacts||count>8192)return UINT64_MAX;
    for(size_t i=0;i<count;++i){
        const auto& a=artifacts[i];if(!a.name||!a.size)return UINT64_MAX;
        struct stat st{};const auto path=cache+"/"+a.name;
        if(regular(path,st)&&uint64_t(st.st_size)==a.size&&verify_resource_file(path,a))continue;
        uint64_t remaining=a.size;
        if(regular(path+".part",st)&&st.st_size>=0&&uint64_t(st.st_size)<=a.size){
            // A complete corrupt staging file must be retained for explicit
            // repair, so its replacement requires full additional capacity.
            if(uint64_t(st.st_size)<a.size||verify_resource_file(path+".part",a))
                remaining-=uint64_t(st.st_size);
        }
        if(remaining>UINT64_MAX-required)return UINT64_MAX;
        required+=remaining;
    }
    return required;
}
}
