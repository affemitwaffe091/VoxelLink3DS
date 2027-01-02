// Neutral authenticated transport carrying owner-side real official chunk codec
// outputs. No account/credential or live service is used by this regression.
#include "mc_protocol.hpp"
#include "neutral_online_provider.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <thread>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);const size_t expected=std::strtoul(argv[2],nullptr,10);assert(expected>0&&expected<=100);NeutralProvider provider;provider.legacy_mode=true;provider.make_neutral_certificate();
 Protocol p;SocketSession socket;
 assert(p.begin_online_login("127.0.0.1",uint16_t(std::atoi(argv[1])),provider,true,767)&&socket.connect_online(p));
 size_t columns=0,sections=0,light_calls=0,planes=0;bool pending=false;
 p.on_section=[&](int32_t,int32_t y,int32_t,const uint32_t* states,size_t n){assert(y>=-4&&y<20&&n==4096&&states);++sections;};
 p.on_column=[&](int32_t,int32_t,size_t n){assert(n==24);++columns;};
 p.on_light=[&](int32_t,int32_t,int32_t y,const std::vector<SectionLightPatch>& data){assert(y==-5&&data.size()==26);++light_calls;for(const auto& section:data)for(const auto* plane:{&section.sky,&section.block})if(plane->kind==LightKind::data){assert(plane->bytes.size()==2048);++planes;}};
 for(int i=0;i<10000&&columns<expected;++i){if(!socket.pump(p)){std::fprintf(stderr,"chunk replay failure %s / %s\n",socket.error().c_str(),p.error().c_str());return 2;}pending|=p.waiting_online_join();std::this_thread::sleep_for(std::chrono::milliseconds(2));}
 assert(pending&&p.online_authorized()&&columns==expected&&sections==expected*24&&light_calls==expected&&planes>0);
 std::printf("Actual official 767 serialized chunks replay PASS: %zu columns, %zu sections, %zu light planes.\n",columns,sections,planes);
 socket.close();p.close();
}
