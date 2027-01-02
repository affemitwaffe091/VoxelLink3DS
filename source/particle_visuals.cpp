#include "particle_visuals.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
bool finite(Vec3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
double distance2(Vec3 a,Vec3 b){const double x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
struct Style{uint32_t color;float size,life,gravity;};
bool style(uint32_t type,Style& s){
 switch(type){
 case 1:case 2:case 37:case 121:case 125:case 58:s={0xb5b0a7ff,.09f,.65f,-2.8f};return true;
 case 13:case 25:case 113:s={0xffe6a5ff,.045f,.32f,-.2f};return true;
 case 14:s={0xf24848ff,.09f,.6f,.2f};return true;
 case 3:case 19:case 20:case 71:case 79:case 80:case 82:case 107:case 108:s={0x8dcdeaff,.035f,.55f,-1.7f};return true;
 case 11:case 29:case 30:case 65:case 69:case 72:case 73:case 87:case 88:s={0xb8b7b2c8,.13f,.85f,.25f};return true;
 case 12:case 16:case 17:case 18:case 40:case 66:case 103:case 105:case 106:s={0xffad39ee,.07f,.55f,.5f};return true;
 case 27:case 48:case 51:case 52:case 110:s={0x97eaffee,.055f,.65f,.2f};return true;
 case 21:case 22:case 28:case 53:s={0xddbb55ee,.075f,.6f,0};return true;
 case 31:case 104:s={0xe0f3ffff,.045f,.85f,-.25f};return true;
 case 42:case 43:case 44:case 45:case 46:case 47:s={0xb69b64ee,.075f,1.3f,-.2f};return true;
 case 54:case 55:case 78:s={0x88e952ee,.07f,.65f,.15f};return true;
 case 56:s={0xff5b82ff,.11f,.7f,.5f};return true;
 case 70:case 81:case 101:s={0xaa55e9dd,.06f,.85f,0};return true;
 default:return false;
 }}
float ch(uint32_t c,int shift){return float((c>>shift)&255)/255;}
uint32_t rgb_service(uint32_t c){return (c<<8)|255;} // wire ARGB becomes opaque RGB
}
double ParticleVisuals::uniform(){random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;return (double(random_)+.5)/4294967296.;}
double ParticleVisuals::normal(){return std::sqrt(-2*std::log(uniform()))*std::cos(6.283185307*uniform());}
size_t ParticleVisuals::add(const ParticleEvent779& e,Vec3 eye,uint64_t now,ColorLookup lookup,void* context,SpriteLookup sprite,const void* sprite_context,uint16_t debris_tile,uint64_t debris_generation){
 Style s;const bool known=style(e.options.type,s);uint16_t initial=0;const bool art=sprite&&sprite(e.options.type,0.,initial,sprite_context);
 if(!known){if(!art&&debris_tile==UINT16_MAX)return 0;s={0xffffffff,.065f,.65f,0};}
 if(!finite(e.position)||!finite(e.speed)||!finite(e.spread)||e.randomization>2||distance2(e.position,eye)>64*64)return 0;
 if(e.options.block_state_known||e.options.item_known){if((!lookup||!lookup(e.options,s.color,context))&&debris_tile==UINT16_MAX)return 0;}
 if(e.options.color_known)s.color=rgb_service(e.options.color);
 if(e.options.scale_known){if(!std::isfinite(e.options.scale)||e.options.scale<=0)return 0;s.size*=std::clamp(e.options.scale,.1f,4.f);}
 if(!window_||now<window_||now-window_>=1000){window_=now;admitted_=0;}
 pool_.erase(std::remove_if(pool_.begin(),pool_.end(),[&](const Particle& p){return now<p.born||now-p.born>=p.lifetime*1000;}),pool_.end());
 const size_t count=std::min({size_t(e.count?e.count:1),burst_cap,capacity-pool_.size(),capacity-admitted_});
 auto coord=[&](double v){return std::clamp(v,-32.,32.);};
 for(size_t i=0;i<count;++i){Particle p; p.start=e.position;p.born=now;p.lifetime=s.life;p.size=s.size;p.gravity=s.gravity;p.color=s.color;p.type=e.options.type;p.tinted=e.options.color_known;p.dynamic_sprite=e.options.block_state_known||e.options.item_known;p.debris_tile=p.dynamic_sprite?debris_tile:UINT16_MAX;p.debris_generation=debris_generation;p.fragment=p.dynamic_sprite?uint8_t(uniform()*16):0;p.transition=e.options.color_to_known;p.to=rgb_service(e.options.color_to);
 if(!e.count)p.velocity={coord(e.speed.x*e.spread.x),coord(e.speed.y*e.spread.y),coord(e.speed.z*e.spread.z)};
 else{auto offset=[&](double a){return coord(a*(e.randomization?uniform():normal()));};p.start.x+=offset(e.spread.x);p.start.y+=offset(e.spread.y);p.start.z+=offset(e.spread.z);
 auto velocity=[&](double a){return coord(a*(e.randomization==0?normal():e.randomization==1?1.:uniform()));};p.velocity={velocity(e.speed.x),velocity(e.speed.y),velocity(e.speed.z)};}
 pool_.push_back(p);}
 admitted_+=count;return count;
}
std::vector<MeshVertex> ParticleVisuals::build(Vec3 eye,Vec3 direction,uint64_t now){return build_frame(eye,direction,now).fallback;}
ParticleFrame ParticleVisuals::build_frame(Vec3 eye,Vec3 direction,uint64_t now,SpriteLookup lookup,const void* context,const TextureAtlas* atlas,uint64_t debris_generation){
 ParticleFrame frame;auto& out=frame.fallback;auto& textured=frame.sprites;out.reserve(pool_.size()*6);if(lookup&&atlas)textured.vertices.reserve(pool_.size()*6);
 if(!finite(eye)||!finite(direction))return frame;
 pool_.erase(std::remove_if(pool_.begin(),pool_.end(),[&](const Particle& p){return now<p.born||now-p.born>=p.lifetime*1000;}),pool_.end());
 const double h=std::hypot(direction.x,direction.z);Vec3 right=h>1e-5?Vec3{direction.z/h,0,-direction.x/h}:Vec3{1,0,0};
 const double d=std::sqrt(direction.x*direction.x+direction.y*direction.y+direction.z*direction.z);if(d<1e-5)return frame;
 Vec3 up{direction.y*right.z/d,(direction.z*right.x-direction.x*right.z)/d,-direction.y*right.x/d};
 struct Draw{const Particle* p;Vec3 center;double depth;};std::vector<Draw> order;order.reserve(pool_.size());
 for(auto& p:pool_){double t=(now-p.born)*.001;Vec3 c{p.start.x-eye.x+p.velocity.x*t,p.start.y-eye.y+p.velocity.y*t+.5*p.gravity*t*t,p.start.z-eye.z+p.velocity.z*t};
 double depth=c.x*direction.x+c.y*direction.y+c.z*direction.z;if(depth>.04&&distance2(c,{})<64*64)order.push_back({&p,c,depth});}
 std::sort(order.begin(),order.end(),[](auto& a,auto& b){return a.depth>b.depth;});
 for(auto& row:order){auto& p=*row.p;float t=float(now-p.born)*.001f/p.lifetime;float f=p.transition?t:0.f;
 const float r=ch(p.color,24)*(1-f)+ch(p.to,24)*f,g=ch(p.color,16)*(1-f)+ch(p.to,16)*f,b=ch(p.color,8)*(1-f)+ch(p.to,8)*f,a=ch(p.color,0)*std::min(1.f,(1-t)*3);
 const double s=p.size*(.8+.4*t);auto v=[&](double x,double y){return MeshVertex{float(row.center.x+s*(right.x*x+up.x*y)),float(row.center.y+s*(right.y*x+up.y*y)),float(row.center.z+s*(right.z*x+up.z*y)),r,g,b,a};};auto a0=v(-1,-1),b0=v(1,-1),c0=v(1,1),d0=v(-1,1);
 uint16_t tile=0;AtlasRect rect{};
 const bool debris=p.dynamic_sprite&&p.debris_tile!=UINT16_MAX&&p.debris_generation==debris_generation;
 const bool original=!p.dynamic_sprite&&lookup&&lookup(p.type,std::clamp(double(t),0.,1.),tile,context);
 if(atlas&&(debris||original)&&atlas->find(debris?p.debris_tile:tile,rect)){
  if(debris){const float w=(rect.u1-rect.u0)*.25f,h=(rect.v1-rect.v0)*.25f;rect.u0+=w*(p.fragment%4);rect.u1=rect.u0+w;rect.v0+=h*(p.fragment/4);rect.v1=rect.v0+h;}
  // Original sprite RGB stays intact unless the actual event supplied a
  // color/transition; lifetime and motion remain independent approximations.
  const bool tint=p.tinted||p.transition;const float rr=tint?r:1,gg=tint?g:1,bb=tint?b:1;
  const MeshVertex points[]={a0,b0,c0,d0};const float u[]={rect.u0,rect.u1,rect.u1,rect.u0},uv[]={1-rect.v1,1-rect.v1,1-rect.v0,1-rect.v0};
  for(unsigned i:{0u,1u,2u,0u,2u,3u}){const auto& q=points[i];textured.vertices.push_back({q.x,q.y,q.z,rr,gg,bb,a,u[i],uv[i]});}
  ++textured.stats.quads;++textured.stats.faces;
 }else out.insert(out.end(),{a0,b0,c0,a0,c0,d0});}
 textured.stats.opaque_vertices=0;return frame;
}
}
