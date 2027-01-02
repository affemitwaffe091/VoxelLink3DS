#pragma once
#include "world.hpp"
#include "section_lighting.hpp"
#include "fluid_surface.hpp"
#include <cstddef>
#include <vector>
namespace mc {
struct MeshVertex { float x,y,z,r,g,b,a; };
struct BlockStyle {
    float r=1,g=1,b=1,a=1;
    bool visible=true, occludes=true, merge=true;
    // Texture alpha can require blending even if vertex opacity is one.
    bool blended=false;
};
// Resolvers must be deterministic and immutable throughout one mesh build.
using BlockStyleResolver = BlockStyle (*)(BlockState,void*);
// Independent conservative corner factor; two side occluders saturate
// regardless of diagonal. Unknown samples are provided as unoccluded.
constexpr float corner_ambient_shade(bool a,bool b,bool corner)noexcept{
 return 1.f-.12f*(a&&b?3:int(a)+int(b)+int(corner));
}

BlockStyle placeholder_style(BlockState id,void* context=nullptr) noexcept;
struct Mesh {
    std::vector<MeshVertex> vertices;
    // Opaque draw first; transparent vertices follow. Transparency depth
    // sorting will be a later renderer optimization.
    std::size_t opaque_vertices=0;
    std::size_t faces=0,quads=0;
    bool complete=true;
};
// 18^3 block states (23,328 bytes) including neighbor border. Captured
// on owning thread, then independently read by worker; no World alias.
struct MeshSnapshot {
    SectionPos pos{};
    std::vector<BlockState> states;
    SectionLightSnapshot light;
    std::vector<FluidCell> fluid_cells; // optional exact known neighbor classifications
    bool valid() const noexcept { return states.size()==18u*18u*18u && World::valid_position(pos) &&
      (light.cells.empty()||(light.valid()&&light.pos.x==pos.x&&light.pos.y==pos.y&&light.pos.z==pos.z))&&
      (fluid_cells.empty()||fluid_cells.size()==18u*18u*18u); }
};
using FluidClassify=FluidCell (*)(BlockState,void*);
MeshSnapshot capture_section_mesh(const World& world, SectionPos pos,const WorldLighting* lighting=nullptr,FluidClassify fluid=nullptr,void* fluid_ctx=nullptr);
Mesh build_snapshot_mesh(const MeshSnapshot& snapshot,std::size_t max_vertices=98304,
    BlockStyleResolver resolve=placeholder_style,void* context=nullptr);
// Visitor allows alternative vertex formats to consume the exact same
// culled quad stream without allocating an intermediate flat-color mesh.
struct MeshStats { std::size_t faces=0,quads=0,opaque_vertices=0; bool complete=true; };
using MeshQuadVisitor = bool (*)(BlockState state,int axis,int direction,
    unsigned width,unsigned height,const MeshVertex* six_vertices,void* context);
MeshStats visit_snapshot_quads(const MeshSnapshot& snapshot,std::size_t max_vertices,
    BlockStyleResolver resolve,void* style_context,MeshQuadVisitor visitor,void* visitor_context);
// Local coordinates are exact even at large world positions. Caller translates
// per section after subtracting camera origin in double precision.
MeshStats visit_snapshot_quads_local(const MeshSnapshot& snapshot,std::size_t max_vertices,
    BlockStyleResolver resolve,void* style_context,MeshQuadVisitor visitor,void* visitor_context,unsigned merge_cap=16,
    std::uint32_t (*face_color)(BlockState,int,int,int,int,int,void*)=nullptr,void* color_context=nullptr,bool ambient_occlusion=false);
// Stateless per-section meshing; caller supplies stable world during generation.
// Missing sections are treated as air and require neighbor remesh on arrival.
// Actual axis-aligned cube face culling/greedy rectangles. Atlas/custom models
// will override the style and disable merging when UV repeat is unavailable.
Mesh build_section_mesh(const World& world, SectionPos pos,std::size_t max_vertices=98304,
    BlockStyleResolver resolve=placeholder_style,void* context=nullptr);
}
