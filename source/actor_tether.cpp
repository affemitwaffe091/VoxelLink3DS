#include "actor_tether.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
bool append_leash_visual(Vec3 from,Vec3 to,const AtlasRect& rect,std::vector<TexturedVertex>& out,size_t cap){
 auto finite=[](Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&std::abs(p.x)<=64&&std::abs(p.y)<=64&&std::abs(p.z)<=64;};
 if(!finite(from)||!finite(to)||!rect.size||cap>4096||out.size()>cap)return false;
 const double dx=to.x-from.x,dy=to.y-from.y,dz=to.z-from.z;
 const double length=std::sqrt(dx*dx+dy*dy+dz*dz);if(length<.1||length>32)return false;
 const unsigned segments=unsigned(std::clamp(std::ceil(length*2.),2.,16.));
 if(segments*12>cap-out.size())return false;
 const double sag=std::min(length*.10,.55),h=std::hypot(dx,dz);
 const Vec3 right=h>.001?Vec3{dz/h,0,-dx/h}:Vec3{1,0,0};
 const auto point=[&](double t){return Vec3{from.x+dx*t,from.y+dy*t-sag*4*t*(1-t),from.z+dz*t};};
 for(unsigned i=0;i<segments;i++){
  const auto a=point(double(i)/segments),b=point(double(i+1)/segments);
  const Vec3 normal1=right,normal2{dy*right.z/length,(dz*right.x-dx*right.z)/length,-dy*right.x/length};
  for(auto n:{normal1,normal2}){
   constexpr double width=.023;
   auto v=[&](Vec3 p,double edge,float u,float vv){return TexturedVertex{float(p.x+n.x*width*edge),float(p.y+n.y*width*edge),float(p.z+n.z*width*edge),1,1,1,1,u,vv};};
   auto a0=v(a,-1,rect.u0,1-rect.v1),a1=v(a,1,rect.u1,1-rect.v1),b1=v(b,1,rect.u1,1-rect.v0),b0=v(b,-1,rect.u0,1-rect.v0);
   out.insert(out.end(),{a0,a1,b1,a0,b1,b0});
  }
 }
 return true;
}
}
