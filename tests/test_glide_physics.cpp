#include "glide_physics.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
int main(){Vec3 level{0,-.2,.3};for(int i=0;i<80;++i)assert(step_glide_velocity(level,{0,0,1},.08));assert(level.z>.3&&level.y<0&&level.y>-.6);Vec3 up{0,-.1,1.2},down=up;const double q=std::sqrt(.5);assert(step_glide_velocity(up,{0,q,q},.08)&&step_glide_velocity(down,{0,-q,q},.08));assert(up.y>down.y&&up.z<down.z);Vec3 spawn{100,-100,100};assert(step_glide_velocity(spawn,{0,0,1},.08)&&std::hypot(spawn.x,spawn.z)<=2.00001&&spawn.y>=-2);assert(!step_glide_velocity(spawn,{0,0,0},.08));std::puts("PASS bounded independent glide velocity, descent/lift/steering and malformed pose rejection");}
