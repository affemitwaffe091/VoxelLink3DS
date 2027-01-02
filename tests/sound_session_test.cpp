#include "client_session.hpp"
#include <cassert>
#include <chrono>
#include <thread>
#include <cstdio>
#include <cstdlib>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);ClientSession s;World world;Gameplay g;ModRegistry registry;
 assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
 for(int i=0;i<1000&&s.state()!=State::status_done;++i){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
 assert(s.verified_fixture()&&s.begin_fixture(world,g,registry));
 unsigned sounds=0,stops=0;bool ready=false;
 s.sound_event=[&](const SoundEvent779& e){assert(e.name=="fixture:tap"&&e.category==4&&e.volume==.5f&&e.seed==42);assert(e.entity==(sounds==1));++sounds;};
 s.stop_sound=[&](const StopSound779& v){assert(v.has_category&&v.has_name&&v.category==4&&v.name=="fixture:tap");++stops;};
 for(int i=0;i<3000&&s.active();++i){
  if(!s.pump()){assert(s.error()=="peer closed");break;}
  if(!ready&&g.ready()&&world.section_count()==24){assert(s.fixture_ready());ready=true;}
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 assert(ready&&sounds==2&&stops==1&&s.sound_refusals()==1);
 puts("Actual ClientSession dispatch official codec witness sounds/stop, malformed optional dropped without session loss PASS");
}
