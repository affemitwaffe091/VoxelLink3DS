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
    assert(s.verified_fixture()&&s.begin_fixture(w,g,r));unsigned changes=0,loaded=0;
    s.section_changed=[&](mc::SectionPos){++changes;};
    for(int i=0;i<3000&&s.active();++i){
        if(!s.pump()){assert(s.error()=="peer closed");break;}
        if(g.ready()&&w.section_count()==24&&s.world_generation()==loaded){
            if(loaded==0){assert(w.has_section({0,-4,0}));const auto& b=s.block_entities().records();assert(b.size()==1&&b.at({1,64,2}).tag.empty());}
            else {assert(loaded==1&&!w.has_section({0,-4,0})&&w.has_section({2,-4,0}));const auto& b=s.block_entities().records();assert(b.size()==1&&b.count({1,64,2})==0&&b.at({33,64,2}).tag.size()==16);}
            assert(s.fixture_ready());++loaded;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    const auto& p=g.player();assert(loaded==2&&s.world_generation()==1&&changes==72&&g.ready()&&p.position.x==35&&p.position.y==64&&p.position.z==8.5&&p.yaw==35&&p.pitch==0);
    mc::BlockEntityStore779 store(512,2);mc::BlockEntity779 e{-31,2,63,7,{10,0},true};
    assert(store.replace_column(-2,3,{e},true)&&store.records().size()==1&&store.bytes()>0);auto rev=store.revision();
    assert(store.update(e)&&store.revision()==rev);
    e.tag={10,3,0,1,'n',0,0,0,1,0};assert(store.update(e)&&store.revision()==rev+1);
    auto second=e;second.x=-32;assert(store.update(second)&&store.records().size()==2);
    auto third=e;third.x=-30;assert(!store.update(third)&&store.records().size()==2);
    store.erase_column(-2,3);assert(store.records().empty()&&store.bytes()==0);
    assert(store.replace_column(-2,3,{e},true));assert(!store.replace_column(-2,3,{},false)&&store.records().empty());
    puts("same-name respawn: old 24 retired, new 24 accepted, generation exactly1, two readiness/ACK cycles PASS");
}
