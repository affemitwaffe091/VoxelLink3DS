#pragma once
#include "compact_atlas.hpp"
#include <istream>
#include <map>
namespace mc {
struct TextureOverridePatch;class ModMaterialAtlas;
struct NativeModMaterialBinding {BlockState state=0;FluidKind fluid=FluidKind::unknown;BlockState source_state=0;uint32_t weight=1;};
struct FullVanillaStats {std::size_t states=0,bound=0,air=0,unknown=0,materials=0,tiles=0,approximate_dynamic=0,invisible_model=0;};
class FullVanillaMaterials {
public:
 bool load(std::istream&,std::uint32_t expected_protocol);
 // Fenced owner only, after worker stopped. Verified texture-only layout.
 bool apply_texture_override(const TextureOverridePatch&,bool reverse=false);
 const TextureAtlas& atlas()const{return atlas_;}
 bool load_flow_sprites(std::istream&,uint32_t expected_protocol);
 uint16_t flow_tile(FluidKind)const;
 bool flow_frame(FluidKind,uint64_t tick,uint8_t& frame,const uint8_t*& rgba)const;
 FullVanillaStats stats()const{return stats_;}
 bool requires_precise_positions()const{return precise_positions_;}
 bool is_air(BlockState s)const{return s<states_.size()&&states_[s]==1;}
 bool has_asset(BlockState s)const;
 // Exact stable instance-native mod state IDs (0x10000000 range), prepared
 // off-game before scene activation. Append immutable verified projected
 // model textures to the one shared terrain atlas; no wire-state guessing.
 bool bind_native_mod_materials(const ModMaterialAtlas&,const std::vector<NativeModMaterialBinding>&);
 size_t external_states()const{return external_.size()-external_alias_base_.size();}
 size_t external_variants()const{return external_alias_base_.size();}
 size_t external_retained_bytes_estimate()const;
 bool external_fluid(BlockState,FluidCell&)const;

 // Optional exact asset-backed weighted choices for opaque full cubes and explicit static nonoccluding models. These
 // aliases are applied only to immutable geometry snapshots, never world or
 // protocol state IDs; no transparent/self-culling semantics are altered.
 bool load_weighted_variants(std::istream&,uint32_t expected_protocol);
 unsigned apply_weighted_variants(MeshSnapshot&)const;
 size_t weighted_states()const{return weighted_.size();}
 static constexpr BlockState weighted_alias_tag=0xf0000000u,external_alias_tag=0xe0000000u;
 bool approximate_dynamic(BlockState s)const{return material(s).approx_dynamic;}
 bool invisible_model(BlockState s)const{return material(s).invisible;}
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
 struct Material{BlockStyle style;bool cube=false;std::vector<AtlasGeometryElement> elements;bool approx_dynamic=false,invisible=false;};
 const Material& material(BlockState)const;
 BlockState base_state(BlockState)const;
 struct WeightedChoice {BlockState visual=0;uint16_t weight=0;};
 struct WeightedRow {std::vector<WeightedChoice> choices;uint32_t total=0;};
 struct WeightedAlias {uint16_t material=0;BlockState base=0;};
 std::vector<uint16_t> weighted_index_;std::vector<WeightedRow> weighted_;std::vector<WeightedAlias> weighted_aliases_;
 TextureAtlas atlas_;
 std::vector<Material> materials_;
 struct ExternalMaterial {Material model;FluidKind fluid=FluidKind::unknown;};
 struct ExternalWeightedChoice {BlockState visual=0;uint32_t weight=0;};
 struct ExternalWeightedRow {std::vector<ExternalWeightedChoice> choices;uint64_t total=0;};
 std::map<BlockState,ExternalMaterial> external_;std::map<BlockState,ExternalWeightedRow> external_weighted_;std::vector<BlockState> external_alias_base_;size_t external_elements_=0,external_tiles_=0,external_transformed_=0;
 std::vector<std::uint16_t> states_;
 std::vector<AtlasAlpha> alpha_;
 FullVanillaStats stats_{};bool precise_positions_=false;
 std::vector<std::uint8_t> biome_kinds_;
 struct FlowStep{uint8_t index;uint16_t duration;};
 struct FlowSprite{uint16_t tile=0;uint32_t total=0;std::vector<FlowStep> steps;std::vector<std::array<uint8_t,1024>> frames;};
 std::array<FlowSprite,2> flow_{};
};
}
