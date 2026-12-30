#pragma once
#include "world.hpp"
#include <array>
#include <istream>
namespace mc {
enum class FluidKind:uint8_t {unknown,open,solid,water,lava,complex};
struct FluidCell {FluidKind kind=FluidKind::unknown;uint8_t level=0;};
class FluidStateTable {
    std::vector<uint8_t> states_;
public:
    // Only verified matching vanilla state data; do not infer IDs on arbitrary servers.
    bool load(std::istream&,uint32_t expected_protocol,bool verified_matching);
    FluidCell lookup(BlockState state)const;
    size_t entries()const{return states_.size();}
};
using FluidQuery=FluidCell (*)(int x,int y,int z,void*);
struct FluidSurface {
    FluidKind kind=FluidKind::unknown;
    // Corner order NW (x-,z-), NE (x+,z-), SE (x+,z+), SW (x-,z+).
    std::array<float,4> heights{};
    uint8_t known_corners=0;
    // Face bit order -X,+X,-Y,+Y,-Z,+Z. Unknown must not be culled.
    uint8_t known_faces=0,visible_faces=0;
    bool complete()const{return known_corners==15&&known_faces==63;}
};
// Bounded local neighborhood, requires no heap. Query returns unknown when
// missing or unverified. Distinct fluid interface/complex waterlogging held.
FluidSurface sample_fluid_surface(FluidQuery,void*,int x,int y,int z);
}
