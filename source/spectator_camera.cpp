#include "spectator_camera.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
bool observed_spectator_camera779(bool spectator,int32_t target,const EntityState& entity,const EntitySurvival779* meta,bool verified_avatar,double eye_offset,SpectatorCamera& out)noexcept{
 out={};if(!spectator||target<0||entity.id!=target||!verified_avatar||!meta||!meta->metadata_reliable||!meta->visual.pose_known)return false;
 // Eye height is supplied only by the actual matching wire domain
 // (scalable pose dimensions and fixed sleeping/dying geometry).
 if(!std::isfinite(eye_offset)||eye_offset<=0||eye_offset>1.62*16.)return false;
 switch(meta->visual.pose){case 0:case 1:case 2:case 3:case 4:case 5:case 7:break;default:return false;}
 const auto p=entity.visual_position;
 if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||std::abs(p.x)>3e7||std::abs(p.y)>1e6||std::abs(p.z)>3e7||!std::isfinite(entity.visual_yaw)||!std::isfinite(entity.visual_pitch)||std::abs(entity.visual_pitch)>90)return false;
 constexpr double rad=3.14159265358979323846/180.;const double yaw=std::remainder(double(entity.visual_yaw),360.),pitch=std::clamp(double(entity.visual_pitch),-89.99,89.99);
 const double q=yaw*rad,t=pitch*rad;
 out={target,{p.x,p.y+eye_offset,p.z},{-std::sin(q)*std::cos(t),-std::sin(t),std::cos(q)*std::cos(t)},yaw,pitch};return true;
}
}
