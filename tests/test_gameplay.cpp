#include "gameplay.hpp"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>
using namespace mc;
namespace {
struct Fixture { bool wall=false, slab=false, gap=false, ceiling=false, unloaded=false, water=false, ladder=false; size_t queries=0; };
BlockCell block(void* ctx,int32_t x,int32_t y,int32_t z){
    auto&f=*static_cast<Fixture*>(ctx);++f.queries;
    if(f.unloaded&&z>=3)return {};
    if(f.water&&y>=1&&y<4)return {5,true,false,false,1.f};
    if(f.ladder&&y>=1&&y<4)return {6,true,false,true,0.f,.6f,true};
    if(y==0&&(!f.gap||z<3))return {1,true,true,true};
    if(f.wall&&z==4&&y>=1&&y<=4&&std::abs(x)<3)return {1,true,true,true};
    if(f.slab&&z==2&&y==1&&std::abs(x)<3)return {2,true,true,true};
    if(f.ceiling&&y==3&&z>=1&&z<3&&std::abs(x)<2)return {1,true,true,true};
    return {0,true,false,false};
}
size_t shapes(void*,uint32_t s,Box*out,size_t cap){
    if(cap==0)return 0;
    out[0]={0,0,0,1,s==2?.5:1.0,1};return 1;
}
struct Receiver {std::vector<GameplayEvent> events;bool reject=false;};
bool receive(void*c,const GameplayEvent&e){
    auto&r=*static_cast<Receiver*>(c);
    if(r.reject)return false;
    r.events.push_back(e);return true;
}
bool near(double a,double b,double e=1e-6){return std::abs(a-b)<e;}
void advance(Gameplay&g,WorldQuery w,Input input,unsigned ticks){
    for(unsigned t=0;t<ticks;++t)assert(g.update(.05,input,w)==1);
}
}
int main(){
    Fixture fixture;WorldQuery w{&fixture,block,shapes};Gameplay g;
    Receiver receiver;g.set_emitter(receive,&receiver);
    assert(!g.ready()&&g.update(.05,{},w)==0);
    assert(!g.spawn({std::numeric_limits<double>::quiet_NaN(),0,0}));
    assert(g.spawn({.5,1,.5},0,0));
    advance(g,w,{},1);
    assert(g.player().on_ground&&near(g.player().position.y,1));
    assert(g.update(.02,{},w)==0&&g.update(.03,{},w)==1);
    assert(receiver.events.size()==2);
    assert(near(g.direction().z,1));
    Input forward{};forward.forward=1;
    advance(g,w,forward,20);
    assert(g.player().position.z>4&&g.player().position.z<5.5);
    assert(g.player().on_ground&&near(g.player().position.y,1));
    std::printf("PASS fixed 20Hz walk, displacement %.6f blocks, query count %zu\n",g.player().position.z-.5,fixture.queries);
    assert(g.spawn({.5,1,.5},0,0));Input strafe{};strafe.strafe=1;advance(g,w,strafe,10);assert(g.player().position.x<0&&near(g.player().position.z,.5));
    assert(g.spawn({.5,1,.5},90,0));advance(g,w,forward,10);assert(g.player().position.x<0);
    assert(g.spawn({.5,1,.5}));Input jump{};jump.jump=true;
    advance(g,w,jump,1);double peak=g.player().position.y;
    assert(!g.player().on_ground&&near(peak,1.42));
    for(unsigned t=0;t<40;++t){advance(g,w,{},1);peak=std::max(peak,g.player().position.y);}
    assert(peak>2.1&&peak<2.4&&near(g.player().position.y,1)&&g.player().on_ground);
    std::printf("PASS gravity/jump/landing, apex %.6f\n",peak);
    fixture.wall=true;assert(g.spawn({.5,1,.5}));advance(g,w,forward,40);
    assert(near(g.player().position.z,3.7)&&g.player().horizontal_collision);
    auto h=g.target(w);assert(h.hit&&h.block.z==4&&h.block.y==2&&h.face==Face::north&&near(h.point.z,4));
    OutlineEdge outline[96]{};
    assert(block_outline(w,h,outline,96)==12&&block_outline(w,h,outline,11)==0);
    assert(near(outline[0].from.z,3.999)&&near(outline[0].to.x,1.001));
    auto stale=h;stale.state=9;assert(block_outline(w,stale,outline,96)==0);
    assert(g.dig(EventKind::dig_start,h));auto first=receiver.events.back();
    assert(g.dig(EventKind::dig_finish,h));assert(receiver.events.back().sequence==first.sequence+1);
    assert(g.use_block(h));assert(g.swing());assert(!g.swing(2));assert(!g.select_slot(9)&&g.select_slot(7)&&g.selected_slot()==7);
    std::puts("PASS collision wall / selectable ray / interaction intent sequencing");
    fixture.wall=false;fixture.ceiling=true;assert(g.spawn({.5,1,1.5}));
    advance(g,w,jump,1);assert(near(g.player().position.y,1.2));
    advance(g,w,{},20);assert(near(g.player().position.y,1)&&g.player().on_ground);
    fixture.ceiling=false;fixture.slab=true;fixture.wall=true;
    assert(g.spawn({.5,1,.5},0,27.0f));
    auto slab_hit=g.target(w);assert(slab_hit.hit&&slab_hit.block.z==2&&slab_hit.state==2);
    assert(block_outline(w,slab_hit,outline,96)==12);
    double max_y=0;for(size_t i=0;i<12;++i)max_y=std::max(max_y,std::max(outline[i].from.y,outline[i].to.y));
    assert(near(max_y,1.501));
    assert(g.spawn({.5,1,.5},0,10.0f));
    auto above_slab=g.target(w);assert(above_slab.hit&&above_slab.block.z==4);
    fixture.wall=false;assert(g.spawn({.5,1,.5}));advance(g,w,forward,10);
    assert(g.player().position.z>2&&near(g.player().position.y,1.5));
    std::puts("PASS half-block step");
    fixture.slab=false;fixture.gap=true;assert(g.spawn({.5,1,2.4}));
    Input sneak=forward;sneak.sneak=true;advance(g,w,sneak,100);
    assert(g.player().position.z<=3.3+1e-6&&near(g.player().position.y,1)&&g.player().crouching);
    std::puts("PASS crouch ledge stop");
    fixture.gap=false;fixture.unloaded=true;assert(g.spawn({.5,1,.5}));advance(g,w,forward,40);
    assert(near(g.player().position.z,2.7)&&!g.target(w).hit);
    fixture.unloaded=false;std::puts("PASS unknown chunk movement/ray barrier");
    fixture.water=true;assert(g.spawn({.5,2,.5}));advance(g,w,jump,5);
    assert(g.player().in_water&&g.player().position.y>2);
    fixture.water=false;advance(g,w,{},1);assert(!g.player().in_water);
    assert(g.spawn({.5,1,.5}));Input sprint=forward;sprint.sprint=true;advance(g,w,sprint,20);
    assert(g.player().position.z>5.5);
    assert(g.spawn({.5,1,.5}));sprint.jump=true;advance(g,w,sprint,1);
    assert(g.player().position.z>.75&&g.player().position.y>1.4);
    std::puts("PASS bounded water ascent and sprint jump boost (neutral material fixture)");
    fixture.ladder=true;assert(g.spawn({.5,2,.5}));
    advance(g,w,{},5);assert(g.player().climbing&&g.player().position.y>1);
    assert(g.spawn({.5,2,.5}));Input hold{};hold.sneak=true;advance(g,w,hold,8);assert(near(g.player().position.y,2));
    assert(g.spawn({.5,2,.5}));advance(g,w,jump,5);assert(g.player().climbing&&g.player().position.y>2.9);
    fixture.ladder=false;advance(g,w,{},1);assert(!g.player().climbing);
    assert(g.block_sequence()==3&&g.pending_block_actions()==3);
    assert(!g.server_block_ack(4)&&g.server_block_ack(2)&&g.pending_block_actions()==1);
    assert(g.server_block_ack(1)&&g.pending_block_actions()==1);
    assert(g.server_block_ack(3)&&g.pending_block_actions()==0);
    std::puts("PASS explicit climb metadata and cumulative action receipts (not mutation)");
    // Remote correction always wins. A failed teleport acknowledgement blocks future movement.
    assert(g.server_teleport(31,{20,5,0},45,-10));assert(receiver.events.back().kind==EventKind::teleport_confirm);
    assert(g.server_teleport(32,{1,2,3},5,8,31));assert(near(g.player().position.x,21)&&near(g.player().position.y,7)&&near(g.player().position.z,3)&&near(g.player().yaw,50)&&near(g.player().pitch,-2));
    assert(!g.server_teleport(32,{0,0,0},0,0,32));
    assert(g.server_teleport_motion(35,{.5,1,.5},{.2,.3,.4},0,0,0));
    assert(near(g.player().velocity.x,.2)&&near(g.player().velocity.y,.3)&&near(g.player().velocity.z,.4));
    assert(g.server_teleport_motion(36,{0,0,0},{.1,.1,.1},90,0,1|2|4|8|16|32|64|128|256));
    // old yaw0 to resolved90: X becomes -Z and Z becomes X before packet offset.
    assert(near(g.player().velocity.x,-.3)&&near(g.player().velocity.y,.4)&&near(g.player().velocity.z,.3));
    auto saved=g.player();assert(!g.server_teleport_motion(37,{0,0,0},{2,0,0},0,0,0));
    assert(near(g.player().position.x,saved.position.x)&&near(g.player().velocity.x,saved.velocity.x));
    assert(!g.server_teleport_motion(37,{0,0,0},{0,0,0},0,0,512));
    receiver.reject=true;assert(!g.server_teleport(33,{.5,1,.5},0,0));assert(g.update(.25,forward,w)==0);
    receiver.reject=false;assert(g.update(.05,forward,w)==1);
    assert(receiver.events[receiver.events.size()-2].kind==EventKind::teleport_confirm);
    assert(g.update(100,{},w)==5);assert(g.update(-1,{},w)==0);
    std::puts("PASS authoritative absolute/relative correction, ack retry, bounded tick backlog");
    assert(g.open_container(0,12,46));assert(!g.request_click(9,0,0));
    ItemStack snapshot[46]{};snapshot[9]={1,64,true};snapshot[10]={2,2,false};
    assert(g.container_snapshot(0,12,snapshot,46));
    assert(g.request_click(9,0,0)&&receiver.events.back().state==12);
    assert(g.slots()[9].count==0&&g.cursor().count==64&&g.slot_predicted(9)&&g.cursor_predicted());
    assert(!g.player_inventory_slot_known(9)); // don't report projection as an observed server slot
    assert(!g.request_click(10,0,0)&&!g.request_click(46,0,0)&&!g.request_click(9,0,1));
    assert(g.request_click(9,0,0)&&receiver.events.back().state==12); // no echo required
    assert(g.slots()[9].count==64&&g.cursor().count==0);
    assert(!g.container_slot(0,11,9,{1,4,true}));
    assert(g.container_slot(0,13,9,{1,4,true})&&g.slots()[9].count==4);
    assert(!g.container_known()&&!g.request_click(9,0,0)); // correction invalidates further prediction
    assert(g.server_cursor({}));
    snapshot[9]={1,4,true};assert(g.container_snapshot(0,14,snapshot,46));
    assert(g.container_known()&&!g.slot_predicted(9)&&!g.cursor_predicted());
    ItemStack bad[46]{};bad[9]={0,1,true};
    assert(!g.container_snapshot(0,15,bad,46)&&g.container_state()==14);
    receiver.reject=true;assert(!g.request_click(9,0,0)&&g.slots()[9].count==4);receiver.reject=false;
    assert(g.request_close_container()&&g.container_id()==-1);
    assert(g.server_held_slot(0)&&!g.drop_selected());
    assert(g.server_player_inventory_slot(36,{7,3,true})&&g.drop_selected());
    assert(receiver.events.back().kind==EventKind::drop_selected&&receiver.events.back().value==0);
    assert(g.player_inventory()[36].count==3&&!g.player_inventory_slot_known(36));
    ItemStack projectedItem{};bool projectedFlag=false;
    assert(g.hotbar_item(0,projectedItem,projectedFlag)&&projectedFlag&&projectedItem.count==2);
    assert(g.drop_selected(true)&&receiver.events.back().value==1);
    assert(g.hotbar_item(0,projectedItem,projectedFlag)&&projectedFlag&&projectedItem.count==0&&!g.drop_selected());
    assert(g.server_player_inventory_slot(36,{7,1,true}));
    assert(g.hotbar_item(0,projectedItem,projectedFlag)&&!projectedFlag&&projectedItem.count==1);
    ItemStack dropWindow[46]{};dropWindow[36]={7,3,true};
    assert(g.open_container(0,20,46)&&g.container_snapshot(0,20,dropWindow,46));
    assert(g.drop_selected()&&g.slots()[36].count==2&&g.slot_predicted(36));
    assert(g.container_slot(0,21,36,{7,3,true})&&g.container_known()&&!g.slot_predicted(36));
    assert(g.server_pickup_notice(123,456,1)&&g.pickup_notice().amount==1);
    assert(!g.server_pickup_notice(123,456,0)&&g.pickup_notice().amount==1);
    assert(!g.open_container(2,0,Gameplay::max_slots+1));
    std::puts("PASS bounded click projection, no-echo chaining, authoritative correction and resync");
    assert(g.spawn({.5,1,.5}));
    assert(g.upsert_entity({1,7,{1,1,1},0,0}));
    assert(g.attack_entity(1));assert(g.move_entity(1,{8,0,0}));assert(!g.attack_entity(1));
    assert(g.remove_entity(1)&&!g.remove_entity(1));
    assert(g.upsert_entity({3,2,{0,1,1},350,0}));
    assert(g.upsert_entity({3,2,{2,1,1},10,20}));
    assert(g.entities()[0].position.x==2&&g.entities()[0].visual_position.x==0);
    advance(g,w,{},1);
    assert(near(g.entities()[0].visual_position.x,1)&&near(g.entities()[0].visual_yaw,0));
    advance(g,w,{},1);
    assert(near(g.entities()[0].visual_position.x,2)&&near(g.entities()[0].visual_pitch,20));
    assert(g.upsert_entity({3,2,{3,1,1},45,0},true)&&g.entities()[0].visual_position.x==3);
    assert(g.remove_entity(3));
    for(size_t i=0;i<Gameplay::max_entities;++i)assert(g.upsert_entity({int32_t(i),1,{1,1,1},0,0}));
    assert(!g.upsert_entity({1000,1,{1,1,1},0,0}));
    assert(!g.move_entity(0,{std::numeric_limits<double>::infinity(),0,0}));
    assert(g.send_chat("hello")&&!g.send_chat(std::string(257,'a'))&&!g.send_chat("\xC0\x80")&&!g.send_chat("\033[31m"));
    assert(g.send_chat("Gr\xC3\xBC\xC3\x9F" "e"));
    for(size_t i=0;i<Gameplay::max_chat+3;++i)assert(g.receive_chat("message "+std::to_string(i)));
    assert(g.chat_history().size()==Gameplay::max_chat&&g.chat_history()[0]=="message 3");
    std::puts("PASS bounded entity snapshots, explicit attack and UTF-8 chat intent");
    g.reset();assert(!g.ready()&&g.entities().empty()&&g.chat_history().empty());
    std::puts("gameplay fixtures all passed");
}
