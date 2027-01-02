#include "world_atmosphere.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
constexpr double pi=3.14159265358979323846;
Vec3 plus(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 mul(Vec3 a,double f){return {a.x*f,a.y*f,a.z*f};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double len(Vec3 p){return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
Vec3 unit(Vec3 p){const auto l=len(p);return l>.00001?mul(p,1./l):Vec3{1,0,0};}
uint32_t mixhash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
float noise(uint32_t x){return float(mixhash(x)&0xffffu)/65535.f;}
uint32_t rgba(float r,float g,float b){auto q=[](float v){return uint32_t(std::clamp(v,0.f,255.f)+.5f);};return q(r)<<24|q(g)<<16|q(b)<<8|255u;}
bool quad(std::vector<MeshVertex>& out,Vec3 p,Vec3 u,Vec3 v,float r,float g,float b,float a,size_t cap){
 if(out.size()+6>cap)return false;
 const Vec3 pts[]={plus(plus(p,mul(u,-1)),mul(v,-1)),plus(plus(p,u),mul(v,-1)),plus(plus(p,u),v),plus(plus(p,mul(u,-1)),v)};
 for(unsigned i:{0u,1u,2u,0u,2u,3u}){const auto q=pts[i];out.push_back({float(q.x),float(q.y),float(q.z),r,g,b,a});}
 return true;
}
bool sky_quad(std::vector<MeshVertex>& out,Vec3 direction,double radius,double half,float r,float g,float b,float a,size_t cap){
 auto n=unit(direction),right=unit(cross(n,{0,1,0})),up=unit(cross(right,n));
 return quad(out,mul(n,radius),mul(right,half),mul(up,half),r,g,b,a,cap);
}
}
AtmosphereFrame AtmosphereClock::sample(const WorldMetadata779& meta,const ModRegistry& registry,std::string_view dimension,
                                           const BiomeEnvironment& biome,uint64_t now){
 AtmosphereFrame f;
 f.overworld=dimension=="minecraft:overworld"||dimension=="minecraft:overworld_caves";
 if(dimension=="minecraft:the_nether"){
  f.clear=biome.known_fog?rgba(biome.fog[0],biome.fog[1],biome.fog[2]):0x401a16ff;reset();return f;
 }
 if(dimension=="minecraft:the_end"){
  f.clear=biome.known_fog?rgba(biome.fog[0],biome.fog[1],biome.fog[2]):0x181023ff;reset();return f;
 }
 const auto sky=biome.known_sky?biome.sky:BiomeRGB{139,198,237};
 if(!f.overworld){f.clear=rgba(sky[0],sky[1],sky[2]);reset();return f;}
 f.rain=meta.rain_known&&std::isfinite(meta.rain_level)?std::clamp(meta.rain_level,0.f,1.f):(meta.raining_known&&meta.raining?.65f:0.f);
 f.thunder=meta.thunder_known&&std::isfinite(meta.thunder_level)?std::clamp(meta.thunder_level,0.f,1.f):0.f;
 const auto* clock=registry.find_name("minecraft:world_clock","minecraft:overworld");
 if(clock&&meta.time_known){
  auto it=std::find_if(meta.clock_updates.begin(),meta.clock_updates.end(),[&](const auto& c){return c.id==clock->id;});
  if(it!=meta.clock_updates.end()&&std::isfinite(it->partial_tick)&&std::isfinite(it->rate)&&std::abs(it->rate)<=1024.){
   if(!anchor||meta.game_time!=last_game_time||it->ticks!=last_ticks||it->partial_tick!=last_partial||it->rate!=last_rate){
    anchor=true;last_game_time=meta.game_time;last_ticks=it->ticks;last_partial=it->partial_tick;last_rate=it->rate;received_at=now;
   }
   const double rate=meta.ticking_known&&std::isfinite(meta.tick_rate)?std::clamp(double(meta.tick_rate),0.,100.):20.;
   const double dt=(now>=received_at&&!meta.frozen)?std::min<uint64_t>(1500,now-received_at)/1000.:0.;
   // Actual local Vanilla moon timeline has a 192000-tick period with
   // eight 24000-tick keyframes. Unknown server-specific timelines
   // remain unsupported; only use the observed matching clock.
   double ticks=double(last_ticks%192000)+last_partial+last_rate*rate*dt;
   ticks=std::fmod(ticks,192000.);if(ticks<0)ticks+=192000.;
   f.moon_phase_known=true;f.moon_phase=uint8_t(ticks/24000.);ticks=std::fmod(ticks,24000.);
   f.phase=ticks/24000.;f.clock_known=true;
   // Independently approximated daylight curve aligned to observed noon and
   // midnight clock markers. Never alters block light or server authority.
   const double sun=std::sin(f.phase*2*pi);
   f.daylight=float(std::clamp((sun+.16)/.55,0.,1.));
   f.stars=(1.f-f.daylight)*(1.f-f.rain);
  }
 }else reset();
 const float lum=.075f+.925f*f.daylight;
 const float wet=(1.f-.53f*f.rain)*(1.f-.25f*f.thunder);
 const float warmth=f.clock_known?float(std::max(0.,1.-std::abs(std::sin(f.phase*2*pi))*4))*(.8f+.2f*f.daylight):0.f;
 f.clear=rgba((sky[0]*lum+28*warmth)*wet,(sky[1]*lum+9*warmth)*wet,sky[2]*lum*wet);
 return f;
}
DistanceFog world_distance_fog(const AtmosphereFrame& f,const BiomeEnvironment& biome,std::string_view dimension,
                               float view_distance,FluidKind submerged){
 DistanceFog out;if(!std::isfinite(view_distance)||view_distance<8)return out;
 if(submerged==FluidKind::water){out={true,.8f,std::min(16.f,view_distance),biome.known_water_fog?rgba(biome.water_fog[0],biome.water_fog[1],biome.water_fog[2]):0x123b73ff};return out;}
 if(submerged==FluidKind::lava){out={true,.2f,std::min(5.f,view_distance),0xb8400aff};return out;}
 if(dimension=="minecraft:the_nether")return {true,std::min(12.f,view_distance*.35f),std::min(38.f,view_distance),f.clear};
 if(dimension=="minecraft:the_end")return {true,std::min(28.f,view_distance*.5f),std::min(68.f,view_distance),f.clear};
 if(!f.overworld)return out;
 const float rain=std::clamp(f.rain,0.f,1.f),thunder=std::clamp(f.thunder,0.f,1.f);
 const float end=std::max(8.f,view_distance*(1.f-.35f*rain-.15f*thunder));
 // Keep nearby detailed terrain crisp. Fog follows observed atmosphere, not
 // a fabricated horizon or a change to admitted geometry.
 out={true,end*.56f,end,f.clear};
 if(biome.known_fog){
  const float lum=.075f+.925f*f.daylight,wet=(1.f-.53f*rain)*(1.f-.25f*thunder);
  out.color=rgba(biome.fog[0]*lum*wet,biome.fog[1]*lum*wet,biome.fog[2]*lum*wet);
 }
 return out;
}
std::vector<MeshVertex> build_sky_visuals(const AtmosphereFrame& f,Vec3 eye,uint64_t now,size_t limit,bool textured_celestial,bool exact_cloud_mask){
 std::vector<MeshVertex> out;if(!f.overworld||!f.clock_known||limit>4096||limit<6||!std::isfinite(f.phase)||!std::isfinite(len(eye))||len(eye)>1e8)return out;
 out.reserve(std::min<size_t>(limit,900));
 const double angle=f.phase*2*pi;Vec3 sun{std::cos(angle),std::sin(angle),0};
 if(!textured_celestial&&sun.y>-.11&&f.rain<.95f)sky_quad(out,sun,35,2.1,1.f,.88f,.58f,1.f-f.rain,limit);
 if(!textured_celestial&&sun.y<.11&&f.rain<.95f)sky_quad(out,mul(sun,-1),35,1.3,.80f,.86f,1.f,(1.f-f.rain),limit);
 if(f.stars>.02f)for(unsigned i=0;i<80;i++){
  const double az=noise(i*13+1)*2*pi,y=noise(i*13+2),r=std::sqrt(std::max(0.,1.-y*y));
  sky_quad(out,{r*std::cos(az+angle*.05),y,r*std::sin(az+angle*.05)},36,.057+noise(i*13+3)*.07,
           .70f,.78f,.90f,f.stars,limit);
 }
 // Low-cost original cloud clusters on a camera-relative distant plane. The
 // geometry drifts relative to world position rather than rotating with view.
 if(exact_cloud_mask)return out;
 const double drift=double(now%600000)*.0004;
 for(int x=-2;x<=2;x++)for(int z=-2;z<=2;z++){
  const double wx=std::floor((eye.x+drift)/13.)+x,wz=std::floor(eye.z/13.)+z;
  const auto seed=mixhash(uint32_t(int64_t(wx))*73856093u^uint32_t(int64_t(wz))*19349663u);
  if(noise(seed)<.56f)continue;
  const double px=wx*13.-eye.x-drift,pz=wz*13.-eye.z;
  const float shade=.25f+.66f*f.daylight;
  quad(out,{px,17.,pz},{3.+noise(seed+1)*5.,0,0},{0,0,2.+noise(seed+2)*4.},shade,shade,shade,
       (.70f-.25f*f.rain),limit);
 }
 return out;
}
Precipitation vanilla_precipitation(std::string_view biome){
 struct Entry{const char* name;unsigned kind;};static constexpr Entry rows[]={
#include "weather_biomes_779.inc"
 };
 auto it=std::lower_bound(std::begin(rows),std::end(rows),biome,[](auto& a,std::string_view b){return std::string_view(a.name)<b;});
 return it!=std::end(rows)&&it->name==biome?Precipitation(it->kind):Precipitation::unknown;
}
std::vector<PrecipitationSample> sample_precipitation(const AtmosphereFrame& f,const ModRegistry& registry,const WorldLighting& lighting,
                                           const WorldQuery& world,Vec3 eye,uint64_t now,size_t limit){
 std::vector<PrecipitationSample> out;if(!f.overworld||f.rain<.01f||!std::isfinite(f.rain)||!world.block||limit>81||!limit||!std::isfinite(len(eye))||len(eye)>1e8)return out;
 out.reserve(limit);
 const int32_t x0=int32_t(std::floor(eye.x)),z0=int32_t(std::floor(eye.z));
 for(int dx=-4;dx<=4;dx++)for(int dz=-4;dz<=4;dz++){
  const int32_t x=x0+dx,z=z0+dz;
  uint32_t seed=mixhash(uint32_t(x)*73856093u^uint32_t(z)*19349663u);
  if(noise(seed)>f.rain)continue;
  // Determine exact local precipitation class from the resolved biome at the
  // particle position, and refuse unknown or roof-obscured columns.
  double y=eye.y+3.-std::fmod(double(now%600000)*.010+noise(seed+3)*7.,7.);
  int32_t yi=int32_t(std::floor(y));const auto c=world.block(world.context,x,yi,z);
  if(!c.loaded||c.solid)continue;
  const auto light=lighting.sample(x,yi,z);
  if((light&0x100u)==0||(light&15u)!=15u)continue;
  const auto pos=section_position(x,yi,z);uint32_t id;
  if(!lighting.biome(pos,unsigned(x-pos.x*16),unsigned(yi-pos.y*16),unsigned(z-pos.z*16),id))continue;
  const auto* biome=registry.find_id("minecraft:worldgen/biome",id);
  if(!biome)continue;
  const auto kind=vanilla_precipitation(biome->name);
  if(kind==Precipitation::none||kind==Precipitation::unknown)continue;
  if(kind==Precipitation::snow){
   y=eye.y+3.-std::fmod(double(now%600000)*.0014+noise(seed+3)*7.,7.);
   yi=int32_t(std::floor(y));const auto b=world.block(world.context,x,yi,z);
   const auto light2=lighting.sample(x,yi,z);
   if(!b.loaded||b.solid||(light2&0x100u)==0||(light2&15u)!=15u)continue;
   const auto at=section_position(x,yi,z);uint32_t id2;
   if(!lighting.biome(at,unsigned(x-at.x*16),unsigned(yi-at.y*16),unsigned(z-at.z*16),id2))continue;
   const auto* other=registry.find_id("minecraft:worldgen/biome",id2);
   if(!other||vanilla_precipitation(other->name)!=kind)continue;
  }
  Vec3 p{double(x)+noise(seed+1)-eye.x,y-eye.y,double(z)+noise(seed+2)-eye.z};
  auto right=unit({p.z,0,-p.x});
  out.push_back({p,right,kind,seed});if(out.size()>=limit)return out;
 }
 return out;
}
std::vector<MeshVertex> build_precipitation(const AtmosphereFrame& f,const ModRegistry& registry,const WorldLighting& lighting,const WorldQuery& world,Vec3 eye,uint64_t now,size_t limit){
 std::vector<MeshVertex> out;if(limit<6||limit>1200)return out;out.reserve(std::min<size_t>(limit,600));
 for(const auto& sample:sample_precipitation(f,registry,lighting,world,eye,now,std::min<size_t>(81,limit/6))){
  if(sample.kind==Precipitation::rain){if(!quad(out,sample.center,mul(sample.right,.012),{-.04,.27,0},.52f,.70f,.95f,.48f*f.rain,limit))break;}
  else if(!quad(out,sample.center,mul(sample.right,.045),{0,.045,0},.95f,.97f,1.f,.80f*f.rain,limit))break;
 }
 return out;
}

}
