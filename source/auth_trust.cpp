#include "auth_trust.hpp"
#include <cstdio>
#include <cstdint>
#if defined(VOXELLINK_AUTH_TRUST_MBEDTLS)
#include <mbedtls/sha256.h>
#elif defined(VOXELLINK_AUTH_TRUST_OPENSSL)
#include <openssl/evp.h>
#endif
namespace mc {
bool verify_reviewed_ca_bundle(const char* path) noexcept {
#if defined(VOXELLINK_AUTH_TRUST_MBEDTLS) || defined(VOXELLINK_AUTH_TRUST_OPENSSL)
    if(!path||!*path)return false;
    FILE* file=std::fopen(path,"rb");
    if(!file)return false;
#if defined(VOXELLINK_AUTH_TRUST_MBEDTLS)
    mbedtls_sha256_context ctx;mbedtls_sha256_init(&ctx);
    bool ok=mbedtls_sha256_starts_ret(&ctx,0)==0;
#else
    EVP_MD_CTX* ctx=EVP_MD_CTX_new();
    bool ok=ctx&&EVP_DigestInit_ex(ctx,EVP_sha256(),nullptr)==1;
#endif
    size_t total=0;uint8_t buf[4096],digest[32]{};
    while(ok){
        const size_t n=std::fread(buf,1,sizeof buf,file);
        if(n>reviewed_ca_bytes-total){ok=false;break;}
        total+=n;
        if(n){
#if defined(VOXELLINK_AUTH_TRUST_MBEDTLS)
            ok=mbedtls_sha256_update_ret(&ctx,buf,n)==0;
#else
            ok=EVP_DigestUpdate(ctx,buf,n)==1;
#endif
        }
        if(n<sizeof buf){ok&=!std::ferror(file);break;}
    }
    ok &= total==reviewed_ca_bytes;
#if defined(VOXELLINK_AUTH_TRUST_MBEDTLS)
    if(ok)ok=mbedtls_sha256_finish_ret(&ctx,digest)==0;
    mbedtls_sha256_free(&ctx);
#else
    unsigned int length=0;
    if(ok)ok=EVP_DigestFinal_ex(ctx,digest,&length)==1&&length==32;
    EVP_MD_CTX_free(ctx);
#endif
    std::fclose(file);
    constexpr char hex[]="0123456789abcdef";
    for(size_t i=0;i<32&&ok;++i)ok=hex[digest[i]>>4]==reviewed_ca_sha256[i*2]&&hex[digest[i]&15]==reviewed_ca_sha256[i*2+1];
    return ok;
#else
    (void)path;return false;
#endif
}
}
