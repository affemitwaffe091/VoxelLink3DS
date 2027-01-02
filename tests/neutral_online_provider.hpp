#pragma once
#include "online_join779.hpp"
#include <cassert>
#include <chrono>
#include <cstring>
#include <openssl/evp.h>
#include <openssl/x509.h>
using namespace mc;
struct NeutralProvider final:OnlineJoin779 {
    AuthProfile profile{};uint64_t epoch=4;
    bool available=true,allow=true,refuse=false,change_epoch_on_cancel=false,legacy_mode=false;
    unsigned requests=0,cancels=0;uint64_t ticket=0;
    std::string digest,expected_signed_argument="neutral proof";
    OnlineChatCertificate779 certificate;
    EVP_PKEY* neutral_private=nullptr;
    uint64_t sign_ticket=0;
    ChatSignResult779 signed_result{};
    ~NeutralProvider()override{EVP_PKEY_free(neutral_private);}
    bool request_chat_signature(uint64_t e,const ChatSignRequest779& r,uint64_t& t)override{
        if(e!=epoch||!neutral_private||sign_ticket||!r.command_argument||r.text!=expected_signed_argument||r.index!=0||!r.last_seen.empty())return false;
        std::vector<uint8_t> data;
        auto be=[&](uint64_t v,unsigned n){while(n)data.push_back(uint8_t(v>>(8*--n)));};
        be(1,4);data.insert(data.end(),15,0);data.push_back(1);
        data.insert(data.end(),r.session_uuid.begin(),r.session_uuid.end());be(r.index,4);signed_result.salt=0x123456789abcdef0ull;
        be(signed_result.salt,8);be(r.stamp/1000,8);be(r.text.size(),4);data.insert(data.end(),r.text.begin(),r.text.end());be(0,4);
        size_t length=signed_result.signature.size();EVP_MD_CTX* ctx=EVP_MD_CTX_new();
        bool ok=ctx&&EVP_DigestSignInit(ctx,nullptr,EVP_sha256(),nullptr,neutral_private)==1&&EVP_DigestSign(ctx,signed_result.signature.data(),&length,data.data(),data.size())==1&&length==256;
        EVP_MD_CTX_free(ctx);if(!ok)return false;t=sign_ticket=7;return true;
    }
    AuthJoinReceipt chat_signature_result(uint64_t t,ChatSignResult779& out)override{if(t!=sign_ticket||!t)return AuthJoinReceipt::refused;out=signed_result;return AuthJoinReceipt::accepted;}
    void cancel_chat_signature(uint64_t t)override{if(t==sign_ticket)sign_ticket=0;}

    std::chrono::steady_clock::time_point accepted_at{};
    NeutralProvider(){std::strcpy(profile.name.data(),"NeutralOwner");std::strcpy(profile.uuid.data(),"00000000000000000000000000000001");}
    bool online_chat_certificate(uint64_t e,OnlineChatCertificate779& out)const override{
        if(e!=epoch||!ticket||certificate.public_key_der.empty())return false;
        out=certificate;return true;
    }
    // Synthetic ephemeral RSA key only for checking the public wire layout;
    // this signature is deliberately NOT a real service signature.
    void make_neutral_certificate(){
        EVP_PKEY_CTX* ctx=EVP_PKEY_CTX_new_id(EVP_PKEY_RSA,nullptr);EVP_PKEY* key=nullptr;
        assert(ctx&&EVP_PKEY_keygen_init(ctx)>0&&EVP_PKEY_CTX_set_rsa_keygen_bits(ctx,2048)>0&&EVP_PKEY_keygen(ctx,&key)>0);
        int n=i2d_PUBKEY(key,nullptr);assert(n>0&&n<=1024);certificate.public_key_der.resize(size_t(n));
        auto* p=certificate.public_key_der.data();assert(i2d_PUBKEY(key,&p)==n);EVP_PKEY_free(neutral_private);neutral_private=key;EVP_PKEY_CTX_free(ctx);
        certificate.session_uuid[7]=1;certificate.session_uuid[15]=2;certificate.expires_at_ms=1924992000123ull;certificate.signature={1,2,3};
    }
    bool online_profile(AuthProfile& p,uint64_t& e)const override{if(!available)return false;p=profile;e=epoch;return true;}
    bool request_session_join(const AuthProfile& p,uint64_t captured,std::string_view d,uint64_t& t,bool local,AuthSessionDigest format)override{
        assert(p.uuid==profile.uuid&&p.name==profile.name&&captured==epoch&&local&&format==(legacy_mode?AuthSessionDigest::legacy_signed_hex:AuthSessionDigest::protocol779_base32hex));
        if(!allow)return false;
        if(legacy_mode){assert(!d.empty());auto hex=d;if(hex.front()=='-')hex.remove_prefix(1);assert(!hex.empty()&&hex.size()<=40&&hex.find_first_not_of("0123456789abcdef")==std::string_view::npos);}
        else assert(d.size()==40&&d.find_first_not_of("0123456789ABCDEFGHIJKLMNOPQRSTUV")==std::string_view::npos);
        digest=d;++requests;t=ticket=1;accepted_at=std::chrono::steady_clock::now()+std::chrono::milliseconds(200);return true;
    }
    AuthJoinReceipt session_join_result(uint64_t t)const override{
        if(t!=ticket||refuse)return AuthJoinReceipt::refused;
        return std::chrono::steady_clock::now()<accepted_at?AuthJoinReceipt::pending:AuthJoinReceipt::accepted;
    }
    void cancel_session_join(uint64_t t)override{assert(t==ticket);ticket=0;++cancels;if(change_epoch_on_cancel)++epoch;}
};
