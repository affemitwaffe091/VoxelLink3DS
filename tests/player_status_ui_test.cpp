#include "player_status_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){PlayerStatusUi ui;PlayerVitals v;PlayerAbilities779 a;ui.observed(v,nullptr,a);assert(!ui.max_health_known&&!ui.armor_known&&!ui.air_known&&!ui.effects_observed);EntitySurvival779 m;m.attributes[23]={23,20,{{"add",4,0},{"base",.5,1},{"total",1,2}}};m.attributes[1]={1,8,{}};m.visual.air_known=true;m.visual.air=180;v.known=true;v.health=12;v.food=16;v.experience_known=true;v.experience_level=2;ui.observed(v,&m,a);assert(ui.max_health_known&&ui.max_health==72&&ui.armor==8&&ui.air==180);for(int i=0;i<11;++i)ui.effects.push_back({"Neutral",uint32_t(i),-1,0});ui.scroll=100;ui.clamp_scroll();assert(ui.scroll==6);auto key=ui.key();ui.vitals.health=13;assert(key!=ui.key());puts("Observed status attributes with actual modifier ops, no guessed values, effect page PASS");}
