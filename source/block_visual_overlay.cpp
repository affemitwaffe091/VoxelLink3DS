#include "block_visual_overlay.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace mc {
namespace {
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 mul(Vec3 a,double n){return {a.x*n,a.y*n,a.z*n};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double length(Vec3 p){return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
bool finite(Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
bool ribbon(std::vector<MeshVertex>& out,Vec3 a,Vec3 b,Vec3 normal,double half,float shade,size_t cap){
 if(out.size()+6>cap)return false;
 const auto axis=sub(b,a);if(length(axis)<1e-6)return true;
 auto tangent=cross(axis,normal);double n=length(tangent);
 if(n<1e-6){tangent=cross(axis,{0,1,0});n=length(tangent);}
 if(n<1e-6){tangent=cross(axis,{1,0,0});n=length(tangent);}
 if(!std::isfinite(n)||n<1e-6)return false;
 auto off=mul(tangent,half/n);
 const Vec3 points[]={add(a,off),sub(a,off),sub(b,off),add(b,off)};
 for(unsigned i:{0u,1u,2u,0u,2u,3u}){const auto v=points[i];out.push_back({float(v.x),float(v.y),float(v.z),shade,shade,shade,1});}
 return true;
}
}
std::vector<MeshVertex> build_block_visual_overlay(const WorldQuery& world,const BlockHit& hit,Vec3 camera,double progress,size_t cap){
 std::vector<MeshVertex> result;
 if(!finite(camera)||!std::isfinite(progress)||cap<72||cap>4096)return result;
 auto edges=std::vector<OutlineEdge>(16*12);
 const auto count=block_outline(world,hit,edges.data(),edges.size());
 if(!count||count*6>cap)return result;
 result.reserve(std::min(cap,count*6+720));
 for(size_t i=0;i<count;i++){
  const auto a=sub(edges[i].from,camera),b=sub(edges[i].to,camera);
  if(!finite(a)||!finite(b)||length(a)>64||length(b)>64){result.clear();return result;}
  auto view=mul(add(a,b),-.5);
  // A roughly pixel-wide camera-facing ribbon, bounded so nearby outlines
  // remain legible without thick seams. Depth still occludes behind terrain.
  const double half=std::clamp(length(view)*.0015,.0025,.013);
  if(!ribbon(result,a,b,view,half,.045f,cap)){result.clear();return result;}
 }
 progress=std::clamp(progress,0.,1.);
 if(progress<=0.)return result;
 // Original deterministic fracture visualization, distinct from the original
 // asset texture. Only draw on the verified aimed face at the hit box.
 const int axis=hit.face==Face::up||hit.face==Face::down?1:hit.face==Face::west||hit.face==Face::east?0:2;
 const bool positive=hit.face==Face::up||hit.face==Face::east||hit.face==Face::south;
 const unsigned u=(axis+1)%3,v=(axis+2)%3;
 auto coord=[](Vec3 p,unsigned k){return k==0?p.x:k==1?p.y:p.z;};
 const auto set=[](Vec3& p,unsigned k,double x){if(k==0)p.x=x;else if(k==1)p.y=x;else p.z=x;};
 Vec3 normal{};set(normal,axis,positive?1.:-1.);
 for(size_t start=0;start<count;start+=12){
  std::array<double,3> lo{{1e30,1e30,1e30}},hi{{-1e30,-1e30,-1e30}};
  for(size_t k=start;k<start+12;k++)for(Vec3 p:{edges[k].from,edges[k].to})for(unsigned j=0;j<3;j++){
   lo[j]=std::min(lo[j],coord(p,j));hi[j]=std::max(hi[j],coord(p,j));
  }
  std::array<double,3> point{{hit.point.x,hit.point.y,hit.point.z}};
  if(point[u]<lo[u]-.004||point[u]>hi[u]+.004||point[v]<lo[v]-.004||point[v]>hi[v]+.004||
     std::abs(point[axis]-(positive?hi[axis]:lo[axis]))>.012)continue;
  const auto face_point=[&](double s,double t){
   Vec3 p{};set(p,axis,(positive?hi[axis]+.002:lo[axis]-.002));
   set(p,u,lo[u]+s*(hi[u]-lo[u]));set(p,v,lo[v]+t*(hi[v]-lo[v]));return sub(p,camera);
  };
  const auto branch_count=unsigned(std::ceil(progress*8.));
  for(unsigned j=0;j<branch_count;j++){
   const double angle=double(j)*2.39996323;
   const double x=std::cos(angle),y=std::sin(angle);
   const double radius=.10+.33*progress;
   auto a=face_point(.5,.5),b=face_point(.5+x*radius*.52,.5+y*radius*.52);
   auto c=face_point(std::clamp(.5+x*radius-y*.04,.025,.975),std::clamp(.5+y*radius+x*.04,.025,.975));
   const double half=.006+.007*progress;
   if(!ribbon(result,a,b,normal,half,.07f,cap)||!ribbon(result,b,c,normal,half,.07f,cap))return result;
  }
  break;
 }
 return result;
}
}
