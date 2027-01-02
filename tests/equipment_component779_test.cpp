#include "gameplay_wire.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace mc;
int main(){
    Gameplay g;GameplayWire779 wire;using W=GameplayWireResult;
    assert(g.upsert_entity({2,74,{1,2,3},0,0}));
    // One exact damage component patch on the mainhand item.
    assert(wire.apply(105,{2,0,1,5,1,0,3,7},g)==W::handled);
    auto meta=wire.survival(2);assert(meta&&meta->equipment_known==1&&meta->equipment[0].item==5&&meta->equipment[0].damage==7&&meta->equipment[0].only_damage_patch());
    // Unknown removal is observable but cannot be represented exactly.
    assert(wire.apply(105,{2,0,1,5,0,1,100},g)==W::handled&&meta->equipment_known==0&&meta->equipment[0].unknown_removed);
    assert(wire.apply(105,{2,0,1,5,1,0,3,7},g)==W::handled&&meta->equipment_known==1);
    // Unknown addition length cannot be guessed and invalidates prior metadata.
    assert(wire.apply(105,{2,0,1,5,1,0,100},g)==W::unsupported&&meta->equipment_known==0);
    wire.set_local_entity_id(1);
    assert(!wire.default_mining_modifiers_known(true));
    assert(wire.apply(66,{0,0x3d,0x4c,0xcc,0xcd,0x3d,0xcc,0xcc,0xcd},g)==W::handled);
    assert(wire.default_mining_modifiers_known(true)&&!wire.default_mining_modifiers_known(false));
    Bytes attrs{1,2,7};auto d=[&](double v){uint64_t w;std::memcpy(&w,&v,8);for(int i=7;i>=0;--i)attrs.push_back(uint8_t(w>>(8*i)));};
    d(1);attrs.push_back(0);attrs.push_back(24);d(0);attrs.push_back(0);
    assert(wire.apply(135,attrs,g)==W::handled&&wire.default_mining_modifiers_known(true)&&!wire.default_mining_modifiers_known(false));
    assert(wire.apply(136,{1,0,0,40,0},g)==W::handled&&!wire.default_mining_modifiers_known(true));
    assert(wire.apply(80,{1,0},g)==W::handled&&wire.default_mining_modifiers_known(true));
    Bytes modified{1,1,7};uint64_t bits;double speed=2.;std::memcpy(&bits,&speed,8);for(int i=7;i>=0;--i)modified.push_back(uint8_t(bits>>(8*i)));modified.push_back(0);
    assert(wire.apply(135,modified,g)==W::handled&&!wire.default_mining_modifiers_known(true));
    puts("PASS component-bearing equipment observation, unknown patch invalidation");
}
