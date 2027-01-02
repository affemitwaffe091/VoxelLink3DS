#include "native_gameplay_facts.hpp"
#include <algorithm>
#ifdef __3DS__
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#endif
namespace mc {
namespace {
struct StateHash {
#ifdef __3DS__
    mbedtls_sha256_context ctx;
    bool ok=false;
    StateHash(){mbedtls_sha256_init(&ctx);ok=mbedtls_sha256_starts_ret(&ctx,0)==0;}
    ~StateHash(){mbedtls_sha256_free(&ctx);}
    void add(const void* p,size_t n){if(ok)ok=mbedtls_sha256_update_ret(&ctx,static_cast<const unsigned char*>(p),n)==0;}
    bool finish(std::array<uint8_t,32>& out){return ok&&mbedtls_sha256_finish_ret(&ctx,out.data())==0;}
#else
    EVP_MD_CTX* ctx=EVP_MD_CTX_new();
    bool ok=ctx&&EVP_DigestInit_ex(ctx,EVP_sha256(),nullptr)==1;
    ~StateHash(){EVP_MD_CTX_free(ctx);}
    void add(const void* p,size_t n){if(ok)ok=EVP_DigestUpdate(ctx,p,n)==1;}
    bool finish(std::array<uint8_t,32>& out){unsigned n=0;return ok&&EVP_DigestFinal_ex(ctx,out.data(),&n)==1&&n==32;}
#endif
    void integer(uint32_t v){
        uint8_t bytes[5];size_t n=0;do {bytes[n++]=uint8_t(v&127)|(v>127?128:0);v>>=7;}while(v);add(bytes,n);
    }
    void string(std::string_view s){integer(uint32_t(s.size()));add(s.data(),s.size());}
};
}
bool NativeGameplayFacts::blockstate_order_digest(std::array<uint8_t,32>& out)const{
    if(!receipt_verified())return false;
    auto reg=registries_.find("minecraft:block");
    if(reg==registries_.end()||reg->second.names.empty()||reg->second.names.size()!=blocks_.size())return false;
    StateHash h;constexpr char prefix[]="VL-FABRIC-BLOCKSTATES-1";
    h.add(prefix,sizeof(prefix));h.integer(uint32_t(reg->second.names.size()));
    size_t visited=0;
    for(const auto& e:reg->second.names){
        auto* b=block(e.id);if(!b||b->states.empty())return false;
        size_t ordinal=b->states.size();for(size_t i=0;i<b->states.size();++i)if(b->states[i].id==b->default_state){ordinal=i;break;}
        if(ordinal==b->states.size())return false;
        h.string(e.name);h.integer(uint32_t(ordinal));h.integer(uint32_t(b->states.size()));
        std::array<size_t,16> order{};size_t count=b->properties.size();if(count>order.size())return false;
        for(size_t i=0;i<count;++i)order[i]=i;
        std::sort(order.begin(),order.begin()+count,[&](size_t a,size_t c){return b->properties[a].name<b->properties[c].name;});
        for(auto& state:b->states){
            if(state.values.size()!=count)return false;
            h.integer(uint32_t(count));
            for(size_t j=0;j<count;++j){auto i=order[j];auto& prop=b->properties[i];if(state.values[i]>=prop.values.size())return false;h.string(prop.name);h.string(prop.values[state.values[i]]);}
            ++visited;
        }
    }
    if(visited!=state_index_.size())return false;
    std::array<uint8_t,32> result{};if(!h.finish(result))return false;out=result;return true;
}
}
