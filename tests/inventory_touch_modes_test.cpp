#include "inventory_touch_modes.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    InventoryTouchModes mode;mode.sync(true,1,1,0);assert(mode.allow_pickup_all());
    mode.toggle_quick();assert(mode.quick()&&mode.click_mode()==1&&mode.button(false)==0&&!mode.allow_pickup_all());
    mode.cycle_one_spread(false);assert(mode.split()&&mode.button(false)==1&&mode.button(true)==0);
    mode.cycle_one_spread(false);assert(mode.allow_pickup_all());
    mode.cycle_one_spread(true);mode.cycle_one_spread(true);assert(mode.spread()&&!mode.allow_pickup_all());
    mode.sync(true,1,1,2);assert(mode.allow_pickup_all());
    mode.toggle_quick();mode.sync(true,1,2,2);assert(mode.allow_pickup_all());
    mode.toggle_quick();mode.sync(false,1,2,2);assert(mode.allow_pickup_all());
    puts("Explicit touch click/shift/split/spread modes, output safe button, reset on world/window/modal PASS");
}
