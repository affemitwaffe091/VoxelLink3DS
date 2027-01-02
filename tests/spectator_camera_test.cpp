#include "spectator_camera.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
using namespace mc;
int main(){
 EntityState e;e.id=17;e.visual_position={3,4,5};e.visual_yaw=90;e.visual_pitch=0;
 EntitySurvival779 meta;meta.metadata_reliable=true;meta.visual.pose_known=true;SpectatorCamera c;
 assert(observed_spectator_camera779(true,17,e,&meta,true,1.62,c)&&c.active()&&std::abs(c.eye.y-5.62)<1e-8&&std::abs(c.direction.x+1)<1e-8);
 meta.visual.pose=5;assert(observed_spectator_camera779(true,17,e,&meta,true,1.27*2,c)&&std::abs(c.eye.y-6.54)<1e-8);
 meta.visual.pose=2;assert(observed_spectator_camera779(true,17,e,&meta,true,.2,c)&&std::abs(c.eye.y-4.2)<1e-8);
 meta.visual.pose=7;assert(observed_spectator_camera779(true,17,e,&meta,true,1.62,c)&&std::abs(c.eye.y-5.62)<1e-8);
 meta.visual.pose=3;e.visual_pitch=90;assert(observed_spectator_camera779(true,17,e,&meta,true,.4*.0625,c)&&std::abs(c.eye.y-4.025)<1e-8&&c.pitch<90);
 assert(!observed_spectator_camera779(false,17,e,&meta,true,.4,c)&&!c.active());
 assert(!observed_spectator_camera779(true,18,e,&meta,true,.4,c));
 assert(!observed_spectator_camera779(true,17,e,&meta,false,.4,c));
 assert(!observed_spectator_camera779(true,17,e,&meta,true,0,c));
 assert(!observed_spectator_camera779(true,17,e,&meta,true,27,c));
 assert(!observed_spectator_camera779(true,17,e,&meta,true,std::numeric_limits<double>::quiet_NaN(),c));
 meta.visual.pose=6;assert(!observed_spectator_camera779(true,17,e,&meta,true,1.62,c));
 meta.visual.pose=0;meta.metadata_reliable=false;assert(!observed_spectator_camera779(true,17,e,&meta,true,1.62,c));
 puts("Observed spectator target, wire-verified scaled and fixed Avatar eyes, render-only direction and unknown target refusal PASS");
}
