// Test-only, neutral provider. Nothing in this executable contacts
// Microsoft/Mojang or any non-loopback server; no real profile/credential.
#include "mc_protocol.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <thread>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <openssl/evp.h>
#include <openssl/x509.h>
using namespace mc;
#include "neutral_online_provider.hpp"
static bool feed_packet(Protocol&p,uint32_t id,const Bytes& body){auto b=frame(id,body);return p.feed(b.data(),b.size());}
static Bytes challenge(bool authenticated){
    // RFC 7748 public X25519 test key, SPKI encoding.
    Bytes key{0x30,0x2a,0x30,0x05,0x06,0x03,0x2b,0x65,0x6e,0x03,0x21,0,
      0x85,0x20,0xf0,0x09,0x89,0x30,0xa7,0x54,0x74,0x8b,0x7d,0xdc,0xb4,0x3e,0xf7,0x5a,
      0x0d,0xbf,0x3a,0x0d,0x26,0x38,0x1a,0xf4,0xeb,0xa4,0xa9,0x8e,0xaa,0x9b,0x4e,0x6a};
    Bytes b(8,0);put_string(b,"neutral",64);put_var(b,key.size());b.insert(b.end(),key.begin(),key.end());b.push_back(authenticated?1:0);return b;
}
static void half_close_while_pending(){
    NeutralProvider provider;Protocol protocol;SocketSession socket;
    int listener=::socket(AF_INET,SOCK_STREAM,0);assert(listener>=0);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    assert(bind(listener,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0&&listen(listener,1)==0);
    socklen_t len=sizeof(a);assert(getsockname(listener,reinterpret_cast<sockaddr*>(&a),&len)==0);
    assert(protocol.begin_online_login("127.0.0.1",ntohs(a.sin_port),provider,true)&&socket.connect_online(protocol));
    int peer=accept(listener,nullptr,nullptr);assert(peer>=0&&socket.pump(protocol));
    const auto request=frame(1,challenge(true));assert(send(peer,request.data(),request.size(),0)==ssize_t(request.size()));
    assert(shutdown(peer,SHUT_WR)==0);
    for(int i=0;i<20&&!protocol.waiting_online_join();++i){assert(socket.pump(protocol));std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    assert(protocol.waiting_online_join());const auto before=socket.sent_bytes();
    assert(!socket.pump(protocol)&&!socket.active()&&provider.cancels==1&&socket.sent_bytes()==before);
    assert(socket.error()=="peer closed during session authorization");
    close(peer);close(listener);
}
static void errors(){
    auto start=[](Protocol& p,NeutralProvider& provider){assert(p.begin_online_login("127.0.0.1",12345,provider,true));p.take_outbound();};
    {NeutralProvider a;Protocol p;assert(!p.begin_online_login("127.0.0.1",12345,a,false)&&a.requests==0);}
    {NeutralProvider a;Protocol p;a.available=false;assert(!p.begin_online_login("127.0.0.1",12345,a,true));}
    {NeutralProvider a;Protocol p;start(p,a);assert(!feed_packet(p,1,challenge(false))&&a.requests==0);}
    {NeutralProvider a;Protocol p;start(p,a);assert(!feed_packet(p,2,{})&&a.requests==0);}
    {NeutralProvider a;Protocol p;start(p,a);assert(feed_packet(p,1,challenge(true)));assert(p.waiting_online_join()&&!p.online_authorized()&&p.take_outbound().empty());assert(p.poll_online_join()&&p.take_outbound().empty());a.refuse=true;assert(!p.poll_online_join()&&a.cancels==1&&p.take_outbound().empty());}
    {NeutralProvider a;Protocol p;start(p,a);assert(feed_packet(p,1,challenge(true)));++a.epoch;assert(!p.poll_online_join()&&a.cancels==1&&p.take_outbound().empty());}
    {NeutralProvider a;Protocol p;start(p,a);assert(feed_packet(p,1,challenge(true)));assert(!feed_packet(p,6,{1})&&a.cancels==1);}
    {NeutralProvider a;Protocol p;start(p,a);assert(feed_packet(p,1,challenge(true)));p.close();assert(a.cancels==1);}
    {NeutralProvider a;Protocol p;start(p,a);assert(feed_packet(p,1,challenge(true)));a.change_epoch_on_cancel=true;a.accepted_at={};assert(!p.poll_online_join()&&a.cancels==1&&p.take_outbound().empty());}
    half_close_while_pending();
#if !defined(VOXELLINK_ADAPTER_QA)
    {NeutralProvider a;Protocol p;assert(!p.begin_online_login("127.0.0.1",12345,a,true,777)&&a.requests==0);}
#endif

    // Advertised status metadata cannot be forged via descriptions or duplicate root keys.
    auto status=[](const char* json){Protocol p;assert(p.begin_status("127.0.0.1",1));Bytes b;put_string(b,json,4096);assert(feed_packet(p,0,b));return p.status_protocol_matches();};
    assert(status(R"({"description":{"text":"neutral"},"version":{"protocol":779,"name":"26.4.1"},"players":{"max":1}})"));
    assert(status(R"({"version":{"protocol":779,"name":"Velocity 1.7.2-26.4.1"}})"));
    assert(status(R"({"version":{"protocol":778,"name":"26.4"}})"));
    assert(!status(R"({"version":{"protocol":777,"name":"26.3"}})"));
    assert(!status(R"({"version":{"protocol":779,"name":null}})"));
    assert(!status(R"({"version":{"protocol":779,"name":"Velocity","name":"26.4.1"}})"));
    assert(!status(R"({"description":{"version":{"protocol":779,"name":"26.4.1"}}})"));
    assert(!status(R"({"version":{"protocol":779,"name":"26.4.1"},"version":{"protocol":779,"name":"26.4.1"}})"));
    assert(!status(R"({"version":{"protocol":779,"name":"26.4.1","protocol":779}})"));
    assert(!status(R"({"version":{"protocol":"779","name":"26.4.1"}})"));
    assert(!status(R"({"version":{"protocol":779,"name":"26.4.1"}}junk)"));
}
int main(int argc,char** argv){
    errors();if(argc==1)return 0;
    NeutralProvider provider;provider.make_neutral_certificate();Protocol protocol;SocketSession socket;
    provider.legacy_mode=argc==3&&std::string(argv[2])=="777";
    assert(protocol.begin_online_login("127.0.0.1",uint16_t(std::atoi(argv[1])),provider,true,provider.legacy_mode?777:779)&&socket.connect_online(protocol));
    bool joined=false,teleported=false;size_t sections=0;
    protocol.on_registry=[&](const std::string& k,const std::vector<std::string>& names){assert(k=="minecraft:dimension_type"&&names==std::vector<std::string>{"minecraft:overworld"});};
    protocol.on_section=[&](int32_t x,int32_t y,int32_t z,const uint32_t* states,size_t n){assert(x==-2&&z==3&&y==int(sections)-1&&n==4096);for(size_t i=0;i<n;++i)assert(states[i]==(sections==0?0u:i%2?7u:4u));++sections;};
    protocol.on_packet=[&](State phase,uint32_t id,const Bytes& b){if(phase==State::play&&id==51){joined=protocol.dimension_joined();assert(protocol.world_metadata().online_mode&&protocol.world_metadata().secure_chat);}if(phase==State::play&&id==74){size_t off=0;uint32_t t;assert(joined&&get_var(b,off,t)==Read::ok&&t==42&&b.size()-off==60);assert(protocol.send_teleport_confirm(t,1,64,2,90,0));assert(protocol.send_move(1,64,2,90,0,false,false));assert(protocol.send_player_input(true,false,false,false,true,false,false));assert(protocol.send_tick_end());assert(protocol.send_player_loaded());teleported=true;}};
    bool pending_seen=false;
    for(int i=0;i<1000&&!(joined&&teleported&&sections==2);++i){
        if(!socket.pump(protocol)){std::fprintf(stderr,"socket %s protocol %s\n",socket.error().c_str(),protocol.error().c_str());std::abort();}
        if(protocol.waiting_online_join()){pending_seen=true;assert(!protocol.online_authorized()&&!socket.queued_send_bytes());}
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    assert(pending_seen&&joined&&teleported&&sections==2&&protocol.online_authorized()&&provider.requests==1&&provider.cancels==1);
    // Only the synthetic digest is surfaced to the independent test oracle.
    std::printf("NEUTRAL_DIGEST %s\n",provider.digest.c_str());
    for(int i=0;i<20&&socket.active();++i){if(!socket.pump(protocol))break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    socket.close();protocol.close();std::puts("neutral authorized encrypted gameplay transport PASS");
}
