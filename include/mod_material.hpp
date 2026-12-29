#pragma once
#include "mods.hpp"
#include "mod_texture.hpp"
#include "atlas.hpp"
#include "atlas_geometry.hpp"
#include <map>
namespace mc {
// Caller owns the approved local asset root. Only catalog-selected 16x16
// textures reach this loader; return false on unsupported/unavailable files.
using ModRasterLoader = bool (*)(const ModTexture&,ModTexturePixels&,void*);
using ModAlpha=AtlasAlpha;
using ModAtlasFace=AtlasGeometryFace;
using ModAtlasElement=AtlasGeometryElement;
class ModMaterialAtlas {
    TextureAtlas atlas_;
    std::map<std::string,uint32_t,std::less<>> textures_;
    std::map<uint32_t,std::array<uint32_t,6>> states_;
    std::map<uint32_t,std::vector<ModAtlasElement>> elements_;
    std::array<ModAlpha,196> alpha_{};
    size_t element_count_=0;
public:
    bool initialize();
    // Caller provides exact protocol-state to namespaced block/property
    // mapping. No guessed block-state ids or untrusted path opening.
    bool bind(uint32_t state,const ModAssetCatalog&,std::string_view block,std::string_view properties,
              ModRasterLoader,void* context);
    // Explicit partial models remain distinct from cube states. Renderer owns
    // mesh emission and should use exact face UV, cull and alpha information.
    bool bind_elements(uint32_t state,const ModAssetCatalog&,std::string_view block,std::string_view properties,
                       ModRasterLoader,void* context);
    const std::vector<ModAtlasElement>* geometry(uint32_t state) const;
    ModAlpha alpha(uint32_t tile) const;
    const TextureAtlas& atlas() const { return atlas_; }
    uint32_t tile(uint32_t state,int axis,int direction) const;
    static uint32_t resolve(uint32_t state,int axis,int direction,void* context);
    size_t bound_states() const {return states_.size()+elements_.size();}
};
}
