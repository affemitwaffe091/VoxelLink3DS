#pragma once
#include <array>
#include <cstdint>
#include <vector>
namespace mc {
// Renderer-neutral resource-pack geometry, local sixteenth-block units.
// Faces order west,east,down,up,north,south. Tile zero means absent explicit face.
enum class AtlasAlpha:std::uint8_t {opaque,cutout,blended};
struct AtlasGeometryFace {std::uint32_t tile=0;std::array<std::uint8_t,4> uv{};bool cull=false;std::uint8_t uv_corners=0xe4,alpha_override=255,tint_index=0;bool self_cull=false;std::array<std::uint16_t,4> uv_q4{};bool precise_uv=false;};
struct AtlasGeometryElement {std::array<std::uint8_t,3> from{},to{};std::array<AtlasGeometryFace,6> faces{};bool shade=true;std::array<std::int16_t,3> from_q4{},to_q4{};bool precise_pos=false;bool overhang=false;std::vector<std::array<std::int16_t,3>> transformed;};
using AtlasGeometryResolver=const std::vector<AtlasGeometryElement>* (*)(std::uint32_t,void*);
using AtlasAlphaResolver=AtlasAlpha (*)(std::uint32_t,void*);
using AtlasFaceTint=std::array<std::uint8_t,3>;
// Immutable material tint, separate from texture data and directional shade.
using AtlasUVResolver=std::uint8_t (*)(std::uint32_t,int,int,void*);
using AtlasTintResolver=AtlasFaceTint (*)(std::uint32_t,int,int,void*);
}
