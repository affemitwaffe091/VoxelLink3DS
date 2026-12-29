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
bool emit(void*c,const GameplayEvent&e){auto&t=*static_cast<Transport*>(c);return encode_gameplay779(e,t.id,t.payload);}
void plain(Bytes&b,const char*s){size_t n=std::strlen(s);b.push_back(8);be(b,n,2);b.insert(b.end(),s,s+n);}
}
int main(){
    GameplayEvent e{};uint32_t id=999;Bytes out{0xff};
    e.kind=EventKind::select_slot;e.value=7;assert(encode_gameplay779(e,id,out)&&id==54&&out==Bytes({0,7}));
    e.kind=EventKind::dig_start;e.sequence=3;e.hit={true,{-1,-64,2},Face::north,{-1,-63.5,2},5};
    assert(encode_gameplay779(e,id,out)&&id==41&&out.size()==11);
    assert(out==Bytes({0,0xff,0xff,0xff,0xc0,0,0,0x2f,0xc0,2,3}));
    e.kind=EventKind::use_block;e.value=0;assert(encode_gameplay779(e,id,out)&&id==66&&out.size()==25);
    e.kind=EventKind::attack_entity;e.value=300;assert(encode_gameplay779(e,id,out)&&id==1&&out==Bytes({0xac,2}));
    e.kind=EventKind::punch;assert(encode_gameplay779(e,id,out)&&id==46&&out.empty());
    e.kind=EventKind::swing;assert(!encode_gameplay779(e,id,out)&&id==46&&out.empty());
    e.kind=EventKind::chat;assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::click_slot;e.container=0;e.state=4;e.slot=9;e.button=0;e.mode=0;e.slot_item={2,64,true};e.carried={};
    assert(encode_gameplay779(e,id,out)&&id==18);
    assert(out==Bytes({0,4,0,9,0,0,1,0,9,0,1,2,64,0,0}));
    e.carried={3,1,true};assert(!encode_gameplay779(e,id,out));
    e.kind=EventKind::close_container;e.container=128;assert(encode_gameplay779(e,id,out)&&id==19&&out==Bytes({0x80,1}));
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
    b={1,9};assert(wire.apply(79,b,gp)==W::handled&&gp.entities().empty());
    b={8};assert(wire.apply(108,b,gp)==W::handled&&gp.selected_slot()==8);
    b.clear();fp(b,18.5f);put_var(b,15);fp(b,1.25f);assert(wire.apply(107,b,gp)==W::handled&&wire.vitals().known&&wire.vitals().health==18.5f);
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
    assert(gp.slots()[9].count==64&&!gp.request_click(10,0,0));
    b.clear();put_var(b,0);put_var(b,5);be(b,9,2);raw_slot(b,0,0);
    assert(wire.apply(21,b,gp)==W::handled&&!gp.request_click(10,0,0));
    b.clear();raw_slot(b,2,64);assert(wire.apply(99,b,gp)==W::handled&&gp.cursor().count==64);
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
    std::puts("PASS 779 explicit dig/use/held/attack/punch/limited pickup bytes; entity/step/removal/health/held/chat/container packet state and invalidation");
}
