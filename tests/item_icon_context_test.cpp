#include "item_icon_context.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
int main(){
 WorldMetadata779 w;AtmosphereFrame a;PlayerState local;local.position={.5,64,.5};local.yaw=0;
 w.spawn_known=true;w.spawn_dimension="minecraft:overworld";w.spawn_z=10;
 w.last_death_known=true;w.last_death_dimension="minecraft:the_nether";w.last_death_x=-10;
 a.overworld=a.clock_known=true;a.phase=.75;
 auto c=observed_item_icon_context(w,a,"minecraft:overworld",local,true);assert(c.clock_known&&c.clock==.75&&c.spawn_known&&c.spawn==0&&!c.recovery_known);
 local.yaw=90;c=observed_item_icon_context(w,a,"minecraft:overworld",local,true);assert(c.spawn_known&&std::abs(c.spawn-.75)<1e-8);
 local.yaw=0;c=observed_item_icon_context(w,a,"minecraft:the_nether",local,true);assert(!c.clock_known&&!c.spawn_known&&c.recovery_known&&std::abs(c.recovery-.25)<1e-8);
 c=observed_item_icon_context(w,a,"minecraft:the_nether",local,false);assert(!c.clock_known&&!c.spawn_known&&!c.recovery_known);
 w.spawn_z=0;c=observed_item_icon_context(w,a,"minecraft:overworld",local,true);assert(!c.spawn_known);
 puts("Observed item context: actual phase, same-dimension bearings, rotation, absent/unready refusal PASS");
}
