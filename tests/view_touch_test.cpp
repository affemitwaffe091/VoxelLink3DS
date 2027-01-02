#include "touch_hud.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){TouchHud hud;hud.visible=true;
 assert(hud.tap(80,20)&&hud.view==Perspective::rear);
 assert(hud.tap(80,20)&&hud.view==Perspective::front);
 assert(hud.tap(80,20)&&hud.view==Perspective::first);
 assert(hud.tap(130,20)&&hud.touch_controls);
 assert(!hud.tap(80,20)&&hud.view==Perspective::first);
 hud.hide();assert(!hud.tap(80,20));
 puts("Ordinary touch perspective first/rear/front, hidden and touch-pad capture safe PASS");}
