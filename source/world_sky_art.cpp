#include "world_sky_art.hpp"
#include <algorithm>
#include <cmath>
namespace mc { namespace {
constexpr double pi=3.14159265358979323846;
Vec3 add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 scale(Vec3 a,double n){return {a.x*n,a.y*n,a.z*n};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double norm2(Vec3 a){return a.x*a.x+a.y*a.y+a.z*a.z;}
Vec3 unit(Vec3 a){const auto n=norm2(a);return n>.00001?scale(a,1/std::sqrt(n)):Vec3{1,0,0};}
bool tile(TexturedMesh& out,const TextureAtlas& atlas,unsigned id,Vec3 p,Vec3 right,Vec3 up,float shade,float alpha,size_t limit){
 if(out.vertices.size()+6>limit)return false;
 AtlasRect r{};if(!atlas.find(id,r))return false;
 Vec3 q[]={add(add(p,scale(right,-1)),scale(up,-1)),add(add(p,right),scale(up,-1)),add(add(p,right),up),add(add(p,scale(right,-1)),up)};
 const float u[]={r.u0,r.u1,r.u1,r.u0},v[]={1-r.v1,1-r.v1,1-r.v0,1-r.v0};
 for(auto i:{0,1,2,0,2,3})out.vertices.push_back({float(q[i].x),float(q[i].y),float(q[i].z),shade,shade,shade,alpha,u[i],v[i]});
 ++out.stats.quads;++out.stats.faces;return true;
}
bool sheet(TexturedMesh& out,const TextureAtlas& atlas,SkyArt art,Vec3 center,Vec3 right,Vec3 up,double half,float shade,float alpha,size_t limit){
 const auto r=sky_sheet(art);if(!r.width||!r.height)return false;
 const double dx=half/r.width,dy=half/r.height;
 for(unsigned y=0;y<r.height;++y)for(unsigned x=0;x<r.width;++x){auto p=add(add(center,scale(right,-half+(2*x+1)*dx)),scale(up,half-(2*y+1)*dy));if(!tile(out,atlas,r.first+y*r.width+x,p,scale(right,dx),scale(up,dy),shade,alpha,limit))return false;}
 return true;
}
}}
namespace mc {
TexturedMesh build_sky_art(const AtmosphereFrame& f,std::string_view dimension,const TextureAtlas& atlas,size_t limit){
 TexturedMesh out;if(atlas.count()!=sky_art_tile_count||limit>4096||limit<24)return out;
 if(dimension=="minecraft:the_end"){
  // Camera-centred distant six-face sky, owner texture unchanged; global
  // tint and projection are simple native approximations.
  static constexpr Vec3 directions[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
  if(limit<6*64*6)return out;
  for(auto n:directions){const Vec3 right=unit(cross(n,{0,1,0})),up=unit(cross(right,n));if(!sheet(out,atlas,SkyArt::end_sky,scale(n,28),right,up,28,.72f,1.f,limit))return {};}
  return out;
 }
 if(!f.overworld||!f.clock_known||!std::isfinite(f.phase)||!std::isfinite(f.rain)||f.rain>=.95f)return out;
 const double angle=f.phase*2*pi;Vec3 sun{std::cos(angle),std::sin(angle),0};
 auto celestial=[&](SkyArt art,Vec3 n,double half){const Vec3 right=unit(cross(n,{0,1,0})),up=unit(cross(right,n));return sheet(out,atlas,art,scale(n,35),right,up,half,1.f,1.f-f.rain,limit);};
 if(sun.y>-.11&&!celestial(SkyArt::sun,sun,2.1))return {};
 if(sun.y<.11){auto moon=SkyArt(unsigned(SkyArt::full_moon)+(f.moon_phase_known?f.moon_phase%8:0));if(!celestial(moon,scale(sun,-1),1.3))return {};}
 return out;
}
std::vector<MeshVertex> build_cloud_mask(const AtmosphereFrame& f,const SkyArtCatalog& sky,Vec3 eye,uint64_t now,size_t limit){
 std::vector<MeshVertex> out;if(!f.overworld||!f.clock_known||sky.tiles().size()!=sky_art_tile_count||!std::isfinite(norm2(eye))||norm2(eye)>1e16||limit>1800||limit<6)return out;
 // Matching official standalone dimension-type default cloud height192.33;
 // biome/custom dimension attribute overrides remain unsupported. Cloud
 // geometry is projected to a distant camera-relative plane preserving
 // actual texture pattern and relative world movement without far clipping.
 const double h=192.33-eye.y;if(std::abs(h)<.1)return out;const double drift=double(now%7680000)*.0004,cell=12.;
 const double s=30./std::max({30.,std::abs(h),132.});const int64_t ox=int64_t(std::floor((eye.x+drift)/cell)),oz=int64_t(std::floor(eye.z/cell));
 out.reserve(std::min<size_t>(limit,1500));
 for(int x=-10;x<=10;++x)for(int z=-10;z<=10;++z){std::array<uint8_t,4> rgba{};if(!sky.cloud(ox+x,oz+z,rgba)||!rgba[3])continue;
  if(out.size()+6>limit)return out;
  const double l=((ox+x)*cell-eye.x-drift)*s,b=((oz+z)*cell-eye.z)*s,r=l+cell*s,t=b+cell*s;
  const Vec3 q[]={{l,h*s,b},{r,h*s,b},{r,h*s,t},{l,h*s,t}};
  const float shade=.25f+.66f*f.daylight,alpha=float(rgba[3])/255.f*(.8f-.25f*f.rain);
  for(auto i:{0,1,2,0,2,3})out.push_back({float(q[i].x),float(q[i].y),float(q[i].z),rgba[0]/255.f*shade,rgba[1]/255.f*shade,rgba[2]/255.f*shade,alpha});
 }
 return out;
}
TexturedMesh build_weather_art(const AtmosphereFrame& f,std::vector<PrecipitationSample> samples,const TextureAtlas& atlas,uint64_t now,size_t limit){
 TexturedMesh out;if(atlas.count()!=sky_art_tile_count||limit>486||limit<6||!std::isfinite(f.rain)||f.rain<.01f||samples.size()>81)return out;
 std::stable_sort(samples.begin(),samples.end(),[](const auto& a,const auto& b){return norm2(a.center)>norm2(b.center);});
 for(const auto& sample:samples){if(!std::isfinite(norm2(sample.center))||norm2(sample.center)>256||!std::isfinite(norm2(sample.right)))continue;
  const bool rain=sample.kind==Precipitation::rain;if(!rain&&sample.kind!=Precipitation::snow)continue;const auto r=sky_sheet(rain?SkyArt::rain:SkyArt::snow);
  const unsigned x=sample.seed%r.width,y=(sample.seed/4+unsigned(now/(rain?75:250)))%r.height;
  if(!tile(out,atlas,r.first+y*r.width+x,sample.center,scale(sample.right,rain?.17:.19),rain?Vec3{-.02,.55,0}:Vec3{0,.20,0},1.f,std::clamp(f.rain,0.f,1.f),limit))break;
 }
 return out;
}
}
