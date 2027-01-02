#pragma once
#include "full_vanilla_materials.hpp"
#include "fluid_surface.hpp"
namespace mc {
// Caller owns immutable matching material and level tables for capture.
// Unknown/partial/waterlogged geometry is deliberately not treated as air.
struct FluidMaterialBridge {
    const FluidStateTable* states=nullptr;
    const FullVanillaMaterials* materials=nullptr;
    static FluidCell classify(BlockState state,void* context){
        if(!context)return {};
        const auto& b=*static_cast<const FluidMaterialBridge*>(context);
        if(!b.states||!b.materials||!b.states->entries())return {};
        FluidCell c;const bool external=b.materials->external_fluid(state,c);if(!external)c=b.states->lookup(state);else if(c.kind==FluidKind::unknown)return {};
        if(c.kind==FluidKind::waterlogged_bottom_slab||c.kind==FluidKind::waterlogged_top_slab){
            const auto* geometry=FullVanillaMaterials::geometry_cb(state,const_cast<FullVanillaMaterials*>(b.materials));
            const auto* water=FullVanillaMaterials::geometry_cb(b.states->water_source(),const_cast<FullVanillaMaterials*>(b.materials));
            if(!geometry||geometry->size()!=1||!water||water->size()!=1)return {FluidKind::complex,0};
            const auto& e=geometry->front();const bool bottom=c.kind==FluidKind::waterlogged_bottom_slab;
            if(!e.precise_pos||e.overhang||!e.transformed.empty()||
                e.from_q4!=std::array<int16_t,3>{0,int16_t(bottom?0:128),0}||
                e.to_q4!=std::array<int16_t,3>{256,int16_t(bottom?128:256),256})return {FluidKind::complex,0};
            for(auto& face:e.faces)if(!face.tile||face.alpha_override!=0)return {FluidKind::complex,0};
            const auto tile=water->front().faces[3].tile;AtlasRect rect;
            if(!tile||tile>65535||!b.materials->atlas().find(tile,rect))return {FluidKind::complex,0};
            c.overlay_tile=uint16_t(tile);return c;
        }
        if(c.kind==FluidKind::water||c.kind==FluidKind::lava)c.flow_tile=b.materials->flow_tile(c.kind);
        if(c.kind!=FluidKind::unknown)return c;
        if(!b.materials->known(state))return {};
        const auto material=b.materials->style(state);
        if(material.visible&&material.occludes&&material.a>=1.f&&!material.blended)return {FluidKind::solid,0};
        return {};
    }
};
}
