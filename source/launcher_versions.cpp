#include "launcher_versions.hpp"
#include "native_fabric_catalog.hpp"
#include "native_fabric_profile.hpp"
#include <set>
#include "mc_versions.hpp"
#include <jansson.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#ifdef __3DS__
#include <mbedtls/sha1.h>
#else
#include <openssl/evp.h>
#endif
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
#include "auth_trust.hpp"
#include <curl/curl.h>
#endif
namespace mc {
namespace {
struct Json {
    json_t* object=nullptr;
    explicit Json(std::string_view s):object(json_loadb(s.data(),s.size(),JSON_REJECT_DUPLICATES,nullptr)){}
    ~Json(){if(object)json_decref(object);}
};
bool str(json_t* o,const char* key,size_t cap,std::string& out){
    auto* v=json_object_get(o,key);
    if(!json_is_string(v)||json_string_length(v)>cap)return false;
    out.assign(json_string_value(v),json_string_length(v));
    return !out.empty()&&out.find('\0')==out.npos;
}
bool hash(std::string_view s){
    return s.size()==40&&s.find_first_not_of("0123456789abcdef")==s.npos;
}
bool cdn_url(std::string_view s,std::string_view host){
    if(s.size()>512||s.substr(0,host.size())!=host||s.size()<=host.size())return false;
    auto path=s.substr(host.size());
    if(path.find("..")!=path.npos||path.find("//")!=path.npos)return false;
    // Historical public manifests encode spaces in pre-release IDs as %20.
    // Accept only this escape, never encoded separators, dot or control bytes.
    constexpr std::string_view safe="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_./-";
    for(size_t i=0;i<path.size();++i){
        if(safe.find(path[i])!=safe.npos)continue;
        if(path.substr(i,3)!="%20")return false;
        i+=2;
    }
    return true;
}
bool metadata_url(std::string_view url,std::string_view sha){
    constexpr std::string_view origin="https://piston-meta.mojang.com/";
    constexpr std::string_view legacy="https://launchermeta.mojang.com/";
    if(!cdn_url(url,origin)&&!cdn_url(url,legacy))return false;
    return url.find(std::string("/")+std::string(sha)+"/")!=url.npos;
}
bool valid_catalog_id(std::string_view id){
    return !id.empty()&&id.size()<=64&&id.front()!='.'&&id.front()!=' '&&id.back()!=' '&&id.find("..")==id.npos&&
      id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._- ")==id.npos;
}
uint32_t protocol_for_id(std::string_view id){
    // Adapter capability, not a claim that every catalog release is supported.
    const auto c=version_capability_for_id(id);
    return c.playable()?c.protocol:0;
}
bool file_sha(std::string_view bytes,std::string_view expected){
    if(!hash(expected))return false;
    unsigned char result[20];
#ifdef __3DS__
    if(mbedtls_sha1_ret(reinterpret_cast<const unsigned char*>(bytes.data()),bytes.size(),result)!=0)return false;
#else
    unsigned n=0;if(!EVP_Digest(bytes.data(),bytes.size(),result,&n,EVP_sha1(),nullptr)||n!=20)return false;
#endif
    constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<20;++i)if(hex[result[i]>>4]!=expected[2*i]||hex[result[i]&15]!=expected[2*i+1])return false;
    return true;
}
bool positive_size(json_t* o,const char* key,uint32_t cap,uint32_t& result){
    auto* v=json_object_get(o,key);if(!json_is_integer(v))return false;
    auto n=json_integer_value(v);if(n<=0||uint64_t(n)>cap)return false;result=uint32_t(n);return true;
}
bool read_bounded(const std::string& path,std::string& bytes){
    struct stat st{};
    if(stat(path.c_str(),&st)!=0||!S_ISREG(st.st_mode)||st.st_size<=0||uint64_t(st.st_size)>version_manifest_limit)return false;
    std::ifstream in(path,std::ios::binary);if(!in)return false;
    bytes.resize(size_t(st.st_size));in.read(bytes.data(),std::streamsize(bytes.size()));
    return in.gcount()==std::streamsize(bytes.size())&&in.peek()==EOF;
}

bool valid_install_entry(const CatalogVersion& catalog,std::string_view source){
    auto capability=version_capability_for_id(catalog.id);
    return capability.playable()&&catalog.protocol==capability.protocol&&valid_version_id(catalog.id)&&
       capability.wire_abi==779&&source=="26.4.1"&&hash(catalog.sha1)&&metadata_url(catalog.url,catalog.sha1);
}
bool write_exact(const std::string& path,std::string_view bytes){
    std::string existing;if(read_bounded(path,existing)&&existing==bytes)return true;
    struct stat s{};
    if(stat(path.c_str(),&s)==0)return false; // explicit repair handles existing invalid
    if(errno!=ENOENT)return false;
    auto staged=path+".stage";
    if(stat(staged.c_str(),&s)==0){
        std::string prior;
        if(!S_ISREG(s.st_mode)||!read_bounded(staged,prior)||prior!=bytes)return false;
        return rename(staged.c_str(),path.c_str())==0;
    }
    if(errno!=ENOENT)return false;
    int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(staged.c_str(),flags,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(staged.c_str());return false;}
    bool ok=fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&fflush(f)==0;
    if(fclose(f)!=0)ok=false;
    std::string readback;
    if(!ok||!read_bounded(staged,readback)||readback!=bytes){unlink(staged.c_str());return false;}
    return rename(staged.c_str(),path.c_str())==0;
}
std::string installation_record(const CatalogVersion& catalog,std::string_view source){
    return "VLI2 "+catalog.id+" "+std::to_string(catalog.protocol)+" "+
      std::to_string(version_capability_for_id(catalog.id).wire_abi)+" "+std::string(source)+" "+catalog.sha1+"\n";
}
bool publish_installation(std::string_view bytes,const std::string& root,const CatalogVersion& catalog,std::string_view source,VersionInstallation& out){
    VersionFiles validated;
    if(!valid_install_entry(catalog,source)||!parse_version_metadata(bytes,catalog,validated))return false;
    if(!write_exact(root+"/version.json",bytes)||!write_exact(root+"/installation.vli",installation_record(catalog,source)))return false;
    return load_version_installation(root,catalog,out);
}
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
struct ManifestSink{std::string bytes;ResourceProgress& progress;};
size_t accept_manifest(char* data,size_t n,size_t count,void* context){
    auto& sink=*static_cast<ManifestSink*>(context);
    if(!n||count>SIZE_MAX/n||sink.progress.cancel.load())return 0;
    const auto size=n*count;
    if(size>version_manifest_limit-sink.bytes.size())return 0;
    sink.bytes.append(data,size);sink.progress.bytes.store(uint32_t(sink.bytes.size()));return size;
}
int progress_manifest(void* context,curl_off_t n,curl_off_t,curl_off_t,curl_off_t){
    auto& p=*static_cast<ResourceProgress*>(context);
    if(n>0&&uint64_t(n)<=version_manifest_limit)p.total.store(uint32_t(n));
    return p.cancel.load()?1:0;
}
bool fetch_catalog_metadata(ResourceProgress& p,const char* ca,const char* url,ManifestSink& sink){
        CURL* curl=curl_easy_init();bool ok=curl;
#define OPT(key,value) if(ok)ok=curl_easy_setopt(curl,key,value)==CURLE_OK
        OPT(CURLOPT_URL,url);
        OPT(CURLOPT_USERAGENT,"VoxelLink3DS (github.com/affemitwaffe091/VoxelLink3DS)");
        OPT(CURLOPT_PROTOCOLS_STR,"https");OPT(CURLOPT_PROXY,"");OPT(CURLOPT_FOLLOWLOCATION,0L);
        OPT(CURLOPT_SSL_VERIFYPEER,1L);OPT(CURLOPT_SSL_VERIFYHOST,2L);OPT(CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
        OPT(CURLOPT_CAINFO,ca);OPT(CURLOPT_NOSIGNAL,1L);OPT(CURLOPT_CONNECTTIMEOUT_MS,15000L);OPT(CURLOPT_TIMEOUT_MS,90000L);
        OPT(CURLOPT_FAILONERROR,1L);OPT(CURLOPT_WRITEFUNCTION,accept_manifest);OPT(CURLOPT_WRITEDATA,&sink);
        OPT(CURLOPT_NOPROGRESS,0L);OPT(CURLOPT_XFERINFOFUNCTION,progress_manifest);OPT(CURLOPT_XFERINFODATA,&p);
#undef OPT
        long code=0;bool net=ok&&curl_easy_perform(curl)==CURLE_OK&&curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&code)==CURLE_OK&&code==200;
        if(curl)curl_easy_cleanup(curl);
    return net&&!p.cancel.load();
}
template<class Valid> bool publish_catalog(const std::string& path,std::string_view bytes,Valid validate){
    // Atomic cache replacement; previous complete catalog retained until the
    // newly retrieved and validated metadata is fully written.
    auto stage=path+".stage";
    struct stat st{};
    if(stat(stage.c_str(),&st)==0){
        if(!S_ISREG(st.st_mode)||unlink(stage.c_str())!=0)return false;
    }else if(errno!=ENOENT)return false;
    int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(stage.c_str(),flags,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(stage.c_str());return false;}
    bool ok=fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&fflush(f)==0;
    if(fclose(f)!=0)ok=false;
    if(ok&&rename(stage.c_str(),path.c_str())==0)return true;
    // FAT implementation may refuse overwrite. A previous validated cache
    // remains available if either rename fails or power is lost between them.
    const auto previous=path+".previous";std::string old_bytes;
    if(ok&&read_bounded(path,old_bytes)&&validate(old_bytes)){
        struct stat st{};
        if(stat(previous.c_str(),&st)==0){
            std::string earlier;
            if(!S_ISREG(st.st_mode)||!read_bounded(previous,earlier)||!validate(earlier)||unlink(previous.c_str())!=0){unlink(stage.c_str());return false;}
        }else if(errno!=ENOENT){unlink(stage.c_str());return false;}
        if(rename(path.c_str(),previous.c_str())==0){
            if(rename(stage.c_str(),path.c_str())==0)return true;
            rename(previous.c_str(),path.c_str());
        }
    }
    unlink(stage.c_str());return false;
}
#endif
}
bool valid_version_id(std::string_view id){
    return !id.empty()&&id.size()<=64&&id.front()!='.'&&id.find("..")==id.npos&&id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")==id.npos;
}
const CatalogVersion* find_catalog_version(const std::vector<CatalogVersion>& catalog,std::string_view id){
    auto it=std::find_if(catalog.begin(),catalog.end(),[&](const auto& v){return v.id==id;});
    return it==catalog.end()?nullptr:&*it;
}
bool parse_version_manifest(std::string_view bytes,std::vector<CatalogVersion>& out){
    if(bytes.empty()||bytes.size()>version_manifest_limit)return false;
    Json json(bytes);auto* entries=json_object_get(json.object,"versions");
    size_t count=json_array_size(entries);if(!count||count>4096)return false;
    std::vector<CatalogVersion> parsed;parsed.reserve(count);
    for(size_t i=0;i<count;++i){
        auto* e=json_array_get(entries,i);CatalogVersion v;std::string type;
        if(!str(e,"id",64,v.id)||!valid_catalog_id(v.id)||!str(e,"type",24,type)||
           !str(e,"url",512,v.url)||!str(e,"sha1",40,v.sha1)||!hash(v.sha1)||!metadata_url(v.url,v.sha1)||
           !str(e,"releaseTime",40,v.release_time)||find_catalog_version(parsed,v.id))return false;
        v.kind=type=="release"?VersionKind::release:type=="snapshot"?VersionKind::snapshot:VersionKind::legacy;
        v.protocol=protocol_for_id(v.id);parsed.push_back(std::move(v));
    }
    out=std::move(parsed);return true;
}
bool load_version_catalog(const std::string& path,std::vector<CatalogVersion>& out){
    std::string s;
    if(read_bounded(path,s)&&parse_version_manifest(s,out))return true;
    return read_bounded(path+".previous",s)&&parse_version_manifest(s,out);
}
bool parse_fabric_loader_catalog(std::string_view bytes,std::string_view game,std::vector<FabricLoaderVersion>& out){
    if(bytes.empty()||bytes.size()>version_manifest_limit||!native_fabric_version_token(game,64))return false;
    Json json(bytes);const size_t count=json_array_size(json.object);if(!count||count>1024)return false;
    std::vector<FabricLoaderVersion> next;next.reserve(count);std::set<std::string> seen;
    const auto intermediary_maven=std::string("net.fabricmc:intermediary:")+std::string(game);
    for(size_t i=0;i<count;++i){
        auto* entry=json_array_get(json.object,i);
        auto* loader=json_object_get(entry,"loader");auto* intermediary=json_object_get(entry,"intermediary");
        FabricLoaderVersion row;std::string maven,iv,im;
        auto* stable=json_object_get(loader,"stable");
        if(!str(loader,"version",80,row.version)||!native_fabric_version_token(row.version)||!seen.insert(row.version).second||
           !str(loader,"maven",160,maven)||maven!="net.fabricmc:fabric-loader:"+row.version||!json_is_boolean(stable)||
           !str(intermediary,"version",64,iv)||iv!=game||!str(intermediary,"maven",160,im)||im!=intermediary_maven)return false;
        row.stable=json_is_true(stable);next.push_back(std::move(row));
    }
    out=std::move(next);return true;
}
bool load_fabric_loader_catalog(const std::string& path,std::string_view game,std::vector<FabricLoaderVersion>& out){
    std::string bytes;
    if(read_bounded(path,bytes)&&parse_fabric_loader_catalog(bytes,game,out))return true;
    return read_bounded(path+".previous",bytes)&&parse_fabric_loader_catalog(bytes,game,out);
}
bool parse_version_metadata(std::string_view bytes,const CatalogVersion& catalog,VersionFiles& out){
    if(bytes.empty()||bytes.size()>version_manifest_limit||!file_sha(bytes,catalog.sha1))return false;
    Json json(bytes);VersionFiles f;f.metadata_sha1=catalog.sha1;
    auto* index=json_object_get(json.object,"assetIndex");
    auto* client=json_object_get(json_object_get(json.object,"downloads"),"client");
    if(!str(json.object,"id",64,f.id)||f.id!=catalog.id||!valid_catalog_id(f.id)||
       !str(index,"id",64,f.index_id)||!valid_version_id(f.index_id)||!str(index,"url",512,f.index_url)||
       !str(index,"sha1",40,f.index_sha1)||!hash(f.index_sha1)||!metadata_url(f.index_url,f.index_sha1)||
       !positive_size(index,"size",8*1024*1024,f.index_size)||
       !str(client,"url",512,f.client_url)||!str(client,"sha1",40,f.client_sha1)||!hash(f.client_sha1)||
       !cdn_url(f.client_url,"https://piston-data.mojang.com/")||
       f.client_url.find("/"+f.client_sha1+"/")==std::string::npos||
       !positive_size(client,"size",256*1024*1024,f.client_size))return false;
    out=std::move(f);return true;
}
std::string version_install_path(std::string_view id){return valid_version_id(id)?"sdmc:/voxellink-versions/"+std::string(id):std::string();}
bool load_version_installation(const std::string& root,const CatalogVersion& catalog,VersionInstallation& out){
    const std::string source="26.4.1";
    if(!valid_install_entry(catalog,source))return false;
    std::string record,metadata;VersionFiles files;
    if(!read_bounded(root+"/installation.vli",record)||record!=installation_record(catalog,source)||
       !read_bounded(root+"/version.json",metadata)||!parse_version_metadata(metadata,catalog,files))return false;
    out={catalog.id,source,catalog.sha1,catalog.protocol,version_capability_for_id(catalog.id).wire_abi};return true;
}
bool install_cached_version_metadata(const std::string& source,const std::string& root,const CatalogVersion& catalog,std::string_view source_version,VersionInstallation& out){
    std::string bytes;
    return read_bounded(source,bytes)&&publish_installation(bytes,root,catalog,source_version,out);
}
bool remove_version_installation(const std::string& root,const CatalogVersion& catalog,bool confirmed){
    VersionInstallation installed;
    if(!confirmed||!load_version_installation(root,catalog,installed))return false;
    // Receipt first: any interrupted removal must cease advertising an
    // installed version. Its verified content can be reacquired normally.
    return unlink((root+"/installation.vli").c_str())==0&&unlink((root+"/version.json").c_str())==0;
}

#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
void refresh_version_catalog(ResourceProgress& p,const char* ca,const std::string& path,std::vector<CatalogVersion>& out){
    p.bytes=0;p.total=0;ResourceError e=ResourceError::none;
    if(!verify_reviewed_ca_bundle(ca))e=ResourceError::trust;
    else{
        ManifestSink sink{{},p};const bool net=fetch_catalog_metadata(p,ca,"https://piston-meta.mojang.com/mc/game/version_manifest_v2.json",sink);
        std::vector<CatalogVersion> parsed;
        if(!net||p.cancel.load())e=ResourceError::network;
        else if(!parse_version_manifest(sink.bytes,parsed))e=ResourceError::integrity;
        else if(!publish_catalog(path,sink.bytes,[](std::string_view bytes){std::vector<CatalogVersion> prior;return parse_version_manifest(bytes,prior);}))e=ResourceError::filesystem;
        else{out=std::move(parsed);p.total=p.bytes.load();}
    }
    p.error=e;p.state=p.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed;
}
void refresh_fabric_loader_catalog(ResourceProgress& p,const char* ca,const std::string& path,std::string_view game,std::vector<FabricLoaderVersion>& out){
    if(!native_fabric_version_token(game,64)){p.error=ResourceError::integrity;p.state=ResourceState::failed;return;}
    const auto url=std::string("https://meta.fabricmc.net/v2/versions/loader/")+std::string(game);
    p.bytes=0;p.total=0;ResourceError e=ResourceError::none;
    if(!verify_reviewed_ca_bundle(ca))e=ResourceError::trust;
    else{
        ManifestSink sink{{},p};const bool net=fetch_catalog_metadata(p,ca,url.c_str(),sink);
        std::vector<FabricLoaderVersion> parsed;
        if(!net||p.cancel.load())e=ResourceError::network;
        else if(!parse_fabric_loader_catalog(sink.bytes,game,parsed))e=ResourceError::integrity;
        else if(!publish_catalog(path,sink.bytes,[game](std::string_view bytes){std::vector<FabricLoaderVersion> prior;return parse_fabric_loader_catalog(bytes,game,prior);}))e=ResourceError::filesystem;
        else{out=std::move(parsed);p.total=p.bytes.load();}
    }
    p.error=e;p.state=p.cancel.load()?ResourceState::cancelled:e==ResourceError::none?ResourceState::complete:ResourceState::failed;
}
void acquire_version_metadata(ResourceProgress& p,const char* ca,const std::string& root,const CatalogVersion& catalog,std::string_view source,VersionInstallation& out){
    p.bytes=0;p.total=0;ResourceError err=ResourceError::none;
    auto finish=[&](){p.error=err;p.state=p.cancel.load()?ResourceState::cancelled:err==ResourceError::none?ResourceState::complete:ResourceState::failed;};
    if(!valid_install_entry(catalog,source)){err=ResourceError::integrity;finish();return;}
    if(load_version_installation(root,catalog,out)){finish();return;}
    if(!verify_reviewed_ca_bundle(ca)){err=ResourceError::trust;finish();return;}
    // Existing unverified version metadata is never silently overwritten.
    // Explicit Install/Repair can retain these exact generated files.
    for(const auto* name:{"version.json","installation.vli","version.json.stage","installation.vli.stage"}){
        auto path=root+"/"+name;struct stat s{};
        if(stat(path.c_str(),&s)==0){
            if(!p.repair_invalid||!S_ISREG(s.st_mode)){err=ResourceError::existing_invalid;finish();return;}
            bool moved=false;
            for(unsigned n=1;n<=8;++n){
                auto retained=path+".retained-"+std::to_string(n);
                if(stat(retained.c_str(),&s)!=0&&errno==ENOENT&&rename(path.c_str(),retained.c_str())==0){moved=true;break;}
            }
            if(!moved){err=ResourceError::filesystem;finish();return;}
        }else if(errno!=ENOENT){err=ResourceError::filesystem;finish();return;}
    }
    ManifestSink sink{{},p};CURL* curl=curl_easy_init();bool ok=curl;
#define OPT(key,value) if(ok)ok=curl_easy_setopt(curl,key,value)==CURLE_OK
    OPT(CURLOPT_URL,catalog.url.c_str());OPT(CURLOPT_USERAGENT,"VoxelLink3DS");
    OPT(CURLOPT_PROTOCOLS_STR,"https");OPT(CURLOPT_PROXY,"");OPT(CURLOPT_FOLLOWLOCATION,0L);
    OPT(CURLOPT_SSL_VERIFYPEER,1L);OPT(CURLOPT_SSL_VERIFYHOST,2L);OPT(CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
    OPT(CURLOPT_CAINFO,ca);OPT(CURLOPT_NOSIGNAL,1L);OPT(CURLOPT_CONNECTTIMEOUT_MS,15000L);OPT(CURLOPT_TIMEOUT_MS,90000L);
    OPT(CURLOPT_FAILONERROR,1L);OPT(CURLOPT_WRITEFUNCTION,accept_manifest);OPT(CURLOPT_WRITEDATA,&sink);
    OPT(CURLOPT_NOPROGRESS,0L);OPT(CURLOPT_XFERINFOFUNCTION,progress_manifest);OPT(CURLOPT_XFERINFODATA,&p);
#undef OPT
    long code=0;bool net=ok&&curl_easy_perform(curl)==CURLE_OK&&curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&code)==CURLE_OK&&code==200;
    if(curl)curl_easy_cleanup(curl);
    if(!net||p.cancel.load())err=ResourceError::network;
    else if(!publish_installation(sink.bytes,root,catalog,source,out))err=ResourceError::integrity;
    else p.total=p.bytes.load();
    finish();
}

#endif
}
