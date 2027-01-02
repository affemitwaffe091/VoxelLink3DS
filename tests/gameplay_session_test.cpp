#include "client_session.hpp"
#include "gameplay_controls.hpp"
#include "gameplay_ui.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
namespace {
uint32_t fixture_limit(void*,uint32_t item){return item==4?4:item==2?64:0;}
bool fixture_craft(void*,uint32_t input,uint32_t output,int32_t count){return input==9&&output==10&&count==4;}
bool fixture_grid(void*,const std::array<mc::ItemStack,4>& grid,mc::ItemStack result){
    for(auto g:grid)if(g.item!=10||g.count!=1||!g.complete)return false;
    return result.item==12&&result.count==1&&result.complete;
}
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
    in.inventory_toggle=true;in.touch_x=25;in.touch_y=91;
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[9].count==0&&g.slot_predicted(9)); // projection, not server receipt
    wait([&]{return g.container_state()==5&&!g.slot_predicted(9)&&!g.cursor_predicted()&&g.cursor().count==5;});
    assert(g.slots()[9].count==0&&g.player_inventory()[9].count==0);
    in.inventory_toggle=false;in.touch_x=55;in.touch_y=91;
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[10].item==2&&g.cursor().item==4&&g.slot_predicted(10));
    wait([&]{return g.container_state()==6&&!g.slot_predicted(10)&&!g.cursor_predicted()&&g.cursor().item==4;});
    assert(g.slots()[10].item==2&&g.slots()[10].count==5&&g.cursor().count==2);
    in.touch_x=85;
    assert(controls.update(g,q,0,in).action_failed); // unknown limit, no packet
    g.set_stack_limit_query(fixture_limit);
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[11].count==4&&g.cursor().count==1&&g.slot_predicted(11));
    wait([&]{return g.container_state()==7&&!g.slot_predicted(11)&&!g.cursor_predicted()&&g.cursor().count==1;});
    assert(g.slots()[11].count==4);
    assert(controls.update(g,q,0,in).action_failed); // full slot, no packet
    in.touch_x=115;
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[12].count==2&&g.cursor().count==0&&g.slot_predicted(12));
    wait([&]{return g.container_state()==8&&!g.slot_predicted(12)&&!g.cursor_predicted()&&g.cursor().count==0;});
    assert(g.slots()[12].count==2);
    in.secondary_click=true;
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[12].count==1&&g.cursor().count==1);
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[12].count==2&&g.cursor().count==0);
    in.secondary_click=false;
    // Server intentionally suppresses echo after matching hashes. Two clicks
    // use same last observed state ID; local projection is distinct from receipt.
    in.touch_x=25;in.touch_y=170;
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[36].count==0&&g.cursor().count==8);
    assert(g.slot_predicted(36)&&g.cursor_predicted()&&g.container_state()==8);
    assert(!controls.update(g,q,0,in).action_failed&&g.slots()[36].count==8&&g.cursor().count==0);
    assert(g.slot_predicted(36)&&g.cursor_predicted()&&g.container_state()==8);
    in.touch_x=145;in.touch_y=91;assert(!controls.update(g,q,0,in).action_failed&&g.cursor().item==9);
    in.touch_x=170;in.touch_y=24;assert(!controls.update(g,q,0,in).action_failed&&g.slots()[1].item==9);
    assert(!g.crafting_result_known()&&g.slots()[0].count==0);
    wait([&]{return g.crafting_result_known()&&g.slots()[0].item==10;});
    assert(g.slots()[0].count==4&&!g.request_click(0,0,0)); // output held until recipe semantics verified
    assert(!controls.update(g,q,0,in).action_failed&&g.cursor().item==9&&!g.crafting_result_known());
    wait([&]{return g.crafting_result_known()&&g.slots()[0].count==0;});
    in.touch_x=145;in.touch_y=91;assert(!controls.update(g,q,0,in).action_failed&&g.slots()[13].item==9);
    assert(!controls.update(g,q,0,in).action_failed&&g.cursor().item==9);
    in.touch_x=170;in.touch_y=24;assert(!controls.update(g,q,0,in).action_failed&&g.slots()[1].item==9);
    wait([&]{return g.crafting_result_known()&&g.slots()[0].item==10;});
    assert(!g.can_take_crafting_result()); // no recipe rule bound
    g.set_crafting_rule_query(fixture_craft);
    assert(g.can_take_crafting_result());
    auto craft_view=mc::inventory_view(g,true);
    auto result_cell=mc::touch_cell(craft_view,247,36);assert(result_cell&&result_cell->actionable);
    in.touch_x=247;in.touch_y=36;assert(!controls.update(g,q,0,in).action_failed);
    assert(g.cursor().item==10&&g.cursor().count==4&&g.slots()[0].count==0&&g.slots()[1].count==0);
    assert(g.slot_predicted(0)&&g.slot_predicted(1)&&!g.crafting_result_known()&&!g.can_take_crafting_result());
    in.touch_x=145;in.touch_y=91;assert(!controls.update(g,q,0,in).action_failed&&g.slots()[13].item==10&&g.slots()[13].count==4);
    assert(!controls.update(g,q,0,in).action_failed&&g.cursor().count==4);
    in.secondary_click=true;
    for(int i=0;i<4;++i){
        in.touch_x=170+(i%2)*25;in.touch_y=24+(i/2)*25;
        assert(!controls.update(g,q,0,in).action_failed&&g.slots()[i+1].item==10&&g.slots()[i+1].count==1);
    }
    assert(g.cursor().count==0&&!g.crafting_result_known());
    wait([&]{return g.crafting_result_known()&&g.slots()[0].item==12;});
    assert(!g.can_take_crafting_result());g.set_craft_grid_rule_query(fixture_grid);
    assert(g.can_take_crafting_result());in.secondary_click=false;in.touch_x=247;in.touch_y=36;
    assert(!controls.update(g,q,0,in).action_failed&&g.cursor().item==12&&g.cursor().count==1);
    for(int i=0;i<4;++i)assert(g.slots()[i+1].count==0&&g.slot_predicted(i+1));
    in.touch_x=145;in.touch_y=91;assert(!controls.update(g,q,0,in).action_failed&&g.slots()[13].item==12);
    auto target=g.target(q);assert(target.hit&&target.block.z==10&&target.block.y==65);
    in={};in.close_pressed=true;assert(!controls.update(g,q,0,in).inventory);
    in={};in.mine_held=true;assert(controls.update(g,q,0,in).mining);
    wait([&]{return g.acknowledged_block_sequence()==1;});assert(w.block(8,65,10)==7);
    in.finish_pressed=true;assert(!controls.update(g,q,0,in).mining);wait([&]{return g.acknowledged_block_sequence()==2;});
    assert(w.block(8,65,10)==7); // ACK did not mutate.
    in={};in.punch_pressed=true;assert(!controls.update(g,q,0,in).action_failed);wait([&]{return w.block(8,65,10)==0;});
    target=g.target(q);assert(target.hit&&target.block.z==12);
    in={};in.use_pressed=true;assert(!controls.update(g,q,0,in).action_failed);wait([&]{return g.acknowledged_block_sequence()==3&&w.block(8,65,11)==4;});
    in={};in.attack_pressed=true;in.attack_entity_id=9;assert(!controls.update(g,q,0,in).action_failed);wait([&]{return g.entities().empty();});
    // Prior projected hotbar is not authoritative, request full snapshot before
    // dropping via ordinary server intent in this fixture.
    assert(g.select_slot(0));
    // The test peer confirms the hotbar selection and sends a slot snapshot;
    // predicted pickup/putback was already corrected by server state.
    wait([&]{return !g.slot_predicted(36);});
    in={};in.drop_pressed=true;assert(!controls.update(g,q,0,in).action_failed&&g.slots()[36].count==7&&g.slot_predicted(36));
    wait([&]{return g.pickup_notice().known&&g.container_state()>=14;});
    assert(g.pickup_notice().amount==1&&g.slots()[36].count==8);
    assert(g.punch());
    wait([&]{return g.container_id()==4&&g.container_known()&&g.player_inventory()[36].count==9;});
    auto menu=mc::inventory_view(g,true);
    assert(menu.remote_menu&&menu.pages==2&&menu.count==36);
    in={};in.touch_pressed=true;in.touch_x=300;in.touch_y=190;
    controls.update(g,q,0,in);assert(controls.container_page()==1);
    menu=mc::inventory_view(g,true,controls.container_page());
    assert(menu.cells[17].slot==53&&menu.cells[17].item.count==3&&!menu.cells[17].actionable);
    in={};in.close_pressed=true;assert(!controls.update(g,q,0,in).inventory);
    wait([&]{return g.container_id()==5&&g.ordinary_container()&&g.container_known();});
    auto chest_view=mc::inventory_view(g,true);
    assert(chest_view.pages==1&&chest_view.count==g.slot_count());
    in={};in.touch_pressed=true;in.touch_x=chest_view.cells[0].x+1;in.touch_y=chest_view.cells[0].y+1;
    assert(!controls.update(g,q,0,in).action_failed&&g.cursor().count==5&&g.slot_predicted(0));
    in.touch_x=chest_view.cells[36].x+1;in.touch_y=chest_view.cells[36].y+1;
    assert(!controls.update(g,q,0,in).action_failed);
    assert(g.slots()[36].count==5&&g.slot_predicted(36)&&g.cursor_predicted()&&!g.cursor().count);
    wait([&]{return g.container_state()==3&&!g.cursor_predicted();});
    mc::ItemStack hotbar{};bool prediction=true;assert(g.hotbar_item(0,hotbar,prediction)&&hotbar.count==5&&!prediction);
    assert(g.request_click(36,0,1)&&g.slot_predicted(36)&&g.slots()[0].count==5&&!g.slots()[36].count);
    assert(g.request_click(0,1,2)&&g.slot_predicted(37)&&g.slots()[37].count==5&&!g.slots()[0].count);
    wait([&]{return g.container_state()==4&&!g.slot_predicted(37);});
    in={};in.close_pressed=true;assert(!controls.update(g,q,0,in).inventory);
    wait([&]{return !g.chat_history().empty();});
    assert(g.chat_history().back()=="Fixture success"&&g.pending_block_actions()==0);
    std::puts("PASS ClientSession real TCP held/item/slot/cursor, receipt vs mutation, block placement, entity removal, system chat, vitals");
}
