#include "texture_override.hpp"
#include <algorithm>
#include <cstring>
#include <sstream>
#ifdef __3DS__
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#endif
namespace mc {
namespace {
constexpr size_t cap=32u*1024u*1024u;
bool hex(const std::string& s,size_t n){return s.size()==n&&std::all_of(s.begin(),s.end(),[](char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f');});}
struct Hash {
#ifdef __3DS__
    mbedtls_sha256_context h;
    bool ok;
    Hash(){mbedtls_sha256_init(&h);ok=mbedtls_sha256_starts_ret(&h,0)==0;}
    ~Hash(){mbedtls_sha256_free(&h);}
    void add(const uint8_t* d,size_t n){if(ok)ok=mbedtls_sha256_update_ret(&h,d,n)==0;}
    bool finish(uint8_t* d){return ok&&mbedtls_sha256_finish_ret(&h,d)==0;}
#else
    EVP_MD_CTX* h=EVP_MD_CTX_new();bool ok=h&&EVP_DigestInit_ex(h,EVP_sha256(),nullptr)==1;
    ~Hash(){EVP_MD_CTX_free(h);}
    void add(const uint8_t* d,size_t n){if(ok)ok=EVP_DigestUpdate(h,d,n)==1;}
    bool finish(uint8_t* d){unsigned n=0;return ok&&EVP_DigestFinal_ex(h,d,&n)==1&&n==32;}
#endif
    bool string(std::string& out){uint8_t d[32]{};if(!finish(d))return false;
        const char* h="0123456789abcdef";std::string s;for(auto v:d){s+=h[v>>4];s+=h[v&15];}out.swap(s);return true;}
};
size_t length(std::istream& in){
    in.clear();in.seekg(0,std::ios::end);auto n=in.tellg();in.seekg(0);
    return in&&n>0&&uint64_t(n)<=cap?size_t(n):0;
}
bool read(std::istream& in,uint8_t* p,size_t n,Hash& h){if(!in.read(reinterpret_cast<char*>(p),n))return false;h.add(p,n);return true;}
uint32_t u32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
unsigned alpha(const std::array<uint8_t,1024>& p){unsigned a=0;for(size_t i=3;i<p.size();i+=4){if(p[i]&&p[i]!=255)return 2;if(!p[i])a=1;}return a;}
}
bool read_texture_override_manifest(std::istream& in,TextureOverrideManifest& out){
    std::string data;for(;;){int ch=in.get();if(ch<0)break;if(data.size()>=256||(ch!=10&&(ch<32||ch>126)))return false;data.push_back(char(ch));}
    if(!in.eof()||in.bad())return false;
    std::istringstream s(data);std::string magic,version,extra;TextureOverrideManifest next;
    if(!(s>>magic>>version>>next.pack_sha1>>next.base_sha256>>next.candidate_sha256)||magic!="VLO1"||version!="779"||(s>>extra)||!hex(next.pack_sha1,40)||!hex(next.base_sha256,64)||!hex(next.candidate_sha256,64))return false;
    out=std::move(next);return true;
}
bool hash_vft_stream(std::istream& in,std::string& out){return hash_vft_stream(in,out,nullptr);}
bool hash_vft_stream(std::istream& in,std::string& out,const std::atomic<bool>* cancel){
    auto cancelled=[&](){return cancel&&cancel->load(std::memory_order_relaxed);};
    if(cancelled())return false;
    size_t n=length(in);if(!n)return false;Hash h;std::array<uint8_t,1024> buf{};bool ok=true;
    while(n){if(cancelled()){ok=false;break;}size_t k=std::min(n,buf.size());if(!read(in,buf.data(),k,h)){ok=false;break;}n-=k;}
    std::string digest;ok=ok&&!cancelled()&&h.string(digest);in.clear();in.seekg(0);
    if(!ok||!in||cancelled())return false;
    out.swap(digest);return true;
}
bool verify_texture_override(std::istream& b,std::istream& c,const TextureOverrideManifest& m,TextureOverridePatch& out){
    if(!hex(m.base_sha256,64)||!hex(m.candidate_sha256,64)||!hex(m.pack_sha1,40))return false;
    const auto n=length(b);if(n<20||length(c)!=n)return false;Hash bh,ch;
    std::array<uint8_t,1024> a{},d{};
    if(!read(b,a.data(),20,bh)||!read(c,d.data(),20,ch)||!std::equal(a.begin(),a.begin()+20,d.begin())||
       std::memcmp(a.data(),"VFT4",4)||u32(a.data()+4)!=779)return false;
    const uint32_t tiles=u32(a.data()+16);if(!tiles||tiles>3136||size_t(tiles)*1024>n-20)return false;
    size_t prefix=n-20-size_t(tiles)*1024;
    while(prefix){size_t k=std::min(prefix,a.size());
        if(!read(b,a.data(),k,bh)||!read(c,d.data(),k,ch)||!std::equal(a.begin(),a.begin()+k,d.begin()))return false;
        prefix-=k;
    }
    TextureOverridePatch next;next.catalog_tiles=tiles;
    for(uint32_t i=0;i<tiles;++i){
        TextureTilePatch p;p.id=i;
        if(!read(b,p.before.data(),p.before.size(),bh)||!read(c,p.after.data(),p.after.size(),ch))return false;
        if(p.before==p.after)continue;
        if(i==0||alpha(p.before)!=alpha(p.after)||next.tiles.size()>=texture_override_cap)return false;
        next.tiles.push_back(std::move(p));
    }
    std::string base_hash,candidate_hash;
    if(next.tiles.empty()||!bh.string(base_hash)||!ch.string(candidate_hash)||base_hash!=m.base_sha256||candidate_hash!=m.candidate_sha256)return false;
    out=std::move(next);return true;
}
}
