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
#include <mbedtls/pk.h>
#include <mbedtls/rsa.h>
#include <mbedtls/platform_util.h>
#else
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/x509.h>
#include <openssl/rsa.h>
#include <openssl/rand.h>
#endif
namespace mc {
bool verify_rsa_signature779(const Bytes& der,const Bytes& message,const uint8_t* sig,size_t n,bool sha1){
    if(der.empty()||der.size()>2048||message.empty()||message.size()>8192||!sig||!n||n>1024)return false;
#ifdef __3DS__
    mbedtls_pk_context key;mbedtls_pk_init(&key);
    const auto kind=sha1?MBEDTLS_MD_SHA1:MBEDTLS_MD_SHA256;
    const auto* md=mbedtls_md_info_from_type(kind);unsigned char digest[32]{};
    bool valid=md&&mbedtls_pk_parse_public_key(&key,der.data(),der.size())==0&&
        mbedtls_pk_can_do(&key,MBEDTLS_PK_RSA)&&mbedtls_pk_get_bitlen(&key)>=2048&&mbedtls_pk_get_len(&key)==n&&
        mbedtls_md(md,message.data(),message.size(),digest)==0&&mbedtls_pk_verify(&key,kind,digest,mbedtls_md_get_size(md),sig,n)==0;
    mbedtls_pk_free(&key);return valid;
#else
    const auto* ptr=der.data();
    EVP_PKEY* key=d2i_PUBKEY(nullptr,&ptr,long(der.size()));
    EVP_MD_CTX* ctx=EVP_MD_CTX_new();
    bool valid=key&&ctx&&ptr==der.data()+der.size()&&EVP_PKEY_base_id(key)==EVP_PKEY_RSA&&
        EVP_PKEY_bits(key)>=2048&&EVP_PKEY_size(key)==int(n)&&
        EVP_DigestVerifyInit(ctx,nullptr,sha1?EVP_sha1():EVP_sha256(),nullptr,key)==1&&
        EVP_DigestVerify(ctx,sig,n,message.data(),message.size())==1;
    EVP_MD_CTX_free(ctx);EVP_PKEY_free(key);return valid;
#endif
}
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
namespace {
// Java's signed BigInteger hexadecimal rendering of the SHA-1 proof,
// independent of transport keys. Leading zero nibbles are omitted.
std::string signed_hex_sha1(std::array<uint8_t,20> value){
    const bool negative=(value[0]&0x80)!=0;
    if(negative){unsigned carry=1;for(auto it=value.rbegin();it!=value.rend();++it){unsigned n=unsigned(uint8_t(~*it))+carry;*it=uint8_t(n);carry=n>>8;}}
    static constexpr char digits[]="0123456789abcdef";
    std::string result;bool emitted=false;
    for(uint8_t b:value)for(unsigned shift:{4u,0u}){const auto n=(b>>shift)&15u;if(n||emitted){result.push_back(digits[n]);emitted=true;}}
    erase_secret(value.data(),value.size());
    if(result.empty())return "0";
    if(negative)result.insert(result.begin(),'-');
    return result;
}
}
bool Crypto779::prepare_legacy(const Bytes& server,const std::string& server_id,const Bytes& challenge,LegacyKeyResponse& response){
    response={};impl_.reset();
    if(server.empty()||server.size()>1024||server_id.size()>20||challenge.size()!=4||
       !std::all_of(server_id.begin(),server_id.end(),[](unsigned char c){return c>=32&&c<=126;}))return false;
    Secret secret;std::array<uint8_t,20> proof{};LegacyKeyResponse result;
    bool ok=false;
#ifdef __3DS__
    if(R_FAILED(psInit()))return false;
    mbedtls_pk_context key;mbedtls_pk_init(&key);
    mbedtls_md_context_t hash;mbedtls_md_init(&hash);
    ok=mbedtls_pk_parse_public_key(&key,server.data(),server.size())==0&&mbedtls_pk_can_do(&key,MBEDTLS_PK_RSA)&&
       mbedtls_pk_get_bitlen(&key)>=1024&&mbedtls_pk_get_bitlen(&key)<=4096&&random_bytes(nullptr,secret.bytes.data(),16)==0;
    if(ok){
        mbedtls_rsa_set_padding(mbedtls_pk_rsa(key),MBEDTLS_RSA_PKCS_V15,MBEDTLS_MD_NONE);
        const size_t key_bytes=mbedtls_pk_get_len(&key);
        auto encrypt=[&](const uint8_t* src,size_t n,Bytes& out){out.resize(key_bytes);size_t written=0;return mbedtls_pk_encrypt(&key,src,n,out.data(),&written,out.size(),random_bytes,nullptr)==0&&written==key_bytes;};
        const auto* md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA1);
        ok=encrypt(secret.bytes.data(),16,result.encrypted_secret)&&encrypt(challenge.data(),challenge.size(),result.encrypted_challenge)&&md&&
           mbedtls_md_setup(&hash,md,0)==0&&mbedtls_md_starts(&hash)==0&&mbedtls_md_update(&hash,reinterpret_cast<const uint8_t*>(server_id.data()),server_id.size())==0&&
           mbedtls_md_update(&hash,secret.bytes.data(),16)==0&&mbedtls_md_update(&hash,server.data(),server.size())==0&&mbedtls_md_finish(&hash,proof.data())==0;
    }
    mbedtls_md_free(&hash);mbedtls_pk_free(&key);psExit();
#else
    const auto* cursor=server.data();EVP_PKEY* key=d2i_PUBKEY(nullptr,&cursor,long(server.size()));
    EVP_PKEY_CTX* ctx=key?EVP_PKEY_CTX_new(key,nullptr):nullptr;EVP_MD_CTX* hash=EVP_MD_CTX_new();
    ok=key&&ctx&&hash&&cursor==server.data()+server.size()&&EVP_PKEY_base_id(key)==EVP_PKEY_RSA&&
       EVP_PKEY_bits(key)>=1024&&EVP_PKEY_bits(key)<=4096&&RAND_bytes(secret.bytes.data(),16)==1&&
       EVP_PKEY_encrypt_init(ctx)>0&&EVP_PKEY_CTX_set_rsa_padding(ctx,RSA_PKCS1_PADDING)>0;
    if(ok){
        const auto key_bytes=size_t(EVP_PKEY_size(key));
        auto encrypt=[&](const uint8_t* src,size_t n,Bytes& out){out.resize(key_bytes);size_t written=key_bytes;return EVP_PKEY_encrypt(ctx,out.data(),&written,src,n)>0&&written==key_bytes;};
        unsigned written=0;ok=encrypt(secret.bytes.data(),16,result.encrypted_secret)&&encrypt(challenge.data(),challenge.size(),result.encrypted_challenge)&&
            EVP_DigestInit_ex(hash,EVP_sha1(),nullptr)>0&&EVP_DigestUpdate(hash,server_id.data(),server_id.size())>0&&
            EVP_DigestUpdate(hash,secret.bytes.data(),16)>0&&EVP_DigestUpdate(hash,server.data(),server.size())>0&&EVP_DigestFinal_ex(hash,proof.data(),&written)>0&&written==20;
    }
    EVP_MD_CTX_free(hash);EVP_PKEY_CTX_free(ctx);EVP_PKEY_free(key);
#endif
    if(!ok){erase_secret(proof.data(),proof.size());return false;}
    result.session_digest=signed_hex_sha1(proof);erase_secret(proof.data(),proof.size());
    std::array<uint8_t,32> iv{};std::copy_n(secret.bytes.begin(),16,iv.begin());std::copy_n(secret.bytes.begin(),16,iv.begin()+16);
    std::unique_ptr<Impl> candidate(new(std::nothrow) Impl);
    ok=candidate&&candidate->init(secret.bytes,secret.bytes,iv);erase_secret(iv.data(),iv.size());
    if(!ok)return false;
    impl_=std::move(candidate);response=std::move(result);return true;
}
bool Crypto779::prepare(const Bytes& server,const std::string& server_id,const std::string& name,uint64_t salt,bool authentication_requested,KeyResponse779& response,uint32_t protocol){
    response={};impl_.reset();
    if((protocol!=778&&protocol!=779)||server.size()!=sizeof x25519_spki+32||!std::equal(std::begin(x25519_spki),std::end(x25519_spki),server.begin())||server_id.size()>64||name.empty()||name.size()>16)return false;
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
    const auto connection=identity+";protocol="+std::to_string(protocol);
    if(!derive(prk.bytes,"a_to_b;"+connection,recv.bytes)||!derive(prk.bytes,"b_to_a;"+connection,send.bytes)||
       !derive(prk.bytes,"authenticate;"+identity,auth.bytes)||!derive(prk.bytes,"verify;"+identity,verify.bytes))return false;
    Bytes transcript;append_be(transcript,protocol,4);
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
