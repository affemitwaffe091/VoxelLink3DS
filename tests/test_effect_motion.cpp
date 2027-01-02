#include "gameplay.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
namespace {struct World{bool wall=false,low_jump=false;};struct Sink{bool sprint=false;};BlockCell cell(void*p,int32_t x,int32_t y,int32_t){auto&w=*static_cast<World*>(p);if(y==0||(w.wall&&x==2&&y>0&&y<6)){BlockCell c{1,true,true,true};if(w.low_jump)c.jump_factor=.5f;return c;}return {0,true,false,false};}bool send(void*p,const GameplayEvent&e){if(e.kind==EventKind::movement)static_cast<Sink*>(p)->sprint=e.input.sprint;return true;}bool near(double a,double b){return std::abs(a-b)<1e-5;}}
int main(){World world;WorldQuery w{&world,cell,nullptr};Sink sink;Gameplay g;g.set_emitter(send,&sink);MovementTuning t{};Input j{};j.jump=true;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));assert(g.update(.05,j,w)==1&&near(g.player().position.y,1.42));
 t.jump_boost_level=2;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));assert(g.update(.05,j,w)==1&&near(g.player().position.y,1.62));world.low_jump=true;assert(g.spawn({0,1,0}));assert(g.update(.05,j,w)==1&&near(g.player().position.y,1.41));world.low_jump=false;
 t.jump_boost_level=12;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));assert(g.update(.05,j,w)==1&&near(g.player().position.y,2.62));t.jump_boost_level=33;assert(!g.set_movement_tuning(t));
 t=MovementTuning{};t.blindness=true;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));Input in{};in.forward=1;in.sprint=true;assert(g.update(.05,in,w)==1&&!sink.sprint);t.blindness=false;assert(g.set_movement_tuning(t)&&g.update(.05,in,w)==1&&sink.sprint);
 assert(g.spawn({0,1,0})&&g.server_player_motion({2,1.5,0}));assert(g.update(.05,{},w)==1&&near(g.player().position.x,2)&&near(g.player().position.y,2.5));
 world.wall=true;assert(g.server_teleport_motion(1,{0,1,0},{3,0,0},0,0,0));assert(g.update(.05,{},w)==1&&near(g.player().position.x,1.7)&&g.player().horizontal_collision);assert(!g.server_teleport_motion(2,{0,1,0},{4.1,0,0},0,0,0));
 std::puts("PASS exact observed jump boost added after block factor, blindness sprint restriction, actual multi-block impulse/teleport motion with full collision sweep");}
