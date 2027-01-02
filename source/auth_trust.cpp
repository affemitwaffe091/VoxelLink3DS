#include "auth_trust.hpp"
#include <cstdio>
#include <cstdint>
#include <cerrno>
#include <string>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#ifdef __3DS__
#include "reviewed_ca_pem.h"
#endif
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
bool seed_reviewed_ca_bundle(const char* path,const void* bytes,size_t length) noexcept {
    if(!path||!*path||!bytes||length!=reviewed_ca_bytes)return false;
    struct stat st{};
    if(stat(path,&st)==0)return S_ISREG(st.st_mode)&&verify_reviewed_ca_bundle(path);
    if(errno!=ENOENT)return false;
    std::string staged=std::string(path)+".bootstrap";
    // A previous interruption may have left a fully verified staging file.
    // Never delete an unidentified file or silently replace a user's CA file.
    if(stat(staged.c_str(),&st)==0){
        if(!S_ISREG(st.st_mode)||!verify_reviewed_ca_bundle(staged.c_str()))return false;
    }else{
        if(errno!=ENOENT)return false;
        int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifdef O_NOFOLLOW
        flags|=O_NOFOLLOW;
#endif
        int fd=open(staged.c_str(),flags,0600);
        if(fd<0)return false;
        FILE* file=fdopen(fd,"wb");if(!file){close(fd);unlink(staged.c_str());return false;}
        bool good=std::fwrite(bytes,1,length,file)==length&&std::fflush(file)==0;
        if(std::fclose(file)!=0)good=false;
        if(!good||!verify_reviewed_ca_bundle(staged.c_str())){unlink(staged.c_str());return false;}
    }
    if(stat(path,&st)==0||errno!=ENOENT||rename(staged.c_str(),path)!=0)return false;
    return verify_reviewed_ca_bundle(path);
}

bool repair_reviewed_ca_bundle(const char* path,const void* bytes,size_t length,bool confirmed) noexcept {
    if(!confirmed||!path||!*path||!bytes||length!=reviewed_ca_bytes)return false;
    if(verify_reviewed_ca_bundle(path))return true;
    const auto base=std::string(path);
    auto retain=[](const std::string& file,std::string& backup){
        struct stat st{};
        if(stat(file.c_str(),&st)!=0)return errno==ENOENT;
        if(!S_ISREG(st.st_mode))return false;
        for(unsigned n=1;n<=8;++n){
            auto dest=file+".retained-"+std::to_string(n);
            if(stat(dest.c_str(),&st)!=0&&errno==ENOENT){
                if(rename(file.c_str(),dest.c_str())!=0)return false;
                backup=std::move(dest);return true;
            }
        }
        return false;
    };
    std::string old,partial;
    if(!retain(base,old))return false;
    if(!retain(base+".bootstrap",partial)){
        if(!old.empty())rename(old.c_str(),base.c_str());
        return false;
    }
    if(seed_reviewed_ca_bundle(path,bytes,length))return true;
    struct stat st{};
    if(!old.empty()&&stat(path,&st)!=0&&errno==ENOENT)rename(old.c_str(),path);
    return false;
}
#ifdef __3DS__
bool ensure_reviewed_ca_bundle(const char* path) noexcept {
    return seed_reviewed_ca_bundle(path,reviewed_ca_pem,reviewed_ca_pem_size);
}
bool repair_embedded_ca_bundle(const char* path,bool confirmed) noexcept {
    return repair_reviewed_ca_bundle(path,reviewed_ca_pem,reviewed_ca_pem_size,confirmed);
}
#endif

}
