#pragma once
#include <array>
#include <cstdint>
#include <vector>
namespace mc {
// Renderer-neutral resource-pack geometry, local sixteenth-block units.
// Faces order west,east,down,up,north,south. Tile zero means absent explicit face.
enum class AtlasAlpha:std::uint8_t {opaque,cutout,blended};
struct AtlasGeometryFace {std::uint32_t tile=0;std::array<std::uint8_t,4> uv{};bool cull=false;};
struct AtlasGeometryElement {std::array<std::uint8_t,3> from{},to{};std::array<AtlasGeometryFace,6> faces{};};
using AtlasGeometryResolver=const std::vector<AtlasGeometryElement>* (*)(std::uint32_t,void*);
using AtlasAlphaResolver=AtlasAlpha (*)(std::uint32_t,void*);
}
