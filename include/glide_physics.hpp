#pragma once
#include "gameplay.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
// Independent, bounded aerodynamic approximation for an observed server
// fall-flying pose. No speculative pose or damage, boost or landing success.
// A normal authoritative server correction always replaces these velocities.
inline bool step_glide_velocity(Vec3& v,Vec3 look,double gravity){
    if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)||!std::isfinite(look.x)||!std::isfinite(look.y)||!std::isfinite(look.z)||!std::isfinite(gravity)||gravity<0||gravity>.2)return false;
    const double length=std::sqrt(look.x*look.x+look.y*look.y+look.z*look.z);if(std::abs(length-1.)>1e-4)return false;
    const double horizontal=std::hypot(look.x,look.z),speed=std::min(2.0,std::hypot(v.x,v.z));
    // Pitch-dependent lift and energy exchange: a shallow descent produces
    // forward acceleration, a deliberate pull-up spends forward kinetic energy.
    const double lift=horizontal*horizontal;
    v.y-=gravity*(1.0-.75*lift);
    if(horizontal>1e-5){
        const double fx=look.x/horizontal,fz=look.z/horizontal;
        if(v.y<0){const double converted=-v.y*.085*lift;v.y+=converted;v.x+=fx*converted;v.z+=fz*converted;}
        if(look.y>0){const double climb=speed*look.y*.035;v.y+=climb*2.9;v.x-=fx*climb;v.z-=fz*climb;}
        // Bounded steering toward the actual camera direction rather than
        // treating glide as creative flight or synthesizing a rocket impulse.
        v.x+=(fx*speed-v.x)*.1;v.z+=(fz*speed-v.z)*.1;
    }
    v.x*=.99;v.z*=.99;v.y*=.98;
    const double after=std::hypot(v.x,v.z);if(after>2.0){v.x*=2.0/after;v.z*=2.0/after;}
    v.y=std::clamp(v.y,-2.0,1.0);return true;
}
}
