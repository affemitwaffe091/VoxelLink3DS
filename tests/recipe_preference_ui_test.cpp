#include "recipe_preference_ui.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){RecipePreferenceUi ui;RecipeBookSettings779 observed;assert(!ui.begin(0,observed,1,0,true));observed.known=true;assert(!ui.begin(2,observed,0,0,true));observed.filtering[2]=true;assert(!ui.begin(2,observed,1,0,false));auto intent=ui.begin(2,observed,1,0,true);assert(intent&&intent->type==2&&intent->open&&intent->filtering&&intent->connection==1);assert(!ui.finish(2,observed,1,1,true)&&!ui.active());assert(ui.begin(2,observed,1,0,true));observed.filtering[2]=false;intent=ui.finish(2,observed,1,0,true);assert(intent&&!intent->open&&!intent->filtering&&!ui.active());assert(ui.begin(0,observed,1,0,true));assert(!ui.finish(0,observed,1,0,false));assert(!ui.begin(-1,observed,1,0,true));puts("Exact observed recipe book type/filter, explicit user open/close and no stale intent PASS");}
