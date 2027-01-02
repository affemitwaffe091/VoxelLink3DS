#include "gameplay.hpp"
#include "context_collision.hpp"
#include "component_hash.hpp"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>
using namespace mc;
namespace {
struct Fixture { bool wall=false, slab=false, gap=false, ceiling=false, unloaded=false, water=false, ladder=false, side_water=false, upper_water=false, unknown_fluid=false; size_t queries=0; bool lava=false,slowing=false,web=false,bouncy=false,bubble=false; };
BlockCell block(void* ctx,int32_t x,int32_t y,int32_t z){
    auto&f=*static_cast<Fixture*>(ctx);++f.queries;
    if(f.unloaded&&z>=3)return {};
    if(f.lava&&y>=1&&y<4){BlockCell c{9,true,false,false};c.lava_height=1;return c;}
    if(f.bubble&&y>=1&&y<4){BlockCell c{9,true,false,false};c.water_height=1;c.bubble=1;return c;}
    if(f.web&&y==1){BlockCell c{9,true,false,true};c.stuck_xz=.25f;c.stuck_y=.05f;return c;}
    if(f.slowing&&y==0){BlockCell c{1,true,true,true};c.motion_factor=.4f;c.jump_factor=.5f;return c;}
    if(f.bouncy&&y==0){BlockCell c{1,true,true,true};c.bounce=true;return c;}
    if(f.unknown_fluid&&x==1&&y==2)return {8,true,false,false,0.f,.6f,false,false};
    if(f.side_water&&x==1&&y==1)return {5,true,false,false,.8f};
    if(f.upper_water&&x==1&&y==2)return {5,true,false,false,.8f};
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
    MovementTuning altered{};altered.gravity=.04;altered.jump=.5;altered.known=3;
    assert(g.set_movement_tuning(altered)&&g.spawn({.5,1,.5}));advance(g,w,jump,1);
    assert(near(g.player().position.y,1.5));advance(g,w,{},1);
    assert(near(g.player().position.y,1.5+(.5-.04)*.98));
    assert(g.set_movement_tuning({}));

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
    fixture.side_water=true;assert(g.spawn({.8,1,.5}));advance(g,w,{},1);assert(g.player().in_water&&g.player().fluid_contact_known);
    assert(g.spawn({.7,1,.5}));advance(g,w,{},1);assert(!g.player().in_water&&g.player().fluid_contact_known);
    assert(g.spawn({.8,1.9,.5}));advance(g,w,{},1);assert(!g.player().in_water);
    fixture.upper_water=true;assert(g.spawn({.8,1.9,.5}));advance(g,w,{},1);assert(g.player().in_water);
    fixture.side_water=false;fixture.upper_water=false;fixture.unknown_fluid=true;
    assert(g.spawn({.8,1,.5}));advance(g,w,{},1);assert(!g.player().in_water&&!g.player().fluid_contact_known);
    fixture.unknown_fluid=false;
    fixture.side_water=true;assert(g.server_teleport_motion(99,{.69,1,.5},{.1,0,0},0,0,0));advance(g,w,{},1);
    assert(g.player().in_water);
    fixture.side_water=false;
    assert(g.server_teleport_motion(100,{0,20,0},{0,-3,0},0,0,0));advance(g,w,{},8);
    assert(g.player().on_ground&&near(g.player().position.y,1));
    std::puts("PASS body fluid contact, strict boundary, stacked water, missing metadata, same-tick entry and falling collision");
    assert(g.spawn({.5,1,.5}));Input sprint=forward;sprint.sprint=true;advance(g,w,sprint,20);
    assert(g.player().position.z>5.5);
    assert(g.spawn({.5,1,.5}));sprint.jump=true;advance(g,w,sprint,1);
    assert(g.player().position.z>.75&&g.player().position.y>1.4);
    std::puts("PASS bounded water ascent and sprint jump boost (neutral material fixture)");
    fixture.lava=true;assert(g.spawn({.5,2,.5}));
    advance(g,w,jump,5);assert(g.player().in_lava&&!g.player().in_water&&g.player().position.y>2);
    fixture.lava=false;fixture.bubble=true;assert(g.spawn({.5,1.3,.5}));
    advance(g,w,{},5);assert(g.player().in_water&&g.player().position.y>1.3);
    fixture.bubble=false;fixture.water=true;assert(g.spawn({.5,1,.5}));Input swim=forward;swim.sprint=true;
    advance(g,w,swim,3);assert(g.player().swimming&&g.eye_y()<g.player().position.y+.5);
    fixture.water=false;fixture.slowing=true;assert(g.spawn({.5,1,.5}));
    advance(g,w,forward,20);assert(g.player().position.z<3.0);
    assert(g.spawn({.5,1,.5}));advance(g,w,jump,1);assert(near(g.player().position.y,1.21));
    fixture.slowing=false;fixture.web=true;assert(g.spawn({.5,1,.5}));advance(g,w,forward,20);
    assert(g.player().position.z<1.6);fixture.web=false;
    fixture.bouncy=true;assert(g.spawn({.5,4,.5}));assert(g.server_player_motion({0,-1,0}));
    bool bounced=false;for(unsigned i=0;i<10;++i){advance(g,w,{},1);bounced|=g.player().velocity.y>0;}
    assert(bounced);fixture.bouncy=false;
    MovementTuning flight{};flight.abilities_known=flight.may_fly=flight.flying=true;flight.fly_speed=.05;
    assert(g.set_movement_tuning(flight)&&g.spawn({.5,1,.5}));advance(g,w,jump,8);
    assert(g.player().flying&&!g.player().on_ground&&g.player().position.y>2.5);
    const auto high=g.player().position.y;Input descend{};descend.sneak=true;advance(g,w,descend,12);
    assert(g.player().position.y<high&&!g.player().crouching);
    flight.spectator=true;assert(g.set_movement_tuning(flight));fixture.wall=true;assert(g.spawn({.5,1,.5}));
    advance(g,w,forward,30);assert(g.player().position.z>4.5);fixture.wall=false;
    assert(g.set_movement_tuning({}));assert(g.spawn({.5,1,.5}));
    MovementTuning floatup{};floatup.levitation_level=2;assert(g.set_movement_tuning(floatup));
    advance(g,w,{},20);assert(g.player().position.y>2);
    assert(g.set_movement_tuning({})&&g.spawn({.5,5,.5}));
    advance(g,w,{},5);const auto normal_y=g.player().position.y;
    MovementTuning gentle{};gentle.slow_falling=true;assert(g.set_movement_tuning(gentle)&&g.spawn({.5,5,.5}));
    advance(g,w,{},5);assert(g.player().position.y>normal_y);
    assert(g.set_movement_tuning({})&&g.spawn({.5,1,.5}));
    assert(g.server_player_motion({.5,0,0}));assert(g.server_player_motion({.2,.1,0},true));assert(near(g.player().velocity.x,.7));
    assert(!g.server_player_motion({5,0,0})&&near(g.player().velocity.x,.7));
    advance(g,w,{},1);assert(g.player().position.x>1);
    std::puts("PASS lava buoyancy, bubble lift, compact swim, slowdown/web, slime bounce, authorized flight, levitation/slow fall and received impulse (neutral simulation)");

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
    auto saved=g.player();assert(!g.server_teleport_motion(37,{0,0,0},{5,0,0},0,0,0));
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
    assert(g.request_click(36,0,0)&&g.cursor().count==3);
    assert(g.server_player_inventory_slot(37,{8,1,true}));
    assert(g.container_known()&&g.container_state()==21&&g.slot_predicted(36)&&g.cursor().count==3);
    assert(g.request_click(9,0,0)&&g.slots()[9].count==3);
    assert(g.server_player_inventory_slot(9,{7,3,true})&&g.container_known()&&!g.slot_predicted(9));
    assert(g.server_player_inventory_slot(36,{7,2,true})&&!g.container_known());
    assert(g.server_pickup_notice(123,456,1)&&g.pickup_notice().amount==1);
    assert(!g.server_pickup_notice(123,456,0)&&g.pickup_notice().amount==1);
    assert(!g.open_container(2,0,Gameplay::max_slots+1));
    std::puts("PASS bounded click projection, no-echo chaining, authoritative correction and resync");
    // General menu operations: exact player equipment, offhand swap, hopper,
    // shulker insertion restriction, explicit throw/cursor drop and correction.
    g.reset();g.set_emitter(receive,&receiver);
    assert(g.spawn({.5,1,.5}));
    g.set_stack_limit_query([](void*,uint32_t item)->uint32_t{return item==10?1:64;});
    g.set_equipment_slot_query([](void*,uint32_t item)->int{return item==10?5:item==11?45:0;});
    g.set_player_transfer_query([](void*,uint32_t){return true;});
    g.set_storage_fit_query([](void*,uint32_t item){return item!=99;});
    g.set_item_max_damage_query([](void*,uint32_t item)->uint32_t{return item==10?100:0;});
    ItemStack damaged{10,1,false};damaged.component_flags=4;damaged.damage=7;
    assert(g.item_max_damage(damaged)==100);
    damaged.component_flags|=2;damaged.max_damage=35;assert(g.item_max_damage(damaged)==35);
    damaged.component_flags=4;damaged.removed_flags=2;assert(g.item_max_damage(damaged)==0);
    std::array<ItemStack,46> equip{};
    equip[9]={10,1};equip[10]={2,12};equip[11]={3,3};equip[12]={11,1};
    assert(g.open_container(0,1,46)&&g.container_snapshot(0,1,equip.data(),46));
    assert(g.request_click(9,0,1)&&g.slots()[5].item==10&&!g.slots()[9].count);
    assert(g.request_click(5,0,0)&&g.cursor().item==10&&!g.slots()[5].count);
    assert(g.request_click(5,0,0)&&!g.cursor().count&&g.slots()[5].item==10);
    assert(g.request_click(12,0,1)&&g.slots()[45].item==11&&!g.slots()[12].count);
    assert(g.request_click(10,40,2)&&g.slots()[45].item==2&&g.slots()[10].item==11);
    assert(g.request_click(45,0,4)&&g.slots()[45].count==11);
    assert(g.request_click(45,1,4)&&!g.slots()[45].count);
    assert(g.request_click(11,0,0)&&g.cursor().count==3);
    assert(g.request_click(-999,1,0)&&g.cursor().count==2);
    assert(g.request_click(-999,0,0)&&!g.cursor().count);
    assert(g.request_click(5,0,1)&&g.slots()[5].count==0&&g.slots()[9].item==10);
    assert(g.request_click(9,0,0)&&g.cursor().item==10);
    assert(g.request_click(10,1,0)&&g.slots()[10].item==10&&g.cursor().item==11);
    assert(!g.request_click(5,0,0)); // wrong equipment slot
    assert(g.request_click(45,0,0)&&g.slots()[45].item==11&&!g.cursor().count);
    assert(g.request_close_container()&&g.use_item(1)); // deterministic clean-close offhand projection
    std::array<ItemStack,41> hopper{};
    hopper[0]={3,10};hopper[40]={4,64};hopper[5]={5,12};
    assert(g.open_container(2,2,41,5,17)&&g.container_snapshot(2,2,hopper.data(),41));
    assert(g.request_click(0,0,1)&&g.slots()[39].item==3&&g.slots()[39].count==10);
    assert(g.request_click(5,0,1)&&g.slots()[0].item==5&&g.slots()[0].count==12);
    assert(g.request_click(0,0,0)&&g.begin_drag(true)&&g.add_drag_slot(1)&&g.add_drag_slot(2)&&g.end_drag());
    assert(g.slots()[1].count==1&&g.slots()[2].count==1&&g.cursor().count==10);
    assert(g.request_click(0,0,0)&&g.request_close_container());
    std::array<ItemStack,63> shulker{};
    shulker[27]={99,1};shulker[28]={3,2};shulker[0]={4,4};
    assert(g.open_container(3,3,63,27,21)&&g.container_snapshot(3,3,shulker.data(),63));
    assert(!g.request_click(27,0,1)); // nested shulker forbidden, even quick transfer
    assert(g.request_click(27,0,0)&&!g.menu_slot_actionable(1)&&!g.request_click(1,0,0));
    assert(g.begin_drag(false)&&!g.add_drag_slot(1)&&g.add_drag_slot(29)&&g.end_drag());
    assert(g.slots()[29].item==99&&!g.cursor().count);
    assert(g.request_click(28,0,1)&&g.slots()[1].item==3);
    assert(g.request_click(1,0,4)&&g.slots()[1].count==1&&!g.cursor().count);
    assert(g.container_slot(3,4,1,{3,2})&&!g.container_known()); // genuine contrary-authority invalidates
    std::puts("PASS equipment/quick equip, offhand, explicit throws, cursor drops, hopper, restricted shulker, checked server corrections");
    // Grindstone projection only consumes the exact observed result and
    // authoritative input stacks (damage math known; XP remains server-owned).
    std::array<ItemStack,39> grind{};
    ItemStack damagedTool{10,1,false};damagedTool.component_flags=4;damagedTool.damage=70;
    ItemStack repaired{10,1,false};repaired.component_flags=4;repaired.damage=35;
    grind[0]=damagedTool;grind[1]=damagedTool;grind[2]=repaired;
    assert(g.open_container(4,4,39,0,16)&&g.container_snapshot(4,4,grind.data(),39));
    assert(g.grindstone_container()&&g.can_take_grindstone_result()&&g.request_click(2,0,0));
    assert(g.cursor().item==10&&g.cursor().damage==35&&!g.slots()[0].count&&!g.slots()[1].count&&!g.slots()[2].count);
    assert(g.request_click(3,0,0)&&g.slots()[3].damage==35&&!g.cursor().count);
    grind[2].damage=36;assert(g.container_snapshot(4,5,grind.data(),39)&&!g.can_take_grindstone_result());
    grind[0]={};grind[2]={};grind[3]={10,1};assert(g.container_snapshot(4,6,grind.data(),39));
    assert(g.request_click(3,0,0)&&g.request_click(0,0,0)&&!g.can_take_grindstone_result());
    std::puts("PASS grindstone exact server output validation, combined durability and result invalidation");
    // Drag distribution now works directly on crafting inputs and player
    // areas of mapped workstations, never on restricted result/fuel slots.
    std::array<ItemStack,46> table{};table[10]={2,8};
    assert(g.open_container(5,1,46,0,13)&&g.container_snapshot(5,1,table.data(),46));
    assert(g.request_click(10,0,0)&&g.begin_drag(true)&&g.add_drag_slot(1)&&g.add_drag_slot(2)&&g.add_drag_slot(3)&&!g.add_drag_slot(0)&&g.end_drag());
    assert(g.slots()[1].count==1&&g.slots()[2].count==1&&g.slots()[3].count==1&&g.cursor().count==5&&!g.crafting_result_known());
    std::array<ItemStack,39> work{};work[3]={2,8};
    assert(g.open_container(6,1,39,0,15)&&g.container_snapshot(6,1,work.data(),39));
    assert(g.request_click(3,0,0)&&g.begin_drag(false)&&!g.add_drag_slot(0)&&!g.add_drag_slot(2)&&g.add_drag_slot(4)&&g.add_drag_slot(5)&&g.end_drag());
    assert(g.slots()[4].count==4&&g.slots()[5].count==4&&!g.cursor().count);
    std::puts("PASS drag distribution across 3x3 crafting and mapped workstation player area");
    // Ordinary furnace routing uses actual synchronized recipe properties,
    // default item fuel metadata and vanilla priority (smelt before fuel).
    g.set_item_fuel_query([](void*,uint32_t item,int kind)->int{return kind==0&&(item==2||item==3)?1:0;});
    g.set_recipe_catalog({{"minecraft:furnace_input",{2}}},{});
    work={};work[3]={2,8};work[4]={3,4};work[5]={4,2};work[2]={5,12};
    assert(g.open_container(7,1,39,0,15)&&g.container_snapshot(7,1,work.data(),39));
    assert(g.request_click(3,0,1)&&g.slots()[0].item==2&&g.slots()[0].count==8); // both smelt+fuel, input wins
    assert(g.request_click(4,0,1)&&g.slots()[1].item==3&&g.slots()[1].count==4);
    assert(g.request_click(5,0,1)&&g.slots()[30].item==4&&g.slots()[30].count==2);
    assert(g.request_click(2,0,1)&&g.slots()[38].item==5&&g.slots()[38].count==12); // result reversed
    assert(g.request_click(0,0,1)&&g.slots()[3].item==2);
    work={};work[3]={1151,4};assert(g.container_snapshot(7,2,work.data(),39));
    assert(g.request_click(3,0,0)&&g.request_click(1,0,0)&&g.slots()[1].count==1&&g.cursor().count==3);
    std::puts("PASS furnace server recipe properties, smelt/fuel priority, shift collection and singleton bucket");
    // PICKUP_ALL: exact matching partial stacks first, then full stacks.
    std::array<ItemStack,46> all{};all[10]={2,20};all[11]={2,14};all[12]={2,64};all[13]={3,32};
    assert(g.open_container(0,8,46)&&g.container_snapshot(0,8,all.data(),46,{2,5}));
    assert(g.request_click(9,0,6)&&g.cursor().count==64&&!g.slots()[10].count&&!g.slots()[11].count&&g.slots()[12].count==39&&g.slots()[13].count==32);
    assert(g.container_snapshot(0,9,all.data(),46,{2,59})&&g.request_click(9,1,6)&&g.slots()[11].count==9&&g.slots()[10].count==20);
    all[5]={2,1};assert(g.container_snapshot(0,10,all.data(),46,{2,5})&&!g.request_click(9,0,6));
    std::puts("PASS exact pickup-all direction, two-pass order and restricted slot exclusion");
    // Same exact generic inventory semantics remain available in the player
    // region of every mapped workstation, but not restricted input/output.
    work={};work[3]={2,12};work[4]={2,14};work[5]={3,4};work[30]={5,1};
    assert(g.open_container(14,1,39,0,16)&&g.container_snapshot(14,1,work.data(),39));
    assert(g.request_click(5,0,2)&&g.slots()[5].item==5&&g.slots()[30].item==3);
    assert(g.request_click(30,0,4)&&g.slots()[30].count==3);
    assert(g.request_click(3,0,0)&&g.request_click(5,1,0)&&g.cursor().item==5&&g.slots()[5].count==12);
    assert(g.request_click(3,0,0)&&!g.cursor().count);
    assert(g.request_click(4,0,0)&&g.request_click(4,0,6)&&g.cursor().count==26&&!g.slots()[5].count);
    work[0]={2,1};assert(g.container_snapshot(14,2,work.data(),39,{2,5})&&!g.request_click(6,0,6));
    // Exact 2x2/3x3 bulk result: all inputs exhausted, no remainder, enough space.
    g.set_craft_grid_rule_query([](void*,const std::array<ItemStack,4>& grid,ItemStack out){return grid[0].item==2&&out.item==3&&out.count==4;});
    g.set_craft_table_rule_query([](void*,const std::array<ItemStack,9>& grid,ItemStack out){return grid[0].item==2&&grid[1].item==2&&out.item==3&&out.count==4;});
    all={};all[0]={3,4};all[1]={2,3};all[44]={3,60};
    assert(g.open_container(0,20,46)&&g.container_snapshot(0,20,all.data(),46));
    assert(g.request_click(0,0,1)&&g.slots()[44].count==64&&g.slots()[43].count==8&&!g.slots()[0].count&&!g.slots()[1].count&&!g.cursor().count);
    table={};table[0]={3,4};table[1]={2,2};table[2]={2,2};table[45]={3,62};
    assert(g.open_container(15,1,46,0,13)&&g.container_snapshot(15,1,table.data(),46));
    assert(g.request_click(0,0,1)&&g.slots()[45].count==64&&g.slots()[44].count==6&&!g.slots()[1].count&&!g.slots()[2].count);
    table[2].count=3;assert(g.container_snapshot(15,2,table.data(),46)&&!g.request_click(0,0,1));
    table[2].count=2;for(size_t i=10;i<45;++i)table[i]={5,64};
    assert(g.container_snapshot(15,3,table.data(),46)&&!g.request_click(0,0,1));
    std::puts("PASS workstation inventory swap/throw/pickup-all, exact full-capacity bulk 2x2 and 3x3 crafting, no partial guesses");
    Gameplay creative;Receiver creative_receipts;creative.set_emitter(receive,&creative_receipts);assert(creative.spawn({.5,1,.5}));
    creative.set_stack_limit_query([](void*,uint32_t item)->uint32_t{return item==2?64:item==10?1:0;});
    creative.set_equipment_slot_query([](void*,uint32_t item)->int{return item==10?5:0;});
    assert(!creative.creative_mode()&&!creative.creative_set_slot(36,{2,64}));
    MovementTuning cm{};cm.abilities_known=true;cm.creative=true;cm.may_fly=true;assert(creative.set_movement_tuning(cm));
    assert(creative.creative_mode()&&creative.creative_item_limit(2)==64&&!creative.creative_item_limit(999));
    assert(creative.request_flight(true)&&creative.movement_tuning().flying&&creative_receipts.events.back().kind==EventKind::flight_mode);
    assert(creative.request_flight(false)&&!creative.movement_tuning().flying);
    assert(!creative.creative_set_slot(36,{2,65})&&!creative.creative_set_slot(36,{999,1})&&!creative.creative_set_slot(5,{2,1}));
    assert(creative.creative_set_slot(5,{10,1})&&creative.creative_set_slot(36,{2,64}));
    ItemStack selected{};bool projected=false;assert(creative.hotbar_item(0,selected,projected)&&projected&&selected.count==64);
    assert(creative_receipts.events.back().kind==EventKind::creative_set_slot&&creative_receipts.events.back().slot==36);
    assert(creative.server_player_inventory_slot(36,{2,32})&&creative.hotbar_item(0,selected,projected)&&!projected&&selected.count==32);
    cm.creative=false;assert(creative.set_movement_tuning(cm)&&!creative.creative_set_slot(36,{}));
    cm.creative=true;cm.spectator=true;cm.flying=true;assert(creative.set_movement_tuning(cm)&&!creative.creative_set_slot(36,{2,1})&&!creative.request_flight(false));
    assert(creative.set_movement_tuning({})&&!creative.request_flight(true));
    std::puts("PASS observed creative mode only, exact registry stack limit/equipment, provisional state and authoritative correction");
    // Context-sensitive shapes: enter scaffold from side, climb and sneak
    // descend, stand on its top, powder snow only supports authorized boots
    // or a verified falling context (unknown equipment conservative).
    bool powder=false;WorldQuery dynamic_world{&powder,[](void* p,int32_t,int32_t y,int32_t z){
        if(y==0)return BlockCell{1,true,true,true};
        if(!*static_cast<bool*>(p)&&z==2&&y>=1&&y<=3){BlockCell c{24893,true,true,true};c.climbable=true;c.dynamic_collision=1;return c;}
        if(*static_cast<bool*>(p)&&z==2&&y==1){BlockCell c{32595,true,true,true};c.dynamic_collision=2;return c;}
        return BlockCell{0,true,false,false};}};
    Gameplay climber;assert(climber.spawn({.5,1,.5}));advance(climber,dynamic_world,forward,25);
    assert(climber.player().position.z>2);assert(climber.spawn({.5,1,2.5}));advance(climber,dynamic_world,jump,14);
    assert(climber.player().position.y>2.5);assert(climber.spawn({.5,4,2.5}));advance(climber,dynamic_world,{},2);assert(climber.player().on_ground&&near(climber.player().position.y,4));
    Input scaffold_descend{};scaffold_descend.sneak=true;advance(climber,dynamic_world,scaffold_descend,12);assert(climber.player().position.y<3.6);
    powder=true;assert(climber.spawn({.5,2,2.5}));advance(climber,dynamic_world,{},10);assert(near(climber.player().position.y,2));
    climber.set_equipment_slot_query([](void*,uint32_t item)->int{return item==1094?8:0;});assert(climber.server_player_inventory_slot(8,{}));
    assert(climber.spawn({.5,2,2.5}));advance(climber,dynamic_world,{},20);assert(climber.player().position.y<1.1);
    assert(climber.server_player_inventory_slot(8,{1094,1,true}));assert(climber.spawn({.5,2,2.5}));advance(climber,dynamic_world,{},10);assert(near(climber.player().position.y,2));
    advance(climber,dynamic_world,scaffold_descend,20);assert(climber.player().position.y<1.1);
    WorldQuery context{};context.local_collision_context=true;context.fall_distance=3;BlockCell snow{32595,true,true,true};snow.dynamic_collision=2;Box shape{};size_t ns=0;
    assert(local_context_shapes(context,snow,4,1,&shape,1,ns)&&ns==1&&near(shape.max_y,.9));
    std::puts("PASS scaffold ingress/climb/descent/top support and conservative powder snow leather boots/fall context");
    // Exact persistent map identity and base-color patch hashes (official
    // public local witness). Transient scale/lock result never mis-hashed.
    assert(ComponentHash::integer(0)==0x80157da4u&&ComponentHash::integer(42)==0x1e132948u);
    assert(ComponentHash::ascii("white")==0x4ca6e691u&&ComponentHash::ascii("black")==0x6c8c3fa0u);
    assert(ComponentHash::integer(0x123456)==0x112a62e7u&&ComponentHash::integer(0xffffff)==0x9af09acdu);
    ItemStack dyed{1094,1,false};dyed.dyed_color_present=true;dyed.dyed_color=0x123456;assert(dyed.hashable()&&!dyed.only_damage_patch());dyed.dyed_color=0x1000000;assert(!dyed.hashable());
    ItemStack map{1262,1,false};map.map_present=true;map.map_id=42;assert(map.hashable());
    ItemStack tint{1,1,false};tint.base_color_present=true;tint.base_color=15;assert(tint.hashable());tint.base_color=16;assert(!tint.hashable());
    ItemStack scale_map=map;scale_map.map_post_present=true;scale_map.map_post=1;assert(!scale_map.hashable());
    work={};work[0]=map;work[1]={1407,3};work[2]=map;work[2].count=2;
    assert(g.open_container(16,1,39,0,24)&&g.container_snapshot(16,1,work.data(),39)&&g.cartography_container()&&g.can_take_cartography_result());
    assert(g.request_click(2,0,0)&&g.cursor().count==2&&g.cursor().map_id==42&&!g.slots()[0].count&&g.slots()[1].count==2&&!g.slots()[2].count);
    assert(g.request_click(3,0,0)&&g.slots()[3].map_id==42);
    work[1]={1169,2};work[2]=scale_map;assert(g.container_snapshot(16,2,work.data(),39)&&!g.can_take_cartography_result()&&!g.request_click(2,0,0));
    assert(g.request_click(0,0,0)&&g.cursor().map_id==42&&g.request_click(3,0,0)&&g.slots()[3].map_id==42);
    work={};work[0]=map;work[1]={1407,1};work[2]=map;work[2].count=2;work[2].map_id=43;
    assert(g.container_snapshot(16,3,work.data(),39)&&!g.can_take_cartography_result());
    std::puts("PASS cartography exact observed copy workflow, wrong map identity/transient result rejected");
    // Beacon actual synchronized levels/properties and payment tag. Explicit
    // effect intent never fabricates consumed payment or player effects.
    std::array<ItemStack,37> beacon{};beacon[1]={2,3};beacon[2]={3,1};
    g.set_recipe_tag_query([](void*,const std::string& tag,uint32_t item){return tag=="minecraft:beacon_payment_items"?(item==2?1:0):-1;});
    assert(g.open_container(17,1,37,0,10)&&g.container_snapshot(17,1,beacon.data(),37)&&g.beacon_container());
    assert(!g.beacon_effect_allowed(0)&&!g.request_beacon_effect(0));
    assert(g.container_property(17,0,2)&&g.container_property(17,1,0)&&g.container_property(17,2,0));
    assert(g.beacon_effect_allowed(0)&&g.beacon_effect_allowed(10)&&!g.beacon_effect_allowed(4)&&!g.beacon_effect_allowed(0,9));
    assert(g.request_click(2,0,0)&&!g.request_click(0,0,0)&&g.request_click(2,0,0));
    assert(g.request_click(1,0,0)&&g.request_click(0,0,0)&&g.slots()[0].count==1&&g.cursor().count==2&&g.request_click(1,0,0));
    assert(g.request_beacon_effect(10)&&g.beacon_pending()&&g.slots()[0].count==1&&!g.request_beacon_effect(10));
    assert(receiver.events.back().kind==EventKind::beacon_effect&&receiver.events.back().value==10&&receiver.events.back().button==-1);
    assert(g.container_slot(17,2,0,{})&&!g.beacon_pending()&&!g.request_beacon_effect(10));
    assert(g.container_property(17,0,4)&&g.container_property(17,1,11)&&g.container_property(17,2,10));
    int32_t level=0,primary=-1,secondary=-1;assert(g.beacon_state(level,primary,secondary)&&level==4&&primary==10&&secondary==9);
    assert(g.beacon_effect_allowed(4,4)&&g.beacon_effect_allowed(4,9)&&!g.beacon_effect_allowed(4,2));
    std::puts("PASS beacon payment singleton/tag, actual property tiers, explicit intent and server-only consumption");
    // Registry-bound component hash. Pattern identity uses server resource key
    // (not registry ordinal in the component hash), preserving ordered layers.
    uint32_t bh=0;assert(ComponentHash::banner_layers({},bh)&&bh==0x8a1a0212u);
    assert(ComponentHash::banner_layers({{"minecraft:stripe_bottom",0}},bh)&&bh==0x97b373aeu);
    assert(ComponentHash::banner_layers({{"minecraft:stripe_bottom",14},{"minecraft:cross",11}},bh)&&bh==0xc92567fdu);
    assert(ComponentHash::banner_layers({{"minecraft:cross",11},{"minecraft:stripe_bottom",14}},bh)&&bh==0x7a78b592u);
    auto bn=[](void*,uint32_t id,std::string& name){if(id==42){name="minecraft:stripe_bottom";return true;}if(id==17){name="minecraft:cross";return true;}return false;};
    auto bt=[](void*,const std::string& tag,std::vector<uint32_t>& out){if(tag=="minecraft:no_item_required"){out={42,17};return true;}if(tag=="minecraft:pattern_item/flower"){out={42};return true;}return false;};
    std::array<ItemStack,40> loom{};loom[0]={1442,2};loom[1]={1237,2};loom[3]={1442,1,false};loom[3].banner_present=true;loom[3].banner_layers={{17,14}};
    assert(g.open_container(18,1,40,0,19)&&g.container_snapshot(18,1,loom.data(),40)&&g.loom_container()&&!g.loom_option_count());
    g.set_banner_queries(bn,bt);assert(g.loom_option_count()==2&&g.slots()[3].hashable());
    uint32_t pattern_id=0;std::string pname;assert(g.loom_option(1,pattern_id,pname)&&pattern_id==17&&pname=="minecraft:cross");
    assert(g.request_loom_pattern(1)&&receiver.events.back().kind==EventKind::menu_button&&receiver.events.back().value==1&&!g.can_take_loom_result());
    assert(g.container_property(18,0,1)&&g.container_slot(18,2,3,loom[3])&&g.can_take_loom_result());
    assert(g.request_click(3,0,0)&&g.cursor().banner_layers.size()==1&&g.slots()[0].count==1&&g.slots()[1].count==1&&g.slots()[3].count==1);
    assert(g.request_click(4,0,0)&&g.can_take_loom_result()&&g.request_click(3,0,0)&&!g.slots()[0].count&&!g.slots()[1].count&&!g.slots()[3].count);
    assert(g.request_click(5,0,0)&&g.slots()[5].banner_layers[0].pattern==17);
    loom[3].banner_layers[0].pattern=42;assert(g.container_snapshot(18,3,loom.data(),40)&&!g.can_take_loom_result());
    loom[2]={1520,1};loom[3].banner_layers[0].pattern=42;assert(g.container_snapshot(18,4,loom.data(),40)&&g.loom_option_count()==1&&g.container_property(18,0,0)&&g.can_take_loom_result());
    assert(g.request_click(3,0,0)&&g.slots()[2].item==1520&&g.slots()[2].count==1);
    std::puts("PASS registry-bound banner CRC and loom actual options/selection/output, pattern item preserved, result validation");
    // Unrelated observed-but-unhashable item must not lock every inventory
    // operation; same-item unknown merge remains deliberately prohibited.
    all={};all[9]={2,12};all[10]=scale_map;all[36]={3,1};
    assert(g.open_container(0,30,46)&&g.container_snapshot(0,30,all.data(),46));
    assert(g.request_click(9,0,2)&&g.slots()[36].item==2&&g.slots()[10].map_post_present);
    assert(g.request_click(36,0,1)&&g.slots()[9].item==3&&g.slots()[11].item==2);
    all={};all[9]=map;all[36]=scale_map;assert(g.container_snapshot(0,31,all.data(),46)&&!g.request_click(9,0,1));
    ItemStack damaged_drop{10,1,false};damaged_drop.component_flags=4;damaged_drop.damage=7;
    assert(g.server_player_inventory_slot(36,damaged_drop)&&g.server_held_slot(0)&&g.drop_selected()&&!g.slots()[36].count);
    // Enchanted equipment removal: only exact known non-binding enchantment
    // identities are allowed in ordinary survival.
    g.set_enchantment_name_query([](void*,uint32_t id,std::string& name){if(id==1){name="minecraft:protection";return true;}if(id==2){name="minecraft:binding_curse";return true;}return false;});
    ItemStack enchanted{10,1,false};enchanted.enchant_present=true;enchanted.enchantments={{1,2}};
    all={};all[5]=enchanted;assert(g.container_snapshot(0,32,all.data(),46)&&g.menu_slot_actionable(5)&&g.request_click(5,0,0)&&g.cursor().enchant_present);
    enchanted.enchantments={{2,1}};all[5]=enchanted;assert(g.container_snapshot(0,33,all.data(),46)&&!g.menu_slot_actionable(5)&&!g.request_click(5,0,0));
    // Actual merchant offer may include exact component-bearing output, and
    // an empty cost predicate accepts same-item hashable input patches.
    MerchantOffer enchanted_offer{};enchanted_offer.base_a={2,5};enchanted_offer.result={1420,1,false};enchanted_offer.result.stored_enchant_present=true;enchanted_offer.result.stored_enchantments={{1,2}};enchanted_offer.max_uses=10;
    work={};ItemStack named_cost{2,5,false};named_cost.extra_component_flags=1;named_cost.custom_name_length=1;named_cost.custom_name[0]='A';work[0]=named_cost;work[2]=enchanted_offer.result;
    assert(g.open_container(19,1,39,0,20)&&g.set_merchant_offers(19,{enchanted_offer},{})&&g.container_snapshot(19,1,work.data(),39));
    MerchantOfferView ev{};assert(g.merchant_offer(0,ev)&&ev.available&&ev.offer.result.hashable());
    assert(g.request_trade_offer(0)&&g.container_slot(19,2,2,enchanted_offer.result)&&g.can_take_trade_result()&&g.request_click(2,0,0)&&g.cursor().stored_enchant_present);
    assert(g.request_click(3,0,0)&&g.slots()[3].stored_enchant_hash_known);
    enchanted_offer.result.stored_enchantments={{99,1}};assert(g.set_merchant_offers(19,{enchanted_offer},{})&&g.merchant_offer(0,ev)&&!ev.available);
    std::puts("PASS unrelated unknown stack isolation, damaged drop, nonbinding armor removal, exact enchanted merchant output");
    // Material-stack repair preserves exact observed enchant/name and consumes
    // only the authoritative recipe's independently verified material count.
    g.set_anvil_repair_query([](void*,uint32_t base,uint32_t material)->uint32_t{return base==1070&&(material==0||material==1041)?250:0;});
    ItemStack repair_base{1070,1,false};repair_base.component_flags=4;repair_base.damage=150;repair_base.enchant_present=true;repair_base.enchantments={{1,2}};
    repair_base.extra_component_flags=1;repair_base.custom_name_length=1;repair_base.custom_name[0]='A';
    work={};work[0]=repair_base;work[1]={1041,5};work[2]=repair_base;work[2].component_flags=0;work[2].damage=0;work[2].extra_component_flags|=2;work[2].repair_cost=1;
    assert(g.open_container(20,1,39,0,9)&&g.container_snapshot(20,1,work.data(),39));g.server_experience_level(30);
    assert(g.container_property(20,0,3)&&g.can_take_anvil_result()&&g.request_click(2,0,0)&&g.slots()[1].count==2&&g.cursor().damage==0&&g.cursor().enchant_present);
    assert(receiver.events.back().anvil_material_used==3&&anvil_second_after(receiver.events.back()).count==2);
    // Book application: observed valid upgraded enchant only; no fabricated
    // enchantment combinations, no unauthorized loss/change of base patches.
    repair_base.damage=40;ItemStack book{1420,1,false};book.stored_enchant_present=true;book.stored_enchantments={{1,2}};
    work={};work[0]=repair_base;work[1]=book;work[2]=repair_base;work[2].enchantments={{1,3}};work[2].extra_component_flags|=2;work[2].repair_cost=1;
    assert(g.container_snapshot(20,2,work.data(),39));g.server_experience_level(30);assert(g.container_property(20,0,5)&&g.can_take_anvil_result());
    auto wrong=work[2];wrong.enchantments.push_back({2,1});assert(g.container_slot(20,3,2,wrong)&&!g.can_take_anvil_result());
    assert(g.container_slot(20,4,2,work[2])&&g.can_take_anvil_result()&&g.request_click(2,0,0)&&g.cursor().enchantments[0].level==3&&!g.slots()[1].count);
    // Combining two books uses actual stored enchantment component and keeps
    // unrelated known fields. Creative cost exception only actual ability.
    work={};work[0]=book;work[1]=book;work[2]=book;work[2].stored_enchantments={{1,3}};work[2].extra_component_flags=2;work[2].repair_cost=1;
    assert(g.container_snapshot(20,5,work.data(),39));g.server_experience_level(1);assert(g.container_property(20,0,50)&&!g.can_take_anvil_result());
    MovementTuning im{};im.abilities_known=true;im.creative=true;im.may_fly=true;assert(g.set_movement_tuning(im)&&g.can_take_anvil_result()&&g.request_click(2,0,0)&&g.cursor().stored_enchantments[0].level==3);assert(g.set_movement_tuning({}));
    std::puts("PASS anvil bounded multi-material, enchanted named repair and book merge, actual cost and wrong enchant rejection");













    assert(g.spawn({.5,1,.5}));
    assert(g.upsert_entity({501,7,{.5,.5,.5},0,0},true)&&g.server_vehicle(501)&&g.vehicle_id()==501);
    advance(g,w,forward,1);assert(g.player().riding&&near(g.player().position.z,.5));
    assert(g.move_entity(501,{0,0,2}));advance(g,w,forward,2);
    assert(g.player().riding&&near(g.player().position.z,2.5)&&near(g.player().position.y,1));
    assert(receiver.events.back().player.riding&&receiver.events.back().input.forward==1);
    assert(g.remove_entity(501)&&g.vehicle_id()==-1);advance(g,w,forward,2);assert(!g.player().riding&&g.player().position.z>2.5);
    // Exact first-controlling passenger gate. Flat known water allows bounded
    // rowing/turning prediction while authoritative entity position stays
    // untouched; server correction snaps and losing control stops packets.
    Gameplay boat;Receiver boat_receipts;boat.set_emitter(receive,&boat_receipts);
    bool loaded_water=true;WorldQuery water_world{&loaded_water,[](void* p,int32_t,int32_t y,int32_t){if(!*static_cast<bool*>(p))return BlockCell{};if(y==0)return BlockCell{1,true,true,true};if(y==1)return BlockCell{89,true,false,false,.8888889f};return BlockCell{0,true,false,false};}};
    assert(boat.spawn({.5,2.1,.5}));assert(boat.upsert_entity({601,92,{.5,1.8,.5},0,0},true)&&boat.server_vehicle(601,true));
    advance(boat,water_world,forward,20);assert(boat.vehicle_locally_controlled()&&boat.player().riding&&boat.player().position.z>3&&boat.entities()[0].position.z==.5&&boat.entities()[0].visual_position.z>3);
    size_t moves=std::count_if(boat_receipts.events.begin(),boat_receipts.events.end(),[](const auto& e){return e.kind==EventKind::vehicle_move;});assert(moves==20);
    for(auto& e:boat_receipts.events)if(e.kind==EventKind::vehicle_move)assert(e.value==601&&e.button==1&&e.mode==1&&!e.player.on_ground);
    Input steer{};steer.strafe=1;advance(boat,water_world,steer,8);assert(boat.entities()[0].visual_yaw>0);
    assert(boat.server_vehicle_correction(601,{.5,1.8,1.5},90,0)&&near(boat.entities()[0].position.z,1.5)&&near(boat.entities()[0].visual_position.z,1.5));
    advance(boat,water_world,forward,1);assert(boat.entities()[0].visual_position.x<.5);
    loaded_water=false;moves=std::count_if(boat_receipts.events.begin(),boat_receipts.events.end(),[](const auto& e){return e.kind==EventKind::vehicle_move;});advance(boat,water_world,forward,3);
    assert(std::count_if(boat_receipts.events.begin(),boat_receipts.events.end(),[](const auto& e){return e.kind==EventKind::vehicle_move;})==static_cast<long>(moves));
    loaded_water=true;assert(boat.server_vehicle(601,false)&&!boat.vehicle_locally_controlled());advance(boat,water_world,forward,4);
    assert(std::count_if(boat_receipts.events.begin(),boat_receipts.events.end(),[](const auto& e){return e.kind==EventKind::vehicle_move;})==static_cast<long>(moves));
    assert(boat.server_vehicle(-1)&&!boat.player().riding);
    std::puts("PASS controlled known-water boat steering/paddles, authority corrections, unknown terrain and passenger fail closed");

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
