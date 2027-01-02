#include "actor_motion.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
ActorMotionFrame ActorMotion::sample(int32_t id,Vec3 pos,Vec3 velocity,bool known,uint64_t now){
 ActorMotionFrame result;const uint32_t hash=uint32_t(id)*2654435761u;
 result.ambient=float(std::fmod(double(now)*.006+double(hash&255)*.024,125.66370614359172));
 if(!std::isfinite(pos.x)||!std::isfinite(pos.y)||!std::isfinite(pos.z))return result;
 Clock* selected=nullptr,*replace=&clocks_[0];
 for(auto& c:clocks_){
  if(c.used&&c.id==id){selected=&c;break;}
  if(!c.used||(replace->used&&c.at<replace->at))replace=&c;
 }
 if(!selected){
  selected=replace;*selected={id,pos,now,double(hash&255)*.024,true};
  result.moving=known&&std::isfinite(velocity.x)&&std::isfinite(velocity.z)&&std::hypot(velocity.x,velocity.z)>.001;
 }else if(now>=selected->at&&now-selected->at<=1000){
  const double dx=pos.x-selected->pos.x,dz=pos.z-selected->pos.z,dy=pos.y-selected->pos.y;
  const double walk=std::hypot(dx,dz);
  // A discontinuity/teleport is not a running animation.
  if(std::isfinite(walk)&&walk<4&&std::abs(dy)<4){selected->gait=std::fmod(selected->gait+walk*8.,6.28318530718);result.moving=walk>.0005;}
  selected->pos=pos;selected->at=now;
 }else{selected->pos=pos;selected->at=now;}
 result.gait=float(selected->gait);return result;
}
}
