#include "tcp_client.hpp"
#ifdef __3DS__
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>
#else
#include <openssl/hmac.h>
#include <openssl/sha.h>
#endif
namespace companion {namespace {
bool mac(const Digest& k,const uint8_t* p,size_t n,Digest& out){
#ifdef __3DS__
 auto md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);return md&&mbedtls_md_hmac(md,k.data(),k.size(),p,n,out.data())==0;
#else
 unsigned len=0;return HMAC(EVP_sha256(),k.data(),int(k.size()),p,n,out.data(),&len)&&len==out.size();
#endif
}
bool hash(const uint8_t*p,size_t n,Digest& out){
#ifdef __3DS__
 return mbedtls_sha256_ret(p,n,out.data(),0)==0;
#else
 return SHA256(p,n,out.data())!=nullptr;
#endif
}
}
Crypto platform_crypto(bool(*random)(uint8_t*,size_t)){return {random,mac,hash};}
}
