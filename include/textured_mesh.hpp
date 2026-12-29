#pragma once
#include "mesh.hpp"
#include "atlas.hpp"
namespace mc {
struct TexturedVertex {float x,y,z,r,g,b,a,u,v;};
struct TexturedMesh {
    std::vector<TexturedVertex> vertices;
    MeshStats stats{};
};
using FaceTileResolver = std::uint32_t (*)(BlockState state,int axis,int direction,void* context);
// Material texture mapping uses unmerged unit quads (no atlas wrap/repeat
// artifacts) from the same world culling. Missing tile IDs fail atomically
// unless a caller-specified fallback exists in the source atlas.
TexturedMesh build_textured_snapshot_mesh(const MeshSnapshot& snapshot,const TextureAtlas& atlas,
    std::size_t max_vertices=48000,BlockStyleResolver style=nullptr,void* style_context=nullptr,
    FaceTileResolver tile=nullptr,void* tile_context=nullptr,std::uint32_t fallback_tile=0);
// Convert top-down RGBA to PICA's top-down 8x8 Morton ABGR storage.
// Normal GPU V goes bottom-up, converted by the mesh coordinates only. Output must be a distinct exact-size buffer.
bool pack_pica_atlas_rgba8(const TextureAtlas& atlas,std::uint8_t* out,std::size_t bytes);
}
