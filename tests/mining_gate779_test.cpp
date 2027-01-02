#include "gameplay_controls.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
struct Fixture{std::vector<EventKind> sent;};
static BlockCell block(void*,int32_t,int32_t y,int32_t z){return y==0||(z==3&&y>=1&&y<4)?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}
static bool emit(void* c,const GameplayEvent& e){static_cast<Fixture*>(c)->sent.push_back(e.kind);return true;}
int main(){
    using B=MiningTimingBlocker;Gameplay g;GameplayControls c;Fixture f;WorldQuery w{nullptr,block};ControlFrame in;
    assert(g.spawn({.5,1,.5}));g.set_emitter(emit,&f);c.update(g,w,.05,in);
    assert(g.player().on_ground&&g.target(w).hit);
    // Exact issue seen in owner-only actual 3x3 menu handoff: direct close
    // and server close must release the controller's remote inventory latch.
    assert(g.open_container(5,0,45));c.update(g,w,0,in);assert(c.inventory()&&c.inspect_mining(g,g.target(w)).blocker==B::inventory_open);
    assert(g.request_close_container());c.update(g,w,0,in);assert(!c.inventory());
    assert(g.open_container(6,0,45));c.update(g,w,0,in);assert(c.inventory());
    assert(g.server_close_container(6));c.update(g,w,0,in);assert(!c.inventory());
    assert(c.inspect_mining(g,g.target(w)).blocker==B::unknown_slot);
    assert(g.server_player_inventory_slot(36,{2,1,true}));
    assert(c.inspect_mining(g,g.target(w)).blocker==B::no_rule);
    auto tool=[](void*,uint32_t s,const ItemStack& i)->uint32_t{return s==1&&i.item==2?3:0;};
    c.set_tool_mining(tool,nullptr,true,false);assert(c.inspect_mining(g,g.target(w)).blocker==B::unverified_context);
    c.set_tool_mining(tool,nullptr,true,true);assert(c.inspect_mining(g,g.target(w)).ticks==3);
    in.mine_held=true;auto result=c.update(g,w,.05,in);assert(result.mining&&result.mining_timing.ticks==3);
    assert(c.update(g,w,.05,in).mining);assert(g.server_player_inventory_slot(37,{3,1,true}));assert(g.server_held_slot(1));
    result=c.update(g,w,.05,in);assert(!result.mining&&f.sent.back()==EventKind::dig_cancel);
    // No implicit new start while the same physical hold continues.
    size_t before=f.sent.size();c.update(g,w,0,in);assert(f.sent.size()==before);
    in.mine_held=false;c.update(g,w,0,in);assert(g.server_held_slot(0));in.mine_held=true;
    assert(c.update(g,w,.05,in).mining);assert(c.update(g,w,.05,in).mining);assert(c.update(g,w,.05,in).mining);
    assert(!c.update(g,w,.05,in).mining&&f.sent.back()==EventKind::dig_finish);
    in={};in.use_item_pressed=true;assert(!c.update(g,w,0,in).action_failed&&g.item_use_pending());
    assert(g.server_item_use_complete());in={};in.release_item_pressed=true;before=f.sent.size();
    assert(!c.update(g,w,0,in).action_failed&&f.sent.size()==before);
    puts("PASS authoritative menu close, exact held timing gate diagnostics, tool swap cancellation and post-consume release");
}
