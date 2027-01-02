#include "gameplay.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
namespace {struct Sink{unsigned wake=0,chat=0,movement=0;Input input{};bool rejected=false;};bool send(void*p,const GameplayEvent&e){auto&s=*static_cast<Sink*>(p);if(s.rejected)return false;if(e.kind==EventKind::wake)++s.wake;if(e.kind==EventKind::chat)++s.chat;if(e.kind==EventKind::movement){++s.movement;s.input=e.input;}return true;}BlockCell cell(void*,int32_t,int32_t y,int32_t){return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}}
int main(){Gameplay g;Sink sink;g.set_emitter(send,&sink);WorldQuery w{nullptr,cell,nullptr};assert(g.spawn({0,1,0})&&!g.sleeping()&&!g.request_wake());MovementTuning t{};t.sleeping_known=t.sleeping=true;t.scale_known=true;t.scale=2;assert(g.set_movement_tuning(t)&&g.sleeping()&&std::abs(g.eye_y()-1.2)<1e-8);
 Input in{};in.forward=1;in.jump=in.sprint=in.sneak=true;assert(g.update(.05,in,w)==1&&sink.movement==1&&sink.input.forward==0&&!sink.input.jump&&!sink.input.sprint&&!sink.input.sneak&&g.player().position.z==0&&g.player().velocity.y==0);
 assert(!g.select_slot(1)&&!g.punch()&&!g.target(w).hit);assert(g.send_chat("Sleeping")&&sink.chat==1);
 sink.rejected=true;assert(!g.request_wake()&&!g.wake_pending());sink.rejected=false;assert(g.request_wake()&&g.wake_pending()&&g.sleeping()&&sink.wake==1&&!g.request_wake());assert(g.update(.05,in,w)==1&&g.sleeping());auto unknown=t;unknown.sleeping_known=false;unknown.sleeping=false;assert(g.set_movement_tuning(unknown)&&g.sleeping()&&g.wake_pending());
 t.sleeping=false;assert(g.set_movement_tuning(t)&&!g.sleeping()&&!g.wake_pending()&&std::abs(g.eye_y()-4.24)<1e-8);assert(g.update(.05,in,w)==1&&sink.input.forward==1&&sink.input.jump);
 t.sleeping=true;assert(g.set_movement_tuning(t)&&g.request_wake());for(int i=0;i<100;++i)assert(g.update(.05,{},w)==1);assert(g.sleeping()&&!g.wake_pending()&&g.request_wake());assert(g.reset_dimension(0)&&!g.sleeping()&&!g.wake_pending());
 std::puts("PASS actual sleeping pose fixed eye, no local movement/actions, explicit wake pending until authoritative pose or safe retry timeout; ordinary chat retained");}
