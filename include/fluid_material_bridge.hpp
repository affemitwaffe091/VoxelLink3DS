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
        auto c=b.states->lookup(state);
        if(c.kind!=FluidKind::unknown)return c;
        if(!b.materials->known(state))return {};
        const auto material=b.materials->style(state);
        if(material.visible&&material.occludes&&material.a>=1.f&&!material.blended)return {FluidKind::solid,0};
        return {};
    }
};
}
