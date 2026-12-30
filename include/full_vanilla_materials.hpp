#pragma once
#include "compact_atlas.hpp"
#include <istream>
namespace mc {
struct FullVanillaStats {std::size_t states=0,bound=0,air=0,unknown=0,materials=0,tiles=0,approximate_dynamic=0;};
class FullVanillaMaterials {
public:
 bool load(std::istream&,std::uint32_t expected_protocol);
 const TextureAtlas& atlas()const{return atlas_;}
 FullVanillaStats stats()const{return stats_;}
 bool requires_precise_positions()const{return precise_positions_;}
 bool is_air(BlockState s)const{return s<states_.size()&&states_[s]==1;}
 bool has_asset(BlockState s)const{return s<states_.size()&&states_[s]>=2;}
 bool approximate_dynamic(BlockState s)const{return material(s).approx_dynamic;}
 bool known(BlockState s)const{return is_air(s)||has_asset(s);}
 BlockStyle style(BlockState s)const;
 static BlockStyle style_cb(BlockState,void*);
 static std::uint32_t tile_cb(BlockState,int,int,void*);
 static const std::vector<AtlasGeometryElement>* geometry_cb(BlockState,void*);
 static AtlasAlpha alpha_cb(std::uint32_t,void*);
 static AtlasFaceTint tint_cb(BlockState,int,int,void*);
 bool load_biome_kinds(std::istream&,std::uint32_t expected_protocol);
 static BiomeTintKind biome_kind_cb(BlockState,int,int,std::uint8_t,void*);
 static std::uint8_t uv_cb(BlockState,int,int,void*);
private:
 struct Material{BlockStyle style;bool cube=false;std::vector<AtlasGeometryElement> elements;bool approx_dynamic=false;};
 const Material& material(BlockState)const;
 TextureAtlas atlas_;
 std::vector<Material> materials_;
 std::vector<std::uint16_t> states_;
 std::vector<AtlasAlpha> alpha_;
 FullVanillaStats stats_{};bool precise_positions_=false;
 std::vector<std::uint8_t> biome_kinds_;
};
}
