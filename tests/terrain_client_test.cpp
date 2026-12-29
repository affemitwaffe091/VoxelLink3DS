#include "client_session.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <algorithm>
namespace {
mc::BlockCell query(void* p,int32_t x,int32_t y,int32_t z){auto& w=*static_cast<mc::World*>(p);auto v=w.block(x,y,z);return {v,w.has_section(mc::section_position(x,y,z)),v!=0,v!=0};}
}
int main(int argc,char**argv){
    assert(argc==4);
    int radius=std::atoi(argv[2]),duration=std::atoi(argv[3]);
    mc::ClientSession s;mc::World w(12*1024*1024,8192);mc::Gameplay g;mc::ModRegistry r;
    size_t dirty=0,erased=0;s.section_changed=[&](mc::SectionPos pos){dirty++;if(!w.has_section(pos))erased++;};
    assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
    for(int i=0;i<1000&&s.state()!=mc::State::status_done;i++){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    assert(s.verified_fixture()&&s.begin_fixture(w,g,r));
    for(int i=0;i<10000&&(!g.ready()||!w.has_section({0,4,0}));i++){if(!s.pump()){std::fprintf(stderr,"%s\n",s.error().c_str());return 2;}std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    assert(g.ready()&&w.has_section({0,4,0})&&s.fixture_ready());
    using Clock=std::chrono::steady_clock;auto start=Clock::now(),last=start,next=start;
    size_t ticks=0,peak=w.bytes(),peak_sections=w.section_count(),peak_rx=0,peak_tx=0,pumps=0;double worst=0;
    while(s.active()&&Clock::now()-start<std::chrono::seconds(duration+15)){
        auto now=Clock::now();
        if(now>=next){
            auto elapsed=std::chrono::duration<double>(now-start).count();
            mc::Input input{};input.forward=(int(elapsed/12)%2)?-1:1;
            ticks+=g.update(std::min(.2,std::chrono::duration<double>(now-last).count()),input,{&w,query,nullptr});
            last=now;next+=std::chrono::milliseconds(50);
        }
        auto t=Clock::now();bool ok=s.pump();worst=std::max(worst,std::chrono::duration<double,std::milli>(Clock::now()-t).count());pumps++;
        peak=std::max(peak,w.bytes());peak_sections=std::max(peak_sections,w.section_count());peak_rx=std::max(peak_rx,s.queued_receive_bytes());peak_tx=std::max(peak_tx,s.queued_send_bytes());
        if(!ok){if(s.error()!="peer closed"){std::fprintf(stderr,"%s\n",s.error().c_str());return 3;}break;}
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    const double seconds=std::chrono::duration<double>(Clock::now()-start).count();
    std::printf("terrain client seconds=%.3f ticks=%zu world_peak=%zu section_peak=%zu received=%zu erased=%zu dirty=%zu light_updates=%zu rx=%zu tx=%zu queue_rx_peak=%zu queue_tx_peak=%zu pumps=%zu pump_max_ms=%.3f pos=(%.1f,%.1f,%.1f)\n",seconds,ticks,peak,peak_sections,s.sections_received(),erased,dirty,s.light_updates(),s.received_bytes(),s.sent_bytes(),peak_rx,peak_tx,pumps,worst,g.player().position.x,g.player().position.y,g.player().position.z);
    assert(seconds>=duration-1&&ticks>=size_t(duration*15)&&peak_sections<=size_t((2*radius+1)*(2*radius+1)*24)&&s.light_updates()>0&&s.received_bytes()>0&&peak_sections>=120);
}
