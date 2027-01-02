#include "block_actor_visuals.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace mc {
namespace {
Vec3 add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 mul(Vec3 a,double f){return {a.x*f,a.y*f,a.z*f};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
bool finite(Vec3 a,double limit){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z)&&std::abs(a.x)<=limit&&std::abs(a.y)<=limit&&std::abs(a.z)<=limit;}
bool normalize(std::array<double,4>& q){double n=0;for(auto v:q){if(!std::isfinite(v)||std::abs(v)>4)return false;n+=v*v;}if(n<1e-8||n>16)return false;n=std::sqrt(n);for(auto& v:q)v/=n;return true;}
Vec3 rotate(Vec3 v,const std::array<double,4>& q){const Vec3 axis{q[0],q[1],q[2]};auto t=mul(cross(axis,v),2);return add(add(v,mul(t,q[3])),cross(axis,t));}
}
bool transform_actor_mesh(TexturedMesh& mesh,const ActorTransform& x,Vec3 camera){
 auto left=x.left,right=x.right;const Vec3 delta={x.position.x-camera.x,x.position.y-camera.y,x.position.z-camera.z};
 if(!finite(delta,64)||!finite(x.translation,32)||!finite(x.scale,16)||!std::isfinite(x.yaw)||!std::isfinite(x.pitch)||!normalize(left)||!normalize(right))return false;
 constexpr double rad=3.14159265358979323846/180.;const double yaw=std::remainder(x.yaw,360.)*rad,pitch=std::clamp(x.pitch,-90.,90.)*rad;
 const std::array<double,4> orient_y={0,std::sin(-yaw*.5),0,std::cos(yaw*.5)},orient_x={std::sin(pitch*.5),0,0,std::cos(pitch*.5)};
 // Validate all transforms before committing modifications to output.
 std::vector<Vec3> positions;positions.reserve(mesh.vertices.size());
 for(auto& v:mesh.vertices){Vec3 p{v.x-(x.centered?.5:0),v.y,v.z-(x.centered?.5:0)};
  p=rotate(p,right);p={p.x*x.scale.x,p.y*x.scale.y,p.z*x.scale.z};p=add(rotate(p,left),x.translation);p=add(rotate(rotate(p,orient_x),orient_y),delta);
  if(!finite(p,128))return false;
  positions.push_back(p);}
 for(size_t i=0;i<positions.size();++i){auto& v=mesh.vertices[i];auto p=positions[i];v.x=float(p.x);v.y=float(p.y);v.z=float(p.z);}return true;
}
void BlockActorVisuals::clear(){for(auto& e:entries_)e={};age_=0;source_=nullptr;}
ActorSkinMesh BlockActorVisuals::build(BlockState state,FullVanillaMaterials& materials,ActorSkinCatalog& actors,const ActorTransform& x,Vec3 camera,size_t max){
 ActorSkinMesh out;auto& m=out.mesh;if(!materials.has_asset(state)||materials.invisible_model(state)||materials.is_air(state))return out;
 if(source_!=&materials){clear();source_=&materials;}
 ++age_;Entry* entry=nullptr;for(auto& e:entries_)if(e.used&&e.state==state){entry=&e;break;}
 if(!entry){entry=&*std::min_element(entries_.begin(),entries_.end(),[](const auto& a,const auto& b){return a.used<b.used;});
  MeshSnapshot one;one.pos={0,0,0};one.states.assign(18u*18u*18u,0);one.states[343]=state;
  auto geometry=build_compact_mesh(one,materials.atlas(),2048,FullVanillaMaterials::style_cb,&materials,FullVanillaMaterials::tile_cb,&materials,0,FullVanillaMaterials::geometry_cb,&materials,FullVanillaMaterials::alpha_cb,&materials,FullVanillaMaterials::tint_cb,&materials,FullVanillaMaterials::uv_cb,&materials);
  if(!geometry.stats.complete||geometry.vertices.empty())return out;
  entry->state=state;entry->mesh=std::move(geometry);
 }
 entry->used=age_;const auto& model=entry->mesh;if(model.vertices.size()>max||model.vertices.size()>2048||model.vertices.size()%6)return out;
 const auto& source=materials.atlas();const unsigned side=source.side();if(side<18||source.tile_size()!=16||source.pixels().size()!=size_t(side)*side*4)return out;
 auto xy=[&](const TexturedVertex& v,unsigned& gx,unsigned& gy){const double px=v.u*side,py=(1.-v.v)*side;if(!std::isfinite(px)||!std::isfinite(py)||px<0||py<0||px>=side||py>=side)return false;gx=unsigned(px)/18;gy=unsigned(py)/18;return gx*18+17<side&&gy*18+17<side;};
 m.vertices.reserve(model.vertices.size());
 for(size_t i=0;i<model.vertices.size();i+=6){TexturedVertex face[6];for(unsigned j=0;j<6;++j)face[j]=compact_to_float(model.vertices[i+j]);
  unsigned gx,gy;if(!xy(face[0],gx,gy))return {};
  for(unsigned j=1;j<6;++j){unsigned a,b;if(!xy(face[j],a,b)||a!=gx||b!=gy)return {};}
  const unsigned sx=gx*18+1,sy=gy*18+1;ModTexturePixels pixels{};
  for(unsigned y=0;y<16;++y)std::memcpy(pixels.data()+y*64,source.pixels().data()+((sy+y)*side+sx)*4,64);
  const int bound=actors.display_tile(pixels);AtlasRect rect{};if(bound<0||!actors.atlas().find(uint32_t(bound),rect))return {};
  const double dest=actors.atlas().side();for(auto v:face){const double u=std::clamp(double(v.u)*side-sx,.5,15.5),t=std::clamp((1.-v.v)*side-sy,.5,15.5);v.u=float((rect.x+u)/dest);v.v=float(1.-(rect.y+t)/dest);m.vertices.push_back(v);}
 }
 m.stats=model.stats;if(!transform_actor_mesh(m,x,camera))return {};
 out.supported=true;out.pose_approximate=true;return out;
}
}
