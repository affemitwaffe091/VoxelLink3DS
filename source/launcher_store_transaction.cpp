#include "launcher_store_transaction.hpp"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
namespace mc {
namespace {
constexpr unsigned max_entries=local_package_cap*2;
struct Entry {bool existed=false,enabled=false;bool operator==(const Entry& b)const{return existed==b.existed&&enabled==b.enabled;}};
using Entries=std::map<std::string,Entry>;
constexpr char ledger[]="/.voxellink-store-activation.pending";
bool stat_path(const std::string& path,struct stat& st){
#ifdef __3DS__
    return stat(path.c_str(),&st)==0;
#else
    return lstat(path.c_str(),&st)==0;
#endif
}
bool absent(const std::string& path){struct stat st{};return !stat_path(path,st)&&errno==ENOENT;}
bool directory(const std::string& path){struct stat st{};return stat_path(path,st)&&S_ISDIR(st.st_mode);}
bool root_valid(const std::string& path){return !path.empty()&&path.size()<=180&&path.back()!='/';}
bool archive_name(const std::string& name){
    if(name.size()>90||name.rfind("modrinth-",0)!=0)return false;
    auto dash=name.find('-',9),dot=name.rfind('.');
    if(dash==name.npos||dot==name.npos||dash<=9||dot<=dash+1)return false;
    auto token=[](std::string value){return !value.empty()&&value.size()<=32&&value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==value.npos;};
    auto ext=name.substr(dot);
    return token(name.substr(9,dash-9))&&token(name.substr(dash+1,dot-dash-1))&&(ext==".jar"||ext==".zip"||ext==".mrpack");
}
bool read_entries(const std::string& path,Entries& out){
    struct stat st{};if(!stat_path(path,st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>16384)return false;
    std::ifstream in(path,std::ios::binary);std::string magic,name;unsigned count=0;
    if(!(in>>magic>>count)||magic!="VST1"||!count||count>max_entries)return false;
    Entries next;
    for(unsigned i=0;i<count;++i){unsigned existed=0,enabled=0;
        if(!(in>>name>>existed>>enabled)||!archive_name(name)||existed>1||enabled>1||(!existed&&enabled)||!next.emplace(name,Entry{bool(existed),bool(enabled)}).second)return false;}
    if(!(in>>magic)||magic!="END"||in>>magic||in.bad())return false;
    out=std::move(next);return true;
}
bool write_entries(const std::string& target,const Entries& entries){
    auto stage=target+".part";
    if(!absent(target)||!absent(stage)||entries.empty()||entries.size()>max_entries)return false;
    std::ostringstream data;data<<"VST1 "<<entries.size()<<"\n";for(const auto& row:entries)data<<row.first<<' '<<row.second.existed<<' '<<row.second.enabled<<"\n";data<<"END\n";auto text=data.str();
    int fd=open(stage.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(stage.c_str());return false;}
    bool ok=std::fwrite(text.data(),1,text.size(),f)==text.size()&&std::fflush(f)==0;
    if(std::fclose(f)!=0)ok=false;
    Entries check;
    if(!ok||!read_entries(stage,check)||check!=entries||!absent(target)||rename(stage.c_str(),target.c_str())!=0)return false;
    return read_entries(target,check)&&check==entries;
}
bool restore_entries(const std::string& root,const Entries& entries){
    // Disable staged targets first. If any disable is unavailable, do not
    // re-enable superseded versions and briefly create an active duplicate.
    for(const bool target:{false,true}){
        bool ok=true;
        for(const auto& row:entries){
            if(row.second.enabled!=target)continue;
            auto path=root+"/"+row.first;struct stat st{};
            if(!stat_path(path,st)){if(errno!=ENOENT||row.second.existed)ok=false;continue;}
            bool enabled=false;
            if(!S_ISREG(st.st_mode)||!local_package_enabled(root,row.first,enabled)||
               (enabled!=target&&!set_package_enabled(root,row.first,target)))ok=false;
        }
        if(!ok)return false;
    }
    return true;
}
}
bool recover_store_transaction(const std::string& root){
    if(!root_valid(root))return false;
    if(absent(root))return true;
    if(!directory(root))return false;
    const auto target=root+ledger,stage=target+".part";
    if(!absent(target)&&!absent(stage))return false;
    if(absent(target)){
        if(absent(stage))return true;
        // Publication precedes all archive mutations. A stage-only file is
        // incomplete preparation, safe to retain without touching markers.
        struct stat st{};if(!stat_path(stage,st)||!S_ISREG(st.st_mode))return false;
        for(unsigned n=1;n<=8;++n){const auto saved=stage+".retained-"+std::to_string(n);
            if(absent(saved))return rename(stage.c_str(),saved.c_str())==0;}
        return false;
    }
    Entries entries;
    // A torn or unfamiliar published journal is preserved; never guess prior markers.
    return read_entries(target,entries)&&restore_entries(root,entries)&&unlink(target.c_str())==0;
}
bool finish_store_transaction(const std::string& root){
    if(!root_valid(root)||!directory(root))return false;
    const auto target=root+ledger;
    if(!absent(target+".part"))return false;
    if(absent(target))return true;
    Entries checked;return read_entries(target,checked)&&unlink(target.c_str())==0;
}
bool begin_store_transaction(const std::string& root,const std::vector<LocalPackage>& before,
    const std::vector<std::string>& planned,const std::vector<std::string>& affected){
    if(!root_valid(root)||planned.empty()||planned.size()>local_package_cap||before.size()>local_package_cap||affected.size()>local_package_cap)return false;
    if(!directory(root)&&(!absent(root)||mkdir(root.c_str(),0700)!=0))return false;
    if(!recover_store_transaction(root))return false;
    Entries entries;
    for(const auto& name:planned){
        if(!archive_name(name)||entries.count(name))return false;
        const auto prior=std::find_if(before.begin(),before.end(),[&](const auto& p){return p.filename==name;});
        const bool existed=prior!=before.end();bool enabled=false;
        // Refuse stale snapshots, unrelated directories or marker changes.
        if(existed){if(!local_package_enabled(root,name,enabled)||enabled!=prior->enabled)return false;}
        else if(!absent(root+"/"+name))return false;
        entries.emplace(name,Entry{existed,enabled});
    }
    for(const auto& prior:before){
        if(!prior.enabled||!prior.store_identity_verified||
           std::find(affected.begin(),affected.end(),prior.store_project)==affected.end())continue;
        if(!archive_name(prior.filename))return false;
        bool enabled=false;if(!local_package_enabled(root,prior.filename,enabled)||!enabled)return false;
        entries.emplace(prior.filename,Entry{true,true});
    }
    return write_entries(root+ledger,entries);
}
}
