#pragma once
#include "mod_texture.hpp"
#include "gameplay.hpp"
#include "textured_mesh.hpp"
#include <istream>
namespace mc {
class CrackArtCatalog {
 std::vector<ModTexturePixels> stages_;
public:
 bool load(std::istream&,uint32_t expected_protocol);
 const std::vector<ModTexturePixels>& stages()const{return stages_;}
};
// Actual original crack stage on current verified selection geometry. Uses
// outward epsilon and block-local projected UV; complex model-specific and
// multiplicative blend details are native visual approximations.
TexturedMesh build_crack_overlay(const WorldQuery&,const BlockHit&,unsigned stage,const TextureAtlas&,Vec3 camera,size_t limit=576);
struct ObservedCrackTarget {BlockPos pos{};unsigned stage=0;uint64_t observed_ms=0;};
// Collapse actual visible attacker updates to highest stage per block, sort
// nearest-first and append at most 8/current 2048 vertices. Unknown/unloaded
// targets and stale receipts never become visual cracks.
void append_remote_crack_overlays(const WorldQuery&,const std::vector<ObservedCrackTarget>&,
                                  const TextureAtlas&,Vec3 camera,uint64_t now,const BlockPos* skip,TexturedMesh&,size_t limit=2048);

}
