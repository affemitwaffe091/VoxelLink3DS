#include "gameplay_controls.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace mc;
struct Fixture { bool wall=true; std::vector<EventKind> events; };
BlockCell block(void* ctx,int32_t,int32_t y,int32_t z){
    if(y==0||(static_cast<Fixture*>(ctx)->wall&&z==3&&y>=1&&y<4))return {1,true,true,true};
    return {0,true,false,false};
}
bool emit(void* ctx,const GameplayEvent&e){static_cast<Fixture*>(ctx)->events.push_back(e.kind);return true;}
int main(){
    Fixture f;WorldQuery w{&f,block};Gameplay g;GameplayControls c;ControlFrame in;
    g.set_emitter(emit,&f);g.spawn({.5,1,.5});
    c.update(g,w,0,in);in.mine_held=true;
    assert(c.update(g,w,.05,in).mining&&f.events.back()==EventKind::dig_start);
    size_t before=f.events.size();for(int i=0;i<20;++i)c.update(g,w,0,in);
    assert(f.events.size()==before); // no automatic finish
    in.finish_pressed=true;assert(!c.update(g,w,0,in).mining&&f.events.back()==EventKind::dig_finish);
    in.finish_pressed=false;assert(!c.update(g,w,0,in).mining);
    in.mine_held=false;c.update(g,w,0,in);in.mine_held=true;assert(c.update(g,w,0,in).mining);
    in.mine_held=false;assert(!c.update(g,w,0,in).mining&&f.events.back()==EventKind::dig_cancel);
    in.use_pressed=true;c.update(g,w,0,in);assert(f.events.back()==EventKind::use_block);
    in.use_pressed=false;in.touch_pressed=true;in.touch_x=100;in.touch_y=200;c.update(g,w,0,in);
    assert(g.selected_slot()==2&&f.events.back()==EventKind::select_slot);
    in.touch_pressed=false;in.inventory_toggle=true;in.move.forward=1;auto p=g.player().position;
    assert(c.update(g,w,.05,in).inventory&&g.player().position.z==p.z);
    assert(GameplayControls::inventory_slot(7,30)==9&&GameplayControls::inventory_slot(312,165)==44&&GameplayControls::inventory_slot(313,165)==-1);
    ItemStack slots[46]{};slots[9]={1,1,true};g.open_container(0,0,46);g.container_snapshot(0,0,slots,46);
    in.inventory_toggle=false;in.touch_pressed=true;in.touch_x=7;in.touch_y=30;assert(!c.update(g,w,0,in).action_failed&&f.events.back()==EventKind::click_slot);
    assert(g.slots()[9].count==1);
    ItemStack chest[90]{};assert(g.open_container(5,2,90)&&g.container_snapshot(5,2,chest,90));
    ControlFrame page{};page.touch_pressed=true;page.touch_x=300;page.touch_y=190;
    c.update(g,w,0,page);assert(c.container_page()==1);
    c.update(g,w,0,page);assert(c.container_page()==2);
    c.update(g,w,0,page);assert(c.container_page()==2);
    page.touch_x=10;c.update(g,w,0,page);assert(c.container_page()==1);
    assert(g.open_container(6,0,9));page.touch_pressed=false;c.update(g,w,0,page);assert(c.container_page()==0);
    g.reset();assert(!c.update(g,w,0,in).inventory);
    std::puts("PASS explicit mining/cancel/finish, user use, hotbar, inventory touch, no speculative changes");
}
