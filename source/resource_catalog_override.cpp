#include "full_vanilla_materials.hpp"
#include "texture_override.hpp"
#include <algorithm>
namespace mc {
bool FullVanillaMaterials::apply_texture_override(const TextureOverridePatch& patch,bool reverse){
    // Flow sprites are appended after the base VFT is loaded. A patch
    // targeting that exact base layout must not touch the appended tiles.
    const bool layout=patch.catalog_tiles==stats_.tiles||
        (stats_.tiles==size_t(patch.catalog_tiles)+2&&flow_[0].tile==patch.catalog_tiles&&flow_[1].tile==patch.catalog_tiles+1);
    if(!precise_positions_||patch.tiles.empty()||patch.tiles.size()>native_texture_override_cap||!layout||
       atlas_.count()!=stats_.tiles||atlas_.tile_size()!=16)return false;
    auto classify=[](const auto& pixels){AtlasAlpha a=AtlasAlpha::opaque;
        for(size_t i=3;i<pixels.size();i+=4){if(pixels[i]&&pixels[i]!=255)return AtlasAlpha::blended;if(!pixels[i])a=AtlasAlpha::cutout;}return a;};
    uint32_t previous=0;
    for(const auto& tile:patch.tiles){
        AtlasRect rect;if(tile.id<=previous||tile.id>=patch.catalog_tiles||tile.id>=alpha_.size()||!atlas_.find(tile.id,rect)||rect.size!=16||
           classify(tile.before)!=alpha_[tile.id]||classify(tile.after)!=alpha_[tile.id])return false;
        previous=tile.id;
        const auto& expected=reverse?tile.after:tile.before;
        const auto& pixels=atlas_.pixels();
        for(unsigned y=0;y<16;++y){size_t off=(size_t(rect.y+y)*atlas_.side()+rect.x)*4;
            if(!std::equal(expected.begin()+y*64,expected.begin()+y*64+64,pixels.begin()+off))return false;}
    }
    // All slots and source bytes verified before any write, owner sole mutation.
    for(const auto& tile:patch.tiles){const auto& bytes=reverse?tile.before:tile.after;atlas_.replace16(tile.id,bytes.data(),bytes.size());}
    return true;
}
}
