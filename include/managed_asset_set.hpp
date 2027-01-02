#pragma once
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <dirent.h>
#include <set>
#include <string>
#include <sys/stat.h>
namespace mc {
// Managed roots are immutable receipt-backed file sets. Extra legacy
// overrides must not shadow expected assets. Optional layered sidecars are
// separately validated by their consumers; only exact bounded names allowed.
inline bool managed_asset_file_set(const std::string& root,const std::set<std::string>& expected,bool layered,const std::atomic<bool>* cancel=nullptr){
    auto cancelled=[&](){return cancel&&cancel->load(std::memory_order_relaxed);};
    if(cancelled()||expected.size()>96)return false;
    DIR* dir=opendir(root.c_str());if(!dir)return false;
    std::set<std::string> seen;unsigned count=0;bool ok=true;
    auto sidecar_limit=[](const std::string& name)->uint64_t{
        constexpr const char* sound="local-pack-sounds.vps";constexpr uint64_t cap=2*1024*1024+65536;
        if(name==sound||name==std::string(sound)+".part")return cap;
        if(name=="server-model-audit.vsa"||name=="server-model-audit.vsa.part")return 1024*1024;
        for(unsigned i=1;i<=8;++i){auto n=std::to_string(i);if(name==std::string(sound)+".retained-"+n||name==std::string(sound)+".part.retained-"+n)return cap;}
        return 0;
    };
    for(;;){if(cancelled()){ok=false;break;}errno=0;auto* entry=readdir(dir);if(!entry){ok=errno==0;break;}std::string name=entry->d_name;if(name=="."||name=="..")continue;
        if(++count>128){ok=false;break;}const bool required=expected.count(name)!=0;uint64_t optional=layered&&!required?sidecar_limit(name):0;if(!required&&!optional){ok=false;break;}
        auto path=root+"/"+name;struct stat st{};
#ifdef __3DS__
        bool regular=stat(path.c_str(),&st)==0&&S_ISREG(st.st_mode);
#else
        bool regular=lstat(path.c_str(),&st)==0&&S_ISREG(st.st_mode);
#endif
        if(!regular||st.st_size<0||(optional&&uint64_t(st.st_size)>optional)){ok=false;break;}if(required&&!seen.insert(name).second){ok=false;break;}
    }
    closedir(dir);return ok&&!cancelled()&&seen==expected;
}
}
