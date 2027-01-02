#include "player_skin.hpp"
#include "auth_trust.hpp"
#include <jansson.h>
#include <curl/curl.h>
#include <mbedtls/sha256.h>
#include <mbedtls/base64.h>
#include <algorithm>
#include <vector>
#include <fstream>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#include <dirent.h>
namespace mc {
namespace {
bool hash_ok(const std::string& s){
    return s.size()>=60&&s.size()<=64&&std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
bool digest_ok(const std::vector<uint8_t>& b,const std::string& hash){
    if(!hash_ok(hash)||b.empty())return false;
    unsigned char digest[32];if(mbedtls_sha256_ret(b.data(),b.size(),digest,0))return false;
    std::string full;constexpr char hex[]="0123456789abcdef";
    for(unsigned char c:digest){full+=hex[c>>4];full+=hex[c&15];}
    return full==std::string(64-hash.size(),'0')+hash;
}
struct Response {std::vector<uint8_t> bytes;const std::atomic<bool>& cancel;};
size_t accept(char* b,size_t s,size_t n,void* context){
    auto& r=*static_cast<Response*>(context);
    if(!s||n>SIZE_MAX/s||r.cancel.load()||s*n>mod_png16_max_bytes-r.bytes.size())return 0;
    r.bytes.insert(r.bytes.end(),b,b+s*n);return s*n;
}
int progress(void* c,curl_off_t,curl_off_t,curl_off_t,curl_off_t){return static_cast<const std::atomic<bool>*>(c)->load()?1:0;}
bool read_cache(const std::string& path,std::vector<uint8_t>& b){
    std::ifstream in(path,std::ios::binary|std::ios::ate);if(!in)return false;
    auto n=in.tellg();if(n<=0||n>mod_png16_max_bytes)return false;
    b.resize(size_t(n));in.seekg(0);return bool(in.read(reinterpret_cast<char*>(b.data()),b.size()));
}
}
bool parse_player_skin_property(const std::string& property,PlayerSkinRequest& out){
    if(property.empty()||property.size()>8192)return false;
    std::vector<unsigned char> decoded(property.size());size_t written=0;
    if(mbedtls_base64_decode(decoded.data(),decoded.size(),&written,reinterpret_cast<const unsigned char*>(property.data()),property.size())||!written)return false;
    json_error_t error{};json_t* doc=json_loadb(reinterpret_cast<char*>(decoded.data()),written,JSON_REJECT_DUPLICATES,&error);
    if(!doc)return false;
    auto* textures=json_object_get(doc,"textures");auto* skin=json_object_get(textures,"SKIN");
    auto* url=json_object_get(skin,"url");auto* metadata=json_object_get(skin,"metadata");
    bool ok=false;PlayerSkinRequest next;
    if(json_is_string(url)){
        std::string u(json_string_value(url),json_string_length(url));
        const std::string tls="https://textures.minecraft.net/texture/",legacy="http://textures.minecraft.net/texture/";
        if(u.rfind(tls,0)==0)next.hash=u.substr(tls.size());
        else if(u.rfind(legacy,0)==0)next.hash=u.substr(legacy.size());
        auto* model=json_object_get(metadata,"model");
        next.slim=json_is_string(model)&&std::string(json_string_value(model))=="slim";
        ok=hash_ok(next.hash);
    }
    json_decref(doc);if(ok)out=std::move(next);return ok;
}
SkinFetch fetch_player_skin(const PlayerSkinRequest& request,const char* ca,const char* root,const std::atomic<bool>& cancel,PlayerSkinPixels& out){
    if(!hash_ok(request.hash)||cancel.load())return SkinFetch::failed;
    if(mkdir(root,0700)&&errno!=EEXIST)return SkinFetch::failed;
    const auto path=std::string(root)+"/"+request.hash+".png";
    std::vector<uint8_t> bytes;
    if(read_cache(path,bytes)&&digest_ok(bytes,request.hash)&&decode_player_skin_png(bytes.data(),bytes.size(),out))return SkinFetch::cached;
    if(!verify_reviewed_ca_bundle(ca))return SkinFetch::failed;
    Response r{{},cancel};CURL* curl=curl_easy_init();bool ok=curl!=nullptr;
    const auto url="https://textures.minecraft.net/texture/"+request.hash;
#define OPT(k,v) if(ok)ok=curl_easy_setopt(curl,k,v)==CURLE_OK
    OPT(CURLOPT_URL,url.c_str());OPT(CURLOPT_PROTOCOLS_STR,"https");
    OPT(CURLOPT_FOLLOWLOCATION,0L);OPT(CURLOPT_PROXY,"");OPT(CURLOPT_NOSIGNAL,1L);
    OPT(CURLOPT_SSL_VERIFYPEER,1L);OPT(CURLOPT_SSL_VERIFYHOST,2L);OPT(CURLOPT_CAINFO,ca);
    OPT(CURLOPT_CONNECTTIMEOUT_MS,6000L);OPT(CURLOPT_TIMEOUT_MS,15000L);OPT(CURLOPT_FAILONERROR,1L);
    OPT(CURLOPT_WRITEFUNCTION,accept);OPT(CURLOPT_WRITEDATA,&r);
    OPT(CURLOPT_NOPROGRESS,0L);OPT(CURLOPT_XFERINFOFUNCTION,progress);OPT(CURLOPT_XFERINFODATA,&cancel);
#undef OPT
    long code=0;ok=ok&&curl_easy_perform(curl)==CURLE_OK&&curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&code)==CURLE_OK&&code==200;
    if(curl)curl_easy_cleanup(curl);
    if(!ok||cancel.load()||!digest_ok(r.bytes,request.hash)||!decode_player_skin_png(r.bytes.data(),r.bytes.size(),out))return SkinFetch::failed;
    // At most 128 content-addressed PNGs on SD; beyond cap use in-memory skin.
    unsigned count=0;if(auto* d=opendir(root)){while(auto* e=readdir(d)){std::string name=e->d_name;if(name.size()>4&&name.substr(name.size()-4)==".png")++count;}closedir(d);}else return SkinFetch::downloaded;
    struct stat st{};
    if(count<128&&stat(path.c_str(),&st)!=0){
        auto part=path+".part";auto* f=std::fopen(part.c_str(),"wb");
        if(f){bool good=std::fwrite(r.bytes.data(),1,r.bytes.size(),f)==r.bytes.size();good=std::fclose(f)==0&&good;
            if(good&&!cancel.load()){if(std::rename(part.c_str(),path.c_str())!=0)std::remove(part.c_str());}else std::remove(part.c_str());}
    }
    return SkinFetch::downloaded;
}
}
