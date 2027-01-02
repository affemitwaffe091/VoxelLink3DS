#include "chest_visuals.hpp"
#include <algorithm>
#include <cmath>
#include <set>
namespace mc {
namespace {
struct StateRow{uint32_t state,block;uint8_t facing;};
static constexpr StateRow rows[]={
#include "chest_state_779.inc"
};
static constexpr StateRow shulker_rows[]={
#include "shulker_state_779.inc"
};

using P=std::array<double,3>;
bool same_section(SectionPos a,SectionPos b){return !(a<b)&&!(b<a);}
bool shape(const AtlasGeometryElement& e,int from,int to){
 return e.precise_pos&&e.transformed.empty()&&e.from_q4[1]==from*16&&e.to_q4[1]==to*16;
}
P shulker_normal(unsigned face){
 P n{};if(face<2)n[1]=face==1?1:-1;else if(face<4)n[2]=face==3?1:-1;else n[0]=face==5?1:-1;return n;
}
bool half_box(const AtlasGeometryElement& e,unsigned face,bool lid){
 if(!e.precise_pos||!e.transformed.empty()||face>5)return false;
 const unsigned axis=face<2?1u:face<4?2u:0u;const bool positive=(face&1)!=0;
 const bool high=positive==lid;
 for(unsigned i=0;i<3;i++){
  const int lo=i==axis&&high?128:0,hi=i==axis&&!high?128:256;
  if(e.from_q4[i]!=lo||e.to_q4[i]!=hi)return false;
 }
 return true;
}

}
const ChestVisualModel* ChestVisualCatalog::find(BlockState s)const{
 auto it=models_.find(strip_container_visual_marker(s));return it==models_.end()?nullptr:&it->second;
}
const std::vector<AtlasGeometryElement>* ChestVisualCatalog::base(BlockState s)const{
 auto* m=find(s);return has_container_visual_marker(s)&&m?&m->base:nullptr;
}
bool ChestVisualCatalog::bind(const FullVanillaMaterials& material){
 ChestVisualCatalog next;std::set<uint32_t> tiles;
 auto register_model=[&](uint32_t state,ChestVisualModel m){
  for(auto& e:m.lid)for(auto& face:e.faces)if(face.tile){
   AtlasRect rect;if(!material.atlas().find(face.tile,rect)||rect.size!=16||face.tint_index!=0)return;
  }
  for(auto& e:m.lid)for(auto& f:e.faces)if(f.tile)tiles.insert(f.tile);
  next.models_.emplace(state,std::move(m));
 };
 for(auto row:rows){
  if(!material.approximate_dynamic(row.state))continue;
  const auto* elements=FullVanillaMaterials::geometry_cb(row.state,const_cast<FullVanillaMaterials*>(&material));
  // Only independently authored closed-box model from our VFT4 projection:
  // dynamic layer split never guessed for arbitrary resource-pack geometry.
  if(!elements||elements->size()!=3||!shape((*elements)[0],0,10)||!shape((*elements)[1],10,15)||!shape((*elements)[2],8,12))continue;
  ChestVisualModel m;m.block_type=uint16_t(row.block);m.facing=row.facing;m.base.push_back((*elements)[0]);m.lid={(*elements)[1],(*elements)[2]};
  register_model(row.state,std::move(m));
 }
 // Both authorized legacy and native projections were checked to contain
 // this exact two-half-cube proxy for all six facings. Unknown pack layouts
 // keep static geometry; never admit a guessed dynamic split.
 for(auto row:shulker_rows){
  if(!material.approximate_dynamic(row.state))continue;
  const auto* elements=FullVanillaMaterials::geometry_cb(row.state,const_cast<FullVanillaMaterials*>(&material));
  if(!elements||elements->size()!=2||!half_box((*elements)[0],row.facing,false)||!half_box((*elements)[1],row.facing,true))continue;
  ChestVisualModel m;m.block_type=uint16_t(row.block);m.facing=row.facing;m.shulker=true;
  m.base.push_back((*elements)[0]);m.lid.push_back((*elements)[1]);register_model(row.state,std::move(m));
 }
 if(next.models_.empty()||tiles.empty()||tiles.size()>784)return false;
 if(!next.atlas_.initialize(tiles.size()<=196?256:512,16))return false;
 for(auto tile:tiles){
  AtlasRect rect;if(!material.atlas().find(tile,rect))return false;
  std::array<uint8_t,1024> pixels{};
  for(unsigned y=0;y<16;y++)std::copy_n(material.atlas().pixels().data()+((rect.y+y)*material.atlas().side()+rect.x)*4,64,pixels.data()+y*64);
  if(!next.atlas_.insert(tile,pixels.data(),pixels.size()))return false;
  next.alpha_[tile]=FullVanillaMaterials::alpha_cb(tile,const_cast<FullVanillaMaterials*>(&material));
 }
 *this=std::move(next);return true;
}
bool ChestVisualCatalog::accepts(BlockState s,const BlockEvent779& event)const{
 const auto* model=find(s);return model&&event.action==1&&event.block_type==model->block_type;
}
TexturedMesh ChestVisualCatalog::build(const ChestVisualInstance& inst,double openness,Vec3 camera,const WorldLighting* lighting)const{
 TexturedMesh m;const auto* model=find(inst.state);
 if(!model||!std::isfinite(openness)||openness<0||openness>1){m.stats.complete=false;return m;}
 P origin={double(inst.pos.x)-camera.x,double(inst.pos.y)-camera.y,double(inst.pos.z)-camera.z};
 for(double d:origin)if(!std::isfinite(d)||std::abs(d)>64){m.stats.complete=false;return m;}
 const auto angle=openness*1.52;
 const double c=std::cos(angle),s=std::sin(angle);
 const double y_hinge=.625;
 auto transform=[&](P p){
  if(model->shulker){
   // Lift half a block along the exact facing and rotate about that local
   // axis. This is a presentation-only animation on the verified proxy.
   const auto n=shulker_normal(model->facing);const double angle=openness*4.71238898038469,c=std::cos(angle),s=std::sin(angle);
   P v{p[0]-.5,p[1]-.5,p[2]-.5};
   const P cross{n[1]*v[2]-n[2]*v[1],n[2]*v[0]-n[0]*v[2],n[0]*v[1]-n[1]*v[0]};
   const double dot=n[0]*v[0]+n[1]*v[1]+n[2]*v[2];
   for(unsigned i=0;i<3;i++)p[i]=.5+v[i]*c+cross[i]*s+n[i]*(dot*(1-c)+openness*.5);
  }else if(model->facing==0||model->facing==2){
   const bool north=model->facing==0;const double z_hinge=north?.9375:.0625;
   double dy=p[1]-y_hinge,dz=p[2]-z_hinge,sign=north?1.:-1.;
   p[1]=y_hinge+dy*c-dz*s*sign;p[2]=z_hinge+dy*s*sign+dz*c;
  }else{
   const bool east=model->facing==1;const double x_hinge=east?.0625:.9375;
   double dx=p[0]-x_hinge,dy=p[1]-y_hinge,sign=east?1.:-1.;
   p[0]=x_hinge+dx*c-dy*s*sign;p[1]=y_hinge+dx*s*sign+dy*c;
  }
  for(unsigned i=0;i<3;i++)p[i]+=origin[i];
  return p;
 };
 float light=1.f;if(lighting){auto v=lighting->sample(inst.pos.x,inst.pos.y+1,inst.pos.z);if(v&0x300u)light=.1f+.9f*std::max((v&0x100u)?unsigned(v&15u):0u,(v&0x200u)?unsigned(v>>4&15u):0u)/15.f;}
 std::vector<TexturedVertex> blend;
 for(const auto& e:model->lid)for(int axis=0;axis<3;axis++)for(int dir:{-1,1}){
  const auto& face=e.faces[axis*2+(dir>0)];if(!face.tile)continue;
  AtlasRect rect;if(!atlas_.find(face.tile,rect)){m.stats.complete=false;m.vertices.clear();return m;}
  P lo{},hi{};for(unsigned i=0;i<3;i++){lo[i]=e.from_q4[i]/256.;hi[i]=e.to_q4[i]/256.;}
  unsigned u=(axis+1)%3,v=(axis+2)%3;P q[4]{};
  for(auto& p:q)p[axis]=dir>0?hi[axis]:lo[axis];
  q[0][u]=q[3][u]=lo[u];q[1][u]=q[2][u]=hi[u];q[0][v]=q[1][v]=lo[v];q[2][v]=q[3][v]=hi[v];
  auto coord=[&](unsigned i){return face.precise_uv?face.uv_q4[i]/256.f:face.uv[i]/16.f;};
  auto U=[&](unsigned i){return rect.u0+(rect.u1-rect.u0)*coord(i);};
  auto V=[&](unsigned i){return 1.f-(rect.v0+(rect.v1-rect.v0)*coord(i));};
  const float us[]={U(0),U(2),U(2),U(0)},vs[]={V(3),V(3),V(1),V(1)};
  const unsigned pos[]={0,1,2,0,2,3},neg[]={0,2,1,0,3,2};
  auto alpha=alpha_.find(face.tile);
  auto& sink=(face.alpha_override==2||(alpha!=alpha_.end()&&alpha->second==AtlasAlpha::blended))?blend:m.vertices;
  const float shade=light*(e.shade?(axis==1?(dir==1?1.f:.55f):axis==0?.75f:.86f):1.f);
  for(unsigned i=0;i<6;i++){
   const unsigned k=(dir>0?pos:neg)[i],uv=(face.uv_corners>>(2*k))&3u;
   auto p=transform(q[k]);sink.push_back({float(p[0]),float(p[1]),float(p[2]),shade,shade,shade,1,us[uv],vs[uv]});
  }
  ++m.stats.quads;++m.stats.faces;
 }
 m.stats.opaque_vertices=m.vertices.size();m.vertices.insert(m.vertices.end(),blend.begin(),blend.end());return m;
}
double ChestTransitions::value(const Entry& e,uint64_t now){
 const double x=now>=e.since?std::min<uint64_t>(now-e.since,e.duration_ms)/double(e.duration_ms):0.;
 // Independent eased visual transition; server only controls open target.
 const double t=x*x*(3.-2.*x);return e.from+(e.target-e.from)*t;
}
bool ChestTransitions::event(const ChestVisualCatalog& cat,BlockState s,const BlockEvent779& event,uint64_t now){
 if(!cat.accepts(s,event))return false;
 const auto* model=cat.find(s);if(!model)return false;
 auto key=chest_key(event.pos);auto it=entries_.find(key);const bool open=event.value>0;
 // Vanilla shulker action1 value 0 closes, 1 starts opening; additional
 // openers retain the current transition. Do not invent a missing event.
 if(model->shulker&&event.value>1)return it!=entries_.end()&&it->second.instance.state==s;
 const uint16_t duration=model->shulker?500:260;
 if(it==entries_.end()){
  if(!open||entries_.size()>=capacity)return false;
  entries_.emplace(key,Entry{{event.pos,s},0.,1.,now,false,duration});return true;
 }
 auto& e=it->second;
 if(e.instance.state!=s){e={{event.pos,s},0.,double(open),now,false,duration};return true;}
 if(e.target==double(open))return true;
 e.from=value(e,now);e.target=double(open);e.since=now;return true;
}
std::vector<SectionPos> ChestTransitions::update(uint64_t now,bool available){
 std::vector<SectionPos> changed;
 for(auto& row:entries_){
  auto& e=row.second;bool want=available&&(e.target>0.||value(e,now)>.0001);
  if(want==e.flagged)continue;
  e.flagged=want;
  const auto p=e.instance.pos;auto sec=section_position(p.x,p.y,p.z);
  if(std::none_of(changed.begin(),changed.end(),[&](auto q){return same_section(q,sec);}))changed.push_back(sec);
 }
 return changed;
}
std::vector<SectionPos> ChestTransitions::forget_invalid(const World& world){
 std::vector<SectionPos> changed;
 for(auto it=entries_.begin();it!=entries_.end();){
  const auto& e=it->second;const auto p=e.instance.pos;auto sec=section_position(p.x,p.y,p.z);
  if(world.has_section(sec)&&world.block(p.x,p.y,p.z)==e.instance.state){++it;continue;}
  if(e.flagged&&world.has_section(sec))changed.push_back(sec);
  it=entries_.erase(it);
 }
 return changed;
}
std::vector<ChestVisualInstance> ChestTransitions::for_section(SectionPos sec)const{
 std::vector<ChestVisualInstance> out;
 for(auto& row:entries_){const auto& e=row.second;const auto p=e.instance.pos;if(e.flagged&&same_section(section_position(p.x,p.y,p.z),sec))out.push_back(e.instance);}
 return out;
}
double ChestTransitions::openness(ChestVisualInstance inst,uint64_t now)const{
 auto it=entries_.find(chest_key(inst.pos));return it!=entries_.end()&&it->second.instance.state==inst.state?value(it->second,now):0.;
}
void ChestTransitions::erase_retired(const std::vector<ChestVisualInstance>& resident){
 for(auto it=entries_.begin();it!=entries_.end();){
  const auto& e=it->second;
  if(e.target==0&&!e.flagged&&std::none_of(resident.begin(),resident.end(),[&](const auto& v){return chest_key(v.pos)==it->first;}))it=entries_.erase(it);
  else ++it;
 }
}
bool mark_chest_snapshot(MeshSnapshot& snapshot,const std::vector<ChestVisualInstance>& instances){
 if(!snapshot.valid()||instances.size()>ChestTransitions::capacity)return false;
 // Validate the entire list before mutating, no unknown state IDs can be
 // introduced into a worker snapshot.
 for(const auto& e:instances){
  auto p=e.pos;if(!same_section(section_position(p.x,p.y,p.z),snapshot.pos))return false;
  int x=p.x-snapshot.pos.x*16,y=p.y-snapshot.pos.y*16,z=p.z-snapshot.pos.z*16;
  const size_t i=(size_t(y+1)*18+z+1)*18+x+1;
  if(i>=snapshot.states.size()||snapshot.states[i]!=e.state||(e.state&chest_visual_marker))return false;
 }
 for(const auto& e:instances){auto p=e.pos;int x=p.x-snapshot.pos.x*16,y=p.y-snapshot.pos.y*16,z=p.z-snapshot.pos.z*16;
  snapshot.states[(size_t(y+1)*18+z+1)*18+x+1]|=chest_visual_marker;
 }
 return true;
}
}
