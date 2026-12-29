#ifdef VOXELLINK_TRANSPORT_CRYPTO
#include "mc_crypto779.hpp"
#include <algorithm>
#include <cstring>
#include <new>
#ifdef __3DS__
#include <3ds.h>
#include <mbedtls/aes.h>
#include <mbedtls/ecdh.h>
#include <mbedtls/ecp.h>
#include <mbedtls/md.h>
#include <mbedtls/platform_util.h>
#else
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#endif
namespace mc {
namespace {
constexpr uint8_t x25519_spki[]={0x30,0x2a,0x30,0x05,0x06,0x03,0x2b,0x65,0x6e,0x03,0x21,0x00};
using Digest=std::array<uint8_t,32>;
void erase_secret(void* p,size_t n){
#ifdef __3DS__
    mbedtls_platform_zeroize(p,n);
#else
    OPENSSL_cleanse(p,n);
#endif
}
struct Secret { Digest bytes{}; ~Secret(){erase_secret(bytes.data(),bytes.size());} };
bool mac(const uint8_t* key,size_t keysz,const uint8_t* data,size_t n,Digest& result){
#ifdef __3DS__
    return mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),key,keysz,data,n,result.data())==0;
#else
    unsigned int got=0;
    return HMAC(EVP_sha256(),key,int(keysz),data,n,result.data(),&got)!=nullptr&&got==result.size();
#endif
}
bool derive(const Digest& prk,const std::string& label,Digest& out){
    Bytes b(label.begin(),label.end());b.push_back(1);
    return mac(prk.data(),prk.size(),b.data(),b.size(),out);
}
void append_be(Bytes& b,uint64_t v,unsigned count){while(count)b.push_back(uint8_t(v>>(8*--count)));}
void append(Bytes& b,const std::string& s){b.insert(b.end(),s.begin(),s.end());}
void append(Bytes& b,const Bytes& s){b.insert(b.end(),s.begin(),s.end());}
std::string base32hex25(const Digest& d){
    static constexpr char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUV";
    std::string s; s.reserve(40);
    uint32_t acc=0;unsigned bits=0;
    for(size_t i=0;i<25;i++){
        acc=(acc<<8)|d[i];bits+=8;
        while(bits>=5){bits-=5;s.push_back(alphabet[(acc>>bits)&31]);}
    }
    return s;
}
// IV generation is specified by Java's deterministic Random byte sequence
// seeded with the signed 32-bit array-hash of the integrity tag. This is
// protocol compatibility, not a random entropy source for the key pair.
std::array<uint8_t,32> protocol_ivs(const Digest& tag){
    uint32_t hash=1;
    for(uint8_t x:tag){int v=x<128?int(x):int(x)-256;hash=hash*31u+uint32_t(v);}
    int32_t signed_hash;std::memcpy(&signed_hash,&hash,4);
    constexpr uint64_t mask=(uint64_t(1)<<48)-1;
    uint64_t state=(uint64_t(int64_t(signed_hash))^0x5deece66dull)&mask;
    std::array<uint8_t,32> iv{};
    for(size_t i=0;i<iv.size();){state=(state*0x5deece66dull+11)&mask;uint32_t word=uint32_t(state>>16);for(unsigned j=0;j<4;j++)iv[i++]=uint8_t(word>>(8*j));}
    return iv;
}
#ifdef __3DS__
int random_bytes(void*,unsigned char* out,size_t n){return R_SUCCEEDED(PS_GenerateRandomBytes(out,n))?0:-1;}
#endif
bool exchange(const uint8_t* remote,Digest& pub,Digest& shared){
#ifdef __3DS__
    Result init=psInit();
    if(R_FAILED(init))return false;
    mbedtls_ecp_keypair key;mbedtls_ecp_keypair_init(&key);
    mbedtls_ecp_point peer;mbedtls_ecp_point_init(&peer);
    mbedtls_mpi result;mbedtls_mpi_init(&result);
    size_t written=0;
    bool ok=mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_CURVE25519,&key,random_bytes,nullptr)==0 &&
        mbedtls_ecp_point_write_binary(&key.grp,&key.Q,MBEDTLS_ECP_PF_UNCOMPRESSED,&written,pub.data(),pub.size())==0 &&
        written==pub.size() &&
        mbedtls_ecp_point_read_binary(&key.grp,&peer,remote,32)==0 &&
        mbedtls_ecdh_compute_shared(&key.grp,&result,&peer,&key.d,random_bytes,nullptr)==0 &&
        mbedtls_mpi_write_binary_le(&result,shared.data(),shared.size())==0;
    mbedtls_mpi_free(&result);mbedtls_ecp_point_free(&peer);mbedtls_ecp_keypair_free(&key);
    psExit();
#else
    EVP_PKEY_CTX* generator=EVP_PKEY_CTX_new_id(EVP_PKEY_X25519,nullptr);
    EVP_PKEY* key=nullptr;
    EVP_PKEY* peer=EVP_PKEY_new_raw_public_key(EVP_PKEY_X25519,nullptr,remote,32);
    EVP_PKEY_CTX* derive_ctx=nullptr;
    size_t public_size=32,shared_size=32;
    bool ok=generator&&peer&&EVP_PKEY_keygen_init(generator)>0&&EVP_PKEY_keygen(generator,&key)>0&&
        EVP_PKEY_get_raw_public_key(key,pub.data(),&public_size)>0&&public_size==32;
    if(ok){derive_ctx=EVP_PKEY_CTX_new(key,nullptr);ok=derive_ctx&&EVP_PKEY_derive_init(derive_ctx)>0&&EVP_PKEY_derive_set_peer(derive_ctx,peer)>0&&EVP_PKEY_derive(derive_ctx,shared.data(),&shared_size)>0&&shared_size==32;}
    EVP_PKEY_CTX_free(derive_ctx);EVP_PKEY_free(key);EVP_PKEY_free(peer);EVP_PKEY_CTX_free(generator);
#endif
    uint8_t nonzero=0;for(uint8_t c:shared)nonzero|=c;
    return ok&&nonzero!=0;
}
}
struct Crypto779::Impl {
    bool initialized=false;
#ifdef __3DS__
    mbedtls_aes_context out,in;
    std::array<uint8_t,16> out_iv{},in_iv{};
    Impl(){mbedtls_aes_init(&out);mbedtls_aes_init(&in);}
    ~Impl(){mbedtls_aes_free(&out);mbedtls_aes_free(&in);erase_secret(out_iv.data(),16);erase_secret(in_iv.data(),16);}
    bool init(const Digest& send,const Digest& recv,const std::array<uint8_t,32>& iv){
        std::copy_n(iv.begin(),16,in_iv.begin());std::copy_n(iv.begin()+16,16,out_iv.begin());
        return initialized=mbedtls_aes_setkey_enc(&out,send.data(),128)==0&&mbedtls_aes_setkey_enc(&in,recv.data(),128)==0;
    }
    bool update(Bytes& b,bool encrypting){
        if(!initialized||b.size()>2*max_frame+16)return false;
        Bytes result(b.size());
        if(!b.empty()&&mbedtls_aes_crypt_cfb8(encrypting?&out:&in,encrypting?MBEDTLS_AES_ENCRYPT:MBEDTLS_AES_DECRYPT,b.size(),encrypting?out_iv.data():in_iv.data(),b.data(),result.data())!=0)return false;
        b=std::move(result);return true;
    }
#else
    EVP_CIPHER_CTX* out=EVP_CIPHER_CTX_new();
    EVP_CIPHER_CTX* in=EVP_CIPHER_CTX_new();
    ~Impl(){EVP_CIPHER_CTX_free(out);EVP_CIPHER_CTX_free(in);}
    bool init(const Digest& send,const Digest& recv,const std::array<uint8_t,32>& iv){
        return initialized=out&&in&&EVP_EncryptInit_ex(out,EVP_aes_128_cfb8(),nullptr,send.data(),iv.data()+16)>0&&EVP_DecryptInit_ex(in,EVP_aes_128_cfb8(),nullptr,recv.data(),iv.data())>0;
    }
    bool update(Bytes& b,bool encrypting){
        if(!initialized||b.size()>2*max_frame+16)return false;
        if(b.empty())return true;
        Bytes result(b.size()+16);int got=0;
        int rc=encrypting?EVP_EncryptUpdate(out,result.data(),&got,b.data(),int(b.size())):EVP_DecryptUpdate(in,result.data(),&got,b.data(),int(b.size()));
        if(rc<=0||got!=int(b.size()))return false;
        result.resize(size_t(got));b=std::move(result);return true;
    }
#endif
};
Crypto779::Crypto779()=default;
Crypto779::~Crypto779()=default;
Crypto779::Crypto779(Crypto779&&) noexcept=default;
Crypto779& Crypto779::operator=(Crypto779&&) noexcept=default;
bool Crypto779::ready()const{return impl_&&impl_->initialized;}
bool Crypto779::encrypt(Bytes& b){return ready()&&impl_->update(b,true);}
bool Crypto779::decrypt(Bytes& b){return ready()&&impl_->update(b,false);}
bool Crypto779::prepare(const Bytes& server,const std::string& server_id,const std::string& name,uint64_t salt,bool authentication_requested,KeyResponse779& response){
    response={};impl_.reset();
    if(server.size()!=sizeof x25519_spki+32||!std::equal(std::begin(x25519_spki),std::end(x25519_spki),server.begin())||server_id.size()>64||name.empty()||name.size()>16)return false;
    Digest public_raw{};
    Secret shared,prk,send,recv,auth,verify;
    if(!exchange(server.data()+sizeof x25519_spki,public_raw,shared.bytes))return false;
    KeyResponse779 result;result.public_key_der.assign(std::begin(x25519_spki),std::end(x25519_spki));result.public_key_der.insert(result.public_key_der.end(),public_raw.begin(),public_raw.end());
    // Wire salt is 8-byte big endian followed by the protocol's fixed 24-byte salt.
    Bytes salt_bytes;append_be(salt_bytes,salt,8);
    Bytes kdf_salt=salt_bytes;
    append_be(kdf_salt,3195254534265565831ull,8);append_be(kdf_salt,8302438179253405948ull,8);append_be(kdf_salt,6794457759077931664ull,8);
    if(!mac(kdf_salt.data(),kdf_salt.size(),shared.bytes.data(),32,prk.bytes))return false;
    std::string identity="a="+server_id+";b="+name;
    const auto connection=identity+";protocol=779";
    if(!derive(prk.bytes,"a_to_b;"+connection,recv.bytes)||!derive(prk.bytes,"b_to_a;"+connection,send.bytes)||
       !derive(prk.bytes,"authenticate;"+identity,auth.bytes)||!derive(prk.bytes,"verify;"+identity,verify.bytes))return false;
    Bytes transcript;append_be(transcript,779,4);
    transcript.push_back('+');append(transcript,salt_bytes);transcript.push_back('+');transcript.push_back(authentication_requested?1:2);
    transcript.push_back('+');append(transcript,server_id);transcript.push_back('+');append(transcript,server);transcript.push_back('+');append(transcript,name);transcript.push_back('+');append(transcript,result.public_key_der);
    if(!mac(verify.bytes.data(),32,transcript.data(),transcript.size(),result.integrity))return false;
    Bytes keys=server;keys.push_back('+');append(keys,result.public_key_der);
    Secret digest;
    if(!mac(auth.bytes.data(),32,keys.data(),keys.size(),digest.bytes))return false;
    result.session_digest=base32hex25(digest.bytes);
    std::unique_ptr<Impl> candidate(new(std::nothrow) Impl);
    if(!candidate||!candidate->init(send.bytes,recv.bytes,protocol_ivs(result.integrity)))return false;
    impl_=std::move(candidate);response=std::move(result);return true;
}
}
#endif
