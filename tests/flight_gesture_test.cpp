#include "flight_gesture.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    FlightGesture g;
    assert(!g.observe(false,true,1,1,100)&&!g.observe(false,true,1,1,220));
    assert(!g.observe(true,true,1,1,100)&&g.observe(true,true,1,1,220));
    assert(!g.observe(true,false,1,1,280)&&!g.observe(true,true,1,1,350));
    assert(!g.observe(true,true,2,1,500)&&g.observe(true,true,2,1,620));
    assert(!g.observe(true,true,2,1,800)&&!g.observe(true,false,2,1,1300)&&!g.observe(true,true,2,1,1500));
    g.reset();assert(!g.observe(true,true,1,1,0)&&g.observe(true,true,1,1,100));
    puts("Flight gesture uses explicit repeated edges, current world and actual granted ability PASS");
}
