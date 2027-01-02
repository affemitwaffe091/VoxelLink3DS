#include "native_resource_pack.hpp"
#include "full_vanilla_materials.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==6||argc==7);
    std::ifstream base(argv[1],std::ios::binary);
    TextureOverridePatch patch;NativePackReport report;
    assert(build_native_pack_patch(argv[2],base,patch,report));
    assert(report.replaced==2&&report.unsupported==1&&report.other==1);
    assert(patch.tiles.size()==2&&patch.tiles[0].id==157&&patch.tiles[1].id==832);
    std::ifstream invalid(argv[3],std::ios::binary);
    assert(!build_native_pack_patch(argv[2],invalid,patch,report)&&report.replaced==2);
    assert(!build_native_pack_patch(argv[4],base,patch,report)&&patch.tiles.size()==2);
    FullVanillaMaterials materials;base.clear();base.seekg(0);
    assert(materials.load(base,779));
    std::ifstream flow(argv[5],std::ios::binary);assert(materials.load_flow_sprites(flow,779)&&materials.atlas().count()==2621);
    auto original=materials.atlas().pixels();
    assert(materials.apply_texture_override(patch));
    assert(materials.atlas().pixels()!=original);
    assert(!materials.apply_texture_override(patch));
    assert(materials.apply_texture_override(patch,true));
    assert(materials.atlas().pixels()==original);
    std::printf("Neutral pack: %u exact tile replacements; %u incompatible; atlas restore byte exact\n",report.replaced,report.unsupported);
    if(argc==7){
        assert(build_native_pack_patch(argv[6],base,patch,report));
        assert(materials.apply_texture_override(patch));
        assert(materials.apply_texture_override(patch,true)&&materials.atlas().pixels()==original);
        std::printf("Real resource pack: %u applied, %u unchanged, %u incompatible, %u other entries\n",report.replaced,report.unchanged,report.unsupported,report.other);
    }
}
