#include "launcher_updates.hpp"
#include <jansson.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
#include "auth_trust.hpp"
#include <curl/curl.h>
#endif
#ifdef __3DS__
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#endif
namespace mc {
namespace {
constexpr uint64_t title=0x000400000a3e7d00ULL;
constexpr size_t package_cap=32*1024*1024,metadata_cap=512*1024;
constexpr std::string_view release_origin="https://github.com/affemitwaffe091/VoxelLink3DS/releases/download/";
bool safe_name(std::string_view name){
    return name.size()>4&&name.size()<=100&&name.substr(name.size()-4)==".cia"&&name.front()!='.'&&name.find("..")==name.npos&&
      name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")==name.npos;
}
bool hash_string(std::string_view hash){return hash.size()==64&&hash.find_first_not_of("0123456789abcdef")==hash.npos;}
bool parse_revision(std::string_view tag,uint32_t& revision){
    revision=0;if(tag.size()<2||tag.size()>10||tag.front()!='v')return false;
    for(char c:tag.substr(1)){if(c<'0'||c>'9'||revision>(UINT32_MAX-unsigned(c-'0'))/10)return false;revision=revision*10+unsigned(c-'0');}
    return revision>0&&revision<=65535;
}
bool get_string(json_t* object,const char* key,size_t cap,std::string& value){
    auto* v=json_object_get(object,key);
    if(!json_is_string(v)||json_string_length(v)>cap)return false;
    value.assign(json_string_value(v),json_string_length(v));return !value.empty()&&value.find('\0')==value.npos;
}
bool release_valid(const AppUpdateRelease& r){
    uint32_t actual=0;
    return parse_revision(r.tag,actual)&&actual==r.revision&&safe_name(r.filename)&&hash_string(r.sha256)&&r.size>=0x2020&&r.size<=package_cap&&
      r.url==std::string(release_origin)+r.tag+"/"+r.filename;
}
struct Sha {
#ifdef __3DS__
    mbedtls_sha256_context ctx;
    Sha(){mbedtls_sha256_init(&ctx);}
    ~Sha(){mbedtls_sha256_free(&ctx);}
    bool start(){return mbedtls_sha256_starts_ret(&ctx,0)==0;}
    bool add(const void* p,size_t n){return mbedtls_sha256_update_ret(&ctx,static_cast<const unsigned char*>(p),n)==0;}
    bool end(uint8_t* result){return mbedtls_sha256_finish_ret(&ctx,result)==0;}
#else
    EVP_MD_CTX* ctx=EVP_MD_CTX_new();
    ~Sha(){EVP_MD_CTX_free(ctx);}
    bool start(){return ctx&&EVP_DigestInit_ex(ctx,EVP_sha256(),nullptr);}
    bool add(const void* p,size_t n){return EVP_DigestUpdate(ctx,p,n);}
    bool end(uint8_t* result){unsigned n=0;return EVP_DigestFinal_ex(ctx,result,&n)&&n==32;}
#endif
};
bool read_at(std::ifstream& in,uint64_t at,void* data,size_t n){
    in.clear();in.seekg(std::streamoff(at));
    return bool(in.read(static_cast<char*>(data),std::streamsize(n)));
}
bool digest_range(std::ifstream& in,uint64_t at,uint64_t size,std::array<uint8_t,32>& result){
    Sha h;if(!h.start())return false;
    std::array<char,8192> bytes{};
    while(size){
        const auto n=size_t(std::min<uint64_t>(size,bytes.size()));
        if(!read_at(in,at,bytes.data(),n)||!h.add(bytes.data(),n))return false;
        size-=n;at+=n;
    }
    return h.end(result.data());
}
bool equal_hex(const std::array<uint8_t,32>& digest,std::string_view expected){
    constexpr char hex[]="0123456789abcdef";
    if(!hash_string(expected))return false;
    for(unsigned i=0;i<32;++i)if(hex[digest[i]>>4]!=expected[2*i]||hex[digest[i]&15]!=expected[2*i+1])return false;
    return true;
}
uint64_t number(const uint8_t* p,unsigned length,bool little){
    uint64_t v=0;for(unsigned i=0;i<length;++i)v=(v<<8)|p[little?length-i-1:i];return v;
}
uint64_t align64(uint64_t n){return (n+63)&~uint64_t(63);}
bool verify_cia(std::ifstream& in,uint64_t size,uint32_t revision){
    std::array<uint8_t,32> header{};
    if(!read_at(in,0,header.data(),header.size())||number(header.data(),4,true)!=0x2020||
      number(header.data()+4,4,true)!=0)return false;
    const auto cert=number(header.data()+8,4,true),ticket=number(header.data()+12,4,true),tmd=number(header.data()+16,4,true),content=number(header.data()+24,8,true);
    if(!cert||!ticket||!tmd||!content||content>size)return false;
    const auto at=align64(0x2020)+align64(cert)+align64(ticket),ct=at+align64(tmd);
    if(at>size||tmd>size-at||ct>size||content>size-ct||content<0x600)return false;
    std::array<uint8_t,4> sig{};if(!read_at(in,at,sig.data(),4))return false;
    uint32_t algorithm=uint32_t(number(sig.data(),4,false));unsigned offset=0;
    switch(algorithm){case 0x10000:case 0x10003:offset=0x240;break;case 0x10001:case 0x10004:offset=0x140;break;case 0x10002:case 0x10005:offset=0x80;break;default:return false;}
    if(uint64_t(offset)+0x9c4+48!=tmd)return false;
    const auto body=at+offset;
    std::array<uint8_t,0xa0> tmd_head{};
    if(!read_at(in,body,tmd_head.data(),tmd_head.size())||number(tmd_head.data()+0x4c,8,false)!=title||number(tmd_head.data()+0x9e,2,false)!=1)return false;
    std::array<uint8_t,48> record{};
    if(!read_at(in,body+0x9c4,record.data(),record.size())||number(record.data(),4,false)!=2||number(record.data()+8,8,false)!=content)return false;
    std::array<uint8_t,32> digest{};
    if(!digest_range(in,ct,content,digest)||memcmp(digest.data(),record.data()+16,32))return false;
    std::array<uint8_t,0x600> ncch{};
    if(!read_at(in,ct,ncch.data(),ncch.size())||memcmp(ncch.data()+0x100,"NCCH",4)||
      number(ncch.data()+0x118,8,true)!=title||number(ncch.data()+0x400,8,true)!=title||
      number(ncch.data()+0x180,4,true)!=1024||number(ncch.data()+0x20e,2,true)!=revision||(ncch[0x40d]&15)!=2||(ncch[0x40c]&3)!=3||ncch[0x40f]!=0x30)return false;
    return digest_range(in,ct+0x200,1024,digest)&&!memcmp(digest.data(),ncch.data()+0x160,32);
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
struct Response{std::string text,location;FILE* file=nullptr;uint32_t written=0,limit=0;ResourceProgress& progress;bool failed=false;};
size_t accept(char* data,size_t n,size_t count,void* context){
    auto& r=*static_cast<Response*>(context);
    if(!n||count>SIZE_MAX/n||r.progress.cancel.load())return 0;
    auto size=n*count;if(size>r.limit-r.written){r.failed=true;return 0;}
    if(r.file){if(fwrite(data,1,size,r.file)!=size){r.failed=true;return 0;}}
    else r.text.append(data,size);
    r.written+=uint32_t(size);r.progress.bytes=r.written;return size;
}
size_t capture_header(char* data,size_t n,size_t count,void* context){
    if(!n||count>SIZE_MAX/n)return 0;
    auto size=n*count;
    auto& r=*static_cast<Response*>(context);
    if(size>=5&&!strncasecmp(data,"HTTP/",5))r.location.clear();
    if(size>10&&!strncasecmp(data,"Location: ",10)){
        if(size>4096)return 0;
        r.location.assign(data+10,size-10);
        while(!r.location.empty()&&(r.location.back()=='\r'||r.location.back()=='\n'))r.location.pop_back();
    }
    return size;
}
int cancel_transfer(void* context,curl_off_t,curl_off_t,curl_off_t,curl_off_t){return static_cast<Response*>(context)->progress.cancel.load()?1:0;}
bool request(const char* url,const char* ca,Response& response,long& status){
    CURL* curl=curl_easy_init();bool ok=curl;
#define OPT(key,value) if(ok)ok=curl_easy_setopt(curl,key,value)==CURLE_OK
    OPT(CURLOPT_URL,url);OPT(CURLOPT_USERAGENT,"VoxelLink3DS");
    OPT(CURLOPT_PROTOCOLS_STR,"https");OPT(CURLOPT_PROXY,"");OPT(CURLOPT_FOLLOWLOCATION,0L);
    OPT(CURLOPT_SSL_VERIFYPEER,1L);OPT(CURLOPT_SSL_VERIFYHOST,2L);OPT(CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
    OPT(CURLOPT_CAINFO,ca);OPT(CURLOPT_NOSIGNAL,1L);OPT(CURLOPT_CONNECTTIMEOUT_MS,15000L);OPT(CURLOPT_TIMEOUT_MS,180000L);
    OPT(CURLOPT_WRITEFUNCTION,accept);OPT(CURLOPT_WRITEDATA,&response);
    OPT(CURLOPT_HEADERFUNCTION,capture_header);OPT(CURLOPT_HEADERDATA,&response);
    OPT(CURLOPT_NOPROGRESS,0L);OPT(CURLOPT_XFERINFOFUNCTION,cancel_transfer);OPT(CURLOPT_XFERINFODATA,&response);
#undef OPT
    bool result=ok&&curl_easy_perform(curl)==CURLE_OK&&curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status)==CURLE_OK&&!response.failed;
    if(curl)curl_easy_cleanup(curl);
    return result;
}
bool asset_redirect(std::string_view url){
    for(auto prefix:{"https://release-assets.githubusercontent.com/","https://objects.githubusercontent.com/"}){
        if(url.rfind(prefix,0)==0&&url.size()<=4096&&url.find_first_of("\r\n") == url.npos)return true;
    }
    return false;
}
#endif
}
bool parse_app_update_release(std::string_view body,AppUpdateRelease& out){
    if(body.empty()||body.size()>metadata_cap)return false;
    json_t* object=json_loadb(body.data(),body.size(),JSON_REJECT_DUPLICATES,nullptr);
    if(!object)return false;
    AppUpdateRelease candidate;
    bool ok=json_is_false(json_object_get(object,"draft"))&&json_is_false(json_object_get(object,"prerelease"))&&
        get_string(object,"tag_name",10,candidate.tag)&&parse_revision(candidate.tag,candidate.revision);
    auto* assets=json_object_get(object,"assets");
    unsigned matches=0;const auto count=json_array_size(assets);
    if(count>256)ok=false;
    for(size_t i=0;ok&&i<count;++i){
        auto* e=json_array_get(assets,i);std::string name,digest,url,state;
        if(!get_string(e,"name",100,name)||!safe_name(name))continue;
        if(++matches>1){ok=false;break;}
        auto* size=json_object_get(e,"size");
        if(!json_is_integer(size)||json_integer_value(size)<=0||uint64_t(json_integer_value(size))>package_cap||
           !get_string(e,"state",16,state)||state!="uploaded"||!get_string(e,"digest",71,digest)||digest.rfind("sha256:",0)!=0||
           !get_string(e,"browser_download_url",512,url)){ok=false;break;}
        candidate.filename=std::move(name);candidate.sha256=digest.substr(7);candidate.url=std::move(url);candidate.size=uint32_t(json_integer_value(size));
    }
    json_decref(object);
    if(!ok||matches!=1||!release_valid(candidate))return false;
    out=std::move(candidate);return true;
}
bool verify_app_update_package(const std::string& path,const AppUpdateRelease& release){
    if(!release_valid(release))return false;
    struct stat s{};
#ifdef __3DS__
    if(stat(path.c_str(),&s)!=0)
#else
    if(lstat(path.c_str(),&s)!=0)
#endif
        return false;
    if(!S_ISREG(s.st_mode)||s.st_size!=release.size)return false;
    std::ifstream in(path,std::ios::binary);
    std::array<uint8_t,32> digest{};
    return in&&digest_range(in,0,release.size,digest)&&equal_hex(digest,release.sha256)&&verify_cia(in,release.size,release.revision);
}
namespace {
std::string update_filename(const AppUpdateRelease& r){return r.tag+"-"+r.filename;}
std::string receipt_text(const AppUpdateRelease& r){return "VUA1\n"+r.tag+"\n"+r.filename+"\n"+r.url+"\n"+r.sha256+"\n"+std::to_string(r.revision)+" "+std::to_string(r.size)+"\nEND\n";}
bool read_update_receipt(const std::string& path,AppUpdateRelease& out){
    struct stat s{};
#ifdef __3DS__
    if(stat(path.c_str(),&s)!=0)
#else
    if(lstat(path.c_str(),&s)!=0)
#endif
        return false;
    if(!S_ISREG(s.st_mode)||s.st_size<=0||s.st_size>1024)return false;
    std::ifstream in(path);std::string magic,end;
    AppUpdateRelease next;
    if(!(in>>magic>>next.tag>>next.filename>>next.url>>next.sha256>>next.revision>>next.size>>end)||magic!="VUA1"||end!="END"||in>>magic||!release_valid(next))return false;
    out=std::move(next);return true;
}
}
bool record_staged_app_update(const std::string& root,const AppUpdateRelease& release){
    if(!release_valid(release)||root.empty()||root.size()>180||root.back()=='/')return false;
    auto package=root+"/"+update_filename(release),path=package+".vua",stage=path+".part";
    if(!verify_app_update_package(package,release))return false;
    struct stat s{};
    if(stat(path.c_str(),&s)==0){AppUpdateRelease existing;return read_update_receipt(path,existing)&&receipt_text(existing)==receipt_text(release);}
    if(errno!=ENOENT)return false;
    const auto text=receipt_text(release);
    if(stat(stage.c_str(),&s)==0){
        if(!S_ISREG(s.st_mode))return false;
        AppUpdateRelease pending;
        if(read_update_receipt(stage,pending)&&receipt_text(pending)==text)
            return stat(path.c_str(),&s)!=0&&errno==ENOENT&&rename(stage.c_str(),path.c_str())==0;
        // Explicit re-stage retains a torn prior receipt for diagnosis rather
        // than trusting it or overwriting an unrelated existing file.
        bool retained=false;
        for(unsigned n=1;n<=8;++n){auto backup=stage+".retained-"+std::to_string(n);
            if(stat(backup.c_str(),&s)!=0&&errno==ENOENT&&rename(stage.c_str(),backup.c_str())==0){retained=true;break;}}
        if(!retained)return false;
    }else if(errno!=ENOENT)return false;
    // Never overwrite unknown receipts or partially written files. An update
    // remains manually usable if receipt persistence fails, but has no trusted
    // local history entry until explicit retry succeeds.
    int fd=open(stage.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(stage.c_str());return false;}
    bool ok=fwrite(text.data(),1,text.size(),f)==text.size()&&fflush(f)==0;if(fclose(f)!=0)ok=false;
    AppUpdateRelease readback;
    if(ok)ok=read_update_receipt(stage,readback)&&receipt_text(readback)==text&&stat(path.c_str(),&s)!=0&&errno==ENOENT&&rename(stage.c_str(),path.c_str())==0;
    if(!ok)unlink(stage.c_str());
    return ok;
}
std::vector<AppUpdateHistory> list_staged_app_updates(const std::string& root){
    std::vector<AppUpdateHistory> history;DIR* d=opendir(root.c_str());if(!d)return history;
    for(unsigned n=0;n<128&&history.size()<8;++n){auto* e=readdir(d);if(!e)break;std::string name=e->d_name;
        if(name.size()<=4||name.substr(name.size()-4)!=".vua")continue;
        AppUpdateRelease release;if(!read_update_receipt(root+"/"+name,release)||name!=update_filename(release)+".vua")continue;
        auto path=root+"/"+update_filename(release);
        if(verify_app_update_package(path,release))history.push_back({std::move(release),std::move(path)});
    }
    closedir(d);std::sort(history.begin(),history.end(),[](const auto& a,const auto& b){return a.release.revision>b.release.revision;});return history;
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
AppUpdateCheck check_app_update(ResourceProgress& p,const char* ca,uint32_t current,AppUpdateRelease& out){
    p.bytes=0;p.total=0;long status=0;
    ResourceError e=ResourceError::none;AppUpdateCheck result=AppUpdateCheck::failed;
    if(!verify_reviewed_ca_bundle(ca))e=ResourceError::trust;
    else{
        Response response{{},{},nullptr,0,metadata_cap,p};
        bool net=request("https://api.github.com/repos/affemitwaffe091/VoxelLink3DS/releases/latest",ca,response,status);
        AppUpdateRelease parsed;
        if(net&&status==404)result=AppUpdateCheck::no_release;
        else if(!net||status!=200)e=ResourceError::network;
        else if(!parse_app_update_release(response.text,parsed))e=ResourceError::integrity;
        else{out=std::move(parsed);result=out.newer(current)?AppUpdateCheck::available:AppUpdateCheck::current;}
    }
    if(p.cancel.load())result=AppUpdateCheck::cancelled;
    p.error=e;p.state=result==AppUpdateCheck::cancelled?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed;
    return result;
}
void stage_app_update(ResourceProgress& p,const char* ca,const std::string& root,const AppUpdateRelease& release,std::string& staged_path){
    staged_path.clear();p.bytes=0;p.total=release.size;ResourceError err=ResourceError::none;
    auto finish=[&](){p.error=err;p.state=p.cancel.load()?ResourceState::cancelled:err==ResourceError::none?ResourceState::complete:ResourceState::failed;};
    if(!release_valid(release)){err=ResourceError::integrity;finish();return;}
    if(!verify_reviewed_ca_bundle(ca)){err=ResourceError::trust;finish();return;}
    if(mkdir(root.c_str(),0700)!=0&&errno!=EEXIST){err=ResourceError::filesystem;finish();return;}
    const auto path=root+"/"+release.tag+"-"+release.filename,part=path+".stage";
    struct stat st{};
    if(stat(path.c_str(),&st)==0){
        if(verify_app_update_package(path,release)&&record_staged_app_update(root,release)){staged_path=path;p.bytes=release.size;}
        else err=ResourceError::existing_invalid;
        finish();return;
    }
    if(errno!=ENOENT){err=ResourceError::filesystem;finish();return;}
    struct statvfs space{};
    if(statvfs(root.c_str(),&space)==0&&uint64_t(space.f_bavail)*space.f_frsize<uint64_t(release.size)+512*1024){err=ResourceError::storage;finish();return;}
    // A previous power interruption may leave this exact unverified staging
    // file. It was never advertised as a package; explicit retry replaces it.
    if(stat(part.c_str(),&st)==0){
        if(!S_ISREG(st.st_mode)||unlink(part.c_str())!=0){err=ResourceError::filesystem;finish();return;}
    }else if(errno!=ENOENT){err=ResourceError::filesystem;finish();return;}
    int fd=open(part.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0){err=ResourceError::filesystem;finish();return;}
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(part.c_str());err=ResourceError::filesystem;finish();return;}
    // Redirect response is small and must not be written into binary staging.
    Response redirect{{},{},nullptr,0,16*1024,p};long code=0;
    bool net=request(release.url.c_str(),ca,redirect,code);
    Response response{{},{},f,0,release.size,p};long final_code=0;
    if(net&&code>=300&&code<400&&asset_redirect(redirect.location)&&!p.cancel.load()){
        p.bytes=0;net=request(redirect.location.c_str(),ca,response,final_code);
    }else net=false;
    bool written=fflush(f)==0;if(fclose(f)!=0)written=false;
    if(!written||response.failed)err=ResourceError::filesystem;
    else if(!net||final_code!=200||p.cancel.load())err=ResourceError::network;
    else if(!verify_app_update_package(part,release))err=ResourceError::integrity;
    else if(stat(path.c_str(),&st)==0||errno!=ENOENT||rename(part.c_str(),path.c_str())!=0)err=ResourceError::filesystem;
    else if(record_staged_app_update(root,release)){staged_path=path;p.bytes=release.size;}
    else err=ResourceError::filesystem;
    if(err!=ResourceError::none)unlink(part.c_str());
    finish();
}
#endif
}
