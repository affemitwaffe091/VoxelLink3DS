#pragma once
#include "mesh.hpp"
#include "atlas_geometry.hpp"
namespace mc {
// Conservative owner-thread fast path. No mesh can contain a visible face if
// true, provided style/geometry agree with subsequent build and invalidate on
// center or face-neighbor changes. Missing/unknown data is never proof.
// No allocation, no World mutation, no GPU calls.
bool definitely_empty_section_mesh(const World&,SectionPos,
 BlockStyleResolver style=placeholder_style,void* style_ctx=nullptr,
 AtlasGeometryResolver geometry=nullptr,void* geometry_ctx=nullptr);
}
