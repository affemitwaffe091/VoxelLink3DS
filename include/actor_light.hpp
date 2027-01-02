#pragma once
#include "section_lighting.hpp"
#include "textured_mesh.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
// Same native simple light curve as terrain; no fabricated darkness when
// either channel is unknown. Block light never fades with the world clock.
inline float actor_light_factor779(uint16_t packed,float daylight)noexcept{
 if((packed&0x300u)!=0x300u||!std::isfinite(daylight))return 1.f;
 const float sky=float(packed&15u),block=float((packed>>4)&15u);
 const float lit=block+std::max(0.f,sky-block)*std::clamp(daylight,0.f,1.f);
 return .1f+.9f*lit/15.f;
}
inline float actor_light_at779(const WorldLighting* lighting,double x,double y,double z,float daylight)noexcept{
 if(!lighting||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||std::abs(x)>3e7||std::abs(z)>3e7||std::abs(y)>1e6)return 1.f;
 return actor_light_factor779(lighting->sample(int32_t(std::floor(x)),int32_t(std::floor(y)),int32_t(std::floor(z))),daylight);
}
inline void multiply_actor_light779(TexturedMesh& mesh,float light)noexcept{
 if(!std::isfinite(light))return;
 light=std::clamp(light,0.f,1.f);
 for(auto& v:mesh.vertices){v.r*=light;v.g*=light;v.b*=light;}
}
}
