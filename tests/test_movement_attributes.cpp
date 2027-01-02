#include "gameplay.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
namespace {struct World{bool wall=false,water=false,slow=false;size_t queries=0;};BlockCell cell(void*p,int32_t x,int32_t y,int32_t){auto&w=*static_cast<World*>(p);++w.queries;if(y<=0||(w.wall&&x==1&&y>=1&&y<=4)){BlockCell c{1,true,true,true};if(w.slow)c.motion_factor=.4f;return c;}BlockCell c{0,true,false,false};if(w.water&&y>=1&&y<=4)c.water_height=1;return c;}bool send(void*,const GameplayEvent&){return true;}bool near(double a,double b){return std::abs(a-b)<1e-5;}void step(Gameplay&g,WorldQuery&w,Input in,int count){for(int i=0;i<count;++i)assert(g.update(.05,in,w)==1);}}
int main(){World world;WorldQuery w{&world,cell,nullptr};Gameplay g;g.set_emitter(send,nullptr);Input f{};f.forward=1;MovementTuning t{};
 world.wall=true;assert(g.spawn({0,1,.5},-90,0)&&g.set_movement_tuning(t));step(g,w,f,15);assert(near(g.player().position.x,.7)&&near(g.eye_y(),2.62));
 t.scale_known=true;t.scale=2;assert(g.spawn({0,1,.5},-90,0)&&g.set_movement_tuning(t));step(g,w,f,15);assert(near(g.player().position.x,.4)&&near(g.eye_y(),4.24));auto hit=g.target(w);assert(hit.hit&&hit.block.x==1&&hit.block.y==4);
 Input crouch{};crouch.sneak=true;step(g,w,crouch,1);assert(g.player().crouching&&near(g.eye_y(),3.54));
 t.scale=.0625;assert(g.spawn({0,1,.5})&&g.set_movement_tuning(t)&&near(g.eye_y(),1+1.62*.0625));t.scale=16;world.wall=false;world.queries=0;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t)&&near(g.eye_y(),26.92));step(g,w,f,1);assert(std::isfinite(g.player().position.z)&&world.queries>1000&&world.queries<100000);t.scale=16.01;assert(!g.set_movement_tuning(t));
 t=MovementTuning{};t.known=16;t.step=10;assert(g.set_movement_tuning(t));t.step=10.1;assert(!g.set_movement_tuning(t));
 world.slow=true;t=MovementTuning{};assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));step(g,w,f,1);const double slow=g.player().velocity.z;
 t.movement_efficiency_known=true;t.movement_efficiency=1;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));step(g,w,f,1);assert(g.player().velocity.z>slow*2);world.slow=false;
 world.water=true;t=MovementTuning{};assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));step(g,w,f,1);double base=g.player().position.z;assert(g.player().in_water);
 t.water_movement_efficiency_known=true;t.water_movement_efficiency=1;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));step(g,w,f,1);assert(g.player().position.z>base*4.9);const double depth_velocity=g.player().velocity.z;
 t.dolphins_grace=true;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));step(g,w,f,1);assert(g.player().velocity.z>depth_velocity*1.7);
 std::puts("PASS observed scale collision/eye/sneak/target .0625..16, bounded extreme scans, step0..10, movement/water efficiency and Dolphin Grace modifiers");}
