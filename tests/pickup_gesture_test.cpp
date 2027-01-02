#include "pickup_gesture.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    InventoryView view;view.cursor_known=true;
    UiCell cell;cell.slot=9;cell.known=cell.actionable=true;cell.item={4,16,true};
    PickupGesture g;
    g.arm(view,cell,0,1,1,100,true,false);assert(g.slot==9);
    auto empty=cell;empty.item={};
    view.cursor=cell.item;
    assert(g.take(view,empty,0,1,1,590,false));assert(g.slot<0);
    view.cursor={};g.arm(view,cell,0,1,1,100,true,false);view.cursor=cell.item;
    assert(!g.take(view,empty,0,2,1,590,false));
    view.cursor={};g.arm(view,cell,0,1,1,100,true,false);view.cursor=cell.item;
    empty.predicted=true;assert(!g.take(view,empty,0,1,1,590,false));empty.predicted=false;
    view.cursor={};g.arm(view,cell,0,1,1,100,true,false);view.cursor=cell.item;
    assert(!g.take(view,empty,0,1,1,800,false));
    view.cursor={};view.remote_menu=true;view.storage_slots=5;cell.slot=0;
    g.arm(view,cell,2,1,1,100,true,false);assert(g.slot==0);
    view.cursor=cell.item;empty.slot=0;assert(g.take(view,empty,2,1,1,500,false));
    view.station=Workstation::grindstone;view.cursor={};g.arm(view,cell,2,1,1,100,true,false);assert(g.slot<0);
    puts("Pickup-all deliberate second tap, exact world/menu, timing and authoritative receipt PASS");
}
