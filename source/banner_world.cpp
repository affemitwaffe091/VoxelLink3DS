#include "banner_world.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
using P=std::array<double,3>;
P sub(P a,P b){for(unsigned j=0;j<3;j++)a[j]-=b[j];return a;}
P mul(P a,double k){for(auto& x:a)x*=k;return a;}
double dot(P a,P b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
P cross(P a,P b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
struct Face{std::array<P,4> q{};P n{};int dir=0;double area=0;};
bool cloth_face(const AtlasGeometryElement& e,P wanted,Face& face){
 if(!e.precise_pos||(!e.transformed.empty()&&e.transformed.size()!=24))return false;
 for(int axis=0;axis<3;++axis)for(int dir:{-1,1}){
  unsigned f=axis*2+(dir>0);if(!e.faces[f].tile)continue;
  const unsigned u=(axis+1)%3,v=(axis+2)%3;std::array<P,4> q{};
  P lo{},hi{};for(unsigned i=0;i<3;i++){lo[i]=e.from_q4[i]/256.;hi[i]=e.to_q4[i]/256.;}
  for(auto& p:q)p[axis]=dir>0?hi[axis]:lo[axis];
  q[0][u]=q[3][u]=lo[u];q[1][u]=q[2][u]=hi[u];q[0][v]=q[1][v]=lo[v];q[2][v]=q[3][v]=hi[v];
  if(!e.transformed.empty())for(unsigned i=0;i<4;i++)for(unsigned j=0;j<3;j++)q[i][j]=e.transformed[f*4+i][j]/256.;
  auto n=mul(cross(sub(q[1],q[0]),sub(q[3],q[0])),dir);double area=std::sqrt(dot(n,n));
  if(area<.6||area<=face.area)continue;
  n=mul(n,1./area);if(std::abs(n[1])>.03||dot(n,wanted)<.8)continue;
  face={q,n,dir,area};
 }
 return face.area>0;
}
void emit(TexturedMesh& m,const Face& face,const AtlasRect& rect,const BannerWorldInput& input){
 const P right={face.n[2],0,-face.n[0]};double minx=dot(face.q[0],right),maxx=minx,miny=face.q[0][1],maxy=miny;
 for(auto q:face.q){minx=std::min(minx,dot(q,right));maxx=std::max(maxx,dot(q,right));miny=std::min(miny,q[1]);maxy=std::max(maxy,q[1]);}
 const int pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};auto* order=face.dir>0?pos:neg;
 for(unsigned i=0;i<6;i++){
  const auto q=face.q[order[i]];const float u=dot(q,right)>(minx+maxx)*.5?rect.u1:rect.u0;
  const float v=1.f-(q[1]>(miny+maxy)*.5?rect.v0:rect.v1);
  m.vertices.push_back({float(input.x+q[0]+face.n[0]*.003),float(input.y+q[1]+face.n[1]*.003),float(input.z+q[2]+face.n[2]*.003),1,1,1,1,u,v});
 }
 ++m.stats.quads;++m.stats.faces;
}
}
BannerWorldBatch build_banner_world_batch(const BannerPatternCatalog& patterns,const BannerDyeTable& dyes,BannerTileCache& cache,const BannerWorldInput* inputs,size_t count,size_t max){
 BannerWorldBatch result;
 max=std::min<size_t>(max,16);
 if((!inputs&&count)||!patterns.has_back()||!max||count>4096||!result.atlas.initialize(128,16)){result.held=count;result.mesh.stats.complete=false;return result;}
 for(size_t i=0;i<count;++i){
  auto& in=inputs[i];
  const auto* dye=dyes.dye(in.state);int facing=dyes.facing(in.state);
  if(result.rendered>=max||!dye||facing<0||!in.visual||!in.visual->present||in.visual->patterns.empty()||!in.geometry||in.geometry->empty()||
     !std::isfinite(in.x)||!std::isfinite(in.y)||!std::isfinite(in.z)||std::abs(in.x)>64||std::abs(in.y)>64||std::abs(in.z)>64){++result.held;continue;}
  // Existing static-banner projector declares first element as cloth.
  // Never infer arbitrary block models from appearance alone.
  const auto& cloth=in.geometry->front();const double a=facing*3.14159265358979323846/8.;
  P wanted={-std::sin(a),0,std::cos(a)};Face front,back;
  if(!cloth_face(cloth,wanted,front)||!cloth_face(cloth,mul(wanted,-1),back)){++result.held;continue;}
  BannerTile front_tile{},back_tile{};
  if(cache.resolve_side(patterns,dye,*in.visual,false,front_tile)!=BannerComposeStatus::ok||cache.resolve_side(patterns,dye,*in.visual,true,back_tile)!=BannerComposeStatus::ok){++result.held;continue;}
  const auto id=uint32_t(result.rendered*2);AtlasRect f,b;
  if(!result.atlas.insert(id,front_tile.data(),front_tile.size())||!result.atlas.insert(id+1,back_tile.data(),back_tile.size())||!result.atlas.find(id,f)||!result.atlas.find(id+1,b)){
   result.mesh.vertices.clear();result.mesh.stats.complete=false;result.rendered=0;result.held=count;return result;
  }
  emit(result.mesh,front,f,in);emit(result.mesh,back,b,in);++result.rendered;
 }
 result.mesh.stats.opaque_vertices=result.mesh.vertices.size();return result;
}
}
