#include "client_session.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <thread>
#include <algorithm>
namespace {
mc::BlockCell query(void* p,int32_t x,int32_t y,int32_t z){auto& w=*static_cast<mc::World*>(p);auto v=w.block(x,y,z);return {v,w.has_section(mc::section_position(x,y,z)),v!=0,v!=0};}
}
int main(int argc,char**argv){
    assert(argc==4||argc==5);const bool duplicates=argc==5;
    int radius=std::atoi(argv[2]),duration=std::atoi(argv[3]);
    mc::ClientSession s;mc::World w(12*1024*1024,8192);mc::Gameplay g;mc::ModRegistry r;
    size_t dirty=0,erased=0,block_changes=0,light_changes=0;
    s.light_changed=[&](mc::SectionPos){++light_changes;};
    s.block_changed=[&](int32_t,int32_t,int32_t){++block_changes;};s.section_changed=[&](mc::SectionPos pos){dirty++;if(!w.has_section(pos))erased++;};
    assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
    for(int i=0;i<1000&&s.state()!=mc::State::status_done;i++){assert(s.pump());std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    assert(s.verified_fixture()&&s.begin_fixture(w,g,r));
    for(int i=0;i<10000&&(!g.ready()||!w.has_section({0,4,0}));i++){if(!s.pump()){std::fprintf(stderr,"%s\n",s.error().c_str());return 2;}std::this_thread::sleep_for(std::chrono::milliseconds(2));}
    assert(g.ready()&&w.has_section({0,4,0})&&s.fixture_ready());
    uint32_t biome=0;assert(s.lighting().biome({0,4,0},0,0,0,biome)&&biome==1);
    auto initial_light=s.lighting().snapshot({0,4,0});
    assert(initial_light.valid()&&(initial_light.cells[(1*18+1)*18+1]&0x10f)==0x10f);
    using Clock=std::chrono::steady_clock;auto start=Clock::now(),last=start,next=start;
    size_t ticks=0,peak=w.bytes(),peak_sections=w.section_count(),peak_rx=0,peak_tx=0,pumps=0,coverage_samples=0,full_samples=0,min_loaded=size_t(-1),max_loaded=0;double worst=0;
    auto sample_at=start;mc::StreamCoverage coverage{};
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
        if(now>=sample_at){
            auto pos=g.player().position;coverage=s.stream_coverage(int32_t(std::floor(pos.x/16)),int32_t(std::floor(pos.z/16)),unsigned(radius));
            assert(coverage.advertised_radius==unsigned(radius)&&coverage.sections_per_column==24);
            assert(coverage.total_columns*24==w.section_count()&&coverage.loaded_columns+coverage.outside_columns==coverage.total_columns&&coverage.loaded_columns+coverage.missing_columns==coverage.expected_columns);
            ++coverage_samples;full_samples+=coverage.missing_columns==0;min_loaded=std::min(min_loaded,coverage.loaded_columns);max_loaded=std::max(max_loaded,coverage.loaded_columns);
            sample_at=now+std::chrono::seconds(1);
        }
        if(!ok){if(s.error()!="peer closed"){std::fprintf(stderr,"%s\n",s.error().c_str());return 3;}break;}
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    const double seconds=std::chrono::duration<double>(Clock::now()-start).count();
    std::printf("terrain client seconds=%.3f ticks=%zu world_peak=%zu section_peak=%zu received=%zu erased=%zu dirty=%zu light_updates=%zu rx=%zu tx=%zu queue_rx_peak=%zu queue_tx_peak=%zu pumps=%zu pump_max_ms=%.3f pos=(%.1f,%.1f,%.1f)\n",seconds,ticks,peak,peak_sections,s.sections_received(),erased,dirty,s.light_updates(),s.received_bytes(),s.sent_bytes(),peak_rx,peak_tx,pumps,worst,g.player().position.x,g.player().position.y,g.player().position.z);
    auto pos=g.player().position;coverage=s.stream_coverage(int32_t(std::floor(pos.x/16)),int32_t(std::floor(pos.z/16)),unsigned(radius));
    std::printf("client coverage radius=%u sections_per_column=%u expected=%zu loaded=%zu missing=%zu outside=%zu total=%zu received=%zu retired=%zu peak=%zu samples=%zu full=%zu min=%zu max=%zu\n",coverage.advertised_radius,coverage.sections_per_column,coverage.expected_columns,coverage.loaded_columns,coverage.missing_columns,coverage.outside_columns,coverage.total_columns,coverage.columns_received,coverage.columns_retired,coverage.peak_columns,coverage_samples,full_samples,min_loaded,max_loaded);
    assert(coverage.columns_received*24==s.sections_received()&&coverage.columns_retired*24==erased&&coverage.total_columns*24==w.section_count());
    std::printf("invalidation whole=%zu precise_blocks=%zu unchanged_blocks=%zu unchanged_sections=%zu\n",dirty,block_changes,s.unchanged_blocks(),s.unchanged_sections());
    assert(block_changes+s.unchanged_blocks()==s.light_updates()*(duplicates?2u:1u));
    if(duplicates)assert(s.unchanged_sections()==24&&s.unchanged_blocks()>=s.light_updates());
    assert(light_changes>0);
    std::printf("retained light changes=%zu sections=%zu bytes=%zu\\n",light_changes,s.lighting().sections(),s.lighting().bytes());
    assert(seconds>=duration-1&&ticks>=size_t(duration*15)&&peak_sections<=size_t((2*radius+1)*(2*radius+1)*24)&&s.light_updates()>0&&s.received_bytes()>0&&peak_sections>=120);
}
