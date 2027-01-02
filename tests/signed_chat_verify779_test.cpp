// Neutral generated RSA identities. No account data or network.
#include "gameplay_wire.hpp"
#include <openssl/evp.h>
#include <openssl/rsa.h>
#include <openssl/x509.h>
#include <cassert>
#include <ctime>
#include <cstdio>
using namespace mc;
static void be(Bytes& b,uint64_t v,unsigned n){while(n)b.push_back(uint8_t(v>>(8*--n)));}
static EVP_PKEY* keygen(){
    auto* ctx=EVP_PKEY_CTX_new_id(EVP_PKEY_RSA,nullptr);assert(ctx);
    EVP_PKEY* key=nullptr;assert(EVP_PKEY_keygen_init(ctx)==1);
    assert(EVP_PKEY_CTX_set_rsa_keygen_bits(ctx,2048)==1&&EVP_PKEY_keygen(ctx,&key)==1);
    EVP_PKEY_CTX_free(ctx);return key;
}
static Bytes public_der(EVP_PKEY* key){int n=i2d_PUBKEY(key,nullptr);assert(n>0);Bytes out(n);auto* ptr=out.data();assert(i2d_PUBKEY(key,&ptr)==n);return out;}
static Bytes sign(EVP_PKEY* key,const EVP_MD* md,const Bytes& data){
    auto* ctx=EVP_MD_CTX_new();assert(ctx&&EVP_DigestSignInit(ctx,nullptr,md,nullptr,key)==1);
    size_t n=0;assert(EVP_DigestSign(ctx,nullptr,&n,data.data(),data.size())==1);
    Bytes sig(n);assert(EVP_DigestSign(ctx,sig.data(),&n,data.data(),data.size())==1);sig.resize(n);
    EVP_MD_CTX_free(ctx);return sig;
}
static void blob(Bytes& b,const Bytes& source){put_var(b,source.size());b.insert(b.end(),source.begin(),source.end());}
static void plain(Bytes& b,const char* text){b.push_back(8);const std::string s(text);be(b,s.size(),2);b.insert(b.end(),s.begin(),s.end());}
int main(){
    auto* authority=keygen();auto* actor=keygen();
    const auto root=public_der(authority),pub=public_der(actor);
    PlayerUuid779 uuid{},session{};uuid[15]=7;session[15]=8;
    const uint64_t stamp=uint64_t(std::time(nullptr))*1000,expiry=stamp+60000;
    Bytes cert(uuid.begin(),uuid.end());be(cert,expiry,8);cert.insert(cert.end(),pub.begin(),pub.end());
    const auto cert_sig=sign(authority,EVP_sha1(),cert);
    Bytes roster{3};put_var(roster,1);roster.insert(roster.end(),uuid.begin(),uuid.end());
    put_string(roster,"NeutralPlayer",64);put_var(roster,0);roster.push_back(1);
    roster.insert(roster.end(),session.begin(),session.end());be(roster,expiry,8);blob(roster,pub);blob(roster,cert_sig);
    Gameplay g;GameplayWire779 wire;wire.set_chat_roots({root});
    assert(wire.apply(72,roster,g)==GameplayWireResult::handled);
    auto packet=[&](uint32_t index,const std::string& text,const Bytes& previous,bool tamper,bool modified){
        Bytes body;be(body,1,4);body.insert(body.end(),uuid.begin(),uuid.end());body.insert(body.end(),session.begin(),session.end());be(body,index,4);
        be(body,1234+index,8);be(body,stamp/1000,8);be(body,text.size(),4);body.insert(body.end(),text.begin(),text.end());
        be(body,previous.empty()?0:1,4);body.insert(body.end(),previous.begin(),previous.end());
        auto sig=sign(actor,EVP_sha256(),body);assert(sig.size()==256);
        Bytes pkt;put_var(pkt,index);pkt.insert(pkt.end(),uuid.begin(),uuid.end());put_var(pkt,index);pkt.push_back(1);
        pkt.insert(pkt.end(),sig.begin(),sig.end());put_string(pkt,tamper?"tampered":text,1024);be(pkt,stamp,8);be(pkt,1234+index,8);
        put_var(pkt,previous.empty()?0:1);if(!previous.empty())put_var(pkt,1); // cache entry 0
        pkt.push_back(modified);if(modified)plain(pkt,"Server edit");
        put_var(pkt,0);put_var(pkt,1);plain(pkt,"Server chosen display");pkt.push_back(0);
        return std::make_pair(pkt,sig);
    };
    auto first=packet(0,"Hello",{},false,false);
    assert(wire.apply(67,first.first,g)==GameplayWireResult::handled);
    assert(g.chat_history().back()=="[verified signature] NeutralPlayer: Hello");
    auto second=packet(1,"Next",first.second,false,false);
    assert(wire.apply(67,second.first,g)==GameplayWireResult::handled);
    assert(g.chat_history().back()=="[verified signature] NeutralPlayer: Next");
    Bytes delete_first{0};delete_first.insert(delete_first.end(),first.second.begin(),first.second.end());
    assert(wire.apply(32,delete_first,g)==GameplayWireResult::handled&&g.chat_history()[g.chat_history().size()-2]=="[message deleted by server]"&&g.chat_history().back()=="[verified signature] NeutralPlayer: Next");
    assert(wire.apply(32,delete_first,g)==GameplayWireResult::ignored);
    assert(wire.apply(32,Bytes{1},g)==GameplayWireResult::handled&&g.chat_history().back()=="[message deleted by server]");
    assert(wire.apply(32,Bytes{129,1},g)==GameplayWireResult::unsupported);

    auto modified=packet(2,"Original",second.second,false,true);
    assert(wire.apply(67,modified.first,g)==GameplayWireResult::handled);
    assert(g.chat_history().back().find("[modified/filtered] ")==0);
    auto bad=packet(3,"Tampered",modified.second,true,false);
    assert(wire.apply(67,bad.first,g)==GameplayWireResult::handled);
    assert(g.chat_history().back().find("[invalid signature] ")==0);
    assert(wire.apply(67,first.first,g)==GameplayWireResult::handled);
    assert(g.chat_history().back().find("[invalid signature] ")==0);
    GameplayWire779 untrusted;Gameplay other;
    assert(untrusted.apply(72,roster,other)==GameplayWireResult::handled);
    assert(untrusted.apply(67,first.first,other)==GameplayWireResult::handled);
    assert(other.chat_history().back().find("[signature valid; identity unverified] ")==0);
    auto truncated=first.first;truncated.pop_back();
    assert(untrusted.apply(67,truncated,other)==GameplayWireResult::unsupported);
    ChatSignature779 acknowledged{};assert(!untrusted.received_chat_signature(acknowledged));
    EVP_PKEY_free(actor);EVP_PKEY_free(authority);
    std::puts("PASS neutral RSA signed body, exact packed Last Seen cache, trust chain, modified/tampered/replayed/unknown-root labels and malformed ACK rejection");
}
