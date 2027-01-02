#include "instance_registry.hpp"
#include "instance_export_integrity.hpp"
#include "store_receipt.hpp"
#include "launcher_versions.hpp"
#include "mc_versions.hpp"
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <vector>
namespace mc {
namespace {
bool exists(const std::string& p){struct stat s{};return stat(p.c_str(),&s)==0;}
bool mkdir_owned(const std::string& p){
    if(mkdir(p.c_str(),0700)!=0&&errno!=EEXIST)return false;
    struct stat s{};
#ifdef __3DS__
    return stat(p.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#else
    return lstat(p.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#endif
}
bool regular(const std::string& p,struct stat& s){
#ifdef __3DS__
    return stat(p.c_str(),&s)==0&&S_ISREG(s.st_mode);
#else
    return lstat(p.c_str(),&s)==0&&S_ISREG(s.st_mode);
#endif
}
bool absent(const std::string& p){struct stat s{};return stat(p.c_str(),&s)!=0&&errno==ENOENT;}
bool parse_number(const std::string& s,uint64_t& n){
    n=0;if(s.empty())return false;
    for(char c:s){if(c<'0'||c>'9'||n>(UINT64_MAX-unsigned(c-'0'))/10)return false;n=n*10+unsigned(c-'0');}
    return true;
}
bool legacy_has_files(unsigned i){
    const auto settings=instance_settings_path(i),servers=instance_servers_path(i);
    return exists(settings)||exists(settings+".a")||exists(settings+".b")||
           exists(servers)||exists(servers+".a")||exists(servers+".b")||
           exists("sdmc:/voxellink-mods-"+std::to_string(i))||
           exists("sdmc:/voxellink-sandbox-"+std::to_string(i)+".a")||
           exists("sdmc:/voxellink-sandbox-"+std::to_string(i)+".b");
}
struct Record{bool valid=false,missing=false;uint64_t serial=0;unsigned active=0;InstanceRegistry::Entries entries;};
Record read_record(const std::string& path){
    Record r;struct stat st{};r.missing=absent(path);
    if(!regular(path,st)||st.st_size<=0||st.st_size>1024)return r;
    std::ifstream in(path);std::string line,part;
    if(!std::getline(in,line)||line.rfind("VLR1 ",0)!=0||!parse_number(line.substr(5),r.serial)||!r.serial)return r;
    uint64_t active=0;
    if(!std::getline(in,line)||!parse_number(line,active)||active>=instance_count)return r;
    r.active=unsigned(active);
    for(auto& e:r.entries){
        if(!std::getline(in,line))return r;
        const auto a=line.find('\t'),b=line.find('\t',a==line.npos?a:a+1),c=line.find('\t',b==line.npos?b:b+1);
        if(a!=1||b==line.npos||c==line.npos||(line[0]!='0'&&line[0]!='1'))return r;
        e.present=line[0]=='1';
        if(!parse_number(line.substr(a+1,b-a-1),e.generation)||e.generation>r.serial)return r;
        e.version=line.substr(b+1,c-b-1);e.name=line.substr(c+1);
        if(!valid_version_id(e.version)||!valid_instance_name(e.name))return r;
    }
    if(!std::getline(in,line)||line!="END"||in.peek()!=EOF||!r.entries[r.active].present)return r;
    r.valid=true;return r;
}
bool write_bytes(const std::string& path,const std::string& data,bool overwrite){
    int flags=O_WRONLY|(overwrite?O_TRUNC:O_CREAT|O_EXCL);
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(path.c_str(),flags,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);return false;}
    bool ok=fwrite(data.data(),1,data.size(),f)==data.size()&&fflush(f)==0;
    if(fclose(f)!=0)ok=false;
    return ok;
}
bool copy_optional(const std::string& from,const std::string& to,uint64_t& budget){
    struct stat st{};if(absent(from))return true;
    if(!regular(from,st)||st.st_size<0||uint64_t(st.st_size)>budget)return false;
    int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int dest=open(to.c_str(),flags,0600);if(dest<0)return false;
    FILE* out=fdopen(dest,"wb");if(!out){close(dest);return false;}
    FILE* in=fopen(from.c_str(),"rb");bool ok=in;char bytes[8192];uint64_t copied=0;
    while(ok){
        size_t n=fread(bytes,1,sizeof bytes,in);
        if(n>uint64_t(st.st_size)-copied||fwrite(bytes,1,n,out)!=n){ok=false;break;}
        copied+=n;if(n<sizeof bytes){ok=!ferror(in);break;}
    }
    if(in)fclose(in);
    if(fflush(out)!=0)ok=false;
    if(fclose(out)!=0)ok=false;
    if(!ok||copied!=uint64_t(st.st_size)){unlink(to.c_str());return false;}
    budget-=copied;return true;
}
bool package_name(std::string_view s){
    return !s.empty()&&s.size()<=180&&s.front()!='.'&&s.find_first_of("/\\:\t\r\n")==s.npos;
}
bool directory_only(const std::string& path){
    struct stat s{};
#ifdef __3DS__
    return stat(path.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#else
    return lstat(path.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#endif
}
bool retained_store_stage(const std::string& name){
    const std::string prefix=".voxellink-store-activation.pending.part.retained-";
    return name.size()==prefix.size()+1&&name.rfind(prefix,0)==0&&name.back()>='1'&&name.back()<='8';
}
bool store_transaction_metadata(const std::string& name){
    return name==".voxellink-store-activation.pending"||name==".voxellink-store-activation.pending.part"||retained_store_stage(name);
}
bool archive_name(const std::string& name){
    auto dot=name.rfind('.');std::string ext=dot==name.npos?"":name.substr(dot);
    return package_name(name)&&(ext==".jar"||ext==".zip"||ext==".mrpack");
}
bool copy_archive_file(const std::string& from,const std::string& to,const std::string& name,uint64_t& budget){
    struct stat st{};
    const auto cap=name.size()>4&&name.substr(name.size()-4)==".jar"?192u*1024u*1024u:64u*1024u*1024u;
    return regular(from+"/"+name,st)&&st.st_size>=0&&uint64_t(st.st_size)<=cap&&copy_optional(from+"/"+name,to+"/"+name,budget);
}
bool copy_archive_dir(const std::string& from,const std::string& to,uint64_t& budget){
    if(absent(from))return true;
    if(!directory_only(from)||!mkdir_owned(to))return false;
    DIR* d=opendir(from.c_str());if(!d)return false;
    bool ok=true;unsigned count=0;
    while(ok){
        auto* e=readdir(d);if(!e)break;
        std::string name=e->d_name;
        if(name=="."||name=="..")continue;
        if(++count>128||!archive_name(name)){ok=false;break;}
        ok=copy_archive_file(from,to,name,budget);
    }
    closedir(d);return ok;
}
bool copy_disabled(const std::string& from,const std::string& to,uint64_t& budget){
    auto source=from+"/.voxellink-disabled",dest=to+"/.voxellink-disabled";
    if(absent(source))return true;
    if(!directory_only(source)||!mkdir_owned(dest))return false;
    DIR* d=opendir(source.c_str());if(!d)return false;
    bool ok=true;unsigned count=0;
    while(ok){
        auto* e=readdir(d);if(!e)break;
        std::string name=e->d_name;
        if(name=="."||name=="..")continue;
        if(++count>64||!archive_name(name)){ok=false;break;}
        // Markers for retired archives are not active state.
        if(absent(to+"/"+name))continue;
        struct stat st{};auto path=source+"/"+name;
        if(!regular(path,st)||st.st_size!=5){ok=false;break;}
        std::ifstream in(path,std::ios::binary);
        std::string marker((std::istreambuf_iterator<char>(in)),{});
        ok=marker=="VPD1\n"&&copy_optional(path,dest+"/"+name,budget);
    }
    closedir(d);return ok;
}
bool copy_store_receipts(const std::string& from,const std::string& to,uint64_t& budget){
    const auto source=from+"/.voxellink-store-receipts",dest=to+"/.voxellink-store-receipts";
    if(absent(source))return true;
    if(!directory_only(source))return false;
    DIR* d=opendir(source.c_str());if(!d)return false;
    bool ok=true;unsigned count=0;
    while(ok){auto* e=readdir(d);if(!e)break;std::string name=e->d_name;
        if(name=="."||name=="..")continue;
        if(++count>128){ok=false;break;}
        if(name.size()<=4||name.substr(name.size()-4)!=".vsr")continue;
        const auto archive=name.substr(0,name.size()-4);
        if(!archive_name(archive)||absent(to+"/"+archive))continue;
        StoreVerifiedReceipt source_receipt,dest_receipt;
        // A filename alone or invalid sidecar is advisory only. Preserve it
        // at the source, never propagate false acquisition evidence.
        if(!verify_store_receipt(from,archive,source_receipt))continue;
        if(!mkdir_owned(dest)||!copy_optional(source+"/"+name,dest+"/"+name,budget)||
           !verify_store_receipt(to,archive,dest_receipt)||source_receipt.sha1!=dest_receipt.sha1||source_receipt.sha512!=dest_receipt.sha512)ok=false;
    }
    closedir(d);return ok;
}
bool copy_packages(const std::string& from,const std::string& to,uint64_t& budget,bool portable=false){
    if(absent(from))return true;
    if(!directory_only(from)||!mkdir_owned(to))return false;
    DIR* d=opendir(from.c_str());if(!d)return false;
    bool ok=true;unsigned n=0;
    while(ok){
        auto* e=readdir(d);if(!e)break;
        std::string name=e->d_name;
        if(name=="."||name==".."||name==".voxellink-disabled"||name==".voxellink-retired")continue;
        // Instance-local derived graphics are reproducible caches, never copied
        // into duplicate or portable exports. Keep the selected archive itself.
        if(name=="derived-visuals"||name==".voxellink-store-receipts"){if(!directory_only(from+"/"+name)){ok=false;break;}continue;}
        if(retained_store_stage(name)){struct stat st{};if(!regular(from+"/"+name,st)||st.st_size<0||st.st_size>16384){ok=false;break;}continue;}
        if(++n>128||!package_name(name)){ok=false;break;}
        if(archive_name(name))ok=copy_archive_file(from,to,name,budget);
        else if(name=="native.lua"){
            // Same-device duplication may preserve an owner-enabled script;
            // portable export/import never copies executable local scripts.
            if(!portable)ok=copy_optional(from+"/"+name,to+"/"+name,budget);
        }else if(name.size()>6&&name.substr(name.size()-6)==".files"&&archive_name(name.substr(0,name.size()-6))){
            auto src=from+"/"+name,dst=to+"/"+name;
            if(!directory_only(src)||!mkdir_owned(dst)){ok=false;break;}
            // Verified downloaded dependencies are inert archives. Do not copy
            // arbitrary extracted configuration/secret files; the modpack can
            // re-stage its original overrides on the target if requested.
            ok=copy_archive_dir(src+"/mods",dst+"/mods",budget)&&copy_archive_dir(src+"/resourcepacks",dst+"/resourcepacks",budget);
        }else{ok=false;break;}
    }
    closedir(d);return ok&&copy_disabled(from,to,budget)&&copy_store_receipts(from,to,budget);
}

uint64_t file_size(const std::string& path){struct stat s{};return regular(path,s)&&s.st_size>0?uint64_t(s.st_size):0;}
std::string owner_marker(unsigned slot,uint64_t generation){
    return "VoxelLink instance generation v1 "+std::to_string(slot)+" "+std::to_string(generation)+"\n";
}
bool owned_generation(const std::string& path,unsigned slot,uint64_t generation){
    struct stat s{};auto marker=path+"/instance.vlr";
    if(!regular(marker,s)||s.st_size<=0||s.st_size>100)return false;
    std::ifstream in(marker,std::ios::binary);
    std::string got((std::istreambuf_iterator<char>(in)),{});
    return got==owner_marker(slot,generation);
}
bool decode_generation(std::string_view name,unsigned& slot,uint64_t& generation){
    if(name.size()<4||name[0]!='i'||name[2]!='-'||name[1]<'0'||unsigned(name[1]-'0')>=instance_count)return false;
    slot=unsigned(name[1]-'0');return parse_number(std::string(name.substr(3)),generation)&&generation;
}
struct PurgeTree{std::vector<std::string> files,dirs;uint64_t bytes=0;};
bool plan_owned_tree(const std::string& path,PurgeTree& tree,unsigned depth){
    if(depth>6||tree.files.size()+tree.dirs.size()>=512)return false;
    struct stat st{};
#ifdef __3DS__
    if(stat(path.c_str(),&st)!=0)return false;
#else
    if(lstat(path.c_str(),&st)!=0)return false;
#endif
    if(S_ISREG(st.st_mode)){
        if(st.st_size<0||uint64_t(st.st_size)>instance_transfer_cap-tree.bytes)return false;
        tree.bytes+=uint64_t(st.st_size);tree.files.push_back(path);return true;
    }
    if(!S_ISDIR(st.st_mode))return false;
    DIR* d=opendir(path.c_str());if(!d)return false;
    bool ok=true;
    while(ok){
        auto* e=readdir(d);if(!e)break;
        const std::string name=e->d_name;
        if(name=="."||name=="..")continue;
        if(store_transaction_metadata(name)){struct stat data{};if(!regular(path+"/"+name,data)||data.st_size<0||data.st_size>16384){ok=false;break;}}
        else if(!package_name(name)&&name!=".voxellink-disabled"&&name!=".voxellink-retired"&&name!=".voxellink-store-receipts"){ok=false;break;}
        ok=plan_owned_tree(path+"/"+name,tree,depth+1);
    }
    closedir(d);if(ok)tree.dirs.push_back(path);return ok;
}
std::vector<PurgeTree> retired_trees(const std::string& root,const InstanceRegistry::Entries& entries){
    std::vector<PurgeTree> result;DIR* d=opendir(root.c_str());if(!d)return result;
    for(unsigned inspected=0;inspected<256;++inspected){
        auto* e=readdir(d);if(!e)break;
        unsigned slot=0;uint64_t generation=0;std::string name=e->d_name;
        if(!decode_generation(name,slot,generation))continue;
        if(entries[slot].present&&entries[slot].generation==generation)continue;
        auto path=root+"/"+name;
        if(!owned_generation(path,slot,generation))continue;
        PurgeTree tree;
        if(plan_owned_tree(path,tree,0))result.push_back(std::move(tree));
    }
    closedir(d);return result;
}

}
InstanceRegistry::InstanceRegistry(std::string root):root_(std::move(root)){}
std::string InstanceRegistry::dir(unsigned slot,const InstanceEntry& e)const{
    return root_+"/i"+std::to_string(slot)+"-"+std::to_string(e.generation);
}
bool InstanceRegistry::load(const InstanceNames& legacy,unsigned legacy_active){
    ready_=false;if(root_.empty()||legacy_active>=instance_count)return false;
    auto a=read_record(root_+"/registry.a"),b=read_record(root_+"/registry.b");
    const Record* newest=a.valid&&(!b.valid||a.serial>=b.serial)?&a:b.valid?&b:nullptr;
    if(newest){entries_=newest->entries;active_=newest->active;serial_=newest->serial;ready_=true;return true;}
    if(!a.missing||!b.missing||!mkdir_owned(root_))return false;
    Entries initial{};
    for(unsigned i=0;i<instance_count;++i){
        initial[i].name=valid_instance_name(legacy[i])?legacy[i]:instance_label(i);
        initial[i].present=i==0||i==legacy_active||legacy_has_files(i)||initial[i].name!=instance_label(i);
    }
    return commit(initial,legacy_active,1);
}
bool InstanceRegistry::commit(const Entries& entries,unsigned active,uint64_t serial){
    if(!serial||active>=instance_count||!entries[active].present)return false;
    std::string bytes="VLR1 "+std::to_string(serial)+"\n"+std::to_string(active)+"\n";
    for(const auto& e:entries){
        if(!valid_instance_name(e.name)||!valid_version_id(e.version)||e.generation>serial)return false;
        bytes+=(e.present?"1\t":"0\t")+std::to_string(e.generation)+"\t"+e.version+"\t"+e.name+"\n";
    }
    bytes+="END\n";
    const auto a=root_+"/registry.a",b=root_+"/registry.b";
    auto ra=read_record(a),rb=read_record(b);
    const bool target_a=!ra.valid||(rb.valid&&rb.serial>ra.serial);
    const auto& path=target_a?a:b;const auto& old=target_a?ra:rb;
    if(!old.valid&&!old.missing){
        // The opposite generation is valid. Quarantine this exact damaged
        // journal slot before writing a fresh inactive record.
        if(!ra.valid&&!rb.valid)return false;
        const auto quarantine=path+".damaged-"+std::to_string(serial);
        if(!absent(quarantine)||::rename(path.c_str(),quarantine.c_str())!=0)return false;
    }
    if(!write_bytes(path,bytes,old.valid))return false;
    auto readback=read_record(path);if(!readback.valid||readback.serial!=serial)return false;
    entries_=entries;active_=active;serial_=serial;ready_=true;return true;
}
std::string InstanceRegistry::settings_path(unsigned i)const{
    if(i>=instance_count||!entries_[i].present)return {};
    return entries_[i].generation?dir(i,entries_[i])+"/settings.vls":instance_settings_path(i);
}
std::string InstanceRegistry::servers_path(unsigned i)const{
    if(i>=instance_count||!entries_[i].present)return {};
    return entries_[i].generation?dir(i,entries_[i])+"/servers.vlp":instance_servers_path(i);
}
std::string InstanceRegistry::packages_path(unsigned i)const{
    if(i>=instance_count||!entries_[i].present)return {};
    return entries_[i].generation?dir(i,entries_[i])+"/packages":"sdmc:/voxellink-mods-"+std::to_string(i);
}
std::string InstanceRegistry::sandbox_path(unsigned i)const{
    if(i>=instance_count||!entries_[i].present)return {};
    return entries_[i].generation?dir(i,entries_[i])+"/sandbox":"sdmc:/voxellink-sandbox-"+std::to_string(i);
}

bool InstanceRegistry::create(unsigned i,const std::string& name){
    if(!ready_||i>=instance_count||entries_[i].present||!valid_instance_name(name)||serial_==UINT64_MAX)return false;
    auto next=entries_;next[i]={true,serial_+1,name,"26.4.1"};
    // Never reuse a generation directory left by an interrupted transaction;
    // skip a bounded number of abandoned staging generations.
    for(unsigned tries=0;tries<64;++tries){
        const auto path=dir(i,next[i]);
        if(mkdir(path.c_str(),0700)==0){
            if(!write_bytes(path+"/instance.vlr",owner_marker(i,next[i].generation),false))return false;
            return commit(next,active_,next[i].generation);
        }
        if(errno!=EEXIST||next[i].generation==UINT64_MAX)return false;
        ++next[i].generation;
    }
    return false;
}
bool InstanceRegistry::duplicate(unsigned source,unsigned dest,const std::string& name){
    if(!ready_||source>=instance_count||dest>=instance_count||!entries_[source].present||entries_[dest].present||!valid_instance_name(name)||serial_==UINT64_MAX)return false;
    auto next=entries_;next[dest]={true,serial_+1,name,entries_[source].version};
    struct statvfs space{};
    const auto needed=storage_bytes(source);
    if(needed>instance_transfer_cap)return false;
    if(statvfs(root_.c_str(),&space)==0&&uint64_t(space.f_bavail)*space.f_frsize<needed+512*1024)return false;
    std::string path;bool created=false;
    for(unsigned tries=0;tries<64;++tries){
        path=dir(dest,next[dest]);
        if(mkdir(path.c_str(),0700)==0){created=true;break;}
        if(errno!=EEXIST||next[dest].generation==UINT64_MAX)return false;
        ++next[dest].generation;
    }
    if(!created||!write_bytes(path+"/instance.vlr",owner_marker(dest,next[dest].generation),false))return false;
    uint64_t budget=instance_transfer_cap;
    for(auto suffix:{"",".a",".b"}){
        if(!copy_optional(settings_path(source)+suffix,path+"/settings.vls"+suffix,budget)||
           !copy_optional(servers_path(source)+suffix,path+"/servers.vlp"+suffix,budget)||
           !copy_optional(sandbox_path(source)+suffix,path+"/sandbox"+suffix,budget))return false;
    }
    if(!copy_packages(packages_path(source),path+"/packages",budget))return false;
    return commit(next,active_,next[dest].generation);
}
bool InstanceRegistry::rename(unsigned i,const std::string& name){
    if(!ready_||i>=instance_count||!entries_[i].present||!valid_instance_name(name)||serial_==UINT64_MAX)return false;
    auto next=entries_;next[i].name=name;return commit(next,active_,serial_+1);
}
bool InstanceRegistry::select(unsigned i){
    if(!ready_||i>=instance_count||!entries_[i].present||serial_==UINT64_MAX)return false;
    return i==active_||commit(entries_,i,serial_+1);
}
bool InstanceRegistry::set_version(unsigned i,const std::string& id){
    if(!ready_||i>=instance_count||!entries_[i].present||!version_capability_for_id(id).playable()||serial_==UINT64_MAX)return false;
    auto next=entries_;next[i].version=id;return commit(next,active_,serial_+1);
}
bool InstanceRegistry::retire(unsigned i,bool confirmed){
    if(!ready_||!confirmed||i>=instance_count||i==active_||!entries_[i].present||serial_==UINT64_MAX)return false;
    auto next=entries_;next[i].present=false;return commit(next,active_,serial_+1);
}
uint64_t InstanceRegistry::storage_bytes(unsigned i)const{
    if(i>=instance_count||!entries_[i].present)return 0;
    uint64_t total=0;
    for(auto suffix:{"",".a",".b"})total+=file_size(settings_path(i)+suffix)+file_size(servers_path(i)+suffix)+file_size(sandbox_path(i)+suffix);
    auto root=packages_path(i);PurgeTree tree;
    if(plan_owned_tree(root,tree,0))return total+tree.bytes;
    DIR* d=opendir(root.c_str());if(!d)return total;
    for(unsigned n=0;n<64;){auto* e=readdir(d);if(!e)break;std::string name=e->d_name;if(package_name(name)){++n;total+=file_size(root+"/"+name);}}
    closedir(d);return total;
}
InstanceRegistry::RetiredStorage InstanceRegistry::retired_storage()const{
    RetiredStorage result{};if(!ready_)return result;
    for(const auto& tree:retired_trees(root_,entries_)){++result.count;result.bytes+=tree.bytes;}
    return result;
}
bool InstanceRegistry::catalog_projection_parents(std::vector<std::string>& out)const{
    if(!ready_)return false;
    auto safe_dir=[](const std::string& path,bool missing_ok){
        struct stat st{};
#ifdef __3DS__
        const int checked=stat(path.c_str(),&st);
#else
        const int checked=lstat(path.c_str(),&st);
#endif
        return checked?(missing_ok&&errno==ENOENT):S_ISDIR(st.st_mode);
    };
    if(!safe_dir(root_,false))return false;
    std::vector<std::string> next;
    // Legacy roots survive retirement, even when no current slot refers to them.
    for(unsigned i=0;i<instance_count;++i){
        const auto packages="sdmc:/voxellink-mods-"+std::to_string(i);
        if(!safe_dir(packages,true))return false;
        next.push_back(packages+"/derived-visuals");
    }
    DIR* d=opendir(root_.c_str());if(!d)return false;
    bool ok=true;unsigned inspected=0;
    while(ok){
        errno=0;auto* e=readdir(d);if(!e){ok=errno==0;break;}
        if(++inspected>256){ok=false;break;}
        unsigned slot=0;uint64_t gen=0;const std::string name=e->d_name;
        if(!decode_generation(name,slot,gen))continue;
        const auto path=root_+"/"+name;
        struct stat st{};
#ifdef __3DS__
        const int checked=stat(path.c_str(),&st);
#else
        const int checked=lstat(path.c_str(),&st);
#endif
        if(checked||!S_ISDIR(st.st_mode)||!owned_generation(path,slot,gen)||!safe_dir(path+"/packages",true)||next.size()>=32){ok=false;break;}
        next.push_back(path+"/packages/derived-visuals");
    }
    closedir(d);if(!ok)return false;
    for(unsigned i=0;i<instance_count;++i)if(entries_[i].present&&entries_[i].generation){
        const auto required=packages_path(i)+"/derived-visuals";
        if(std::find(next.begin(),next.end(),required)==next.end())return false;
    }
    out=std::move(next);return true;
}
bool InstanceRegistry::purge_retired(bool confirmed){
    if(!ready_||!confirmed)return false;
    // Complete bounded preflight per owned tree; never follow symlinks or
    // consume legacy generations. A partial storage error remains explicit.
    auto trees=retired_trees(root_,entries_);
    bool ok=true;
    for(const auto& tree:trees){
        // Remove ownership marker last, so retry identifies any incomplete tree.
        std::string marker;
        for(const auto& path:tree.files){
            if(path==tree.dirs.back()+"/instance.vlr")marker=path;
            else if(unlink(path.c_str())!=0)ok=false;
        }
        if(!ok)break;
        for(const auto& path:tree.dirs)if(path!=tree.dirs.back()&&rmdir(path.c_str())!=0)ok=false;
        if(!ok)break;
        if(marker.empty()||unlink(marker.c_str())!=0||rmdir(tree.dirs.back().c_str())!=0){ok=false;break;}
    }
    return ok;
}

namespace {
bool export_key(std::string_view key){
    return key.size()>7&&key.size()<=64&&key.rfind("export-",0)==0&&
      key.substr(7).find_first_not_of("0123456789-")==key.npos;
}
bool export_manifest(const std::string& path,InstanceRegistry::ExportInfo& info,bool verify_hash=false,std::vector<ExportFileDigest>* declared=nullptr){
    struct stat s{};auto file=path+"/instance.vle";
    if(!directory_only(path)||!regular(file,s)||s.st_size<=0||uint64_t(s.st_size)>export_manifest_cap)return false;
    std::ifstream in(file);std::string magic,end;
    if(!std::getline(in,magic)||(magic!="VLE1"&&magic!="VLE2")||!std::getline(in,info.name)||!valid_instance_name(info.name)||
       !std::getline(in,info.version)||!valid_version_id(info.version))return false;
    PurgeTree tree;if(!plan_owned_tree(path,tree,0))return false;info.bytes=tree.bytes;
    info.digest_manifest=magic=="VLE2";
    if(!info.digest_manifest){
        // Older local backups remain usable as explicitly selected legacy
        // imports. They never acquire a fabricated integrity receipt.
        return s.st_size<=256&&std::getline(in,end)&&end=="END"&&in.peek()==EOF;
    }
    std::vector<ExportFileDigest> rows,actual;
    if(!decode_export_digest_rows(in,rows)||!export_file_digests(path,tree.files,"instance.vle",actual,verify_hash)||
       !match_export_file_digests(rows,actual,verify_hash))return false;
    if(declared)*declared=std::move(rows);
    return true;
}
bool copy_config_files(const std::string& settings,const std::string& servers,const std::string& sandbox,const std::string& packages,const std::string& dest,uint64_t& budget,bool portable){
    for(auto suffix:{"",".a",".b"}){
        if(!copy_optional(settings+suffix,dest+"/settings.vls"+suffix,budget)||
           !copy_optional(servers+suffix,dest+"/servers.vlp"+suffix,budget)||
           !copy_optional(sandbox+suffix,dest+"/sandbox"+suffix,budget))return false;
    }
    return copy_packages(packages,dest+"/packages",budget,portable);
}
}
std::vector<InstanceRegistry::ExportInfo> InstanceRegistry::list_exports(const std::string& root)const{
    std::vector<ExportInfo> result;if(!directory_only(root))return result;
    DIR* d=opendir(root.c_str());if(!d)return result;
    for(unsigned n=0;n<128&&result.size()<32;++n){
        auto* e=readdir(d);if(!e)break;
        ExportInfo info;info.key=e->d_name;
        if(export_key(info.key)&&export_manifest(root+"/"+info.key,info))result.push_back(std::move(info));
    }
    closedir(d);std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.key>b.key;});return result;
}
bool InstanceRegistry::export_instance(unsigned i,const std::string& root,std::string& key)const{
    key.clear();
    if(!ready_||i>=instance_count||!entries_[i].present||!mkdir_owned(root))return false;
    const auto needed=storage_bytes(i);struct statvfs space{};
    if(needed>instance_transfer_cap||(statvfs(root.c_str(),&space)==0&&uint64_t(space.f_bavail)*space.f_frsize<needed+512*1024))return false;
    uint64_t budget=instance_transfer_cap;
    for(unsigned nonce=0;nonce<64;++nonce){
        auto name="export-"+std::to_string(i)+"-"+std::to_string(entries_[i].generation)+"-"+std::to_string(serial_)+"-"+std::to_string(nonce);
        const auto dest=root+"/"+name,stage=dest+".part";
        if(!absent(dest)||mkdir(stage.c_str(),0700)!=0){if(errno==EEXIST||!absent(dest))continue;return false;}
        if(!copy_config_files(settings_path(i),servers_path(i),sandbox_path(i),packages_path(i),stage,budget,true))return false;
        PurgeTree tree;std::vector<ExportFileDigest> rows;std::string encoded;
        if(!plan_owned_tree(stage,tree,0)||!export_file_digests(stage,tree.files,"instance.vle",rows,true)||!encode_export_digest_rows(rows,encoded))return false;
        const auto manifest="VLE2\n"+entries_[i].name+"\n"+entries_[i].version+"\n"+encoded;
        if(!write_bytes(stage+"/instance.vle",manifest,false))return false;
        ExportInfo info;if(!export_manifest(stage,info)||!absent(dest)||::rename(stage.c_str(),dest.c_str())!=0)return false;
        key=std::move(name);return true;
    }
    return false;
}
bool InstanceRegistry::import_instance(unsigned i,const std::string& root,const std::string& key,const std::string& name,bool confirmed){
    if(!ready_||!confirmed||i>=instance_count||entries_[i].present||!export_key(key)||serial_==UINT64_MAX)return false;
    const auto source=root+"/"+key;ExportInfo info;std::vector<ExportFileDigest> expected;
    if(!export_manifest(source,info,true,&expected)||!version_capability_for_id(info.version).playable())return false;
    const auto label=name.empty()?info.name:name;if(!valid_instance_name(label))return false;
    struct statvfs space{};if(info.bytes>instance_transfer_cap||(statvfs(root_.c_str(),&space)==0&&uint64_t(space.f_bavail)*space.f_frsize<info.bytes+512*1024))return false;
    auto next=entries_;next[i]={true,serial_+1,label,info.version};
    std::string path;bool created=false;
    for(unsigned tries=0;tries<64;++tries){
        path=dir(i,next[i]);
        if(mkdir(path.c_str(),0700)==0){created=true;break;}
        if(errno!=EEXIST||next[i].generation==UINT64_MAX)return false;
        ++next[i].generation;
    }
    if(!created||!write_bytes(path+"/instance.vlr",owner_marker(i,next[i].generation),false))return false;
    uint64_t budget=instance_transfer_cap;
    if(!copy_config_files(source+"/settings.vls",source+"/servers.vlp",source+"/sandbox",source+"/packages",path,budget,true))return false;
    if(info.digest_manifest){
        PurgeTree tree;std::vector<ExportFileDigest> actual;
        if(!plan_owned_tree(path,tree,0)||!export_file_digests(path,tree.files,"instance.vlr",actual,true)||
           !match_export_file_digests(expected,actual,true))return false;
    }
    return commit(next,active_,next[i].generation);
}

}
