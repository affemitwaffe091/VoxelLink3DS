#include "full_vanilla_materials.hpp"
#include "mod_material.hpp"
#include <algorithm>
#include <cstring>
#include <set>
namespace mc {
namespace {
constexpr size_t max_external_states=4096,max_external_elements=8192;
constexpr size_t external_budget=4*1024*1024;
constexpr size_t external_bytes(size_t states,size_t elements,size_t tiles,size_t transformed){return states*(128+sizeof(std::vector<AtlasGeometryElement>))+elements*sizeof(AtlasGeometryElement)+tiles*(18*18*4+64)+transformed*sizeof(std::array<int16_t,3>);}
bool native_id(BlockState state){return (state&0xf0000000u)==0x10000000u;}
AtlasAlpha alpha_of(const std::array<uint8_t,1024>& rgba){auto a=AtlasAlpha::opaque;for(size_t i=3;i<rgba.size();i+=4){if(rgba[i]&&rgba[i]!=255)return AtlasAlpha::blended;if(!rgba[i])a=AtlasAlpha::cutout;}return a;}
bool allowed_fluid(FluidKind kind){return kind==FluidKind::unknown||kind==FluidKind::open||kind==FluidKind::solid||kind==FluidKind::complex||kind==FluidKind::waterlogged_bottom_slab||kind==FluidKind::waterlogged_top_slab;}
}
bool FullVanillaMaterials::bind_native_mod_materials(const ModMaterialAtlas& source,const std::vector<NativeModMaterialBinding>& bindings){
 if(materials_.empty()||!precise_positions_||atlas_.tile_size()!=16||alpha_.size()!=atlas_.count()||source.atlas().tile_size()!=16||bindings.empty()||bindings.size()>max_external_states-external_.size()||bindings.size()>source.bound_states())return false;
 // Owner/worker preparation is private before the session and GPU texture
 // exist. Stage only new tiles and sparse custom models, not the full atlas.
 std::map<BlockState,ExternalMaterial> next;std::map<BlockState,ExternalWeightedRow> weighted;std::vector<BlockState> aliases;std::set<BlockState> source_states;std::map<uint32_t,uint32_t> remap;std::vector<AtlasAppendTile16> pixels;std::vector<AtlasAlpha> alphas;size_t elements=0,transformed=0;
 auto tile=[&](uint32_t old,uint32_t& fresh){if(!old)return false;auto it=remap.find(old);if(it!=remap.end()){fresh=it->second;return true;}AtlasRect rect;const auto& a=source.atlas();if(!a.find(old,rect)||rect.size!=16||pixels.size()>=atlas_.capacity()-atlas_.count())return false;
  AtlasAppendTile16 staged;staged.id=uint32_t(atlas_.count()+pixels.size());for(unsigned y=0;y<16;++y){const size_t offset=(size_t(rect.y+y)*a.side()+rect.x)*4;if(offset+64>a.pixels().size())return false;std::memcpy(staged.rgba.data()+y*64,a.pixels().data()+offset,64);}const auto alpha=alpha_of(staged.rgba);if(alpha!=source.alpha(old))return false;
  fresh=staged.id;remap.emplace(old,fresh);pixels.push_back(std::move(staged));alphas.push_back(alpha);return true;};
 for(const auto& binding:bindings){if(!native_id(binding.state)||external_.count(binding.state)||!allowed_fluid(binding.fluid)||!binding.weight)return false;
  const BlockState lookup=binding.source_state?binding.source_state:binding.state;auto& row=weighted[binding.state];const bool first=row.choices.empty();
  if(!source_states.insert(lookup).second||row.choices.size()>=16||(first?lookup!=binding.state:(lookup&0xf0000000u)!=external_alias_tag))return false;
  BlockState visual=binding.state;if(!first){if(aliases.size()+external_alias_base_.size()>=max_external_states)return false;visual=external_alias_tag|uint32_t(external_alias_base_.size()+aliases.size());aliases.push_back(binding.state);}
  if(next.count(visual))return false;
  row.choices.push_back({visual,binding.weight});row.total+=binding.weight;
  ExternalMaterial ext;ext.fluid=binding.fluid;auto& m=ext.model;m.style={1,1,1,1,true,false,false,false};
  if(const auto* model=source.geometry(lookup)){if(model->empty()||model->size()>256||model->size()>max_external_elements-external_elements_-elements)return false;m.elements=*model;}
  else{if(elements>=max_external_elements-external_elements_)return false;AtlasGeometryElement e;e.to={16,16,16};for(unsigned f=0;f<6;++f){auto& face=e.faces[f];face.tile=source.tile(lookup,int(f/2),f%2?1:-1);if(!face.tile)return false;face.cull=true;face.uv={0,0,16,16};}m.elements.push_back(e);}
  elements+=m.elements.size();bool fully_opaque=true,all_faces=true,six_faces=true,any_face=false;
  for(auto& e:m.elements){
   if(!e.transformed.empty()&&(!e.precise_pos||e.transformed.size()!=24))return false;
   if(!e.precise_pos){for(unsigned i=0;i<3;++i){e.from_q4[i]=int16_t(e.from[i]*16);e.to_q4[i]=int16_t(e.to[i]*16);}e.precise_pos=true;}
   unsigned flat=0;for(unsigned i=0;i<3;++i){if(e.from_q4[i]<-256||e.to_q4[i]>512||e.from_q4[i]>e.to_q4[i])return false;flat+=e.from_q4[i]==e.to_q4[i];e.overhang|=e.from_q4[i]<0||e.to_q4[i]>256;e.from[i]=uint8_t(std::clamp<int>(e.from_q4[i]/16,0,16));e.to[i]=uint8_t(std::clamp<int>(e.to_q4[i]/16,0,16));}if(flat>1)return false;
   transformed+=e.transformed.size();for(const auto& q:e.transformed)for(auto n:q){if(n< -256||n>512)return false;e.overhang|=n<0||n>256;}
   for(unsigned fi=0;fi<6;++fi){auto& face=e.faces[fi];if(!face.tile){all_faces=false;six_faces=false;continue;}any_face=true;const uint32_t old=face.tile;uint32_t fresh=0;if(!tile(old,fresh)||face.tint_index!=0||face.self_cull)return false;
    if(!face.precise_uv){for(unsigned k=0;k<4;++k)face.uv_q4[k]=uint16_t(face.uv[k]*16);face.precise_uv=true;}
    if(face.uv_q4[0]>=face.uv_q4[2]||face.uv_q4[1]>=face.uv_q4[3]||face.uv_q4[2]>256||face.uv_q4[3]>256)return false;
    for(unsigned k=0;k<4;++k)face.uv[k]=uint8_t(face.uv_q4[k]/16);
    unsigned corners=0;for(unsigned k=0;k<4;++k){const unsigned c=(face.uv_corners>>(2*k))&3u;if(corners&(1u<<c))return false;corners|=1u<<c;}
    if(!e.transformed.empty()){if(face.cull)return false;const auto* q=e.transformed.data()+fi*4;std::array<int,3> a{},b{};for(unsigned k=0;k<3;++k){a[k]=q[1][k]-q[0][k];b[k]=q[3][k]-q[0][k];}if(a[1]*b[2]-a[2]*b[1]==0&&a[2]*b[0]-a[0]*b[2]==0&&a[0]*b[1]-a[1]*b[0]==0)return false;}
    face.tile=fresh;const auto alpha=source.alpha(old);face.alpha_override=uint8_t(alpha);fully_opaque&=alpha==AtlasAlpha::opaque;all_faces&=face.cull&&face.uv_q4==std::array<uint16_t,4>{0,0,256,256};
   }
  }
  if(!any_face)return false;
  // Model-derived *visual* occlusion only. Never used as gameplay collision
  // evidence. Only a complete opaque unit cube with all cullable faces is
  // admitted as an occluder/greedy merge; other models stay explicit.
  const auto& e=m.elements.front();m.cube=m.elements.size()==1&&!e.overhang&&e.transformed.empty()&&e.from_q4==std::array<int16_t,3>{0,0,0}&&e.to_q4==std::array<int16_t,3>{256,256,256}&&all_faces&&fully_opaque&&e.shade;
  m.style.occludes=m.cube;m.style.merge=m.cube;m.style.blended=false;
  if(binding.fluid==FluidKind::waterlogged_bottom_slab||binding.fluid==FluidKind::waterlogged_top_slab){const bool bottom=binding.fluid==FluidKind::waterlogged_bottom_slab;if(m.elements.size()!=1||!fully_opaque||!six_faces||e.overhang||!e.transformed.empty()||e.from_q4!=std::array<int16_t,3>{0,int16_t(bottom?0:128),0}||e.to_q4!=std::array<int16_t,3>{256,int16_t(bottom?128:256),256})return false;}
  if(!first){auto base=next.find(binding.state);if(base==next.end()||base->second.fluid!=ext.fluid||base->second.model.cube!=m.cube||base->second.model.style.occludes!=m.style.occludes)return false;}
  next.emplace(visual,std::move(ext));
 }
 // No full catalog/atlas duplication. After validation, append16 has no
 // fallible operations; move preallocated sparse model nodes into owner.
 size_t weighted_rows=0;for(const auto& row:weighted)weighted_rows+=row.second.choices.size()>1;
 if(external_bytes(external_.size()+next.size(),external_elements_+elements,external_tiles_+pixels.size(),external_transformed_+transformed)+(external_alias_base_.size()+aliases.size())*16+(external_weighted_.size()+weighted_rows)*128>external_budget)return false;
 // Singleton choices need no runtime selector. Every weighted row includes its stable base.
 for(auto it=weighted.begin();it!=weighted.end();){if(it->second.choices.size()==1)it=weighted.erase(it);else ++it;}
 external_alias_base_.reserve(external_alias_base_.size()+aliases.size());alpha_.reserve(alpha_.size()+alphas.size());if(!atlas_.append16(pixels))return false;alpha_.insert(alpha_.end(),alphas.begin(),alphas.end());external_.merge(next);external_weighted_.merge(weighted);external_alias_base_.insert(external_alias_base_.end(),aliases.begin(),aliases.end());external_elements_+=elements;external_tiles_+=pixels.size();external_transformed_+=transformed;return true;
}
size_t FullVanillaMaterials::external_retained_bytes_estimate()const{return external_bytes(external_.size(),external_elements_,external_tiles_,external_transformed_)+external_alias_base_.size()*16+external_weighted_.size()*128;}
bool FullVanillaMaterials::external_fluid(BlockState state,FluidCell& out)const{if(!native_id(state)&&(state&0xf0000000u)!=external_alias_tag)return false;auto i=external_.find(state);if(i==external_.end())return false;out={i->second.fluid,0};return true;}
}
