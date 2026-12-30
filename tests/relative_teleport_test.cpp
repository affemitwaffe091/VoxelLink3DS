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
    assert(s.verified_fixture()&&s.begin_fixture(w,g,r));
    for(int i=0;i<3000&&s.active();++i){
        if(!s.pump()){assert(s.error()=="peer closed");break;}
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    const auto& p=g.player();assert(g.ready()&&p.position.x==9.75&&p.position.y==66&&p.position.z==8&&p.yaw==35&&p.pitch==0&&p.velocity.x==.25&&p.velocity.y==0&&p.velocity.z==.125);
    puts("resolved relative teleport and normal ClientSession exact ACK PASS");
}
