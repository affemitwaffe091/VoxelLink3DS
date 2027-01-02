#include "gameplay.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
namespace {struct Sink{bool sprint=false;};bool send(void*p,const GameplayEvent&e){if(e.kind==EventKind::movement)static_cast<Sink*>(p)->sprint=e.input.sprint;return true;}BlockCell cell(void*,int32_t,int32_t y,int32_t){return y==0?BlockCell{1,true,true,true}:BlockCell{0,true,false,false};}}
int main(){WorldQuery w{nullptr,cell,nullptr};Input sprint{};sprint.forward=1;sprint.sprint=true;Sink s;Gameplay g;g.set_emitter(send,&s);assert(g.spawn({0,1,0}));MovementTuning t{};t.abilities_known=true;assert(g.set_movement_tuning(t));assert(!g.player_vitals_known()&&g.hunger_allows_sprint());assert(g.server_vitals(20,6,0)&&g.player_food()==6&&g.player_saturation()==0&&!g.hunger_allows_sprint());assert(g.update(.05,sprint,w)==1&&!s.sprint);assert(g.server_vitals(20,7,2)&&g.hunger_allows_sprint()&&g.player_saturation()==2);assert(g.update(.05,sprint,w)==1&&s.sprint);
 assert(g.server_vitals(20,0,0));t.may_fly=true;assert(g.set_movement_tuning(t)&&g.hunger_allows_sprint());assert(g.update(.05,sprint,w)==1&&s.sprint);t.may_fly=false;assert(g.set_movement_tuning(t)&&!g.hunger_allows_sprint());assert(!g.server_vitals(20,1001,0)&&g.player_food()==0&&!g.server_vitals(20,10,NAN));
 assert(g.server_vitals(0,0,0)&&g.dead());assert(g.server_vitals(20,20,5)&&!g.dead()&&g.hunger_allows_sprint());assert(g.reset_dimension(0)&&!g.player_vitals_known());
 std::puts("PASS exact observed food>6 and may-fly sprint eligibility, ordinary real input gating, no invented vitals, malformed refused");}
