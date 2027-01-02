#include "modpack_plan.hpp"
#include "mod_library.hpp"
#include "modrinth_store.hpp"
#include <jansson.h>
#include <algorithm>
#include <set>
#include <cstring>
#include <sys/stat.h>
#include <minizip/unzip.h>
#include <cstdio>
#include <map>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
namespace mc {
namespace {
constexpr uint32_t total_cap=512u*1024u*1024u;
constexpr unsigned file_cap=512;
struct Json {json_t* v=nullptr;~Json(){if(v)json_decref(v);}};
std::string str(json_t* v,size_t cap){
    if(!json_is_string(v)||json_string_length(v)>cap)return {};
    return std::string(json_string_value(v),json_string_length(v));
}
bool shallow(const std::string& s){
    unsigned depth=0;bool q=false,esc=false;
    for(char c:s){
        if(q){if(esc)esc=false;else if(c=='\\')esc=true;else if(c=='"')q=false;continue;}
        if(c=='"')q=true;else if(c=='['||c=='{'){if(++depth>24)return false;}else if(c==']'||c=='}'){if(!depth)return false;--depth;}
    }return !q&&!depth;
}
bool ends(const std::string& s,const char* e){size_t n=std::strlen(e);return s.size()>n&&s.compare(s.size()-n,n,e)==0;}
bool relative(const std::string& path){
    if(path.empty()||path.size()>180||path.front()=='/'||path.back()=='/'||path.find('\\')!=path.npos)return false;
    size_t off=0;
    for(;;){
        auto slash=path.find('/',off);auto part=path.substr(off,slash==path.npos?path.size()-off:slash-off);
        if(part.empty()||part.front()=='.'||part.back()=='.'||part.back()==' '||
           !std::all_of(part.begin(),part.end(),[](unsigned char c){return (c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_'||c=='-'||c=='.'||c=='+'||c==' ';}))return false;
        if(slash==path.npos)return true;
        off=slash+1;
    }
}
std::string lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
bool hashes(const PackAsset& f){
    auto h=[](const std::string& s,size_t n){return s.size()==n&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='f')||(c>='0'&&c<='9');});};
    return h(f.sha1,40)&&h(f.sha512,128);
}
bool supported(const PackAsset& a){
    auto slash=a.path.find('/');
    if(slash==a.path.npos||a.path.find('/',slash+1)!=a.path.npos)return false;
    StoreKind kind;
    if(a.path.compare(0,slash,"mods")==0&&ends(a.path,".jar"))kind=StoreKind::mod;
    else if(a.path.compare(0,slash,"resourcepacks")==0&&ends(a.path,".zip"))kind=StoreKind::resourcepack;
    else return false;
    constexpr char prefix[]="https://cdn.modrinth.com/data/";
    if(a.url.rfind(prefix,0)!=0)return false;
    size_t start=sizeof(prefix)-1,sep=a.url.find('/',start);
    if(sep==a.url.npos||a.url.compare(sep,10,"/versions/")!=0)return false;
    auto ver=sep+10,tail=a.url.find('/',ver);
    if(tail==a.url.npos)return false;
    StoreFile f;f.project=a.url.substr(start,sep-start);f.version=a.url.substr(ver,tail-ver);
    f.filename=a.path.substr(slash+1);f.url=a.url;f.sha1=a.sha1;f.sha512=a.sha512;f.size=a.size;
    return valid_store_file(f,kind);
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
bool directory(const std::string& p){
    struct stat s{};
#ifdef __3DS__
    int rc=stat(p.c_str(),&s);
#else
    int rc=lstat(p.c_str(),&s);
#endif
    if(rc==0)return S_ISDIR(s.st_mode);
    return errno==ENOENT&&mkdir(p.c_str(),0700)==0;
}
#endif
}
bool parse_pack_plan(const std::string& body,PackPlan& out,const std::string& game,bool include_optional){
    if(body.empty()||body.size()>512u*1024u||!shallow(body))return false;
    json_error_t e{};Json d;d.v=json_loadb(body.data(),body.size(),JSON_REJECT_DUPLICATES,&e);
    if(!json_is_object(d.v)||!json_is_integer(json_object_get(d.v,"formatVersion"))||
       json_integer_value(json_object_get(d.v,"formatVersion"))!=1||str(json_object_get(d.v,"game"),20)!="minecraft")return false;
    auto* deps=json_object_get(d.v,"dependencies");auto* files=json_object_get(d.v,"files");
    if(!valid_store_filter({game,""})||str(json_object_get(deps,"minecraft"),32)!=game||!json_is_array(files)||json_array_size(files)>file_cap)return false;
    PackPlan next;next.game=game;
    for(const char* key:{"fabric-loader","quilt-loader","forge","neoforge"}){
        if(auto* value=json_object_get(deps,key)){
            auto loader_version=str(value,32);
            if(loader_version.empty()||!next.loader.empty()||!valid_store_filter({loader_version,""}))return false;
            next.loader=key;next.loader_version=std::move(loader_version);
        }
    }
    std::set<std::string> paths;
    for(size_t i=0;i<json_array_size(files);++i){
        auto* v=json_array_get(files,i);
        PackAsset a;a.path=str(json_object_get(v,"path"),180);
        if(!relative(a.path)||!paths.insert(lower(a.path)).second)return false;
        auto* env=json_object_get(v,"env");std::string client="required";
        if(env){if(!json_is_object(env))return false;client=str(json_object_get(env,"client"),16);}
        if(client=="optional"){++next.optional;if(!include_optional)continue;client="required";}
        if(client=="unsupported"){++next.server_only;continue;}
        if(client!="required")return false;
        auto* h=json_object_get(v,"hashes");a.sha1=str(json_object_get(h,"sha1"),40);a.sha512=str(json_object_get(h,"sha512"),128);
        auto* size=json_object_get(v,"fileSize");
        if(!hashes(a)||!json_is_integer(size)||json_integer_value(size)<=0||json_integer_value(size)>UINT32_MAX)return false;
        a.size=uint32_t(json_integer_value(size));
        auto* urls=json_object_get(v,"downloads");if(!json_is_array(urls)||!json_array_size(urls)||json_array_size(urls)>16)return false;
        bool accepted=false;
        for(size_t j=0;j<json_array_size(urls);++j){
            a.url=str(json_array_get(urls,j),1024);if(supported(a)){accepted=true;break;}
        }
        if(!accepted){++next.unsupported;continue;}
        if(a.size>total_cap-next.bytes)return false;
        next.bytes+=a.size;next.files.push_back(std::move(a));
    }
    out=std::move(next);return true;
}
bool read_pack_plan(const std::string& path,PackPlan& out,const std::string& game,bool include_optional){
    std::string text;PackPlan next;
    if(!read_modrinth_index(path,text)||!parse_pack_plan(text,next,game,include_optional)||
       !inspect_pack_overrides(path,next.overrides,next.override_bytes,next.skipped_overrides))return false;
    next.archive=path;out=std::move(next);return true;
}
namespace {
constexpr uint32_t override_total=16u*1024u*1024u;
constexpr uint32_t override_file=1024u*1024u;
constexpr unsigned override_count=256;
bool config_data(const std::string& path){
    if(path.rfind("config/",0)!=0)return false;
    auto low=lower(path);
    for(const char* suffix:{".json",".json5",".toml",".cfg",".conf",".properties",".yaml",".yml",".txt"})if(ends(low,suffix))return true;
    return false;
}
struct ZipHandle{unzFile f=nullptr;~ZipHandle(){if(f)unzClose(f);}};
bool regular_zip_entry(const unz_file_info64& i){
    uint32_t mode=(i.external_fa>>16)&0170000;
    return (mode==0||mode==0100000||mode==0040000)&&!(i.flag&1)&&(i.compression_method==0||i.compression_method==8);
}
bool equal_override(const PackOverride& a,const PackOverride& b){
    return a.source==b.source&&a.path==b.path&&a.size==b.size&&a.crc32==b.crc32;
}
bool make_new_directory(const std::string& p){return mkdir(p.c_str(),0700)==0;}
}
bool inspect_pack_overrides(const std::string& archive,std::vector<PackOverride>& out,uint32_t& bytes,unsigned& skipped){
    ZipHandle z;z.f=unzOpen64(archive.c_str());unz_global_info64 g{};
    if(!z.f||unzGetGlobalInfo64(z.f,&g)!=UNZ_OK||!g.number_entry||g.number_entry>16384||unzGoToFirstFile(z.f)!=UNZ_OK)return false;
    std::map<std::string,std::pair<unsigned,PackOverride>> chosen;
    std::set<std::string> seen;
    unsigned next_skipped=0;uint32_t next_bytes=0;
    for(uint64_t j=0;j<g.number_entry;++j){
        char name[256]{};unz_file_info64 info{};
        if(unzGetCurrentFileInfo64(z.f,&info,name,sizeof name,nullptr,0,nullptr,0)!=UNZ_OK||info.size_filename>=sizeof name||std::strlen(name)!=info.size_filename)return false;
        std::string source(name);
        if(!seen.insert(lower(source)).second)return false;
        size_t prefix=0;unsigned priority=0;
        if(source.rfind("client-overrides/",0)==0){prefix=17;priority=2;}
        else if(source.rfind("overrides/",0)==0){prefix=10;priority=1;}
        else if(source.rfind("server-overrides/",0)==0){prefix=17;}
        if(prefix){
            if(!regular_zip_entry(info))return false;
            std::string path=source.substr(prefix);
            bool dir=!path.empty()&&path.back()=='/';
            if(dir)path.pop_back();
            if(!path.empty()&&!relative(path))return false;
            if(!path.empty()&&!dir&&priority){
                if(!config_data(path)){++next_skipped;}
                else{
                    if(((info.external_fa>>16)&0170000)==0040000||info.uncompressed_size>override_file)return false;
                    auto key=lower(path);auto at=chosen.find(key);
                    if(at!=chosen.end()&&at->second.second.path!=path)return false;
                    if(at==chosen.end()||priority>at->second.first){
                        if(at!=chosen.end())next_bytes-=at->second.second.size;
                        if(info.uncompressed_size>override_total-next_bytes)return false;
                        next_bytes+=uint32_t(info.uncompressed_size);
                        chosen[key]={priority,{source,path,uint32_t(info.uncompressed_size),uint32_t(info.crc)}};
                        if(chosen.size()>override_count)return false;
                    }
                }
            }
        }
        if(j+1<g.number_entry&&unzGoToNextFile(z.f)!=UNZ_OK)return false;
    }
    std::vector<PackOverride> next;
    for(auto& row:chosen){
        size_t pos=row.first.find('/');
        while(pos!=row.first.npos){if(chosen.count(row.first.substr(0,pos)))return false;pos=row.first.find('/',pos+1);}
        next.push_back(std::move(row.second.second));
    }
    out.swap(next);bytes=next_bytes;skipped=next_skipped;return true;
}
bool stage_pack_overrides(const PackPlan& plan,const std::string& fresh_root,ResourceProgress& progress){
    if(plan.overrides.empty())return true;
    std::vector<PackOverride> observed;uint32_t bytes=0;unsigned skipped=0;
    if(fresh_root.empty()||fresh_root.size()>200||!inspect_pack_overrides(plan.archive,observed,bytes,skipped)||
       bytes!=plan.override_bytes||skipped!=plan.skipped_overrides||observed.size()!=plan.overrides.size()||
       !std::equal(observed.begin(),observed.end(),plan.overrides.begin(),equal_override)||progress.cancel.load())return false;
    // Root is fresh. Never recurse into an existing directory or overwrite
    // someone else's data. Only remove paths created by this invocation.
    auto stage=fresh_root+".part";
    struct stat s{};
    if(stat(fresh_root.c_str(),&s)==0||errno!=ENOENT||!make_new_directory(stage))return false;
    std::vector<std::string> dirs{stage},files;
    std::set<std::string> made{stage};
    ZipHandle z;z.f=unzOpen64(plan.archive.c_str());bool success=z.f!=nullptr;
    for(const auto& item:observed){
        if(!success||progress.cancel.load()){success=false;break;}
        size_t pos=item.path.find('/');
        while(pos!=item.path.npos){
            auto dir=stage+"/"+item.path.substr(0,pos);
            if(!made.count(dir)){if(!make_new_directory(dir)){success=false;break;}made.insert(dir);dirs.push_back(dir);}
            pos=item.path.find('/',pos+1);
        }
        if(!success)break;
        unz_file_info64 inf{};char actual[256]{};
        if(unzLocateFile(z.f,item.source.c_str(),1)!=UNZ_OK||
           unzGetCurrentFileInfo64(z.f,&inf,actual,sizeof actual,nullptr,0,nullptr,0)!=UNZ_OK||
           std::string(actual)!=item.source||inf.uncompressed_size!=item.size||inf.crc!=item.crc32||!regular_zip_entry(inf)||
           unzOpenCurrentFile(z.f)!=UNZ_OK){success=false;break;}
        auto dest=stage+"/"+item.path;
        int fd=open(dest.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
        FILE* file=fd<0?nullptr:fdopen(fd,"wb");
        if(fd>=0)files.push_back(dest);
        if(fd>=0&&!file)close(fd);
        uint32_t n=0;uint8_t buffer[4096];
        if(!file)success=false;
        while(success&&n<item.size){
            if(progress.cancel.load()){success=false;break;}
            int got=unzReadCurrentFile(z.f,buffer,std::min<uint32_t>(sizeof buffer,item.size-n));
            if(got<=0||uint32_t(got)>item.size-n||std::fwrite(buffer,1,size_t(got),file)!=size_t(got)){success=false;break;}
            n+=uint32_t(got);
        }
        char extra=0;
        if(success&&unzReadCurrentFile(z.f,&extra,1)!=0)success=false;
        if(unzCloseCurrentFile(z.f)!=UNZ_OK)success=false;
        if(file&&std::fclose(file)!=0)success=false;
        if(!success)break;
    }
    if(success&&!progress.cancel.load()&&stat(fresh_root.c_str(),&s)!=0&&errno==ENOENT&&rename(stage.c_str(),fresh_root.c_str())==0)return true;
    for(auto& file:files)unlink(file.c_str());
    for(auto it=dirs.rbegin();it!=dirs.rend();++it)rmdir(it->c_str());
    return false;
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
void download_pack_plan(const PackPlan& plan,const char* ca,const std::string& root,ResourceProgress& progress){
    bool ok=(!plan.files.empty()||!plan.overrides.empty())&&plan.files.size()<=file_cap&&root.size()<=180;
    uint32_t total=0;std::set<std::string> paths;
    std::vector<ResourceArtifact> artifacts;
    for(const auto& a:plan.files){
        if(!relative(a.path)||!paths.insert(lower(a.path)).second||!hashes(a)||!supported(a)||a.size>total_cap-total){ok=false;break;}
        total+=a.size;artifacts.push_back({a.path.c_str(),a.url.c_str(),a.sha1.c_str(),a.size,a.sha512.c_str()});
    }
    if(!ok||total!=plan.bytes){progress.error.store(ResourceError::integrity);progress.state.store(ResourceState::failed);return;}
    if(!directory(root)||!directory(root+"/mods")||!directory(root+"/resourcepacks")){
        progress.error.store(ResourceError::filesystem);progress.state.store(ResourceState::failed);return;
    }
    if(!artifacts.empty())download_verified_artifacts(progress,ca,root.c_str(),artifacts.data(),artifacts.size());
    else {progress.error.store(ResourceError::none);progress.state.store(ResourceState::complete);}
    if(progress.state.load()==ResourceState::complete&&!plan.overrides.empty()){
        progress.state.store(ResourceState::working);
        if(stage_pack_overrides(plan,root+"/inert-config-overrides",progress))progress.state.store(ResourceState::complete);
        else {progress.error.store(ResourceError::filesystem);progress.state.store(progress.cancel.load()?ResourceState::cancelled:ResourceState::failed);}
    }
}
#endif
}
