#include "mod_library.hpp"
#include "store_receipt.hpp"
#include <minizip/unzip.h>
#include <jansson.h>
#include <algorithm>
#include <cstring>
#include <cerrno>
#include <cstdint>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <set>
namespace mc {
namespace {
constexpr size_t metadata_cap=512*1024;
bool ends(const std::string& s,const char* e){size_t n=std::strlen(e);return s.size()>=n&&s.compare(s.size()-n,n,e)==0;}
bool filename_ok(const std::string& s){
    if(s.empty()||s.size()>120||s[0]=='.'||s==".."||s.find('/')!=s.npos||s.find('\\')!=s.npos)return false;
    return s.back()!=' '&&s.back()!='.'&&std::all_of(s.begin(),s.end(),[](unsigned char c){
        return c>=32&&c<=126&&c!=':'&&c!='*'&&c!='?'&&c!='<'&&c!='>'&&c!='|'&&c!=34;
    });
}
std::string display(json_t* v){
    if(!json_is_string(v)||json_string_length(v)>160)return {};
    const char* s=json_string_value(v);std::string result;
    for(size_t i=0;i<json_string_length(v);++i){unsigned char c=s[i];result+=c>=32&&c<=126?char(c):'?';}
    return result;
}
bool file_stat(const std::string& path,struct stat& st){
#ifdef __3DS__
    return stat(path.c_str(),&st)==0;
#else
    return lstat(path.c_str(),&st)==0;
#endif
}
bool package_name(const std::string& s){return filename_ok(s)&&(ends(s,".jar")||ends(s,".zip")||ends(s,".mrpack"));}
std::string lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
bool regular(const std::string& path){struct stat s{};return file_stat(path,s)&&S_ISREG(s.st_mode);}
bool absent(const std::string& path){struct stat s{};return !file_stat(path,s)&&errno==ENOENT;}
bool directory(const std::string& path,bool create=false){
    struct stat s{};if(file_stat(path,s))return S_ISDIR(s.st_mode);
    return errno==ENOENT&&create&&mkdir(path.c_str(),0700)==0;
}
bool root_ok(const std::string& root){return !root.empty()&&root.size()<=180&&root.back()!='/'&&directory(root);}
bool marker_path(const std::string& root,const std::string& file,std::string& out,bool create){
    auto folder=root+"/.voxellink-disabled";
    if(!directory(folder,create)){
        if(!create&&absent(folder)){out=folder+"/"+file;return true;}
        return false;
    }
    out=folder+"/"+file;return true;
}
bool marker_enabled(const std::string& root,const std::string& file,bool& enabled){
    std::string path;if(!marker_path(root,file,path,false))return false;
    if(absent(path)){enabled=true;return true;}
    if(!regular(path))return false;
    FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    char data[8]{};auto n=std::fread(data,1,sizeof data,f);bool ok=n==5&&!std::memcmp(data,"VPD1\n",5)&&std::feof(f);
    std::fclose(f);if(!ok)return false;enabled=false;return true;
}
void store_identity(const std::string& file,LocalPackage& p){
    const std::string prefix="modrinth-";if(file.rfind(prefix,0)!=0)return;
    const auto sep=file.find('-',prefix.size()),dot=file.rfind('.');
    if(sep==file.npos||dot==file.npos||sep>=dot)return;
    auto project=file.substr(prefix.size(),sep-prefix.size()),version=file.substr(sep+1,dot-sep-1);
    auto token=[](const std::string& s){return !s.empty()&&s.size()<=32&&std::all_of(s.begin(),s.end(),[](unsigned char c){return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z');});};
    if(token(project)&&token(version)){p.store_project=std::move(project);p.store_version=std::move(version);}
}
struct Zip {unzFile f=nullptr;~Zip(){if(f)unzClose(f);}};
struct Json {json_t* v=nullptr;~Json(){if(v)json_decref(v);}};
bool shallow(const std::string& s){
    unsigned depth=0;bool str=false,esc=false;
    for(char c:s){
        if(str){if(esc)esc=false;else if(c=='\\')esc=true;else if(c=='"')str=false;continue;}
        if(c=='"')str=true;else if(c=='{'||c=='['){if(++depth>24)return false;}else if(c=='}'||c==']'){if(!depth)return false;--depth;}
    }
    return !str&&!depth;
}
bool read_metadata(unzFile f,const char* entry,std::string& out){
    if(unzLocateFile(f,entry,1)!=UNZ_OK)return false;
    unz_file_info64 i{};char actual[256]{};
    if(unzGetCurrentFileInfo64(f,&i,actual,sizeof actual,nullptr,0,nullptr,0)!=UNZ_OK||i.size_filename>=sizeof actual||
       std::string(actual)!=entry||i.uncompressed_size>metadata_cap||!i.uncompressed_size||(i.flag&1)||
       (i.compression_method!=0&&i.compression_method!=8))return false;
    if(unzOpenCurrentFile(f)!=UNZ_OK)return false;
    std::string text(size_t(i.uncompressed_size),'\0');size_t pos=0;bool ok=true;
    while(pos<text.size()){
        int n=unzReadCurrentFile(f,&text[pos],unsigned(std::min<size_t>(8192,text.size()-pos)));
        if(n<=0||size_t(n)>text.size()-pos){ok=false;break;}pos+=size_t(n);
    }
    char extra=0;
    if(ok&&unzReadCurrentFile(f,&extra,1)!=0)ok=false;
    if(unzCloseCurrentFile(f)!=UNZ_OK)ok=false;
    if(!ok||pos!=text.size())return false;
    out.swap(text);return true;
}
bool parse_json(const std::string& s,Json& d){
    if(!shallow(s))return false;
    json_error_t e{};d.v=json_loadb(s.data(),s.size(),JSON_REJECT_DUPLICATES,&e);return json_is_object(d.v);
}
std::string requirement(json_t* v){
    if(json_is_string(v))return display(v);
    if(json_is_array(v))return "Multiple ranges";
    if(json_is_object(v))return "Version range";
    return {};
}
bool parse_index(const std::string& text,LocalPackage& p){
    Json d;if(!parse_json(text,d))return false;
    auto* root=d.v;auto* dep=json_object_get(root,"dependencies");auto* files=json_object_get(root,"files");
    if(!json_is_integer(json_object_get(root,"formatVersion"))||json_integer_value(json_object_get(root,"formatVersion"))!=1||
       display(json_object_get(root,"game"))!="minecraft"||!json_is_object(dep)||!json_is_array(files)||json_array_size(files)>4096)return false;
    p.name=display(json_object_get(root,"name"));p.version=display(json_object_get(root,"versionId"));p.game=display(json_object_get(dep,"minecraft"));
    if(p.name.empty()||p.version.empty()||p.game.empty())return false;
    for(const char* key:{"fabric-loader","quilt-loader","forge","neoforge"}){
        auto v=display(json_object_get(dep,key));if(v.empty())continue;
        if(!p.loader.empty())return false;
        p.loader=std::string(key)+" "+v;
    }
    p.files=unsigned(json_array_size(files));p.kind=PackageKind::modrinth;return true;
}
bool parse_curse(const std::string& text,LocalPackage& p){
    Json d;if(!parse_json(text,d))return false;
    auto* root=d.v;auto* mc=json_object_get(root,"minecraft");auto* files=json_object_get(root,"files");
    if(display(json_object_get(root,"manifestType"))!="minecraftModpack"||!json_is_integer(json_object_get(root,"manifestVersion"))||
       json_integer_value(json_object_get(root,"manifestVersion"))!=1||!json_is_object(mc)||!json_is_array(files)||json_array_size(files)>4096)return false;
    p.name=display(json_object_get(root,"name"));p.version=display(json_object_get(root,"version"));p.game=display(json_object_get(mc,"version"));
    if(p.name.empty()||p.game.empty())return false;
    auto* loaders=json_object_get(mc,"modLoaders");
    if(json_is_array(loaders)&&json_array_size(loaders)<=16){
        for(size_t i=0;i<json_array_size(loaders);++i){auto* l=json_array_get(loaders,i);if(json_is_true(json_object_get(l,"primary"))||p.loader.empty())p.loader=display(json_object_get(l,"id"));}
    }
    p.files=unsigned(json_array_size(files));p.kind=PackageKind::curseforge;return true;
}
bool parse_fabric(const std::string& text,LocalPackage& p,bool quilt){
    Json d;if(!parse_json(text,d))return false;
    auto* root=quilt?json_object_get(d.v,"quilt_loader"):d.v;
    if(!json_is_object(root))return false;
    auto id=display(json_object_get(root,"id"));
    if(id.empty())return false;
    p.name=display(json_object_get(quilt?json_object_get(root,"metadata"):root,"name"));if(p.name.empty())p.name=id;
    p.version=display(json_object_get(root,"version"));
    if(!quilt)p.game=requirement(json_object_get(json_object_get(root,"depends"),"minecraft"));
    p.loader=quilt?"Quilt":"Fabric";p.kind=quilt?PackageKind::quilt:PackageKind::fabric;return true;
}
}
std::string instance_package_path(unsigned n){return n<4?"sdmc:/voxellink-mods-"+std::to_string(n):std::string{};}
LocalPackage inspect_package(const std::string& path,const std::string& filename){
    LocalPackage p;p.filename=filename;p.name=filename;store_identity(filename,p);
    struct stat st{};
    if(!filename_ok(filename)||!file_stat(path,st)||!S_ISREG(st.st_mode)||st.st_size<22||uint64_t(st.st_size)>512ull*1024*1024)return p;
    Zip z;z.f=unzOpen64(path.c_str());if(!z.f)return p;
    unz_global_info64 g{};if(unzGetGlobalInfo64(z.f,&g)!=UNZ_OK||!g.number_entry||g.number_entry>(ends(filename,".jar")?native_mod_directory_cap:16384))return p;
    std::string text;
    if(ends(filename,".mrpack")){
        if(read_metadata(z.f,"modrinth.index.json",text))p.valid=parse_index(text,p);
    }else if(ends(filename,".jar")){
        if(read_metadata(z.f,"fabric.mod.json",text))p.valid=parse_fabric(text,p,false);
        else if(read_metadata(z.f,"quilt.mod.json",text))p.valid=parse_fabric(text,p,true);
        else if(read_metadata(z.f,"META-INF/neoforge.mods.toml",text)){p.kind=PackageKind::neoforge;p.loader="NeoForge";p.valid=!text.empty();}
        else if(read_metadata(z.f,"META-INF/mods.toml",text)){p.kind=PackageKind::forge;p.loader="Forge";p.valid=!text.empty();}
    }else if(ends(filename,".zip")){
        if(read_metadata(z.f,"manifest.json",text))p.valid=parse_curse(text,p);
        else if(read_metadata(z.f,"pack.mcmeta",text)){
            Json d;p.valid=parse_json(text,d)&&json_is_object(json_object_get(d.v,"pack"));
            if(p.valid){p.kind=PackageKind::resource;p.resource_format=parse_resource_pack_format(text,{104,0});}
        }
    }
    if(!p.valid){p.kind=PackageKind::unknown;p.name=filename;p.game.clear();p.loader.clear();p.version.clear();p.files=0;}
    return p;
}
bool read_modrinth_index(const std::string& archive,std::string& out){
    struct stat st{};
    if(!file_stat(archive,st)||!S_ISREG(st.st_mode)||st.st_size<22||uint64_t(st.st_size)>512ull*1024*1024)return false;
    Zip z;z.f=unzOpen64(archive.c_str());if(!z.f)return false;
    unz_global_info64 g{};if(unzGetGlobalInfo64(z.f,&g)!=UNZ_OK||!g.number_entry||g.number_entry>16384)return false;
    return read_metadata(z.f,"modrinth.index.json",out);
}
bool scan_packages(const std::string& root,std::vector<LocalPackage>& out,bool create_root,bool verify_store_receipts){
    if(root.empty()||root.size()>200)return false;
    struct stat st{};
    if(!file_stat(root,st)){
        if(errno!=ENOENT||!create_root||mkdir(root.c_str(),0700)!=0)return false;
    }else if(!S_ISDIR(st.st_mode))return false;
    DIR* dir=opendir(root.c_str());if(!dir)return false;
    std::vector<std::string> names;std::set<std::string> folded;
    unsigned entries=0;bool ok=true;
    for(;;){
        errno=0;auto* ent=readdir(dir);if(!ent){ok=errno==0;break;}
        if(++entries>512){ok=false;break;}
        std::string n=ent->d_name;
        if(package_name(n)){
            if(!folded.insert(lower(n)).second){ok=false;break;}
            if(names.size()>=local_package_cap){ok=false;break;}
            names.push_back(n);
        }
    }
    closedir(dir);if(!ok)return false;
    std::sort(names.begin(),names.end());
    std::vector<LocalPackage> next;for(const auto& n:names){
        auto item=inspect_package(root+"/"+n,n);
        if(!marker_enabled(root,n,item.enabled))return false;
        if(!item.store_project.empty()&&item.valid){StoreVerifiedReceipt receipt;item.store_receipt_present=read_store_receipt(root,n,receipt);
            if(item.store_receipt_present&&verify_store_receipts)item.store_identity_verified=verify_store_receipt(root,n,receipt);}
        next.push_back(std::move(item));
    }
    out.swap(next);return true;
}
bool local_package_enabled(const std::string& root,const std::string& filename,bool& enabled){
    enabled=false;return root_ok(root)&&package_name(filename)&&regular(root+"/"+filename)&&marker_enabled(root,filename,enabled);
}
bool set_package_enabled(const std::string& root,const std::string& filename,bool enabled){
    if(!root_ok(root)||!package_name(filename)||!regular(root+"/"+filename))return false;
    bool prior;if(!marker_enabled(root,filename,prior))return false;
    if(prior==enabled)return true;
    std::string marker;if(!marker_path(root,filename,marker,!enabled))return false;
    if(enabled)return unlink(marker.c_str())==0;
    int fd=open(marker.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;
    bool ok=write(fd,"VPD1\n",5)==5;if(close(fd)!=0)ok=false;
    if(!ok)unlink(marker.c_str());
    return ok;
}
namespace {
bool retired_mapping(const std::string& path,std::string& original,bool& known){
    known=false;original.clear();
    auto side=path+".vpr";
    if(absent(side))return true;
    if(!regular(side))return false;
    FILE* f=std::fopen(side.c_str(),"rb");if(!f)return false;
    char data[160]{};auto n=std::fread(data,1,sizeof data,f);bool ok=std::feof(f)&&!std::ferror(f);
    std::fclose(f);
    if(!ok||n<7||std::memcmp(data,"VPR1\n",5)||data[n-1]!=10)return false;
    auto name=std::string(data+5,n-6);if(!package_name(name))return false;
    original=std::move(name);known=true;return true;
}
bool write_retired_mapping(const std::string& path,const std::string& original){
    auto side=path+".vpr",text="VPR1\n"+original+"\n";
    int fd=open(side.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;
    bool ok=write(fd,text.data(),text.size())==int(text.size());if(close(fd)!=0)ok=false;
    if(!ok)unlink(side.c_str());
    return ok;
}
}
bool list_retired_packages(const std::string& root,std::vector<LocalRetiredPackage>& out){
    if(!root_ok(root))return false;
    auto folder=root+"/.voxellink-retired";
    if(absent(folder)){out.clear();return true;}
    if(!directory(folder))return false;
    DIR* dir=opendir(folder.c_str());if(!dir)return false;
    std::vector<LocalRetiredPackage> next;std::set<std::string> seen;unsigned entries=0;bool ok=true;
    for(;;){
        errno=0;auto* ent=readdir(dir);if(!ent){ok=errno==0;break;}if(++entries>512){ok=false;break;}
        std::string name=ent->d_name;if(!package_name(name))continue;
        if(next.size()>=local_package_cap||!seen.insert(lower(name)).second){ok=false;break;}
        auto path=folder+"/"+name;struct stat st{};if(!file_stat(path,st)||!S_ISREG(st.st_mode)||st.st_size<=0||uint64_t(st.st_size)>512ull*1024*1024){ok=false;break;}
        LocalRetiredPackage row;row.retired_name=name;row.bytes=uint64_t(st.st_size);
        if(!retired_mapping(path,row.original_name,row.original_known)){ok=false;break;}
        // Old retired archives without a verified sidecar retain their name,
        // but no original-name reconstruction or hidden inference is made.
        if(!row.original_known)row.original_name=row.retired_name;
        next.push_back(std::move(row));
    }
    closedir(dir);if(!ok)return false;
    std::sort(next.begin(),next.end(),[](const auto& a,const auto& b){return a.retired_name<b.retired_name;});out.swap(next);return true;
}
bool retire_package(const std::string& root,const std::string& filename,std::string& retired_name){
    if(!root_ok(root)||!package_name(filename)||!regular(root+"/"+filename))return false;
    auto folder=root+"/.voxellink-retired";if(!directory(folder,true))return false;
    // No implicit deletion of linked .files dependency directories.
    std::string name=filename;
    for(unsigned i=0;i<64;++i){
        if(i)name=std::to_string(i)+"-"+filename;
        if(!filename_ok(name))return false;
        auto dest=folder+"/"+name;
        if(absent(dest)&&absent(dest+".vpr")){
            if(!write_retired_mapping(dest,filename))return false;
            if(rename((root+"/"+filename).c_str(),dest.c_str())!=0){unlink((dest+".vpr").c_str());return false;}
            retired_name=std::move(name);return true;
        }
    }
    return false;
}
bool restore_retired_package(const std::string& root,const std::string& retired_name,const std::string& filename){
    if(!root_ok(root)||!package_name(retired_name)||!package_name(filename)||!directory(root+"/.voxellink-retired"))return false;
    if(retired_name!=filename){
        const auto sep=retired_name.find('-');if(sep==retired_name.npos||retired_name.substr(sep+1)!=filename)return false;
        auto number=retired_name.substr(0,sep);if(number.empty()||number.size()>2||!std::all_of(number.begin(),number.end(),[](char c){return c>='0'&&c<='9';}))return false;
    }
    auto src=root+"/.voxellink-retired/"+retired_name,dst=root+"/"+filename;
    std::string original;bool known;
    if(!retired_mapping(src,original,known)||(known&&original!=filename))return false;
    if(!regular(src)||!absent(dst)||rename(src.c_str(),dst.c_str())!=0)return false;
    if(known)unlink((src+".vpr").c_str());
    return true;
}
bool purge_retired_package(const std::string& root,const std::string& retired_name){
    if(!root_ok(root)||!package_name(retired_name)||!directory(root+"/.voxellink-retired"))return false;
    auto path=root+"/.voxellink-retired/"+retired_name;
    if(!regular(path))return false;
    std::string original;bool known;if(!retired_mapping(path,original,known))return false;
    if(unlink(path.c_str())!=0)return false;
    if(known)unlink((path+".vpr").c_str());
    return true;
}

}
