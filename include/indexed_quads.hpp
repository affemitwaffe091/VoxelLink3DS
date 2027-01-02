#pragma once
#include "compact_atlas.hpp"
#include "gameplay.hpp"
#include <array>
namespace mc {
// The CPU mesher emits six corners per quad. Preserve triangle winding and
// every per-corner attribute exactly using four source vertices plus one
// shared standard index pattern. No cross-quad welding or lossy quantization.
constexpr std::size_t indexed_quad_count_limit=48000/6;
constexpr std::size_t shared_quad_index_bytes=indexed_quad_count_limit*6*sizeof(std::uint16_t);
bool index_quad(const CompactVertex* six,std::array<CompactVertex,4>& four) noexcept;
bool can_index_quads(const CompactMesh&) noexcept;
bool fill_shared_quad_indices(std::uint16_t* out,std::size_t count) noexcept;
// Exact 16-bit integers in GPU_FLOAT, preserve RGBA byte values. Shader
// normalizes unpacked color after exact integer reconstruction.
struct PairedColorVertex {float x,y,z,rg,ba,u,v;};
static_assert(sizeof(PairedColorVertex)==28&&offsetof(PairedColorVertex,rg)==12&&offsetof(PairedColorVertex,u)==20,"paired GPU_FLOAT ABI");
PairedColorVertex pair_color_vertex(CompactVertex) noexcept;
// XY pair of sixteenth-block integers, exact through PICA fp24 input.
// Negative sentinel encodes y=256 without exceeding exact integer range.
struct PairedPositionVertex {float xy,z,rg,ba,u,v;};
static_assert(sizeof(PairedPositionVertex)==24&&offsetof(PairedPositionVertex,rg)==8&&offsetof(PairedPositionVertex,u)==16,"paired position GPU_FLOAT ABI");
bool pair_position_vertex(CompactVertex,PairedPositionVertex&) noexcept;
// All groups aligned: short4 starts at 0, ubyte4 at 8, short2 at 12.
struct AlignedShortVertex {std::int16_t x,y,z,pad;std::uint8_t r,g,b,a;std::int16_t u,v;};
static_assert(sizeof(AlignedShortVertex)==16&&offsetof(AlignedShortVertex,r)==8&&offsetof(AlignedShortVertex,u)==12,"aligned mixed vertex ABI");
bool aligned_short_vertex(CompactVertex,AlignedShortVertex&) noexcept;
bool precise_aligned_short_vertex(CompactVertex,AlignedShortVertex&) noexcept;
// Exact aligned quad positions already resident on the owner's CPU-visible
// linear allocation. Sort translucent quads only; preserve winding and every
// vertex. Input points to the transparent base, not the opaque prefix.
bool sort_precise_quad_indices(const AlignedShortVertex*,std::size_t quad_count,Vec3 direction,
                               uint16_t* out,std::size_t count);
// CPU source remains six-corner mesh; GPU allocation is four float verts.
constexpr std::size_t indexed_float_bytes(std::size_t source_vertices) noexcept{
 return source_vertices/6*4*sizeof(TexturedVertex);
}
}
