#include "vanilla_materials.hpp"
#include <sstream>
#include <limits>
namespace mc{
namespace{
bool line(std::istream& in,std::string& out){
 out.clear();for(int i=0;i<512;++i){int c=in.get();if(c==EOF)return !out.empty();if(c=='\n')return true;if(c=='\r'||c==0)return false;out.push_back(char(c));}return false;
}
BlockStyle diagnostic_style(const std::string& n){
 // Original neutral material hues, not Minecraft pixel assets or exact tints.
 auto has=[&](const char* v){return n.find(v)!=std::string::npos;};
 if(n=="minecraft:water")return {.30f,.55f,.95f,.6f,true,false,false,true};
 if(n=="minecraft:lava")return {1.f,.38f,.06f,1,true,false,false};
 if(has("leaves")||has("sapling")||n=="minecraft:short_grass"||n=="minecraft:fern"||n=="minecraft:dandelion"||n=="minecraft:poppy")return {.30f,.62f,.22f,1,true,false,false};
 if(n=="minecraft:grass_block")return {.40f,.68f,.25f,1,true,true,false};
 if(has("dirt")||n=="minecraft:mud")return {.56f,.40f,.25f,1,true,true,false};
 if(has("log")||has("wood")||has("planks"))return {.63f,.44f,.24f,1,true,true,false};
 if(n=="minecraft:glass")return {.80f,.91f,1.f,.35f,true,false,false,true};
 if(n=="minecraft:sand"||n=="minecraft:gravel")return {.76f,.72f,.52f,1,true,true,false};
 if(has("snow"))return {.93f,.96f,1.f,1,true,n=="minecraft:snow_block",false};
 return {.58f,.60f,.62f,1,true,true,false};
}
bool grayscale_tile(const TextureAtlas& atlas,std::uint32_t tile){
 AtlasRect rect;if(!tile||!atlas.find(tile,rect))return false;
 bool visible=false;
 for(unsigned y=0;y<rect.size;++y)for(unsigned x=0;x<rect.size;++x){
  const auto* p=atlas.pixels().data()+((rect.y+y)*atlas.side()+rect.x+x)*4;
  if(!p[3])continue;
  visible=true;if(p[0]!=p[1]||p[1]!=p[2])return false;
 }
 return visible;
}
bool air_name(const std::string& name){return name=="minecraft:air"||name=="minecraft:cave_air"||name=="minecraft:void_air";}
}
bool VanillaMaterials::load(std::istream& map,const ModAssetCatalog& catalog,std::uint32_t expected,ModRasterLoader loader,void* ctx,bool allow_diagnostic){
 if(!expected||(!loader&&!allow_diagnostic))return false;
 VanillaMaterials fresh;if(!fresh.materials_.initialize())return false;
 std::string row,extra;std::uint32_t protocol=0;
 if(!line(map,row))return false;
 {std::istringstream h(row);std::string magic;if(!(h>>magic>>protocol)||magic!="VMS1"||protocol!=expected||h>>extra)return false;}
 std::map<BlockState,bool> seen;
 while(map.peek()!=EOF){
  if(!line(map,row)||row.empty()||fresh.stats_.rows>=4096)return false;
  std::istringstream r(row);std::uint64_t id;std::string name,props;
  if(!(r>>id>>name>>props)||id>0x7fffffffu||!valid_mod_id(name)||props.size()>192||r>>extra||!seen.emplace(BlockState(id),true).second)return false;
  ++fresh.stats_.rows;
  if(props=="-")props.clear();
  if(air_name(name)){fresh.styles_.emplace(id,BlockStyle{0,0,0,0,false,false,false});++fresh.stats_.air;continue;}
  bool cube=loader&&fresh.materials_.bind(id,catalog,name,props,loader,ctx);
  if(!cube&&(!loader||!fresh.materials_.bind_elements(id,catalog,name,props,loader,ctx))){
    ++fresh.stats_.unsupported;
    if(allow_diagnostic){fresh.styles_.emplace(id,diagnostic_style(name));++fresh.stats_.diagnostic;}
    continue;
  }
  BlockStyle style{1,1,1,1,true,cube,false};
  if(cube)for(int axis=0;axis<3;++axis)for(int dir:{-1,1}){
    auto alpha=fresh.materials_.alpha(fresh.materials_.tile(id,axis,dir));
    if(alpha!=AtlasAlpha::opaque)style.occludes=false;
    if(alpha==AtlasAlpha::blended)style.blended=true;
  }
  style.merge=style.occludes&&cube&&!style.blended;
  fresh.styles_.emplace(id,style);++fresh.stats_.bound;
  // Explicit approximate neutral grass/foliage tint only for grayscale
  // source texture; preserve precolored resource pack textures unchanged.
  if(cube&&(name=="minecraft:grass_block"||name.find("_leaves")!=std::string::npos)){
    std::uint8_t mask=0;
    for(int axis=0;axis<3;++axis)for(int dir:{-1,1}){
     if(name=="minecraft:grass_block"&&(axis!=1||dir!=1))continue;
     if(grayscale_tile(fresh.materials_.atlas(),fresh.materials_.tile(id,axis,dir))){
      mask|=std::uint8_t(1u<<(axis*2+(dir>0)));++fresh.stats_.tinted_faces;
     }
    }
    if(mask)fresh.tint_masks_.emplace(id,mask);
  }
 }
 // World missing-neighbor sentinel is state zero; do not activate mappings
 // incompatible with this representation.
 auto zero=fresh.styles_.find(0);
 if(map.bad()||!fresh.stats_.rows||(!fresh.stats_.bound&&!fresh.stats_.diagnostic)||zero==fresh.styles_.end()||zero->second.visible)return false;
 *this=std::move(fresh);return true;
}
BlockStyle VanillaMaterials::style(BlockState id)const{
 auto it=styles_.find(id);if(it!=styles_.end())return it->second;
 // Unknown is visible diagnostic, never claim it occludes or is air.
 return {1,1,1,1,true,false,false};
}
std::uint32_t VanillaMaterials::tile(BlockState id,int axis,int dir)const{return materials_.tile(id,axis,dir);}
BlockStyle VanillaMaterials::style_cb(BlockState id,void* ctx){return static_cast<VanillaMaterials*>(ctx)->style(id);}
std::uint32_t VanillaMaterials::tile_cb(BlockState id,int axis,int dir,void* ctx){return static_cast<VanillaMaterials*>(ctx)->tile(id,axis,dir);}
const std::vector<AtlasGeometryElement>* VanillaMaterials::geometry_cb(BlockState id,void* ctx){return static_cast<VanillaMaterials*>(ctx)->materials_.geometry(id);}
AtlasFaceTint VanillaMaterials::tint_cb(BlockState id,int axis,int dir,void* ctx){
 auto& self=*static_cast<VanillaMaterials*>(ctx);
 auto it=self.tint_masks_.find(id);
 if(axis<0||axis>2||(dir!=-1&&dir!=1)||it==self.tint_masks_.end()||!(it->second&(1u<<(axis*2+(dir>0)))))return {255,255,255};
 return {145,194,88};
}
AtlasAlpha VanillaMaterials::alpha_cb(std::uint32_t id,void* ctx){return static_cast<VanillaMaterials*>(ctx)->materials_.alpha(id);}
}
