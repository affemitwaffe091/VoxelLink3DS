#pragma once
#include "textured_mesh.hpp"
#include "atlas_geometry.hpp"
#include "biome_tints.hpp"
#include <cstddef>
namespace mc {
// Layout consumed by compact shader: local signed short XYZ, byte RGBA,
// Short UV in [0,32767]. pad low two bits select XYZ units (0=1,
// 1=1/16, 2=1/256). Upper bits encode quantized observed sky contribution.

struct CompactVertex {std::int16_t x,y,z;std::uint8_t r,g,b,a;std::int16_t u,v,pad;};
static_assert(sizeof(CompactVertex)==16&&offsetof(CompactVertex,u)==10,"compact vertex ABI");
inline unsigned compact_units(CompactVertex v)noexcept{return unsigned(uint16_t(v.pad))&3u;}
inline unsigned compact_sky_loss(CompactVertex v)noexcept{return unsigned(uint16_t(v.pad))>>2;}
inline bool compact_pad_valid(CompactVertex v)noexcept{return v.pad>=0&&compact_units(v)<3&&compact_sky_loss(v)<=256;}
inline int16_t compact_pad(unsigned units,unsigned loss)noexcept{return int16_t((loss<<2)|units);}

TexturedVertex compact_to_float(CompactVertex) noexcept;
using AtlasBiomeKindResolver=BiomeTintKind (*)(BlockState,int,int,std::uint8_t,void*);
struct CompactMesh {std::vector<CompactVertex> vertices;MeshStats stats;};
CompactMesh build_compact_mesh(const MeshSnapshot&,const TextureAtlas&,std::size_t max_vertices=48000,
    BlockStyleResolver style=nullptr,void* style_ctx=nullptr,FaceTileResolver tile=nullptr,void* tile_ctx=nullptr,
    std::uint32_t fallback_tile=0,AtlasGeometryResolver geometry=nullptr,void* geometry_ctx=nullptr,
    AtlasAlphaResolver alpha=nullptr,void* alpha_ctx=nullptr,AtlasTintResolver tint=nullptr,void* tint_ctx=nullptr,AtlasUVResolver uv_resolve=nullptr,void* uv_ctx=nullptr,unsigned lod_merge=1,const BiomeTintTable* biomes=nullptr,AtlasBiomeKindResolver kind=nullptr,void* kind_ctx=nullptr);
}
