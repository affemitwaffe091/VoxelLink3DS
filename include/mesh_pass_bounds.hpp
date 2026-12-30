#pragma once
#include "compact_atlas.hpp"
#include "visibility.hpp"
namespace mc {
// Exact local sixteenth-block bounds, separately for opaque/cutout and alpha.
// Unknown/invalid bounds must fail open; only present valid empty is skipped.
struct MeshPassBounds {
    std::array<int32_t,3> min{},max{};
    bool known=false,empty=false;
};
std::array<MeshPassBounds,2> compute_mesh_pass_bounds(const CompactMesh&);
bool mesh_pass_visible(const SectionFrustum&,SectionPos,const MeshPassBounds&) noexcept;
}
