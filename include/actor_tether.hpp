#pragma once
#include "textured_mesh.hpp"
#include "gameplay.hpp"
namespace mc {
// Original visual-only lead ribbon between two observed endpoints. Never
// changes entity position, attachment, or server state.
bool append_leash_visual(Vec3 from,Vec3 to,const AtlasRect&,std::vector<TexturedVertex>&,size_t cap);
}
