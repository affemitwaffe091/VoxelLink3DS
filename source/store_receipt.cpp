#include "store_receipt.hpp"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <algorithm>
#include <sstream>
namespace mc {
namespace {
bool token(const std::string& s){return !s.empty()&&s.size()<=32&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');});}
bool hex(const std::string& s,size_t count){return s.size()==count&&std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});}
bool stat_path(const std::string& p,struct stat& s){
#ifdef __3DS__
    return stat(p.c_str(),&s)==0;
#else
    return lstat(p.c_str(),&s)==0;
#endif
}
bool directory(const std::string& p){struct stat s{};return stat_path(p,s)&&S_ISDIR(s.st_mode);}
bool absent(const std::string& p){struct stat s{};return !stat_path(p,s)&&errno==ENOENT;}
bool root_ok(const std::string& root){return !root.empty()&&root.size()<=180&&root.back()!='/'&&directory(root);}
std::string suffix(const std::string& name){auto pos=name.rfind('.');if(pos==name.npos)return {};auto e=name.substr(pos);return e==".jar"||e==".zip"||e==".mrpack"?e:std::string{};}
bool name_ok(const std::string& file){const std::string prefix="modrinth-";if(file.rfind(prefix,0)!=0||file.size()>90||suffix(file).empty())return false;
    auto dash=file.find('-',prefix.size()),dot=file.rfind('.');return dash!=file.npos&&dash<dot&&token(file.substr(prefix.size(),dash-prefix.size()))&&token(file.substr(dash+1,dot-dash-1));}
std::string receipt_path(const std::string& root,const std::string& file){if(!root_ok(root)||!name_ok(file))return {};auto folder=root+"/.voxellink-store-receipts";return directory(folder)?folder+"/"+file+".vsr":std::string{};}
bool same(const StoreVerifiedReceipt& r,const StoreFile& f){return r.project==f.project&&r.version==f.version&&r.sha1==f.sha1&&r.sha512==f.sha512&&r.bytes==f.size;}
}
namespace {
bool parse_receipt(const std::string& path,const std::string& filename,StoreVerifiedReceipt& out){
    if(path.empty())return false;
    struct stat st{};
    if(!stat_path(path,st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>16*1024)return false;
    std::ifstream in(path,std::ios::binary);if(!in)return false;std::string magic,loader;StoreVerifiedReceipt next;
    if(!(in>>magic>>next.project>>next.version>>next.game>>loader>>next.bytes>>next.sha1>>next.sha512>>next.filename)||(magic!="VSR1"&&magic!="VSR2"))return false;
    if(magic=="VSR2"){
        std::string deps;unsigned count;if(!(in>>deps>>count)||deps!="DEPS"||count>128)return false;
        for(unsigned i=0;i<count;++i){unsigned kind,has_file;StoreDependency d;if(!(in>>kind>>d.project>>d.version>>has_file)||kind>unsigned(StoreDependencyKind::embedded)||has_file>1)return false;
            if(d.project=="-")d.project.clear();else if(!token(d.project))return false;
            if(d.version=="-")d.version.clear();else if(!token(d.version))return false;
            if(has_file)d.file="file-only-reference";
            if(d.project.empty()&&d.version.empty()&&d.file.empty())return false;
            d.kind=StoreDependencyKind(kind);next.dependencies.push_back(std::move(d));}
        next.dependencies_known=true;
    }
    std::string trailing;if(in>>trailing)return false;
    next.loader=loader=="-"?std::string{}:loader;
    if(!token(next.project)||!token(next.version)||!valid_store_filter({next.game,next.loader})||!next.bytes||next.bytes>store_archive_cap(suffix(filename)==".jar"?StoreKind::mod:StoreKind::resourcepack)||!hex(next.sha1,40)||!hex(next.sha512,128)||next.filename!=filename||filename!="modrinth-"+next.project+"-"+next.version+suffix(filename))return false;
    out=std::move(next);return true;
}
}
bool read_store_receipt(const std::string& root,const std::string& filename,StoreVerifiedReceipt& out){return parse_receipt(receipt_path(root,filename),filename,out);}

bool verify_store_receipt(const std::string& root,const std::string& filename,StoreVerifiedReceipt& out){
    StoreVerifiedReceipt next;if(!read_store_receipt(root,filename,next))return false;
    ResourceArtifact artifact{filename.c_str(),nullptr,next.sha1.c_str(),next.bytes,next.sha512.c_str()};
    if(!verify_resource_file(root+"/"+filename,artifact))return false;
    out=std::move(next);return true;
}
bool record_store_receipt(const std::string& root,const StoreFile& file,StoreKind kind){
    auto name=store_destination_name(file,kind);if(!root_ok(root)||!name_ok(name)||!valid_store_filter({file.game,file.loader}))return false;
    ResourceArtifact artifact{name.c_str(),file.url.c_str(),file.sha1.c_str(),file.size,file.sha512.c_str()};if(!verify_resource_file(root+"/"+name,artifact))return false;
    auto folder=root+"/.voxellink-store-receipts";if(!directory(folder)&&(!absent(folder)||mkdir(folder.c_str(),0700)!=0))return false;
    auto dest=receipt_path(root,name);if(dest.empty())return false;
    StoreVerifiedReceipt prior;if(!absent(dest))return read_store_receipt(root,name,prior)&&same(prior,file);
    if(file.dependencies.size()>128)return false;
    std::ostringstream text;text<<"VSR2\n"<<file.project<<' '<<file.version<<' '<<file.game<<' '<<(file.loader.empty()?"-":file.loader)<<' '<<file.size<<' '<<file.sha1<<' '<<file.sha512<<' '<<name<<'\n'<<"DEPS "<<file.dependencies.size()<<'\n';
    for(auto& d:file.dependencies){if(unsigned(d.kind)>unsigned(StoreDependencyKind::embedded)||(!d.project.empty()&&!token(d.project))||(!d.version.empty()&&!token(d.version))||(d.project.empty()&&d.version.empty()&&d.file.empty()))return false;
        text<<unsigned(d.kind)<<' '<<(d.project.empty()?"-":d.project)<<' '<<(d.version.empty()?"-":d.version)<<' '<<!d.file.empty()<<'\n';}
    auto content=text.str();
    auto stage=dest+".part";
    if(!absent(stage)){
        struct stat st{};if(!stat_path(stage,st)||!S_ISREG(st.st_mode))return false;
        // A complete interrupted sidecar can be promoted only after the actual
        // package has passed both exact hashes above. Torn stages are retained,
        // never overwritten or recursively deleted, during explicit acquisition.
        if(parse_receipt(stage,name,prior)&&same(prior,file)){
            if(!absent(dest)||rename(stage.c_str(),dest.c_str())!=0)return false;
            return read_store_receipt(root,name,prior)&&same(prior,file);
        }
        bool retained=false;for(unsigned i=1;i<=8;++i){auto backup=stage+".retained-"+std::to_string(i);if(absent(backup)){if(rename(stage.c_str(),backup.c_str())!=0)return false;retained=true;break;}}
        if(!retained)return false;
    }
    int fd=open(stage.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(stage.c_str());return false;}
    bool ok=std::fwrite(content.data(),1,content.size(),f)==content.size()&&std::fflush(f)==0;if(std::fclose(f)!=0)ok=false;
    if(!ok||!absent(dest)||rename(stage.c_str(),dest.c_str())!=0){unlink(stage.c_str());return false;}
    return read_store_receipt(root,name,prior)&&same(prior,file);
}
}
