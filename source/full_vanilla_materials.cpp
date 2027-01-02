#include "full_vanilla_materials.hpp"
#include <array>
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
bool u8(std::istream& s,std::uint8_t& v){int x=s.get();if(x<0)return false;v=std::uint8_t(x);return true;}
bool u16(std::istream& s,std::uint16_t& v){std::uint8_t a,b;if(!u8(s,a)||!u8(s,b))return false;v=std::uint16_t(a|(unsigned(b)<<8));return true;}
bool u32(std::istream& s,std::uint32_t& v){std::uint16_t a,b;if(!u16(s,a)||!u16(s,b))return false;v=std::uint32_t(a)|(std::uint32_t(b)<<16);return true;}
bool corners(std::uint8_t c){unsigned used=0;for(int i=0;i<4;i++){auto k=(c>>(2*i))&3u;if(used&(1u<<k))return false;used|=1u<<k;}return true;}
}
bool FullVanillaMaterials::load(std::istream& in,std::uint32_t expected){
 char h[4];std::uint32_t version,ns,nm,nt;
 if(!expected||!in.read(h,4)||h[0]!='V'||h[1]!='F'||h[2]!='T'||(h[3]!='1'&&h[3]!='2'&&h[3]!='3'&&h[3]!='4')||!u32(in,version)||version!=expected||!u32(in,ns)||!u32(in,nm)||!u32(in,nt)||!ns||ns>65536||nm<2||nm>65535||!nt||nt>3136)return false;
 const bool precise=h[3]!='1',pos_precise=h[3]=='3'||h[3]=='4',v4=h[3]=='4';
 FullVanillaMaterials f;f.precise_positions_=pos_precise;
 f.states_.resize(ns);
 for(auto& id:f.states_){if(!u16(in,id)||id>=nm)return false;if(id==0)++f.stats_.unknown;else if(id==1)++f.stats_.air;else ++f.stats_.bound;}
 if(f.states_[0]!=1)return false;
 f.materials_.resize(nm);
 std::size_t total_elements=0;
 for(unsigned i=0;i<nm;++i){
  auto& m=f.materials_[i];std::uint8_t flags,n;
  if(!u8(in,flags)||!u8(in,n)||flags>(v4?16:7)||n>64||n>65536-total_elements)return false;
  total_elements+=n;
  if(i<2){if(n||flags!=(i==0?1:0))return false;}
  else if(flags==16){if(n||!v4)return false;}
  else if(!n||!(flags&1))return false;
  m.style={1,1,1,1,bool(flags&1),bool(flags&2),false,false};
  m.cube=flags&4;m.approx_dynamic=flags&8;m.invisible=flags==16;if((m.cube&&n!=1)||(m.approx_dynamic&&(m.cube||m.style.occludes)))return false;
  m.elements.resize(n);
  bool blended=false,nonblend=false;
  for(auto& e:m.elements){
   if(pos_precise){
    e.precise_pos=true;unsigned flat=0;
    auto pos=[&](std::int16_t& v){std::uint16_t raw;if(!u16(in,raw))return false;
     const int n=raw>=32768?int(raw)-65536:raw;
     if(n<(v4?-256:0)||n>(v4?512:256))return false;
     v=std::int16_t(n);e.overhang|=n<0||n>256;return true;};
    for(auto& v:e.from_q4)if(!pos(v))return false;
    for(auto& v:e.to_q4)if(!pos(v))return false;
    for(int a=0;a<3;++a){if(e.from_q4[a]>e.to_q4[a])return false;flat+=e.from_q4[a]==e.to_q4[a];e.from[a]=std::uint8_t(std::clamp<int>(e.from_q4[a]/16,0,16));e.to[a]=std::uint8_t(std::clamp<int>(e.to_q4[a]/16,0,16));}
    if(flat>1)return false;
   }else{
    for(auto& v:e.from)if(!u8(in,v)||v>16)return false;
    for(auto& v:e.to)if(!u8(in,v)||v>16)return false;
    for(int a=0;a<3;++a)if(e.from[a]>=e.to[a])return false;
   }
   if(precise){std::uint8_t shade;if(!u8(in,shade)||shade>1)return false;e.shade=shade!=0;}
   std::uint8_t transformed=0;if(v4&&(!u8(in,transformed)||transformed>1))return false;
   for(auto& face:e.faces){
    std::uint16_t tile;std::uint8_t cull,alpha,tint;
    if(!u16(in,tile)||tile>=nt)return false;
    face.tile=tile;
    if(precise){for(auto& v:face.uv_q4)if(!u16(in,v)||v>256)return false;
     face.precise_uv=true;for(int k=0;k<4;++k)face.uv[k]=std::uint8_t(face.uv_q4[k]/16);
    }else for(auto& v:face.uv)if(!u8(in,v)||v>16)return false;
    if(!u8(in,face.uv_corners)||!u8(in,cull)||!u8(in,alpha)||!u8(in,tint)||cull>2||alpha>2||tint>2)return false;
    if(tile&&(!corners(face.uv_corners)||(precise?(face.uv_q4[0]>=face.uv_q4[2]||face.uv_q4[1]>=face.uv_q4[3]):(face.uv[0]>=face.uv[2]||face.uv[1]>=face.uv[3]))))return false;
    face.cull=cull!=0;face.self_cull=cull==2;face.alpha_override=alpha;face.tint_index=tint;
    if(tile){blended|=alpha==2;nonblend|=alpha!=2;}
   }
   if(transformed){
    e.transformed.resize(24);for(auto& q:e.transformed)for(auto& v:q){std::uint16_t raw;if(!u16(in,raw))return false;int n=raw>=32768?int(raw)-65536:raw;if(n< -256||n>512)return false;v=std::int16_t(n);e.overhang|=n<0||n>256;}
    for(unsigned f=0;f<6;f++)if(e.faces[f].tile){
      if(e.faces[f].cull)return false;
      auto* q=e.transformed.data()+f*4;
      int a[3],b[3];for(int i=0;i<3;i++){a[i]=q[1][i]-q[0][i];b[i]=q[3][i]-q[0][i];}
      if(a[1]*b[2]-a[2]*b[1]==0&&a[2]*b[0]-a[0]*b[2]==0&&a[0]*b[1]-a[1]*b[0]==0)return false;
    }
   }
  }
  if(m.cube){auto& e=m.elements[0];if(!e.shade||!e.transformed.empty()||e.overhang)return false;if(pos_precise?(e.from_q4!=std::array<std::int16_t,3>{0,0,0}||e.to_q4!=std::array<std::int16_t,3>{256,256,256}):(e.from!=std::array<std::uint8_t,3>{0,0,0}||e.to!=std::array<std::uint8_t,3>{16,16,16}))return false;
   for(auto& face:e.faces)if(!face.tile||!face.cull||(precise?face.uv_q4!=std::array<std::uint16_t,4>{0,0,256,256}:face.uv!=std::array<std::uint8_t,4>{0,0,16,16}))return false;
   // Mixed alpha cube must use explicit geometry to preserve per-face passes.
   if(blended&&nonblend)m.cube=false;
   else m.style.blended=blended;
  }
  if(m.style.occludes&&(!m.cube||blended))return false;
  m.style.merge=m.style.occludes&&m.cube&&!m.style.blended;
 }
 if(!f.atlas_.initialize(nt<=196?256:nt<=784?512:1024,16))return false;
 f.alpha_.resize(nt);
 std::array<std::uint8_t,1024> pixel{};
 for(unsigned i=0;i<nt;++i){
  if(!in.read(reinterpret_cast<char*>(pixel.data()),pixel.size())||!f.atlas_.insert(i,pixel.data(),pixel.size()))return false;
  auto alpha=AtlasAlpha::opaque;
  for(std::size_t j=3;j<pixel.size();j+=4){if(pixel[j]&&pixel[j]!=255){alpha=AtlasAlpha::blended;break;}if(!pixel[j])alpha=AtlasAlpha::cutout;}
  f.alpha_[i]=alpha;
 }
 if(in.peek()!=EOF||in.bad())return false;
 for(auto id:f.states_){if(f.materials_[id].approx_dynamic)++f.stats_.approximate_dynamic;if(f.materials_[id].invisible)++f.stats_.invisible_model;}
 f.stats_.states=ns;f.stats_.materials=nm;f.stats_.tiles=nt;
 *this=std::move(f);return true;
}
const FullVanillaMaterials::Material& FullVanillaMaterials::material(BlockState s)const{
 static const Material fallback{{1,1,1,1,true,false,false},false,{}};
 if(materials_.empty())return fallback;
 if((s&0xf0000000u)==0x10000000u||(s&0xf0000000u)==external_alias_tag){auto ext=external_.find(s);if(ext!=external_.end())return ext->second.model;}
 if((s&0xf0000000u)==weighted_alias_tag){auto index=s&0x0fffffffu;if(index<weighted_aliases_.size())return materials_[weighted_aliases_[index].material];}
 return materials_[s<states_.size()?states_[s]:0];
}
BlockState FullVanillaMaterials::base_state(BlockState s)const{
 if((s&0xf0000000u)==external_alias_tag){auto index=s&0x0fffffffu;if(index<external_alias_base_.size())return external_alias_base_[index];}
 if((s&0xf0000000u)==weighted_alias_tag){auto index=s&0x0fffffffu;if(index<weighted_aliases_.size())return weighted_aliases_[index].base;}
 return s;
}
bool FullVanillaMaterials::has_asset(BlockState s)const{s=base_state(s);return (s<states_.size()&&states_[s]>=2)||external_.count(s)!=0;}
bool FullVanillaMaterials::load_weighted_variants(std::istream& in,uint32_t expected){
 char h[4];uint32_t proto,states,count;
 if(states_.empty()||!expected||!in.read(h,4)||std::memcmp(h,"VWW1",4)||!u32(in,proto)||proto!=expected||!u32(in,states)||states!=states_.size()||!u32(in,count)||count>4096)return false;
 std::vector<uint16_t> index(states,0xffff);std::vector<WeightedRow> rows;std::vector<WeightedAlias> aliases;rows.reserve(count);
 auto safe=[&](uint16_t id){
   if(id<2||id>=materials_.size())return false;
   auto& m=materials_[id];
   if(m.approx_dynamic||m.invisible||m.elements.empty())return false;
   if(m.cube){if(!m.style.occludes||m.style.blended||m.elements.size()!=1)return false;
     for(auto& face:m.elements[0].faces)if(!face.tile||face.tile>=alpha_.size()||alpha_[face.tile]!=AtlasAlpha::opaque||face.alpha_override!=0)return false;
   }else{if(m.style.occludes)return false;for(auto& e:m.elements)for(auto& face:e.faces)if(face.self_cull)return false;}
   return true;};
 for(uint32_t n=0;n<count;++n){uint32_t state;uint8_t choices;
  if(!u32(in,state)||state>=states||index[state]!=0xffff||!safe(states_[state])||!u8(in,choices)||choices<2||choices>16)return false;
  WeightedRow row;std::vector<uint16_t> seen;bool includes_base=false;
  for(unsigned j=0;j<choices;++j){uint16_t material_id,w;if(!u16(in,material_id)||!u16(in,w)||!w||!safe(material_id)||std::find(seen.begin(),seen.end(),material_id)!=seen.end())return false;
   auto& m=materials_[material_id];auto& base=materials_[states_[state]];
   if(m.cube!=base.cube||m.style.occludes!=base.style.occludes)return false;
   if(m.cube)for(unsigned face=0;face<6;++face)if(m.elements[0].faces[face].tint_index!=base.elements[0].faces[face].tint_index)return false;
   seen.push_back(material_id);row.total+=w;BlockState visual=state;
   if(material_id==states_[state])includes_base=true;else{if(aliases.size()>=65536)return false;visual=weighted_alias_tag|uint32_t(aliases.size());aliases.push_back({material_id,state});}
   row.choices.push_back({visual,w});
  }
  if(!includes_base)return false;
  index[state]=uint16_t(rows.size());rows.push_back(std::move(row));
 }
 if(in.peek()!=EOF||in.bad())return false;
 weighted_index_.swap(index);weighted_.swap(rows);weighted_aliases_.swap(aliases);return true;
}
unsigned FullVanillaMaterials::apply_weighted_variants(MeshSnapshot& snapshot)const{
 if((weighted_.empty()&&external_weighted_.empty())||!snapshot.valid())return 0;
 unsigned changed=0;
 auto mix=[](uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);};
 for(int y=0;y<16;++y)for(int z=0;z<16;++z)for(int x=0;x<16;++x){auto& state=snapshot.states[(size_t(y+1)*18+size_t(z+1))*18+size_t(x+1)];
  const bool vanilla=state<weighted_index_.size()&&weighted_index_[state]!=0xffff;const auto external=(state&0xf0000000u)==0x10000000u&&!external_weighted_.empty()?external_weighted_.find(state):external_weighted_.end();if(!vanilla&&external==external_weighted_.end())continue;
  // Stable independent coordinate hash. Not the proprietary client RNG.
  uint64_t wx=uint64_t(int64_t(snapshot.pos.x)*16+x),wy=uint64_t(int64_t(snapshot.pos.y)*16+y),wz=uint64_t(int64_t(snapshot.pos.z)*16+z);
  uint64_t seed=mix(wx+0x9e3779b97f4a7c15ULL)^mix(wy+0xd1b54a32d192ed03ULL)^mix(wz+0x94d049bb133111ebULL)^mix(state);
  if(vanilla){const auto& row=weighted_[weighted_index_[state]];uint32_t choice=uint32_t(mix(seed)%row.total);for(const auto& option:row.choices){if(choice<option.weight){if(state!=option.visual){state=option.visual;++changed;}break;}choice-=option.weight;}}
  else{const auto& row=external->second;uint64_t choice=mix(seed)%row.total;for(const auto& option:row.choices){if(choice<option.weight){if(state!=option.visual){state=option.visual;++changed;}break;}choice-=option.weight;}}

 }
 return changed;
}
bool FullVanillaMaterials::load_flow_sprites(std::istream& in,uint32_t expected){
 char h[4];uint32_t protocol;uint8_t n;
 if(!expected||!atlas_.side()||flow_[0].tile||!in.read(h,4)||h[0]!='V'||h[1]!='F'||h[2]!='F'||h[3]!='1'||!u32(in,protocol)||protocol!=expected||!u8(in,n)||n!=2||atlas_.capacity()-atlas_.count()<2)return false;
 std::array<FlowSprite,2> next{};
 for(unsigned i=0;i<2;++i){
  auto& f=next[i];uint8_t cells,steps;if(!u8(in,cells)||!cells||cells>64||!u8(in,steps)||!steps||steps>128)return false;
  f.steps.resize(steps);f.frames.resize(cells);
  for(auto& step:f.steps){if(!u8(in,step.index)||step.index>=cells||!u16(in,step.duration)||!step.duration||step.duration>1200)return false;f.total+=step.duration;}
  for(auto& frame:f.frames){
   if(!in.read(reinterpret_cast<char*>(frame.data()),frame.size()))return false;
   // Water is explicitly blended; lava must remain fully opaque in all frames.
   if(i==1)for(size_t k=3;k<frame.size();k+=4)if(frame[k]!=255)return false;
  }
 }
 if(in.peek()!=EOF||in.bad())return false;
 TextureAtlas atlas=atlas_;auto alpha=alpha_;
 for(unsigned i=0;i<2;++i){
  auto& f=next[i];if(alpha.size()>=65535)return false;
  f.tile=uint16_t(alpha.size());auto& first=f.frames[f.steps[0].index];
  if(!atlas.insert(f.tile,first.data(),first.size()))return false;
  alpha.push_back(i==0?AtlasAlpha::blended:AtlasAlpha::opaque);
 }
 atlas_=std::move(atlas);alpha_=std::move(alpha);flow_=std::move(next);stats_.tiles=alpha_.size();return true;
}
uint16_t FullVanillaMaterials::flow_tile(FluidKind k)const{
 return k==FluidKind::water?flow_[0].tile:k==FluidKind::lava?flow_[1].tile:0;
}
bool FullVanillaMaterials::flow_frame(FluidKind k,uint64_t tick,uint8_t& index,const uint8_t*& rgba)const{
 if(!flow_tile(k))return false;
 const auto& f=flow_[k==FluidKind::water?0:1];auto t=tick%f.total;
 for(auto step:f.steps){if(t<step.duration){index=step.index;rgba=f.frames[index].data();return true;}t-=step.duration;}
 return false;
}
BlockStyle FullVanillaMaterials::style(BlockState s)const{return material(s).style;}
BlockStyle FullVanillaMaterials::style_cb(BlockState s,void* p){return static_cast<FullVanillaMaterials*>(p)->style(s);}
std::uint32_t FullVanillaMaterials::tile_cb(BlockState s,int axis,int dir,void* p){auto& m=static_cast<FullVanillaMaterials*>(p)->material(s);return m.cube&&axis>=0&&axis<3&&(dir==1||dir==-1)?m.elements[0].faces[axis*2+(dir>0)].tile:0;}
const std::vector<AtlasGeometryElement>* FullVanillaMaterials::geometry_cb(BlockState s,void* p){auto& m=static_cast<FullVanillaMaterials*>(p)->material(s);return !m.cube&&!m.elements.empty()?&m.elements:nullptr;}
AtlasAlpha FullVanillaMaterials::alpha_cb(std::uint32_t t,void* p){auto& a=static_cast<FullVanillaMaterials*>(p)->alpha_;return t<a.size()?a[t]:AtlasAlpha::opaque;}
AtlasFaceTint FullVanillaMaterials::tint_cb(BlockState s,int axis,int dir,void* p){auto& m=static_cast<FullVanillaMaterials*>(p)->material(s);return m.cube&&axis>=0&&axis<3&&(dir==1||dir==-1)&&m.elements[0].faces[axis*2+(dir>0)].tint_index?AtlasFaceTint{145,194,88}:AtlasFaceTint{255,255,255};}
bool FullVanillaMaterials::load_biome_kinds(std::istream& in,std::uint32_t expected){
 char h[4];std::uint32_t v,n;if(states_.empty()||!expected||!in.read(h,4)||h[0]!='V'||h[1]!='T'||h[2]!='K'||h[3]!='1'||!u32(in,v)||v!=expected||!u32(in,n)||n!=states_.size())return false;
 std::vector<std::uint8_t> next(n);for(auto& kind:next)if(!u8(in,kind)||kind>4)return false;
 if(in.peek()!=EOF||in.bad())return false;
 biome_kinds_.swap(next);return true;
}
BiomeTintKind FullVanillaMaterials::biome_kind_cb(BlockState s,int axis,int dir,std::uint8_t index,void* p){
 auto& f=*static_cast<FullVanillaMaterials*>(p);auto original=f.base_state(s);if(original>=f.biome_kinds_.size())return BiomeTintKind::none;
 if(index==255){auto& m=f.material(s);if(!m.cube||axis<0||axis>=3||(dir!=1&&dir!=-1))return BiomeTintKind::none;index=m.elements[0].faces[axis*2+(dir>0)].tint_index;}
 return index?BiomeTintKind(f.biome_kinds_[original]):BiomeTintKind::none;
}
std::uint8_t FullVanillaMaterials::uv_cb(BlockState s,int axis,int dir,void* p){auto& m=static_cast<FullVanillaMaterials*>(p)->material(s);return m.cube&&axis>=0&&axis<3&&(dir==1||dir==-1)?m.elements[0].faces[axis*2+(dir>0)].uv_corners:0xe4;}
}
