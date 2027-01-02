#include "block_entity_visuals.hpp"
#include "vanilla_blockstate_names.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace mc;
#include "moving_piston_fixture.hpp"
using namespace piston_fixture;
int main(){MovingPistonVisual observed;MovingPistonPlan plan;
 auto stone=tag("minecraft:stone",{},false,5,.25f,true,false);assert(decode_moving_piston_visual(stone.data(),stone.size(),observed)&&observed.block_name=="minecraft:stone"&&observed.progress==.25f);assert(plan_moving_piston_visual(observed,resolve,nullptr,plan)&&plan.count==1&&plan.parts[0].offset[0]==-.75f);CanonicalBlockState779 canonical;assert(canonical_blockstate_779(plan.parts[0].state,canonical)&&canonical.name=="minecraft:stone");
 auto retract=tag("minecraft:sticky_piston",{{"extended","false"},{"facing","west"}},true,4,.75f,false,true);assert(decode_moving_piston_visual(retract.data(),retract.size(),observed));assert(plan_moving_piston_visual(observed,resolve,nullptr,plan)&&plan.count==2&&plan.parts[0].offset[0]==-.25f&&prop(plan.parts[0].state,"short")=="true"&&prop(plan.parts[0].state,"type")=="sticky"&&prop(plan.parts[1].state,"extended")=="true"&&plan.parts[1].offset[0]==0);
 auto head=tag("minecraft:piston_head",{{"facing","up"},{"short","false"},{"type","normal"}},true,1,.25f,true,true);assert(decode_moving_piston_visual(head.data(),head.size(),observed));assert(plan_moving_piston_visual(observed,resolve,nullptr,plan)&&plan.count==1&&plan.parts[0].offset[1]==-.75f&&prop(plan.parts[0].state,"short")=="true");
 auto duplicate=tag("minecraft:piston_head",{{"facing","up"},{"facing","down"}},true,1,.25f,true,true);assert(!decode_moving_piston_visual(duplicate.data(),duplicate.size(),observed)&&observed.block_name=="minecraft:piston_head");auto bad=tag("minecraft:stone",{},false,6,.25f,true,false);assert(!decode_moving_piston_visual(bad.data(),bad.size(),observed));bad=tag("minecraft:stone",{},false,1,NAN,true,false);assert(!decode_moving_piston_visual(bad.data(),bad.size(),observed));bad=tag("minecraft:piston",{{"facing","east"}},true,5,.5f,true,false);assert(decode_moving_piston_visual(bad.data(),bad.size(),observed)&&!plan_moving_piston_visual(observed,resolve,nullptr,plan));bad.pop_back();assert(!decode_moving_piston_visual(bad.data(),bad.size(),observed));
 puts("Actual moving piston NBT snapshot, exact canonical carried state, six-direction progress offsets, sticky retract head/base, malformed refusal PASS");}
