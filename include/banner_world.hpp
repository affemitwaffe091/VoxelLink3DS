#pragma once
#include "banner_patterns.hpp"
#include "atlas_geometry.hpp"
#include "textured_mesh.hpp"
namespace mc {
struct BannerWorldInput {
 BlockState state=0;
 const BannerVisual* visual=nullptr;
 const std::vector<AtlasGeometryElement>* geometry=nullptr;
 // Relative to chosen common model origin, not raw huge world coordinate.
 double x=0,y=0,z=0;
};
struct BannerWorldBatch {
 TextureAtlas atlas;
 TexturedMesh mesh;
 std::size_t rendered=0,held=0;
};
// Bounded caller-supplied nearest/visible known banners. Two independent
// composed side tiles and two actual cloth-plane quads per accepted banner.
// No shared terrain atlas mutation. Existing static bars/pole/side remain.
BannerWorldBatch build_banner_world_batch(const BannerPatternCatalog&,const BannerDyeTable&,BannerTileCache&,
 const BannerWorldInput*,std::size_t count,std::size_t max_banners=16);
}
