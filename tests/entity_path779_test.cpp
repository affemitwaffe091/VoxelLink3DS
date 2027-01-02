#include "gameplay_wire.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
static void shortbe(Bytes& b,int n){b.push_back(uint8_t(uint16_t(n)>>8));b.push_back(uint8_t(n));}
static Bytes delta(uint8_t id,int x,int y,int z){Bytes b{id,0};shortbe(b,x);shortbe(b,y);shortbe(b,z);return b;}
static BlockCell block(void*,int32_t,int32_t y,int32_t){return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}
int main(){
    Gameplay g;GameplayWire779 wire;using W=GameplayWireResult;
    assert(g.spawn({.5,1,.5}));WorldQuery world{nullptr,block};
    assert(g.upsert_entity({1,7,{-.5/4096.,1.00013,2.00013},0,0}));
    // Independent installed official VecDeltaCodec neutral witness.
    assert(wire.apply(55,delta(1,1,0,-1),g)==W::handled);
    auto e=g.entities()[0];assert(e.position.x==1./4096&&e.position.y==1.00013&&e.position.z==2);
    assert(wire.apply(55,delta(1,-1,1,0),g)==W::handled);
    e=g.entities()[0];assert(e.position.x==0&&e.position.y==1.00048828125&&e.position.z==2);
    assert(g.upsert_entity({2,7,{0,1,0},0,0},true));
    Bytes path{2,4,1,2};shortbe(path,4096);shortbe(path,0);shortbe(path,0);
    path.push_back(4);shortbe(path,4096);shortbe(path,0);shortbe(path,0);
    assert(wire.apply(55,path,g)==W::handled&&g.entities()[1].position.x==2&&g.entities()[1].visual_position.x==0);
    g.update(.05,{},world);assert(std::abs(g.entities()[1].visual_position.x-.5)<1e-8);
    assert(wire.apply(86,{2,64},g)==W::handled&&g.entities()[1].head_yaw==90);
    g.update(.05,{},world);assert(std::abs(g.entities()[1].visual_position.x-1)<1e-8);
    // rotation-only packet must not discard the authoritative timed path.
    assert(wire.apply(58,{2,1,128,0},g)==W::handled);
    g.update(.10,{},world);assert(g.entities()[1].visual_position.x==2&&g.entities()[1].position.x==2);
    auto end=g.entities()[1];end.position={4,1,0};assert(g.server_entity_path(end,{{{3,1,0},0},{{4,1,0},2}},false));
    g.update(.025,{},world);assert(g.entities()[1].visual_position.x==2&&g.entities()[1].position.x==4);
    g.update(.025,{},world);assert(g.entities()[1].visual_position.x==3);
    end.position={5,1,0};assert(!g.server_entity_path(end,{{{40000000,1,0},1},{{5,1,0},2}},true)&&g.entities()[1].position.x==4);
    assert(wire.apply(139,{2,0x3f,0xe0,0,0,0,0,0,0},g)==W::handled&&wire.survival(2)->projectile_power==.5);
    assert(wire.apply(44,{2,0x42,0x34,0,0},g)==W::handled&&wire.survival(2)->hurt_yaw==45);
    assert(wire.apply(3,{2,0},g)==W::handled&&wire.survival(2)->visual_event_revision==2);
    assert(wire.apply(139,{2,0x7f,0xf0,0,0,0,0,0,0},g)==W::malformed&&wire.survival(2)->projectile_power==.5);
    assert(wire.apply(79,{1,2},g)==W::handled&&!wire.survival(2));g.update(.1,{},world);assert(g.entities().size()==1);
    puts("PASS exact relative quantized axis semantics, stepped visual intermediate path and lifecycle");
}
