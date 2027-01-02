#include "mc_protocol.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>
using namespace mc;
static void wait_for(SocketSession& s,Protocol& p,State target){
    for(int i=0;i<500;i++){
        if(p.state()==target)return;
        if(!s.pump(p)){std::fprintf(stderr,"socket: %s protocol: %s\n",s.error().c_str(),p.error().c_str());std::abort();}
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    std::abort();
}
static void test_errors(){
    {ServerStatus s;assert(parse_server_status(R"({"version":{"protocol":779,"name":"26.4.1"},"players":{"max":32,"online":7},"description":{"text":"Hello"}})",s));
     assert(s.protocol==779&&s.version_name=="26.4.1"&&s.online==7&&s.max_players==32&&s.description=="Hello");
     assert(version_capability(s.protocol).playable()&&!version_capability(767).playable());
     assert(parse_server_status(R"({"version":{"protocol":767,"name":"1.21"},"description":"Older server"})",s)&&s.protocol==767&&!version_capability(s.protocol).playable());
     assert(!parse_server_status(R"({"version":{"protocol":779,"protocol":767,"name":"Bad"}})",s)&&s.protocol==767);
     assert(!parse_server_status(R"({"version":{"protocol":779.0,"name":"Bad"}})",s));
     assert(parse_server_status(R"({"version":{"protocol":779,"name":"Icon"},"favicon":"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAEAAAABACAIAAAAlC+aJAAAAeklEQVR4nO3PUQkAIBTAwBfC2AYzliH8OITBAtxm7fN1wwUNaEEDWtCAFjSgBQ1oQQNa0IAWNKAFDWhBA1rQgBY0oAUNaEEDWtCAFjSgBQ1oQQNa0IAWNKAFDWhBA1rQgBY0oAUNaEEDWtCAFjSgBQ1oQQNa0IAWPHYBv5yBS8N/7EgAAAAASUVORK5CYII="})",s)&&s.favicon_png.size()==179);
     assert(parse_server_status(R"({"version":{"protocol":779,"name":"Bad icon"},"favicon":"https://example.invalid/icon.png"})",s)&&s.favicon_png.empty());
     assert(!parse_server_status(R"({"description":{"version":{"protocol":779,"name":"Bad"}}})",s));
     assert(!parse_server_status(R"({"version":{"protocol":779,"name":"Bad"},"players":{"max":-1}})",s));
    }
    {Protocol p; assert(p.begin_status("localhost",25565,true));p.take_outbound();
     Bytes body;put_string(body,R"({"version":{"protocol":779,"name":"26.4.1"}})",512);
     auto status=frame(0,body);assert(p.feed(status.data(),status.size())&&p.state()==State::status);
     auto ping=p.take_outbound();assert(ping.size()==10&&ping[0]==9&&ping[1]==1);
     assert(p.feed(ping.data(),ping.size())&&p.state()==State::status_done&&p.status_protocol_matches()&&p.status_latency_ms()>=0);
    }
    {Protocol p;assert(p.begin_status("localhost",25565));auto b=frame(0,Bytes{2,'x'});assert(!p.feed(b.data(),b.size()));assert(p.state()==State::failed);}
    {Protocol p;assert(p.begin_status("localhost",25565));Bytes b{0x80,0x80,0x80,0x80,0x10};assert(!p.feed(b.data(),b.size()));}
    {Protocol p;std::array<uint8_t,16> u{};assert(p.begin_local_login("127.0.0.1",25565,"Fixture",u));
     Bytes reason;put_string(reason,R"({"text":"Server full","extra":[{"text":" - retry later"}],"clickEvent":{"action":"open_url","value":"https://example.invalid"}})",1024);
     auto b=frame(0,reason);assert(!p.feed(b.data(),b.size())&&p.error()=="Server: Server full - retry later");}
    {Protocol p;std::array<uint8_t,16> u{};assert(!p.begin_local_login("not-local.invalid",25565,"Fixture",u));}
    {Protocol status,p;assert(!p.begin_fixture_login(status));assert(!status.verified_fixture());}
    {Protocol status,p;assert(status.begin_status("192.0.2.1",25565));Bytes body;put_string(body,"{\"version\":{\"name\":\"Synthetic 26.4.1 fixture\",\"protocol\":779},\"players\":{\"max\":1,\"online\":0},\"description\":{\"text\":\"Loopback test only\"}}",512);auto b=frame(0,body);assert(status.feed(b.data(),b.size())&&status.state()==State::status_done&&!status.verified_fixture());assert(!p.begin_fixture_login(status));}
    {Protocol status,p;assert(status.begin_status("127.0.0.1",25565));Bytes body;put_string(body,"not fixture",512);auto b=frame(0,body);assert(status.feed(b.data(),b.size())&&!status.verified_fixture());assert(!p.begin_fixture_login(status));}
    {Protocol p;std::array<uint8_t,16> u{};assert(p.begin_local_login("127.0.0.1",25565,"Fixture",u));auto b=frame(1,{});assert(!p.feed(b.data(),b.size()));assert(p.state()==State::failed);}
    {Protocol p;std::array<uint8_t,16> u{};assert(p.begin_local_login("127.0.0.1",25565,"Fixture",u));Bytes key(8,0);put_string(key,"fixture",64);put_var(key,44);key.resize(key.size()+44,0);key.push_back(1);auto b=frame(1,key);assert(!p.feed(b.data(),b.size()));assert(p.state()==State::failed&&p.take_outbound().empty());}
    {Protocol p;std::array<uint8_t,16> u{};assert(p.begin_local_login("127.0.0.1",25565,"Fixture",u));Bytes b=frame(3,{32});assert(p.feed(b.data(),b.size()));b=frame(6,{2});assert(p.feed(b.data(),b.size()));b={3,32,1,2};assert(!p.feed(b.data(),b.size()));}
    {Protocol p;std::array<uint8_t,16> u{};assert(p.begin_local_login("127.0.0.1",25565,"Fixture",u));Bytes b=frame(6,{2});assert(!p.feed(b.data(),b.size()));}
    {Protocol p;std::array<uint8_t,16> u{};assert(p.begin_local_login("127.0.0.1",25565,"Fixture",u));Bytes b=frame(6,{1});assert(!p.feed(b.data(),b.size()));}
    std::puts("invalid inputs rejected");
}
int main(int argc,char**argv){
    test_errors();
    if(argc==1)return 0;
    uint16_t port=uint16_t(std::atoi(argv[1]));const bool visual=argc>2;
    Protocol status;{SocketSession ss;assert(status.begin_status("127.0.0.1",port)&&ss.connect_local(port));wait_for(ss,status,State::status_done);assert(status.verified_fixture());std::printf("status=%s\n",status.status_response().c_str());}
    Protocol p;SocketSession s;assert(p.begin_fixture_login(status)&&s.connect_fixture(status));
    bool reg=false,teleported=false;size_t sections=0;
    p.on_registry=[&](const std::string& k,const std::vector<std::string>& names){assert(k=="minecraft:dimension_type"&&names==std::vector<std::string>{"fixture:dimension"});reg=true;};
    p.on_section=[&](int32_t x,int32_t y,int32_t z,const uint32_t* states,size_t n){
        assert(n==4096);
        if(visual){assert(x==0&&z==0&&y==int(sections));for(size_t i=0;i<n;i++){int gy=y*16+int(i/256),zb=int(i/16%16),xb=int(i%16);uint32_t expected=gy==63?4:gy>=64&&gy<=68&&(xb==4||xb==12)&&(zb==4||zb==12)?7:0;assert(states[i]==expected);}}
        else {assert(x==-2&&z==3&&y==int(sections)-1);for(size_t i=0;i<n;i++)assert(states[i]==(sections==0?0u:i%2?7u:4u));}
        sections++;
    };
    p.on_packet=[&](State phase,uint32_t id,const Bytes& b){if(phase==State::play&&id==p779::client_teleport){size_t off=0;uint32_t t;assert(get_var(b,off,t)==Read::ok&&t==42&&b.size()-off==60);assert(p.send_teleport_confirm(t,visual?8:1,64,visual?8:2,visual?0:90,visual?10:0));assert(p.send_move(visual?8:1,64,visual?8:2,visual?0:90,visual?10:0,false,false));assert(p.send_player_input(true,false,false,false,true,false,false));assert(p.send_tick_end());assert(p.send_player_loaded());teleported=true;}};
    wait_for(s,p,State::play);
    size_t expected_sections=visual?8:2;
    for(int i=0;i<500&&!(teleported&&sections==expected_sections);i++){assert(s.pump(p));std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    assert(reg&&teleported&&sections==expected_sections&&p.sections_received()==expected_sections);
    // Flush responses; fixture independently validates on the wire.
    for(int i=0;i<20&&s.active();i++){if(!s.pump(p))break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    std::puts("loopback fixture: login, options, registry, section states, play packets OK");return 0;
}
