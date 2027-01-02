#include "resource_download.hpp"
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <fstream>
#include <algorithm>
#include <cerrno>
#include <sys/stat.h>
#include <sys/statvfs.h>
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
#include "auth_trust.hpp"
#include <curl/curl.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#ifdef __3DS__
#include <mbedtls/sha1.h>
#include <mbedtls/sha512.h>
#else
#include <openssl/evp.h>
#endif
namespace mc {
const ResourceArtifact official_resources[3]={
 {"26.4.1.json","https://piston-meta.mojang.com/v1/packages/9e644161ef390571bf01f72f722d6a428aedbbfd/26.4.1.json","9e644161ef390571bf01f72f722d6a428aedbbfd",48274},
 {"assets-36.json","https://piston-meta.mojang.com/v1/packages/da4a23ffdc2e9251e3c2f374ea9ed7b8029a4f6c/36.json","da4a23ffdc2e9251e3c2f374ea9ed7b8029a4f6c",626816},
 {"client-26.4.1.jar","https://piston-data.mojang.com/v1/objects/c51ee711a01fe08367403248f57ab6be85b372ac/client.jar","c51ee711a01fe08367403248f57ab6be85b372ac",42629497}
};
const ResourceArtifact official_effects[official_effect_count]={
#define MC_SOUND(id,event,path,file,hash,url,size) {file,url,hash,size},
#include "official_sound_catalog.inc"
#undef MC_SOUND
};
const char* const official_effect_names[official_effect_count]={
#define MC_SOUND(id,event,path,file,hash,url,size) event,
#include "official_sound_catalog.inc"
#undef MC_SOUND
};
const char* const official_effect_paths[official_effect_count]={
#define MC_SOUND(id,event,path,file,hash,url,size) path,
#include "official_sound_catalog.inc"
#undef MC_SOUND
};
namespace {
struct Hash {
#ifdef __3DS__
    mbedtls_sha1_context ctx;
    Hash(){mbedtls_sha1_init(&ctx);}
    ~Hash(){mbedtls_sha1_free(&ctx);}
    bool start(){return mbedtls_sha1_starts_ret(&ctx)==0;}
    bool add(const void* p,size_t n){return mbedtls_sha1_update_ret(&ctx,static_cast<const unsigned char*>(p),n)==0;}
    bool finish(unsigned char* p){return mbedtls_sha1_finish_ret(&ctx,p)==0;}
#else
    EVP_MD_CTX* ctx=EVP_MD_CTX_new();
    ~Hash(){EVP_MD_CTX_free(ctx);}
    bool start(){return ctx&&EVP_DigestInit_ex(ctx,EVP_sha1(),nullptr)==1;}
    bool add(const void* p,size_t n){return EVP_DigestUpdate(ctx,p,n)==1;}
    bool finish(unsigned char* p){unsigned n=0;return EVP_DigestFinal_ex(ctx,p,&n)==1&&n==20;}
#endif
};
bool matches(Hash& h,const char* expected){
    unsigned char digest[20];if(!expected||std::strlen(expected)!=40||!h.finish(digest))return false;
    constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<20;++i)if(hex[digest[i]>>4]!=expected[i*2]||hex[digest[i]&15]!=expected[i*2+1])return false;
    return true;
}
bool regular(const std::string& path,struct stat& st){
#ifdef __3DS__
    return stat(path.c_str(),&st)==0&&S_ISREG(st.st_mode);
#else
    return lstat(path.c_str(),&st)==0&&S_ISREG(st.st_mode);
#endif
}
bool verify512(const std::string& path,const char* expected,const std::atomic<bool>* cancel){
    if(!expected)return true;
    if(std::strlen(expected)!=128)return false;
    FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    unsigned char buf[8192],out[64];
#ifdef __3DS__
    mbedtls_sha512_context h;mbedtls_sha512_init(&h);
    bool ok=mbedtls_sha512_starts_ret(&h,0)==0;
#else
    EVP_MD_CTX* h=EVP_MD_CTX_new();bool ok=h&&EVP_DigestInit_ex(h,EVP_sha512(),nullptr)==1;
#endif
    while(ok&&(!cancel||!cancel->load())){
        size_t n=std::fread(buf,1,sizeof buf,f);
        if(n){
#ifdef __3DS__
            ok=mbedtls_sha512_update_ret(&h,buf,n)==0;
#else
            ok=EVP_DigestUpdate(h,buf,n)==1;
#endif
        }
        if(n<sizeof buf){ok=ok&&!std::ferror(f);break;}
    }
    std::fclose(f);
#ifdef __3DS__
    ok=ok&&mbedtls_sha512_finish_ret(&h,out)==0;mbedtls_sha512_free(&h);
#else
    unsigned n=0;ok=ok&&EVP_DigestFinal_ex(h,out,&n)==1&&n==64;EVP_MD_CTX_free(h);
#endif
    constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<64&&ok;++i)ok=hex[out[i]>>4]==expected[i*2]&&hex[out[i]&15]==expected[i*2+1];
    return ok&&(!cancel||!cancel->load());
}
bool verify(const std::string& path,const ResourceArtifact& a,const std::atomic<bool>* cancel){
    struct stat st{};if(!regular(path,st)||st.st_size<0||uint64_t(st.st_size)!=a.size)return false;
    FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    Hash h;bool ok=h.start();unsigned char buf[8192];uint32_t total=0;
    while(ok&&(!cancel||!cancel->load())){
        auto n=std::fread(buf,1,sizeof buf,f);
        if(n>a.size-total){ok=false;break;}
        total+=uint32_t(n);if(n)ok=h.add(buf,n);
        if(n<sizeof buf){ok=ok&&!std::ferror(f);break;}
    }
    std::fclose(f);return ok&&(!cancel||!cancel->load())&&total==a.size&&matches(h,a.sha1)&&verify512(path,a.sha512,cancel);
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
struct Sink {
    FILE* file;Hash hash;ResourceProgress& progress;uint32_t cap,base,written=0;bool write_failed=false;
    uint32_t resume=0; bool range_valid=false; bool ranged=false;
    Sink(FILE* f,ResourceProgress& p,uint32_t c,uint32_t b):file(f),progress(p),cap(c),base(b){}
};
size_t accept(char* data,size_t size,size_t count,void* context){
    auto& s=*static_cast<Sink*>(context);
    if(s.progress.cancel.load()||!size||count>SIZE_MAX/size||(s.ranged&&!s.range_valid))return 0;
    size_t n=size*count;
    if(n>s.cap-s.written)return 0;
    if(std::fwrite(data,1,n,s.file)!=n||!s.hash.add(data,n)){s.write_failed=true;return 0;}
    s.written+=uint32_t(n);s.progress.bytes.store(s.base+s.written);return n;
}
int progress_callback(void* context,curl_off_t total,curl_off_t,curl_off_t,curl_off_t){
    auto& p=*static_cast<ResourceProgress*>(context);
    if(!p.total.load()&&total>0&&uint64_t(total)<=UINT32_MAX)p.total.store(uint32_t(total)); // aggregate totals are set by verified artifact transaction
    return p.cancel.load()?1:0;
}
// Distinguish an exact range response from servers ignoring Range. No bytes
// may be appended before the validated Content-Range header is received.
size_t range_header(char* data,size_t size,size_t count,void* context){
    if(!size||count>SIZE_MAX/size)return 0;
    auto& sink=*static_cast<Sink*>(context);const size_t n=size*count;
    static constexpr char prefix[]="Content-Range: bytes ";
    if(n>=5&&!strncasecmp(data,"HTTP/",5))sink.range_valid=false;
    if(n>=sizeof(prefix)-1&&!strncasecmp(data,prefix,sizeof(prefix)-1)){
        std::string line(data,n);
        unsigned long long first=0,last=0,total=0;int used=0;
        const int fields=std::sscanf(line.c_str()+sizeof(prefix)-1,"%llu-%llu/%llu%n",&first,&last,&total,&used);
        const auto rest=line.substr(sizeof(prefix)-1+size_t(used));
        sink.range_valid=fields==3&&(rest=="\r\n"||rest=="\n")&&first==sink.resume&&total==sink.cap&&last==total-1;
    }
    return n;
}
bool hash_prefix(FILE* f,Hash& hash,uint32_t len,const std::atomic<bool>& cancel){
    unsigned char buf[8192];uint32_t remaining=len;
    while(remaining&&!cancel.load()){
        size_t requested=std::min<size_t>(remaining,sizeof buf);
        size_t n=std::fread(buf,1,requested,f);
        if(n!=requested||!hash.add(buf,n))return false;
        remaining-=uint32_t(n);
    }
    return !remaining&&!cancel.load();
}
bool valid_artifact(const ResourceArtifact& a){
    if(!a.name||!a.url||!a.sha1||!a.size||std::strlen(a.sha1)!=40||std::strncmp(a.url,"https://",8))return false;
    std::string name=a.name;
    if(name.empty()||name.size()>180)return false;
    const auto slash=name.find('/');
    if(slash!=std::string::npos){
        // The Modrinth pack planner has already validated and created these
        // exact two package directories; retain that supported relative form.
        const auto prefix=name.substr(0,slash);
        if(prefix!="mods"&&prefix!="resourcepacks")return false;
        name.erase(0,slash+1);
    }
    return !name.empty()&&name.front()!='.'&&name.front()!=' '&&name.back()!='.'&&name.back()!=' '&&
      name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-+ ")==std::string::npos;
}
ResourceError install_part(const std::string& path,const std::string& part,const ResourceArtifact& a,ResourceProgress& p){
    if(p.cancel.load())return ResourceError::network;
    if(!verify(part,a,&p.cancel))return ResourceError::integrity;
    struct stat st{};
    if(stat(path.c_str(),&st)==0||errno!=ENOENT||rename(part.c_str(),path.c_str())!=0)return ResourceError::filesystem;
    return ResourceError::none;
}
// Bounded non-destructive recovery for explicitly requested official
// resource repair. Never overwrite prior retained data or follow a host
// symlink. A full invalid retention budget requires manual cleanup.
bool retain_invalid(const std::string& path){
    struct stat st{};
    if(!regular(path,st))return false;
    for(unsigned i=0;i<9;++i){
        auto name=path+".invalid"+(i?"-"+std::to_string(i):std::string{});
#ifdef __3DS__
        int exists=stat(name.c_str(),&st);
#else
        int exists=lstat(name.c_str(),&st);
#endif
        if(exists==0)continue;
        if(errno!=ENOENT)return false;
        return rename(path.c_str(),name.c_str())==0;
    }
    return false;
}
ResourceError acquire(const ResourceArtifact& a,const std::string& root,const char* ca,ResourceProgress& p,uint32_t base){
    if(!valid_artifact(a))return ResourceError::integrity;
    const auto path=root+"/"+a.name,part=path+".part";
    struct stat st{};
    if(stat(path.c_str(),&st)==0){
        if(verify(path,a,&p.cancel)){p.bytes.store(base+a.size);return ResourceError::none;}
        if(p.cancel.load()||!p.repair_invalid||!regular(path,st))return ResourceError::existing_invalid;
        // Repair only the known target of explicitly selected verified install.
        // Quarantine rather than delete and retain previous data for inspection.
        if(!retain_invalid(path))return ResourceError::existing_invalid;
    }else if(errno!=ENOENT)return ResourceError::filesystem;
    uint32_t offset=0;
    const bool exists=regular(part,st);
    if(exists){
        if(st.st_size<0||uint64_t(st.st_size)>a.size){
            if(!p.repair_invalid||p.cancel.load()||!retain_invalid(part))return ResourceError::existing_invalid;
        }else{
            offset=uint32_t(st.st_size);
            if(offset==a.size){
                auto e=install_part(path,part,a,p);
                if(e==ResourceError::none){p.bytes.store(base+a.size);return e;}
                if(e!=ResourceError::integrity||p.cancel.load())return e;
                if(!p.repair_invalid){unlink(part.c_str());return e;}
                if(!retain_invalid(part))return ResourceError::existing_invalid;
                offset=0;
            }
        }
    }
    struct statvfs space{};
    if(statvfs(root.c_str(),&space)==0&&uint64_t(space.f_bavail)*space.f_frsize<uint64_t(a.size-offset)+512*1024)
        return ResourceError::storage;
    auto attempt=[&](uint32_t first)->ResourceError{
        int flags=O_RDWR|(first?0:(O_CREAT|O_EXCL));
#ifdef O_NOFOLLOW
        flags|=O_NOFOLLOW;
#endif
        // Empty interrupted files also need to be reopened rather than created.
        if(!first&&regular(part,st)&&st.st_size==0)flags=O_RDWR;
        int fd=open(part.c_str(),flags,0600);
        if(fd<0)return ResourceError::filesystem;
        struct stat opened{};
        if(fstat(fd,&opened)!=0||!S_ISREG(opened.st_mode)||opened.st_size!=first){close(fd);return ResourceError::filesystem;}
        FILE* f=fdopen(fd,"r+b");if(!f){close(fd);return ResourceError::filesystem;}
        Sink sink(f,p,a.size,base);sink.resume=first;sink.ranged=first>0;sink.written=first;
        p.bytes.store(base+first);
        CURL* curl=curl_easy_init();
        bool ok=curl&&sink.hash.start()&&hash_prefix(f,sink.hash,first,p.cancel)&&std::fseek(f,0,SEEK_END)==0;
#define OPT(key,value) if(ok)ok=curl_easy_setopt(curl,key,value)==CURLE_OK
        OPT(CURLOPT_URL,a.url);
        OPT(CURLOPT_USERAGENT,"VoxelLink3DS (github.com/affemitwaffe091/VoxelLink3DS)");
        OPT(CURLOPT_PROTOCOLS_STR,"https");
        OPT(CURLOPT_PROXY,"");OPT(CURLOPT_FOLLOWLOCATION,0L);
        OPT(CURLOPT_SSL_VERIFYPEER,1L);OPT(CURLOPT_SSL_VERIFYHOST,2L);
        OPT(CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);OPT(CURLOPT_CAINFO,ca);
        OPT(CURLOPT_NOSIGNAL,1L);OPT(CURLOPT_CONNECTTIMEOUT_MS,15000L);OPT(CURLOPT_TIMEOUT_MS,900000L);
        OPT(CURLOPT_LOW_SPEED_LIMIT,128L);OPT(CURLOPT_LOW_SPEED_TIME,30L);OPT(CURLOPT_FAILONERROR,1L);
        OPT(CURLOPT_ACCEPT_ENCODING,"identity");
        if(first){OPT(CURLOPT_RESUME_FROM_LARGE,curl_off_t(first));OPT(CURLOPT_HEADERFUNCTION,range_header);OPT(CURLOPT_HEADERDATA,&sink);}
        OPT(CURLOPT_WRITEFUNCTION,accept);OPT(CURLOPT_WRITEDATA,&sink);
        OPT(CURLOPT_NOPROGRESS,0L);OPT(CURLOPT_XFERINFOFUNCTION,progress_callback);OPT(CURLOPT_XFERINFODATA,&p);
#undef OPT
        long code=0;
        const CURLcode result=ok?curl_easy_perform(curl):CURLE_FAILED_INIT;
        if(curl){curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&code);curl_easy_cleanup(curl);}
        const bool net=result==CURLE_OK&&code==(first?206:200);
        bool stored=std::fflush(f)==0;if(std::fclose(f)!=0)stored=false;
        if(!stored||sink.write_failed)return ResourceError::filesystem;
        if(p.cancel.load())return ResourceError::network; // verified prefix retained
        if(first&&!sink.range_valid&&(code==200||code==416||result==CURLE_RANGE_ERROR))return ResourceError::range;
        if(!net)return ResourceError::network; // resumable partial retained
        if(sink.written!=a.size||!matches(sink.hash,a.sha1)){unlink(part.c_str());return ResourceError::integrity;}
        auto e=install_part(path,part,a,p);
        if(e==ResourceError::integrity&&!p.cancel.load())unlink(part.c_str());
        return e;
    };
    ResourceError e=attempt(offset);
    if(e==ResourceError::range&&!p.cancel.load()){
        // An origin without Range support may safely restart this staging file.
        if(unlink(part.c_str())!=0)return ResourceError::filesystem;
        e=attempt(0);
    }
    return e;
}

#endif
}
bool verify_resource_file(const std::string& path,const ResourceArtifact& a){return verify(path,a,nullptr);}
bool verify_resource_file(const std::string& path,const ResourceArtifact& a,const std::atomic<bool>* cancel){return verify(path,a,cancel);}
bool fingerprint_resource_file(const std::string& path,uint32_t cap,uint32_t& bytes,std::string& sha1,std::string& sha512,const std::atomic<bool>* cancel){
    struct stat st{};if(!regular(path,st)||st.st_size<=0||uint64_t(st.st_size)>cap||(cancel&&cancel->load()))return false;
    FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;Hash one;bool ok=one.start();unsigned char result1[20],result512[64],buf[8192];uint32_t total=0;
#ifdef __3DS__
    mbedtls_sha512_context h;mbedtls_sha512_init(&h);ok=ok&&mbedtls_sha512_starts_ret(&h,0)==0;
#else
    EVP_MD_CTX* h=EVP_MD_CTX_new();ok=ok&&h&&EVP_DigestInit_ex(h,EVP_sha512(),nullptr)==1;
#endif
    while(ok&&(!cancel||!cancel->load())){size_t n=std::fread(buf,1,sizeof buf,f);if(n>cap-total){ok=false;break;}total+=uint32_t(n);if(n){ok=one.add(buf,n);
#ifdef __3DS__
        ok=ok&&mbedtls_sha512_update_ret(&h,buf,n)==0;
#else
        ok=ok&&EVP_DigestUpdate(h,buf,n)==1;
#endif
        }if(n<sizeof buf){ok=ok&&!std::ferror(f);break;}}
    std::fclose(f);ok=ok&&one.finish(result1);
#ifdef __3DS__
    ok=ok&&mbedtls_sha512_finish_ret(&h,result512)==0;mbedtls_sha512_free(&h);
#else
    unsigned n=0;ok=ok&&EVP_DigestFinal_ex(h,result512,&n)==1&&n==64;EVP_MD_CTX_free(h);
#endif
    struct stat after{};if(!ok||(cancel&&cancel->load())||total!=uint64_t(st.st_size)||!regular(path,after)||after.st_size!=st.st_size||after.st_mtime!=st.st_mtime||after.st_ino!=st.st_ino||after.st_dev!=st.st_dev)return false;
    auto hex=[](const unsigned char* b,size_t n){std::string value;value.reserve(n*2);constexpr char digits[]="0123456789abcdef";for(size_t i=0;i<n;++i){value+=digits[b[i]>>4];value+=digits[b[i]&15];}return value;};bytes=total;sha1=hex(result1,sizeof result1);sha512=hex(result512,sizeof result512);return true;
}
const char* resource_error_text(ResourceError e){
    switch(e){case ResourceError::filesystem:return "SD write or staging file unavailable";case ResourceError::existing_invalid:return "Existing file invalid; left unchanged";case ResourceError::network:return "HTTPS download failed";case ResourceError::integrity:return "Downloaded file integrity failed";case ResourceError::trust:return "Reviewed TLS trust file unavailable";case ResourceError::storage:return "Not enough SD storage";case ResourceError::range:return "Download resume not supported";default:return "";}
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
void download_server_pack(ResourceProgress& p,const char* ca,const char* root,const ResourcePackOffer& offer,LocalResourcePack& pack,std::string& path){
    auto finish=[&](ResourceError e){p.error.store(e);p.state.store(p.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);};
    path.clear();pack.clear();p.bytes.store(0);p.total.store(0);
    const auto& url=offer.url;const auto& hash=offer.sha1;
    const bool https=url.rfind("https://",0)==0;
    if((!https&&url.rfind("http://",0)!=0)||url.size()>2048||url.find('@')!=std::string::npos||
       (!hash.empty()&&(hash.size()!=40||!std::all_of(hash.begin(),hash.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');})))){finish(ResourceError::integrity);return;}
    if(https&&!verify_reviewed_ca_bundle(ca)){finish(ResourceError::trust);return;}
    if(mkdir(root,0700)!=0&&errno!=EEXIST){finish(ResourceError::filesystem);return;}
    struct stat st{};if(stat(root,&st)!=0||!S_ISDIR(st.st_mode)){finish(ResourceError::filesystem);return;}
    const std::string prefix=std::string(root)+"/";
    if(!hash.empty()){
        const auto cached=prefix+hash+".zip";std::ifstream in(cached,std::ios::binary);
        if(in&&pack.load(in,hash,true)){path=cached;p.bytes.store(pack.archive_bytes());p.total.store(pack.archive_bytes());finish(ResourceError::none);return;}
        if(stat(cached.c_str(),&st)==0){finish(ResourceError::existing_invalid);return;}
    }
    const auto part=prefix+"incoming.part";
    // Only one server pack worker owns this directory. A previous interrupted
    // run may leave an unverified staging file, which is never a cache hit.
    if(regular(part,st)&&unlink(part.c_str())!=0){finish(ResourceError::filesystem);return;}
    int fd=open(part.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0){finish(ResourceError::filesystem);return;}
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(part.c_str());finish(ResourceError::filesystem);return;}
    Sink s(f,p,LocalResourcePack::archive_cap,0);CURL* curl=curl_easy_init();bool ok=curl&&s.hash.start();
#define OPT(key,value) if(ok)ok=curl_easy_setopt(curl,key,value)==CURLE_OK
    OPT(CURLOPT_URL,url.c_str());
    OPT(CURLOPT_USERAGENT,"VoxelLink3DS");
    OPT(CURLOPT_PROTOCOLS_STR,"http,https");
    OPT(CURLOPT_REDIR_PROTOCOLS_STR,https?"https":"http,https");
    OPT(CURLOPT_DISALLOW_USERNAME_IN_URL,1L);
    OPT(CURLOPT_PROXY,"");OPT(CURLOPT_FOLLOWLOCATION,1L);OPT(CURLOPT_MAXREDIRS,5L);
    OPT(CURLOPT_SSL_VERIFYPEER,1L);OPT(CURLOPT_SSL_VERIFYHOST,2L);OPT(CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
    OPT(CURLOPT_CAINFO,ca);OPT(CURLOPT_NOSIGNAL,1L);OPT(CURLOPT_CONNECTTIMEOUT_MS,15000L);
    OPT(CURLOPT_TIMEOUT_MS,120000L);OPT(CURLOPT_LOW_SPEED_LIMIT,128L);OPT(CURLOPT_LOW_SPEED_TIME,30L);
    OPT(CURLOPT_FAILONERROR,1L);OPT(CURLOPT_WRITEFUNCTION,accept);OPT(CURLOPT_WRITEDATA,&s);
    OPT(CURLOPT_NOPROGRESS,0L);OPT(CURLOPT_XFERINFOFUNCTION,progress_callback);OPT(CURLOPT_XFERINFODATA,&p);
#undef OPT
    long code=0;bool net=ok&&curl_easy_perform(curl)==CURLE_OK&&curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&code)==CURLE_OK&&code==200;
    if(curl)curl_easy_cleanup(curl);
    bool stored=std::fflush(f)==0;if(std::fclose(f)!=0)stored=false;
    ResourceError e=ResourceError::none;
    if(!stored||s.write_failed)e=ResourceError::filesystem;
    else if(!net||p.cancel.load())e=ResourceError::network;
    else{
        std::ifstream in(part,std::ios::binary);
        if(!in||!pack.load(in,hash,true))e=ResourceError::integrity;
        else{
            in.close();const auto dest=prefix+pack.verified_sha1()+".zip";
            if(stat(dest.c_str(),&st)==0){
                LocalResourcePack prior;std::ifstream existing(dest,std::ios::binary);
                if(!existing||!prior.load(existing,pack.verified_sha1(),true))e=ResourceError::existing_invalid;
                else path=dest;
            }else if(!p.cancel.load()&&rename(part.c_str(),dest.c_str())==0)path=dest;
            else e=ResourceError::filesystem;
        }
    }
    unlink(part.c_str());if(e!=ResourceError::none||p.cancel.load()){pack.clear();path.clear();}
    finish(e);
}
bool download_verified_artifacts_stage(ResourceProgress& p,const char* ca,const char* root,const ResourceArtifact* a,size_t count,bool finalize){
    p.bytes.store(0);
    ResourceError e=ResourceError::none;
    if(!verify_reviewed_ca_bundle(ca))e=ResourceError::trust;
    else if(mkdir(root,0700)!=0&&errno!=EEXIST)e=ResourceError::filesystem;
    struct stat st{};
    if(e==ResourceError::none&&(stat(root,&st)!=0||!S_ISDIR(st.st_mode)))e=ResourceError::filesystem;
    uint32_t base=0,total=0;
    for(size_t i=0;i<count;++i){if(a[i].size>UINT32_MAX-total){e=ResourceError::integrity;break;}total+=a[i].size;}
    p.total.store(total);
    for(size_t i=0;i<count&&e==ResourceError::none&&!p.cancel.load();++i){
        if(a[i].size>UINT32_MAX-base){e=ResourceError::integrity;break;}
        e=acquire(a[i],root,ca,p,base);base+=a[i].size;
    }
    p.error.store(e);
    const bool success=e==ResourceError::none&&!p.cancel.load();
    if(finalize||!success)p.state.store(p.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);
    return success;
}
void download_verified_artifacts(ResourceProgress& p,const char* ca,const char* root,const ResourceArtifact* a,size_t count){download_verified_artifacts_stage(p,ca,root,a,count,true);}
void download_verified_artifact(ResourceProgress& p,const char* ca,const char* root,const ResourceArtifact& a){
    download_verified_artifacts(p,ca,root,&a,1);
}
void download_official_resources(ResourceProgress& p,const char* ca,const char* root){
    p.total.store(resource_total_bytes);p.bytes.store(0);
    ResourceError e=ResourceError::none;
    if(!verify_reviewed_ca_bundle(ca))e=ResourceError::trust;
    else if(mkdir(root,0700)!=0&&errno!=EEXIST)e=ResourceError::filesystem;
    struct stat st{};
    if(e==ResourceError::none&&(stat(root,&st)!=0||!S_ISDIR(st.st_mode)))e=ResourceError::filesystem;
    uint32_t base=0;
    p.total.store(resource_total_bytes);
    // Short independently useful effects first; verified cached files are
    // retained if the larger client archive is interrupted.
    for(const auto& a:official_effects){
        if(e!=ResourceError::none||p.cancel.load())break;
        e=acquire(a,root,ca,p,base);base+=a.size;
    }
    for(const auto& a:official_resources){
        if(e!=ResourceError::none||p.cancel.load())break;
        e=acquire(a,root,ca,p,base);base+=a.size;
    }
    p.error.store(e);
    p.state.store(p.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed);
}
#endif
}
