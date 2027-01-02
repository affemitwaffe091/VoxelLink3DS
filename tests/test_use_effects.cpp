#include "gameplay.hpp"
#include "item_extra_hash.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
namespace {struct Sink{bool sprint=false;};bool send(void*p,const GameplayEvent&e){if(e.kind==EventKind::movement)static_cast<Sink*>(p)->sprint=e.input.sprint;return true;}BlockCell cell(void*,int32_t,int32_t y,int32_t){return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}}
int main(){uint32_t h=0;assert(use_effects_component_hash(false,true,.2f,h)&&h==0xc574b4c8u);assert(use_effects_component_hash(true,false,1.f,h)&&h==0x9619e224u);assert(use_effects_component_hash(true,true,.5f,h)&&h==0xb6e2bcadu);assert(use_effects_component_hash(false,false,0.f,h)&&h==0x1ab4b70au);assert(!use_effects_component_hash(true,false,1.1f,h)&&!use_effects_component_hash(true,true,NAN,h));
 Gameplay g;Sink sink;g.set_emitter(send,&sink);WorldQuery w{nullptr,cell,nullptr};Input in{};in.forward=1;in.sprint=true;MovementTuning t{};t.abilities_known=true;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));assert(g.server_player_inventory_slot(36,{100,1,true}));assert(g.update(.05,in,w)==1&&sink.sprint);const double baseline=g.player().position.z;assert(baseline>.01);
 t.using_item_known=t.using_item=true;t.active_use_hand=0;assert(g.spawn({0,1,0})&&g.set_movement_tuning(t));float speed=0;bool can=false;assert(g.observed_use_effects(speed,can)&&speed==.2f&&!can);assert(g.update(.05,in,w)==1&&!sink.sprint&&g.player().position.z<baseline*.25);
 assert(g.server_player_inventory_slot(36,{1472,1,true})&&g.observed_use_effects(speed,can)&&speed==1&&can);assert(g.spawn({0,1,0})&&g.update(.05,in,w)==1&&sink.sprint);
 ItemStack custom{100,1,false};custom.use_effects_present=true;custom.use_effects_can_sprint=true;custom.use_effects_speed=.5f;assert(g.server_player_inventory_slot(36,custom)&&g.player_inventory()[36].use_effects_hash==0xb6e2bcadu&&g.player_inventory()[36].hashable());assert(g.observed_use_effects(speed,can)&&speed==.5f&&can);
 assert(g.server_player_inventory_slot(36,{100,1,false})&&!g.observed_use_effects(speed,can));custom.unknown_removed=true;assert(g.server_player_inventory_slot(36,custom)&&!g.player_inventory()[36].hashable()&&g.observed_use_effects(speed,can)&&speed==.5f&&can); // explicit observed effect remains known
 ItemStack removed{1472,1,false};removed.use_effects_removed=true;t.active_use_hand=1;assert(g.set_movement_tuning(t));assert(g.server_player_inventory_slot(45,removed)&&g.observed_use_effects(speed,can)&&speed==.2f&&!can);
 t.using_item=false;assert(g.set_movement_tuning(t)&&!g.observed_use_effects(speed,can));t.using_item=true;t.active_use_hand=2;assert(g.set_movement_tuning(t)&&!g.observed_use_effects(speed,can));
 std::puts("PASS four exact UseEffects hashes, observed main/offhand/default spear/custom/removal, unknown patch refusal, actual movement input and sprint gating");}
