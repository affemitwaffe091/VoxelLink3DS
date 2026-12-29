#include "client_session.hpp"
#include "mesh.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
namespace {
mc::BlockCell query(void* p,int32_t x,int32_t y,int32_t z){auto& w=*static_cast<mc::World*>(p);auto v=w.block(x,y,z);return {v,w.has_section(mc::section_position(x,y,z)),v!=0,v!=0};}
}
int main(int argc,char** argv){
    assert(argc==2||argc==3);const bool visual=argc==3;uint16_t port=static_cast<uint16_t>(std::atoi(argv[1]));
    mc::ClientSession session;assert(session.begin_status({"127.0.0.1",port}));
    for(int n=0;n<500&&session.state()!=mc::State::status_done;++n){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    assert(session.state()==mc::State::status_done&&session.status_response().find("779")!=std::string::npos&&session.verified_fixture());
    mc::World world{1024*1024,16};mc::Gameplay game;mc::ModRegistry registry;
    size_t changes=0;session.section_changed=[&](mc::SectionPos){++changes;};
    assert(session.begin_fixture(world,game,registry));
    const size_t expected=visual?8:2;
    for(int n=0;n<500&&(!game.ready()||changes<expected);++n){assert(session.pump());std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    assert(changes==expected&&session.sections_received()==expected&&world.section_count()==expected&&game.ready());
    const auto* dimension=registry.find_id("minecraft:dimension_type",0);assert(dimension&&dimension->name=="fixture:dimension");
    if(visual){for(int y=0;y<128;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){uint32_t expected_state=y==63?4:y>=64&&y<=68&&(x==4||x==12)&&(z==4||z==12)?7:0;assert(world.block(x,y,z)==expected_state);}}
    else for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){assert(world.block(-32+x,-16+y,48+z)==0);assert(world.block(-32+x,y,48+z)==(x%2?7u:4u));}
    auto air=mc::build_section_mesh(world,visual?mc::SectionPos{0,0,0}:mc::SectionPos{-2,-1,3}),mesh=mc::build_section_mesh(world,visual?mc::SectionPos{0,3,0}:mc::SectionPos{-2,0,3});
    assert(air.complete&&air.vertices.empty()&&mesh.complete&&!mesh.vertices.empty());
    // Fixture intentionally places teleport outside loaded chunk; gameplay freezes local movement, but sends actual player input and authoritative pose.
    assert(game.player().position.x==(visual?8:1)&&game.player().position.y==64&&game.player().position.z==(visual?8:2));
    mc::Input input{};input.forward=1;input.jump=true;
    assert(game.update(.05,input,{&world,query,nullptr})==1);
    assert(session.fixture_ready());
    for(int n=0;n<20&&session.active();++n){if(!session.pump())break;std::this_thread::sleep_for(std::chrono::milliseconds(5));}
    session.close();
    std::printf("Integrated loopback: 779 status + login/config + registry + %zu sections + %zu mesh vertices + authoritative movement/confirm + ready, world=%zu bytes\n",changes,mesh.vertices.size(),world.bytes());
}
