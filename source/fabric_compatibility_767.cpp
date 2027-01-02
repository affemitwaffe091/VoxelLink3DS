#include "fabric_compatibility_767.hpp"
#include <vector>
#include <algorithm>
#ifdef __3DS__
#include <mbedtls/sha256.h>
#else
#include <openssl/sha.h>
#endif
namespace mc { namespace {
void var(std::vector<uint8_t>& b,uint32_t x){do{uint8_t v=x&127;x>>=7;b.push_back(v|(x?128:0));}while(x);}
void str(std::vector<uint8_t>& b,std::string_view s){var(b,uint32_t(s.size()));b.insert(b.end(),s.begin(),s.end());}
void be32(std::vector<uint8_t>& b,uint32_t x){for(int i=3;i>=0;i--)b.push_back(uint8_t(x>>(i*8)));}
bool rawhex(std::vector<uint8_t>& b,std::string_view s,size_t n){if(!native_digest(s,2*n))return false;
 auto val=[](char c){return uint8_t(c<='9'?c-'0':c-'a'+10);};
 for(size_t i=0;i<s.size();i+=2)b.push_back(uint8_t((val(s[i])<<4)|val(s[i+1])));
 return true;
}
bool hash(const std::vector<uint8_t>& b,FabricDigest767& out){
#ifdef __3DS__
 return mbedtls_sha256_ret(b.data(),b.size(),out.data(),0)==0;
#else
 return SHA256(b.data(),b.size(),out.data())!=nullptr;
#endif
}
bool empty_digest(const FabricDigest767& d){return std::all_of(d.begin(),d.end(),[](uint8_t b){return b==0;});}
struct Reader {
 const uint8_t* b;size_t n,p=0;
 bool v(uint32_t& x){x=0;for(unsigned i=0;i<5;i++){if(p==n)return false;uint8_t t=b[p++];if(i==4&&(t&0xf0))return false;x|=uint32_t(t&127)<<(7*i);if(!(t&128))return !i||(t&127);}return false;}
 bool text(std::string& s,size_t max){uint32_t count;if(!v(count)||!count||count>max||count>n-p)return false;s.assign(reinterpret_cast<const char*>(b+p),count);p+=count;return true;}
 bool digest(FabricDigest767& d){if(d.size()>n-p)return false;std::copy_n(b+p,d.size(),d.begin());p+=d.size();return !empty_digest(d);}
};
}
bool fabric_identity_digest_767(const NativeCompatibilityIdentity& id,FabricDigest767& out){
 if(!id.valid()||id.protocol!=767||id.game_version!="1.21.1")return false;
 constexpr char label[]="VL-FABRIC-IDENTITY-1";
 std::vector<uint8_t> b(label,label+sizeof label);
 be32(b,id.protocol);str(b,id.game_version);str(b,id.fabric_loader);str(b,id.fabric_api);var(b,uint32_t(id.artifacts.size()));
 for(const auto& a:id.artifacts){str(b,a.mod_id);str(b,a.version);be32(b,a.size);
  if(!rawhex(b,a.sha1,20)||!rawhex(b,a.sha512,64))return false;
 }
 FabricDigest767 next;if(!hash(b,next))return false;out=next;return true;
}
bool decode_fabric_compatibility_767(const uint8_t* data,size_t n,FabricCompatibilityOffer767& out){
 if(!data||n<68||n>512)return false;
 Reader r{data,n};FabricCompatibilityOffer767 next;uint32_t schema;
 if(!r.v(schema)||schema!=1||!r.text(next.game,64)||!r.text(next.loader,64)||!r.text(next.api,128)||!r.text(next.module,64)||!r.text(next.version,128)||
    !native_fabric_version_token(next.game,64)||!native_fabric_version_token(next.loader)||!native_fabric_version_token(next.api,128)||
    !native_fabric_module_id(next.module)||!native_fabric_version_token(next.version,128)||!r.digest(next.artifacts)||!r.digest(next.blockstates)||r.p!=n)return false;
 out=std::move(next);return true;
}
bool FabricCompatibilityGate767::begin(uint64_t gen,const NativeCompatibilityIdentity& id,std::string_view module,const FabricDigest767& blocks){
 if(!gen||generation_||!native_fabric_module_id(module)||empty_digest(blocks))return false;
 const auto it=std::find_if(id.artifacts.begin(),id.artifacts.end(),[&](const auto& a){return a.mod_id==module;});
 FabricDigest767 identity;if(it==id.artifacts.end()||!fabric_identity_digest_767(id,identity))return false;
 identity_=id;module_=module;artifacts_=identity;blocks_=blocks;generation_=gen;return true;
}
bool FabricCompatibilityGate767::receive(uint64_t gen,FabricPhase767 phase,const uint8_t* data,size_t n){
 if(!gen||gen!=generation_)return false;
 if(failed_||accepted_||phase!=FabricPhase767::configuration){failed_=true;accepted_=false;return false;}
 FabricCompatibilityOffer767 offer;const auto it=std::find_if(identity_.artifacts.begin(),identity_.artifacts.end(),[&](const auto&a){return a.mod_id==module_;});
 if(!decode_fabric_compatibility_767(data,n,offer)||it==identity_.artifacts.end()||
    offer.game!=identity_.game_version||offer.loader!=identity_.fabric_loader||offer.api!=identity_.fabric_api||
    offer.module!=module_||offer.version!=it->version||offer.artifacts!=artifacts_||offer.blockstates!=blocks_){failed_=true;return false;}
 accepted_=true;return true;
}
}
