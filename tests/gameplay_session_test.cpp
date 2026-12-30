#include "client_session.hpp"
#include "gameplay_controls.hpp"
#include "gameplay_ui.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
namespace {
mc::BlockCell query(void* p,int32_t x,int32_t y,int32_t z){auto& w=*static_cast<mc::World*>(p);auto v=w.block(x,y,z);return {v,w.has_section(mc::section_position(x,y,z)),v!=0,v!=0};}
}
int main(int argc,char**argv){
    assert(argc==2);mc::ClientSession s;mc::World w(2*1024*1024,64);mc::Gameplay g;mc::ModRegistry r;
    assert(s.begin_status({"127.0.0.1",uint16_t(std::atoi(argv[1]))}));
    auto wait=[&](auto condition){for(int i=0;i<2000&&!condition();++i){bool ok=s.pump();if(!ok&&!condition()){std::fprintf(stderr,"%s\n",s.error().c_str());assert(ok);}std::this_thread::sleep_for(std::chrono::milliseconds(2));}assert(condition());};
    wait([&]{return s.state()==mc::State::status_done;});assert(s.verified_fixture()&&s.begin_fixture(w,g,r));
    wait([&]{return g.ready()&&g.container_known()&&g.entities().size()==1&&w.section_count()==24;});
    assert(s.gameplay_vitals().known&&s.gameplay_vitals().health==18.5f&&s.gameplay_vitals().food==15);
    mc::GameplayControls controls;mc::WorldQuery q{&w,query};mc::ControlFrame in{};
    assert(g.selected_slot()==2&&g.slots()[9].count==5);
    in.touch_pressed=true;in.touch_x=37;in.touch_y=200;
    assert(!controls.update(g,q,0,in).action_failed&&g.selected_slot()==1);
    in.inventory_toggle=true;in.touch_x=7;in.touch_y=30;
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[9].count==5); // no speculative edit
    wait([&]{return g.container_state()==5&&g.cursor().count==5;});
    assert(g.slots()[9].count==0&&g.player_inventory()[9].count==0);
    auto target=g.target(q);assert(target.hit&&target.block.z==10&&target.block.y==65);
    in={};in.close_pressed=true;assert(!controls.update(g,q,0,in).inventory);
    in={};in.mine_held=true;assert(controls.update(g,q,0,in).mining);
    wait([&]{return g.acknowledged_block_sequence()==1;});assert(w.block(8,65,10)==7);
    in.finish_pressed=true;assert(!controls.update(g,q,0,in).mining);wait([&]{return g.acknowledged_block_sequence()==2;});
    assert(w.block(8,65,10)==7); // ACK did not mutate.
    in={};in.punch_pressed=true;assert(!controls.update(g,q,0,in).action_failed);wait([&]{return w.block(8,65,10)==0;});
    target=g.target(q);assert(target.hit&&target.block.z==12);
    in={};in.use_pressed=true;assert(!controls.update(g,q,0,in).action_failed);wait([&]{return g.acknowledged_block_sequence()==3&&w.block(8,65,11)==4;});
    in={};in.attack_pressed=true;in.attack_entity_id=9;assert(!controls.update(g,q,0,in).action_failed);wait([&]{return g.entities().empty()&&g.container_id()==4&&g.container_known()&&g.player_inventory()[36].count==9;});
    auto menu=mc::inventory_view(g,true);
    assert(menu.remote_menu&&menu.pages==2&&menu.count==36);
    in={};in.touch_pressed=true;in.touch_x=300;in.touch_y=190;
    controls.update(g,q,0,in);assert(controls.container_page()==1);
    menu=mc::inventory_view(g,true,controls.container_page());
    assert(menu.cells[17].slot==53&&menu.cells[17].item.count==3&&!menu.cells[17].actionable);
    in={};in.close_pressed=true;assert(!controls.update(g,q,0,in).inventory);
    wait([&]{return !g.chat_history().empty();});
    assert(g.chat_history().back()=="Fixture success"&&g.pending_block_actions()==0);
    std::puts("PASS ClientSession real TCP held/item/slot/cursor, receipt vs mutation, block placement, entity removal, system chat, vitals");
}
