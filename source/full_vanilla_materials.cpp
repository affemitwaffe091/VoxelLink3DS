#include "full_vanilla_materials.hpp"
#include <array>
#include <algorithm>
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
  if(!u8(in,flags)||!u8(in,n)||flags>(v4?15:7)||n>64||n>65536-total_elements)return false;
  total_elements+=n;
  if(i<2){if(n||flags!=(i==0?1:0))return false;}
  else if(!n||!(flags&1))return false;
  m.style={1,1,1,1,bool(flags&1),bool(flags&2),false,false};
  m.cube=flags&4;m.approx_dynamic=flags&8;if((m.cube&&n!=1)||(m.approx_dynamic&&(m.cube||m.style.occludes)))return false;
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
 for(auto id:f.states_)if(f.materials_[id].approx_dynamic)++f.stats_.approximate_dynamic;
 f.stats_.states=ns;f.stats_.materials=nm;f.stats_.tiles=nt;
 *this=std::move(f);return true;
}
const FullVanillaMaterials::Material& FullVanillaMaterials::material(BlockState s)const{
 static const Material fallback{{1,1,1,1,true,false,false},false,{}};
 if(materials_.empty())return fallback;
 return materials_[s<states_.size()?states_[s]:0];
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
 auto& f=*static_cast<FullVanillaMaterials*>(p);if(s>=f.biome_kinds_.size())return BiomeTintKind::none;
 if(index==255){auto& m=f.material(s);if(!m.cube||axis<0||axis>=3||(dir!=1&&dir!=-1))return BiomeTintKind::none;index=m.elements[0].faces[axis*2+(dir>0)].tint_index;}
 return index?BiomeTintKind(f.biome_kinds_[s]):BiomeTintKind::none;
}
std::uint8_t FullVanillaMaterials::uv_cb(BlockState s,int axis,int dir,void* p){auto& m=static_cast<FullVanillaMaterials*>(p)->material(s);return m.cube&&axis>=0&&axis<3&&(dir==1||dir==-1)?m.elements[0].faces[axis*2+(dir>0)].uv_corners:0xe4;}
}
