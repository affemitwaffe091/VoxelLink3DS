#include "client_session.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <thread>
int main(int argc,char** argv){
 assert(argc==2);mc::ClientSession s;mc::World w;mc::Gameplay g;mc::ModRegistry r;
 assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
 for(int i=0;i<1000&&s.state()!=mc::State::status_done;++i){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
 assert(s.verified_fixture()&&s.begin_fixture(w,g,r));unsigned loaded=0;uint32_t biome=0;
 for(int i=0;i<3000&&s.active();++i){
  if(!s.pump()){assert(s.error()=="peer closed");break;}
  if(g.ready()&&s.world_generation()==loaded&&w.section_count()==(loaded%2?16u:24u)){
    int x=int(loaded)*2,sy=loaded%2?0:-4;
    assert(s.min_section_y()==sy&&s.max_section_y_exclusive()==(loaded%2?16:20));
    assert(s.dimension_name()==(loaded%2?"fixture:end":"fixture:world"));
    assert(w.has_section({x,sy,0})&&s.lighting().biome({x,sy,0},0,0,0,biome)&&biome==loaded+1);
    assert(s.lighting().sample(x*16,sy*16,0)==uint16_t(768|((loaded+1)<<4)|(loaded%2?0:15)));
    if(loaded){int prev=int(loaded-1)*2,py=loaded%2?-4:0;assert(!w.has_section({prev,py,0})&&s.lighting().sample(prev*16,py*16,0)==0&&!s.lighting().biome({prev,py,0},0,0,0,biome));}
    assert(s.fixture_ready());++loaded;
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 assert(loaded==5&&s.world_generation()==4);s.close();assert(s.lighting().sections()==0);
 puts("Repeated Overworld/End/Overworld transitions: exact bounds, light/biome retirement and five readiness cycles PASS");
}
