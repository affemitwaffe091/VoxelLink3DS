#include "client_session.hpp"
#include "pack_review_menu.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);ClientSession s;World world;Gameplay g;ModRegistry registry;PackReviewMenu menu;
 assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
 for(int i=0;i<1000&&s.state()!=State::status_done;++i){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
 assert(s.verified_fixture());s.set_pack_review(true);assert(s.begin_fixture(world,g,registry));
 bool ready=false,optional=false,required=false;PackTicket previous{};
 for(int i=0;i<3000&&s.active();++i){
  if(!s.pump()){assert(s.error()=="server disconnected in play");break;}
  if(!ready&&g.ready()&&world.section_count()==24){assert(s.fixture_ready());ready=true;}
  if(menu.sync(s.pending_packs())){
   auto ticket=*menu.ticket();
   if(!optional){assert(ticket.id[15]==1&&menu.console().find("Optional")!=std::string::npos);optional=true;previous=ticket;}
   else {assert(!required&&ticket.id[15]==2&&menu.console().find("REQUIRED")!=std::string::npos&&!s.decline_pack(previous));required=true;}
   assert(s.decline_pack(ticket));
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 assert(ready&&optional&&required&&s.optional_packs_declined()==1&&s.required_pack_unsupported()&&!s.active()&&s.pending_packs().empty());
 puts("ClientSession optional decline continues keepalive, required decline then ordinary server disconnect PASS");
}
