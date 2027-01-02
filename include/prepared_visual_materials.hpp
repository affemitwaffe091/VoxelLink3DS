#pragma once
#include "full_vanilla_materials.hpp"
#include "fluid_animation.hpp"
#include "block_texture_animations.hpp"
#include "native_resource_pack.hpp"
#include <atomic>
#include <memory>
namespace mc {
// CPU-only verified terrain presentation. No GPU, world, session or auth
// ownership. Managed generations admit only the exact receipt filenames;
// generation zero is the separately authorized legacy resource path.
struct PreparedVisualMaterials {
    std::string root,path,sha256;
    unsigned generation=0;
    FullVanillaMaterials materials;
    FluidAnimation fluid;
    BlockTextureAnimations blocks;
    std::unique_ptr<NativePackCatalog> pack_catalog;
};
bool prepare_visual_materials(const std::string& root,unsigned generation,const std::atomic<bool>* cancel,std::unique_ptr<PreparedVisualMaterials>& out);
inline bool visual_sidecar_admitted(unsigned generation,unsigned introduced){return generation==0||generation>=introduced;}
}
