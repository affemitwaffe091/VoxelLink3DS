#include "gameplay_wire.hpp"
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdio>
using namespace mc;
namespace {
void be(Bytes&b,uint64_t v,int n){for(int i=n-1;i>=0;--i)b.push_back(uint8_t(v>>(i*8)));}
void fp(Bytes&b,float f){uint32_t v;std::memcpy(&v,&f,4);be(b,v,4);}
void dp(Bytes&b,double d){uint64_t v;std::memcpy(&v,&d,8);be(b,v,8);}
void raw_slot(Bytes&b,uint32_t item,uint32_t count){put_var(b,count);if(count){put_var(b,item);put_var(b,0);put_var(b,0);}}
struct Transport {uint32_t id=0;Bytes payload;};
bool emit(void*c,const GameplayEvent&e){auto&t=*static_cast<Transport*>(c);if(e.kind==EventKind::teleport_confirm)return true;return encode_gameplay779(e,t.id,t.payload);}
void plain(Bytes&b,const char*s){size_t n=std::strlen(s);b.push_back(8);be(b,n,2);b.insert(b.end(),s,s+n);}
}
int main(){
    GameplayEvent e{};uint32_t id=999;Bytes out{0xff};
    e.kind=EventKind::select_slot;e.value=7;assert(encode_gameplay779(e,id,out)&&id==54&&out==Bytes({0,7}));
    e.kind=EventKind::dig_start;e.sequence=3;e.hit={true,{-1,-64,2},Face::north,{-1,-63.5,2},5};
    assert(encode_gameplay779(e,id,out)&&id==41&&out.size()==11);
    assert(out==Bytes({0,0xff,0xff,0xff,0xc0,0,0,0x2f,0xc0,2,3}));
    e.kind=EventKind::dig_cancel;assert(encode_gameplay779(e,id,out)&&out[0]==2);
    e.kind=EventKind::dig_finish;assert(encode_gameplay779(e,id,out)&&out[0]==3);
    e.kind=EventKind::drop_selected;e.value=0;
    assert(encode_gameplay779(e,id,out)&&id==41&&out==Bytes({5,0,0,0,0,0,0,0,0,0,0}));
    e.value=1;assert(encode_gameplay779(e,id,out)&&out[0]==4);
    e.value=2;assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::use_block;e.value=0;assert(encode_gameplay779(e,id,out)&&id==66&&out.size()==25);
    e.kind=EventKind::attack_entity;e.value=300;assert(encode_gameplay779(e,id,out)&&id==1&&out==Bytes({0xac,2}));
    e={};e.kind=EventKind::use_item;e.value=0;e.sequence=7;e.player.yaw=20;e.player.pitch=5;
    assert(encode_gameplay779(e,id,out)&&id==67&&out==Bytes({0,7,0x41,0xa0,0,0,0x40,0xa0,0,0}));
    e.kind=EventKind::release_item;assert(encode_gameplay779(e,id,out)&&id==41&&out==Bytes({6,0,0,0,0,0,0,0,0,0,0}));
    e.kind=EventKind::interact_entity;e.value=300;e.button=0;e.mode=0;e.entity_offset={.125,.5,.25};
    assert(encode_gameplay779(e,id,out)&&id==26&&out==Bytes({0xac,2,0,0xf9,0x3f,0x9f,0xff,0x7f,0xfe,0}));
    e.entity_offset.x=5;assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::punch;assert(encode_gameplay779(e,id,out)&&id==46&&out.empty());
    e.kind=EventKind::swing;assert(!encode_gameplay779(e,id,out)&&id==46&&out.empty());
    e.kind=EventKind::chat;assert(!encode_gameplay779(e,id,out));
    Bytes chat;assert(encode_owner_local_chat779("fixture hello",123456789,42,chat));
    assert(chat==Bytes({13,'f','i','x','t','u','r','e',' ','h','e','l','l','o',0,0,0,0,7,0x5b,0xcd,0x15,0,0,0,0,0,0,0,42,0,0,0,0,0,1}));
    assert(!encode_owner_local_chat779("/command",123,42,chat)&&!encode_owner_local_chat779("",123,42,chat));
    assert(!encode_owner_local_chat779("a",0,42,chat)&&!encode_owner_local_chat779(std::string(257,'a'),123,42,chat));
    e.kind=EventKind::click_slot;e.container=0;e.state=4;e.slot=9;e.button=0;e.mode=0;e.slot_item={2,64,true};e.carried={};
    assert(encode_gameplay779(e,id,out)&&id==18);
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,0,1,2,64,0,0}));
    e.carried={3,1,true};assert(encode_gameplay779(e,id,out)&&id==18);
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,1,3,1,0,0,1,2,64,0,0}));
    e.carried={2,1,true};assert(!encode_gameplay779(e,id,out));
    e.stack_limit=64;assert(!encode_gameplay779(e,id,out)); // full slot
    e.slot_item.count=63;e.carried.count=2;assert(encode_gameplay779(e,id,out));
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,1,2,64,0,0,1,2,1,0,0}));
    e.slot_item.count=62;assert(encode_gameplay779(e,id,out));
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,1,2,64,0,0,0}));
    e.carried.count=65;assert(!encode_gameplay779(e,id,out));
    e.stack_limit=0;
    e.button=1;e.slot_item={2,5,true};e.carried={};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,4,0,9,1,0,1,0,9,1,2,2,0,0,1,2,3,0,0}));
    e.slot_item={};e.carried={2,3,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,4,0,9,1,0,1,0,9,1,2,1,0,0,1,2,2,0,0}));
    e.slot_item={2,2,true};e.carried={2,1,true};e.stack_limit=3;
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,4,0,9,1,0,1,0,9,1,2,3,0,0,0}));
    e.stack_limit=0;assert(!encode_gameplay779(e,id,out));
    e.button=0;
    e.carried={3,1,false};assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::close_container;e.container=128;assert(encode_gameplay779(e,id,out)&&id==19&&out==Bytes({0x80,1}));
    e={};e.kind=EventKind::click_slot;e.container=0;e.state=9;e.slot=0;e.craft_input_slot=1;e.craft_input={9,1,true};e.slot_item={10,4,true};
    assert(!encode_gameplay779(e,id,out));
    e.craft_rule_verified=true;assert(encode_gameplay779(e,id,out)&&id==18);
    assert(out==Bytes({0,9,0,0,0,0,2,0,0,0,0,1,0,1,10,4,0,0}));
    e.craft_input.count=2;assert(!encode_gameplay779(e,id,out));
    e.craft_input_mask=15;e.craft_grid.fill({10,1,true});e.slot_item={12,1,true};
    assert(encode_gameplay779(e,id,out)&&out==Bytes({0,9,0,0,0,0,5,0,0,0,0,1,0,0,2,0,0,3,0,0,4,0,1,12,1,0,0}));
    e.craft_grid[2].count=2;assert(!encode_gameplay779(e,id,out));
    Gameplay gp;GameplayWire779 wire;gp.spawn({.5,1,.5});
    using W=GameplayWireResult;
    Bytes b;put_var(b,9);b.insert(b.end(),16,0);put_var(b,7);
    dp(b,1);dp(b,2);dp(b,3);b.push_back(0);b.push_back(4);b.push_back(64);b.push_back(0);put_var(b,0);
    assert(wire.apply(1,b,gp)==W::handled&&gp.entities().size()==1&&gp.entities()[0].yaw==90);
    b.clear();put_var(b,9);put_var(b,1);be(b,4096,2);be(b,0xffff,2);be(b,8192,2);
    assert(wire.apply(55,b,gp)==W::handled&&gp.entities()[0].position.x==2&&gp.entities()[0].position.z==5);
    b.push_back(0);assert(wire.apply(55,b,gp)==W::malformed&&gp.entities()[0].position.x==2);
    b.clear();put_var(b,9);put_var(b,4);b.push_back(1);put_var(b,2);be(b,2048,2);be(b,0,2);be(b,0,2);put_var(b,3);be(b,2048,2);be(b,0,2);be(b,0,2);b.push_back(128);b.push_back(0);
    assert(wire.apply(56,b,gp)==W::handled&&gp.entities()[0].position.x==3&&gp.entities()[0].yaw==180);
    b={9,4,2};assert(wire.apply(128,b,gp)==W::handled&&gp.pickup_notice().known&&gp.pickup_notice().amount==2);
    assert(gp.entities().size()==1); // partial pickup notification does not prove removal
    b={9,4,0};assert(wire.apply(128,b,gp)==W::malformed&&gp.pickup_notice().amount==2);
    b={1,9};assert(wire.apply(79,b,gp)==W::handled&&gp.entities().empty());
    // Exact neutral public STREAM_CODEC fixtures from installed 26.4.1.
    assert(gp.upsert_entity({300,74,{0,0,0},0,0}));
    auto hex=[](const char* s){Bytes b;while(*s){auto v=[](char c){return c<='9'?c-'0':c-'a'+10;};b.push_back(uint8_t(v(s[0])*16+v(s[1])));s+=2;}return b;};
    b=hex("ac02f93fbffebffe");assert(wire.apply(104,b,gp)==W::handled&&gp.entities()[0].velocity_known);
    Vec3 motion=gp.entities()[0].velocity;
    assert(std::abs(motion.x-.125)<.0001&&std::abs(motion.y+.25)<.0001&&std::abs(motion.z-.5)<.0001);
    assert(wire.apply(2,b,gp)==W::handled&&std::abs(gp.entities()[0].velocity.x-.25)<.0002);
    b=hex("ac02fc7f00017ffd04");assert(wire.apply(104,b,gp)==W::handled);
    motion=gp.entities()[0].velocity;assert(std::abs(motion.x+4)<.002&&std::abs(motion.y-8)<.002&&std::abs(motion.z+16)<.002);
    b.pop_back();assert(wire.apply(104,b,gp)==W::malformed&&gp.entities()[0].velocity.z==motion.z);
    b={0xac,2,0};assert(wire.apply(104,b,gp)==W::handled&&gp.entities()[0].velocity.z==0);
    b=hex("ac02003ff40000000000004004000000000000c00e00000000000041a0000040a000004234000001");
    assert(wire.apply(36,b,gp)==W::handled&&gp.entities()[0].position.x==1.25&&gp.entities()[0].position.z==-3.75&&gp.entities()[0].head_yaw==45&&gp.entities()[0].on_ground);
    b=hex("ac0201023ff40000000000004004000000000000c00e000000000000003ff80000000000004006000000000000c00c000000000000020041a0000040a000004234000000");
    assert(wire.apply(36,b,gp)==W::handled&&gp.entities()[0].position.x==1.5&&gp.entities()[0].position.z==-3.5&&!gp.entities()[0].on_ground);
    b.pop_back();assert(wire.apply(36,b,gp)==W::malformed&&gp.entities()[0].position.x==1.5);
    assert(gp.remove_entity(300));
    b={8};assert(wire.apply(108,b,gp)==W::handled&&gp.selected_slot()==8);
    b.clear();put_var(b,2);raw_slot(b,4,3);
    assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory_slot_known(38)&&gp.player_inventory()[38].count==3);
    assert(!gp.player_inventory_known()&&!gp.player_inventory_slot_known(37));
    b.clear();put_var(b,36);raw_slot(b,6,1);
    assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory_slot_known(8)&&gp.player_inventory()[8].item==6);
    b={41,0};assert(wire.apply(111,b,gp)==W::unsupported);
    b.clear();fp(b,18.5f);put_var(b,15);fp(b,1.25f);assert(wire.apply(107,b,gp)==W::handled&&wire.vitals().known&&wire.vitals().health==18.5f);
    assert(wire.apply(106,{0x3e,0x80,0,0,7,123},gp)==W::handled&&wire.vitals().experience_known&&wire.vitals().experience_level==7&&wire.vitals().experience_total==123&&wire.vitals().experience_progress==.25f);
    assert(wire.apply(106,{0x3e,0x80,0,0,7},gp)==W::malformed&&wire.vitals().experience_total==123);
    assert(wire.apply(107,b,gp)==W::handled&&wire.vitals().experience_known);
    b.clear();plain(b,"hello");b.push_back(0);assert(wire.apply(125,b,gp)==W::handled&&gp.chat_history().back()=="hello");
    b.clear();put_var(b,0);put_var(b,4);put_var(b,46);
    for(int i=0;i<46;++i)raw_slot(b,i==9?2:0,i==9?64:0);
    raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.container_id()==0&&gp.slots()[9].count==64);
    Transport tx;gp.set_emitter(emit,&tx);
    BlockHit dig{true,{0,1,1},Face::north,{.5,1.5,1},1};
    assert(gp.dig(EventKind::dig_start,dig)&&gp.pending_block_actions()==1);
    assert(wire.apply(5,{2},gp)==W::ignored&&gp.pending_block_actions()==1);
    assert(wire.apply(5,{1,0},gp)==W::malformed);
    assert(wire.apply(5,{1},gp)==W::handled&&gp.pending_block_actions()==0);
    assert(gp.request_click(9,0,0)&&tx.id==18&&tx.payload==Bytes({0,4,0,9,0,0,1,0,9,0,1,2,64,0,0}));
    assert(gp.slots()[9].count==0&&gp.cursor().count==64&&gp.slot_predicted(9)&&gp.cursor_predicted());
    b.clear();put_var(b,0);put_var(b,5);be(b,9,2);raw_slot(b,0,0);
    assert(wire.apply(21,b,gp)==W::handled&&!gp.slot_predicted(9));
    b.clear();raw_slot(b,2,64);assert(wire.apply(99,b,gp)==W::handled&&gp.cursor().count==64&&!gp.cursor_predicted());
    assert(gp.request_click(10,0,0)&&tx.id==18);

    // New unsupported component invalidates an existing authoritative window rather than mutating its state.
    b.clear();put_var(b,0);put_var(b,6);be(b,9,2);put_var(b,1);put_var(b,2);put_var(b,1);put_var(b,0);
    assert(wire.apply(21,b,gp)==W::unsupported&&gp.container_state()==5&&gp.slots()[9].count==0);
    b.clear();put_var(b,4);put_var(b,2);plain(b,"Chest");assert(wire.apply(61,b,gp)==W::handled&&wire.container_title()=="Chest");
    b={4,0,2,0,0,0};assert(wire.apply(19,b,gp)==W::handled&&gp.container_id()==4&&gp.slot_count()==2);
    b.clear();put_var(b,0);put_var(b,7);put_var(b,46);
    for(int i=0;i<46;++i)raw_slot(b,i==36?3:0,i==36?5:0);
    raw_slot(b,0,0);
    assert(wire.apply(19,b,gp)==W::handled&&gp.container_id()==4&&gp.slot_count()==2);
    assert(gp.player_inventory_known()&&gp.player_inventory()[36].count==5);
    b.clear();put_var(b,0);put_var(b,8);be(b,36,2);raw_slot(b,3,7);
    assert(wire.apply(21,b,gp)==W::handled&&gp.player_inventory()[36].count==7);
    assert(gp.container_id()==4);
    b={4};assert(wire.apply(18,b,gp)==W::handled&&gp.container_id()==-1);
    assert(gp.player_inventory_known()&&!gp.request_click(36,0,0));
    b.clear();put_var(b,0);raw_slot(b,5,8);
    assert(wire.apply(111,b,gp)==W::handled&&gp.player_inventory()[36].item==5);
    assert(gp.player_inventory_known()&&gp.container_id()==-1);
    // Exact 779 generic_9x1 with storage/player slot count matched. Slot 0
    // is ordinary storage, not crafting; output correction invalidates stale projection.
    b.clear();put_var(b,5);put_var(b,0);plain(b,"Chest");assert(wire.apply(61,b,gp)==W::handled);
    b.clear();put_var(b,5);put_var(b,1);put_var(b,45);
    for(int i=0;i<45;++i)raw_slot(b,i==0?2:0,i==0?3:0);
    raw_slot(b,0,0);assert(wire.apply(19,b,gp)==W::handled&&gp.ordinary_container());
    assert(gp.request_click(0,0,0)&&tx.payload==Bytes({5,1,0,0,0,0,1,0,0,0,1,2,3,0,0}));
    assert(gp.request_click(36,1,0)&&gp.slot_predicted(36)&&gp.cursor().count==2);
    b.clear();put_var(b,5);put_var(b,2);be(b,36,2);raw_slot(b,2,2);
    assert(wire.apply(21,b,gp)==W::handled&&!gp.container_known()&&!gp.request_click(35,0,0));
    assert(gp.player_inventory()[36].count==2&&gp.player_inventory_slot_known(36));
    // Same connection transition resets world-specific readiness/menus,
    // independent exact inventory cache, and retained transport/sequence.
    assert(gp.spawn({.5,1,.5},30,10));assert(gp.upsert_entity({12,74,{1,2,3},0,0}));assert(!gp.reset_dimension(4)&&gp.ready());
    assert(!wire.reset_dimension(4)&&wire.vitals().known);
    assert(gp.reset_dimension(3)&&wire.reset_dimension(3));
    assert(!gp.ready()&&gp.entities().empty()&&gp.container_id()==-1&&!gp.pickup_notice().known&&gp.pending_block_actions()==0);
    assert(!wire.vitals().known&&gp.player_inventory_slot_known(36)&&gp.player_inventory()[36].count==2);
    assert(!gp.request_click(36,0,0)&&!gp.dig(EventKind::dig_start,dig));
    assert(gp.server_teleport_motion(50,{.5,1,.5},{},15,-5,24)&&gp.ready()&&gp.player().yaw==45&&gp.player().pitch==5);assert(gp.dig(EventKind::dig_start,dig)&&gp.pending_block_actions()==1);
    assert(gp.reset_dimension(0)&&!gp.player_inventory_slot_known(36)&&!gp.ready());
    assert(gp.spawn({.5,1,.5}));assert(!gp.request_respawn());
    b.clear();fp(b,0);put_var(b,15);fp(b,0);assert(wire.apply(107,b,gp)==W::handled&&gp.dead());
    assert(gp.update(.05,{},WorldQuery{})==0&&!gp.punch()&&!gp.select_slot(1));
    assert(gp.request_respawn()&&tx.id==12&&tx.payload==Bytes({0})&&!gp.request_respawn());
    assert(gp.reset_dimension(3)&&!gp.dead()&&!gp.ready()&&!gp.request_respawn());
    std::puts("PASS 779 explicit dig/use/held/attack/punch/limited pickup bytes; entity/step/removal/health/held/chat/container packet state and invalidation");
}
