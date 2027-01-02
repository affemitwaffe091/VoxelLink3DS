#include "client_session.hpp"
#include <cassert>
#include <chrono>
#include <thread>
#include <cstdio>
#include <cstdlib>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);ClientSession s;World world;Gameplay game;ModRegistry registry;
 assert(!s.send_controlled_chat("hello",123,42,1));
 assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
 for(int i=0;i<1000&&s.state()!=State::status_done;++i){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
 assert(s.verified_fixture()&&s.begin_fixture(world,game,registry));
 auto generation=s.connection_generation();assert(generation&&!s.send_controlled_chat("hello",123,42,generation));
 bool sent=false;
 for(int i=0;i<3000&&s.active();++i){
  if(!s.pump()){assert(s.error()=="peer closed");break;}
  if(!sent&&game.ready()&&world.section_count()==24){
   assert(s.fixture_ready());
   assert(!s.send_controlled_chat("/command",123,42,generation));
   assert(!s.send_controlled_chat("hello",123,42,generation+1));
   assert(s.send_controlled_chat("hello fixture",123456789,42,generation));sent=true;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 assert(sent&&!s.active()&&!s.send_controlled_chat("hello",123,42,generation));
 puts("Explicit controlled synthetic chat wire, stale connection/command/unready/closed gates PASS");
}
