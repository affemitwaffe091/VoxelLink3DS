#include "crack_art.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>
namespace mc {
bool CrackArtCatalog::load(std::istream& in,uint32_t protocol){char h[9];if(protocol!=779||!in.read(h,9)||std::memcmp(h,"VCR1",4)||uint8_t(h[4])!=11||uint8_t(h[5])!=3||h[6]||h[7]||h[8]!=10)return false;
 std::vector<ModTexturePixels> next(10);for(auto& stage:next)if(!in.read(reinterpret_cast<char*>(stage.data()),stage.size()))return false;if(in.peek()!=EOF||in.bad())return false;stages_.swap(next);return true;
}
TexturedMesh build_crack_overlay(const WorldQuery& world,const BlockHit& hit,unsigned stage,const TextureAtlas& atlas,Vec3 camera,size_t limit){
 TexturedMesh out;AtlasRect rect{};if(stage>9||limit<36||limit>576||!atlas.find(stage,rect)||!std::isfinite(camera.x)||!std::isfinite(camera.y)||!std::isfinite(camera.z))return out;
 std::vector<OutlineEdge> edges(16*12);const size_t n=block_outline(world,hit,edges.data(),edges.size());if(!n||n%12||n/12*36>limit)return out;
 auto v=[](Vec3 p,unsigned k){return k==0?p.x:k==1?p.y:p.z;};const double block[]={double(hit.block.x),double(hit.block.y),double(hit.block.z)},eye[]={camera.x,camera.y,camera.z};
 for(size_t i=0;i<n;i+=12){std::array<double,3> lo{{1e30,1e30,1e30}},hi{{-1e30,-1e30,-1e30}};for(size_t e=i;e<i+12;++e)for(auto p:{edges[e].from,edges[e].to})for(unsigned k=0;k<3;++k){const auto x=v(p,k);if(!std::isfinite(x)||std::abs(x-eye[k])>64)return {};lo[k]=std::min(lo[k],x);hi[k]=std::max(hi[k],x);}
  for(unsigned axis=0;axis<3;++axis)for(int side:{-1,1}){const unsigned u=(axis+1)%3,w=(axis+2)%3;std::array<double,3> q[4]{};for(auto& p:q)p[axis]=(side>0?hi[axis]+.001:lo[axis]-.001);
   q[0][u]=q[3][u]=lo[u];q[1][u]=q[2][u]=hi[u];q[0][w]=q[1][w]=lo[w];q[2][w]=q[3][w]=hi[w];
   const unsigned face[]={0,1,2,0,2,3};for(unsigned j:face){const auto& p=q[j];double a=0,b=0;
    if(axis==0){a=p[2]-block[2];if(side>0)a=1-a;b=p[1]-block[1];}
    else if(axis==1){a=p[0]-block[0];b=p[2]-block[2];if(side>0)b=1-b;}
    else{a=p[0]-block[0];if(side<0)a=1-a;b=p[1]-block[1];}
    const float s=rect.u0+float(std::clamp(a,0.,1.))*(rect.u1-rect.u0),t=1.f-rect.v1+float(std::clamp(b,0.,1.))*(rect.v1-rect.v0);
    out.vertices.push_back({float(p[0]-eye[0]),float(p[1]-eye[1]),float(p[2]-eye[2]),1,1,1,1,s,t});}
   ++out.stats.quads;++out.stats.faces;
  }
 }
 return out;
}
void append_remote_crack_overlays(const WorldQuery& world,const std::vector<ObservedCrackTarget>& events,const TextureAtlas& atlas,Vec3 camera,uint64_t now,const BlockPos* skip,TexturedMesh& out,size_t limit){
 if(!world.block||events.size()>128||limit>2048||out.vertices.size()>limit)return;
 using Key=std::tuple<int32_t,int32_t,int32_t>;struct Candidate{BlockPos pos{};unsigned stage=0;double distance=0;};std::map<Key,Candidate> targets;
 for(const auto& e:events){if(e.stage>9||now<e.observed_ms||now-e.observed_ms>20000||(skip&&skip->x==e.pos.x&&skip->y==e.pos.y&&skip->z==e.pos.z))continue;
  const double x=double(e.pos.x)+.5-camera.x,y=double(e.pos.y)+.5-camera.y,z=double(e.pos.z)+.5-camera.z,d=x*x+y*y+z*z;if(!std::isfinite(d)||d>24*24)continue;
  auto key=std::make_tuple(e.pos.x,e.pos.y,e.pos.z);auto row=targets.find(key);if(row==targets.end())targets.emplace(key,Candidate{e.pos,e.stage,d});else row->second.stage=std::max(row->second.stage,e.stage);
 }
 std::vector<Candidate> ordered;ordered.reserve(targets.size());for(auto& x:targets)ordered.push_back(x.second);std::stable_sort(ordered.begin(),ordered.end(),[](auto& a,auto& b){return a.distance<b.distance;});unsigned rendered=0;
 for(const auto& e:ordered){if(rendered>=8||out.vertices.size()+36>limit)break;const auto cell=world.block(world.context,e.pos.x,e.pos.y,e.pos.z);if(!cell.loaded||!cell.selectable)continue;
  BlockHit hit;hit.hit=true;hit.block=e.pos;hit.state=cell.state;auto mesh=build_crack_overlay(world,hit,e.stage,atlas,camera,std::min<size_t>(576,limit-out.vertices.size()));if(mesh.vertices.empty())continue;
  out.vertices.insert(out.vertices.end(),mesh.vertices.begin(),mesh.vertices.end());out.stats.quads+=mesh.stats.quads;out.stats.faces+=mesh.stats.faces;++rendered;
 }
}

}
