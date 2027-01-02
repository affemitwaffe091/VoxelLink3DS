#pragma once
#include "full_vanilla_materials.hpp"
#include "gameplay_wire.hpp"
#include "textured_mesh.hpp"
#include <map>
namespace mc {
// Reserved only in a renderer-owned immutable snapshot, never in World,
// protocol, gameplay, state registry, or collision.
constexpr BlockState chest_visual_marker=0x80000000u;
constexpr bool has_container_visual_marker(BlockState s){return (s&0xf0000000u)==chest_visual_marker;}
constexpr BlockState strip_container_visual_marker(BlockState s){return has_container_visual_marker(s)?s&~chest_visual_marker:s;}

struct ChestVisualInstance {BlockPos pos{};BlockState state=0;};
using ChestKey=std::array<int32_t,3>;
inline ChestKey chest_key(BlockPos p){return {p.x,p.y,p.z};}
struct ChestVisualModel {uint16_t block_type=0;uint8_t facing=0;bool shulker=false;std::vector<AtlasGeometryElement> base,lid;};
class ChestVisualCatalog {
 std::map<BlockState,ChestVisualModel> models_;
 TextureAtlas atlas_;std::map<uint32_t,AtlasAlpha> alpha_;
public:
 bool bind(const FullVanillaMaterials&);
 const TextureAtlas& atlas()const{return atlas_;}
 size_t size()const{return models_.size();}
 const ChestVisualModel* find(BlockState)const;
 const std::vector<AtlasGeometryElement>* base(BlockState marked)const;
 bool accepts(BlockState,const BlockEvent779&)const;
 TexturedMesh build(const ChestVisualInstance&,double openness,Vec3 camera,const WorldLighting* lighting=nullptr)const;
};
class ChestTransitions {
 struct Entry {ChestVisualInstance instance;double from=0,target=0;uint64_t since=0;bool flagged=false;uint16_t duration_ms=260;};
 std::map<ChestKey,Entry> entries_;
 static double value(const Entry&,uint64_t);
public:
 static constexpr unsigned capacity=24;
 bool event(const ChestVisualCatalog&,BlockState,const BlockEvent779&,uint64_t now);
 std::vector<SectionPos> update(uint64_t now,bool available);
 std::vector<SectionPos> forget_invalid(const World&);
 std::vector<ChestVisualInstance> for_section(SectionPos)const;
 double openness(ChestVisualInstance,uint64_t now)const;
 void erase_retired(const std::vector<ChestVisualInstance>& resident);
 void clear(){entries_.clear();}
 bool pending()const{return !entries_.empty();}
 bool contains(BlockPos p)const{return entries_.count(chest_key(p))!=0;}
};
bool mark_chest_snapshot(MeshSnapshot&,const std::vector<ChestVisualInstance>&);
}
