#pragma once
#include "gameplay.hpp"
#include "mesh.hpp"
namespace mc {
// Render-only selection outlines and procedural mining cracks on actual
// selection geometry. Caller supplies a current, independently verified hit.
// No world mutation, no damage prediction, no resource access.
std::vector<MeshVertex> build_block_visual_overlay(const WorldQuery&,const BlockHit&,Vec3 camera,
                                                  double verified_mining_progress,size_t vertex_budget=2400);
}
