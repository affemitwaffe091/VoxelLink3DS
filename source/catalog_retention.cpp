#include "catalog_retention.hpp"
#include <sys/stat.h>
#include <dirent.h>
#include <cerrno>
#include <fstream>
#include <sstream>
namespace mc { namespace {
bool inspect(const std::string& path,struct stat& s){
#ifdef __3DS__
    return stat(path.c_str(),&s)==0;
#else
    return lstat(path.c_str(),&s)==0;
#endif
}
bool hex64(const std::string& s){return s.size()==64&&s.find_first_not_of("0123456789abcdef")==s.npos;}
}
bool collect_layer_base_receipts(const std::vector<std::string>& parents,std::set<std::string>& hashes){
    if(parents.size()>32)return false;
    std::set<std::string> next;
    for(const auto& parent:parents){
        if(parent.empty())return false;
        struct stat st{};
        if(!inspect(parent,st)){if(errno==ENOENT)continue;return false;}
        if(!S_ISDIR(st.st_mode))return false;
        DIR* d=opendir(parent.c_str());if(!d)return false;
        unsigned entries=0;bool ok=true;
        while(ok){
            errno=0;auto* e=readdir(d);if(!e){ok=errno==0;break;}
            const std::string name=e->d_name;
            if(name=="."||name=="..")continue;
            if(++entries>128){ok=false;break;}
            if(name.rfind("pack-",0)!=0)continue;
            const auto stack=name.substr(5);
            // Staging and retained repair directories cannot be selected by
            // runtime. Only exact published pack-<sha256> roots protect base.
            if(!hex64(stack))continue;
            const auto dir=parent+"/"+name,receipt=dir+"/receipt.txt";
            if(!inspect(dir,st)||!S_ISDIR(st.st_mode)){ok=false;break;}
            if(!inspect(receipt,st)){ok=false;break;}
            if(!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>8192){ok=false;break;}
            std::ifstream in(receipt);std::string line,magic,protocol,base,digest,extra;
            if(!std::getline(in,line)||line.size()>256){ok=false;break;}
            std::istringstream first(line);
            unsigned schema=0;bool schema_ok=false;
            if(first>>magic>>protocol>>base>>digest){
                if(magic.rfind("VLAYER",0)==0&&magic.size()>=7&&magic.size()<=8){
                    schema_ok=true;
                    for(size_t i=6;i<magic.size();++i){char c=magic[i];if(c<'0'||c>'9'){schema_ok=false;break;}schema=schema*10+unsigned(c-'0');}
                }
            }
            if(first>>extra||!schema_ok||schema<2||schema>32||protocol!="779"||!hex64(base)||digest!=stack){
                // An unfamiliar or malformed published receipt isn't scope to
                // delete its possible base; preserve all candidates instead.
                ok=false;break;
            }
            next.insert(base);
        }
        closedir(d);if(!ok)return false;
    }
    hashes=std::move(next);return true;
}
}
