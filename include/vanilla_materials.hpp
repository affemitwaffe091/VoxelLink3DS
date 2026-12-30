#pragma once
#include "mod_material.hpp"
#include "mesh.hpp"
#include <map>
namespace mc {
// Immutable after load; owner must stop worker before replacing the set.
// Input projected from exact matching server block-state report and user pack.
struct VanillaMaterialStats {std::size_t rows=0,bound=0,air=0,unsupported=0,diagnostic=0,tinted_faces=0;};
class VanillaMaterials {
public:
 bool load(std::istream& map,const ModAssetCatalog&,std::uint32_t expected_protocol,ModRasterLoader,void* context,bool allow_diagnostic=false);
 const TextureAtlas& atlas()const{return materials_.atlas();}
 VanillaMaterialStats stats()const{return stats_;}
 BlockStyle style(BlockState)const;
 bool is_air(BlockState id)const{auto it=styles_.find(id);return it!=styles_.end()&&!it->second.visible;}
 bool known(BlockState id)const{return styles_.count(id)!=0;}
 bool has_asset(BlockState id)const{return materials_.tile(id,0,-1)!=0||materials_.geometry(id)!=nullptr;}
 // Render occlusion only, never collision or physical solidity proof.
 bool asset_opaque_cube(BlockState id)const{return materials_.tile(id,0,-1)!=0&&style(id).occludes;}
 std::uint32_t tile(BlockState,int axis,int dir)const;
 static BlockStyle style_cb(BlockState,void*);
 static std::uint32_t tile_cb(BlockState,int,int,void*);
 static const std::vector<AtlasGeometryElement>* geometry_cb(BlockState,void*);
 static AtlasFaceTint tint_cb(BlockState,int,int,void*);
 static AtlasAlpha alpha_cb(std::uint32_t,void*);
private:
 ModMaterialAtlas materials_;
 std::map<BlockState,BlockStyle> styles_;
 std::map<BlockState,std::uint8_t> tint_masks_;
 VanillaMaterialStats stats_{};
};
}
