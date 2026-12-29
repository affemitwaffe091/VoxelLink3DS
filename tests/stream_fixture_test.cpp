#include "client_session.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
namespace {
mc::BlockCell query(void* p,int32_t x,int32_t y,int32_t z){auto& w=*static_cast<mc::World*>(p);auto v=w.block(x,y,z);return {v,w.has_section(mc::section_position(x,y,z)),v!=0,v!=0};}
}
int main(int argc,char**argv){
    assert(argc>=2);bool long_run=argc>3;mc::ClientSession s;mc::World w(8*1024*1024,256);mc::Gameplay g;mc::ModRegistry r;
    size_t dirty=0,erased=0;s.section_changed=[&](mc::SectionPos pos){dirty++;if(!w.has_section(pos))erased++;};
    assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
    for(int i=0;i<500&&s.state()!=mc::State::status_done;i++){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    assert(s.verified_fixture()&&s.begin_fixture(w,g,r));
    for(int i=0;i<1000&&(!g.ready()||w.section_count()<72);i++){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    assert(g.ready()&&w.section_count()==72&&s.sections_received()==72);
    assert(s.fixture_ready());
    mc::Input input{};input.forward=1;
    size_t ticks=0,peak=w.bytes();auto start=std::chrono::steady_clock::now();
    for(int i=0;i<(long_run?260:80)&&s.active();i++){
        ticks+=g.update(.05,input,{&w,query,nullptr});
        if(!s.pump())break;
        peak=std::max(peak,w.bytes());
        std::this_thread::sleep_for(std::chrono::milliseconds(i%2?60:40));
    }
    assert(ticks>=(long_run?200:40));assert(w.block(2,64,3)==7&&w.block(3,64,3)==4&&w.block(3,64,4)==7);
    assert(w.section_count()==72&&s.sections_received()==(long_run?96u:80u)&&erased==(long_run?24u:8u)&&dirty>=91);
    assert(g.entities().size()==1&&g.entities()[0].id==9&&g.entities()[0].position.x==6&&g.entities()[0].position.z==8);
    assert(g.selected_slot()==2&&g.container_id()==0&&g.container_state()==5&&g.slots()[0].count==3&&g.slots()[1].item==4);
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::printf("stream fixture: ticks=%zu, sections=%zu, erased=%zu, dirty=%zu, peak world=%zu B, wall=%.2fs\n",ticks,w.section_count(),erased,dirty,peak,seconds);
}
