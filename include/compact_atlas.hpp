#pragma once
#include "textured_mesh.hpp"
#include "atlas_geometry.hpp"
#include <cstddef>
namespace mc {
// Layout consumed by compact shader: local signed short XYZ, byte RGBA,
// short UV in [0,32767]. pad==1 marks XYZ in 1/16-block units for
// renderer-neutral custom geometry; only the float GPU upload accepts that.
struct CompactVertex {std::int16_t x,y,z;std::uint8_t r,g,b,a;std::int16_t u,v,pad;};
static_assert(sizeof(CompactVertex)==16&&offsetof(CompactVertex,u)==10,"compact vertex ABI");
TexturedVertex compact_to_float(CompactVertex) noexcept;
struct CompactMesh {std::vector<CompactVertex> vertices;MeshStats stats;};
CompactMesh build_compact_mesh(const MeshSnapshot&,const TextureAtlas&,std::size_t max_vertices=48000,
    BlockStyleResolver style=nullptr,void* style_ctx=nullptr,FaceTileResolver tile=nullptr,void* tile_ctx=nullptr,
    std::uint32_t fallback_tile=0,AtlasGeometryResolver geometry=nullptr,void* geometry_ctx=nullptr,
    AtlasAlphaResolver alpha=nullptr,void* alpha_ctx=nullptr);
}
